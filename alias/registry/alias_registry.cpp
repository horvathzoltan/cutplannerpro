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

    _aliasMaps.clear();
    _sortedAliases.clear();

    for(const Alias& alias : _data)
    {
        const QString key =
            alias.alias
                .trimmed()
                .toUpper();

        _aliasMaps[alias.type]
            .insert(
                key,
                &alias);

        _sortedAliases[alias.type]
            .push_back(
                alias);
    }

    for(auto it =
         _sortedAliases.begin();
         it != _sortedAliases.end();
         ++it)
    {
        std::sort(
            it.value().begin(),
            it.value().end(),
            [](const Alias& a,
               const Alias& b)
            {
                return
                    a.alias.length() >
                    b.alias.length();
            });
    }
}

const Alias *AliasRegistry::findColorAlias(const QString &alias) const
{
    QString key =
        alias
            .trimmed()
            .toUpper();

    return _aliasMaps[AliasType::Color].value(
        key,
        nullptr);
}

// const QVector<Alias>&
// AliasRegistry::readAll() const
// {
//     return _data;
// }

// QVector<Alias>
// AliasRegistry::findByType(
//     AliasType type) const
// {
//     QVector<Alias> result;

//     for (const auto& alias : _data)
//     {
//         if (alias.type == type)
//         {
//             result.push_back(
//                 alias);
//         }
//     }

//     return result;
// }

// const Alias* AliasRegistry::findByAlias( AliasType type, const QString& alias) const
// {
//     QString key =
//         alias
//             .trimmed()
//             .toUpper();

//     switch (type)
//     {
//     case AliasType::Color:
//         return _colorAliasMap.value(
//             key,
//             nullptr);

//     case AliasType::Surface:
//         return _surfaceAliasMap.value(
//             key,
//             nullptr);

//     default:
//         return nullptr;
//     }
// }



const QVector<Alias>& AliasRegistry::sortedAliases(AliasType type) const
{
    static const QVector<Alias> empty;

    auto it = _sortedAliases.find(type);

    if(it == _sortedAliases.end())
    {
        return empty;
    }

    return it.value();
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

    QHash<AliasType, int> counts;

    for (const Alias& item : _data)
    {
        ++counts[item.type];

        zInfo(
            QString(
                "🔖 [%1] %2 -> %3")
                .arg(
                    AliasTypeUtils::toCsv(
                        item.type))
                .arg(
                    item.alias)
                .arg(
                    item.value));
    }

    zInfo("");

    for(auto it =
         counts.begin();
         it != counts.end();
         ++it)
    {
        zInfo(
            QString(
                "%1 aliases : %2")
                .arg(
                    AliasTypeUtils::toCsv(
                        it.key()))
                .arg(
                    it.value()));
    }

    zInfo(
        QString(
            "Total aliases : %1")
            .arg(
                _data.size()));

    zInfo("==============================================");
    zInfo("🔚 AliasRegistry dump vége");
    zInfo("==============================================");
}