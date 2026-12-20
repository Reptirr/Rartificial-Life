#pragma once

#include <AgentBodyConfig.h>
#include <AgentConfig.h>
#include <my_assert.h>
#include <qcolor.h>
#include <WorldController.h>
#include <WorldEntity.h>

class AgentBody : public WorldEntity {
    AgentBodyConfig conf_;
    RngObject rng;

    std::vector<QColor> getVision() const;
    std::vector<double> getTouches() const;

    // vars
    double energy{100};

    // dynamic vars
    double max_energy_{100}; // for input intens

public:
    explicit AgentBody(const AgentBodyConfig &conf, uint64_t seed)
        : conf_(conf) {
        rng.seed(seed);
    }

    std::vector<NeuronGroup> getInputNeuronGroups() const;
    std::vector<NeuronGroup> getOutputNeuronGroups() const;

    // executes every tact
    std::vector<double> getInput() const;
    void handleOutput(std::vector<bool> neurons) const;

    EntityKind kind() const override;
    void onUpdate() const;

    // setters
    void setMaxEnergy(double max_energy);
    double &getEnergy();

    // getters
    AgentBodyConfig getAgentBodyConfig() const;
};
