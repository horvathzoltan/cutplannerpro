#pragma once

#include "common/surface/surfacetype.h"
#include "namedcolor.h"

struct ColorSurface
{
    QString rawInput;

    QString colorText;
    NamedColor color;

    SurfaceSpecification surface =  {};

    bool hasColor() const
    {
        return color.isValid();
    }

    bool hasSurface() const
    {
        return !SurfaceSpecificationUtils::isEmpty(surface);
    }
};


// TODO ez nem redundáns kód véletlenül?
namespace ColorSurfaceParser
{
inline ColorSurface parse(
    const QString& raw)
{
    ColorSurface result;
    result.rawInput =raw.trimmed();

    const auto parsed = SurfaceTypeUtils::extractSurface(result.rawInput);

    result.colorText =parsed.rawColorText;
    result.color =parsed.color;
    result.surface =parsed.surface;

    return result;
}
}
