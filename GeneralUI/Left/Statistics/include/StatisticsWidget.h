#pragma once

#include <qboxlayout.h>
#include <QComboBox>
#include <QSplitter>
#include <QWidget>
#include <StatisticsChart.h>
#include <StatisticsChartView.h>

/*
 * UI:
 * +----------------------------------------+
 * | \/ Среднее кол-во съеденной еды агента |
 * +----------------------------------------+
 * |                                        |
 * |            ГРАФИК                      |
 * |                                        |
 * +----------------------------------------+
 */

class StatisticsWidget : public QWidget {
    Q_OBJECT

    QComboBox *combo_{};
    StatChartView *chart_view_{};

    // CHART_TYPE = combo index
    StatisticsChart *statistics_chart_{};

    QTimer *statistics_request_timer_{};

    void buildCombo() {
        combo_ = new QComboBox;

        for (auto &name: chart_type_names | std::views::values) {
            combo_->addItem(name.data());
        }

        connect(combo_, &QComboBox::currentIndexChanged, [&](int i) {
            statistics_chart_->changeGraph(static_cast<ChartType>(i));
        });
    }
    void buildChartView() {
        chart_view_ = new StatChartView;

        chart_view_->setChart(statistics_chart_->chart());
    }
    void buildUI() {
        auto *vbox = new QVBoxLayout;
        setLayout(vbox);

        vbox->addWidget(combo_);
        combo_->setContentsMargins(10, 10, 10, 10);

        auto *splitter = new QSplitter; // just for ui
        splitter->setContentsMargins(0, 0, 0, 0);
        vbox->addWidget(splitter);

        vbox->addWidget(chart_view_);
    }

signals:
    void newStatisticsRequest();

public: // slots
    void newStatistics(my::unordered_map<ChartType, QList<QPointF>> type_points) const {
        for (auto &[type, points] : type_points) {
            statistics_chart_->appendPoints(type, points);
        }
    }

public:
    StatisticsWidget() {
        statistics_chart_ = new StatisticsChart;

        buildCombo();
        buildChartView();
        buildUI();


        // statistics requests
        statistics_request_timer_ = new QTimer;
        connect(statistics_request_timer_, &QTimer::timeout, [&] {
            emit newStatisticsRequest();
        });
        statistics_request_timer_->start(1000/30); // 30 fps
        emit newStatisticsRequest();
    }
};