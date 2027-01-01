#include <GenomeRandomizer.h>
#include <iostream>
#include <Model.h>
#include <RectExperiment.h>
#include <World.h>
#include <WorldStorage.h>

AgentDef RectExperiment::agent_def(QRectF spawn_rect) {
    AgentDef def = {
        .agent_body_config = {
            .pos = randPosInRect(spawn_rect),

            .rays = 12,
            .fov = std::numbers::pi/2, // 90

            .touch_points = 8,
            .min_force = 0.001,
            .max_force = 100,

            .move_dirs = 8
        },
        .agent_config = {
            .genome = GenomeRandomizer::randomizing(ctx_->rng.randSeed()),
        }
    };

    return def;
}

QPointF RectExperiment::foodPos(const QRectF &area, QPointF &center, int &left) const {
    const QRectF inner = area.adjusted(1, 1, -1, -1);
    if (!patches)
        return randQPointInRect(inner);

    if (left <= 0) { // пятно израсходовано, переносим
        center = randQPointInRect(inner);
        left = patch_food;
    }
    --left;

    const QPointF half(patch_radius, patch_radius);
    return randQPointInRect(QRectF(center - half, center + half).intersected(inner));
}

void RectExperiment::onAgentBorn(Uuid agent_id, Uuid parent_id) {
    if (parent_id.empty()) return;

    for (auto &info : rects) {
        if (info.agents.contains(parent_id)) {

            info.agents.insert(agent_id);

            break;
        }
    }
}

void RectExperiment::onAgentDeath(Uuid agent_id) {
    for (auto &info : rects) {
        if (info.agents.contains(agent_id)) {
            info.agents.erase(agent_id);

            if (info.agents.empty()) {
                createObsRect(info.rect.adjusted(3, 3, -3, -3));
                createObsRect(info.rect.adjusted(10, 10, -10, -10));
            }

            break;
        }
    }
}

void RectExperiment::onFoodEat(Uuid agent_id, const Uuid food_id) {
    for (auto &info : rects) {
        if (info.food.contains(food_id)) {
            info.food.erase(food_id);
        }
    }
}

void RectExperiment::onRedCircle(Uuid agent_id, const Uuid red_id) {
    for (auto &info : rects) {
        if (info.reds.contains(red_id)) {
            info.reds.erase(red_id);
        }
    }
}

RectExperiment::RectExperiment() {

}

void RectExperiment::preFirstTick(TickContext &ctx) {
    MainExperiment::preFirstTick(ctx); // bind ctx_

    rect = QRectF{-rect_size/2, -rect_size/2, rect_size, rect_size};

    constexpr int space = 5; // м

    // отношение ширины всей сетки к высоте
    const double aspect = 16.0 / 9.0;
    const double cell_w = rect.width() + 1 + space;
    const double cell_h = rect.height() + 1 + space;
    const int cols = std::max(1, static_cast<int>(std::ceil(std::sqrt(nums * aspect * cell_h / cell_w))));

    for (int i = 0; i < nums; i++) {
        auto new_rect = rect;
        new_rect.translate((i % cols) * (rect.width() + 1 + space),
                           (i / cols) * (rect.height() + 1 + space));

        std::unordered_set<Uuid, UuidHash> food;
        std::unordered_set<Uuid, UuidHash> reds;

        // границы
        auto obs = createObsRect(new_rect);

        // агенты
        auto def = agent_def(new_rect);
        if (genome_ != Genome{})
            def.agent_config.genome = genome_;
        auto agent_id = spawnAgent(def);

        // еда
        QPointF patch_center;
        int patch_left = 0;
        for (int j = 0; j < init_food; j++) {
            food.insert(spawnFood(foodPos(new_rect, patch_center, patch_left)));
        }
        for (int j = 0; j < init_reds; j++) {
            reds.insert(spawnRedCircle(randQPointInRect(new_rect)));
        }

        rects.push_back({
            .rect = new_rect,
            .agents = std::unordered_set<Uuid, UuidHash>{agent_id},
            .obs = obs,
            .food = food,
            .reds = reds,
            .patch_center = patch_center,
            .patch_left = patch_left,
        });
    }
}

void RectExperiment::onTick(TickContext &ctx) {
    MainExperiment::onTick(ctx); // main logic

    for (auto &info : rects) {
        if (info.food.size() < min_food) {
            info.food.insert(spawnFood(foodPos(info.rect, info.patch_center, info.patch_left)));
        }

        if (info.reds.size() < min_reds) {
            info.reds.insert(spawnRedCircle(randQPointInRect(info.rect)));
        }
    }
}


ExperimentVarsDeclare RectExperiment::experimentVars() {
    auto main = MainExperiment::experimentVars();

    ExperimentVarsDeclare my = {
        EV(1,  "Геном (оставьте пустым для рандома)", &genome_),
        EVN(2, "Размер квадрата (a)",                 &rect_size,  1,250),
        EVN(3, "Количество квадратов",                &nums,       1,1000),
        EVN(4, "Минимум еды в квадрате",              &min_food,   1,1000),
        EVN(5, "Начальное кол-во еды в квадрате",     &init_food,  1,1000),
        EVN(6, "Начальное количество красных кружков",&init_reds,  1,1000),
        EVN(7, "Минимальное количество красных кружков",&min_reds, 1,1000),
        EVN(8, "Еда пятнами (0/1)",                   &patches,    0,1),
        ExperimentVarDeclare::Separator(),
    };

    my.insert(my.end(), main.begin(), main.end());

    return my;
}