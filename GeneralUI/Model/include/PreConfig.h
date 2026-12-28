#pragma once
#include <ExperimentModel.h>
#include <ExperimentVar.h>
#include <unordered_map>


struct PreConfig {
    ExperimentType experiment_type;
    std::unordered_map<int, std::unordered_map<int, ExperimentRealVar>> real_vars;

    double dt{};
    uint64_t seed{};
};
