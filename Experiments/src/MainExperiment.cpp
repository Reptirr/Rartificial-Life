#include <AgentBody.h>
#include <GenomeRandomizer.h>
#include <MainExperiment.h>
#include <SimulationController.h>
#include <World.h>
#include <WorldStorage.h>

std::map<CollisionListenerWant, std::function<void(WorldEntity *, WorldEntity *)>> MainExperiment::listeners() {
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

AgentDef MainExperiment::agent_def() {
    auto agent_def = AgentDef{
        .agent_body_config = {
            .pos = randPosInRect(conf().agents_rect),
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
        .init_food = 1100,
        .min_food = 300,
        .init_red_circles = 50,

        .food_rect        = QRectF(-50, -50, 100, 100),
        .red_circles_rect = QRectF(-25, -50, 50, 100),
        .agents_rect      = QRectF(-50, -50, 100, 100),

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

void MainExperiment::spawnFood(QPointF pos) {
    auto id = ctx_->world->addFood(pos);

    statistics_.foodSpawned(ctx_->tick_i, id);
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

b2Pos MainExperiment::randPosInRect(const QRectF &rect) {
    return {
        Rng::randFloat(rect.left(), rect.right()),
        Rng::randFloat(rect.top(), rect.bottom())
    };
}

QPointF MainExperiment::randQPointInRect(const QRectF &rect) {
    return {
        Rng::randReal(rect.left(), rect.right()),
        Rng::randReal(rect.top(), rect.bottom())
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

    auto a = agent_def();
    a.agent_body_config.pos = {-49.1, -49.1};
    spawnAgent(a);

    ctx.world->getController()->addRedCircle({-48.5, -48.5}, 0.1);
    ctx.world->getController()->addRedCircle({-48.5, -49.5}, 0.1);
    ctx.world->getController()->addRedCircle({-49.5, -48.5}, 0.1);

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
        spawnFood(randQPointInRect(conf().food_rect));
    }

    // agent fallback
    if (ctx.sim_storage->agents().empty()) {
        std::cout << numbers << "ll" << std::endl;
        numbers++;
        preFirstTick(ctx);
    }
}

my::unordered_map<ChartType, QList<QPointF>> MainExperiment::newStatistics() {
    return statistics_.news(ctx_->tick_i);
}