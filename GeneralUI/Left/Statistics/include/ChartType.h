#pragma once

enum class ChartType : int {
    NONE,

    NUM_AGENTS,
    RED_VICTIM_ENERGY,
};

inline std::map<ChartType, std::string> chart_type_names = {
    {ChartType::NONE,       "Неизвестно (error)"},

    {ChartType::NUM_AGENTS, "Количество агентов"},
    {ChartType::RED_VICTIM_ENERGY, "Энергии потеряно от красных кружков"},
};
