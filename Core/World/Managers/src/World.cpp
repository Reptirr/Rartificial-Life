#include <my_assert.h>
#include <World.h>
#include <WorldController.h>
#include <WorldObject.h>
#include <WorldStorage.h>
#include <box2d/box2d.h>
#include <box2d/types.h>

World::World(double dt): dt_(dt) {
    auto wd = b2DefaultWorldDef();
    wd.gravity = {};
    wd.enableContinuous = true;
    auto world_id = b2CreateWorld(&wd);

    storage_ = std::make_unique<WorldStorage>(world_id);
    executor_ = std::make_unique<WorldExecutor>();
    controller_ = std::make_unique<WorldController>(*storage_, data_collector_, executor_.get(), dt);
    executor_->init(storage_.get(), controller_.get());
}

void World::tick() {
    b2World_Step(storage_->getWorldId(), dt_, 4);

    auto body_events = b2World_GetBodyEvents(storage_->getWorldId());
    for (int i = 0; i < body_events.moveCount; i++) {
        auto event = body_events.moveEvents[i];
        auto *obj = static_cast<WorldObject *>(b2Body_GetUserData(event.bodyId));
        my_assert(obj != nullptr);

        obj->onUpdate();
    }

    auto contact_events = b2World_GetContactEvents(storage_->getWorldId());
    for (int i = 0; i < contact_events.beginCount; i++) {
        auto event = contact_events.beginEvents[i];

        // Обработчик предыдущего контакта мог удалить одну из фигур
        // (например, агент съел еду). В буфере Box2D при этом могут
        // оставаться события, содержащие уже недействительные shapeId.
        if (!b2Shape_IsValid(event.shapeIdA) || !b2Shape_IsValid(event.shapeIdB))
            continue;

        auto body1 = b2Shape_GetBody(event.shapeIdA);
        auto body2 = b2Shape_GetBody(event.shapeIdB);

        auto *obj1 = static_cast<WorldObject *>(b2Body_GetUserData(body1));
        auto *obj2 = static_cast<WorldObject *>(b2Body_GetUserData(body2));

        auto *entity1 = storage_->getEntity(obj1->getThisId());
        auto *entity2 = storage_->getEntity(obj2->getThisId());

        if (entity1 && entity2) {
            entity1->onCollision(entity2);
            entity2->onCollision(entity1);

            collision_listener_(entity1, entity2);
        }
    }

    executor_->apply(); // moves
}

Uuid World::addAgentBody(const AgentBodyConfig &conf) const {
    return controller_->addAgentBody(conf);
}

Uuid World::addObstacle(QPointF pos, QRectF rect, QColor color) const {
    return controller_->addObstacle(pos, rect, color);
}

Uuid World::addFood(QPointF pos) const {
    return controller_->addFood(pos);
}

void World::remove(const Uuid &uuid) const {
    controller_->remove(uuid);
}

const WorldStorage * World::getStorage() const {
    return storage_.get();
}

const WorldController * World::getController() const {
    return controller_.get();
}

void World::setCollisionListener(std::function<void(WorldEntity *, WorldEntity *)> listener) {
    collision_listener_ = listener;
}

void World::setCreateConsumer(const IdConsumer &cons) {
    data_collector_.setCreateConsumer(cons);
}

void World::setUpdateConsumer(const IdConsumer &cons) {
    data_collector_.setUpdateConsumer(cons);
}

void World::setRemoveConsumer(const IdConsumer &cons) {
    data_collector_.setRemoveConsumer(cons);
}
