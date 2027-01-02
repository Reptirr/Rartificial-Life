#pragma once
#include <MainExperiment.h>


/*
 * создаем ректы, считаем для каждого агента фитнес, лучших используем в следующем поколении.
 *
 * поколение сменяется при смерте всех агентов
 *
 * нужно для начального поиска геноме перед естественным отбором
 */
class FitnesExperiment : public MainExperiment {
    QRectF rect;
    double rect_size{35};
    int nums{40};
    int init_food{300};
    int min_food{100};
    Genome genome_{};
    std::vector<Genome> genomes_;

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

    struct AgentInfo {
        Genome genome{};

        bool old_best{}; // показывает что агент был лучшим в прошлом поколении; используется если новое поколение не нашло нового лучшего
        int food_eaten{};
        // double dist_gone{};
        int children{};
    };
    my::unordered_map<Uuid, AgentInfo, UuidHash> agent_infos;

protected:
    void onAgentBorn(Uuid agent_id, Uuid parent_id) override;
    void onAgentDeath(Uuid agent_id) override;
    void onFoodEat(Uuid agent_id, Uuid food_id) override;
    void onRedCircle(Uuid agent_id, Uuid red_id) override;

public:
    void preFirstTick(TickContext &ctx) override;
    void onTick(TickContext &ctx) override;

    ExperimentVarsDeclare experimentVars() override;
};