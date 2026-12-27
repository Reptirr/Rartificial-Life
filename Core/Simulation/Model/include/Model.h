#pragma once
#include <AgentBodyConfig.h>
#include <AgentConfig.h>
#include <QColor>
#include <ExperimentVar.h>
#include <QRect>


enum class ExperimentType : uint8_t;
class Experiment;

struct AgentDef {
    AgentBodyConfig agent_body_config;
    AgentConfig agent_config;
};

struct ObstacleDef {
    QPointF point;
    QRectF rect;
    QColor color;
};

struct SimulationDef {
    Experiment *experiment;

    double dt{0.005}; // (s) физическое время в мире за 1 тик
};


struct InitConfig {
    ExperimentType experiment_type;
    std::vector<ExperimentVar> vars;

    uint64_t seed{};
    double dt_{0.005};
};


struct PreSimConfig {
    ExperimentType experiment_type;
    std::vector<ExperimentVarDeclare> vars;

    uint64_t seed{};
    double dt_{0.005};
};