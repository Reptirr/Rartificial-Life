#pragma once

#include <QAction>
#include <QMenu>
#include <QSignalBlocker>
#include <QToolButton>
#include <QTimer>
#include <QString>
#include <QVBoxLayout>
#include <QWidget>
#include <StatisticsChart.h>
#include <StatisticsChartView.h>

#include <initializer_list>
#include <map>

class StatisticsWidget : public QWidget {
    Q_OBJECT

    QToolButton *selector_{};
    QMenu *selection_menu_{};
    StatChartView *chart_view_{};

    StatisticsChart *statistics_chart_{};
    QTimer *statistics_request_timer_{};

    std::map<ChartType, QAction *> chart_actions_;

    void addChartGroup(const QString &name, std::initializer_list<ChartType> types) {
        selection_menu_->addSection(name);

        for (auto type : types) {
            auto *action = selection_menu_->addAction(QString::fromStdString(chart_type_names.at(type)));
            action->setCheckable(true);
            chart_actions_.insert({type, action});

            connect(action, &QAction::toggled, this, [this, type](bool checked) {
                changeGraphSelection(type, checked);
            });
        }
    }

    void buildSelector() {
        selector_ = new QToolButton;
        selector_->setText("Показатели");
        selector_->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        selector_->setPopupMode(QToolButton::InstantPopup);

        selection_menu_ = new QMenu(selector_);
        auto *clear_action = selection_menu_->addAction("Сбросить выбор");
        connect(clear_action, &QAction::triggered, this, [this] {
            for (auto &[type, action] : chart_actions_) {
                QSignalBlocker blocker(action);
                action->setChecked(false);
                statistics_chart_->setGraphSelected(type, false);
            }
            updateSelectorText();
        });
        selection_menu_->addSeparator();

        addChartGroup("Популяция", {
            ChartType::NUM_AGENTS,
            ChartType::AGENTS_BORN,
            ChartType::AGENTS_DIED
        });
        addChartGroup("Выживаемость", {
            ChartType::AVG_LIFESPAN,
            ChartType::MEDIAN_LIFESPAN,
            ChartType::SURVIVAL_CURVE,
            ChartType::AGENTS_WITHOUT_FOOD
        });
        addChartGroup("Питание", {
            ChartType::NUM_FOOD,
            ChartType::FOOD_EATEN
        });
        addChartGroup("Энергия", {
            ChartType::AVG_ENERGY,
            ChartType::P10_ENERGY,
            ChartType::RED_VICTIM_ENERGY,
            ChartType::RED_CIRCLE_HITS
        });
        addChartGroup("Мозг и пластичность", {
            ChartType::AVG_PROTEINS,
            ChartType::AVG_NEURONS,
            ChartType::AVG_SYNAPSES,
            ChartType::AVG_WEIGHT_DEVIATION,
            ChartType::AVG_PLASTIC_ACTIVITY
        });

        selector_->setMenu(selection_menu_);
        chart_actions_.at(ChartType::NUM_AGENTS)->setChecked(true);
        updateSelectorText();
    }

    void changeGraphSelection(ChartType type, bool selected) {
        if (selected && type == ChartType::SURVIVAL_CURVE) {
            for (auto &[other_type, action] : chart_actions_) {
                if (other_type == type || !action->isChecked())
                    continue;

                QSignalBlocker blocker(action);
                action->setChecked(false);
                statistics_chart_->setGraphSelected(other_type, false);
            }
        } else if (selected) {
            auto it = chart_actions_.find(ChartType::SURVIVAL_CURVE);
            if (it != chart_actions_.end() && it->second->isChecked()) {
                QSignalBlocker blocker(it->second);
                it->second->setChecked(false);
                statistics_chart_->setGraphSelected(ChartType::SURVIVAL_CURVE, false);
            }
        }

        statistics_chart_->setGraphSelected(type, selected);
        updateSelectorText();
    }

    void updateSelectorText() {
        selector_->setText(QString("Показатели (%1)").arg(statistics_chart_->selectedCount()));
    }

    void buildChartView() {
        chart_view_ = new StatChartView;
        chart_view_->setChart(statistics_chart_->chart());
    }

    void buildUI() {
        auto *vbox = new QVBoxLayout;
        vbox->setContentsMargins(0, 0, 0, 0);
        vbox->setSpacing(6);
        setLayout(vbox);

        vbox->addWidget(selector_, 0, Qt::AlignLeft);
        vbox->addWidget(chart_view_);
    }

signals:
    void newStatisticsRequest();

public: // slots
    void newStatistics(my::unordered_map<ChartType, QList<QPointF>> type_points) const {
        for (auto &[type, points] : type_points) {
            if (type == ChartType::SURVIVAL_CURVE) {
                statistics_chart_->replacePoints(type, points);
                chart_view_->resetDataBounds();
            } else {
                statistics_chart_->appendPoints(type, points);
            }
        }
    }

public:
    StatisticsWidget() {
        statistics_chart_ = new StatisticsChart(this);

        buildSelector();
        buildChartView();
        buildUI();

        // statistics requests
        statistics_request_timer_ = new QTimer(this);
        connect(statistics_request_timer_, &QTimer::timeout, this, [this] {
            emit newStatisticsRequest();
        });
        statistics_request_timer_->start(1000/30); // 30 fps
        emit newStatisticsRequest();
    }
};
