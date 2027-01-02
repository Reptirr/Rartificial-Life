#pragma once
#include <Genome.h>
#include <RandomGenerator.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <Protein.h>
#include <string>
#include <vector>
#include <my_assert.h>

struct GenMinMax {
    double min{};
    double max{};
};

struct GenSigma {
    double val{};
    bool is_int{};
};

struct GenomeRngConfig {
    // init: between min/max
    uint init_proteins_num{4};
    uint init_ruler_proteins_num{20};
    uint init_genblocks_num{7};
    uint init_gen_num{10};
    uint init_genblock_moves{4};
    uint init_genblock_avoids{4};

    // min_max
    int protein_num_min{1}; // min 1
    int protein_num_max{30};
    int ruler_protein_num_min{1};
    int ruler_protein_num_max{50};
    int genblock_num_min{1}; // min 1
    int genblock_num_max{15};
    int gens_num_min{1};
    int gens_num_max{static_cast<int>(Gen::all().size())};
    double protein_r_min{0.005};
    double protein_r_max{1};
    int protein_neurons_min{4};
    int protein_neurons_max{12};
    int moves_num_min{1};
    int moves_num_max{15};
    int avoids_num_min{1};
    int avoids_num_max{15};


    // chance: 0..1 for true
    double chance_genblock_num_change{0.03};
    double chance_genblock_num_increment{0.5};
    double chance_gen_mutate{0.1};
    double chance_genblock_mutate{0.5};
    double chance_proteins_num_change{0.03};
    double chance_proteins_num_increment{0.5};
    double chance_protein_r_change{0.03};
    double chance_protein_point_change{0.03};
    double chance_protein_type_is_neuro{0.3};
    double chance_protein_neuron_change{0.06}; // шанс что нейрон изменится
    double chance_protein_neuron_angle_change{0.5}; // иначе меняется dist
    double chance_protein_neurons_num_change{0.04};
    double chance_protein_neurons_increment{0.5};
    double chance_gens_num_change{0.03};
    double chance_gens_num_increment{0.5};
    double chance_moves_num_change{0.03};
    double chance_moves_num_increment{0.5};
    double chance_avoids_num_change{0.03};
    double chance_avoids_num_increment{0.5};
    double chance_moves_value_change{0.03};         // шанс что конкретный move поменяет протеин
    double chance_avoids_value_change{0.03};        // шанс что конкретный avoid поменяет протеин
    double chance_protein_genblock_change{0.03};    // шанс что протеин перескочит на другой генблок


    // proteins/genblocks/gens/moves/avoids num sigmas is always 1
    double protein_pos_sigma{0.01};             // разброс позиции протеина (поле -1..1)
    double protein_r_sigma{0.01};               // разброс радиуса протеина
    double protein_neuron_dist_sigma{0.01};
    double protein_neuron_angle_sigma{0.01};
    int protein_neurons_sigma{1};

