#pragma once

#include "common/surface/surfacetype.h"

// struct SurfaceType_CsvBinding
// {
//     using ValueType = SurfaceType;

//     static QString toCsv(SurfaceType v)
//     {
//         return SurfaceTypeUtils::toCode(v);
//     }

//     static SurfaceType fromCsv( const QString& s)
//     {
//         return SurfaceTypeUtils::fromCode(s);
//     }
// };


struct SurfaceSpecification_CsvBinding
{
    using ValueType =
        SurfaceSpecification;

    static QString toCsv(
        const SurfaceSpecification& v)
    {
        return
            SurfaceSpecificationUtils::toCode(
                v);
    }

    static SurfaceSpecification fromCsv(
        const QString& s)
    {
        return
            SurfaceSpecificationUtils::fromCode(
                s);
    }
};