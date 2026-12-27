#pragma once
#include <qjsonobject.h>

struct Genome;

QJsonObject exportGenomeToJson(Genome &genome);
QByteArray exportGenome(Genome &genome);

Genome importGenome(const QByteArray &src);
