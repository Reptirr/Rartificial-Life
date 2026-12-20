#pragma once

#include <random>

class RngObject {
    std::mt19937_64 engine_;
    uint seed_{};

public:
    /// use the given seed
    explicit RngObject(const uint64_t seed) : engine_(seed), seed_(seed) {}

    /// create the seed itself
    RngObject() : RngObject({}) {}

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

    uint64_t randSeed() {
        uint64_t res{};
        // в uint64 20 цифр
        for (int i = 0; i < 20; i++) {
            res += randInt(0, 9) * std::pow(10, i);
        }

        return res;
    }
};