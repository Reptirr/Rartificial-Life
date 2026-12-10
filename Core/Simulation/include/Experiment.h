#pragma once
#include <Model.h>
#include <WorldEntity.h>

#include "ChartType.h"

class World;
class Simulation;
class SimulationController;
class WorldController;
class SimulationStorage;

struct TickContext {
    int tick_i{};

    Simulation *simulation{};
    World *world{};

    SimulationController *sim_controller{};

    SimulationStorage *sim_storage{};
};

// interface
class Experiment {
public:
    virtual void onCollision(WorldEntity *entity1, WorldEntity *entity2) {}

    virtual void preFirstTick(TickContext &ctx) {}
    virtual void onTick(TickContext &ctx) = 0;

    virtual SimulationDef simDef() = 0;
    

    virtual my::unordered_map<ChartType, QList<QPointF>> newStatistics() = 0;

    virtual ~Experiment() = default;
};