    my::unordered_map<std::string, GenMinMax> min_max = {
        // neuron
        {Gen::NEURON_THRESHOLD,         {1.0,   50.0}},
        {Gen::NEURON_RANDOM_SPIKE_TICK, {90.0,  1000.0}},  // 0 = шумовых спайков нет
        {Gen::NEURON_REFRACTOR_TICK,    {1.0,   20.0}},
        {Gen::NEURON_SIGNAL_LEAK,       {0.0,  0.2}},

        // axon
        {Gen::AXON_ANGLE_DEVIATION,     {0.0,   1.5}},    // рад, примерно до 90
        {Gen::AXON_DEFAULT_STEP,        {0.01,  0.2}},
        {Gen::AXON_STEP_DEVIATION,      {0.00,   0.01}},   // не больше min шага
        {Gen::AXON_SEARCH_DENDRITE_R,   {0.005, 0.1}},
        {Gen::AXON_MAX_NODES,           {5.0,   100.0}},
        {Gen::AXON_NEW_BRANCH_CHANCE,   {0,     0.5}},
        {Gen::AXON_NEW_BRANCH_ANGLE_SHARE,{0.001, 0.999}},
        {Gen::AXON_NEW_BRANCH_NEGATIVE_ANGLE_CHACNE,{0, 1}},
        {Gen::AXON_MAX_BRANCHES,         {0, 15}},

        // synaps
        {Gen::SYNAPS_W_REDUCE_LR,       {0.0,   0.13}},
        {Gen::SYNAPS_W_PRODUCE_LR,      {0.0,   0.1}},
        {Gen::SYNAPS_W_MIN,             {-20.0, 0.0}},
        {Gen::SYNAPS_W_MAX,             {0.0,   20.0}},
        {Gen::SYNAPS_W_INIT,            {-2.0,  2.0}},
        {Gen::SYNAPS_CA_DECAY,          {0.05,  0.5}},
        {Gen::SYNAPS_MED_REDUCE_VAL,    {0.05,  0.5}},
        {Gen::SYNAPS_W_E_LEAK,          {0.0,   0.1}},
        {Gen::SYNAPS_W_E_MIN,           {-5.0,  0.0}},
        {Gen::SYNAPS_W_E_MAX,           {0.5,   5.0}},
    };
    my::unordered_map<std::string, GenSigma> sigmas = {
        // neuron
        {Gen::NEURON_THRESHOLD,         {0.2,    false}},
        {Gen::NEURON_RANDOM_SPIKE_TICK, {1.0,    true}},
        {Gen::NEURON_REFRACTOR_TICK,    {1.0,    true}},
        {Gen::NEURON_SIGNAL_LEAK,       {0.01,    false}},

        // axon
        {Gen::AXON_ANGLE_DEVIATION,     {0.03,    false}},
        {Gen::AXON_DEFAULT_STEP,        {0.003,   false}},
        {Gen::AXON_STEP_DEVIATION,      {0.00003, false}},
        {Gen::AXON_SEARCH_DENDRITE_R,   {0.0003,  false}},
        {Gen::AXON_MAX_NODES,           {2.0,    true}},
        {Gen::AXON_NEW_BRANCH_CHANCE,   {0.002,   false}},
        {Gen::AXON_NEW_BRANCH_ANGLE_SHARE,{0.002, false}},
        {Gen::AXON_NEW_BRANCH_NEGATIVE_ANGLE_CHACNE,{0.002, false}},
        {Gen::AXON_MAX_BRANCHES,        {1.0,    true}},

        // synaps
        {Gen::SYNAPS_W_REDUCE_LR,       {0.0005,  false}},
        {Gen::SYNAPS_W_PRODUCE_LR,      {0.0005,  false}},
        {Gen::SYNAPS_W_MIN,             {0.2,    false}},
        {Gen::SYNAPS_W_MAX,             {0.2,    false}},
        {Gen::SYNAPS_W_INIT,            {0.03,    false}},
        {Gen::SYNAPS_CA_DECAY,          {0.01,   false}},
        {Gen::SYNAPS_MED_REDUCE_VAL,    {0.01,    false}},
        {Gen::SYNAPS_W_E_LEAK,          {0.001,   false}},
        {Gen::SYNAPS_W_E_MIN,           {0.05,    false}},
        {Gen::SYNAPS_W_E_MAX,           {0.05,    false}},
    };
    // between min/max above.
    // for (0) genblock
    my::unordered_map<std::string, double> init_vals = {
        {
            // neuron
            {Gen::NEURON_THRESHOLD,           10.0},
            {Gen::NEURON_RANDOM_SPIKE_TICK,   100},     // 0 = шумовых спайков нет
            {Gen::NEURON_REFRACTOR_TICK,      3},
            {Gen::NEURON_SIGNAL_LEAK,         0.05},

            // axon
            {Gen::AXON_ANGLE_DEVIATION,       0.4},   // разброс угла, рад
            {Gen::AXON_DEFAULT_STEP,          0.2},  // шаг роста по плоскости -1..1
            {Gen::AXON_STEP_DEVIATION,        0.005}, // разброс длины шага
            {Gen::AXON_SEARCH_DENDRITE_R,     0.07},  // радиус поиска дендрита
            {Gen::AXON_MAX_NODES,             70},   // потолок длины аксона
            {Gen::AXON_NEW_BRANCH_CHANCE,     0.1},  // шанс ветвления аксона на хеде
            {Gen::AXON_NEW_BRANCH_ANGLE_SHARE,0.6},   // доля для угла ветвления от основного
            {Gen::AXON_NEW_BRANCH_NEGATIVE_ANGLE_CHACNE,0.5}, // шанс того что ветвление будет снизу|справа
            {Gen::AXON_MAX_BRANCHES,          5},    // максимум ветвлений

            // synaps
            {Gen::SYNAPS_W_REDUCE_LR,         0.1},
            {Gen::SYNAPS_W_PRODUCE_LR,        0.09},
            {Gen::SYNAPS_W_MIN,               -15.0},
            {Gen::SYNAPS_W_MAX,               15.0},
            {Gen::SYNAPS_W_INIT,              0.5},
            {Gen::SYNAPS_CA_DECAY,            0.2},
            {Gen::SYNAPS_MED_REDUCE_VAL,      0.2},
            {Gen::SYNAPS_W_E_LEAK,            0.01},
            {Gen::SYNAPS_W_E_MIN,             -1.5},
            {Gen::SYNAPS_W_E_MAX,             1.5},
        }
    };
};

