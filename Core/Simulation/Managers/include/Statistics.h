#pragma once

#include <ChartType.h>
#include <Uuid.h>
#include <my_assert.h>
#include <my_unordered_map.h>

#include <QList>
#include <QPointF>

#include <algorithm>
#include <map>
#include <mutex>
#include <ranges>
#include <vector>

constexpr int stat_bucket = 100;

class Statistics {
    /// Первый ещё не отданный бакет. Бакет b покрывает тики [b*stat_bucket, (b+1)*stat_bucket).
    int next_bucket_{};
    int completed_buckets_{};

    /// События, накопленные в ещё не отданных бакетах.
    my::unordered_map<ChartType, my::unordered_map<int, double>> deltas_by_type_;
    /// Снимки состояния: сумма и количество измерений в бакете.
    my::unordered_map<ChartType, my::unordered_map<int, double>> sample_sums_by_type_;
    my::unordered_map<ChartType, my::unordered_map<int, int>> sample_counts_by_type_;
    my::unordered_map<int, std::vector<int>> lifespans_by_bucket_;
    /// Последние/накопленные значения для событийных графиков.
    my::unordered_map<ChartType, double> values_;
    /// агенты которые ни разу не ели еду
    my::unordered_set<Uuid, UuidHash> agents_without_food;

    /// Время рождения нужно только для вычисления фактического возраста при смерти.
    my::unordered_map<Uuid, int, UuidHash> birth_ticks_;
    /// Число завершившихся жизней для каждого возраста смерти.
    std::map<int, int> deaths_by_age_;

    std::mutex mtx_;

    static bool isCumulative(const ChartType type) {
        return type == ChartType::NUM_AGENTS || type == ChartType::RED_VICTIM_ENERGY;
    }

    static bool isSampleOnly(const ChartType type) {
        switch (type) {
            case ChartType::AVG_LIFESPAN:
            case ChartType::MEDIAN_LIFESPAN:
            case ChartType::NUM_FOOD:
            case ChartType::AVG_ENERGY:
            case ChartType::P10_ENERGY:
            case ChartType::AVG_PROTEINS:
            case ChartType::AVG_NEURONS:
            case ChartType::AVG_SYNAPSES:
            case ChartType::AVG_WEIGHT_DEVIATION:
            case ChartType::AVG_PLASTIC_ACTIVITY:
                return true;
            default:
                return false;
        }
    }

    void addUnlocked(const ChartType type, const int tick, const double addend) {
        my_assert(deltas_by_type_.contains(type));
        // опоздавшее событие не теряем, а относим к ближайшему неотданному бакету.
        const int bucket = std::max(tick / stat_bucket, next_bucket_);
        deltas_by_type_[type][bucket] += addend;
    }

    void add(const ChartType type, const int tick, const double addend) {
        std::lock_guard lock(mtx_);
        addUnlocked(type, tick, addend);
    }

    void sampleUnlocked(const ChartType type, const int tick, const double value) {
        my_assert(sample_sums_by_type_.contains(type));
        const int bucket = std::max(tick / stat_bucket, next_bucket_);
        sample_sums_by_type_[type][bucket] += value;
        sample_counts_by_type_[type][bucket] += 1;
    }

    /// kaplan–Meier: живые агенты учитываются как наблюдения с правым цензурированием.
    QList<QPointF> buildSurvivalCurve(const int current_tick) const {
        std::map<int, std::pair<int, int>> ages;
        int at_risk = 0;

        for (const auto &[age, count] : deaths_by_age_) {
            ages[age].first += count;
            at_risk += count;
        }

        for (const auto &[agent, birth_tick] : birth_ticks_) {
            (void)agent;
            const int age = std::max(0, current_tick - birth_tick);
            ages[age].second += 1;
            ++at_risk;
        }

        QList<QPointF> points;
        if (at_risk == 0)
            return points;

        double survival = 1.0;
        points.push_back({0, 100});

        for (const auto &[age, counts] : ages) {
            const int deaths = counts.first;
            const int censored = counts.second;

            if (deaths > 0 && at_risk > 0) {
                points.push_back({static_cast<qreal>(age), survival * 100.0});
                survival *= 1.0 - static_cast<double>(deaths) / at_risk;
                points.push_back({static_cast<qreal>(age), survival * 100.0});
            }

            at_risk -= deaths + censored;
        }

        return points;
    }

public:
    Statistics() {
        for (auto type : chart_type_names | std::views::keys) {
            deltas_by_type_[type] = {};
            sample_sums_by_type_[type] = {};
            sample_counts_by_type_[type] = {};
            values_[type] = 0;
        }
    }

    /// Добавляет одно измерение состояния в соответствующий бакет.
    void sample(const ChartType type, const int tick, const double value) {
        std::lock_guard lock(mtx_);
        sampleUnlocked(type, tick, value);
    }

