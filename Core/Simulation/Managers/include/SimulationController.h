#pragma once

#include <SimulationStorage.h>
#include <Uuid.h>
#include <World.h>
#include <QCoreApplication>

struct AgentDef;
class World;


class SimulationController {
    RngObject &rng;
    World &world_;
    SimulationStorage &storage_;

    IdConsumer deathCons;

public:
    explicit SimulationController(World &world, SimulationStorage &storage, RngObject &rng)
        : rng(rng), world_(world), storage_(storage) {
    }

    void setDeathCons(const IdConsumer &cons) {
        deathCons = cons;
    }

    Uuid createAgent(AgentDef &agent_def);
    Uuid createAgent(const Uuid &parent_id);
    void deleteAgent(const Uuid &id) {
        deathCons(id);

        auto *agent = storage_.removeAgent(id);
        // удаляем в UI-потоке после agentDeath: вкладка мозга успеет закрыться, пока мозг жив
        QMetaObject::invokeMethod(QCoreApplication::instance(), [agent] { delete agent; }, Qt::QueuedConnection);

        world_.remove(id);
    }
    void handleDopamineSignal(Uuid agent_id, double d) const;
};
