#include <Experiment.h>
#include <ExperimentModel.h>
#include <GenomeExperiment.h>
#include <RectExperiment.h>

Experiment* experimentBy(const ExperimentType type) {
    switch (type) {
        case ExperimentType::GENOME:
            return new GenomeExperiment;
        case ExperimentType::RECT:
            return new RectExperiment;
    }

    return {};
}
