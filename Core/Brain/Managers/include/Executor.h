#pragma once
#include <array>
#include <BrainAnalyzer.h>
#include <Command.h>
#include <cstddef>
#include <my_unordered_map.h>
#include <queue>
#include <string>
#include <vector>

/*
 * Задержки (в тактах) сохранены как в старой схеме:
 *   нейрон стреляет в такте t
 *   t+2 : синапс получает спайк (и Ca, если он пластичный)
 *   t+4 : нейрон-приёмник получает сигнал
 * Аксон и дендрит в этой цепочке больше не участвуют как отдельные шаги.
 *
 * Планировщик: колесо времени на 256 тактов (O(1) на вставку),
 * события с задержкой >= 256 уходят в приоритетную очередь.
 */

class Controller;
class Storage;

static inline std::string mapToString(const my::unordered_map<std::string, std::string>& map) {
    std::string res{};

    for (const auto& [key, val] : map) {
        res += key + ": " + val + "; ";
    }

    return res;
}

class Executor {
    static constexpr unsigned WHEEL_SIZE = 256;  // степень двойки
    static constexpr unsigned WHEEL_MASK = WHEEL_SIZE - 1;

    struct FarEvent {
        unsigned at;
        Event ev;
    };
    struct FarCompare {
        bool operator()(const FarEvent &a, const FarEvent &b) const { return a.at > b.at; }
    };

    Storage &storage_;
    Controller &controller_;
    BrainAnalyzer analyzer_;

    std::array<std::vector<Event>, WHEEL_SIZE> wheel_{};
    std::priority_queue<FarEvent, std::vector<FarEvent>, FarCompare> far_;

    unsigned tact_i{};
    std::size_t pending_{};

    void schedule(unsigned delay, const Event &ev) {
        ++pending_;
        if (delay < WHEEL_SIZE)
            wheel_[(tact_i + delay) & WHEEL_MASK].push_back(ev);
        else
            far_.push(FarEvent{tact_i + delay, ev});
    }

    void dispatch(const Event &ev);

public:
    explicit Executor(Storage &storage, Controller &controller) : storage_(storage), controller_(controller) {
    }

    /// выполнить через inTact тактов (0 и меньше игнорируются, как и раньше)
    void pushPlan(int inTact, const Event &ev) {
        if (inTact <= 0) return;
        schedule(static_cast<unsigned>(inTact), ev);
    }

    /// выполнить в следующем такте
    void push(const Event &ev) {
        schedule(1, ev);
    }

    /// номер текущего такта (для нейронов: рефрактерность без отдельных событий)
    unsigned now() const { return tact_i; }

    /// возвращает число выполненных событий
    unsigned tact();
};