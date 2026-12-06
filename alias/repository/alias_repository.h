#pragma once

#include "alias/model/alias.h"

#include <QVector>
#include <QString>

class AliasRepository
{
public:

    static bool loadFromFile(
        class AliasRegistry& registry,
        const QString& filePath);
};