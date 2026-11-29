#pragma once

#include <QByteArray>
#include <QString>

struct QByteArray_CsvBinding
{
    using ValueType = QByteArray;

    static QString toCsv(const QByteArray& value)
    {
        return QString::fromLatin1(value.toBase64());
    }

    static QByteArray fromCsv(const QString& text)
    {
        return QByteArray::fromBase64(text.toLatin1());
    }
};
