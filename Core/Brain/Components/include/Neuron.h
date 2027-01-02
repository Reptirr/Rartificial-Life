#pragma once
#include <algorithm>
#include <BrainComponent.h>
#include <Command.h>
#include <DataCollector.h>
#include <Executable.h>
#include <Executor.h>
#include <NeuronType.h>
#include <my_assert.h>
#include <Protein.h>
#include <RandomGenerator.h>
#include <SubMap.h>
#include <Synaps.h>
#include <Uuid.h>
#include <vector>

class Axon;
class Synaps;

class Neuron : public Executable, public BrainComponent {
    Uuid axon_{};
    Uuid dendrite_{};
    NeuronType type_{};

    // настраиваемые свойства
    float threshold{10};
    uint refractor_ticks = 5;
    uint random_spike_ticks = 10;

    uint *spikes_{};
    uint abs_spikes_{};

    float sum{};
    float signal_leak{};
    uint last_leak{};

    // до этого такта (не включая) нейрон не может стрелять; заменяет can_spike + событие сброса
    uint refractory_until_{};

    // был ли спайк с прошлого вызова isSpiked()
    bool spiked_{};

    // only for input type
    double intens_{};

    // горячий путь: прямые указатели, без поиска по Uuid
    std::vector<Synaps *> out_synapses_;          // исходящие (аксон)
    std::vector<Synaps *> plastic_in_synapses_;   // входящие от нейронов

    void spike() {
        const unsigned now = executor_->now();
        if (now < refractory_until_) return;

        refractory_until_ = now + static_cast<unsigned>(std::max(refractor_ticks, (uint) 0));
        spiked_ = true;
        abs_spikes_++;
        if (spikes_) (*spikes_)++;

        // спайк доходит до синапсов за 4 такта
        for (Synaps *s : out_synapses_) {
            executor_->pushPlan(4, Event{.type = EventType::SynapsSpike, .target = s});
        }

        // Ca для обучения входящих пластичных синапсов моментально
        for (Synaps *s : plastic_in_synapses_) {
            s->handleCa(now);
        }

        data_collector_->onUpdate(this_id_);
    }

public:
    explicit Neuron(Executor *executor, const NeuronType type, uint *spikes = nullptr)
        : Executable(executor), type_(type), spikes_(spikes) {
    }

    /// use it for neuron creating: first create neuron, after create axon&dendrite, after use that method to finish init
    /// set id before it
    void init(Uuid axon, Uuid dendrite) {
        axon_ = axon;
        dendrite_ = dendrite;

        my_assert(!this_id_.isNil());

        if (type_ == NeuronType::COMMON) {
            executor_->pushPlan(random_spike_ticks, Event{
                .type = EventType::NeuronRandomSpike,
                .target = this
            });
        }

        data_collector_->onCreate(this_id_);
    }

    void handleProtein(SubMap &sub_map, const Genome &genome) override {
        const auto proteins = sub_map.subsAtPoint(point_);

        const GenBlock &def = genome.genblocks.at(0);
        const GenBlock &genblock = proteins.empty() ? def : genome.genblocks.at(proteins.at(0)->genblock_i);

        auto dscr = [&](const std::string &s) {
            if (genblock.contains(s)) return genblock.at(s);
            return def.at(s);
        };

        threshold = dscr(Gen::NEURON_THRESHOLD);
        refractor_ticks = dscr(Gen::NEURON_REFRACTOR_TICK);
        random_spike_ticks = dscr(Gen::NEURON_RANDOM_SPIKE_TICK);
        signal_leak = dscr(Gen::NEURON_SIGNAL_LEAK);
    }

    // регистрация связей (вызывает Controller при создании синапса)
    void addOutSynaps(Synaps *synaps) {
        out_synapses_.push_back(synaps);
    }
    void addPlasticInSynaps(Synaps *synaps) {
        plastic_in_synapses_.push_back(synaps);
    }

    void addSignal(const double signal) {
        my_assert(type_ != NeuronType::INPUT);

        // lazy leak
        const float leak = signal_leak * (executor_->now() - last_leak);
        sum = sum > 0 ? std::max(0.0f, sum - leak) : std::min(0.0f, sum + leak);
        last_leak = executor_->now();

        sum += signal;
        if (sum < 0) sum = 0;

        if (sum >= threshold) {
            sum = 0;
            spike();
        }

        data_collector_->onUpdate(this_id_);
    }

    void manualSpike() {
        my_assert(type_ == NeuronType::INPUT);
        spike();
    }

    void onRandomSpike() {
        spike();

        executor_->pushPlan(random_spike_ticks, Event{
            .type = EventType::NeuronRandomSpike,
            .target = this
        });
    }

    // оставлено для совместимости: рефрактерность теперь считается по номеру такта
    void refractorReset() {
        refractory_until_ = 0;
    }

    // был ли спайк с прошлого вызова; сбрасывает флаг
    bool isSpiked() {
        auto before = spiked_;
        spiked_ = false;
        return before;
    }
    uint getAbsSpikes() const {
        return abs_spikes_;
    }

    // only for input neurons
    void setIntensity(double intens) {
        if (intens_ != intens) {
            intens_ = intens;

            data_collector_->onUpdate(this_id_);
        }
    }

    double getIntens() const {
        return intens_;
    }

    // getters
    Uuid getAxon() const {
        return axon_;
    }
    Uuid getDendrite() const {
        return dendrite_;
    }
    NeuronType getType() const {
        return type_;
    }
    double getSignal() const {
        return sum;
    }
    int getRefractorTicks() const {
        return refractor_ticks;
    }
};