class GenomeRandomizer {
    enum class SizeChange { None, Increment, Decrement };

    /// добавлять можно только если size < max, удалять только если size > min.
    static SizeChange rollSizeChange(RngObject &rng, double p_change, double p_inc,
                                     int size, int min, int max) {
        if (!rng.chance(p_change)) return SizeChange::None;

        if (rng.chance(p_inc)) {
            return size < max ? SizeChange::Increment : SizeChange::None;
        }
        return size > min ? SizeChange::Decrement : SizeChange::None;
    }

    static double mutateGen(const std::string &gen_name, double src,
                            const GenomeRngConfig &conf, RngObject &rng) {
        const auto &sigma = conf.sigmas.at(gen_name);
        const auto &[lo, hi] = conf.min_max.at(gen_name);

        if (!sigma.is_int) {
            return std::clamp(rng.normal(src, sigma.val), lo, hi);
        }

        // для целых сигма не меньше 1, иначе после округления мутации не будет
        int s = std::max(1, static_cast<int>(std::lround(sigma.val)));
        int v = rng.normal(static_cast<int>(std::lround(src)), s);
        return std::clamp(v, static_cast<int>(std::lround(lo)), static_cast<int>(std::lround(hi)));
    }

    static double initGen(const std::string &gen_name, const GenomeRngConfig &conf, RngObject &rng) {
        my_assert(conf.init_vals.contains(gen_name));
        my_assert(conf.sigmas.contains(gen_name));

        auto val = conf.sigmas.at(gen_name).is_int ? rng.randInt(conf.min_max.at(gen_name).min, conf.min_max.at(gen_name).max)
                                                   : rng.randReal(conf.min_max.at(gen_name).min, conf.min_max.at(gen_name).max);

        return val;
    }

    /// случайное имя гена, которого ещё нет в генблоке. Пустая строка, если нет свободных.
    static std::string pickNewGenName(const GenBlock &genblock, RngObject &rng) {
        std::vector<std::string> free;
        for (const auto &name : Gen::all()) {
            if (!genblock.contains(name)) free.push_back(name);
        }
        if (free.empty()) return {};
        return free[rng.randInt(0, static_cast<int>(free.size()) - 1)];
    }

    static GenBlock initGenblock(const GenomeRngConfig &conf, int proteins_num, RngObject &rng) {
        GenBlock genblock{};

        for (uint j = 0; j < conf.init_gen_num; j++) {
            auto gen_name = pickNewGenName(genblock, rng);
            if (gen_name.empty()) break;  // все гены уже есть
            genblock.insert({gen_name, initGen(gen_name, conf, rng)});
        }

        if (proteins_num > 0) {
            for (uint j = 0; j < conf.init_genblock_moves; j++) {
                genblock.axon_move_proteins.push_back(rng.randInt(0, proteins_num - 1));
            }
            for (uint j = 0; j < conf.init_genblock_avoids; j++) {
                genblock.axon_avoid_proteins.push_back(rng.randInt(0, proteins_num - 1));
            }
        }

        return genblock;
    }

