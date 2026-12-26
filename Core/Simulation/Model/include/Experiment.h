#pragma once

#include <WorldEntity.h>
#include <compare>
#include <ExperimentVar.h>
#include <functional>
#include <map>
#include <Statistics.h>
#include <RandomGenerator.h>
#include <box2d/types.h>
#include <QRectF>

struct AgentDef;
class World;
class Simulation;
class SimulationController;
class WorldController;
class SimulationStorage;

struct TickContext {
    int tick_i{};

    RngObject rng;

    Simulation *simulation{};
    World *world{};

    SimulationController *sim_controller{};

    SimulationStorage *sim_storage{};
};

struct CollisionListenerWant {
    EntityKind kind1{};
    EntityKind kind2{};

    auto operator<=>(const CollisionListenerWant&) const = default;
};

// interface
class Experiment {
protected:
    using CollisionCallback = std::function<void(WorldEntity *, WorldEntity *)>;
    using CollisionListeners = std::map<CollisionListenerWant, CollisionCallback>;

    TickContext *ctx_{};
    Statistics statistics_;

    virtual CollisionListeners collisionListeners() {
        return {};
    }

    void bindContext(TickContext &ctx);
    TickContext &context();

    Uuid spawnFood(QPointF pos) const;

    Uuid spawnAgent(AgentDef def);
    Uuid spawnAgent(Uuid parent_id);
    void deathAgent(Uuid agent_id);

    void collectStatistics(TickContext &ctx);

    b2Pos randPosInRect(const QRectF &rect);
    QPointF randQPointInRect(const QRectF &rect) const;

protected:
    void eatFood(Uuid agent_id, Uuid food_id, double energy_from_food);

public:
    virtual void onCollision(WorldEntity *entity1, WorldEntity *entity2);

    virtual ExperimentVarsDeclare experimentVars() { return {}; }
    virtual void setVars(std::vector<ExperimentVar>) {}

    virtual void preFirstTick(TickContext &ctx);
    virtual void onTick(TickContext &ctx) = 0;

    virtual my::unordered_map<ChartType, QList<QPointF>> newStatistics();

    virtual ~Experiment() = default;
};