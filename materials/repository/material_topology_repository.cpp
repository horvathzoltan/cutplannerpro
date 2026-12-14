#include "materials/repository/material_topology_repository.h"
#include "materials/registry/material_topology_registry.h"
#include "materials/registry/material_rolegroup_registry.h"
#include "materials/registry/material_registry.h"
#include "material_bundles/registry/bundle_registry.h"
#include "common/logger.h"

#include <QSet>

#include <product/registry/material_role_registry.h>
#include <product/registry/product_subtype_registry.h>

#include <materials/registry/material_group_registry.h>

QMap<QUuid, QUuid> MaterialTopologyRepository::buildStorageGroups()
{
    auto& reg = MaterialTopologyRegistry::instance();
    reg.storage().clear();

    QMap<QUuid, QUuid> sourceToStorage;   // 🔥 EZ A MAP

    const auto& mats = MaterialRegistry::instance().readAll();
    const auto& roleGroups = MaterialRoleGroupRegistry::instance().readAll();

    for (const auto& rg : roleGroups)
    {
        QSet<QUuid> members;

        // 🔥 1) Gyártási csoport taganyagok → alap tagok
        for (const QUuid& matId : rg.members())
        {
            members.insert(matId);

            const auto* m = MaterialRegistry::instance().findById(matId);
            if (!m) continue;

            // 🔥 2) Ha a taganyag bundle → robbantás
            if (m->hasBundle())
            {
                auto comps = BundleRegistry::instance().componentsOf(m->bundleCode);
                for (const auto& comp : comps)
                    members.insert(comp.materialId);
            }
        }

        // 🔥 3) Bundle ANYAGOK felvétele (nem csak komponensek!)
        for (const auto& m : mats)
        {
            if (!m.hasBundle())
                continue;

            const auto* bundle = BundleRegistry::instance().findByCode(m.bundleCode);
            if (!bundle)
                continue;

            // Ha bármely bundle komponens a gyártási csoport tagja → a bundle ANYAG is tag
            for (const auto& comp : bundle->components)
            {
                if (members.contains(comp.materialId))
                {
                    members.insert(m.id);
                    break;
                }
            }
        }

        // 🔥 4) Tárolási csoport létrehozása
        QString storageBarcode = "SG-" + rg.barcode;
        QString storageName = QString("Tárolási %1").arg(rg.name);

        MaterialStorageGroup sg(
            QUuid::createUuid(),
            storageName,
            storageBarcode,
            members.values().toVector()
            );

        reg.storage().registerGroup(sg);

        // 🔥 A MAP FELTÖLTÉSE
        sourceToStorage[rg.id] = sg.id;
    }

    zInfo("StorageRoleGroupRepository: tárolási csoportok felépítve (bundleCode + bundle komponensek alapján).");

    return sourceToStorage;
}

void MaterialTopologyRepository::buildProductTopology()
{
    auto& topology =
        MaterialTopologyRegistry::instance().product();

    auto& storage =
        MaterialTopologyRegistry::instance().storage();

    auto& materialGroups =
        MaterialGroupRegistry::instance();

    topology.clear();

    for (const auto& role :
         MaterialRoleRegistry::instance().readAll())
    {
        QSet<QUuid> materials;

        //
        // 1. Kiinduló StorageGroup
        //
        const auto* storageGroup =
            storage.findById(
                role.storageGroupId);

        if (!storageGroup)
            continue;

        for (const QUuid& materialId :
             storageGroup->members)
        {
            materials.insert(materialId);
        }

        //
        // 2. Fixpontos closure
        //
        bool changed;

        do
        {
            changed = false;

            QVector<QUuid> snapshot =
                materials.values().toVector();

            for (const QUuid& materialId :
                 snapshot)
            {
                //
                // MaterialGroup → sibling anyagok
                //
                const auto* materialGroup =
                    materialGroups.findByMaterialId(
                        materialId);

                if (!materialGroup)
                    continue;

                for (const QUuid& siblingId :
                     materialGroup->members())
                {
                    if (!materials.contains(
                            siblingId))
                    {
                        materials.insert(
                            siblingId);
                        changed = true;
                    }
                }

                //
                // Ha az új anyag valamely másik
                // StorageGroup tagja, akkor annak
                // teljes tartalmát is felvesszük.
                //
                for (const auto& sg :
                     storage.readAll())
                {
                    if (!sg.members.contains(
                            materialId))
                    {
                        continue;
                    }

                    for (const QUuid& sgMat :
                         sg.members)
                    {
                        if (!materials.contains(
                                sgMat))
                        {
                            materials.insert(
                                sgMat);
                            changed = true;
                        }
                    }
                }
            }

        } while (changed);

        //
        // 3. Topology feltöltése
        //
        for (const QUuid& materialId :
             materials)
        {
            topology.addRelation(
                role.productSubtypeId,
                materialId);
        }
    }
}




