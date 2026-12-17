#pragma once

#include <random>

class Rng {
    static std::mt19937 &engine() {
        static std::mt19937 gen;
        return gen;
    }

public:
    static double normal(double mean, double sigma) {
        if (sigma <= 0) return mean;
        std::normal_distribution dist(mean, sigma);
        return dist(engine());
    }
    static int normal(int mean, int sigma) {
        if (sigma <= 0) return mean;
        std::normal_distribution dist(static_cast<double>(mean), static_cast<double>(sigma));
        return static_cast<int>(std::lround(dist(engine())));
    }

    static bool chance(double p) {
        std::bernoulli_distribution dist(p);
        return dist(engine());
    }

    static int randInt(const int from, const int to) {
        std::uniform_int_distribution dist(from, to);
        return dist(engine());
    }

    static double randReal(const double from, const double to) {
        std::uniform_real_distribution dist(from, to);
        return dist(engine());
    }
    static float randFloat(const float from, const float to) {
        std::uniform_real_distribution dist(from, to);
        return dist(engine());
    }

    static void seed(unsigned int s) {
        engine().seed(s);
    }


    static uint randomSeed() {
        return std::random_device()();
    }
};

class RngObject {
    std::mt19937 engine_;
    uint seed_{};

public:
    /// use the given seed
    explicit RngObject(uint seed) : engine_(seed), seed_(seed) {}

    /// create the seed itself
    RngObject() : RngObject(randomSeed()) {}

    static uint randomSeed() {
        return std::random_device()();
    }

    uint getSeed() const { return seed_; }

    void seed(uint s) {
        seed_ = s;
        engine_.seed(s);
    }

    double normal(double mean, double sigma) {
        if (sigma <= 0) return mean;
        std::normal_distribution<double> dist(mean, sigma);
        return dist(engine_);
    }

    int normal(int mean, int sigma) {
        if (sigma <= 0) return mean;
        std::normal_distribution dist(static_cast<double>(mean), static_cast<double>(sigma));
        return static_cast<int>(std::lround(dist(engine_)));
    }

    bool chance(double p) {
        std::bernoulli_distribution dist(p);
        return dist(engine_);
    }

    int randInt(int from, int to) {
        std::uniform_int_distribution<int> dist(from, to);
        return dist(engine_);
    }

    double randReal(double from, double to) {
        std::uniform_real_distribution<double> dist(from, to);
        return dist(engine_);
    }

    float randFloat(float from, float to) {
        std::uniform_real_distribution<float> dist(from, to);
        return dist(engine_);
    }
};