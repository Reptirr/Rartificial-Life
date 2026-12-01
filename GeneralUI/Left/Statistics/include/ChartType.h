#pragma once
#include <my_unordered_map.h>

enum class ChartType : int {
    NONE,

    NUM_AGENTS,
    SIN,
};

inline my::unordered_map<ChartType, std::string> chart_type_names = {
    {ChartType::NONE,       "Неизвестно (error)"},

    {ChartType::NUM_AGENTS, "Количество агентов"},
    {ChartType::SIN,        "Синусоида (дебаг)"},

};
