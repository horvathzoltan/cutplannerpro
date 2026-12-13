#pragma once
#include <QMap>
#include <QRegularExpression>
#include <QString>

#include <common/color/namedcolor.h>
#include <alias/registry/alias_registry.h>

// enum class SurfaceType {
//     Smooth,
//     FineStructure,
//     CoarseStructure,
//     Matt,
//     Glossy,
//     Satin,
//     Unknown
// };




enum class SurfaceTexture
{
    Unknown,

    Smooth,
    FineStructure,
    CoarseStructure
};

namespace SurfaceTextureUtils
{
inline QString toDisplayText(SurfaceTexture s) {
    switch (s) {
    case SurfaceTexture::Smooth:        return "Smooth";
    case SurfaceTexture::FineStructure: return "FineStructure";
    case SurfaceTexture::CoarseStructure:return "CoarseStructure";
    default: return "";
    }
}

inline QString toCode(SurfaceTexture s) {
    switch (s) {
    case SurfaceTexture::Smooth:        return "SM";
    case SurfaceTexture::FineStructure: return "FS";
    case SurfaceTexture::CoarseStructure:return "CS";
    default: return "";
    }
}

inline SurfaceTexture fromCode(const QString& code) {
    QString c = code.trimmed().toUpper();
    if (c == "SM") return SurfaceTexture::Smooth;
    if (c == "FS") return SurfaceTexture::FineStructure;
    if (c == "CS") return SurfaceTexture::CoarseStructure;
    return SurfaceTexture::Unknown;
}
}

enum class SurfaceGloss
{
    Unknown,

    Matt,
    Glossy,
    Satin
};


namespace SurfaceGlossUtils
{
inline QString toCode(SurfaceGloss s) {
    switch (s) {
    case SurfaceGloss::Matt:          return "MT";
    case SurfaceGloss::Glossy:        return "GL";
    case SurfaceGloss::Satin:         return "ST";
    default: return "";
    }
}

inline SurfaceGloss fromCode(const QString& code) {
    QString c = code.trimmed().toUpper();
    if (c == "MT") return SurfaceGloss::Matt;
    if (c == "GL") return SurfaceGloss::Glossy;
    if (c == "ST") return SurfaceGloss::Satin;
    return SurfaceGloss::Unknown;
}
}

struct SurfaceSpecification
{
    SurfaceTexture texture =SurfaceTexture::Unknown;
    SurfaceGloss gloss =SurfaceGloss::Unknown;
};



inline bool operator==(
    const SurfaceSpecification& a,
    const SurfaceSpecification& b)
{
    return
        a.texture == b.texture
        &&
        a.gloss == b.gloss;
}

inline bool operator!=(
    const SurfaceSpecification& a,
    const SurfaceSpecification& b)
{
    return !(a == b);
}

namespace SurfaceSpecificationUtils
{

inline QString toCode(
    const SurfaceSpecification& surface)
{
    QStringList parts;

    if(surface.texture !=
        SurfaceTexture::Unknown)
    {
        parts <<
            SurfaceTextureUtils::toCode(surface.texture);
    }

    if(surface.gloss !=
        SurfaceGloss::Unknown)
    {
        parts <<
            SurfaceGlossUtils::toCode(
                surface.gloss);
    }

    return
        parts.join(",");
}

inline SurfaceSpecification fromCode(
    const QString& text)
{
    SurfaceSpecification result;

    const QStringList parts =
        text.split(
            ',',
            Qt::SkipEmptyParts);

    for(const QString& part : parts)
    {
        const QString token =
            part.trimmed();

        auto texture =
            SurfaceTextureUtils::fromCode(
                token);

        if(texture !=
            SurfaceTexture::Unknown)
        {
            result.texture =
                texture;

            continue;
        }

        auto gloss =
            SurfaceGlossUtils::fromCode(
                token);

        if(gloss !=
            SurfaceGloss::Unknown)
        {
            result.gloss =
                gloss;

            continue;
        }
    }

    return result;
}

inline bool isEmpty(
    const SurfaceSpecification& surface)
{
    return
        surface.texture ==
            SurfaceTexture::Unknown
        &&
        surface.gloss ==
            SurfaceGloss::Unknown;
}

}