    /// dont forget to init protein::id from genome::proteins index
    static Protein initProtein(const GenomeRngConfig &conf, int genblocks_num, RngObject &rng) {
        Protein protein{};

        protein.point = BrainPoint{rng.randReal(-1, 1), rng.randReal(-1, 1)};
        protein.r = rng.randReal(conf.protein_r_min, conf.protein_r_max);
        protein.genblock_i = rng.randInt(0, genblocks_num - 1);

        for (int i = 0; i < rng.randInt(conf.protein_neurons_min, conf.protein_neurons_max); i++) {
            auto info = NeuronInfo{
                .angle = rng.randReal(-std::numbers::pi, std::numbers::pi),
                .dist = std::sqrt(rng.randReal(0, 1)),
            };

            protein.neurons.push_back(info);
        }

        return protein;
    }

    /// dont forget to init protein::id from genome::proteins index
    static Protein initRulerProtein(const GenomeRngConfig &conf, int genblocks_num, RngObject &rng) {
        Protein protein{};

        protein.type = ProteinType::RULER;
        protein.point = BrainPoint{rng.randReal(-1, 1), rng.randReal(-1, 1)};
        protein.r = rng.randReal(conf.protein_r_min, conf.protein_r_max);
        protein.genblock_i = rng.randInt(0, genblocks_num - 1);

        return protein;
    }

    /// удаляем ссылки на delete_i, last_i переименовываем в delete_i.
    template<class Vec>
    static void remapAfterSwapPop(Vec &refs, int delete_i, int last_i) {
        for (auto it = refs.begin(); it != refs.end();) {
            if (*it == delete_i) {
                it = refs.erase(it);
                continue;
            }
            if (*it == last_i) *it = delete_i;
            ++it;
        }
    }

    /// мутация списка ссылок на белки (move или avoid): количество и значения.
    template<class Vec>
    static void mutateProteinRefs(Vec &refs, RngObject &rng, int proteins_num,
                                  double p_num_change, double p_inc, double p_val_change,
                                  int min, int max) {
        if (proteins_num <= 0) return;

        // количество
        switch (rollSizeChange(rng, p_num_change, p_inc, static_cast<int>(refs.size()), min, max)) {
            case SizeChange::Increment:
                refs.push_back(rng.randInt(0, proteins_num - 1));
                break;
            case SizeChange::Decrement: {
                int i = rng.randInt(0, static_cast<int>(refs.size()) - 1);
                if (i != static_cast<int>(refs.size()) - 1) refs[i] = std::move(refs.back());
                refs.pop_back();
                break;
            }
            case SizeChange::None:
                break;
        }

        // значения
        for (auto &ref : refs) {
            if (rng.chance(p_val_change)) ref = rng.randInt(0, proteins_num - 1);
        }
    }

public:
    static Genome randomizing(uint64_t seed, const GenomeRngConfig &conf = {}) {
        /*
         * создает:
         *  генблоки с генами и move/avoid протеинами
         *  протеины
         */

        RngObject rng(seed);
        Genome res{};

        // сначала добавляем дефолтный генблок из conf::init
        res.genblocks.push_back(GenBlock{conf.init_vals});

        // genblocks::gens,move/avoid_proteins
        for (uint i = 0; i < conf.init_genblocks_num; i++) {
            res.genblocks.push_back(initGenblock(conf, static_cast<int>(conf.init_proteins_num + conf.init_ruler_proteins_num), rng));
        }

        // proteins::pos,r,genblock,id
        for (uint i = 0; i < conf.init_proteins_num; i++) {
            res.proteins.push_back(initProtein(conf, static_cast<int>(res.genblocks.size()), rng));
            res.proteins[res.proteins.size()-1].id = res.proteins.size()-1;
        }

        // ruler_proteins::pos,r,genblock
        for (uint i = 0; i < conf.init_ruler_proteins_num; i++) {
            res.proteins.push_back(initRulerProtein(conf, static_cast<int>(res.genblocks.size()), rng));
            res.proteins[res.proteins.size()-1].id = res.proteins.size()-1;
        }

        return res;
    }

