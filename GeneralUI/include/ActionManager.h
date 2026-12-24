#pragma once

#include <qaction.h>
#include <../../Core/Simulation/Managers/include/Simulation.h>

#define ACTION(name) \
        QAction *name##_{}; \
    public: \
        QAction *name##Action() const { return name##_; } \
    private:

class MainWindow;

inline void action_connect(QAction *act, std::function<void(bool)> func) {
    QObject::connect(act, &QAction::toggled, func);
}

class ActionManager : public QObject {
    Q_OBJECT

    ACTION(simLife)
    ACTION(brainWidgetOpen)
    ACTION(statisticsWidgetOpen)
    ACTION(exportGenome)

    QActionGroup *stacked_group_{};

    MainWindow *main_window_;
    Simulation *sim_{};
    Uuid highlight_;

signals:
    void simLifeTrigger();
    void stackedChangeIndex(int index);

public: // slots
    void onNewHighlight(const Uuid id) {
        exportGenome_->setEnabled(true);
        highlight_ = id;
    }

public:
    explicit ActionManager(QObject *parent, Simulation *sim, MainWindow *window);
};



#undef ACTION
#undef ACTION_CONNECT