#pragma once

#include <ChartType.h>
#include <Uuid.h>

#include <QList>
#include <QPointF>

#include <algorithm>
#include <mutex>
#include <ranges>

constexpr int stat_bucket = 100;

class Statistics {
    /// первый ещё не отданный бакет; бакет b покрывает тики [b*stat_bucket, (b+1)*stat_bucket)
    int next_bucket_{};

    /// изменения за ещё не отданные бакеты
    my::unordered_map<ChartType, my::unordered_map<int, double>> deltas_by_type_;
    /// значение на конец последнего отданного бакета
    my::unordered_map<ChartType, double> values_;

    std::mutex mtx_;

    void add(const ChartType type, int tick, double addend) {
        std::lock_guard lock(mtx_);

        my_assert(deltas_by_type_.contains(type));
        // опоздавшее событие не теряем, а относим к ближайшему неотданному бакету
        const int bucket = std::max(tick / stat_bucket, next_bucket_);
        deltas_by_type_[type][bucket] += addend;
    }

public:
    Statistics() {
        for (auto type : chart_type_names | std::views::keys) {
            deltas_by_type_[type] = {};
            values_[type] = 0;
        }
    }

    /// only new data since last news() call
    my::unordered_map<ChartType, QList<QPointF>> news(int current_tick) {
        std::lock_guard lock(mtx_);

        my::unordered_map<ChartType, QList<QPointF>> res_by_types;

        // отдаём только завершённые бакеты, чтобы точки потом не менялись
        const int end_bucket = std::max(current_tick / stat_bucket, next_bucket_);

        for (auto type : chart_type_names | std::views::keys) {
            auto &deltas = deltas_by_type_[type];
            double &value = values_[type];
            auto &res = res_by_types[type];

            for (int bucket = next_bucket_; bucket < end_bucket; ++bucket) {
                if (auto it = deltas.find(bucket); it != deltas.end()) {
                    value += it->second;
                    deltas.erase(it);
                }
                // x - правая граница бакета
                res.push_back({static_cast<qreal>((bucket + 1) * stat_bucket), value});
            }
        }

        next_bucket_ = end_bucket;
        return res_by_types;
    }

    void agentBorn(int tick, const Uuid &agent, const Uuid &parent, int proteins_num) {
        add(ChartType::NUM_AGENTS, tick, 1);
    }

    void agentDied(int tick, const Uuid &agent) {
        add(ChartType::NUM_AGENTS, tick, -1);
    }

    void foodEaten(int tick, const Uuid &agent, const Uuid &food) {
        // add(ChartType::NUM_FOOD, tick, -1);
    }

    void foodSpawned(int tick, const Uuid &food) {
        // add(ChartType::NUM_FOOD, tick, 1);
    }

    void redCircleVictim(int tick, double energy) {
        add(ChartType::RED_VICTIM_ENERGY, tick, energy);
    }
};