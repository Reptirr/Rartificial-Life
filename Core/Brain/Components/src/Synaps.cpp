#include <Neuron.h>
#include <Synaps.h>

void Synaps::handleSpike(int tick_i) {
    my_assert(post_ != nullptr);
    const double signal = w_e; // вес до обучения

    reduce(tick_i);
    mediator += 1.0; // from prev neuron, imitation
    if (Ca > 0.0) {
        w_e = std::clamp(w_e - Ca * w_reduce_lr, w_e_min, w_e_max);
    }
    data_collector_->onUpdate(this_id_);

    post_->addSignal(signal + w_a); // строго последним
}