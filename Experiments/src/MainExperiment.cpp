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
#include <numeric>
#include <numbers>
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
                auto *agentbody = ctx_->world->getStorage()->getAgentBody(entity1->getId());
                agentbody->getEnergy() -= conf().energy_for_red_circle;

                statistics_.redCircleVictim(ctx_->tick_i, conf().energy_for_red_circle);
            }
        }
    };
}

void MainExperiment::eatFood(Uuid agent_id, Uuid food_id) {
    auto *agentbody = ctx_->world->getStorage()->getAgentBody(agent_id);

    agentbody->getEnergy() += conf().energy_from_food;
    ctx_->world->remove(food_id);

    statistics_.foodEaten(ctx_->tick_i, agent_id, food_id);
}

GenomeRngConfig MainExperiment::rng_config() {
    return {

    };
}

AgentDef MainExperiment::agent_def() {
    auto agent_def = AgentDef{
        .agent_body_config = {
            .pos = randPosInRect(conf().agents_rect),

            .rays = 12,
            .fov = std::numbers::pi/2, // 90

            .touch_points = 8,
            .min_force = 0.001,
            .max_force = 100,

            .move_dirs = 8
        },
        .agent_config = {
            .genome = GenomeRandomizer::randomizing(ctx_->rng.randSeed()),
        }
    };

    return agent_def;
}

MainConfig &MainExperiment::conf() {
    static MainConfig c = {
        .init_agents = 500,
        .init_food = 1000,
        .min_food = 500,
        .init_red_circles = 3,

        .space_rect       = QRectF(-40, -40, 80, 80),
        .food_rect        = QRectF(-35, -35, 70, 70),
        .red_circles_rect = QRectF(-20, -20, 40, 40),
        .agents_rect      = QRectF(-30, -30, 60, 60),

        .start_tick_c = 100000,
        .c_neurons = 0.00005,
        .c_synapses = 0.00003,
        .c_tick = 0.00000003,
        .c_spike = 0.0000005,

        .first_init_energy = 99,
        .init_energy = 40,
        .energy_from_food = 10,
        .when_birth_energy = 100,

        // x, y, width, height
        .energy_for_birth = 50,
        .energy_for_tick = 0.0015,
        .energy_for_red_circle = 20,
    };

    return c;
}

SimulationDef MainExperiment::simDef() {
    return {
        .experiment = this,
        .need_tps = -1,
        .dt = 0.005,
    };
}

#define EVN(var_name, val, min_v, max_v) \
    {.name = var_name, .var = val, .min = min_v, .max = max_v}

#define EV(var_name, val) \
    {.name = var_name, .var = val}

ExperimentVarsDeclare MainExperiment::experimentVars() {
    return {
        EVN("Начальное количество агентов",    25,         1,700),
        EVN("Начальное количество еды",        1000,       1,10000),
        EVN("Минимум еды",                     500,        1,10000),
        EVN("Количество красных кружков",      5,          1,100),
        ExperimentVarDeclare::Separator(),
        EVN("Стоимость 1 тика жизни (фикс.)",  0.0015,     0,1),
        EVN("Стоимость 1 тика жизни",          0.00000003, 0,1),
        ExperimentVarDeclare::Separator(),
        EVN("Начальная энергия прародителей",  99.0,       1,1000),
        EVN("Начальная энергия детей",         40.0,       1,1000),
        EVN("Энергия при которой рожают",      100.0,      1,1000),
        EVN("Энергия потраченная на рождение", 50.0,       1,1000),
    };
}

void MainExperiment::setVars(std::vector<ExperimentVar> vars) {
    conf().init_agents = my::get<int>(vars[0]);
    conf().init_food = my::get<int>(vars[1]);
    conf().min_food = my::get<int>(vars[2]);
    conf().init_red_circles = my::get<int>(vars[3]);

    conf().energy_for_tick = my::get<double>(vars[4]);
    conf().c_tick = my::get<double>(vars[5]);

    conf().first_init_energy = my::get<double>(vars[6]);
    conf().init_energy = my::get<double>(vars[7]);
    conf().when_birth_energy = my::get<double>(vars[8]);
    conf().energy_for_birth = my::get<double>(vars[9]);
}

