#include <AgentBody.h>
#include <Synaps.h>
#include <World.h>
#include <WorldStorage.h>

#include <algorithm>
#include <cmath>
#include <Experiment.h>
#include <Model.h>
#include <numeric>
#include <vector>

void Experiment::bindContext(TickContext &ctx) {
    ctx_ = &ctx;
}

TickContext &Experiment::context() {
    if (!ctx_) {
        throw std::logic_error("Experiment context is not initialized");
    }

    return *ctx_;
}

void Experiment::preFirstTick(TickContext &ctx) {
    bindContext(ctx);
}

void Experiment::onCollision(WorldEntity *entity1, WorldEntity *entity2) {
    auto kind1 = entity1->kind();
    auto kind2 = entity2->kind();

    for (auto& [want, listener] : collisionListeners()) {
        if (kind1 == want.kind1 && kind2 == want.kind2) {
            listener(entity1, entity2);
        }
        else if (kind2 == want.kind1 && kind1 == want.kind2) {
            listener(entity2, entity1);
        }
    }
}

my::unordered_map<ChartType, QList<QPointF>> Experiment::newStatistics() {
    return statistics_.news();
}

Uuid Experiment::spawnFood(QPointF pos) const {
    return ctx_->world->addFood(pos);
}

Uuid Experiment::spawnRedCircle(QPointF pos) const {
    return ctx_->world->getController()->addRedCircle(pos, 0.1);
}

Uuid Experiment::spawnAgent(AgentDef def) {
    auto id = ctx_->sim_controller->createAgent(def);

    // Начальные агенты существуют до первого тика симуляции.
    statistics_.agentBorn(ctx_->tick_i - 1, id);

    return id;
}
Uuid Experiment::spawnAgent(Uuid parent_id) {
    auto id = ctx_->sim_controller->createAgent(parent_id);
    statistics_.agentBorn(ctx_->tick_i, id);
    return id;
}
void Experiment::deathAgent(Uuid agent_id) {
    ctx_->sim_controller->deleteAgent(agent_id);

    statistics_.agentDied(ctx_->tick_i, agent_id);
}

b2Pos Experiment::randPosInRect(const QRectF &rect) {
    return {
        ctx_->rng.randFloat(rect.left(), rect.right()),
        ctx_->rng.randFloat(rect.top(), rect.bottom())
    };
}
QPointF Experiment::randQPointInRect(const QRectF &rect) const {
    return {
        ctx_->rng.randReal(rect.left(), rect.right()),
        ctx_->rng.randReal(rect.top(), rect.bottom())
    };
}

void Experiment::eatFood(Uuid agent_id, Uuid food_id, double energy_from_food) {
    auto *agentbody = ctx_->world->getStorage()->getAgentBody(agent_id);

    agentbody->getEnergy() += energy_from_food;
    ctx_->world->remove(food_id);

    statistics_.foodEaten(ctx_->tick_i, agent_id, food_id);
}

void Experiment::collectStatistics(TickContext &ctx) {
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
        std::ranges::sort(energies);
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
