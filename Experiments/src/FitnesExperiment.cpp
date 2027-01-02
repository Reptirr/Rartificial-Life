#include <GenomeRandomizer.h>
#include <iostream>
#include <Model.h>
#include <FitnesExperiment.h>
#include <SimulationStorage.h>
#include <World.h>
#include <WorldStorage.h>

AgentDef FitnesExperiment::agent_def(QRectF spawn_rect) {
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

QPointF FitnesExperiment::foodPos(const QRectF &area, QPointF &center, int &left) const {
    const QRectF inner = area.adjusted(1, 1, -1, -1);
    if (!patches)
        return randQPointInRect(inner);

    if (left <= 0) { // пятно израсходовано, переносим
        center = randQPointInRect(inner);
        left = patch_food;
    }
    --left;

    constexpr QPointF half(patch_radius, patch_radius);
    return randQPointInRect(QRectF(center - half, center + half).intersected(inner));
}

void FitnesExperiment::onAgentBorn(Uuid agent_id, Uuid parent_id) {
    agent_infos[agent_id] = {};
    agent_infos[agent_id].genome = ctx_->sim_storage->getAgent(agent_id)->getBrain()->getStorage().getGenome();

    if (parent_id.empty()) return; // у основателей нет родителя

    agent_infos[parent_id].children += 1;

    for (auto &info : rects) {
        if (info.agents.contains(parent_id)) {
            info.agents.insert(agent_id);
            break;
        }
    }
}

void FitnesExperiment::onAgentDeath(Uuid agent_id) {
    for (auto &info : rects) {
        if (info.agents.contains(agent_id)) {
            info.agents.erase(agent_id);

            // метка что рект умер
            if (info.agents.empty()) {
                // внутренние квадраты ставим, только если их сторона положительна
                for (const double margin : {3.0, 10.0}) {
                    const QRectF inner = info.rect.adjusted(margin, margin, -margin, -margin);
                    if (inner.width() <= 0 || inner.height() <= 0) continue;

                    auto obs = createObsRect(inner);
                    info.obs.insert(info.obs.end(), obs.begin(), obs.end());
                }
            }

            break;
        }
    }
}

void FitnesExperiment::onFoodEat(Uuid agent_id, const Uuid food_id) {
    agent_infos[agent_id].food_eaten += 1;

    for (auto &info : rects) {
        if (info.food.contains(food_id)) {
            info.food.erase(food_id);
        }
    }
}

void FitnesExperiment::onRedCircle(Uuid agent_id, const Uuid red_id) {
    for (auto &info : rects) {
        if (info.reds.contains(red_id)) {
            info.reds.erase(red_id);
        }
    }
}

void FitnesExperiment::preFirstTick(TickContext &ctx) {
    MainExperiment::preFirstTick(ctx); // bind ctx_
    generation_start = ctx.tick_i; // цена мозга считается от начала поколения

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
        const bool has_best = genome_ != Genome{};
        if (i < std::ssize(genomes_)) {
            def.agent_config.genome = genomes_[i];
        }
        else if (has_best) {
            def.agent_config.genome = genome_;
        }
        else {
            def.agent_config.genome = GenomeRandomizer::randomizing(ctx.rng.randSeed());
        }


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

void FitnesExperiment::onTick(TickContext &ctx) {
    MainExperiment::onTick(ctx); // main logic

    for (auto &info : rects) {
        if (info.food.size() < min_food) {
            info.food.insert(spawnFood(foodPos(info.rect, info.patch_center, info.patch_left)));
        }

        if (info.reds.size() < min_reds) {
            info.reds.insert(spawnRedCircle(randQPointInRect(info.rect)));
        }
    }


    // следующее поколение
    if (ctx.sim_storage->agents().empty()) {
        // удаляем все
        for (auto &info : rects) {
            for (auto &id : info.food) {
                ctx.world->remove(id);
            }
            for (auto &id : info.obs) {
                ctx.world->remove(id);
            }
            for (auto &id : info.reds) {
                ctx.world->remove(id);
            }
        }
        rects.clear();


        std::vector<AgentInfo> sorted_infos;
        for (auto &info : agent_infos | std::views::values) {
            sorted_infos.push_back(info);
        }
        std::ranges::sort(sorted_infos, [](const AgentInfo &a, const AgentInfo &b) {
            return a.children + a.food_eaten > b.children + b.food_eaten;
        });

        // оставляем 10 лучших
        if (sorted_infos.size() > 10)
            sorted_infos.erase(sorted_infos.begin() + 10, sorted_infos.end());

        // новое поколение: немного лучших без изменений, немного случайных, остальное - мутанты лучших
        const int elite   = std::min<int>(std::max(1, nums / 10), sorted_infos.size());
        const int randoms = nums / 10;

        genomes_.clear();
        for (int i = 0; i < nums; i++) {
            if (i < elite) {
                genomes_.push_back(sorted_infos[i].genome);
            }
            else if (i < nums - randoms) {
                auto &parent = sorted_infos[(i - elite) % sorted_infos.size()];
                genomes_.push_back(GenomeRandomizer::randomize(parent.genome, ctx.rng.randSeed()));
            }
            else {
                genomes_.push_back(GenomeRandomizer::randomizing(ctx.rng.randSeed()));
            }
        }

        std::cout << "new epoch; food: " << sorted_infos[0].food_eaten << "; children: " << sorted_infos[0].children << std::endl;

        agent_infos.clear(); // фитнес считаем заново в каждом поколении

        // новое поколение
        preFirstTick(ctx);
    }
}


ExperimentVarsDeclare FitnesExperiment::experimentVars() {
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