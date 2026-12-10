#pragma once

#include <ProcessMonitor.h>
#include <QLabel>
#include <QStatusBar>
#include <QTimer>

class StatusBar : public QStatusBar {
    QLabel *tps_{};
    QLabel *tick_{};
    QLabel *seed_{};

    QLabel *cpu_{};
    QLabel *ram_{};
    QLabel *gpu_{};
    QLabel *vram_{};

    QTimer *resource_timer_{};
    ProcessMonitor process_monitor_;

    static QString formatPercent(const QString &name, double value) {
        if (value < 0.0)
            return name + ": n/a";
        return name + ": " + QString::number(value, 'f', 1) + "%";
    }

    static QString formatMemory(const QString &name, double value) {
        if (value < 0.0)
            return name + ": n/a";
        return name + ": " + QString::number(value, 'f', 0) + " MB";
    }

    void updateResources() {
        const auto metrics = process_monitor_.sample();
        cpu_->setText(formatPercent("CPU", metrics.cpu));
        ram_->setText(formatMemory("RAM", metrics.ram));
        gpu_->setText(formatPercent("GPU", metrics.gpu));
        vram_->setText(formatMemory("VRAM", metrics.vram));
    }

public slots:
    void onSeed(unsigned int seed) {
        seed_->setText("Seed: " + QString::number(seed));
    }

    void onTps(double tps) {
        tps_->setText("TPS: " + QString::number(tps, 'f', 2));
    }

    void onTick(unsigned int tick) {
        tick_->setText("Tick: " + QString::number(tick));
    }

public:
    StatusBar() {
        tps_ = new QLabel("TPS: 0", this);
        tick_ = new QLabel("Tick: 0", this);
        seed_ = new QLabel("Seed: 0", this);

        cpu_ = new QLabel("CPU: n/a", this);
        ram_ = new QLabel("RAM: n/a", this);
        gpu_ = new QLabel("GPU: n/a", this);
        vram_ = new QLabel("VRAM: n/a", this);

        cpu_->setToolTip("Ralife process CPU usage");
        ram_->setToolTip("Ralife process working set (includes shared pages)");
        gpu_->setToolTip("Ralife process maximum GPU engine usage");
        vram_->setToolTip("Ralife process local video memory usage");

        addPermanentWidget(cpu_);
        addPermanentWidget(ram_);
        addPermanentWidget(gpu_);
        addPermanentWidget(vram_);
        addPermanentWidget(tps_);
        addPermanentWidget(tick_);
        addPermanentWidget(seed_);

        resource_timer_ = new QTimer(this);
        resource_timer_->setInterval(1000);
        connect(resource_timer_, &QTimer::timeout, this, [this] {
            updateResources();
        });
        resource_timer_->start();
        updateResources();
    }
};
