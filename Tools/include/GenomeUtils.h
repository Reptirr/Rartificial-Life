#pragma once
#include <qjsonobject.h>

struct Genome;

QJsonObject exportGenomeToJsonObject(Genome &genome);
QByteArray exportGenomeToByteArray(Genome &genome);

Genome importGenomeFromJsonObject(const QJsonObject &src);
Genome importGenomeFromByteArray(const QByteArray &src);