    static Genome randomize(Genome res, const uint64_t seed, const GenomeRngConfig &conf = {}) {
        /*
         * кол-во протеинов (при уменьшении убираем i из genblock::move/avoid_proteins)
         * кол-во генблоков (при уменьшении переназначаем protein::genblock)
         *
         * мутируют в генблоке:
         *  кол-во генов
         *  значения генов
         *  кол-во move/avoid
         *  значения move/avoid
         *
         * мутируют в протеинах:
         *  позиция
         *  радиус
         *  на какой генблок указывает
         *
         *
         */
        
        RngObject rng{seed};

        // ---------- proteins num ----------
        // min не меньше 1
        auto new_protein_is_neuro = rng.chance(conf.chance_protein_type_is_neuro);
        switch (rollSizeChange(rng, conf.chance_proteins_num_change, conf.chance_proteins_num_increment,
                               static_cast<int>(res.proteins.size()),
                               std::max(1, conf.protein_num_min), conf.protein_num_max)) {
            case SizeChange::Increment: {
                auto protein = new_protein_is_neuro ? initProtein(conf, res.genblocks.size(), rng)
                                                    : initRulerProtein(conf, res.genblocks.size(), rng);

                protein.id = static_cast<int>(res.proteins.size());
                res.proteins.push_back(std::move(protein));
                break;
            }

            case SizeChange::Decrement: {
                if (res.proteins.empty()) break;

                int last_i = static_cast<int>(res.proteins.size()) - 1;
                int delete_i = rng.randInt(0, last_i);

                if (delete_i != last_i) {
                    res.proteins[delete_i] = std::move(res.proteins[last_i]);
                    res.proteins[delete_i].id = delete_i;
                }

                res.proteins.pop_back();

                // перемещаем last_i -> delete_i у наблюдателей (genblock::move/avoid_proteins, protein::id)
                // удаляем delete_i у наблюдателей
                for (auto &genblock : res.genblocks) {
                    remapAfterSwapPop(genblock.axon_move_proteins, delete_i, last_i);
                    remapAfterSwapPop(genblock.axon_avoid_proteins, delete_i, last_i);
                }
                break;
            }

            case SizeChange::None:
                break;
        }


        // ---------- genblocks num ----------
        switch (rollSizeChange(rng, conf.chance_genblock_num_change, conf.chance_genblock_num_increment,
                               static_cast<int>(res.genblocks.size()),
                               std::max(1, conf.genblock_num_min), conf.genblock_num_max)) {
            case SizeChange::Increment:
                res.genblocks.push_back(initGenblock(conf, static_cast<int>(res.proteins.size()), rng));
                break;

            case SizeChange::Decrement: {
                int last_i = static_cast<int>(res.genblocks.size()) - 1;
                int delete_i = rng.randInt(1, last_i);

                if (delete_i != last_i) res.genblocks[delete_i] = std::move(res.genblocks[last_i]);
                res.genblocks.pop_back();

                // убираем delete_i у protein::genblock, заменяем на рандомный
                // заменяем last_i -> delete_i у protein::genblock
                int new_size = static_cast<int>(res.genblocks.size());
                for (auto &protein : res.proteins) {
                    if (protein.genblock_i == delete_i) {
                        protein.genblock_i = rng.randInt(0, new_size - 1); // удаляем и ставим новый
                    } else if (protein.genblock_i == last_i) {
                        protein.genblock_i = delete_i; // заменяем
                    }
                }
                break;
            }
            case SizeChange::None:
                break;
        }

        // ---------- внутри генблоков ----------
        int proteins_num = static_cast<int>(res.proteins.size());

        for (int i = 0; i < res.genblocks.size(); i++) {
            auto &genblock = res.genblocks[i];

            if (!rng.chance(conf.chance_genblock_mutate)) continue;

            // gens num
            if (i != 0) { // не меняем размер дефолтного генблока
                switch (rollSizeChange(rng, conf.chance_gens_num_change, conf.chance_gens_num_increment,
                                       static_cast<int>(genblock.size()),
                                       conf.gens_num_min, conf.gens_num_max)) {
                    case SizeChange::Increment: {
                        auto gen_name = pickNewGenName(genblock, rng);
                        if (!gen_name.empty()) {
                            genblock.insert({gen_name, initGen(gen_name, conf, rng)});
                        }
                        break;
                    }
                    case SizeChange::Decrement: {
                        auto it = genblock.begin();
                        std::advance(it, rng.randInt(0, static_cast<int>(genblock.size()) - 1));
                        genblock.erase(it);
                        break;
                    }
                    case SizeChange::None:
                        break;
                }
            }

            // gens val
            for (auto &[gen_name, val] : genblock) {
                if (rng.chance(conf.chance_gen_mutate))
                    val = mutateGen(gen_name, val, conf, rng);
            }

            // move / avoid: количество и значения
            mutateProteinRefs(genblock.axon_move_proteins, rng, proteins_num,
                              conf.chance_moves_num_change, conf.chance_moves_num_increment,
                              conf.chance_moves_value_change,
                              conf.moves_num_min, conf.moves_num_max);

            mutateProteinRefs(genblock.axon_avoid_proteins, rng, proteins_num,
                              conf.chance_avoids_num_change, conf.chance_avoids_num_increment,
                              conf.chance_avoids_value_change,
                              conf.avoids_num_min, conf.avoids_num_max);
        }

        // ---------- внутри белков ----------
        int genblocks_num = static_cast<int>(res.genblocks.size());

        for (auto &protein : res.proteins) {
            // позиция
            if (rng.chance(conf.chance_protein_point_change))
                protein.point = BrainPoint{
                    std::clamp(rng.normal(protein.point.x, conf.protein_pos_sigma), -1.0, 1.0),
                    std::clamp(rng.normal(protein.point.y, conf.protein_pos_sigma), -1.0, 1.0)
            };

            // радиус
            if (rng.chance(conf.chance_protein_r_change))
                protein.r = std::clamp(rng.normal(protein.r, conf.protein_r_sigma),
                                       conf.protein_r_min, conf.protein_r_max);

            // на какой генблок указывает
            if (rng.chance(conf.chance_protein_genblock_change)) {
                protein.genblock_i = rng.randInt(0, genblocks_num - 1);
            }

            // нейроны
            if (protein.type == ProteinType::NEURO) {
                for (auto &info : protein.neurons) {
                    if (rng.chance(conf.chance_protein_neuron_change)) {
                        if (rng.chance(conf.chance_protein_neuron_angle_change)) {
                            info.angle = std::remainder(rng.normal(info.angle, conf.protein_neuron_angle_sigma), 2 * std::numbers::pi);
                        }
                        else {
                            info.dist = std::clamp(rng.normal(info.dist, conf.protein_neuron_dist_sigma), 0.0, 1.0);
                        }
                    }
                }
            }

            // кол-во нейронов
            switch (rollSizeChange(rng, conf.chance_protein_neurons_num_change, conf.chance_protein_neurons_increment, protein.neurons.size(),
                    conf.protein_neurons_min, conf.protein_neurons_max)) {
                case SizeChange::Increment: {
                    auto info = NeuronInfo{
                        .angle = rng.randReal(-std::numbers::pi, std::numbers::pi),
                        .dist = std::sqrt(rng.randReal(0, 1)),
                    };
                    protein.neurons.push_back(info);
                    break;
                }
                case SizeChange::Decrement: {
                    auto i = rng.randInt(0, protein.neurons.size()-1);
                    protein.neurons.erase(protein.neurons.begin() + i);
                    break;
                }
                case SizeChange::None:
                    break;
            }
        }

        return res;
    }
};