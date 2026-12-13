#include <AgentBody.h>
#include <my_assert.h>
#include <qcolor.h>
#include <QPolygonF>
#include <SenseGetter.h>
#include <box2d/box2d.h>


std::vector<QLineF> SenseGetter::polygonEdges(const QPolygonF &poly) const {
    std::vector<QLineF> edges;
    int n = poly.size();
    if (n < 2) return edges;

    // QPolygonF может быть уже "замкнут" (последняя точка == первая)
    if (poly.isClosed()) --n;

    edges.reserve(n);
    for (int i = 0; i < n; ++i)
        edges.emplace_back(poly[i], poly[(i + 1) % n]);

    return edges;
}

QPointF SenseGetter::pointByAzimuth(const QPointF from, const double azimuth, const double dist) {
    return {
        from.x() + std::cos(azimuth) * dist,
        from.y() + std::sin(azimuth) * dist
    };
}

QLineF SenseGetter::rayByAzimuth(QPointF from, const double azimuth, const double dist) {
    return {
        from,
        pointByAzimuth(from, azimuth, dist)
    };
}


std::vector<QColor> SenseGetter::getVision(
    const Uuid &id,
    double fov,
    int rays,
    float maxDist,
    QColor default_color,
    const Uuid &exclude_obj
) const {
    std::vector<QColor> res;

    if (rays <= 0 || fov <= 0.0 || maxDist <= 0.0f)
        return res;

    res.reserve(rays);

    auto *object = storage_.getObject(id);
    const auto bodyId = object->getBodyId();

    const auto from = b2Body_GetPosition(bodyId);
    const auto rotation = b2Body_GetRotation(bodyId);

    const auto forward = b2Rot_GetXAxis(rotation);
    const auto side = b2Rot_GetYAxis(rotation);

    const double ray_angle = fov / rays;

    for (int i = 0; i < rays; i++) {
        const float angle = static_cast<float>(
            -fov / 2.0 + ray_angle * (i + 0.5)
        );

        const float c = std::cos(angle);
        const float s = std::sin(angle);

        // направление луча в мировых координатах
        b2Vec2 dir = {
            .x = forward.x * c + side.x * s,
            .y = forward.y * c + side.y * s
        };

        b2Vec2 translation = {
            .x = dir.x * maxDist,
            .y = dir.y * maxDist
        };

        auto hit = b2World_CastRayClosest(
            storage_.getWorldId(),
            from,
            translation,
            b2DefaultQueryFilter()
        );

        WorldObject *obj{};

        if (hit.hit) {
            auto body = b2Shape_GetBody(hit.shapeId);
            obj = static_cast<WorldObject *>(
                b2Body_GetUserData(body)
            );
            my_assert(obj != nullptr);
        }

        res.push_back(obj ? obj->getColor() : default_color);
    }

    return res;
}

std::vector<double> SenseGetter::getTouch(const Uuid &id, int num, double zero_force, double one_force) const {
    auto *obj = storage_.getObject(id);

    int capacity = b2Body_GetContactCapacity(obj->getBodyId()); // maybe max
    std::vector<b2ContactData> contacts(capacity);
    int counts = b2Body_GetContactData(obj->getBodyId(), contacts.data(), capacity);

    // angle init
    std::vector<double> forces(num);
    double angle_step = 2*std::numbers::pi / num;
    double body_angle = b2Rot_GetAngle(b2Body_GetRotation(obj->getBodyId())); // sensors rotate with body

    // contacts
    for (int i = 0; i < counts; i++) {
        auto &contact = contacts[i];
        auto &manifold = contact.manifold;

        my_assert(contact.manifold.pointCount == 1); // for circle there is only 1 point

        if (manifold.points[0].separation > 0) continue;

        auto bodyA = b2Shape_GetBody(contact.shapeIdA);
        auto bodyB = b2Shape_GetBody(contact.shapeIdB);
        my_assert(b2Body_GetUserData(bodyA));
        my_assert(b2Body_GetUserData(bodyB));

        auto *objA = static_cast<WorldObject *>(b2Body_GetUserData(bodyA));
        auto *objB = static_cast<WorldObject *>(b2Body_GetUserData(bodyB));

        // angle
        b2Vec2 by_agent_normal{};
        if (objA == obj) {
            by_agent_normal = manifold.normal;
        } else if (objB == obj) {
            by_agent_normal = -manifold.normal;
        } else my_assert(false);

        double angle = std::atan2(by_agent_normal.y, by_agent_normal.x) - body_angle;

        // measure force index
        int force_i = static_cast<int>(std::lround(angle / angle_step)); // nearest sensor
        force_i = ((force_i % num) + num) % num; // wrap to [0, num)

        // force
        double force = manifold.points[0].totalNormalImpulse / dt_;
        double intens = 0;
        if (force > zero_force) {
            intens = std::log(force / zero_force) / std::log(one_force / zero_force);
            intens = std::min(intens, 1.0);
        }

        forces[force_i] += intens;
    }

    // headwind imitation
    b2Vec2 vel = b2Body_GetLinearVelocity(obj->getBodyId());
    double speed = b2Length(vel);
    if (speed > 1e-6) {
        double move_angle = std::atan2(vel.y, vel.x) - body_angle; // movement direction in body frame
        double wind = std::min(speed / 3.0, 1.0);
        wind = wind * wind * 0.2; // v^2 like real drag, gain keeps it weaker than a real hit

        for (int s = 0; s < num; s++) {
            double d = std::remainder(s * angle_step - move_angle, 2*std::numbers::pi); // [-pi, pi]
            forces[s] += wind * std::max(0.0, std::cos(d));
        }
    }

    for (auto &f : forces) f = std::min(f, 1.0); // several contacts can sum above 1

    return forces;
}
