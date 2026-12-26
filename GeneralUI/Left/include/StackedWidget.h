#pragma once

#include <QHBoxLayout>
#include <QStackedWidget>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <StatisticsWidget.h>

/// the abstraction over stacked_widget and toolbar
class StackedWidget : public QStackedWidget {
    Q_OBJECT

    AgentTabs *agent_tabs_{};
    StatisticsWidget *statistics_widget_{};

signals:
    void agentTabOpen(Uuid uuid); // for highlight
    void agentTabClose(Uuid uuid);
    void newHighlight(Uuid uuid);

    void newStatisticsRequest();

public: // slots
    void onAgentOpen(const Uuid& uuid, Brain *brain) {
        agent_tabs_->onAgentOpen(uuid, brain);
        emit newHighlight(uuid);
    }
    void onAgentClose(const Uuid& uuid) const {
        agent_tabs_->onAgentClose(uuid);
    }

    void onNewStatistics(my::unordered_map<ChartType, QList<QPointF>> x) const {
        statistics_widget_->newStatistics(x);
    }

    void onStackedIndexChange(int index) {
        if (index < 0) {
            hide();
            return;
        }

        setCurrentIndex(index);
        show();
    }

public:
    explicit StackedWidget() {
        hide();

        agent_tabs_ = new AgentTabs;
        statistics_widget_ = new StatisticsWidget;

        // init stacked widgets
        addWidget(agent_tabs_);
        addWidget(statistics_widget_);

        // connects
        connect(agent_tabs_, &AgentTabs::agentTabOpen, this, [&](Uuid uuid) {
            emit agentTabOpen(uuid);
        });
        connect(agent_tabs_, &AgentTabs::agentTabClose, this, [&](Uuid uuid) {
            emit agentTabClose(uuid);
        });

        connect(statistics_widget_, &StatisticsWidget::newStatisticsRequest, this, &StackedWidget::newStatisticsRequest);
    }
};