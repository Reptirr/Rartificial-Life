#pragma once
#include <Model.h>
#include <Experiment.h>
#include <map>
#include <Statistics.h>
#include <GenomeRandomizer.h>

struct CollisionListenerWant {
    EntityKind kind1{};
    EntityKind kind2{};

    auto operator<=>(const CollisionListenerWant&) const = default;
};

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
    TickContext *ctx_{};
    Statistics statistics_;

    int numbers{};

    std::map<CollisionListenerWant, std::function<void(WorldEntity *, WorldEntity *)>> listeners();

    static GenomeRngConfig rng_config();
    AgentDef agent_def();
    MainConfig conf();
    void collectStatistics(TickContext &ctx);

    void spawnFood(QPointF pos);
    void eatFood(Uuid agent_id, Uuid food_id);

    void spawnAgent(AgentDef def);

    Uuid spawnAgent(Uuid parent_id);
    void deathAgent(Uuid agent_id);

    static b2Pos randPosInRect(const QRectF &);
    static QPointF randQPointInRect(const QRectF &rect);

public:
    void onCollision(WorldEntity *entity1, WorldEntity *entity2) override;

    void preFirstTick(TickContext &ctx) override;
    void onTick(TickContext &ctx) override;


    my::unordered_map<ChartType, QList<QPointF>> newStatistics() override;

    SimulationDef simDef() override;
};
