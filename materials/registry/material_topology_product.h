#pragma once

#include <QHash>
#include <QSet>
#include <QUuid>


/* mi tartozik ugyanabba a termékvilágba

azaz:

Ez az anyag mire való?
*/

struct MaterialTopology_Product
{
    QHash<QUuid, QSet<QUuid>> subtypeToMaterials;

    QHash<QUuid, QSet<QUuid>> materialToSubtypes;

    void clear();

    void addRelation(
        const QUuid& subtypeId,
        const QUuid& materialId);

    void debugDump() const;
};