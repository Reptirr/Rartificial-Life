#include <AgentBody.h>

std::vector<QColor> AgentBody::getVision() const {
    return sense_getter_->getVision(
        this_id_,
        conf_.fov,
        conf_.rays,
        100,
        QColorConstants::Cyan,
        this_id_
    );
}

std::vector<double> AgentBody::getTouches() const {
    return sense_getter_->getTouch(
        this_id_,
        conf_.touch_points,
        conf_.min_force,
        conf_.max_force
    );
}

std::vector<NeuronGroup> AgentBody::getInputNeuronGroups() const {
    std::vector<NeuronGroup> groups;

    // vision
    groups.push_back({
        .num = conf_.rays*3,
        .align = BrainAlign::Left_Top
    });

    // touches
    groups.push_back({
        .num = conf_.touch_points,
        .align = BrainAlign::Left_Bottom,
    });

    // energy
    groups.push_back({
        .num = 1,
        .align = BrainAlign::Bottom_Left
    });

    return groups;
}

std::vector<NeuronGroup> AgentBody::getOutputNeuronGroups() const {
    std::vector<NeuronGroup> groups;

    // move
    groups.push_back({
        .num = conf_.move_dirs,
        .align = BrainAlign::Right_Top
    });

    // rotate
    groups.push_back({
        .num = 2,
        .align = BrainAlign::Right_Bottom
    });

    return groups;
}

std::vector<double> AgentBody::getInput() const {
    std::vector<double> input;

    // vision
    for (auto color : getVision()) {
        for (int i = 0; i < 3; i++) {
            double intens{};
            switch (i) {
                case 0:
                    intens = color.redF();
                    break;
                case 1:
                    intens = color.greenF();
                    break;
                case 2:
                    intens = color.blueF();
                    break;
            }

            input.push_back(intens);
        }
    }

    // touches
    for (auto &v : getTouches()) input.push_back(v);

    // energy
    input.push_back(energy / max_energy_);


    return input;
}

void AgentBody::handleOutput(std::vector<bool> neurons) const {
    my_assert(neurons.size() == conf_.move_dirs+2);

    int i = 0;

    // move
    b2Vec2 out_move{};
    for (; i < conf_.move_dirs; i++) {
        bool move = neurons[i];
        double move_angle = i / static_cast<double>(conf_.move_dirs) * std::numbers::pi*2;

        b2Vec2 dir = { (float)std::cos(move_angle), (float)std::sin(move_angle) };

        out_move += dir * move;
    }
    executor_->push({
        .type = WorldCommandType::AGENT_BODY_MOVE,
        .data = {
            {"agentbody", this_id_.toString()},
            {"vec_x", std::to_string(out_move.x)},
            {"vec_y", std::to_string(out_move.y)}
        }
    });


    // rotate
    double rot_force = static_cast<int>(neurons[i]) - static_cast<int>(neurons[i + 1]);
    i += 2;

    force_applied_ += std::hypot(out_move.x, out_move.y) + 0.3 * std::abs(rot_force);

    if (rot_force != 0) {
        executor_->push({
            .type = WorldCommandType::AGENT_BODY_ROTATE,
            .data = {
                {"agentbody", this_id_.toString()},
                {"force", std::to_string(0.3 * rot_force)}
            }
        });
    }
}

EntityKind AgentBody::kind() const {
    return EntityKind::AGENT_BODY;
}

void AgentBody::onUpdate() const {
    data_collector_->onUpdate(this_id_);
}

void AgentBody::setMaxEnergy(double max_energy) {
    max_energy_ = max_energy;
}

double & AgentBody::getEnergy() {
    return energy;
}

double AgentBody::getAppliedForce() {
    return std::exchange(force_applied_, 0.0);
}

AgentBodyConfig AgentBody::getAgentBodyConfig() const {
    return conf_;
}
