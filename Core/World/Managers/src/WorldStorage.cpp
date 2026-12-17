#include <AgentBody.h>
#include <RedCircle.h>
#include <WorldStorage.h>

WorldEntity *WorldStorage::getEntity(const Uuid &id) {
    auto *obj = getObject(id);

    switch (obj->getEntityKind()) {
        case EntityKind::NONE:
            return nullptr;
        case EntityKind::AGENT_BODY:
            return getAgentBody(id);
        case EntityKind::FOOD:
            return getFood(id);
        case EntityKind::RED_CIRCLE:
            return getCircle(id);

        default: my_assert(false);
    }

    return nullptr;
}
