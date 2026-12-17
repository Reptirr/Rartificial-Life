#pragma once

#include <map>
#include <string>

enum class ChartType : int {
    NONE,

    NUM_AGENTS,
    AGENTS_BORN,
    AGENTS_DIED,

    AVG_LIFESPAN,
    MEDIAN_LIFESPAN,
    SURVIVAL_CURVE,
    AGENTS_WITHOUT_FOOD,

    NUM_FOOD,
    FOOD_EATEN,

    AVG_ENERGY,
    P10_ENERGY,
    RED_VICTIM_ENERGY,
    RED_CIRCLE_HITS,

    AVG_PROTEINS,
    AVG_NEURONS,
    AVG_SYNAPSES,
    AVG_WEIGHT_DEVIATION,
    AVG_PLASTIC_ACTIVITY,
};

inline const std::map<ChartType, std::string> chart_type_names = {
    {ChartType::NONE,                 "Не выбрано"},

    {ChartType::NUM_AGENTS,           "Количество живых агентов"},
    {ChartType::AGENTS_BORN,          "Рождений за интервал"},
    {ChartType::AGENTS_DIED,          "Смертей за интервал"},
    {ChartType::AVG_LIFESPAN,         "Средняя продолжительность жизни погибших"},
    {ChartType::MEDIAN_LIFESPAN,      "Медианная продолжительность жизни погибших"},
    {ChartType::SURVIVAL_CURVE,       "Кривая выживаемости (Каплана - Мейера)"},
    {ChartType::AGENTS_WITHOUT_FOOD,  "Количество агентов умерших не съев еду"},

    {ChartType::NUM_FOOD,             "Количество еды в мире"},
    {ChartType::FOOD_EATEN,           "Съедено еды за интервал"},

    {ChartType::AVG_ENERGY,           "Средняя энергия агентов"},
    {ChartType::P10_ENERGY,           "10-й процентиль энергии"},
    {ChartType::RED_VICTIM_ENERGY,    "Энергия, потерянная от красных кружков"},
    {ChartType::RED_CIRCLE_HITS,      "Столкновения с красными кружками за интервал"},

    {ChartType::AVG_PROTEINS,         "Среднее количество белков в мозге"},
    {ChartType::AVG_NEURONS,          "Среднее количество нейронов в мозге"},
    {ChartType::AVG_SYNAPSES,         "Среднее количество синапсов в мозге"},
    {ChartType::AVG_WEIGHT_DEVIATION, "Среднее отклонение веса от начального"},
    {ChartType::AVG_PLASTIC_ACTIVITY, "Накопленное изменение весов на синапс"},
};

inline const std::map<ChartType, std::string> chart_type_y_names = {
    {ChartType::NUM_AGENTS,           "Агентов"},
    {ChartType::AGENTS_BORN,          "Рождений / 100 тиков"},
    {ChartType::AGENTS_DIED,          "Смертей / 100 тиков"},
    {ChartType::AVG_LIFESPAN,         "Тиков жизни"},
    {ChartType::MEDIAN_LIFESPAN,      "Тиков жизни"},
    {ChartType::SURVIVAL_CURVE,       "Дожившие до возраста, %"},
    {ChartType::AGENTS_WITHOUT_FOOD,  "Смертей / 100 тиков"},
    {ChartType::NUM_FOOD,             "Единиц еды"},
    {ChartType::FOOD_EATEN,           "Съедено объектов / 100 тиков"},
    {ChartType::AVG_ENERGY,           "Энергия"},
    {ChartType::P10_ENERGY,           "Энергия"},
    {ChartType::RED_VICTIM_ENERGY,    "Энергия"},
    {ChartType::RED_CIRCLE_HITS,      "Столкновений / 100 тиков"},
    {ChartType::AVG_PROTEINS,         "Белков на агента"},
    {ChartType::AVG_NEURONS,          "Нейронов на агента"},
    {ChartType::AVG_SYNAPSES,         "Синапсов на агента"},
    {ChartType::AVG_WEIGHT_DEVIATION, "Среднее |w - w₀|"},
    {ChartType::AVG_PLASTIC_ACTIVITY, "Сумма |Δw| на синапс"},
};
