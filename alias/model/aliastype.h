#pragma once

#include <QString>

enum class AliasType
{
    Unknown = 0,

    Color,

    SurfaceTexture,
    SurfaceGloss
};

namespace AliasTypeUtils{

inline QString toDisplayText(AliasType t)
{
    switch (t)
    {
        case AliasType::Color: return "Color";
        case AliasType::SurfaceTexture:return "SurfaceTexture";
        case AliasType::SurfaceGloss:return "SurfaceGloss";
        case AliasType::Unknown:return "Unknown";
    }

    return "Unknown";
}

inline QString toCsv(AliasType t)
{
    switch (t)
    {
        case AliasType::Color:return "Color";
        case AliasType::SurfaceTexture:return "SurfaceTexture";
        case AliasType::SurfaceGloss:return "SurfaceGloss";
        case AliasType::Unknown:return "Unknown";
    }

    return "Unknown";
}

inline AliasType fromCsv(const QString& s)
{
    if (s.compare("Color",Qt::CaseInsensitive) == 0) return AliasType::Color;
    if (s.compare("SurfaceTexture",Qt::CaseInsensitive) == 0)return AliasType::SurfaceTexture;
    if (s.compare("SurfaceGloss",Qt::CaseInsensitive) == 0)return AliasType::SurfaceGloss;
    if (s.compare("Unknown",Qt::CaseInsensitive) == 0)return AliasType::Unknown;
    return AliasType::Unknown;
}

}