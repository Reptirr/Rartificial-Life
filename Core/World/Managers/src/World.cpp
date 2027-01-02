#include <AgentBodyConfig.h>
#include <my_assert.h>
#include <QRect>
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

    // пока контакт длится, он обрабатывается каждый такт
    // сначала собираем всё: листнер может удалять тела
    std::vector<b2ContactData> contacts;
    for (const auto &[agent_id, agent_body] : storage_->getAgentBodies()) {
        const auto body = storage_->getObject(agent_id)->getBodyId();

        std::vector<b2ContactData> own(b2Body_GetContactCapacity(body));
        const int count = b2Body_GetContactData(body, own.data(), static_cast<int>(own.size()));

        for (int i = 0; i < count; i++) {
            const auto body_a = b2Shape_GetBody(own[i].shapeIdA);
            if (!B2_ID_EQUALS(body_a, body)) {
                // пара агент-агент есть в списках обоих, берём только у первого
                auto *other = static_cast<WorldObject *>(b2Body_GetUserData(body_a));
                if (other->getEntityKind() == EntityKind::AGENT_BODY) continue;
            }
            contacts.push_back(own[i]);
        }
    }

    for (const auto &contact : contacts) {
        // листнер мог удалить обьект
        if (!b2Shape_IsValid(contact.shapeIdA) || !b2Shape_IsValid(contact.shapeIdB))
            continue;

        auto body1 = b2Shape_GetBody(contact.shapeIdA);
        auto body2 = b2Shape_GetBody(contact.shapeIdB);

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

Uuid World::addAgentBody(const AgentBodyConfig &conf, uint64_t seed) const {
    return controller_->addAgentBody(conf, seed);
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

World::~World() {
    b2DestroyWorld(storage_->getWorldId());
}
