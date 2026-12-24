#include <AgentBody.h>
#include <QRect>
#include <RedCircle.h>
#include <WorldController.h>
#include <box2d/types.h>
#include <box2d/box2d.h>

Uuid WorldController::addAgentBody(AgentBodyConfig conf, uint64_t seed) const {
    auto bd = b2DefaultBodyDef();
    bd.type = b2_dynamicBody;
    bd.linearDamping = 1.5;
    bd.angularDamping = 4.0;
    bd.position = conf.pos;
    auto body = b2CreateBody(storage_.getWorldId(), &bd);

    auto sd = b2DefaultShapeDef();
    sd.density = 1;
    sd.enableContactEvents = true;
    sd.material.friction = 0;
    auto c = b2Circle{{}, 0.3};
    b2CreateCircleShape(body, &sd, &c);

    auto *world_obj = new WorldObject(QColorConstants::Green, body, collector_);
    b2Body_SetUserData(body, world_obj);
    auto id = storage_.putObject(world_obj);

    auto *agent_body = new AgentBody(conf, seed);
    storage_.putAgentBody(agent_body, id);


    world_obj->init(id, EntityKind::AGENT_BODY);
    agent_body->init(id, &getter_, executor_, &collector_);

    return id;
}

Uuid WorldController::addObstacle(QPointF pos, QRectF rect, QColor color) const {
    auto bd = b2DefaultBodyDef();
    bd.type = b2_staticBody;
    bd.position = {static_cast<float>(pos.x()), static_cast<float>(pos.y())};
    auto body = b2CreateBody(storage_.getWorldId(), &bd);

    auto sd = b2DefaultShapeDef();
    sd.isSensor = false;
    auto poly = b2MakeBox(rect.width()/2, rect.height()/2);
    b2CreatePolygonShape(body, &sd, &poly);

    auto obj = new WorldObject(color, body, collector_);
    auto id = storage_.putObject(obj);

    obj->init(id, EntityKind::NONE);

    b2Body_SetUserData(body, obj);

    return id;
}

Uuid WorldController::addFood(QPointF pos) const {
    auto bd = b2DefaultBodyDef();
    bd.type = b2_staticBody;
    bd.position = {static_cast<float>(pos.x()), static_cast<float>(pos.y())};

    auto body = b2CreateBody(storage_.getWorldId(), &bd);

    auto sd = b2DefaultShapeDef();
    sd.isSensor = false;
    sd.density = 1;
    sd.enableContactEvents = true;
    auto c = b2Circle{{}, 0.1};
    b2CreateCircleShape(body, &sd, &c);

    auto *obj = new WorldObject(QColorConstants::DarkYellow, body, collector_);
    auto id = storage_.putObject(obj);
    b2Body_SetUserData(body, obj);

    auto *food = new Food();
    storage_.putFood(food, id);

    obj->init(id, EntityKind::FOOD);
    food->init(id, &getter_, executor_, &collector_);

    return id;
}

Uuid WorldController::addRedCircle(QPointF pos, double r) const {
    auto bd = b2DefaultBodyDef();
    bd.type = b2_staticBody;
    bd.position = {static_cast<float>(pos.x()), static_cast<float>(pos.y())};

    auto body = b2CreateBody(storage_.getWorldId(), &bd);

    auto sd = b2DefaultShapeDef();
    sd.isSensor = false;
    sd.density = 0;
    sd.enableContactEvents = true;
    auto c = b2Circle{{}, static_cast<float>(r)};
    b2CreateCircleShape(body, &sd, &c);

    auto *obj = new WorldObject(QColorConstants::Red, body, collector_);
    auto id = storage_.putObject(obj);
    b2Body_SetUserData(body, obj);

    auto *circle = new RedCircle;
    storage_.putCircle(circle, id);

    obj->init(id, EntityKind::RED_CIRCLE);
    circle->init(id, &getter_, executor_, &collector_);

    return id;
}

void WorldController::remove(const Uuid &id) {
    // delete from ui
    collector_.onRemove(id);

    auto *obj = storage_.getObject(id);

    switch (obj->getEntityKind()) {
        case EntityKind::NONE: // obs
            break;
        case EntityKind::AGENT_BODY: {
            auto *agentbody = storage_.getAgentBody(id);
            storage_.removeAgentBody(id);
            delete agentbody;
            break;
        }
        case EntityKind::RED_CIRCLE: {
            auto *circle = storage_.getCircle(id);
            storage_.removeCircle(id);
            delete circle;
            break;
        }
        case EntityKind::FOOD: {
            auto *food = storage_.getFood(id);
            storage_.removeFood(id);
            delete food;
            break;
        }
    }
    storage_.removeObject(id);

    // delete b2box body
    b2DestroyBody(obj->getBodyId());

    // delete obj
    delete obj;
}

void WorldController::setVel(const Uuid &id, b2Vec2 direction) const {
    const auto obj = storage_.getObject(id);
    const auto body = obj->getBodyId();

    const b2Vec2 world = b2RotateVector(b2Body_GetRotation(body), direction); // body frame -> world

    constexpr double force_coef = 1;
    b2Body_ApplyForceToCenter(body, world * force_coef, true);
}

void WorldController::rotate(const Uuid &id, const double torque) const {
    const auto obj = storage_.getObject(id);

    constexpr double rot_coef = 1;

    b2Body_ApplyTorque(
        obj->getBodyId(),
        static_cast<float>(torque) * rot_coef,
        true
    );
}
