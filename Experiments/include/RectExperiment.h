#pragma once

#include <MainExperiment.h>

class RectExperiment : public MainExperiment {
    QRectF rect;
    int nums{};
    int init_food{};
    int min_food{};
    Genome genome_{};

    AgentDef agent_def(QRectF spawn_rect);

    struct RectInfo {
        QRectF rect;
        Uuid agent;

        std::vector<Uuid> obs;
        std::unordered_set<Uuid, UuidHash> food;
    };

    std::vector<RectInfo> rects;

protected:
    void onAgentDeath(Uuid agent_id) override;
    void onFoodEat(Uuid agent_id, Uuid food_id) override;

public:
    RectExperiment();

    void preFirstTick(TickContext &ctx) override;
    void onTick(TickContext &ctx) override;

    ExperimentVarsDeclare experimentVars() override;
    void setVars(std::vector<ExperimentVar>) override;
};
