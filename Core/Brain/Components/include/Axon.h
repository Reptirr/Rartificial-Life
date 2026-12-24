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
    float angle{};
    short synaps_i{-1}; // -1 если у него синапса нет, айди синапса если есть
    short previous_node{}; // индекс в векторе
};

class Synaps;

class Axon : public Executable, public BrainComponent {
    SubMap *sub_map_{};

    RngObject rng;

    std::vector<Uuid> synapses_;
    Uuid neuron_{};

    // growing
    std::vector<AxonNode> nodes_{};
    std::unordered_set<int> head_nodes_; // они растут
    int branches_num_{};

    // true, пока в планировщике уже лежит событие AxonGrow (чтобы не плодить дубли)
    bool grow_scheduled_{};

    double angle_deviation{};
    double default_step{};
    double step_deviation{};
    double search_dendrite_r{};
    int max_nodes = 200;
    std::unordered_set<int> move_proteins_;
    std::unordered_set<int> avoid_proteins_;

    double new_branch_chance{};
    double new_branch_angle_share{};
    double new_branch_angle_negative_angle_chance{};
    double max_branches{};

    /// рост планируется только пока есть растущие концы и не достигнут потолок узлов
    void scheduleGrow() {
        if (grow_scheduled_) return;
        if (static_cast<int>(nodes_.size()) >= max_nodes) return;

        grow_scheduled_ = true;
        executor_->pushPlan(2, Event{.type = EventType::AxonGrow, .target = this});
    }

    void handleAngle(BrainPoint point, float &angle) {
        double res_angle{angle};

        constexpr double influence = 0.1;

        bool has_influence = false;

        // proteins
        for (const auto* protein : sub_map_->subsAtPoint(point)) {
            const int id = protein->id;

            const bool move = move_proteins_.contains(id);
            const bool avoid = avoid_proteins_.contains(id);

            if (!move && !avoid)
                continue;

            has_influence = true;

            double target_angle = angleFrom(point, protein->point);

            // для избегания разворачиваем направление на 180
            if (avoid)
                target_angle += std::numbers::pi;

            const double delta = std::remainder(target_angle - res_angle, 2 * std::numbers::pi);
            double dist = std::hypot(protein->point.x - point.x,
                                     protein->point.y - point.y);

            double distance_factor = protein->r > 0.0 ? std::clamp(1.0 - dist / protein->r, 0.0, 1.0)
                                                      : 0.0;

            res_angle += delta * influence * distance_factor;
        }

        if (!has_influence)
            res_angle = rng.normal(res_angle, angle_deviation);

        res_angle = std::remainder(res_angle, 2 * std::numbers::pi);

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
            .previous_node = -1, // корень
        });

        head_nodes_.insert(0); // корень

        scheduleGrow();

        executor_->pushPlan(2, Event{.type = EventType::AxonBranch, .target = this});
    }

public:
    explicit Axon(Executor *executor, const Uuid &neuron, uint64_t seed) : Executable(executor), neuron_(neuron) {
        rng.seed(seed);
    }

    void handleProtein(SubMap &sub_map, const Genome &genome) override {
        sub_map_ = &sub_map;
        const auto proteins = sub_map.subsAtPoint(point_);

        const GenBlock &def = genome.genblocks.at(0);
        const GenBlock &genblock = proteins.empty() ? def : genome.genblocks.at(proteins.at(0)->genblock_i);

        // move/avoid proteins - convert string IDs to Uuid
        move_proteins_.clear();
        avoid_proteins_.clear();
        for (const auto& id : genblock.axon_move_proteins) {
            move_proteins_.insert(id);
        }
        for (const auto& id : genblock.axon_avoid_proteins) {
            avoid_proteins_.insert(id);
        }

        auto dscr = [&](const std::string &s) {
            if (genblock.contains(s)) return genblock.at(s);
            return def.at(s);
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
        synapses_.push_back(synaps);
        if (node_i >= 0)
            nodes_.at(node_i).synaps_i = synapses_.size()-1;

        data_collector_->onUpdate(this_id_);
    }

    void handleGrow() {
        grow_scheduled_ = false;

        // дошли до потолка или растить нечего: больше себя не планируем
        // (новые концы от ветвления снова запустят рост через scheduleGrow)
        if (static_cast<int>(nodes_.size()) >= max_nodes || head_nodes_.empty()) {
            return;
        }

        std::unordered_set<int> new_head_nodes{};

        // по каждому хеду проходим и растим его
        for (short head_i : head_nodes_) {
            auto &node = nodes_.at(head_i);

            handleAngle(node.point, node.angle);

            // move
            auto step = rng.normal(default_step, step_deviation);
            auto new_node_point = pointByAngle(node.point, node.angle, step);

            nodes_.push_back({
                .point = new_node_point,
                .angle = node.angle,
                .previous_node = head_i
            });
            auto &new_node = nodes_.at(nodes_.size()-1);

            // check for dendrites
            bool dendrited{};
            if (auto *dendrite = brain_map_->firstDendriteNear(new_node.point, search_dendrite_r)) {
                executor_->push(Event{
                    .type = EventType::CreateSynaps,
                    .node = static_cast<int>(nodes_.size()) - 1,
                    .target = this,
                    .other = dendrite
                });

                dendrited = true;
            }

            if (!dendrited) {
                new_head_nodes.insert(nodes_.size()-1); // last appended node
            }

        }

        head_nodes_ = new_head_nodes;

        // reproduce event
        if (!head_nodes_.empty()) {
            scheduleGrow();
        }

        data_collector_->onUpdate(this_id_);
    }

    void randomBranching() {
        while (rng.chance(new_branch_chance) && branches_num_ < max_branches) {
            const short from_node_i = rng.randInt(0, nodes_.size()-1);
            auto &from_node = nodes_.at(from_node_i);

            float new_node_angle =
                from_node.angle * new_branch_angle_share * std::vector{1,-1}.at(rng.chance(new_branch_angle_negative_angle_chance)) * angle_deviation;

            nodes_.push_back({
                .point = pointByAngle(from_node.point, new_node_angle,  default_step * step_deviation),
                .angle = new_node_angle,
                .previous_node = from_node_i
            });

            head_nodes_.insert(nodes_.size()-1);
            branches_num_++;
        }

        // новые концы: если рост остановился, запускаем его снова
        if (!head_nodes_.empty()) {
            scheduleGrow();
        }

        if (branches_num_ < max_branches) {
            executor_->pushPlan(2, Event{.type = EventType::AxonBranch, .target = this});
        }
    }


    // getters
    const std::vector<Uuid> &getSynapses() const {
        return synapses_;
    }
    Uuid getNeuron() const {
        return neuron_;
    }
    const std::vector<AxonNode> &nodes() const {
        return nodes_;
    }
};