void MaterialTopologyRepository::dumpMaterialToProductIndex()
{
    auto& materials =
        MaterialRegistry::instance();

    auto& topology =
        MaterialTopologyRegistry::instance().product();

    zInfo("==============================================");
    zInfo("🔍 Material -> ProductSubtype audit");
    zInfo("==============================================");

    for (const auto& material : materials.readAll())
    {
        zInfo("");
        zInfo(QString("📦 %1 [%2]")
                  .arg(material.name)
                  .arg(material.barcode));

        auto it =
            topology.materialToSubtypes.find(
                material.id);

        if (it == topology.materialToSubtypes.end()
            || it->isEmpty())
        {
            zWarning("   ⚠️ Nincs Product kapcsolat");
            continue;
        }

        QStringList subtypeNames;

        for (const QUuid& subtypeId : *it)
        {
            const auto* subtype =
                ProductSubtypeRegistry::instance()
                    .findById(subtypeId);

            if (!subtype)
                continue;

            subtypeNames << QString("   ➤ %1 (%2)")
                                .arg(subtype->name)
                                .arg(subtype->code);
        }

        subtypeNames.sort();

        for (const QString& line : subtypeNames)
            zInfo(line);
    }

    zInfo("==============================================");
    zInfo("🔚 Material -> ProductSubtype audit vége");
    zInfo("==============================================");
}


void MaterialTopologyRepository::dumpProductToMaterialIndex()
{
    auto& topology =
        MaterialTopologyRegistry::instance().product();

    zInfo("==============================================");
    zInfo("🔍 ProductSubtype -> Material audit");
    zInfo("==============================================");

    for (const auto& subtype :
         ProductSubtypeRegistry::instance().readAll())
    {
        zInfo("");
        zInfo(QString("📦 %1 (%2)")
                  .arg(subtype.name)
                  .arg(subtype.code));

        auto it =
            topology.subtypeToMaterials.find(
                subtype.id);

        if (it == topology.subtypeToMaterials.end())
        {
            zWarning("   ⚠️ Nincs hozzárendelt material");
            continue;
        }

        zInfo(QString("   Material count: %1")
                  .arg(it->size()));

        QList<QString> lines;

        for (const QUuid& materialId : *it)
        {
            const auto* material =
                MaterialRegistry::instance()
                    .findById(materialId);

            if (!material)
                continue;

            lines << QString("   ➤ %1 [%2]")
                         .arg(material->name)
                         .arg(material->barcode);
        }

        std::sort(lines.begin(), lines.end());

        for (const auto& line : lines)
            zInfo(line);
    }

    zInfo("==============================================");
    zInfo("🔚 ProductSubtype -> Material audit vége");
    zInfo("==============================================");
}

void MaterialTopologyRepository::dumpOrphanMaterials()
{
    auto& topology =
        MaterialTopologyRegistry::instance().product();

    zInfo("==============================================");
    zInfo("🔍 Árva material audit");
    zInfo("==============================================");

    int orphanCount = 0;

    for (const auto& material :
         MaterialRegistry::instance().readAll())
    {
        auto it =
            topology.materialToSubtypes.find(
                material.id);

        if (it != topology.materialToSubtypes.end()
            && !it->isEmpty())
        {
            continue;
        }

        ++orphanCount;

        zWarning(
            QString("⚠️ Árva: %1 [%2]")
                .arg(material.name)
                .arg(material.barcode));
    }

    zInfo(QString("Összes árva material: %1")
              .arg(orphanCount));

    zInfo("==============================================");
    zInfo("🔚 Árva material audit vége");
    zInfo("==============================================");
}

void MaterialTopologyRepository::dumpMaterialStorageGroups()
{
    auto& storage =
        MaterialTopologyRegistry::instance().storage();

    zInfo("==============================================");
    zInfo("🔍 Material -> StorageGroup audit");
    zInfo("==============================================");

    for (const auto& material :
         MaterialRegistry::instance().readAll())
    {
        zInfo("");
        zInfo(QString("📦 %1 [%2]")
                  .arg(material.name)
                  .arg(material.barcode));

        QStringList groups;

        for (const auto& sg :
             storage.readAll())
        {
            if (!sg.members.contains(material.id))
                continue;

            groups << QString("   ➤ %1 [%2]")
                          .arg(sg.name)
                          .arg(sg.barcode);
        }

        groups.sort();

        if (groups.isEmpty())
        {
            zWarning("   ⚠️ Nincs StorageGroup kapcsolat");
            continue;
        }

        for (const auto& line : groups)
            zInfo(line);
    }

    zInfo("==============================================");
    zInfo("🔚 Material -> StorageGroup audit vége");
    zInfo("==============================================");
}

void MaterialTopologyRepository::dumpMaterialsWithoutStorageGroup()
{
    auto& storage =
        MaterialTopologyRegistry::instance().storage();

    zInfo("==============================================");
    zInfo("🔍 StorageGroup nélküli material audit");
    zInfo("==============================================");

    int orphanCount = 0;

    for (const auto& material :
         MaterialRegistry::instance().readAll())
    {
        bool found = false;

        for (const auto& sg :
             storage.readAll())
        {
            if (sg.members.contains(material.id))
            {
                found = true;
                break;
            }
        }

        if (found)
            continue;

        ++orphanCount;

        zWarning(
            QString("⚠️ Nincs StorageGroup: %1 [%2]")
                .arg(material.name)
                .arg(material.barcode));
    }

    zInfo("");
    zInfo(QString("StorageGroup nélküli materialok: %1")
              .arg(orphanCount));

    zInfo("==============================================");
    zInfo("🔚 StorageGroup audit vége");
    zInfo("==============================================");
}