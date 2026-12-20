#pragma once

#include <Experiment.h>
#include <ExperimentModel.h>
#include <GenomeUtils.h>
#include <MainWindow.h>
#include <QFileDialog>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>
#include <QPushButton>
#include <QComboBox>
#include <QSpinBox>

/*
 * +--------------------------+
 * | Эксперимент: |  MAIN ^ | |
 * |                          |
 * | Настройки эксперимента:  |
 * | first_agents_num: [500]  |
 * | Genome: []               |
 * |                          |
 * |           Запустить      |
 * +--------------------------+
 */



class PreSimWidget : public QWidget {
    Q_OBJECT

    std::map<void *, ExperimentVar> res_vars_;

    QWidget *vars_w_{};
    Experiment *experiment_{};

    QComboBox *buildCombo() {
        auto *combo = new QComboBox;

        for (auto &[type, name] : experiment_names) {
            combo->addItem(name.data(), QVariant::fromValue(type));
        }

        connect(combo, &QComboBox::currentIndexChanged, [this, combo](int index) {
            auto type = static_cast<ExperimentType>(combo->currentData().toInt());

            delete experiment_;
            experiment_ = experimentBy(type);

            auto *new_vars_w = buildVars(experiment_->experimentVars());

            auto *old = layout()->replaceWidget(vars_w_, new_vars_w);
            delete old;
            vars_w_->deleteLater();

            vars_w_ = new_vars_w;
        });

        return combo;
    }
    QWidget *buildVars(const ExperimentVarsDeclare &vars) {
        auto *grid = new QGridLayout;

        int row{1};
        for (auto &declare : vars) {
            if (declare.is_separator) {
                auto line = new QFrame;
                line->setFrameShape(QFrame::HLine);
                line->setFrameShadow(QFrame::Sunken);

                grid->addWidget(line, row, 0, 1, 2);

                row++; // duplicate the increment from for end
                continue;
            }


            auto *name = new QLabel(QString::fromStdString(declare.name));

            grid->addWidget(name, row, 0);

            void *key{};
            if (my::holds<int>(declare.var)) {
                auto *spin = new QSpinBox;
                spin->setMinimum(declare.min);
                spin->setMaximum(declare.max);

                key = spin;
                connect(spin, &QSpinBox::valueChanged, [this, spin](int x) {
                    res_vars_[spin] = x;
                });

                spin->setValue(my::get<int>(declare.var));

                grid->addWidget(spin, row, 1);
            }
            else if (my::holds<double>(declare.var)) {
                auto *spin = new QDoubleSpinBox;
                spin->setMinimum(declare.min);
                spin->setMaximum(declare.max);

                key = spin;
                connect(spin, &QDoubleSpinBox::valueChanged, [this, spin](double x) {
                    res_vars_[spin] = x;
                });

                spin->setValue(my::get<double>(declare.var));

                grid->addWidget(spin, row, 1);
            }
            else if (my::holds<Genome>(declare.var)) {
                auto *btn = new QPushButton("Выбрать файл генома");

                key = btn;
                connect(btn, &QPushButton::clicked, [this, btn] {
                    auto path = QFileDialog::getOpenFileName(
                        this,
                        "Выбрать файл генома",
                        "",
                        "Genome (*.genome)"
                    );

                    if (path.isEmpty())
                        return;


                    QFile file(path);

                    if (!file.open(QIODevice::ReadOnly))
                        return;

                    auto imported = importGenome(file.readAll());

                    res_vars_[btn] = imported;

                    btn->setText("Геном выбран");
                });

                grid->addWidget(btn, row, 1);
            }

            res_vars_.insert({key, {}});

            row++;
        }

        auto *w = new QWidget;
        w->setLayout(grid);

        return w;
    }
    QLayout *buildButtons() {
        auto *hbox = new QHBoxLayout;

        auto *start_btn = new QPushButton("Запустить симуляцию");
        connect(start_btn, &QPushButton::clicked, [&] {
            std::vector<ExperimentVar> vars;
            for (auto &var: res_vars_ | std::views::values) {
                vars.push_back(var);
            }

            emit finished(experiment_, vars);
        });

        hbox->addWidget(start_btn);

        return hbox;
    }

signals:
    void finished(Experiment *, std::vector<ExperimentVar>);

public:
    explicit PreSimWidget() {
        auto *vbox = new QVBoxLayout;
        setLayout(vbox);

        experiment_ = experimentBy(ExperimentType::MAIN);

        vars_w_ = buildVars(experiment_->experimentVars());

        vbox->addWidget(new QLabel("Настройка эксперимента"));
        vbox->addWidget(buildCombo());
        vbox->addWidget(vars_w_);
        vbox->addStretch();
        vbox->addLayout(buildButtons());

        setMinimumSize(250, 300);
    }
};