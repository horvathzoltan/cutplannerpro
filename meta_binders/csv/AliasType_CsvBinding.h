#pragma once

#include "alias/model/aliastype.h"

struct AliasType_CsvBinding
{
    using ValueType = AliasType;

    static QString toCsv(AliasType v)
    {
        return AliasTypeUtils::toCsv(v);
    }

    static AliasType fromCsv( const QString& s)
    {
        return AliasTypeUtils::fromCsv(s);
    }
};