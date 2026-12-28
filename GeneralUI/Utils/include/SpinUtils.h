#pragma once
#include <qspinbox.h>
#include <qvalidator.h>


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

class U64Validator : public QValidator {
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