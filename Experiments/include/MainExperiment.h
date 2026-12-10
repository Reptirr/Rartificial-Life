#pragma once
#include <Model.h>
#include <Experiment.h>
#include <GenomeRandomizer.h>

struct MainConfig {
    int init_agents{1};

    int init_food{2000};
    int min_food{300};

    int init_red_circles{};

    QRectF space_rect;
    QRectF food_rect;
    QRectF red_circles_rect;
    QRectF agents_rect;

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
    MainConfig conf();

    void eatFood(Uuid agent_id, Uuid food_id);

public:
    void preFirstTick(TickContext &ctx) override;
    void onTick(TickContext &ctx) override;

    SimulationDef simDef() override;
};