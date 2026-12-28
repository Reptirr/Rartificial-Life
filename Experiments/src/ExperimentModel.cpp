#include <Experiment.h>
#include <ExperimentModel.h>
#include <GenomeExperiment.h>
#include <RectExperiment.h>
#include <ZoneExperiment.h>

Experiment* experimentBy(const ExperimentType type) {
    switch (type) {
        case ExperimentType::GENOME:
            return new GenomeExperiment;
        case ExperimentType::RECT:
            return new RectExperiment;
        case ExperimentType::ZONE:
            return new ZoneExperiment;
    }

    return {};
}
