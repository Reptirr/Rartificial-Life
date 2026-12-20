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


class TrimmedDoubleSpinBox : public QDoubleSpinBox {
public:
    using QDoubleSpinBox::QDoubleSpinBox;

    QString textFromValue(double value) const override {
        QString s = QDoubleSpinBox::textFromValue(value);   // уже с учётом локали и decimals()
        const QString dp = locale().decimalPoint();

        if (s.contains(dp)) {
            while (s.endsWith('0'))
                s.chop(1);
            if (s.endsWith(dp))
                s.chop(dp.size());
        }
        return s;
    }
};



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

struct PreSimExperimentVar {
    void *key{};
    ExperimentVar var;
};

class PreSimWidget : public QWidget {
    Q_OBJECT

    std::vector<PreSimExperimentVar> res_vars_;

    QWidget *vars_w_{};
    Experiment *experiment_{};

    void insertVarValue(void *key, ExperimentVar var) {
        bool inserted{};
        for (auto &res_var : res_vars_) {
            if (res_var.key == key) {
                res_var.var = var;
                inserted = true;
                break;
            }
        }
        my_assert(inserted);
    }

    QComboBox *buildCombo() {
        auto *combo = new QComboBox;

        for (auto &[type, name] : experiment_names) {
            combo->addItem(name.data(), QVariant::fromValue(type));
        }

        connect(combo, &QComboBox::currentIndexChanged, [this, combo](int index) {
            auto type = static_cast<ExperimentType>(combo->currentData().toInt());

            delete experiment_;
            experiment_ = experimentBy(type);

            res_vars_.clear();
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

                spin->setValue(my::get<int>(declare.var));

                key = spin;
                connect(spin, &QSpinBox::valueChanged, [this, spin](int x) {
                    insertVarValue(spin, x);
                });

                grid->addWidget(spin, row, 1);
            }
            else if (my::holds<double>(declare.var)) {
                auto *spin = new TrimmedDoubleSpinBox;
                spin->setDecimals(15);
                spin->setMinimum(declare.min);
                spin->setMaximum(declare.max);

                spin->setValue(my::get<double>(declare.var));

                key = spin;
                connect(spin, &QDoubleSpinBox::valueChanged, [this, spin](double x) {
                    insertVarValue(spin, x);
                });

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

                    insertVarValue(btn, imported);

                    btn->setText("Геном выбран");
                });

                grid->addWidget(btn, row, 1);
            }

            res_vars_.push_back({key, declare.var});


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
            for (auto &res_var: res_vars_) {
                vars.push_back(res_var.var);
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

        setMinimumSize(450, 400);
    }
};