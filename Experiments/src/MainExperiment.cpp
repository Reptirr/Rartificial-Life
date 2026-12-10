#include <AgentBody.h>
#include <GenomeRandomizer.h>
#include <MainExperiment.h>
#include <SimulationController.h>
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
        .init_proteins = 10,
        .init_genblocks = 3,

        .proteins_min_neurons = 5,
        .protein_max_neurons = 50,

        .move_proteins_per_genblock = 3,
        .avoid_proteins_per_genblock = 3,
    };
}

AgentDef MainExperiment::agent_def() {
    auto agent_def = AgentDef{
        .agent_body_config = {
            .pos = randPosInRect(conf().agents_rect),
            .rays = 50,
            .fov = std::numbers::pi/2, // 90

            .move_dirs = 10
        },
        .agent_config = {
            .genome = GenomeRandomizer::randomizing(rng_config()),
        }
    };

    return agent_def;
}

MainConfig MainExperiment::conf() {
    return {
        .init_agents = 50,
        .init_food = 700,
        .min_food = 100,
        .init_red_circles = 3,

        .space_rect       = QRectF(-20, -20, 40, 40),
        .food_rect        = QRectF(-20, -20, 40, 40),
        .red_circles_rect = QRectF(-20, -20, 40, 40),
        .agents_rect      = QRectF(-20, -20, 40, 40),

        .init_energy = 40,
        .energy_from_food = 10,
        .when_birth_energy = 100,

        // x, y, width, height
        .energy_for_birth = 50,
        .energy_for_tick = 0.0067,
        .energy_for_red_circle = 20,
    };
}

SimulationDef MainExperiment::simDef() {
    return {
        .experiment = this,
        .need_tps = -1,
        .dt = 0.005,
    };
}

void MainExperiment::preFirstTick(TickContext &ctx) {
    Experiment::preFirstTick(ctx);

    // создаем начальных агентов
    for (int i = 0; i < conf().init_agents; i++) {
        auto a = agent_def();
        spawnAgent(a);
    }


    // создаем начальную еду для популяции
    if (ctx.world->getStorage()->getFood().size() < conf().min_food)
        for (int i = 0; i < conf().init_food; i++) {
            spawnFood(randQPointInRect(conf().food_rect));
        }

    // создаем красные кружки
    if (numbers == 0) {
        for (int i = 0; i < conf().init_red_circles; i++) {
            ctx.world->getController()->addRedCircle(
                randQPointInRect(conf().red_circles_rect), 0.1);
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
            agentbody->getEnergy() -= conf().energy_for_tick;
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
    }

    // agent fallback
    if (ctx.sim_storage->agents().empty()) {
        std::cout << numbers << "ll" << std::endl;
        numbers++;
        preFirstTick(ctx);
    }
}