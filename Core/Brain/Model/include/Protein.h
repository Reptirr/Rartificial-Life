#pragma once
#include <BrainPoint.h>

enum class ProteinType {
    NEURO,
    RULER, // has no neurons
};

struct NeuronInfo {
    double angle{}; // radian
    double dist{}; // 0..1 of protein radius

    bool operator==(const NeuronInfo &) const = default;
};

struct Protein {
    int id{-1}; // actually i from genome::proteins
    ProteinType type{ProteinType::NEURO};

    BrainPoint point;
    float r{};
    std::vector<NeuronInfo> neurons; // empty when RULER

    int genblock_i{-1};

    bool operator==(const Protein &) const = default;
};