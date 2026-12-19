#pragma once

#include <QUuid>
#include <QVector>
#include <QtTypes>

struct ProductAssemblyPartRequirement
{
    QUuid materialId;

    qint64 requiredQuantity = 0;
    qint64 availableQuantity = 0;
};

struct ProductAssemblyCandidate
{
    QUuid roleGroupId;
    QUuid materialId;

    QVector<ProductAssemblyPartRequirement> parts;

    qint64 assemblableCount = 0;

    // Egy candidate hány BOM-family egységet reprezentál.
    // Csak igazolt komponensmennyiség alapján állítható be.
    qint64 bomUnits = 0;
};