#include <Axon.h>
#include <Controller.h>
#include <Dendrite.h>
#include <Neuron.h>
#include <Synaps.h>

Controller::Controller(Storage &storage, Executor &executor, BrainMap &brain_map, DataCollector &data_collector, SubMap &sub_map, uint *spikes, RngObject &rng)
    : storage_(storage), executor_(executor), brain_map_(brain_map), sub_map_(sub_map), data_collector_(data_collector), rng_(rng), spikes_(spikes) {
}

my::unordered_map<std::string, Uuid> Controller::createCommonNeuron(BrainPoint point) {
    auto *neuron = new Neuron(&executor_, NeuronType::COMMON, spikes_);
    auto neuron_id = storage_.put(neuron);

    auto *axon = new Axon(&executor_, neuron_id, rng_.randSeed());
    auto axon_id = storage_.put(axon);

    auto *dendrite = new Dendrite(&executor_, neuron_id);
    auto dendrite_id = storage_.put(dendrite);

    neuron->setPoint(point);
    axon->setPoint(neuron->point());
    dendrite->setPoint(neuron->point());

    neuron->handleProtein(sub_map_, storage_.getGenome());
    neuron->setInit(neuron_id, brain_map_, &data_collector_);
    neuron->init(axon_id, dendrite_id);

    dendrite->setInit(dendrite_id, brain_map_, &data_collector_);
    neuron->setInit(neuron_id, brain_map_, &data_collector_);
    axon->setInit(axon_id, brain_map_, &data_collector_);

    dendrite->handleProtein(sub_map_, storage_.getGenome());
    axon->handleProtein(sub_map_, storage_.getGenome());

    // notify brain_map
    brain_map_.updateDendrite(dendrite_id);

    return {
        {"neuron", neuron_id},
        {"axon", axon_id},
        {"dendrite", dendrite_id}
    };
}

Uuid Controller::createSynaps(const Uuid &dendrite_id, const Uuid &axon_id, int axon_node_from) {
    return createSynaps(
        storage_.get<Axon>(axon_id),
        storage_.get<Dendrite>(dendrite_id),
        axon_node_from
    );
}

Uuid Controller::createSynaps(Axon *axon, Dendrite *dendrite, int axon_node_from) const {
    my_assert(axon != nullptr);
    my_assert(dendrite != nullptr);

    auto *pre = storage_.get<Neuron>(axon->getNeuron());
    auto *post = storage_.get<Neuron>(dendrite->getNeuron());
    my_assert(pre != nullptr);
    my_assert(post != nullptr);

    auto *synaps = new Synaps(&executor_, dendrite->getId(), axon->getId(), pre->getType());
    auto synaps_id = storage_.put(synaps);

    synaps->setPoint(middleBetween(axon->nodes().at(axon_node_from).point, dendrite->point()));
    synaps->setPost(post);
    synaps->setInit(synaps_id, brain_map_, &data_collector_);

    axon->addSynaps(synaps_id, axon_node_from);
    dendrite->addSynaps(synaps_id);

    // прямые связи для горячего пути
    pre->addOutSynaps(synaps);
    post->addPlasticInSynaps(synaps);

    synaps->handleProtein(sub_map_, storage_.getGenome());

    return synaps_id;
}

void Controller::handleDopamine(double d) const {
    for (auto *synaps : storage_.getSynapses() | std::views::values) {
        synaps->handleDopamine(d);
    }
}

my::unordered_map<std::string, Uuid> Controller::createInputNeuron(BrainPoint point) const {
    auto *neuron = new Neuron(&executor_, NeuronType::INPUT);
    auto neuron_id = storage_.put(neuron);

    auto *axon = new Axon(&executor_, neuron_id, rng_.randSeed());
    auto axon_id = storage_.put(axon);

    neuron->setPoint(point);
    axon->setPoint(neuron->point());

    neuron->setInit(neuron_id, brain_map_, &data_collector_);
    neuron->init(axon_id, Uuid{});
    neuron->handleProtein(sub_map_, storage_.getGenome());


    axon->setInit(axon_id, brain_map_, &data_collector_);

    axon->handleProtein(sub_map_, storage_.getGenome());

    return {
        {"neuron", neuron_id},
        {"axon", axon_id}
    };
}

my::unordered_map<std::string, Uuid> Controller::createOutputNeuron(BrainPoint point) const {
    auto *neuron = new Neuron(&executor_, NeuronType::OUTPUT);
    auto neuron_id = storage_.put(neuron);

    auto *axon = new Axon(&executor_, neuron_id, rng_.randSeed());
    auto axon_id = storage_.put(axon);

    auto *dendrite = new Dendrite(&executor_, neuron_id);
    auto dendrite_id = storage_.put(dendrite);

    neuron->setPoint(point);
    axon->setPoint(neuron->point());
    dendrite->setPoint(neuron->point());

    neuron->handleProtein(sub_map_, storage_.getGenome());

    neuron->setInit(neuron_id, brain_map_, &data_collector_);
    neuron->init(axon_id, dendrite_id);

    dendrite->setInit(dendrite_id, brain_map_, &data_collector_);
    neuron->setInit(neuron_id, brain_map_, &data_collector_);
    axon->setInit(axon_id, brain_map_, &data_collector_);

    dendrite->handleProtein(sub_map_, storage_.getGenome());
    axon->handleProtein(sub_map_, storage_.getGenome());

    // notify brain_map
    brain_map_.updateDendrite(dendrite_id);

    return {
        {"neuron", neuron_id},
        {"axon", axon_id},
        {"dendrite", dendrite_id}
    };
}
