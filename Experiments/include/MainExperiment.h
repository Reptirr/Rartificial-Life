#pragma once
#include <Model.h>
#include <Experiment.h>
#include <map>
#include <Statistics.h>

struct CollisionListenerWant {
    EntityKind kind1{};
    EntityKind kind2{};

    auto operator<=>(const CollisionListenerWant&) const = default;
};

struct MainConfig {
    int init_agents{1};

    int init_food{2000};
    int min_food{300};

    double init_energy{};                                                                                                              
    double energy_from_food{};
    double when_birth_energy{};
    double energy_for_birth{};
    double energy_for_tick{};
};

static std::string runDir() {
    auto now = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    return std::format("stats/run_{:%Y%m%d_%H%M%S}", now);
}

class MainExperiment : public Experiment {
    TickContext *ctx_{};
    Statistics statistics_{runDir()};

    int numbers{};

    std::map<CollisionListenerWant, std::function<void(WorldEntity *, WorldEntity *)>> listeners();

    AgentDef agent_def();
    MainConfig conf();

    void spawnFood(QPointF pos);
    void eatFood(Uuid agent_id, Uuid food_id);

    void spawnAgent(AgentDef def);

    Uuid spawnAgent(Uuid parent_id);
    void deathAgent(Uuid agent_id);

public:
    void onCollision(WorldEntity *entity1, WorldEntity *entity2) override;

    void preFirstTick(TickContext &ctx) override;
    void onTick(TickContext &ctx) override;
};
