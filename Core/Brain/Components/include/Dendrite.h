#pragma once

#include <BrainComponent.h>
#include <Command.h>
#include <DataCollector.h>
#include <Executable.h>
#include <Executor.h>
#include <unordered_set>
#include <Uuid.h>

class Neuron;

/// Дендрит хранит позицию и список синапсов (для UI и поиска аксонами).
/// В передаче сигнала он больше не участвует: синапс шлёт сигнал сразу нейрону.
class Dendrite : public Executable, public BrainComponent {
    Uuid neuron_{};
    std::unordered_set<Uuid, UuidHash> synapses_{};

public:
    explicit Dendrite(Executor *executor, Uuid neuron)
        : Executable(executor), neuron_(neuron) {
    }

    void handleProtein(SubMap &sub_map, const Genome &genome) override {}

    void addSynaps(Uuid synaps) {
        synapses_.insert(synaps);

        data_collector_->onUpdate(this_id_);
    }

    // getters
    Uuid getNeuron() const {
        return neuron_;
    }
    const std::unordered_set<Uuid, UuidHash> &getSynapses() const {
        return synapses_;
    }
};