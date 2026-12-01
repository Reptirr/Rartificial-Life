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

                eatFood(entity1->getId(), entity2->getId());
            }
        }
    };
}

AgentDef MainExperiment::agent_def() {
    auto agent_def = AgentDef{
        .agent_body_config = {
            .pos = {Rng::randFloat(-50, 50), Rng::randFloat(-10, 10)},
            .rays = 100,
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

void MainExperiment::spawnFood(QPointF pos) {
    auto id = ctx_->world->addFood(pos);

    statistics_.foodSpawned(ctx_->tick_i, id, pos.x(), pos.y());
}

void MainExperiment::eatFood(Uuid agent_id, Uuid food_id) {
    auto *agentbody = ctx_->world->getStorage()->getAgentBody(agent_id);

    agentbody->getEnergy() += conf().energy_from_food;
    ctx_->world->remove(food_id);

    statistics_.foodEaten(ctx_->tick_i, agent_id, food_id);
}

void MainExperiment::spawnAgent(AgentDef def) {
    auto id = ctx_->sim_controller->createAgent(def);

    statistics_.agentBorn(ctx_->tick_i, id, {}, ctx_->sim_storage->getAgent(id)->getBrain()->getStorage().proteins().size());
}

Uuid MainExperiment::spawnAgent(Uuid parent_id) {
    auto id = ctx_->sim_controller->createAgent(parent_id);
    statistics_.agentBorn(ctx_->tick_i, id, parent_id, ctx_->sim_storage->getAgent(id)->getBrain()->getStorage().proteins().size());
    return id;
}

void MainExperiment::deathAgent(Uuid agent_id) {
    ctx_->sim_controller->deleteAgent(agent_id);

    statistics_.agentDied(ctx_->tick_i, agent_id);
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
    if (numbers == 0) {
        auto conf_ = conf();

        /*
        .init_agents = 5,
        .init_food = 1200,
        .min_food = 500,
        .init_energy = 60,
        .energy_from_food = 10,
        .when_birth_energy = 100,
        .energy_for_birth = 50,
        .energy_for_tick = 0.03
         */

        statistics_.config("init_agents", conf_.init_agents);
        statistics_.config("init_food", conf_.init_food);
        statistics_.config("min_food", conf_.min_food);
        statistics_.config("init_energy", conf_.init_energy);
        statistics_.config("energy_from_food", conf_.energy_from_food);
        statistics_.config("when_birth_energy", conf_.when_birth_energy);
        statistics_.config("energy_for_birth", conf_.energy_for_birth);
        statistics_.config("energy_for_tick", conf_.energy_for_tick);
    }

    ctx_ = &ctx;

    // создаем начальных агентов
    for (int i = 0; i < conf().init_agents; i++) {
        auto a = agent_def();
        spawnAgent(a);
    }


    // создаем начальную еду для популяции
    if (ctx.world->getStorage()->getFood().size() < conf().min_food)
        for (int i = 0; i < conf().init_food; i++) {
            spawnFood({Rng::randReal(-50, 50), Rng::randReal(-50, 50)});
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
        spawnFood({Rng::randReal(-50, 50), Rng::randReal(-10, 10)});
    }

    // agent fallback
    if (ctx.sim_storage->agents().empty()) {
        std::cout << numbers << "ll" << std::endl;
        numbers++;
        preFirstTick(ctx);
    }
}
