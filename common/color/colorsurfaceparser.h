#pragma once

#include "common/surface/surfacetype.h"
#include "namedcolor.h"

struct ColorSurface
{
    QString rawInput;

    QString colorText;
    NamedColor color;

    SurfaceType surface = SurfaceType::Unknown;

    bool hasColor() const
    {
        return color.isValid();
    }

    bool hasSurface() const
    {
        return surface != SurfaceType::Unknown;
    }
};

namespace ColorSurfaceParser
{
inline ColorSurface parse(const QString& raw)
{
    ColorSurface result;

    result.rawInput = raw.trimmed();

    auto [colorPart, surfacePart] =
        SurfaceTypeUtils::extractSurface(result.rawInput);

    result.colorText = colorPart.trimmed();
    result.color     = NamedColor::fromUserInput(result.colorText);
    result.surface   = surfacePart;

    return result;
}
}
