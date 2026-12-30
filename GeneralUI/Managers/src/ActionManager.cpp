#include <ActionManager.h>
#include <GenomeUtils.h>
#include <MainWindow.h>
#include <QFileDialog>
#include <QActionGroup>

ActionManager::ActionManager(QObject *parent, Simulation *sim, MainWindow *window): QObject(parent), main_window_(window), sim_(sim) {
    simLife_ = new QAction("Start");

    brainWidgetOpen_ = new QAction(QIcon(":/icons/brain.svg"), "Brain");
    brainWidgetOpen_->setData(0); // stack index
    brainWidgetOpen_->setCheckable(true);

    statisticsWidgetOpen_ = new QAction(QIcon(":/icons/statistics.svg"), "Statistics");
    statisticsWidgetOpen_->setData(1);
    statisticsWidgetOpen_->setCheckable(true);

    stacked_group_ = new QActionGroup(this);
    stacked_group_->addAction(brainWidgetOpen_);
    stacked_group_->addAction(statisticsWidgetOpen_);
    stacked_group_->setExclusionPolicy(QActionGroup::ExclusionPolicy::ExclusiveOptional);

    exportGenome_ = new QAction("Экспорт генома выбранного существа");
    exportGenome_->setEnabled(false); // no chosen genome

    // shortcuts
    simLife_->setShortcut(Qt::Key_Space);
    exportGenome_->setShortcut(Qt::Key_E);

    brainWidgetOpen_->setShortcut(Qt::Key_1);
    statisticsWidgetOpen_->setShortcut(Qt::Key_2);

    connect(simLife_, &QAction::triggered, this, &ActionManager::simLifeTrigger);
    connect(stacked_group_, &QActionGroup::triggered, [&](const QAction *action) {
        emit stackedChangeIndex(
            action->isChecked() ? action->data().toInt()
                : -1
        );
    });
    connect(exportGenome_, &QAction::triggered, [this] {
        if (!sim_->getAgents().contains(highlight_))
            return;

        // copy
        auto genome = sim_->getAgents().at(highlight_)->getBrain()->getStorage().getGenome();
        auto exported = exportGenomeToByteArray(genome);

        auto path = QFileDialog::getSaveFileName(
            main_window_,
            "Экспорт генома",
            "",
            "Genome (*.genome)"
        );

        if (path.isEmpty()) return;

        QFile file(path);
        if (!file.open(QIODeviceBase::WriteOnly))
            return;

        file.write(exported);
    });
}
