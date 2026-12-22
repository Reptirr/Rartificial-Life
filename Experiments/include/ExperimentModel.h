#pragma once
#include <Experiment.h>
#include <GenomeExperiment.h>
#include <MainExperiment.h>
#include <string>

enum class ExperimentType : uint8_t {
    MAIN,
    GENOME
};

inline std::map<ExperimentType, std::string> experiment_names = {
    {ExperimentType::MAIN,  "Main experiment"},
    {ExperimentType::GENOME, "Genome experiment"}
};

Experiment *experimentBy(const ExperimentType type);
