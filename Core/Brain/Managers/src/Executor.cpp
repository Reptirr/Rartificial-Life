#include <Axon.h>
#include <Controller.h>
#include <Dendrite.h>
#include <Executor.h>
#include <Neuron.h>
#include <Storage.h>
#include <Synaps.h>
#include <Uuid.h>

void Executor::dispatch(const Event &ev) {
    switch (ev.type) {
        case EventType::None:
            return;

        case EventType::SynapsSpike:
            static_cast<Synaps *>(ev.target)->handleSpike(static_cast<int>(tact_i));
            return;

        case EventType::SynapsCa:
            static_cast<Synaps *>(ev.target)->handleCa(static_cast<int>(tact_i));
            return;

        case EventType::NeuronSignal:
            static_cast<Neuron *>(ev.target)->addSignal(ev.val);
            return;

        case EventType::NeuronRandomSpike:
            static_cast<Neuron *>(ev.target)->onRandomSpike();
            return;

        case EventType::AxonGrow:
            static_cast<Axon *>(ev.target)->handleGrow();
            return;

        case EventType::AxonBranch:
            static_cast<Axon *>(ev.target)->randomBranching();
            return;

        case EventType::CreateSynaps:
            controller_.createSynaps(
                static_cast<Axon *>(ev.target),
                static_cast<Dendrite *>(ev.other),
                ev.node
            );
            return;

        default:
            my_assert(false);
    }
}

unsigned Executor::tact() {
    ++tact_i;

    auto &slot = wheel_[tact_i & WHEEL_MASK];

    // далёкие события, у которых подошло время
    while (!far_.empty() && far_.top().at <= tact_i) {
        slot.push_back(far_.top().ev);
        far_.pop();
    }
#ifdef BRAIN_DEBUG
    analyzer_.beginTact(slot.size(), pending_);
#endif

    // обработчики планируют события минимум на такт вперёд, в другой слот (< WHEEL_SIZE),
    // поэтому slot не меняется во время обхода
    unsigned executed = 0;
    for (std::size_t i = 0; i < slot.size(); ++i) {
#ifdef BRAIN_DEBUG
        analyzer_.onEvent(slot[i].type);
#endif
        dispatch(slot[i]);
        ++executed;
    }

    slot.clear();
    pending_ -= executed;
#ifdef BRAIN_DEBUG
    analyzer_.endTact();
#endif
    return executed;
}