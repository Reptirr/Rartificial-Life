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

void RectExperiment::onAgentDeath(Uuid agent_id) {
    for (auto &info : rects) {
        if (info.agent == agent_id) {
            info.agent = {};
        }
    }
}

void RectExperiment::onFoodEat(Uuid agent_id, Uuid food_id) {
    for (auto &info : rects) {
        if (info.food.contains(food_id)) {
            info.food.erase(food_id);
        }
    }
}

RectExperiment::RectExperiment() {

}

void RectExperiment::preFirstTick(TickContext &ctx) {
    MainExperiment::preFirstTick(ctx); // bind ctx_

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

        // границы
        auto obs = createObsRect(new_rect);

        // агенты
        auto def = agent_def(new_rect);
        if (genome_ != Genome{})
            def.agent_config.genome = genome_;
        auto agent_id = spawnAgent(def);

        // еда
        for (int j = 0; j < init_food; j++) {
            food.insert(spawnFood(randQPointInRect(new_rect.adjusted(1, 1, -1, -1))));
        }

        rects.push_back({
            .rect = new_rect,
            .agent = agent_id,
            .obs = obs,
            .food = food,
        });
    }
}

void RectExperiment::onTick(TickContext &ctx) {
    MainExperiment::onTick(ctx); // main logic

    for (auto &info : rects) {
        if (info.food.size() < min_food) {
            info.food.insert(spawnFood(randQPointInRect(info.rect.adjusted(1, 1, -1, -1))));
        }
    }
}


ExperimentVarsDeclare RectExperiment::experimentVars() {
    auto main = MainExperiment::experimentVars();

    ExperimentVarsDeclare my = {
        EV("Геном (оставьте пустым для рандома)", Genome{}),
        EVN("Размер квадрата (a)",             35.0,  1,250),
        EVN("Количество квадратов",            30,    1,500),
        EVN("Минимум еды в квадрате",          100,   1,1000),
        EVN("Начальное кол-во еды в квадрате", 230,   1,1000),
        ExperimentVarDeclare::Separator(),
    };

    my.insert(my.end(), main.begin(), main.end());

    return my;
}

void RectExperiment::setVars(std::vector<ExperimentVar> vars) {
    int i{};

    genome_ = my::get<Genome>(vars[i++]);
    const auto a = my::get<double>(vars[i++]);
    rect = QRectF{-a/2, -a/2, a, a};
    nums = my::get<int>(vars[i++]);
    min_food = my::get<int>(vars[i++]);
    init_food = my::get<int>(vars[i++]);


    MainExperiment::setVars(vars, i);
}




