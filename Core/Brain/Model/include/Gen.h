#pragma once
#include <map>
#include <my_unordered_map.h>
#include <unordered_set>
#include <Uuid.h>
#include <string>

struct GenBlock : my::unordered_map<std::string, double> {
    GenBlock() = default;

    explicit GenBlock(my::unordered_map<std::string, double> src) {
        for (auto &pair : src) {
            insert(pair);
        }
    }

    std::vector<int> axon_move_proteins; // i from genome::proteins
    std::vector<int> axon_avoid_proteins;

    bool operator==(const GenBlock &) const = default;
};

#define GENNAME inline const std::string

namespace Gen {
    // neuron
    GENNAME NEURON_THRESHOLD = "neuron_threshold";
    GENNAME NEURON_RANDOM_SPIKE_TICK = "neuron_random_spike_tick";
    GENNAME NEURON_REFRACTOR_TICK = "neuron_refractor_tick";
    GENNAME NEURON_SIGNAL_LEAK = "neuron_signal_leak";

    // axon
    GENNAME AXON_ANGLE_DEVIATION = "axon_angle_deviation";
    GENNAME AXON_DEFAULT_STEP = "axon_default_step";
    GENNAME AXON_STEP_DEVIATION = "axon_step_deviation";
    GENNAME AXON_SEARCH_DENDRITE_R = "axon_search_dendrite_r";
    GENNAME AXON_MAX_NODES = "axon_max_nodes";
    GENNAME AXON_NEW_BRANCH_CHANCE = "axon_new_branch_chance";
    GENNAME AXON_NEW_BRANCH_ANGLE_SHARE = "axon_new_branch_angle_share";
    GENNAME AXON_NEW_BRANCH_NEGATIVE_ANGLE_CHACNE = "axon_new_branch_negative_angle_chance";
    GENNAME AXON_MAX_BRANCHES = "axon_max_branches";

    // synaps
    GENNAME SYNAPS_W_REDUCE_LR = "synaps_w_reduce_lr";
    GENNAME SYNAPS_W_PRODUCE_LR = "synaps_w_produce_lr";
    GENNAME SYNAPS_W_MIN = "synaps_w_min";
    GENNAME SYNAPS_W_MAX = "synaps_w_max";
    GENNAME SYNAPS_W_INIT = "synaps_w_init";
    GENNAME SYNAPS_CA_DECAY = "synaps_ca_decay";
    GENNAME SYNAPS_MED_REDUCE_VAL = "synaps_med_reduce_val";
    GENNAME SYNAPS_W_E_LEAK = "synaps_w_e_leak";
    GENNAME SYNAPS_W_E_MIN = "synaps_w_e_min";
    GENNAME SYNAPS_W_E_MAX = "synaps_w_e_max";

    inline const std::vector<std::string>& all() {
        static const std::vector names = {
            NEURON_THRESHOLD, NEURON_RANDOM_SPIKE_TICK, NEURON_REFRACTOR_TICK, NEURON_SIGNAL_LEAK,

            AXON_ANGLE_DEVIATION, AXON_DEFAULT_STEP, AXON_STEP_DEVIATION,
            AXON_SEARCH_DENDRITE_R, AXON_MAX_NODES, AXON_NEW_BRANCH_CHANCE,
            AXON_NEW_BRANCH_ANGLE_SHARE, AXON_NEW_BRANCH_NEGATIVE_ANGLE_CHACNE, AXON_MAX_BRANCHES,

            SYNAPS_W_REDUCE_LR, SYNAPS_W_PRODUCE_LR, SYNAPS_W_MIN,
            SYNAPS_W_MAX, SYNAPS_W_INIT, SYNAPS_CA_DECAY, SYNAPS_MED_REDUCE_VAL,
            SYNAPS_W_E_LEAK, SYNAPS_W_E_MIN, SYNAPS_W_E_MAX,
        };

        return names;
    }
    inline int count() {
        return all().size();
    }
    inline std::string fromInt(int i) {
        return all().at(i);
    }

}
#undef GENNAME