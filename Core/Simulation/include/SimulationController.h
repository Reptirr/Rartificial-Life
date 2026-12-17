#pragma once

#include <Model.h>
#include <SimulationStorage.h>
#include <Uuid.h>
#include <World.h>

class World;


class SimulationController {
    World &world_;
    SimulationStorage &storage_;

    IdConsumer deathCons;

public:
    explicit SimulationController(World &world, SimulationStorage &storage)
        : world_(world), storage_(storage) {
    }

    void setDeathCons(const IdConsumer &cons) {
        deathCons = cons;
    }

    Uuid createAgent(AgentDef &agent_def);

    Uuid createAgent(const Uuid &parent_id);

    void deleteAgent(const Uuid &id) {
        deathCons(id);

        auto *agent = storage_.removeAgent(id);
        delete agent;

        world_.remove(id);
    }
};
