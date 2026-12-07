#pragma once
// magic_enum, <mutex>, <atomic>, <unordered_map>, <vector>, <string> оставлены намеренно:
// NeuronType.h, DataCollector.h и другие заголовки мозга полагаются на них транзитивно через этот файл.
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <magic_enum.hpp>
#include <mutex>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <vector>

enum class EventType : std::uint8_t {
    None = 0,

    SynapsSpike,        // target = Synaps*
    SynapsCa,           // target = Synaps*
    NeuronSignal,       // target = Neuron*, val = сигнал
    NeuronRandomSpike,  // target = Neuron*
    AxonGrow,           // target = Axon*
    AxonBranch,         // target = Axon*
    CreateSynaps,       // target = Axon*, other = Dendrite*, node = индекс узла аксона

    Count
};

inline constexpr std::size_t kEventTypeCount = static_cast<std::size_t>(EventType::Count);

inline std::string_view toString(EventType type) {
    switch (type) {
        case EventType::None:              return "None";
        case EventType::SynapsSpike:       return "SynapsSpike";
        case EventType::SynapsCa:          return "SynapsCa";
        case EventType::NeuronSignal:      return "NeuronSignal";
        case EventType::NeuronRandomSpike: return "NeuronRandomSpike";
        case EventType::AxonGrow:          return "AxonGrow";
        case EventType::AxonBranch:        return "AxonBranch";
        case EventType::CreateSynaps:      return "CreateSynaps";
        default:                           return "?";
    }
}

/// Событие: 32 байта, без аллокаций и без поиска по Uuid.
/// Указатели на компоненты стабильны: компоненты живут до разрушения Storage.
struct Event {
    EventType type{EventType::None};
    std::int32_t node{};
    void *target{};
    void *other{};
    double val{};
};

static_assert(std::is_trivially_copyable_v<Event>);