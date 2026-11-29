#pragma once
#include <BrainComponent.h>
#include <BrainMap.h>
#include <Command.h>
#include <DataCollector.h>
#include <Executable.h>
#include <Executor.h>
#include <random>
#include <RandomGenerator.h>
#include <unordered_set>
#include <utility>
#include <Uuid.h>

struct AxonNode {
    BrainPoint point{};
    double angle{};
    Uuid synaps{}; // nil если у него синапса нет, айди синапса если есть
    int previous_node{-1}; // индекс в векторе

    std::string toString() const {
        return "AxonNode{point=(" + std::to_string(point.x) + ", " + std::to_string(point.y) + ")"
             + ", synaps=" + synaps.toString()
             + ", previous_node=" + std::to_string(previous_node) + "}";
    }
};

class Synaps;

class Axon : public Executable, public BrainComponent {
    SubMap *sub_map_{};

    std::unordered_set<Uuid, UuidHash> synapses_{};
    Uuid neuron_{};

    // growing
    std::vector<AxonNode> nodes_{};
    std::unordered_set<int> head_nodes_; // они растут
    int branches_num_{};

    double angle_deviation{};
    double default_step{};
    double step_deviation{};
    double search_dendrite_r{};
    int max_nodes = 200;
    std::unordered_set<Uuid, UuidHash> move_proteins_;
    std::unordered_set<Uuid, UuidHash> avoid_proteins_;

    double new_branch_chance{};
    double new_branch_angle_share{};
    double new_branch_angle_negative_angle_chance{};
    double max_branches{};
    
    void handleAngle(BrainPoint point, double &angle) {
        double res_angle{angle};
        
        constexpr double influence = 0.1;

        bool has_influence = false;

        // proteins
        for (const auto* protein : sub_map_->subsAtPoint(point)) {
            const Uuid id(protein->id);

            const bool move = move_proteins_.contains(id);
            const bool avoid = avoid_proteins_.contains(id);

            if (!move && !avoid)
                continue;

            has_influence = true;

            double target_angle = angleFrom(point, protein->point);

            // для избегания разворачиваем направление на 180
            if (avoid)
                target_angle += std::numbers::pi;

            const double delta = std::remainder(target_angle - res_angle, 2*std::numbers::pi);

            res_angle += delta * influence;
        }

        if (!has_influence)
            res_angle = Rng::normal(res_angle, angle_deviation);

        res_angle = std::remainder(res_angle, 2*std::numbers::pi);

        angle = res_angle;


        // меняем направление на центр при выходе за границу
        if (!(point.x >= -1.0 && point.x <= 1.0 &&
            point.y >= -1.0 && point.y <= 1.0)) {

            double target_angle = angleFrom(point, {});
            double delta = std::remainder(
                target_angle - angle,
                2.0 * std::numbers::pi
            );

            angle += delta * 0.3;
        }

    }

protected:
    void onSetThisId() override {
        nodes_.push_back({
            .point = point_,
            .previous_node = -1 // корень
        });

        head_nodes_.insert(0); // корень

        executor_->pushPlan(2, {
            .type = AXON_GREW,
            .data = {
                {"axon", this_id_}
            }
        });

        executor_->pushPlan(2, {
            .type = AXON_BRANCH,
            .data = {
                {"axon", this_id_}
            }
        });
    }

public:
    explicit Axon(Executor *executor, Uuid neuron) : Executable(executor), neuron_(neuron) {

    }

