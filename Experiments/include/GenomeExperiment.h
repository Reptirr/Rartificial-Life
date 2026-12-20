#pragma once
#include <../../Core/Simulation/Model/include/Experiment.h>
#include <../../Core/Simulation/Utils/include/GenomeRandomizer.h>
#include <RandomGenerator.h>
#include <../../Core/Simulation/Managers/include/SimulationStorage.h>
#include <World.h>
#include <WorldStorage.h>
#include <AgentBody.h>

/*
 * 1 агент. смотрим на то сколько еды сьел за свою жизнь агенты. из-за большого тпс успевают пройти много агентов, результат смотрим на графике
 */
class GenomeExperiment : public Experiment {
    Genome genome;
    unsigned int ll{};

    void createObsRect(QRectF rect) {
        // создаём границы карты
        auto create_obs = [this](QRectF rect) {
            ctx_->world->addObstacle(rect.center(), rect, Qt::cyan);
        };

        constexpr qreal wall = 1.0; // толщина стен, м

        // верхняя стена (с угловыми заходами, чтобы углы были закрыты)
        create_obs(QRectF(rect.left() - wall, rect.top() - wall,
                          rect.width() + 2 * wall, wall));
        // нижняя стена
        create_obs(QRectF(rect.left() - wall, rect.bottom(),
                          rect.width() + 2 * wall, wall));
        // левая стена
        create_obs(QRectF(rect.left() - wall, rect.top(),
                          wall, rect.height()));
        // правая стена
        create_obs(QRectF(rect.right(), rect.top(),
                          wall, rect.height()));
    }

protected:
    CollisionListeners collisionListeners() override {
        return {
            {
                {EntityKind::AGENT_BODY, EntityKind::FOOD},
                [&](WorldEntity *entity1, WorldEntity *entity2) {
                    ctx_->world->getStorage()->getAgentBody(entity1->getId())->getEnergy() += 10;

                    ctx_->world->remove(entity2->getId());

                    statistics_.foodEaten(ctx_->tick_i, {}, {});
                }
            }
        };
    }

public:
    ExperimentVarsDeclare experimentVars() override {
        return {
            {.name = "Genome", .var = Genome{}}
        };
    }

    void setVars(std::vector<ExperimentVar> vars) override {
        my_assert(vars.size() == 1);
        my_assert(my::holds<Genome>(vars[0]));

        genome = my::get<Genome>(vars[0]);
    }

    void preFirstTick(TickContext &ctx) override {
        bindContext(ctx);

        // создаем квадрат с фиксированной едой
        if (!ll) createObsRect({-25, -25, 50, 50});

        // еда
        for (int i = 0; i < 500 - ctx.world->getStorage()->getFood().size(); i++) {
            spawnFood({ctx_->rng.randReal(-20, 20), ctx_->rng.randReal(-20, 20)});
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
        std::vector<Uuid> deaths;

        for (auto &agent_id : ctx.sim_storage->agents() | std::views::keys) {
            auto *agent_body = ctx.world->getStorage()->getAgentBody(agent_id);

            if (agent_body->getEnergy() <= 0) {
                deaths.push_back(agent_id);
            } else {
                agent_body->getEnergy() -= 0.0067;
            }
        }

        // deaths
        for (auto &id : deaths) {
            deathAgent(id);
        }

        if (ctx.sim_storage->agents().size() == 0)
            preFirstTick(ctx);
    }

    SimulationDef simDef() override {
        return {
            .experiment = this,
            .need_tps = 5000,
            .dt = 0.005
        };
    }
};