namespace SurfaceTypeUtils {

// inline QString toDisplayText(SurfaceType s) {
//     switch (s) {
//     case SurfaceType::Smooth:        return "Smooth";
//     case SurfaceType::FineStructure: return "Fine Structure";
//     case SurfaceType::CoarseStructure:return "Coarse Structure";
//     case SurfaceType::Matt:          return "Matt";
//     case SurfaceType::Glossy:        return "Glossy";
//     case SurfaceType::Satin:         return "Satin";
//     default: return "Unknown";
//     }
// }

// // inline SurfaceType fromString(const QString& s) {
// //     QString t = s.trimmed().toLower();
// //     if (t == "smooth") return SurfaceType::Smooth;
// //     if (t == "fine structure") return SurfaceType::FineStructure;
// //     if (t == "coarse structure") return SurfaceType::CoarseStructure;
// //     if (t == "matt") return SurfaceType::Matt;
// //     if (t == "glossy") return SurfaceType::Glossy;
// //     if (t == "satin") return SurfaceType::Satin;
// //     return SurfaceType::Smooth; // default
// // }


// inline QString toCode(SurfaceType s) {
//     switch (s) {
//     case SurfaceType::Smooth:        return "SM";
//     case SurfaceType::FineStructure: return "FS";
//     case SurfaceType::CoarseStructure:return "CS";
//     case SurfaceType::Matt:          return "MT";
//     case SurfaceType::Glossy:        return "GL";
//     case SurfaceType::Satin:         return "ST";
//     default: return "Unknown";
//     }
// }

// inline SurfaceType fromCode(const QString& code) {
//     QString c = code.trimmed().toUpper();
//     if (c == "SM") return SurfaceType::Smooth;
//     if (c == "FS") return SurfaceType::FineStructure;
//     if (c == "CS") return SurfaceType::CoarseStructure;
//     if (c == "MT") return SurfaceType::Matt;
//     if (c == "GL") return SurfaceType::Glossy;
//     if (c == "ST") return SurfaceType::Satin;
//     return SurfaceType::Unknown;
// }

// inline const QMap<QString, QString>& normalizeMap() {
//     static const QMap<QString, QString> table = {
//         {"FSTR", "FS"},
//         {"FST",  "FS"},
//         {"FSL",  "FS"},
//         {"FSLR", "FS"},
//         {"FSLB", "FS"},
//         {"FSLW", "FS"},

//         {"SM",     "SM"},
//         {"SMOOTH", "SM"},

//         {"CS",     "CS"},
//         {"COARSE", "CS"},

//         {"MT",     "MT"},
//         {"MAT",    "MT"},
//         {"MATT",   "MT"},

//         {"GL",      "GL"},
//         {"GLOSS",   "GL"},
//         {"GLOSSY",  "GL"},

//         {"ST",     "ST"},
//         {"SATIN",  "ST"}
//     };
//     return table;
// }

// inline const QStringList& surfaceAliases()
// {
//     static const QStringList aliases = []
//     {
//         QStringList l =
//             normalizeMap().keys();

//         std::sort(
//             l.begin(),
//             l.end(),
//             [](const QString& a,
//                const QString& b)
//             {
//                 return a.length() > b.length();
//             });

//         return l;
//     }();

//     return aliases;
// }

// inline QString normalizeRaw(const QString& raw) {
//     QString key = raw.trimmed().toUpper();
//     if (normalizeMap().contains(key))
//         return normalizeMap().value(key);
//     return key;
// }

// inline bool isSurfaceCode(const QString& raw) {
//     QString key = raw.trimmed().toUpper();
//     return normalizeMap().contains(key);
// }

// inline SurfaceType fromRawCode(const QString& raw) {
//     QString normalized = normalizeRaw(raw);   // FS, SM, CS, MT, GL, ST
//     return fromCode(normalized);
// }


struct ColorSurfaceParseResult
{
    QString rawColorText;
    NamedColor color;
    SurfaceSpecification surface;
};


inline ColorSurfaceParseResult
extractSurface(
    const QString& raw)
{
    QString text =
        raw.trimmed();

    if(text.isEmpty())
    {
        return {
            "",
            {},
            {}
        };
    }

    SurfaceSpecification surface;

    QString remaining =
        text;

    bool changed;

    do
    {
        changed = false;

        QString upper =
            remaining.toUpper();

        for(const Alias& alias :
             AliasRegistry::instance().sortedAliases(AliasType::SurfaceGloss))
        {
            const QString token =
                alias.alias.toUpper();

            if(!upper.endsWith(token))
                continue;

            surface.gloss =
                SurfaceGlossUtils::fromCode(
                    alias.value);

            remaining =
                remaining.left(
                    remaining.length() -
                    token.length());

            remaining =
                remaining.trimmed();

            changed = true;
            break;
        }
    }
    while(changed);

    do
    {
        changed = false;

        QString upper =
            remaining.toUpper();

        for(const Alias& alias :
             AliasRegistry::instance().sortedAliases(AliasType::SurfaceTexture))
        {
            const QString token =
                alias.alias.toUpper();

            if(!upper.endsWith(token))
                continue;

            surface.texture =
                SurfaceTextureUtils::fromCode(
                    alias.value);

            remaining =
                remaining.left(
                    remaining.length() -
                    token.length());

            remaining =
                remaining.trimmed();

            changed = true;
            break;
        }
    }
    while(changed);

    QString colorName;
    const Alias* a = AliasRegistry::instance().findColorAlias(remaining);

    if(a){
        colorName = a->value;
    } else{
        colorName = remaining;
    }

    NamedColor color = NamedColor::fromUserInput(colorName);

    return {
        remaining,
        color,
        surface
    };
}
// inline std::pair<QString, SurfaceType> extractSurface(const QString& raw) {
//     QStringList parts = raw.trimmed().split(' ', Qt::SkipEmptyParts);
//     if (parts.isEmpty())
//         return {"", SurfaceType::Unknown};

//     QString last = parts.last().trimmed().toUpper();

//     if (isSurfaceCode(last)) {
//         parts.removeLast();
//         QString color = parts.join(" ");
//         SurfaceType st = fromRawCode(last);
//         return {color, st};
//     }

//     return {raw.trimmed(), SurfaceType::Unknown};
// }

inline QString toDisplayText(
    const SurfaceSpecification& surface)
{
    QStringList parts;

    switch(surface.texture)
    {
    case SurfaceTexture::Smooth:
        parts << "Smooth";
        break;

    case SurfaceTexture::FineStructure:
        parts << "Fine Structure";
        break;

    case SurfaceTexture::CoarseStructure:
        parts << "Coarse Structure";
        break;

    default:
        break;
    }

    switch(surface.gloss)
    {
    case SurfaceGloss::Matt:
        parts << "Matt";
        break;

    case SurfaceGloss::Glossy:
        parts << "Glossy";
        break;

    case SurfaceGloss::Satin:
        parts << "Satin";
        break;

    default:
        break;
    }

    if(parts.isEmpty())
    {
        return "Unknown";
    }

    return parts.join(", ");
}

}



