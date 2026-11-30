#include <AgentBody.h>
#include <WorldExecutor.h>
#include <Uuid.h>

void WorldExecutor::handleCmdFabric(const WorldCommand &cmd) {
    auto &data = cmd.data;

    switch (cmd.type) {
        case WorldCommandType::NONE:
            break;

        case WorldCommandType::AGENT_BODY_MOVE: {
            Uuid agentbody_id(data.at("agentbody"));

            auto vec_x = std::stod(data.at("vec_x"));
            auto vec_y = std::stod(data.at("vec_y"));

            if (!storage_->getObjects().contains(agentbody_id)) return;

            controller_->setVel(agentbody_id, {(float)vec_x, (float)vec_y});

            return;
        }

        case WorldCommandType::AGENT_BODY_ROTATE: {
            Uuid agentbody_id(data.at("agentbody"));
            auto force = std::stod(data.at("force"));

            if (!storage_->getObjects().contains(agentbody_id)) return;

            controller_->rotate(agentbody_id, force);

            return;
        }
    }
}
