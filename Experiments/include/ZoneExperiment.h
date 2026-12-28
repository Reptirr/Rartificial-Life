#pragma once

#include <AgentBody.h>
#include <GenomeRandomizer.h>
#include <MainExperiment.h>
#include <Model.h>
#include <SimulationStorage.h>
#include <World.h>
#include <WorldStorage.h>

#include <iostream>
#include <numbers>
#include <ranges>
#include <unordered_set>

// 4 зоны: 1 (старт) -> 2 и 3 (две ветки) -> 4 (общая, большая)
class ZoneExperiment : public MainExperiment {
    struct Zone {
        QRectF rect;
        int max_food{};   // потолок еды в зоне
        int interval{};   // тиков между появлениями
        int clump{1};     // сколько еды появляется за раз
        std::unordered_set<Uuid, UuidHash> food;
    };

    Zone zones[4];
    std::vector<QRectF> walls; // внутренние препятствия, чтобы еда не появлялась внутри

    Genome genome_{};
    double a{35};      // сторона малой зоны
    double b{71};      // ширина 4 зоны
    double gap{8};     // ширина прохода
    int start_agents{30};

    void addWall(const QRectF &r) {
        ctx_->world->addObstacle(r.center(), r, Qt::darkMagenta);
        walls.push_back(r);
    }

    // вертикальная стена с двумя проходами
    void addGate(double x, double h) {
        const double g1 = a / 2, g2 = a + 1 + a / 2;
        addWall(QRectF(x, 0, 1, g1 - gap / 2));
        addWall(QRectF(x, g1 + gap / 2, 1, g2 - g1 - gap));
        addWall(QRectF(x, g2 + gap / 2, 1, h - g2 - gap / 2));
    }

    void addBlocks(const QRectF &zone, int count) {
        const QRectF inner = zone.adjusted(6, 6, -6, -6); // проходы не перекрываем
        for (int i = 0; i < count; i++) {
            const QPointF c = randQPointInRect(inner);
            const QSizeF size = i % 2 ? QSizeF(6, 1) : QSizeF(1, 6);
            addWall(QRectF(c.x() - size.width() / 2, c.y() - size.height() / 2,
                           size.width(), size.height()));
        }
    }

    bool insideWall(const QPointF &p) const {
        for (const auto &w : walls)
            if (w.adjusted(-0.5, -0.5, 0.5, 0.5).contains(p)) return true;
        return false;
    }

    // одна порция еды: при clump > 1 кучка радиусом 3 м
    void spawnPortion(Zone &z) {
        const QRectF inner = z.rect.adjusted(1, 1, -1, -1);
        QRectF area = inner;
        if (z.clump > 1) {
            const QPointF c = randQPointInRect(inner);
            area = QRectF(c.x() - 3, c.y() - 3, 6, 6).intersected(inner);
        }
        for (int i = 0; i < z.clump && static_cast<int>(z.food.size()) < z.max_food; i++) {
            const QPointF p = randQPointInRect(area);
            if (!insideWall(p)) z.food.insert(spawnFood(p));
        }
    }

    void printZones(TickContext &ctx) const {
        int count[4]{};
        for (const auto &id : ctx.sim_storage->agents() | std::views::keys) {
            const auto *body = ctx.world->getStorage()->getObject(id);
            const auto pos = b2Body_GetPosition(body->getBodyId());
            for (int i = 0; i < 4; i++)
                if (zones[i].rect.contains(QPointF(pos.x, pos.y))) count[i]++;
        }
        std::cout << "tick " << ctx.tick_i << " zones: "
                  << count[0] << ' ' << count[1] << ' '
                  << count[2] << ' ' << count[3] << std::endl;
    }

protected:
    void onFoodEat(Uuid agent_id, Uuid food_id) override {
        for (auto &z : zones) z.food.erase(food_id);
    }

public:
    void preFirstTick(TickContext &ctx) override {
        MainExperiment::preFirstTick(ctx); // bind ctx_

        const double h = 2 * a + 1;
        const double x4 = 2 * a + 2;

        // границы мира
        createObsRect(QRectF(0, 0, x4 + b, h));

        // стены между зонами
        addGate(a, h);
        addGate(2 * a + 1, h);
        addWall(QRectF(a + 1, a, a, 1)); // между 2 и 3

        //           прямоугольник              еда  интервал кучка
        zones[0] = {QRectF(0, 0, a, h),          40,  200,   1};
        zones[1] = {QRectF(a + 1, 0, a, a),     120, 1500,  30};
        zones[2] = {QRectF(a + 1, a + 1, a, a),  60,  100,   1};
        zones[3] = {QRectF(x4, 0, b, h),        300,  600,  30};

        addBlocks(zones[2].rect, 6);
        addBlocks(zones[3].rect, 15);

        // начальная еда
        for (auto &z : zones)
            for (int tries = 0; tries < z.max_food && static_cast<int>(z.food.size()) < z.max_food; tries++)
                spawnPortion(z);

        // агенты только в стартовой зоне
        for (int i = 0; i < start_agents; i++) {
            AgentDef def = {
                .agent_body_config = {
                    .pos = randPosInRect(zones[0].rect.adjusted(2, 2, -2, -2)),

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
            if (genome_ != Genome{})
                def.agent_config.genome = genome_;
            spawnAgent(def);
        }
    }

    void onTick(TickContext &ctx) override {
        MainExperiment::onTick(ctx); // main logic

        for (auto &z : zones)
            if (ctx.tick_i % z.interval == 0 && static_cast<int>(z.food.size()) < z.max_food)
                spawnPortion(z);

        if (ctx.tick_i % 5000 == 0) printZones(ctx);
    }

    ExperimentVarsDeclare experimentVars() override {
        auto main = MainExperiment::experimentVars();

        ExperimentVarsDeclare my = {
            EV(1,  "Геном (оставьте пустым для рандома)", &genome_),
            EVN(2, "Сторона малой зоны",                  &a,            20,250),
            EVN(3, "Ширина 4 зоны",                       &b,            20,500),
            EVN(4, "Ширина прохода",                      &gap,          2,15),
            EVN(5, "Начальное кол-во агентов",            &start_agents, 1,500),
            ExperimentVarDeclare::Separator(),
        };

        my.insert(my.end(), main.begin(), main.end());

        return my;
    }
};