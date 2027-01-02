#pragma once

#include <AgentConfig.h>
#include <Brain.h>
#include <Uuid.h>
#include <stdint.h>

class AgentBody;

class Agent {
    AgentConfig conf_;
    RngObject rng;

    Brain brain_;
    AgentBody *agent_body_{};

    // --------------
    // INPUT
    // --------------

    // текущие частоты спайков на входные нейроны.
    // обозначает раз в сколько таков делать спайк
    my::unordered_map<Uuid, int, UuidHash> input_freqs;

    // счетчик, показывающий через сколько делать спайк. per tact
    // при изменении частоты, он делает спайк а затем начинает с новой частотой
    my::unordered_map<Uuid, int, UuidHash> input_counters;

    std::vector<Uuid> input_neurons;
    std::vector<Uuid> output_neurons;

    uint ticks{};

    int convertIntensityToFreq(double intensity);
    void setInputNeuronIntensity(const Uuid &id, const double intensity);
    bool getNeuronSpiked(const Uuid &id);

    Uuid createInputNeuron(BrainPoint p, double init_intensity);
    Uuid createOutputNeuron(BrainPoint p);

    // utils
    static void align_helper(BrainAlign align, int num, BrainPoint &first_p, BrainPoint &step_p);

public:
    explicit Agent(AgentBody *agent_body, uint64_t seed) : agent_body_(agent_body), rng(seed), brain_(rng) {
    }

    void init(AgentConfig conf);

    void handleSensors();
    void handleOutputs();

    void handleDopamineSignal(double d) const;

    unsigned int tick();

    Brain *getBrain();
    AgentConfig getConfig() {
        return conf_;
    }
    uint getTicks() const {
        return ticks;
    }
    uint getCommonNeurons() {
        return brain_.getStorage().neuronCount() - input_neurons.size() - output_neurons.size();
    }
};
