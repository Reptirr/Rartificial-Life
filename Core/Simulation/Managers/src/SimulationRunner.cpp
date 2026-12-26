#include <Model.h>
#include <QtConcurrent>
#include <Simulation.h>
#include <SimulationController.h>
#include <SimulationRunner.h>
#include <SimulationStorage.h>

class Simulation;

void SimulationRunner::tick() const {
#ifdef SIM_DEBUG
    using Clock = std::chrono::steady_clock;
    using ms = std::chrono::duration<double, std::milli>;

    struct Job {
        Agent* agent;
        double ms = 0;
        unsigned int events{};
        double ms_for_sensors{};
    };

    auto t0 = Clock::now();

    std::vector<Job> jobs;
    jobs.reserve(storage_->agents().size());

    for (auto* agent : storage_->agents() | std::views::values)
        jobs.push_back({agent});

    QtConcurrent::blockingMap(jobs, [this](Job& j) {
        auto s = Clock::now();

        if (tick_i % 5 == 0)
            j.agent->handleSensors();

        auto s1 = Clock::now();

        j.events = j.agent->tick();

        auto now = Clock::now();

        j.ms = ms(now - s1).count();
        j.ms_for_sensors = ms(s1 - s).count();
    });

    auto t2 = Clock::now();


    world_->tick();

    auto t3 = Clock::now();

    // движения
    for (auto* agent : storage_->agents() | std::views::values)
        agent->handleOutputs();


    auto t4 = Clock::now();

    auto agent_time  = ms(t2 - t0).count();
    auto world_time  = ms(t3 - t2).count();
    auto output_time = ms(t4 - t3).count();
    auto all_time    = ms(t4 - t0).count();

    auto pct = [&](double t) {
        return 100.0 * t / all_time;
    };

    if (tick_i % 100 == 0) {
        double sum = 0;
        double mx = 0;
        double sensors = 0;

        for (auto& j : jobs) {
            sum += j.ms;
            sensors += j.ms_for_sensors;
            mx = std::max(mx, j.ms);
        }

        std::cout
            << "Tick: " << tick_i
            << "  agents: " << jobs.size()
            << "  local_tps: " << 1000 / all_time << "\n"

            << " 1. Sensors: " << sensors << " ms; "
            << "2. Brain: " << agent_time << " ms; "
            << pct(agent_time) << "%\n"

            << "      sum of agents: " << sum
            << " ms; max agent: " << mx
            << " ms; sum/parallel: "
            << (agent_time > 0 ? sum / agent_time : 0) << "\n"

            << " 3. World:  " << world_time << " ms; "
            << pct(world_time) << "%\n"

            << " 4. Output: " << output_time << " ms; "
            << pct(output_time) << "%\n"

            << " 5. All:    " << all_time << " ms\n";

        if (!jobs.empty()) {
            auto heavy = std::ranges::max_element(
                jobs, {}, &Job::ms
            );

            std::cout
                << "   heaviest: " << heavy->ms
                << " ms, events: " << heavy->events
                << ", us/event: "
                << heavy->ms * 1000.0 /
                   std::max(1u, heavy->events)
                << "\n";
        }

        std::cout << std::flush;
    }

#else

    std::vector<Agent*> agents;
    agents.reserve(storage_->agents().size());

    for (auto* agent : storage_->agents() | std::views::values)
        agents.push_back(agent);

    QtConcurrent::blockingMap(agents, [this](Agent* agent) {
        if (tick_i % 5 == 0)
            agent->handleSensors();

        agent->tick();
    });

    // движения
    for (auto* agent : storage_->agents() | std::views::values)
        agent->handleOutputs();

    world_->tick();

#endif
}
SimulationRunner::SimulationRunner(Simulation *simulation, SimulationController *controller, SimulationStorage *storage,
    const SimulationDef &def, const std::function<void(double)> &tps_listener, const std::function<void(int)> &tick_listener)
    : experiment_(def.experiment), need_tps_(-1), world_(simulation->getWorld()), storage_(storage), controller_(controller), tps_listener_(tps_listener), tick_listener_(tick_listener) {
    ctx_.sim_controller = controller_;
    ctx_.sim_storage = storage_;
    ctx_.simulation = simulation;
    ctx_.tick_i = 0;
    ctx_.world = simulation->getWorld();

    tps_measuring_ = true;
    tps_timer_ = std::thread([&] {
        while (tps_measuring_.load()) {
            auto tick_delta = tick_i - previous_measure_tick_;
            auto time_delta = Clock::now() - previous_measure_time_;
            double time_delta_s = std::chrono::duration<double>(time_delta).count();

            auto tps = tick_delta / time_delta_s;

            tps_listener_(tps);

            previous_measure_tick_ = tick_i;
            previous_measure_time_ = Clock::now();

            std::this_thread::sleep_for(std::chrono::milliseconds(250));
        }
    });
}

bool SimulationRunner::running() const { return running_.load(); }

void SimulationRunner::init() {
    experiment_->preFirstTick(ctx_);
}

void SimulationRunner::toggle() {
    if (running_.load()) {
        stop(true);
    } else {
        start();
    }
}

void SimulationRunner::start() {
    if (running_.load()) return;

    running_ = true;
    previous_measure_time_ = std::chrono::steady_clock::now();
    worker_thread_ = std::thread([&] {
        auto next = std::chrono::steady_clock::now();

        while (running_.load()) {
            tick();

            ++tick_i;
            tick_listener_(tick_i);

            experiment_->onTick(ctx_);
            ctx_.tick_i++;

            if (need_tps_.load() != -1 && running_.load()) {
                next += std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                    std::chrono::duration<double>(1.0 / need_tps_.load())
                );
                std::this_thread::sleep_until(next);
            }
        }
    });
}

void SimulationRunner::stop(const bool join) {
    if (!running_.load()) return;

    running_ = false;
    if (worker_thread_.joinable() && join)
        worker_thread_.join();
}

void SimulationRunner::setNeedTps(double need_tps) {
    need_tps_ = need_tps;
}

void SimulationRunner::setSeed(const uint64_t seed) {
    ctx_.rng.seed(seed);
}
