#include <AgentBody.h>
#include <GenomeRandomizer.h>
#include <MainExperiment.h>
#include <SimulationController.h>
#include <World.h>
#include <WorldStorage.h>

/*
 * в первые 1к тиков каждая сьеденная еда дает 2 ребенка
 * далее она дает лишь +10 к энергии
 */

std::map<CollisionListenerWant, std::function<void(WorldEntity *, WorldEntity *)>> MainExperiment::listeners() {
    return {
        {
            {EntityKind::AGENT_BODY, EntityKind::FOOD},
            [&](WorldEntity *entity1, WorldEntity *entity2) {
                auto *agentbody = ctx_->world->getStorage()->getAgentBody(entity1->getId());

                agentbody->getEnergy() += conf().energy_from_food;
                ctx_->world->remove(entity2->getId());
            }
        }
    };
}

AgentDef MainExperiment::agent_def() {
    auto agent_def = AgentDef{
        .agent_body_config = {
            .pos = {Rng::randFloat(-50, 50), Rng::randFloat(-10, 10)},
            .rays = 30,
            .fov = std::numbers::pi/2, // 90

            .move_dirs = 10
        },
        .agent_config = {
            .genome = GenomeRandomizer::randomizing(),
        }
    };

    return agent_def;
}

MainConfig MainExperiment::conf() {
    return {
        .init_agents = 5,
        .init_food = 1200,
        .min_food = 500,
        .init_energy = 60,
        .energy_from_food = 10,
        .when_birth_energy = 100,
        .energy_for_birth = 50,
        .energy_for_tick = 0.03
    };
}

void MainExperiment::onCollision(WorldEntity *entity1, WorldEntity *entity2) {
    auto kind1 = entity1->kind();
    auto kind2 = entity2->kind();

    for (auto& [want, listener] : listeners()) {
        if (kind1 == want.kind1 && kind2 == want.kind2) {
            listener(entity1, entity2);
        }
        else if (kind2 == want.kind1 && kind1 == want.kind2) {
            listener(entity2, entity1);
        }
    }
}

void MainExperiment::preFirstTick(TickContext &ctx) {
    ctx_ = &ctx;

    // создаем начальных агентов
    for (int i = 0; i < conf().init_agents; i++) {
        auto a = agent_def();
        ctx.sim_controller->createAgent(a);
    }


    // создаем начальную еду для популяции
    if (ctx.world->getStorage()->getFood().size() < conf().min_food)
        for (int i = 0; i < conf().init_food; i++) {
            ctx.world->addFood({Rng::randReal(-50, 50), Rng::randReal(-50, 50)});
        }

    // создаём границы карты

    // сверху
    ctx.world->addObstacle({0, 50}, {-50, 0, 100, 1}, QColorConstants::Cyan);

    // снизу
    ctx.world->addObstacle({0, -50}, {-50, 0, 100, 1}, QColorConstants::Cyan);

    // слева
    ctx.world->addObstacle({-50, 0}, {0, -50, 1, 100}, QColorConstants::Cyan);

    // справа
    ctx.world->addObstacle({50, 0}, {0, -50, 1, 100}, QColorConstants::Cyan);
}

void MainExperiment::onTick(TickContext &ctx) {
    // births&deaths
    std::vector<Uuid> deaths;

    for (auto &agent_id : ctx.sim_storage->agents() | std::views::keys) {
        auto *agent = ctx.sim_storage->getAgent(agent_id);
        auto *agentbody = ctx.world->getStorage()->getAgentBody(agent_id);

        if (agentbody->getEnergy() > conf().when_birth_energy) {
            auto child_id = ctx.sim_controller->createAgent(agent_id); // from parent
            ctx.world->getStorage()->getAgentBody(child_id)->getEnergy() = conf().init_energy;
            ctx.world->getStorage()->getAgentBody(child_id)->setMaxEnergy(conf().when_birth_energy);

            agentbody->getEnergy() -= conf().energy_for_birth;
        }

        if (agentbody->getEnergy() <= 0) {
            deaths.push_back(agent_id);
        } else {
            agentbody->getEnergy() -= conf().energy_for_tick;
        }

        agentbody->onUpdate();
    }

    for (auto id : deaths) {
        ctx.sim_controller->deleteAgent(id);
    }


    // food create
    if (ctx.world->getStorage()->getFood().size() < conf().min_food) {
        ctx.world->addFood({Rng::randReal(-50, 50), Rng::randReal(-10, 10)});
    }

    // agent fallback
    if (ctx.sim_storage->agents().empty()) {
        std::cout << numbers << "ll" << std::endl;
        numbers++;
        preFirstTick(ctx);
    }
}
