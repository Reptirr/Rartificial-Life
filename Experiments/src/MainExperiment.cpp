#include <AgentBody.h>
#include <GenomeRandomizer.h>
#include <MainExperiment.h>
#include <SimulationController.h>
#include <Synaps.h>
#include <World.h>
#include <WorldStorage.h>
#include <Model.h>
#include <ranges>
#include <vector>

Experiment::CollisionListeners MainExperiment::collisionListeners() {
    return {
        {
            {EntityKind::AGENT_BODY, EntityKind::FOOD},
            [&](WorldEntity *entity1, WorldEntity *entity2) {
                eatFood(entity1->getId(), entity2->getId());
            }
        },
    {
            {EntityKind::AGENT_BODY, EntityKind::RED_CIRCLE},
            [&](WorldEntity *entity1, WorldEntity *entity2) {
                onRedCircle(entity1->getId(), entity2->getId());

                statistics_.redCircleVictim(ctx_->tick_i, conf().red_circle_energy);
                ctx_->world->getStorage()->getAgentBody(entity1->getId())->getEnergy() -= conf().red_circle_energy;
                ctx_->world->remove(entity2->getId());
            }
        }
    };
}

std::vector<Uuid> MainExperiment::createObsRect(QRectF rect) {
    std::vector<Uuid> obs;

    // создаём границы карты
    auto create_obs = [&](QRectF rect) {
        auto id = ctx_->world->addObstacle(rect.center(), rect, Qt::darkMagenta);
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
    agent_infos[agent_id].food_eaten += 1;

    auto e = conf().energy_from_food;

    return Experiment::eatFood(agent_id, food_id, e);
}

Uuid MainExperiment::spawnAgent(AgentDef def) {
    auto id = Experiment::spawnAgent(def);
    onAgentBorn(id, {});
    agent_infos[id] = {};
    return id;
}

Uuid MainExperiment::spawnAgent(Uuid parent_id) {
    auto id = Experiment::spawnAgent(parent_id);
    onAgentBorn(id, parent_id);
    agent_infos[id] = {};
    agent_infos[id].parent_food_eaten = agent_infos[parent_id].food_eaten;

    return id;
}

MainConfig &MainExperiment::conf() {
    static MainConfig c = {
        .start_tick_c = 100000,
        .c_neurons = 0.00005,
        .c_synapses = 0.00003,
        .c_tick = 0.00000003,
        .c_spike = 0.0000005,

        .red_circle_energy = 5,
        .first_init_energy = 99,
        .init_energy = 40,
        .energy_from_food = 10,
        .when_birth_energy = 100,

        .energy_for_birth = 50,
        .energy_for_tick = 0.0015,
    };

    return c;
}

#define EVM(id_v, var_name, val, min_v, max_v) \
    {.group = 10, .id = id_v, .name = var_name, .var = val, .min = min_v, .max = max_v}

ExperimentVarsDeclare MainExperiment::experimentVars() {
    return {
        EVM(1, "Стоимость 1 тика жизни (фикс.)",        &conf().energy_for_tick,   0, 10),
        EVM(2, "После какого тика стоимость динамична", &conf().start_tick_c,      1, 1000000),
        EVM(12,"Старение",                              &olding,                   0, 1),
        EVM(3, "Стоимость 1 тика жизни",                &conf().c_tick,            0, 10),
        EVM(4, "Стоимость 1 нейрона в мозге",           &conf().c_neurons,         0, 10),
        EVM(5, "Стоимость 1 синапса в мозге",           &conf().c_synapses,        0, 10),
        EVM(6, "Стоимость 1 спайка в мозге",            &conf().c_spike,           0, 10),
        ExperimentVarDeclare::Separator(),
        EVM(7, "Начальная энергия прародителей",        &conf().first_init_energy, 1, 10000),
        EVM(8, "Начальная энергия детей",               &conf().init_energy,       1, 10000),
        EVM(9, "Энергия при которой рожают",            &conf().when_birth_energy, 1, 10000),
        EVM(10,"Энергия потраченная на рождение",       &conf().energy_for_birth,  1, 10000),
        EVM(11,"Энергия в еде",                         &conf().energy_from_food,  0, 1000),
        EVM(13,"Энергии отнимается от красного кружка", &conf().red_circle_energy, 0, 100),
    };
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
                      + spike_cost;
            if (ctx.tick_i > conf().start_tick_c && olding)
                cost += age_cost;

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
