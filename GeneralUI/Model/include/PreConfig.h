#pragma once
#include <ExperimentModel.h>
#include <Genome.h>
#include <unordered_map>
#include <variant>

// user types of ExperimentVar
using ExperimentRealVar = std::variant<
    int, double, Genome
>;

struct PreConfig {
    ExperimentType experiment_type;
    std::unordered_map<int, std::unordered_map<int, ExperimentRealVar>> real_vars;

    double dt{};
    uint64_t seed{};
};
