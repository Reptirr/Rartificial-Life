#include <AgentBody.h>
#include <../../Core/Simulation/Utils/include/GenomeRandomizer.h>
#include <MainExperiment.h>
#include <../../Core/Simulation/Managers/include/SimulationController.h>
#include <Synaps.h>
#include <World.h>
#include <WorldStorage.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <Model.h>
#include <numeric>
#include <numbers>
#include <ranges>
#include <vector>

Experiment::CollisionListeners MainExperiment::collisionListeners() {
    return {
        {
            {EntityKind::AGENT_BODY, EntityKind::FOOD},
            [&](WorldEntity *entity1, WorldEntity *entity2) {
                onFoodEat(entity1->getId(), entity2->getId());
                eatFood(entity1->getId(), entity2->getId());
            }
        }
    };
}

std::vector<Uuid> MainExperiment::createObsRect(QRectF rect) {
    std::vector<Uuid> obs;

    // создаём границы карты
    auto create_obs = [&](QRectF rect) {
        auto id = ctx_->world->addObstacle(rect.center(), rect, Qt::cyan);
        obs.push_back(id);
    };

    constexpr qreal wall = 1.0; // толщина стен, м

    // верхняя стена (с угловыми заходами, чтобы углы были закрыты)
    create_obs(QRectF(rect.left() - wall, rect.top() - wall,
                      rect.width() + 2 * wall, wall));
    // нижняя стена
    create_obs(QRectF(rect.left() - wall, rect.bottom(),
                      rect.width() + 2 * wall, wall));
    // левая стена
    create_obs(QRectF(rect.left() - wall, rect.top(),
                      wall, rect.height()));
    // правая стена
    create_obs(QRectF(rect.right(), rect.top(),
                      wall, rect.height()));

    return obs;
}

void MainExperiment::eatFood(Uuid agent_id, Uuid food_id) {
    onFoodEat(agent_id, food_id);
    return Experiment::eatFood(agent_id, food_id, conf().energy_from_food);
}

MainConfig &MainExperiment::conf() {
    static MainConfig c = {
        .start_tick_c = 100000,
        .c_neurons = 0.00005,
        .c_synapses = 0.00003,
        .c_tick = 0.00000003,
        .c_spike = 0.0000005,

        .first_init_energy = 99,
        .init_energy = 40,
        .energy_from_food = 10,
        .when_birth_energy = 100,

        .energy_for_birth = 50,
        .energy_for_tick = 0.0015,
    };

    return c;
}

ExperimentVarsDeclare MainExperiment::experimentVars() {
    return {
        EVN("Стоимость 1 тика жизни (фикс.)",  0.0015,     0,1),
        EVN("После какого тика стоимость динамична", 100000, 1,1000000),
        EVN("Стоимость 1 тика жизни",          0.00000003, 0,1),
        EVN("Стоимость 1 нейрона в мозге",     0.00005,    0,1),
        EVN("Стоимость 1 синапса в мозге",     0.00003,    0,1),
        EVN("Стоимость 1 спайка в мозге",      0.0000005,  0,1),
        ExperimentVarDeclare::Separator(),
        EVN("Начальная энергия прародителей",  99.0,       1,1000),
        EVN("Начальная энергия детей",         40.0,       1,1000),
        EVN("Энергия при которой рожают",      100.0,      1,1000),
        EVN("Энергия потраченная на рождение", 50.0,       1,1000),
        EVN("Энергия в еде",                   10.0,       0,100),
    };
}

void MainExperiment::setVars(std::vector<ExperimentVar> vars, int& i) {
    conf().energy_for_tick = my::get<double>(vars[i++]);
    conf().start_tick_c = my::get<int>(vars[i++]);
    conf().c_tick = my::get<double>(vars[i++]);
    conf().c_neurons = my::get<double>(vars[i++]);
    conf().c_synapses = my::get<double>(vars[i++]);
    conf().c_spike = my::get<double>(vars[i++]);

    conf().first_init_energy = my::get<double>(vars[i++]);
    conf().init_energy = my::get<double>(vars[i++]);
    conf().when_birth_energy = my::get<double>(vars[i++]);
    conf().energy_for_birth = my::get<double>(vars[i++]);
    conf().energy_from_food = my::get<double>(vars[i++]);
}

void MainExperiment::onTick(TickContext &ctx) {
    bindContext(ctx);

    // births&deaths
    std::vector<Uuid> deaths;
    std::vector<Uuid> births;

    for (auto &agent_id : ctx.sim_storage->agents() | std::views::keys) {
        auto *agent = ctx.sim_storage->getAgent(agent_id);
        auto *agentbody = ctx.world->getStorage()->getAgentBody(agent_id);

        if (agentbody->getEnergy() > conf().when_birth_energy) {
            births.push_back(agent_id);
        }

        if (agentbody->getEnergy() <= 0) {
            deaths.push_back(agent_id);
        }
        else {
            const double n_cnt = agent->getCommonNeurons();
            const double s_cnt = agent->getBrain()->getStorage().synapseCount();
            const double age   = agent->getTicks();
            const uint spikes  = agent->getBrain()->getSpikes();

            const double neurons_cost  = conf().c_neurons  * n_cnt;
            const double synapses_cost = conf().c_synapses * s_cnt;
            const double age_cost      = conf().c_tick     * age;
            const double spike_cost    = conf().c_spike    * spikes;

            double cost{conf().energy_for_tick};
            if (ctx.tick_i > conf().start_tick_c)
                cost += neurons_cost
                      + synapses_cost
                      + age_cost
                      + spike_cost;

            agentbody->getEnergy() -= cost;
        }

        agentbody->onUpdate();
    }

    for (auto id : deaths) {
        onAgentDeath(id);
        deathAgent(id);
    }
    for (auto agent_id : births) {
        auto child_id = spawnAgent(agent_id); // from parent
        ctx.world->getStorage()->getAgentBody(child_id)->getEnergy() = conf().init_energy;
        ctx.world->getStorage()->getAgentBody(child_id)->setMaxEnergy(conf().when_birth_energy);

        ctx.world->getStorage()->getAgentBody(agent_id)->getEnergy() -= conf().energy_for_birth;
    }


    // снимки состояния собираются раз в stat_bucket тиков.
    const int current_tick_count = ctx.tick_i + 1;
    if (current_tick_count % stat_bucket == 0) {
        collectStatistics(ctx);
        statistics_.advanceTo(current_tick_count);
    }
}
