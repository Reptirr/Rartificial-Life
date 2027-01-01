#include <Neuron.h>
#include <Synaps.h>

void Synaps::handleSpike(int tick_i) {
    my_assert(post_ != nullptr);
    const double signal = w; // вес до обучения

    reduce(tick_i);
    mediator += 1.0; // from prev neuron, imitation
    if (Ca > 0.0) {
        const double next_w = std::clamp(w - Ca * w_reduce_lr, w_min, w_max);
        total_abs_weight_change += std::abs(next_w - w);
        w = next_w;
    }
    data_collector_->onUpdate(this_id_);

    post_->addSignal(signal); // строго последним
}