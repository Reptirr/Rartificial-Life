#include <AgentBody.h>
#include <GenomeRandomizer.h>
#include <MainExperiment.h>
#include <SimulationController.h>
#include <Synaps.h>
#include <World.h>
#include <WorldStorage.h>

#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>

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

void MainExperiment::spawnFood(QPointF pos) {
    ctx_->world->addFood(pos);
}
void MainExperiment::eatFood(Uuid agent_id, Uuid food_id) {
    auto *agentbody = ctx_->world->getStorage()->getAgentBody(agent_id);

    agentbody->getEnergy() += conf().energy_from_food;
    ctx_->world->remove(food_id);

    statistics_.foodEaten(ctx_->tick_i, agent_id, food_id);
}

void MainExperiment::spawnAgent(AgentDef def) {
    auto id = ctx_->sim_controller->createAgent(def);

    // Начальные агенты существуют до первого тика симуляции.
    statistics_.agentBorn(ctx_->tick_i - 1, id);
}
Uuid MainExperiment::spawnAgent(Uuid parent_id) {
    auto id = ctx_->sim_controller->createAgent(parent_id);
    statistics_.agentBorn(ctx_->tick_i, id);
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

    // Снимки состояния собираются раз в stat_bucket тиков.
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

void MainExperiment::collectStatistics(TickContext &ctx) {
    const auto &agents = ctx.sim_storage->agents();
    auto *world_storage = ctx.world->getStorage();

    std::vector<double> energies;
    energies.reserve(agents.size());

    double proteins_sum = 0;
    double neurons_sum = 0;
    double synapses_sum = 0;
    double weight_deviation_sum = 0;
    double plastic_activity_sum = 0;
    std::size_t synapse_count = 0;

    for (const auto &[agent_id, agent] : agents) {
        energies.push_back(world_storage->getAgentBody(agent_id)->getEnergy());

        const auto &brain_storage = agent->getBrain()->getStorage();
        proteins_sum += static_cast<double>(brain_storage.proteinCount());
        neurons_sum += static_cast<double>(brain_storage.neuronCount());
        synapses_sum += static_cast<double>(brain_storage.synapseCount());

        for (const auto &[synapse_id, synapse] : brain_storage.getSynapses()) {
            (void)synapse_id;
            weight_deviation_sum += std::abs(synapse->getW() - synapse->getInitialW());
            plastic_activity_sum += synapse->getTotalAbsWeightChange();
            ++synapse_count;
        }
    }

    const double agent_count = static_cast<double>(agents.size());
    const double agent_divisor = agent_count > 0 ? agent_count : 1.0;
    const double synapse_divisor = synapse_count > 0 ? static_cast<double>(synapse_count) : 1.0;

    const double average_energy = energies.empty()
        ? 0.0
        : std::accumulate(energies.begin(), energies.end(), 0.0) / agent_count;

    double tenth_percentile_energy = 0.0;
    if (!energies.empty()) {
        std::sort(energies.begin(), energies.end());
        const double position = 0.1 * static_cast<double>(energies.size() - 1);
        const auto lower = static_cast<std::size_t>(std::floor(position));
        const auto upper = static_cast<std::size_t>(std::ceil(position));
        tenth_percentile_energy = std::lerp(
            energies[lower], energies[upper], position - static_cast<double>(lower));
    }

    const int tick = ctx.tick_i;
    statistics_.sample(ChartType::NUM_FOOD, tick,
                       static_cast<double>(world_storage->getFood().size()));
    statistics_.sample(ChartType::AVG_ENERGY, tick, average_energy);
    statistics_.sample(ChartType::P10_ENERGY, tick, tenth_percentile_energy);
    statistics_.sample(ChartType::AVG_PROTEINS, tick, proteins_sum / agent_divisor);
    statistics_.sample(ChartType::AVG_NEURONS, tick, neurons_sum / agent_divisor);
    statistics_.sample(ChartType::AVG_SYNAPSES, tick, synapses_sum / agent_divisor);
    statistics_.sample(ChartType::AVG_WEIGHT_DEVIATION, tick,
                       weight_deviation_sum / synapse_divisor);
    statistics_.sample(ChartType::AVG_PLASTIC_ACTIVITY, tick,
                       plastic_activity_sum / synapse_divisor);
}

my::unordered_map<ChartType, QList<QPointF>> MainExperiment::newStatistics() {
    return statistics_.news();
}