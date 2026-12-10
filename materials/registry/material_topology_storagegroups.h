#pragma once

#include <QMap>
#include <QUuid>

#include "materials/model/material_storagegroup.h"


/*
mi tartozik ugyanabba a kezelési
és készletezési világba

azaz:

Ha ezt a dolgot raktárosként kezelem,
akkor milyen közeli rokonai vannak?
*/
struct MaterialTopology_StorageGroups
{
    // groupId -> StorageGroup
    QMap<QUuid, MaterialStorageGroup> groups;

    // materialId -> groupId
    QMap<QUuid, QUuid> materialToGroup;

    // barcode -> groupId
    QMap<QString, QUuid> barcodeToGroup;

    void clear(){
        groups.clear();
        materialToGroup.clear();
        barcodeToGroup.clear();
    }

    void registerGroup(const MaterialStorageGroup& group);
    QList<MaterialStorageGroup> readAll() const;
    const MaterialStorageGroup* findById(const QUuid& id) const;
    const MaterialStorageGroup* findByMaterialId(const QUuid& matId) const;
    const MaterialStorageGroup* findByBarcode(const QString& bc) const;
    bool containsBarcode(const QString& bc) const;

    void debugDump() const;

};