

#include <Experiment.h>
#include <ExperimentModel.h>

Experiment* experimentBy(const ExperimentType type) {
    switch (type) {
        case ExperimentType::MAIN:
            return new MainExperiment;
        case ExperimentType::GENOME:
            return new GenomeExperiment;
    }

    return {};
}
