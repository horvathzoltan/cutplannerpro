#pragma once

#include <QUuid>
#include <QVector>

struct ProductAssemblyComponent
{
    QUuid requestId;

    QUuid materialId;

    int quantity = 0;
    int requiredLengthMm = 0;

    QUuid sourceBundleMaterialId;

    // Az adott termékváltozat RoleMapjében szereplő,
    // ehhez a request-anyaghoz illeszkedő csoportok.
    QVector<QUuid> matchingRoleGroupIds;
};