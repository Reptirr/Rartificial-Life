#pragma once
#include <BrainView.h>
#include <Experiment.h>
#include <Model.h>
#include <QObject>
#include <SimulationRunner.h>
#include <SimulationStorage.h>
#include <World.h>
#include <WorldView.h>

enum class ChartType;

class Simulation : public QObject {
    Q_OBJECT

    RngObject rng; // global; gives seed to agents,experiment

    World world_;
    SimulationStorage storage_;
    SimulationController controller_{world_, storage_, rng};
    SimulationRunner *runner_{};


    SimulationDef def_;


signals:
    void agentBirth(Uuid id);
    void agentDeath(Uuid id);
    void simLife(bool running);

    void tpsValue(double tps);
    void foodValue(int num);

    void newTick(unsigned int tick);
    void seedValue(unsigned int seed);

    void newStatistics(my::unordered_map<ChartType, QList<QPointF>>);

public: // slots
    void onSimLifeToggle() {
        runner_->toggle();

        emit simLife(runner_->running());
    }

    void onNeedTpsChanged(const double need_tps) const {
        runner_->setNeedTps(need_tps);
    }

    void newStatisticsRequest() {
        emit newStatistics(def_.experiment->newStatistics());
    }

public:
    explicit Simulation(const SimulationDef &def) : world_(def.dt), def_(def) {
        controller_.setDeathCons([&](const Uuid &id) { emit agentDeath(id); });

        world_.setCollisionListener([&](WorldEntity *a, WorldEntity *b) {
            def_.experiment->onCollision(a, b);
        });

        runner_ = new SimulationRunner(this, &controller_, &storage_, def,
                                       [&](double tps) { emit tpsValue(tps); },
                                       [&](int tick) { emit newTick(tick); }
        );
    }

    void connectUIBrain(BrainView *view, const Uuid &agent) const {
        auto *brain = storage_.getAgent(agent)->getBrain();

        view->connectWithBrain(brain);
    }
    void connectUIWorld(WorldView *view) {
        view->connectWorld(&world_);
    }

    void init() const {
        runner_->init();
    }

    void setSeed(const uint64_t seed) {
        runner_->setSeed(seed);

        rng.seed();
        std::cout << "before: " << rng.randSeed() << std::endl;
        rng.seed(seed);
        std::cout << "after: " << rng.randSeed() << std::endl;
        emit seedValue(seed);
    }

    World *getWorld() {
        return &world_;
    }
    const my::unordered_map<Uuid, Agent *, UuidHash>& getAgents() {
        return storage_.agents();
    }

    ~Simulation() override {
        delete runner_;
        delete def_.experiment;
    }
};
