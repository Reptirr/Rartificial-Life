#pragma once
#include <Genome.h>
#include <string>

// duplicate types to ExperimentRealVar
using ExperimentVar = std::variant<
    int*, double*, Genome*
>;

// user types of ExperimentVar
using ExperimentRealVar = std::variant<
    int, double, Genome
>;


struct ExperimentVarDeclare {
    bool is_separator{}; // ignore var, just declare separator

    int group{1}; // что бы отличать переменные от мейна и других без изменений кода
    int id; // must be configured. dont change between versions
    std::string name;

    ExperimentVar var; // with placeholder
    double min{1}; // only for int,double
    double max{100};

    static ExperimentVarDeclare Separator() {
        return {.is_separator = true};
    }
};

using ExperimentVarsDeclare = std::vector<ExperimentVarDeclare>;

namespace my {
    template<typename T>
    bool holds(const ExperimentVar &var) {
        return std::holds_alternative<T>(var);
    }

    template<typename T>
    T get(const ExperimentVar &var) {
        return std::get<T>(var);
    }

    template<typename T>
    bool holds(const ExperimentRealVar &var) {
        return std::holds_alternative<T>(var);
    }

    template<typename T>
    T get(const ExperimentRealVar &var) {
        return std::get<T>(var);
    }

}
