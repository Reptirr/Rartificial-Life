#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <iostream>
#include <sstream>

#include <Command.h>

/// Лёгкий профайлер. Включается макросом BRAIN_DEBUG.
/// Раз в секунду печатает tps, среднее время такта и число событий каждого типа за такт.
/// Времени на отдельные события не меряет: два вызова Clock::now() на событие стоили дороже самих событий.
class BrainAnalyzer {
#ifdef BRAIN_DEBUG
    using Clock = std::chrono::steady_clock;

    Clock::time_point start_{};
    Clock::time_point last_report_ = Clock::now();
    double tact_seconds_ = 0;
    long long tacts_ = 0;
    long long due_sum_ = 0;
    long long pending_sum_ = 0;
    std::array<long long, kEventTypeCount> counts_{};
#endif

public:
    void beginTact(std::size_t due, std::size_t pending) {
#ifdef BRAIN_DEBUG
        start_ = Clock::now();
        due_sum_ += static_cast<long long>(due);
        pending_sum_ += static_cast<long long>(pending);
#else
        (void) due;
        (void) pending;
#endif
    }

    void onEvent(EventType type) {
#ifdef BRAIN_DEBUG
        ++counts_[static_cast<std::size_t>(type)];
#else
        (void) type;
#endif
    }

    void endTact() {
#ifdef BRAIN_DEBUG
        const auto now = Clock::now();
        tact_seconds_ += std::chrono::duration<double>(now - start_).count();
        ++tacts_;

        if (now - last_report_ < std::chrono::seconds(1)) return;

        std::ostringstream out;  // один write в cout, чтобы потоки разных агентов не перемешивали строки
        out << "tps: " << tacts_
            << ", avg tact: " << tact_seconds_ / static_cast<double>(tacts_) * 1000.0 << " ms"
            << ", events/tact: " << static_cast<double>(due_sum_) / static_cast<double>(tacts_)
            << ", pending: " << static_cast<double>(pending_sum_) / static_cast<double>(tacts_) << "\n";

        for (std::size_t i = 1; i < kEventTypeCount; ++i) {
            if (counts_[i] == 0) continue;
            out << "  " << toString(static_cast<EventType>(i)) << ": "
                << static_cast<double>(counts_[i]) / static_cast<double>(tacts_) << " /tact\n";
        }
        std::cout << out.str() << std::flush;

        tacts_ = 0;
        tact_seconds_ = 0;
        due_sum_ = 0;
        pending_sum_ = 0;
        counts_.fill(0);
        last_report_ = now;
#endif
    }
};