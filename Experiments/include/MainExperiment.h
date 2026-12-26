#pragma once
#include <Experiment.h>
#include <QRect>
#include <GenomeRandomizer.h>

struct MainConfig {
    int start_tick_c{};
    double c_neurons{};
    double c_synapses{};
    double c_tick{};
    double c_spike{};

    double first_init_energy{};
    double init_energy{};
    double energy_from_food{};
    double when_birth_energy{};
    double energy_for_birth{};
    double energy_for_tick{};
};

// for ExperimentVar by num and genome create

#define EVN(var_name, val, min_v, max_v) \
    {.name = var_name, .var = val, .min = min_v, .max = max_v}

#define EV(var_name, val) \
    {.name = var_name, .var = val}

class MainExperiment : public Experiment {
protected:
    static MainConfig &conf();

    CollisionListeners collisionListeners() override;
    std::vector<Uuid> createObsRect(QRectF);

    void eatFood(Uuid agent_id, Uuid food_id);

    virtual void onAgentDeath(Uuid agent_id) {}
    virtual void onFoodEat(Uuid agent_id, Uuid food_id) {}


public:
    ExperimentVarsDeclare experimentVars() override;
    void setVars(std::vector<ExperimentVar> vars, int &i);

    // food, births, deaths
    void onTick(TickContext &ctx) override;
};