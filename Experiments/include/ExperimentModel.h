#pragma once
#include <Experiment.h>
#include <GenomeExperiment.h>
#include <MainExperiment.h>
#include <string>
#include <unordered_map>

enum class ExperimentType : int {
    MAIN,
    GENOME
};

inline std::map<ExperimentType, std::string> experiment_names = {
    {ExperimentType::MAIN,  "Main experiment"},
    {ExperimentType::GENOME, "Genome experiment"}
};

inline Experiment *experimentBy(const ExperimentType type) {
    switch (type) {
        case ExperimentType::MAIN:
            return new MainExperiment;
        case ExperimentType::GENOME:
            return new GenomeExperiment;
    }

    return {};
}
