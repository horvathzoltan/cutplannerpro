#pragma once

#include <QUuid>
#include <QString>

#include "aliastype.h"
#include "meta/meta.h"

struct Alias
{
    AliasType type = AliasType::Unknown;
    QString alias;
    QString value;


private:
    static MetaData<Alias> _meta;
public:
    static MetaData<Alias>& Meta();
    static void MetaInit();
};