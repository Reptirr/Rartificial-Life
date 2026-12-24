#pragma once

#include <Model.h>
#include <World.h>
#include <WorldStorage.h>
#include <QRectF>

/*
 * 1 агент. смотрим на то сколько еды сьел за свою жизнь агенты. из-за большого тпс успевают пройти много агентов, результат смотрим на графике
 */
class GenomeExperiment : public MainExperiment {
    Genome genome;
    int min_food{};
    int init_food{};

    QRectF rect{-25, -25, 50, 50};

public:
    ExperimentVarsDeclare experimentVars() override {
        auto m = MainExperiment::experimentVars();

        auto my = ExperimentVarsDeclare{
            EV("Геном прародителя",        Genome{}),
            EVN("Минимум еды",             200, 1,1000),
            EVN("Начальное количество еды",300, 1,1000),
            ExperimentVarDeclare::Separator(),
        };

        my.insert(my.end(), m.begin(), m.end());

        return my;
    }

    void setVars(std::vector<ExperimentVar> vars) override {
        int i{};

        genome = my::get<Genome>(vars[i++]);
        min_food = my::get<int>(vars[i++]);
        init_food = my::get<int>(vars[i++]);

        MainExperiment::setVars(vars, i);
    }

    void preFirstTick(TickContext &ctx) override {
        MainExperiment::preFirstTick(ctx);

        // еда
        for (int i = 0; i < 500 - ctx.world->getStorage()->getFood().size(); i++) {
            spawnFood(randQPointInRect(rect));
        }

        // агент
        AgentDef def = {
            .agent_body_config = {
                .pos = {},
                .rays = 20,
                .fov = std::numbers::pi/2,
                .move_dirs = 5
            },
            .agent_config = {
                .genome = genome
            }
        };

        spawnAgent(def);
    }

    void onTick(TickContext &ctx) override {
        MainExperiment::onTick(ctx);

        if (ctx.world->getStorage()->getFood().size() < min_food) {
            spawnFood(randQPointInRect(rect));
        }
    }
};
