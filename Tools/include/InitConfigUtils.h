#pragma once
#include <ExperimentModel.h>
#include <GenomeUtils.h>
#include <Model.h>
#include <qbytearray.h>
#include <qjsonarray.h>
#include <qjsonobject.h>

enum class ExperimentVarType : uint8_t {
    INT,
    DOUBLE,
    GENOME
};


QByteArray exportPreSimConfigToJSON(PreSimConfig conf) {
    QJsonObject main;

    main["version"] = "v1";

    main["seed"] = QString::number(conf.seed);
    main["dt"] = conf.dt_;
    main["experiment_type"] = QString::fromStdString(experiment_names[conf.experiment_type]);

    // vars
    QJsonArray vars_js;
    for (auto &var : conf.vars) {
        QJsonObject var_js;

        var_js["_name"] = QString::fromStdString(var.name);
        var_js["group"] = var.group;
        var_js["id"] = var.id;

        if (my::holds<int*>(var.var)) {
            var_js["type"] = static_cast<uint8_t>(ExperimentVarType::INT);
            var_js["val"] = *my::get<int*>(var.var);
        }
        else if (my::holds<double*>(var.var)) {
            var_js["type"] = static_cast<uint8_t>(ExperimentVarType::DOUBLE);
            var_js["val"] = *my::get<double*>(var.var);
        }
        else if (my::holds<Genome*>(var.var)) {
            var_js["type"] = static_cast<uint8_t>(ExperimentVarType::GENOME);
            var_js["val"] = exportGenomeToJson(*my::get<Genome*>(var.var));
        }
    }

    main["vars"] = vars_js;

    return QJsonDocument(main).toJson();
}

PreSimConfig importPreSimConfig(QByteArray &src) {
    PreSimConfig conf;
    auto main = QJsonDocument::fromJson(src).object();

    conf.experiment_type = experiment_by_name[main["experiment_type"].toString().toStdString()];
    conf.dt_ = main["dt"].toDouble();
    conf.seed = std::stoull(main["seed"].toString().toStdString());

    for (auto var_v : main["vars"].toArray()) {
        ExperimentVarDeclare var;
        auto var_js = var_v.toObject();

        var.group = var_js["group"].toInt();
        var.id = var_js["id"].toInt();

        auto type = static_cast<ExperimentVarType>(var_js["type"].toInt());

        if (type == ExperimentVarType::INT) var.var = main["val"].toInt();
        else if (type == ExperimentVarType::DOUBLE) var.var = main["val"].toDouble();
    }
}