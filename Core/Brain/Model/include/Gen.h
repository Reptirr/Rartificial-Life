#pragma once
#include <map>
#include <my_unordered_map.h>
#include <unordered_set>
#include <Uuid.h>
#include <string>

struct GenBlock : my::unordered_map<std::string, std::string> {
    // axon - using Uuid for protein identifiers
    std::unordered_set<Uuid, UuidHash> axon_move_proteins;
    std::unordered_set<Uuid, UuidHash> axon_avoid_proteins;
};

#define GENNAME inline const std::string

namespace Gen {
    // neuron
    GENNAME NEURON_THRESHOLD = "neuron_threshold";
    GENNAME NEURON_RANDOM_SPIKE_TICK = "neuron_random_spike_tick";
    GENNAME NEURON_REFRACTOR_TICK = "neuron_refractor_tick";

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

    inline const std::vector<std::string>& all() {
        static const std::vector names = {
            NEURON_THRESHOLD, NEURON_RANDOM_SPIKE_TICK, NEURON_REFRACTOR_TICK,

            AXON_ANGLE_DEVIATION, AXON_DEFAULT_STEP, AXON_STEP_DEVIATION,
            AXON_SEARCH_DENDRITE_R, AXON_MAX_NODES, AXON_NEW_BRANCH_CHANCE,
            AXON_NEW_BRANCH_ANGLE_SHARE, AXON_NEW_BRANCH_NEGATIVE_ANGLE_CHACNE, AXON_MAX_BRANCHES,

            SYNAPS_W_REDUCE_LR, SYNAPS_W_PRODUCE_LR, SYNAPS_W_MIN,
            SYNAPS_W_MAX, SYNAPS_W_INIT, SYNAPS_CA_DECAY, SYNAPS_MED_REDUCE_VAL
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

struct DefaultGenblock {
    inline static GenBlock get = {
        {
            // neuron
            {Gen::NEURON_THRESHOLD,           "10.0"},
            {Gen::NEURON_RANDOM_SPIKE_TICK,   "100"},     // 0 = шумовых спайков нет
            {Gen::NEURON_REFRACTOR_TICK,      "3"},

            // axon
            {Gen::AXON_ANGLE_DEVIATION,       "0.6"},   // разброс угла, рад
            {Gen::AXON_DEFAULT_STEP,          "0.07"},  // шаг роста по плоскости -1..1
            {Gen::AXON_STEP_DEVIATION,        "0.005"}, // разброс длины шага
            {Gen::AXON_SEARCH_DENDRITE_R,     "0.02"},  // радиус поиска дендрита
            {Gen::AXON_MAX_NODES,             "80"},   // потолок длины аксона
            {Gen::AXON_NEW_BRANCH_CHANCE,     "0.1"},  // шанс ветвления аксона на хеде
            {Gen::AXON_NEW_BRANCH_ANGLE_SHARE,"0.6"},   // доля для угла ветвления от основного
            {Gen::AXON_NEW_BRANCH_NEGATIVE_ANGLE_CHACNE,"0.5"}, // шанс того что ветвление будет снизу|справа
            {Gen::AXON_MAX_BRANCHES,          "5"},    // максимум ветвлений

            // synaps
            {Gen::SYNAPS_W_REDUCE_LR,         "0.01"},
            {Gen::SYNAPS_W_PRODUCE_LR,        "0.1"},
            {Gen::SYNAPS_W_MIN,               "-15.0"},
            {Gen::SYNAPS_W_MAX,               "15.0"},
            {Gen::SYNAPS_W_INIT,              "1.0"},
            {Gen::SYNAPS_CA_DECAY,            "0.1"},
            {Gen::SYNAPS_MED_REDUCE_VAL,      "0.5"},
        }
    };
};