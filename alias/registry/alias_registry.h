#pragma once

#include "alias/model/alias.h"

#include <QHash>
#include <QVector>

class AliasRegistry
{
private:

    AliasRegistry() = default;

    QVector<Alias> _data;

    QHash<AliasType, QHash<QString, const Alias*>> _aliasMaps;
    QHash<AliasType, QVector<Alias>> _sortedAliases;
public:

    static AliasRegistry& instance();

    void setData( const QVector<Alias>& data);

    //const QVector<Alias>& readAll() const;

    bool isEmpty() const{ return _data.isEmpty();}

    int size() const { return _data.size();}

//    QVector<Alias> findByType( AliasType type) const;

    //const Alias* findByAlias( AliasType type, const QString& alias) const;

    //const Alias* findColorAlias( const QString& alias) const;

    //const Alias* findSurfaceAlias( const QString& alias) const;

    void debugDump() const;

    const QVector<Alias>& sortedAliases(AliasType type) const;
};