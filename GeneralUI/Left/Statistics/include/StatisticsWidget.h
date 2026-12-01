#pragma once

#include <qboxlayout.h>
#include <QChartView>
#include <QComboBox>
#include <QSplitter>
#include <QWidget>
#include <StatisticsChart.h>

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
    QChartView *chart_view_{};

    // CHART_TYPE = combo index
    StatisticsChart *statistics_chart_{};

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
        chart_view_ = new QChartView;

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

public:
    StatisticsWidget() {
        statistics_chart_ = new StatisticsChart;

        buildCombo();
        buildChartView();

        buildUI();
    }
};