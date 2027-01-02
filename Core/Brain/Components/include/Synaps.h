#pragma once

#include <algorithm>
#include <BrainComponent.h>
#include <DataCollector.h>
#include <Executable.h>
#include <Executor.h>
#include <Gen.h>
#include <my_assert.h>
#include <NeuronType.h>
#include <SubMap.h>
#include <Uuid.h>
#include <cmath>

class Dendrite;
class Neuron;

class Synaps : public Executable, public BrainComponent {
    Uuid axon_;
    Uuid dendrite_;

    // нейрон-приёмник: сигнал идёт напрямую, минуя дендрит
    Neuron *post_{};

    double w_a{}; // устоявшийся вес, не обучается
    double w_e{}; // изменчивый вес, обучается, утекает. при дофамине вливается в устоявшийся вес.
    double w_e_leak{}; // сколько утекает за тик
    double initial_w{};
    double total_abs_weight_change{};

    int tick_before{};

    NeuronType prev_neuron_type_{};

    // edu
    double mediator{};
    double Ca{};

    // свойства
    double w_reduce_lr{};
    double w_produce_lr{};
    double w_min{};
    double w_max{};
    double w_e_min{};
    double w_e_max{};
    double ca_decay{};
    double med_reduce_val{};

    void reduce(int tick_i) {
        int tick_delta = tick_i - tick_before;
        tick_before = tick_i;

        // w_e leak
        w_e *= std::pow(1 - w_e_leak, tick_delta);

        // чем больше Ca, тем быстрее уходит (экспоненциальный распад)
        constexpr double min_trace = 0.001; // ниже этого считаем нулём

        if (Ca != 0.0) {
            Ca *= std::pow(1.0 - std::clamp(ca_decay, 0.0, 1.0), tick_delta);
            if (Ca < min_trace) Ca = 0.0;
        }

        if (mediator != 0.0) {
            mediator *= std::pow(1.0 - std::clamp(med_reduce_val, 0.0, 1.0), tick_delta);
            if (mediator < min_trace) mediator = 0.0;
        }

        data_collector_->onUpdate(this_id_);
    }

protected:
    void onSetThisId() override {
        data_collector_->onCreate(this_id_);
    }

public:
    explicit Synaps(Executor *executor, Uuid dendrite, Uuid axon, NeuronType prev_neuron_type)
        : Executable(executor), axon_(axon), dendrite_(dendrite) {
        prev_neuron_type_ = prev_neuron_type;
    }

    void setPost(Neuron *post) {
        post_ = post;
    }

    void handleProtein(SubMap &sub_map, const Genome &genome) override {
        const auto proteins = sub_map.subsAtPoint(point_);

        const GenBlock &def = genome.genblocks.at(0);
        const GenBlock &genblock = proteins.empty() ? def : genome.genblocks.at(proteins.at(0)->genblock_i);

        auto dscr = [&](const std::string &s) {
            if (genblock.contains(s)) return genblock.at(s);
            return def.at(s);
        };

        w_reduce_lr = dscr(Gen::SYNAPS_W_REDUCE_LR);
        w_produce_lr = dscr(Gen::SYNAPS_W_PRODUCE_LR);
        w_min = dscr(Gen::SYNAPS_W_MIN);
        w_max = dscr(Gen::SYNAPS_W_MAX);
        w_a = dscr(Gen::SYNAPS_W_INIT);
        initial_w = w_a;
        total_abs_weight_change = 0;
        ca_decay = dscr(Gen::SYNAPS_CA_DECAY);
        med_reduce_val = dscr(Gen::SYNAPS_MED_REDUCE_VAL);
        w_e_leak = dscr(Gen::SYNAPS_W_E_LEAK);
        w_e_min = dscr(Gen::SYNAPS_W_E_MIN);
        w_e_max = dscr(Gen::SYNAPS_W_E_MAX);
    }

    void handleSpike(int tick_i);

    void handleCa(int tick_i) {
        reduce(tick_i);

        Ca += 1.0;
        if (mediator > 0.0) {
            w_e = std::clamp(w_e + mediator * w_produce_lr, w_e_min, w_e_max);
        }

        data_collector_->onUpdate(this_id_);
    }

    // per signal
    void handleDopamine(double d) {
        reduce(executor_->now());

        auto delta = std::clamp(w_a + d * w_e, w_min, w_max) - w_a; // что не влезло в w_a, остаётся в w_e
        w_a += delta;
        w_e -= delta;

        total_abs_weight_change += delta;
    }

    // getters
    Uuid getAxon() const {
        return axon_;
    }
    Uuid getDendrite() const {
        return dendrite_;
    }
    double getCa() {
        return Ca;
    }
    double getMediator() {
        return mediator;
    }
    double getW() const {
        return w_a;
    }
    double getInitialW() const {
        return initial_w;
    }
    double getTotalAbsWeightChange() const {
        return total_abs_weight_change;
    }
};