    /// Вызывается из потока симуляции после завершения очередного тика.
    /// GUI получает только полностью завершённые бакеты.
    void advanceTo(const int current_tick_count) {
        std::lock_guard lock(mtx_);
        completed_buckets_ = std::max(completed_buckets_, current_tick_count / stat_bucket);
    }

    /// Только новые данные с момента последнего вызова.
    my::unordered_map<ChartType, QList<QPointF>> news() {
        std::lock_guard lock(mtx_);

        my::unordered_map<ChartType, QList<QPointF>> res_by_types;
        const int end_bucket = std::max(completed_buckets_, next_bucket_);

        for (auto type : chart_type_names | std::views::keys) {
            if (type == ChartType::SURVIVAL_CURVE)
                continue;

            auto &deltas = deltas_by_type_[type];
            auto &sample_sums = sample_sums_by_type_[type];
            auto &sample_counts = sample_counts_by_type_[type];
            double &value = values_[type];
            auto &res = res_by_types[type];

            for (int bucket = next_bucket_; bucket < end_bucket; ++bucket) {
                const auto x = static_cast<qreal>((bucket + 1) * stat_bucket);

                if (isSampleOnly(type)) {
                    if (type == ChartType::MEDIAN_LIFESPAN) {
                        if (auto it = lifespans_by_bucket_.find(bucket);
                            it != lifespans_by_bucket_.end() && !it->second.empty()) {
                            auto &lifespans = it->second;
                            const auto middle = lifespans.begin() + lifespans.size() / 2;
                            std::nth_element(lifespans.begin(), middle, lifespans.end());

                            double median = *middle;
                            if (lifespans.size() % 2 == 0) {
                                const auto lower = *std::max_element(lifespans.begin(), middle);
                                median = (static_cast<double>(lower) + median) / 2.0;
                            }
                            res.push_back({x, median});
                        }
                    } else {
                        const auto count_it = sample_counts.find(bucket);
                        if (count_it != sample_counts.end() && count_it->second > 0) {
                            const double average = sample_sums.at(bucket) / count_it->second;
                            res.push_back({x, average});
                        }
                    }
                } else {
                    double delta = 0;
                    if (const auto it = deltas.find(bucket); it != deltas.end()) {
                        delta = it->second;
                    }

                    if (isCumulative(type)) {
                        value += delta;
                        res.push_back({x, value});
                    } else {
                        res.push_back({x, delta});
                    }
                }

                deltas.erase(bucket);
                sample_sums.erase(bucket);
                sample_counts.erase(bucket);
            }
        }

        for (int bucket = next_bucket_; bucket < end_bucket; ++bucket)
            lifespans_by_bucket_.erase(bucket);

        if (end_bucket > next_bucket_) {
            const int current_tick = end_bucket * stat_bucket - 1;
            res_by_types[ChartType::SURVIVAL_CURVE] = buildSurvivalCurve(current_tick);
        }

        next_bucket_ = end_bucket;
        return res_by_types;
    }

    void agentBorn(const int tick, const Uuid &agent) {
        std::lock_guard lock(mtx_);
        birth_ticks_[agent] = tick;
        agents_without_food.insert(agent);

        addUnlocked(ChartType::NUM_AGENTS, tick, 1);
        addUnlocked(ChartType::AGENTS_BORN, tick, 1);
    }

    void agentDied(const int tick, const Uuid &agent) {
        std::lock_guard lock(mtx_);
        addUnlocked(ChartType::NUM_AGENTS, tick, -1);
        addUnlocked(ChartType::AGENTS_DIED, tick, 1);

        if (agents_without_food.contains(agent)) {
            addUnlocked(ChartType::AGENTS_WITHOUT_FOOD, tick, 1);
            agents_without_food.erase(agent);
        }

        if (const auto it = birth_ticks_.find(agent); it != birth_ticks_.end()) {
            const int lifespan = std::max(0, tick - it->second);
            sampleUnlocked(ChartType::AVG_LIFESPAN, tick, lifespan);
            const int bucket = std::max(tick / stat_bucket, next_bucket_);
            lifespans_by_bucket_[bucket].push_back(lifespan);
            ++deaths_by_age_[lifespan];
            birth_ticks_.erase(it);
        }
    }

    void foodEaten(const int tick, const Uuid &agent, const Uuid &) {
        add(ChartType::FOOD_EATEN, tick, 1);
        if (agents_without_food.contains(agent)) agents_without_food.erase(agent);
    }

    void redCircleVictim(const int tick, const double energy) {
        add(ChartType::RED_VICTIM_ENERGY, tick, energy);
        add(ChartType::RED_CIRCLE_HITS, tick, 1);
    }
};
