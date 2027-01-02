#pragma once

#include <string>

class Experiment;

enum class ExperimentType : uint8_t {
    RECT,
    GENOME,
    ZONE,
    FITNES
};

inline std::map<ExperimentType, std::string> experiment_names = {
    {ExperimentType::RECT, "Rect experiment"},
    {ExperimentType::GENOME, "Genome experiment"},
    {ExperimentType::ZONE, "Zone experiment"},
    {ExperimentType::FITNES, "Fitnes experiment"},
};

inline std::map<std::string, ExperimentType> experiment_by_name = {
    {"Rect experiment", ExperimentType::RECT},
    {"Genome experiment", ExperimentType::GENOME},
    {"Zone experiment", ExperimentType::ZONE},
    {"Fitnes experiment", ExperimentType::FITNES},
};

Experiment *experimentBy(const ExperimentType type);
