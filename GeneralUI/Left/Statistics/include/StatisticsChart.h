#pragma once

#include <ChartType.h>
#include <my_unordered_map.h>
#include <QChart>
#include <QLineSeries>
#include <QValueAxis>

class StatisticsChart : public QObject {
    Q_OBJECT

    QChart *chart_{};
    QValueAxis *x_axis_{};
    QValueAxis *y_axis_{};

    my::unordered_map<ChartType, QLineSeries *> series_;
    ChartType current_graph{};

    void setSeries(ChartType type) {
        auto *s = series_[type];

        chart_->addSeries(s);
        s->attachAxis(x_axis_);
        s->attachAxis(y_axis_);
    }

    void removeSeries(ChartType type) {
        auto *s = series_[type];

        chart_->removeSeries(s);
    }

public: // slots
    void changeGraph(const ChartType type) {
        auto changeSeries = [this](ChartType type) {
            if (current_graph != ChartType::NONE) removeSeries(current_graph);
            setSeries(type);

            current_graph = type;
        };

        if (type != ChartType::NONE) {
            changeSeries(type);
        }
    }

    void appendPoints(ChartType type, QList<QPointF> p) {
        if (!series_.contains(type))
            return;

        series_[type]->append(p);
    }

public:
    StatisticsChart() {
        chart_ = new QChart;

        // create series
        for (auto &type: chart_type_names | std::views::keys) {
            auto *series = new QLineSeries;
            series_.insert({type, series});
        }


        // axis for chart
        x_axis_ = new QValueAxis;
        x_axis_->setRange(0, 100);
        x_axis_->setTitleText("x");

        y_axis_ = new QValueAxis;
        y_axis_->setRange(0, 100);
        y_axis_->setTitleText("y");

        chart_->addAxis(x_axis_, Qt::AlignBottom);
        chart_->addAxis(y_axis_, Qt::AlignLeft);
    }

    QChart *chart() const {
        return chart_;
    }

};
