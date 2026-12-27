#pragma once

#include <ActionManager.h>
#include <Experiment.h>
#include <ExperimentModel.h>
#include <GenomeUtils.h>
#include <QLineEdit>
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

class U64Validator : public QValidator
{
public:
    explicit U64Validator(QObject *parent = nullptr) : QValidator(parent) {}

    quint64 minimum = 0;
    quint64 maximum = std::numeric_limits<uint64_t>::max();

    State validate(QString &input, int &) const override {
        if (input.isEmpty())
            return Intermediate;

        bool ok{};
        const quint64 v = input.toULongLong(&ok);
        if (!ok)                // не цифры или переполнение
            return Invalid;
        if (v > maximum)
            return Invalid;
        return v < minimum ? Intermediate : Acceptable;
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
 * | dt: [0.005]              |
 * | seed: [5198324]          |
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
    double dt_{};
    uint64_t seed_{};

    QWidget *vars_w_{};
    Experiment *experiment_{};
    ExperimentType experiment_type_{};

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
            experiment_type_ = type;

            res_vars_.clear();
            auto *new_vars_w = buildVars(experiment_->experimentVars(), this);

            auto *old = layout()->replaceWidget(vars_w_, new_vars_w);
            delete old;
            vars_w_->deleteLater();

            vars_w_ = new_vars_w;
        });

        return combo;
    }
    QWidget *buildVars(const ExperimentVarsDeclare &vars, QWidget *parent) {
        auto *w = new QWidget(parent);
        auto *grid = new QGridLayout(w);

        int row{0};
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
            if (my::holds<int*>(declare.var)) {
                auto *spin = new QSpinBox;
                spin->setMinimum(declare.min);
                spin->setMaximum(declare.max);

                spin->setValue(*my::get<int*>(declare.var));

                key = spin;
                connect(spin, &QSpinBox::valueChanged, [this, spin](int x) {
                    insertVarValue(spin, &x);
                });

                grid->addWidget(spin, row, 1);
            }
            else if (my::holds<double*>(declare.var)) {
                auto *spin = new TrimmedDoubleSpinBox;
                spin->setDecimals(15);
                spin->setMinimum(declare.min);
                spin->setMaximum(declare.max);

                spin->setValue(*my::get<double*>(declare.var));

                key = spin;
                connect(spin, &QDoubleSpinBox::valueChanged, [this, spin](double x) {
                    insertVarValue(spin, &x);
                });

                grid->addWidget(spin, row, 1);
            }
            else if (my::holds<Genome*>(declare.var)) {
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

                    insertVarValue(btn, &imported);

                    btn->setText("Геном выбран");
                });

                grid->addWidget(btn, row, 1);
            }

            res_vars_.push_back({key, declare.var});


            row++;
        }

        // empty row is a stretch
        grid->setRowStretch(row++, 1);

        auto *dt_label = new QLabel("Кол-во секунд в мире за 1 тик");
        auto *dt_spin = new TrimmedDoubleSpinBox;
        dt_spin->setDecimals(10);
        dt_spin->setSingleStep(0.001);

        dt_spin->setMaximum(10);
        dt_spin->setMinimum(0.000000001);
        connect(dt_spin, &QDoubleSpinBox::valueChanged, [this](double x) {
            this->dt_ = x;
        });
        dt_spin->setValue(0.005);

        grid->addWidget(dt_label, row, 0);
        grid->addWidget(dt_spin, row++, 1);


        auto *seed_label = new QLabel("Сид (рандом)");
        auto *seed_edit = new QLineEdit;
        seed_edit->setValidator(new U64Validator);
        connect(seed_edit, &QLineEdit::textChanged, [this](const QString &str) {
            this->seed_ = str.toULongLong();
        });



        seed_edit->setText(QString::number(seed_));

        grid->addWidget(seed_label, row, 0);
        grid->addWidget(seed_edit, row++, 1);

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

            InitConfig conf = {
                .experiment_type = experiment_type_,
                .vars = vars,
                .seed = seed_,
                .dt_ = dt_
            };


            emit finished(conf);
        });

        hbox->addWidget(start_btn);

        return hbox;
    }

signals:
    void finished(InitConfig conf);

public:
    explicit PreSimWidget() {
        // seed
        RngObject obj(std::random_device{}());
        seed_ = obj.randSeed();


        auto *vbox = new QVBoxLayout;
        setLayout(vbox);

        experiment_ = experimentBy(static_cast<ExperimentType>(0));
        vars_w_ = buildVars(experiment_->experimentVars(), this);

        vbox->addWidget(new QLabel("Настройка эксперимента"));
        vbox->addWidget(buildCombo());
        vbox->addWidget(vars_w_);
        vbox->addLayout(buildButtons());

        setMinimumSize(450, 400);
        resize(600, 750);
    }

    ~PreSimWidget() override {
        delete experiment_;
    }
};