#include <Brain.h>
#include <Genome.h>
#include <Protein.h>
#include <GenomeUtils.h>
#include <qjsonarray.h>
#include <qjsonobject.h>

QJsonObject exportGenomeToJsonObject(Genome &genome) {
    QJsonObject main;

    main["version"] = "v2";

    // genblocks
    QJsonArray genblocks;
    for (int i = 0; i < genome.genblocks.size(); i++) {
        QJsonObject genblock;
        auto &src_genblock = genome.genblocks[i];

        genblock["_comment"] = "genblock " + QString::number(i);

        // gens
        QJsonObject gens;
        for (auto &[gen_name, val] : src_genblock) {
            gens[gen_name.data()] = val;
        }

        // move/avoid proteins
        QJsonArray move_proteins;
        for (auto id : src_genblock.axon_move_proteins)
            move_proteins.append(id);
        QJsonArray avoid_proteins;
        for (auto id : src_genblock.axon_avoid_proteins)
            avoid_proteins.append(id);

        genblock["gens"] = gens;
        genblock["move"] = move_proteins;
        genblock["avoid"] = avoid_proteins;

        genblocks.append(genblock);
    }

    // proteins
    QJsonArray proteins;
    for (int i = 0; i < genome.proteins.size(); i++) {
        QJsonObject protein;
        auto &src_protein = genome.proteins[i];

        protein["_comment"] = "protein " + QString::number(i);
        protein["type"] = src_protein.type == ProteinType::NEURO ? "NEURO"
                                                                       : "RULER";
        protein["point_x"] = src_protein.point.x;
        protein["point_y"] = src_protein.point.y;
        protein["r"] = src_protein.r;
        protein["genblock_i"] = src_protein.genblock_i;
        QJsonArray neurons;
        for (auto &[angle, dist] : src_protein.neurons) {
            QJsonObject neuron;
            neuron["angle"] = angle;
            neuron["dist"] = dist;

            neurons.append(neuron);
        }
        protein["neurons"] = neurons;

        proteins.append(protein);
    }

    main["genblocks"] = genblocks;
    main["proteins"] = proteins;

    return main;
}

QByteArray exportGenomeToByteArray(Genome &genome) {
    QJsonObject main = exportGenomeToJsonObject(genome);
    return QJsonDocument(main).toJson();
}

Genome importGenomeFromJsonObject(const QJsonObject &main) {
    if (main["version"] != "v2")
        throw new std::exception;

    Genome res;

    // genblocks
    for (auto json_genblock_v : main["genblocks"].toArray()) {
        GenBlock genblock;
        auto json_genblock = json_genblock_v.toObject();

        // gens
        for (const auto &[key, val] : json_genblock["gens"].toObject().toVariantMap().toStdMap())
            genblock[key.toStdString()] = val.toDouble();


        // move
        for (auto &id : json_genblock["move"].toArray().toVariantList())
            genblock.axon_move_proteins.push_back(id.toInt());

        // avoid
        for (auto &id : json_genblock["avoid"].toArray().toVariantList())
            genblock.axon_avoid_proteins.push_back(id.toInt());

        res.genblocks.push_back(genblock);
    }

    // proteins
    int i{};
    for (auto json_protein_v : main["proteins"].toArray()) {
        Protein protein;
        auto json_protein = json_protein_v.toObject();

        protein.id = i;
        protein.point = BrainPoint{.x = json_protein["point_x"].toDouble(), .y = json_protein["point_y"].toDouble()};
        protein.r = json_protein["r"].toDouble();
        protein.type = json_protein["type"].toString() == "NEURO" ? ProteinType::NEURO : ProteinType::RULER;
        protein.genblock_i = json_protein["genblock_i"].toInt();

        for (auto json_neuron_v : json_protein["neurons"].toArray()) {
            NeuronInfo info;
            auto json_neuron = json_neuron_v.toObject();

            info.angle = json_neuron["angle"].toDouble();
            info.dist = json_neuron["dist"].toDouble();

            protein.neurons.push_back(info);
        }

        res.proteins.push_back(protein);

        i++;
    }
    return res;
}


Genome importGenomeFromByteArray(const QByteArray &src) {
    return importGenomeFromJsonObject(QJsonDocument::fromJson(src).object());
}
