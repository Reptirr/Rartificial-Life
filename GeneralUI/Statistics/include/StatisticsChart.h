#pragma once

#include <ChartType.h>
#include <my_unordered_map.h>
#include <QChart>
#include <QColor>
#include <QLineSeries>
#include <QList>
#include <QLegend>
#include <QPen>
#include <QString>
#include <QValueAxis>

#include <ranges>
#include <set>

class StatisticsChart : public QObject {
    Q_OBJECT

    QChart *chart_{};
    QValueAxis *x_axis_{};
    QValueAxis *y_axis_{};

    my::unordered_map<ChartType, QLineSeries *> series_;
    std::set<ChartType> selected_types_;

    static QColor seriesColor(ChartType type) {
        switch (type) {
            case ChartType::NUM_AGENTS:           return QColor("#4e79a7");
            case ChartType::AGENTS_BORN:          return QColor("#59a14f");
            case ChartType::AGENTS_DIED:          return QColor("#e15759");
            case ChartType::AVG_LIFESPAN:         return QColor("#f28e2b");
            case ChartType::MEDIAN_LIFESPAN:      return QColor("#b07aa1");
            case ChartType::SURVIVAL_CURVE:       return QColor("#76b7b2");
            case ChartType::AGENTS_WITHOUT_FOOD:  return QColor("#4e79a7");
            case ChartType::NUM_FOOD:             return QColor("#edc949");
            case ChartType::FOOD_EATEN:           return QColor("#af7aa1");
            case ChartType::AVG_ENERGY:           return QColor("#ff9da7");
            case ChartType::P10_ENERGY:           return QColor("#9c755f");
            case ChartType::RED_VICTIM_ENERGY:    return QColor("#c65d7b");
            case ChartType::RED_CIRCLE_HITS:      return QColor("#bab0ab");
            case ChartType::AVG_PROTEINS:         return QColor("#2f6b8a");
            case ChartType::AVG_NEURONS:          return QColor("#8e6c8a");
            case ChartType::AVG_SYNAPSES:         return QColor("#6b9b8a");
            case ChartType::AVG_WEIGHT_DEVIATION: return QColor("#d18b47");
            case ChartType::AVG_PLASTIC_ACTIVITY: return QColor("#7d83a8");
            default:                              return QColor("#4e79a7");
        }
    }

    void setSeries(ChartType type) {
        auto *s = series_[type];

        chart_->addSeries(s);
        s->attachAxis(x_axis_);
        s->attachAxis(y_axis_);
    }

    void removeSeries(ChartType type) {
        auto *series = series_[type];
        chart_->removeSeries(series);
        series->setParent(this);
    }

    void updateTitles() {
        if (selected_types_.empty()) {
            chart_->setTitle(QString{});
            x_axis_->setTitleText("Тики симуляции");
            y_axis_->setTitleText("Значение");
            chart_->legend()->hide();
            return;
        }

        chart_->setTitle("Выбранные показатели");
        x_axis_->setTitleText(selected_types_.contains(ChartType::SURVIVAL_CURVE)
            ? "Возраст агента, тики"
            : "Тики симуляции");

        if (selected_types_.size() == 1)
            y_axis_->setTitleText(QString::fromStdString(chart_type_y_names.at(*selected_types_.begin())));
        else
            y_axis_->setTitleText("Значение (единицы зависят от показателя)");

        chart_->legend()->show();
    }

public: // slots
    void setGraphSelected(const ChartType type, const bool selected) {
        if (type == ChartType::NONE || !series_.contains(type))
            return;

        const bool is_selected = selected_types_.contains(type);
        if (is_selected == selected)
            return;

        if (selected) {
            selected_types_.insert(type);
            setSeries(type);
        } else {
            removeSeries(type);
            selected_types_.erase(type);
        }

        updateTitles();
    }

    bool isGraphSelected(ChartType type) const {
        return selected_types_.contains(type);
    }

    int selectedCount() const {
        return static_cast<int>(selected_types_.size());
    }

    void appendPoints(ChartType type, QList<QPointF> p) {
        if (!series_.contains(type))
            return;

        series_[type]->append(p);
    }

    void replacePoints(ChartType type, const QList<QPointF> &p) {
        if (!series_.contains(type))
            return;

        series_[type]->replace(p);
    }

public:
    explicit StatisticsChart(QObject *parent = nullptr) : QObject(parent) {
        chart_ = new QChart;

        // create series
        for (auto &type: chart_type_names | std::views::keys) {
            if (type == ChartType::NONE)
                continue;

            auto *series = new QLineSeries(this);
            series->setName(QString::fromStdString(chart_type_names.at(type)));
            series->setPen(QPen(seriesColor(type), 2));
            series_.insert({type, series});
        }

        chart_->legend()->setAlignment(Qt::AlignBottom);
        chart_->legend()->hide();

        // axis for chart
        x_axis_ = new QValueAxis;
        x_axis_->setRange(0, 100);
        x_axis_->setTitleText("Тики симуляции");

        y_axis_ = new QValueAxis;
        y_axis_->setRange(0, 100);
        y_axis_->setTitleText("Значение");

        chart_->addAxis(x_axis_, Qt::AlignBottom);
        chart_->addAxis(y_axis_, Qt::AlignLeft);
    }

    QChart *chart() const {
        return chart_;
    }
};
