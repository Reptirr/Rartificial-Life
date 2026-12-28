#pragma once
#include <ExperimentModel.h>
#include <GenomeUtils.h>
#include <PreConfig.h>
#include <qbytearray.h>
#include <qjsonarray.h>
#include <qjsonobject.h>

enum class ExperimentVarType : uint8_t {
    INT,
    DOUBLE,
    GENOME
};


inline QByteArray exportPreConfigToByteArray(PreConfig conf) {
    QJsonObject main;

    main["version"] = "v1";

    main["seed"] = QString::number(conf.seed);
    main["dt"] = conf.dt;
    main["experiment_type"] = QString::fromStdString(experiment_names[conf.experiment_type]);

    auto *experiment = experimentBy(conf.experiment_type);

    // vars
    QJsonArray vars_js;
    for (auto &[group_id, vars] : conf.real_vars) {
        for (auto &[id, var] : vars) {
            QJsonObject var_js;

            var_js["group"] = group_id;
            var_js["id"] = id;

            if (my::holds<int>(var)) {
                var_js["type"] = static_cast<uint8_t>(ExperimentVarType::INT);
                var_js["val"] = my::get<int>(var);
            }
            else if (my::holds<double>(var)) {
                var_js["type"] = static_cast<uint8_t>(ExperimentVarType::DOUBLE);
                var_js["val"] = my::get<double>(var);
            }
            else if (my::holds<Genome>(var)) {
                var_js["type"] = static_cast<uint8_t>(ExperimentVarType::GENOME);
                auto genome = my::get<Genome>(var);
                var_js["val"] = exportGenomeToJsonObject(genome);
            }

            vars_js.append(var_js);
        }
    }

    main["vars"] = vars_js;

    return QJsonDocument(main).toJson();
}

inline PreConfig importPreConfig(QByteArray &src) {
    PreConfig conf;
    auto main = QJsonDocument::fromJson(src).object();

    conf.experiment_type = experiment_by_name[main["experiment_type"].toString().toStdString()];
    conf.dt = main["dt"].toDouble();
    conf.seed = std::stoull(main["seed"].toString().toStdString());

    for (auto var_v : main["vars"].toArray()) {
        auto var_js = var_v.toObject();

        auto group = var_js["group"].toInt();
        auto id = var_js["id"].toInt();

        auto type = static_cast<ExperimentVarType>(var_js["type"].toInt());
        ExperimentRealVar var;
        if (type == ExperimentVarType::INT) var = var_js["val"].toInt();
        else if (type == ExperimentVarType::DOUBLE) var = var_js["val"].toDouble();
        else if (type == ExperimentVarType::GENOME) var = importGenomeFromJsonObject(var_js["val"].toObject());

        conf.real_vars.try_emplace(group);
        conf.real_vars[group].insert({id, var});
    }

    return conf;
}
