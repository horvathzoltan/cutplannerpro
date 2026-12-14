#include "material_registry.h"
#include "material_topology_storagegroups.h"
#include "common/logger.h"

void MaterialTopology_StorageGroups::registerGroup(const MaterialStorageGroup& group)
{
    groups[group.id] = group;
    barcodeToGroup[group.barcode] = group.id;

    for (const QUuid& matId : group.members)
        materialToGroup[matId] = group.id;
}

QList<MaterialStorageGroup> MaterialTopology_StorageGroups::readAll() const
{
    return groups.values();
}

const MaterialStorageGroup* MaterialTopology_StorageGroups::findById(const QUuid& id) const
{
    auto it = groups.find(id);

    return it != groups.end()
               ? &it.value()
               : nullptr;
}

const MaterialStorageGroup* MaterialTopology_StorageGroups::findByMaterialId(const QUuid& matId) const
{
    auto it =
        materialToGroup.find(matId);

    if (it == materialToGroup.end())
        return nullptr;

    return findById(it.value());
}

const MaterialStorageGroup* MaterialTopology_StorageGroups::findByBarcode(const QString& bc) const
{
    auto it =
        barcodeToGroup.find(bc);

    if (it == barcodeToGroup.end())
        return nullptr;

    return findById(it.value());
}

bool MaterialTopology_StorageGroups::containsBarcode(const QString& bc) const
{
    return barcodeToGroup.contains(bc);
}



void MaterialTopology_StorageGroups::debugDump() const
{
    zInfo("==============================================");
    zInfo("🔍 StorageRoleGroupRegistry dump indul");
    zInfo("==============================================");

    if (groups.isEmpty())
    {
        zWarning("⚠️ Nincsenek tárolási anyagcsoportok.");
        return;
    }

    for (const auto& group : groups) {

        zInfo(QString("📦 Tárolási csoport: %1 (%2)")
                  .arg(group.name)
                  .arg(group.barcode));

        if (group.members.isEmpty()) {
            zWarning("   ⚠️ Nincsenek tagok.");
            continue;
        }

        zInfo("   Tagok:");
        for (const QUuid& matId : group.members) {
            const auto* mat = MaterialRegistry::instance().findById(matId);
            if (mat) {
                zInfo(QString("      ➤ %1 [%2]")
                          .arg(mat->name)
                          .arg(mat->barcode));
            } else {
                zWarning(QString("      ➤ ⚠️ Ismeretlen anyag ID: %1")
                             .arg(matId.toString()));
            }
        }

        zInfo("");
    }

    zInfo("==============================================");
    zInfo("🔚 StorageRoleGroupRegistry dump vége");
    zInfo("==============================================");
}