#pragma once
#include <../../Core/Simulation/Model/include/Model.h>
#include <../../Core/Simulation/Model/include/Experiment.h>
#include <../../Core/Simulation/Utils/include/GenomeRandomizer.h>

struct MainConfig {
    int init_agents{1};

    int init_food{2000};
    int min_food{300};

    int init_red_circles{};

    QRectF space_rect;
    QRectF food_rect;
    QRectF red_circles_rect;
    QRectF agents_rect;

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
    double energy_for_red_circle{};
};


class MainExperiment : public Experiment {
    int numbers{};

    CollisionListeners collisionListeners() override;

    static GenomeRngConfig rng_config();
    AgentDef agent_def();

    static MainConfig &conf();

    void eatFood(Uuid agent_id, Uuid food_id);

    struct CostLog {
        double neurons_n = 0, synapses_n = 0;   // сумма количеств (для средних)
        int spikes_n = 0;
        double base_cost = 0, neurons_cost = 0, synapses_cost = 0, age_cost = 0, spikes_cost = 0;
        double max_age = 0;
        long agent_ticks = 0;                   // число агент-тиков за интервал

        Uuid max_agent;

        void reset() { *this = {}; }
    };
    CostLog cost_log_;

public:
    ExperimentVarsDeclare experimentVars() override;
    void setVars(std::vector<ExperimentVar>) override;

    void preFirstTick(TickContext &ctx) override;
    void onTick(TickContext &ctx) override;

    SimulationDef simDef() override;
};