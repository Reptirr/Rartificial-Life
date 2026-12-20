#pragma once

#include <my_unordered_map.h>
#include <Storage.h>
#include <Uuid.h>

class Axon;
class Dendrite;

class Controller {
    Storage &storage_;
    Executor &executor_;
    BrainMap &brain_map_;
    SubMap &sub_map_;
    DataCollector &data_collector_;

    RngObject &rng_;

    uint *spikes_{};

public:
    Controller(Storage &storage, Executor &executor, BrainMap &brain_map, DataCollector &data_collector, SubMap &sub_map, uint *spikes, RngObject &rng);

    my::unordered_map<std::string, Uuid> createCommonNeuron(BrainPoint point);
    my::unordered_map<std::string, Uuid> createInputNeuron(BrainPoint point) const;
    my::unordered_map<std::string, Uuid> createOutputNeuron(BrainPoint point) const;

    Uuid createSynaps(const Uuid &dendrite_id, const Uuid &axon_id, int axon_node_from);
    /// быстрый вариант без поиска по Uuid (его использует Executor)
    Uuid createSynaps(Axon *axon, Dendrite *dendrite, int axon_node_from) const;

    void injectProteins(const std::vector<Protein> &proteins) const {
        for (auto protein : proteins) {
            auto id = storage_.putProtein(new Protein(protein));
            data_collector_.onCreate(id);
        }
    }
    void createNeuronsInProteins(const std::vector<Protein> &proteins) {
        RngObject protein_rng(rng_.randSeed());

        for (auto protein : proteins) {
            for (int i = 0; i < protein.neurons_num; i++) {
                // uniform disk sampling
                double u = protein_rng.randReal(0, 1);
                double v = protein_rng.randReal(0, 1);

                auto r = protein.r * std::sqrt(u);
                double angle = 2 * std::numbers::pi * v;

                auto p = protein.point + BrainPoint{
                    .x = r * std::cos(angle),
                    .y = r * std::sin(angle)
                };

                createCommonNeuron(p);
            }
        }
    }
};