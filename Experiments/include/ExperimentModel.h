#pragma once

#include <Experiment.h>
#include <MainExperiment.h>
#include <string>

enum class ExperimentType : uint8_t {
    RECT,
    GENOME,
};

inline std::map<ExperimentType, std::string> experiment_names = {
    {ExperimentType::RECT, "Rect experiment"},
    {ExperimentType::GENOME, "Genome experiment"}
};

inline std::map<std::string, ExperimentType> experiment_by_name = {
    {"Rect experiment", ExperimentType::RECT},
    {"Genome experiment", ExperimentType::GENOME}
};

Experiment *experimentBy(const ExperimentType type);
