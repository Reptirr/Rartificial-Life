#pragma once

#include <ActionManager.h>
#include <Experiment.h>
#include <ExperimentModel.h>
#include <FileUtils.h>
#include <GenomeUtils.h>
#include <PreConfigUtils.h>
#include <QLineEdit>
#include <QFileDialog>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>
#include <QPushButton>
#include <QComboBox>
#include <SpinUtils.h>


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


/*
 * при изменении значения вводом сохраняется в дефолт-конфиг (ставится флаг edited)
 * при импорте конфига не сохраняется в дефолт (edited сбрасывается при импорте)
 *
 * в деструкторе значение сохраняется в дефолт при edited==true
 */

class PreSimWidget : public QWidget {
    Q_OBJECT

    bool correct_finish{}; // завершено закрытием или переходом в MainWindow
    bool edited{}; // была ли правка руками (при импорте сбрасывается)

    // <group_id, <id, var>>
    std::unordered_map<int, std::unordered_map<int, ExperimentVar>> res_vars_;
    double dt_{};
    uint64_t seed_{};

    QWidget *vars_w_{};
    Experiment *experiment_{};
    ExperimentType experiment_type_{};

    void defaultingFinish() {
        if (edited) {
            // сохраняем в дефолт конфиг
            auto save_dir = QApplication::applicationDirPath();
            const auto file_name = QString::fromStdString(experiment_names[experiment_type_]) + "__default.json";
            save_dir += "/" + file_name;

            std::unordered_map<int, std::unordered_map<int, ExperimentRealVar>> real_vars;
            for (auto &[group, vars] : res_vars_) {
                for (auto &[id, var] : vars) {
                    if (my::holds<int*>(var)) real_vars[group][id] = *my::get<int*>(var);
                    else if (my::holds<double*>(var)) real_vars[group][id] = *my::get<double*>(var);
                    else if (my::holds<Genome*>(var)) real_vars[group][id] = *my::get<Genome*>(var);
                }
            }
            auto conf = PreConfig{
                .experiment_type = experiment_type_,
                .real_vars = real_vars,
                .dt = dt_,
                .seed = seed_,
            };

            auto bytes = exportPreConfigToByteArray(conf);

            writeFile(save_dir, bytes);
        }
    }
    void defaultingStart() {
        // type, res_vars must be configured

        auto from_file = QApplication::applicationDirPath();
        from_file += "/" + experiment_names[experiment_type_] + "__default.json";

        if (!QFile::exists(from_file))
            return; // no default config

        QByteArray bytes;
        if (!readFile(from_file, bytes))
            return;

        auto conf = importPreConfig(bytes);

        seed_ = conf.seed;
        dt_ = conf.dt;

        for (const auto &[group, vars] : conf.real_vars) {
            auto g = res_vars_.find(group);
            if (g == res_vars_.end()) continue;

            for (const auto &[id, var] : vars) {
                auto it = g->second.find(id);
                if (it == g->second.end()) continue;

                if (my::holds<int>(var) && my::holds<int*>(it->second)) *my::get<int*>(it->second) = my::get<int>(var);
                else if (my::holds<double>(var) && my::holds<double*>(it->second)) *my::get<double*>(it->second) = my::get<double>(var);
                else if (my::holds<Genome>(var) && my::holds<Genome*>(it->second)) *my::get<Genome*>(it->second) = my::get<Genome>(var);
                else my_assert(false);
            }
        }
    }



    template<typename T>
    void assignVar(int group_id, int id, T val) {
        edited = true;
        const auto &var = res_vars_[group_id][id];
        *my::get<T*>(var) = val;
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

        for (auto &declare : vars)
            if (!declare.is_separator)
                res_vars_[declare.group].insert({declare.id, declare.var});

        defaultingStart();

        int row{0};
        for (auto &declare : vars) {
            if (declare.is_separator) {
                auto line = new QFrame;
                line->setFrameShape(QFrame::HLine);
                line->setFrameShadow(QFrame::Sunken);

                grid->addWidget(line, row, 0, 1, 3);

                row++; // duplicate the increment from for end
                continue;
            }

            auto *name = new QLabel(QString::fromStdString(declare.name));

            grid->addWidget(name, row, 0);


            if (my::holds<int*>(declare.var)) {
                auto *spin = new QSpinBox;
                spin->setMinimum(declare.min);
                spin->setMaximum(declare.max);

                spin->setValue(*my::get<int*>(declare.var));

                connect(spin, &QSpinBox::valueChanged, [this, declare](int x) {
                    assignVar(declare.group, declare.id, x);
                });

                grid->addWidget(spin, row, 1, 1, 2);
            }
            else if (my::holds<double*>(declare.var)) {
                auto *spin = new TrimmedDoubleSpinBox;
                spin->setDecimals(15);
                spin->setMinimum(declare.min);
                spin->setMaximum(declare.max);

                spin->setValue(*my::get<double*>(declare.var));

                connect(spin, &QDoubleSpinBox::valueChanged, [this, declare](double x) {
                    assignVar(declare.group, declare.id, x);
                });

                grid->addWidget(spin, row, 1, 1, 2);
            }
            else if (my::holds<Genome*>(declare.var)) {
                auto *btn = new QPushButton(*my::get<Genome*>(declare.var) == Genome{} ? "Выбрать геном" : "Геном выбран");
                auto *reset_btn = new QPushButton("сброс");

                connect(btn, &QPushButton::clicked, [this, declare, btn] {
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

                    auto imported = importGenomeFromByteArray(file.readAll());

                    assignVar(declare.group, declare.id, imported);

                    btn->setText("Геном выбран");
                });

                connect(reset_btn, &QPushButton::clicked, [this, declare, btn]  {
                     assignVar(declare.group, declare.id, Genome{});
                    btn->setText("Выбрать геном");
                });

                grid->addWidget(btn, row, 1);
                grid->addWidget(reset_btn, row, 2);
            }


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
        grid->addWidget(dt_spin, row++, 1, 1, 2);


        auto *seed_label = new QLabel("Сид (рандом)");
        auto *seed_edit = new QLineEdit;
        seed_edit->setValidator(new U64Validator);
        connect(seed_edit, &QLineEdit::textChanged, [this](const QString &str) {
            this->seed_ = str.toULongLong();
        });



        seed_edit->setText(QString::number(seed_));

        grid->addWidget(seed_label, row, 0, 1, 2);
        grid->addWidget(seed_edit, row++, 1, 1, 2);

        return w;
    }
    QLayout *buildButtons() {
        auto *hbox = new QHBoxLayout;

        auto *start_btn = new QPushButton("Запустить симуляцию");
        connect(start_btn, &QPushButton::clicked, [&] {
            // values almost changed in Experiment
            // move ownership to receiver (MainWindow)
            correct_finish = true;
            emit finished(experiment_, dt_, seed_);
        });

        hbox->addWidget(start_btn);

        return hbox;
    }

signals:
    void finished(Experiment *experiment, double dt, uint64_t seed);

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

        setAttribute(Qt::WA_DeleteOnClose);
    }

    ~PreSimWidget() override {
        // ownership does not moved to receiver (MainWindow)
        if (!correct_finish)
            delete experiment_;

        defaultingFinish();
    }
};