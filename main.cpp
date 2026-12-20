
#include <AppStyle.h>
#include <GenomeUtils.h>
#include <MainWindow.h>
#include <PreSim.h>
#include <QApplication>
#include <QSurfaceFormat>

int main(int argc, char* argv[]) {
    // сглаживание
    QSurfaceFormat fmt;
    fmt.setSamples(4);
    QSurfaceFormat::setDefaultFormat(fmt);

    QApplication a{argc, argv};

    // свой стиль
    a.setStyle(new AppStyle);

    auto *preSim = new PreSimWidget;
    preSim->setAttribute(Qt::WA_DeleteOnClose);
    preSim->show();

    QObject::connect(preSim, &PreSimWidget::finished, [=](Experiment *experiment, std::vector<ExperimentVar> vars) {
        preSim->close();

        experiment->setVars(vars);

        auto *w = new MainWindow(experiment);
        w->setAttribute(Qt::WA_DeleteOnClose);
        w->show();
    });



    return a.exec();
}
