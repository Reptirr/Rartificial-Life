#pragma once
#include <Experiment.h>
#include <QRectF>


struct MainConfig {
    int start_tick_c{};
    double c_neurons{};
    double c_synapses{};
    double c_tick{};
    double c_spike{};

    double dopamine_per_food{};
    double dopamine_per_red{};

    double red_circle_energy{};
    double first_init_energy{};
    double init_energy{};
    double energy_from_food{};
    double when_birth_energy{};
    double energy_for_birth{};
    double energy_for_tick{};

    double mouth_angle{};  // сектор рта, градусы
    double c_movement{};   // энергия за единицу силы
};

// for ExperimentVar by num and genome create

#define EVN(id_v, var_name, val, min_v, max_v) \
    {.id = id_v, .name = var_name, .var = val, .min = min_v, .max = max_v}

#define EV(id_v, var_name, val) \
    {.id = id_v, .name = var_name, .var = val}

class MainExperiment : public Experiment {
    int olding{};

    struct AgentInfo {
        int food_eaten{};
        int parent_food_eaten{};
    };

    int dynamic_food_e{};
    my::unordered_map<Uuid, AgentInfo, UuidHash> agent_infos;

protected:
    static MainConfig &conf();

    int generation_start{0}; // тик, от которого считается динамическая цена

    CollisionListeners collisionListeners() override;
    std::vector<Uuid> createObsRect(QRectF);

    void eatFood(Uuid agent_id, Uuid food_id);
    bool isInMouth(const Uuid &agent_id, const Uuid &food_id) const;
    Uuid spawnAgent(const AgentDef &def);
    Uuid spawnAgent(Uuid parent_id);

    virtual void onAgentBorn(Uuid agent_id, Uuid parent_id) {}
    virtual void onAgentDeath(Uuid agent_id) {}
    virtual void onFoodEat(Uuid agent_id, Uuid food_id) {}
    virtual void onRedCircle(Uuid agent_id, Uuid red_id) {}

public:
    ExperimentVarsDeclare experimentVars() override;

    // food, births, deaths
    void onTick(TickContext &ctx) override;
};