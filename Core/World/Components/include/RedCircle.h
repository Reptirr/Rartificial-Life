#pragma once
#include <WorldEntity.h>


class RedCircle : public WorldEntity {
public:
    EntityKind kind() const override {
        return EntityKind::RED_CIRCLE;
    }
};
