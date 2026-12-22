#pragma once

struct Genome;

QByteArray exportGenome(Genome &genome);
Genome importGenome(const QByteArray &src);
