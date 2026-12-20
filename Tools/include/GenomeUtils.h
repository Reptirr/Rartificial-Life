#pragma once
#include <string>

struct Genome;

QByteArray exportGenome(Genome &genome);
Genome importGenome(const QByteArray &src);
