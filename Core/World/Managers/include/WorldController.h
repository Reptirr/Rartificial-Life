#pragma once

#include <SenseGetter.h>
#include <../../../Simulation/Managers/include/SimulationController.h>
#include <WorldExecutor.h>
#include <WorldStorage.h>
#include <box2d/box2d.h>
#include <Uuid.h>

class AgentLifeController;
class QRectF;

class WorldController {
    WorldStorage &storage_;
    SenseGetter getter_;
    WorldDataCollector &collector_;
    WorldExecutor *executor_{};
    double dt_{};


public:
    explicit WorldController(WorldStorage &storage, WorldDataCollector &collector, WorldExecutor *executor, const double dt)
        : storage_(storage), getter_(storage, dt), collector_(collector), executor_(executor), dt_(dt) {

    }

    // adders
    Uuid addAgentBody(AgentBodyConfig conf, uint64_t seed) const;
    Uuid addObstacle(QPointF, QRectF rect, QColor color) const;
    Uuid addFood(QPointF) const;
    Uuid addRedCircle(QPointF, double r) const;

    // changers
    void remove(const Uuid &id);
    void setVel(const Uuid& id, b2Vec2 direction) const;
    void rotate(const Uuid& id, const double torque) const;
};
