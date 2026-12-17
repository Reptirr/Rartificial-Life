#pragma once
#include <box2d/math_types.h>

struct AgentBodyConfig {
    b2Pos pos{};

    // ---------
    // INPUT
    // ---------
    int rays{};
    double fov{}; // radian

    int touch_points{};
    double min_force{};
    double max_force{};

    // ---------
    // OUTPUT
    // ---------
    int move_dirs{};

};
