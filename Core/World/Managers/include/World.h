#pragma once
#include <memory>
#include <WorldDataCollector.h>
#include <Uuid.h>
#include <WorldEntity.h>


class QColor;
class QRectF;
class QPointF;
class WorldExecutor;
class WorldController;
class WorldStorage;
struct AgentBodyConfig;

class World {

    std::unique_ptr<WorldStorage> storage_;
    std::unique_ptr<WorldController> controller_;
    std::unique_ptr<WorldExecutor> executor_;
    WorldDataCollector data_collector_;

    double dt_{};

    std::function<void(WorldEntity *, WorldEntity *)> collision_listener_;

public:
    explicit World(double dt);

    void tick();

    Uuid addAgentBody(const AgentBodyConfig &conf, uint64_t seed) const;
    Uuid addObstacle(QPointF pos, QRectF rect, QColor color) const;
    Uuid addFood(QPointF pos) const;

    void remove(const Uuid &uuid) const;

    const WorldStorage *getStorage() const;
    const WorldController *getController() const;

    void setCollisionListener(std::function<void(WorldEntity *, WorldEntity *)> listener);

    // data collector
    void setCreateConsumer(const IdConsumer &cons);
    void setUpdateConsumer(const IdConsumer &cons);
    void setRemoveConsumer(const IdConsumer &cons);

    ~World();
};
