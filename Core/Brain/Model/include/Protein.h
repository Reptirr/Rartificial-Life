#pragma once
#include <BrainPoint.h>

enum class ProteinType {
    NEURO,
    RULER, // has no neurons
};

struct Protein {
    int id{-1}; // actually i from genome::proteins
    ProteinType type{ProteinType::NEURO};

    BrainPoint point;
    double r{};
    int neurons_num{}; // 0 when type is RULER

    int genblock_i{-1};
};