    void handleProtein(SubMap &sub_map, const Genome &genome) override {
        sub_map_ = &sub_map;
        const auto proteins = sub_map.subsAtPoint(point_);

        GenBlock genblock;
        if (proteins.size() == 0) {
            genblock = genome.genblocks.at(0);
        } else {
            genblock = genome.genblocks.at(proteins.at(0)->genblock_i);
        }

        // move/avoid proteins - convert string IDs to Uuid
        move_proteins_.clear();
        avoid_proteins_.clear();
        for (const auto& id : genblock.axon_move_proteins) {
            move_proteins_.insert(Uuid(id));
        }
        for (const auto& id : genblock.axon_avoid_proteins) {
            avoid_proteins_.insert(Uuid(id));
        }

        auto dscr = [&](std::string s) {
            if (genblock.contains(s)) return std::stod(genblock.at(s));
            return std::stod(genome.genblocks.at(0).at(s));
        };

        angle_deviation = dscr(Gen::AXON_ANGLE_DEVIATION);
        default_step = dscr(Gen::AXON_DEFAULT_STEP);
        step_deviation = dscr(Gen::AXON_STEP_DEVIATION);
        search_dendrite_r = dscr(Gen::AXON_SEARCH_DENDRITE_R);
        max_nodes = dscr(Gen::AXON_MAX_NODES);
        new_branch_chance = dscr(Gen::AXON_NEW_BRANCH_CHANCE);
        new_branch_angle_negative_angle_chance = dscr(Gen::AXON_NEW_BRANCH_NEGATIVE_ANGLE_CHACNE);
        new_branch_angle_share = dscr(Gen::AXON_NEW_BRANCH_ANGLE_SHARE);
        max_branches = dscr(Gen::AXON_MAX_BRANCHES);
    }

    void addSynaps(const Uuid& synaps, int node_i) {
        synapses_.insert(synaps);
        if (node_i >= 0)
            nodes_.at(node_i).synaps = synaps;

        data_collector_->onUpdate(this_id_);
    }

    void putSpike() const {
        for (auto synaps : synapses_) {
            executor_->push(Command{
                .type = SYNAPS_GET_SPIKE,
                .data = {
                    {"synaps", synaps}
                }
            });
        }
    }

    void handleGrow() {
        if (nodes_.size() >= max_nodes) {
            return;
        }

        std::unordered_set<int> new_head_nodes{};

        // по каждому хеду проходим и растим его
        for (auto head_i : head_nodes_) {
            auto &node = nodes_.at(head_i);

            handleAngle(node.point, node.angle);

            // move
            auto step = Rng::normal(default_step, step_deviation);
            auto new_node_point = pointByAngle(node.point, node.angle, step);

            nodes_.push_back({
                .point = new_node_point,
                .angle = node.angle,
                .previous_node = head_i
            });
            auto &new_node = nodes_.at(nodes_.size()-1);

            // check for dendrites
            bool dendrited{};
            for (auto dendrite_id : brain_map_->searchDendrite(new_node.point, search_dendrite_r)) {
                executor_->push({
                    .type = CREATE_SYNAPS,
                    .data = {
                        {"axon", this_id_},
                        {"dendrite", dendrite_id},
                        {"node_i", std::to_string(nodes_.size()-1)}
                    }
                });

                dendrited = true;
                break;
            }

            if (!dendrited) {
                new_head_nodes.insert(nodes_.size()-1); // last appended node
            }

        }

       head_nodes_ = new_head_nodes;

        // reproduce event
        executor_->pushPlan(2, {
            .type = AXON_GREW,
            .data = {
                {"axon", this_id_}
            }
        });

        data_collector_->onUpdate(this_id_);
    }

    void randomBranching() {
        while (Rng::chance(new_branch_chance) && branches_num_ < max_branches) {
            const auto from_node_i = Rng::randInt(0, nodes_.size()-1);
            auto &from_node = nodes_.at(from_node_i);

            double new_node_angle =
                from_node.angle * new_branch_angle_share * std::vector{1,-1}.at(Rng::chance(new_branch_angle_negative_angle_chance)) * angle_deviation;

            nodes_.push_back({
                .point = pointByAngle(from_node.point, new_node_angle,  default_step * step_deviation),
                .angle = new_node_angle,
                .previous_node = from_node_i
            });

            head_nodes_.insert(nodes_.size()-1);
            branches_num_++;
        }

        if (branches_num_ < max_branches) {
            executor_->pushPlan(2, {
                .type = AXON_BRANCH,
                .data = {
                    {"axon", this_id_}
                }
            });
        }
    }


    // getters
    std::unordered_set<Uuid, UuidHash> getSynapses() const {
        return synapses_;
    }
    Uuid getNeuron() const {
        return neuron_;
    }
    std::vector<AxonNode> nodes() const {
        return nodes_;
    }
};