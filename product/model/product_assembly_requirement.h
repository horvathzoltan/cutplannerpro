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
    // A szerepkörcsoport, amelyhez tartozik.
    QUuid roleGroupId;

    // A csoport egyik konkrét elfogadott anyaga.
    // Ez lehet simple vagy bundle.
    QUuid materialId;

    // Egy példány összeállításának alkatrészigénye.
    QVector<ProductAssemblyPartRequirement> parts;

    // Hány példány állítható össze a rendelkezésre
    // álló komponensekből?
    qint64 assemblableCount = 0;
};