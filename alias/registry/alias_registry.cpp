#include "alias_registry.h"

AliasRegistry&
AliasRegistry::instance()
{
    static AliasRegistry reg;
    return reg;
}

void AliasRegistry::setData(
    const QVector<Alias>& data)
{
    _data = data;

    _colorAliasMap.clear();
    _surfaceAliasMap.clear();

    for (const Alias& alias : _data)
    {
        QString key =
            alias.alias
                .trimmed()
                .toUpper();

        switch (alias.type)
        {
        case AliasType::Color:
            _colorAliasMap.insert(
                key,
                &alias);
            break;

        case AliasType::Surface:
            _surfaceAliasMap.insert(
                key,
                &alias);
            break;

        default:
            break;
        }
    }

    _surfaceAliasesSorted.clear();

    for (const Alias& alias : _data)
    {
        if (alias.type ==
            AliasType::Surface)
        {
            _surfaceAliasesSorted.push_back(
                alias);
        }
    }

    std::sort(
        _surfaceAliasesSorted.begin(),
        _surfaceAliasesSorted.end(),
        [](const Alias& a,
           const Alias& b)
        {
            return a.alias.length()
            > b.alias.length();
        });
}

const QVector<Alias>&
AliasRegistry::readAll() const
{
    return _data;
}

QVector<Alias>
AliasRegistry::findByType(
    AliasType type) const
{
    QVector<Alias> result;

    for (const auto& alias : _data)
    {
        if (alias.type == type)
        {
            result.push_back(
                alias);
        }
    }

    return result;
}

const Alias*
AliasRegistry::findByAlias(
    AliasType type,
    const QString& alias) const
{
    QString key =
        alias
            .trimmed()
            .toUpper();

    switch (type)
    {
    case AliasType::Color:
        return _colorAliasMap.value(
            key,
            nullptr);

    case AliasType::Surface:
        return _surfaceAliasMap.value(
            key,
            nullptr);

    default:
        return nullptr;
    }
}


void AliasRegistry::debugDump() const
{
    zInfo("==============================================");
    zInfo("🔍 AliasRegistry dump indul");
    zInfo("==============================================");

    if (_data.isEmpty())
    {
        zWarning("⚠️ Nincs egyetlen alias sem.");
        return;
    }

    int colorCount = 0;
    int surfaceCount = 0;

    for (const auto& item : _data)
    {
        QString type =
            AliasTypeUtils::toCsv(
                item.type);

        if (item.type == AliasType::Color)
            ++colorCount;

        if (item.type == AliasType::Surface)
            ++surfaceCount;

        zInfo(
            QString(
                "🔖 [%1] %2 -> %3")
                .arg(type)
                .arg(item.alias)
                .arg(item.value));
    }

    zInfo("");
    zInfo(
        QString(
            "Color aliases  : %1")
            .arg(colorCount));

    zInfo(
        QString(
            "Surface aliases: %1")
            .arg(surfaceCount));

    zInfo(
        QString(
            "Total aliases  : %1")
            .arg(_data.size()));

    zInfo("==============================================");
    zInfo("🔚 AliasRegistry dump vége");
    zInfo("==============================================");
}