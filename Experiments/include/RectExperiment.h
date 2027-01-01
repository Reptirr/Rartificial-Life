#pragma once

#include <MainExperiment.h>

class RectExperiment : public MainExperiment {
    QRectF rect;
    double rect_size{35};
    int nums{40};
    int init_food{300};
    int min_food{100};
    Genome genome_{};

    int init_reds{10};
    int min_reds{10};

    int patches{0}; // еда пятнами: 0/1
    static constexpr double patch_radius = 5;  // м
    static constexpr int patch_food   = 20; // еды на одно пятно

    AgentDef agent_def(QRectF spawn_rect);
    QPointF foodPos(const QRectF &area, QPointF &center, int &left) const;

    struct RectInfo {
        QRectF rect;
        std::unordered_set<Uuid, UuidHash> agents;

        std::vector<Uuid> obs;
        std::unordered_set<Uuid, UuidHash> food;
        std::unordered_set<Uuid, UuidHash> reds;

        QPointF patch_center;
        int patch_left{0};
    };

    std::vector<RectInfo> rects;

protected:
    void onAgentBorn(Uuid agent_id, Uuid parent_id) override;
    void onAgentDeath(Uuid agent_id) override;
    void onFoodEat(Uuid agent_id, Uuid food_id) override;
    void onRedCircle(Uuid agent_id, Uuid red_id) override;

public:
    RectExperiment();

    void preFirstTick(TickContext &ctx) override;
    void onTick(TickContext &ctx) override;

    ExperimentVarsDeclare experimentVars() override;
};