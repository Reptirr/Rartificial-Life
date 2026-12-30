#pragma once

#include <ActionManager.h>
#include <QApplication>
#include <QToolBar>
#include <QLabel>

class ControlPanel : public QToolBar {
    Q_OBJECT

    ActionManager *actions_{};
    QAction *simLife_{};

    QSlider *tpsSlider_{};
    QLabel *tpsLabel_{};

signals:
    void needTpsChange(int);

public slots:
    void onSimLife(const bool running) const {
        if (running) {
            simLife_->setText("Stop");
            simLife_->setIcon(style()->standardIcon(QStyle::SP_MediaStop));
        } else {
            simLife_->setText("Start");
            simLife_->setIcon(QApplication::style()->standardIcon(QStyle::SP_MediaPlay));
        }
    }

public:
    explicit ControlPanel(ActionManager *actions, QWidget *parent = nullptr) : QToolBar(parent), actions_(actions) {
        setMovable(false);
        setFloatable(false);

        simLife_ = actions_->simLifeAction();
        tpsSlider_ = new QSlider;
        tpsLabel_ = new QLabel;

        setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

        addAction(simLife_);
        simLife_->setIcon(QApplication::style()->standardIcon(QStyle::SP_MediaPlay));
        simLife_->setText("Start");

        addSeparator();

        addWidget(tpsSlider_);
        tpsSlider_->setMinimum(1);
        tpsSlider_->setMaximum(1001);
        tpsSlider_->setValue(1001);
        tpsSlider_->setOrientation(Qt::Horizontal);
        tpsSlider_->setFixedWidth(100);
        addWidget(tpsLabel_);
        tpsLabel_->setText("много");
        connect(tpsSlider_, &QSlider::valueChanged, [&] (int x) {
            if (x < 1001) {
                emit needTpsChange(x);
                tpsLabel_->setText(QString::number(x));
            }
            else {
                emit needTpsChange(-1);
                tpsLabel_->setText("многа");
            }
        });
    }
};