void MainExperiment::preFirstTick(TickContext &ctx) {
    Experiment::preFirstTick(ctx);

    // создаем начальных агентов
    for (int i = 0; i < conf().init_agents; i++) {
        auto a = agent_def();
        auto id = spawnAgent(a);
        ctx_->world->getStorage()->getAgentBody(id)->getEnergy() = conf().first_init_energy;
        ctx.world->getStorage()->getAgentBody(id)->setMaxEnergy(conf().when_birth_energy);
    }


    // создаем начальную еду для популяции
    if (ctx.world->getStorage()->getFood().size() < conf().min_food)
        for (int i = 0; i < conf().init_food; i++) {
            spawnFood(randQPointInRect(conf().food_rect));
        }

    // создаем красные кружки
    if (numbers == 0) {
        for (int i = 0; i < conf().init_red_circles; i++) {
            ctx.world->getController()->addRedCircle(randQPointInRect(conf().red_circles_rect), 0.1);
        }
    }

    // создаём границы карты
    auto create_obs = [&](QRectF rect) {
        ctx.world->addObstacle(rect.center(), rect, Qt::cyan);
    };
    auto rect = conf().space_rect;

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
        } else {
            const double n_cnt = agent->getCommonNeurons();
            const double s_cnt = agent->getBrain()->getStorage().synapseCount();
            const double age   = agent->getTicks();
            const uint spikes  = agent->getBrain()->getSpikes();

            const double neurons_cost  = conf().c_neurons  * n_cnt;
            const double synapses_cost = conf().c_synapses * s_cnt;
            const double age_cost      = conf().c_tick     * age;
            const double spike_cost    = conf().c_spike    * spikes;

            auto cost = conf().energy_for_tick
                            + neurons_cost
                            + synapses_cost
                            + age_cost
                            + spike_cost;

            agentbody->getEnergy() -= cost;

            if (age > cost_log_.max_age) cost_log_.max_agent = agent_id;

            // log
            cost_log_.neurons_n     += n_cnt;
            cost_log_.synapses_n    += s_cnt;
            cost_log_.spikes_n      += spikes;
            cost_log_.base_cost     += conf().energy_for_tick;
            cost_log_.neurons_cost  += neurons_cost;
            cost_log_.synapses_cost += synapses_cost;
            cost_log_.age_cost      += age_cost;
            cost_log_.spikes_cost   += spike_cost;
            cost_log_.max_age        = std::max(cost_log_.max_age, age);
            cost_log_.agent_ticks++;
        }

        agentbody->onUpdate();
    }

    for (auto id : deaths) {
        deathAgent(id);
    }
    for (auto agent_id : births) {
        auto child_id = spawnAgent(agent_id); // from parent
        ctx.world->getStorage()->getAgentBody(child_id)->getEnergy() = conf().init_energy;
        ctx.world->getStorage()->getAgentBody(child_id)->setMaxEnergy(conf().when_birth_energy);

        ctx.world->getStorage()->getAgentBody(agent_id)->getEnergy() -= conf().energy_for_birth;
    }


    // food create
    if (ctx.world->getStorage()->getFood().size() < conf().min_food) {
        spawnFood(randQPointInRect(conf().food_rect));
    }

    // снимки состояния собираются раз в stat_bucket тиков.
    const int current_tick_count = ctx.tick_i + 1;
    if (current_tick_count % stat_bucket == 0) {
        collectStatistics(ctx);
        statistics_.advanceTo(current_tick_count);

        // cost log
        if (cost_log_.agent_ticks > 0) {
            const double a = cost_log_.agent_ticks;
            const double base  = cost_log_.base_cost / a;
            const double brain = (cost_log_.neurons_cost + cost_log_.synapses_cost + cost_log_.age_cost + cost_log_.spikes_cost) / a;
            const double total = base + brain;

            std::cout << "[cost] tick=" << current_tick_count
                      << " | avg neurons=" << cost_log_.neurons_n / a
                      << " synapses=" << cost_log_.synapses_n / a
                      << " spikes=" << cost_log_.spikes_n / a
                      << " | per tick: base=" << base
                      << " neu=" << cost_log_.neurons_cost / a
                      << " syn=" << cost_log_.synapses_cost / a
                      << " spi=" << cost_log_.spikes_cost / a
                      << " age=" << cost_log_.age_cost / a
                      << " total=" << total
                      << " | max_age=" << cost_log_.max_age
                      << " max_agent=" << cost_log_.max_agent.toString()
                      << std::endl;
        }
        cost_log_.reset();
    }

    // agent fallback
    if (ctx.sim_storage->agents().empty()) {
        std::cout << numbers << "ll" << std::endl;
        numbers++;
        preFirstTick(ctx);
    }
}