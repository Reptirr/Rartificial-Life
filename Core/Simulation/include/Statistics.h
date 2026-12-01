#pragma once
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <Uuid.h>

/*
 * Сырые события эксперимента -> CSV. Никаких производных величин:
 * популяция, возраст, съедено на агента, вымирания и т.д. считаются потом
 * из этих файлов.
 *
 * Файлы в папке dir:
 *   config.csv        key,value                          (константы эксперимента, пишет сам эксперимент)
 *   born.csv          tick,agent_id,parent_id,proteins_num   (parent_id пустой у стартовых агентов)
 *   died.csv          tick,agent_id
 *   food_eaten.csv    tick,agent_id,food_id
 *   food_spawned.csv  tick,food_id,x,y
 *   samples.csv       tick,agent_id,x,y,vx,vy            (периодическая выборка состояния, не событие)
 *
 * Потоки: класс не потокобезопасен. Вызывать только из рабочего потока
 * симуляции (onTick и слушатель столкновений). Если читать будет UI,
 * нужен mutex.
 */
class Statistics {
    std::ofstream config_;
    std::ofstream born_;
    std::ofstream died_;
    std::ofstream food_eaten_;
    std::ofstream food_spawned_;
    std::ofstream samples_;

    static void open(std::ofstream &f, const std::filesystem::path &path, const char *header) {
        f.open(path, std::ios::out | std::ios::trunc);
        if (!f.is_open())
            throw std::runtime_error("Statistics: cannot open " + path.string());
        f << header << '\n';
    }

public:
    explicit Statistics(const std::filesystem::path &dir) {
        std::filesystem::create_directories(dir);

        open(config_,        dir / "config.csv",       "key,value");
        open(born_,          dir / "born.csv",         "tick,agent_id,parent_id,proteins_num");
        open(died_,          dir / "died.csv",         "tick,agent_id");
        open(food_eaten_,    dir / "food_eaten.csv",   "tick,agent_id,food_id");
        open(food_spawned_,  dir / "food_spawned.csv", "tick,food_id,x,y");
        open(samples_,       dir / "samples.csv",      "tick,agent_id,x,y,vx,vy");
    }

    // ---------------------------------------------------------------
    // константы эксперимента (conf()), вызвать один раз в начале
    // ---------------------------------------------------------------
    void config(const std::string &key, double value) {
        config_ << key << ',' << value << '\n';
    }

    // ---------------------------------------------------------------
    // события
    // ---------------------------------------------------------------

    // parent: передайте Uuid{} (nil) для стартовых агентов
    void agentBorn(int tick, const Uuid &agent, const Uuid &parent, int proteins_num) {
        born_ << tick << ',' << agent.toString() << ','
              << (parent.isNil() ? std::string{} : parent.toString()) << ','
              << proteins_num << '\n';
    }

    void agentDied(int tick, const Uuid &agent) {
        died_ << tick << ',' << agent.toString() << '\n';
    }

    void foodEaten(int tick, const Uuid &agent, const Uuid &food) {
        food_eaten_ << tick << ',' << agent.toString() << ',' << food.toString() << '\n';
    }

    void foodSpawned(int tick, const Uuid &food, double x, double y) {
        food_spawned_ << tick << ',' << food.toString() << ',' << x << ',' << y << '\n';
    }

    // ---------------------------------------------------------------
    // периодическая выборка состояния (скорость из событий не получить)
    // ---------------------------------------------------------------
    void agentSample(int tick, const Uuid &agent, double x, double y, double vx, double vy) {
        samples_ << tick << ',' << agent.toString() << ','
                 << x << ',' << y << ',' << vx << ',' << vy << '\n';
    }

    // ---------------------------------------------------------------

    void flush() {
        config_.flush();
        born_.flush();
        died_.flush();
        food_eaten_.flush();
        food_spawned_.flush();
        samples_.flush();
    }

    ~Statistics() {
        flush();
    }
};