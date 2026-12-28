#pragma once
#include <QFile>
#include <QString>


inline bool writeFile(QString path, QByteArray bytes) {
    QFile file(path);

    if (!file.open(QIODeviceBase::WriteOnly))
        return false;

    auto written = file.write(bytes);
    if (written != bytes.size())
        return false;

    if (!file.flush())
        return false;

    return true;
}

inline bool readFile(const QString &path, QByteArray &bytes) {
    QFile file(path);

    if (!file.open(QIODeviceBase::ReadOnly))
        return false;

    bytes = file.readAll();

    return true;
}