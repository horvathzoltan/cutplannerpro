#include "product_assembly_service.h"

#include <QSet>
#include <QHash>
#include <QMap>

#include <algorithm>
#include <cmath>
#include <limits>

#include <product/registry/bom_registry.h>
#include <product/registry/material_role_registry.h>

#include <materials/model/material_master.h>
#include <materials/registry/material_registry.h>

#include <material_bundles/registry/bundle_registry.h>
#include <materials/registry/material_rolegroup_registry.h>


namespace {

qint64 bomUnitsPerMaterial(
    const MaterialMaster& material,
    MaterialFamily family)
{
    if (material.family != family)
        return 0;

    if (material.kind != MaterialKind::Bundle)
        return 1;

    const auto* definition =
        BundleRegistry::instance().findByCode(
            material.bundleCode);

    if (!definition || definition->components.isEmpty())
        return 0;

    int units = 0;

    for (const auto& component : definition->components)
    {
        const auto* child =
            MaterialRegistry::instance()
                .findById(component.materialId);

        if (!child ||
            child->kind == MaterialKind::Bundle ||
            child->family != family ||
            component.count <= 0)
        {
            return 0;
        }

        if (units == 0)
            units = component.count;
        else if (units != component.count)
            return 0;
    }

    return units;
}

} // namespace



ProductAssemblyResult
ProductAssemblyService::analyze(
    const QVector<Cutting::Plan::Request>& requests)
{
    ProductAssemblyResult result;

    if (requests.isEmpty())
    {
        result.issues << "Nincsenek requestek.";
        return result;
    }

    const QUuid typeId = requests.first().productTypeId;
    const QUuid subtypeId = requests.first().productSubtypeId;

    if (typeId.isNull() || subtypeId.isNull())
    {
        result.issues << "Hiányzó terméktípus vagy altípus.";
        return result;
    }

    for (const auto& req : requests)
    {
        if (req.productTypeId != typeId ||
            req.productSubtypeId != subtypeId)
        {
            result.issues << "Eltérő terméktípus vagy altípus.";
            return result;
        }
    }

    // 1. Elvárt BOM szerkezet.

    const auto bomMap =
        BomRegistry::instance().bomMap(typeId, subtypeId);

    if (bomMap.isEmpty())
    {
        result.issues << "Nem található BOM.";
        return result;
    }

    const auto roles =
        MaterialRoleRegistry::instance()
            .findRoles(typeId, subtypeId);

    QList<MaterialFamily> families = bomMap.keys();

    std::sort(
        families.begin(),
        families.end(),
        [](MaterialFamily a, MaterialFamily b)
        {
            return static_cast<int>(a) <
                   static_cast<int>(b);
        });

    for (MaterialFamily family : families)
    {
        ProductAssemblyRow row;

        row.family = family;
        row.requiredQuantity = bomMap.value(family);

        QSet<QUuid> seenGroups;

        for (const auto& role : roles)
        {
            if (role.family != family ||
                role.groupId.isNull() ||
                seenGroups.contains(role.groupId))
            {
                continue;
            }

            seenGroups.insert(role.groupId);
            row.roleGroupIds.append(role.groupId);
        }

        result.rows.append(row);
    }

    // 2. Normalizált komponens hozzárendelése.
    // Egyelőre family alapján, role-ellenőrzés nélkül.

    auto appendComponent =
        [&](ProductAssemblyComponent component)
    {
        result.availableComponents.append(component);

        const auto* material =
            MaterialRegistry::instance()
                .findById(component.materialId);

        if (!material)
        {
            result.issues << QString(
                                 "Ismeretlen komponens: %1")
                                 .arg(component.materialId.toString());

            result.unassignedComponents.append(component);
            return;
        }

        // Bundle esetén az eredeti bundle reprezentálja
        // a gyártási szerepkört, nem annak minden
        // felbontott komponense külön-külön.

        const QUuid roleMaterialId =
            component.sourceBundleMaterialId.isNull()
                ? component.materialId
                : component.sourceBundleMaterialId;

        // Megkeressük a BOM-familyhez tartozó sort.

        for (auto& row : result.rows)
        {
            if (row.family != material->family)
                continue;

            // A familyhez rendelt szerepkörcsoportok
            // közül megkeressük az illeszkedőket.

            for (const QUuid& groupId : row.roleGroupIds)
            {
                const auto* group =
                    MaterialRoleGroupRegistry::instance()
                        .findById(groupId);

                if (!group)
                    continue;

                if (group->contains(roleMaterialId))
                {
                    component.matchingRoleGroupIds.append(
                        groupId);
                }
            }

            row.components.append(component);
            return;
        }

        // A komponens familyje nem szerepel a BOM-ban.

        result.unassignedComponents.append(component);
    };


    // 3. Requestek normalizálása.

    for (const auto& req : requests)
    {
        if (req.quantity <= 0)
        {
            result.issues << QString(
                                 "Érvénytelen request mennyiség: %1")
                                 .arg(req.requestId.toString());

            continue;
        }

        const auto* material =
            MaterialRegistry::instance()
                .findById(req.materialId);

        if (!material)
        {
            result.issues << QString(
                                 "Ismeretlen request anyag: %1")
                                 .arg(req.materialId.toString());

            continue;
        }

        // 3/a. Egyszerű anyag.

        if (material->kind != MaterialKind::Bundle)
        {
            ProductAssemblyComponent component;

            component.requestId = req.requestId;
            component.materialId = req.materialId;
            component.quantity = req.quantity;
            component.requiredLengthMm = req.requiredLength;

            appendComponent(component);
            continue;
        }

        // 3/b. Bundle definíció feloldása.

        const auto* definition =
            BundleRegistry::instance()
                .findByCode(material->bundleCode);

        if (!definition || definition->components.isEmpty())
        {
            result.issues << QString(
                                 "Hiányzó vagy üres bundle definíció: %1")
                                 .arg(material->bundleCode);

            continue;
        }

        // A bundle-t csak akkor bontjuk fel, ha minden
        // közvetlen komponense érvényes és egyszerű anyag.
        // Beágyazott bundle-t ez a verzió még nem támogat.

        bool validBundle = true;

        for (const auto& item : definition->components)
        {
            const auto* child =
                MaterialRegistry::instance()
                    .findById(item.materialId);

            if (!child ||
                child->kind == MaterialKind::Bundle ||
                item.count <= 0 ||
                req.quantity >
                    std::numeric_limits<int>::max() / item.count)
            {
                validBundle = false;
                break;
            }
        }

        if (!validBundle)
        {
            result.issues << QString(
                                 "Nem feloldható bundle: %1")
                                 .arg(material->bundleCode);

            continue;
        }

        // 3/c. Bundle komponensekre bontása.

        for (const auto& item : definition->components)
        {
            ProductAssemblyComponent component;

            component.requestId = req.requestId;
            component.materialId = item.materialId;

            component.quantity =
                req.quantity * item.count;

            component.requiredLengthMm =
                req.requiredLength;

            component.sourceBundleMaterialId =
                req.materialId;

            appendComponent(component);
        }
    }

    // A BOM-teljességet még nem vizsgáljuk.
    // A complete és satisfied értékek false-ok maradnak.


    // A mennyiségi megfelelés még nem bizonyítja,
    // hogy minden kötelező alkatrész rendelkezésre áll.
    // Ezért a végleges állapot továbbra is ismeretlen.

    // 4. Összeállítási változatok felépítése.

    QHash<QUuid, qint64> available;

    for (const auto& component : result.availableComponents)
    {
        if (component.quantity <= 0)
            continue;

        available[component.materialId] +=
            static_cast<qint64>(component.quantity);
    }

    for (auto& row : result.rows)
    {
        // Rendelkezésre álló konkrét komponensek.

        // A familyhez tartozó lehetséges role groupok.
        for (const QUuid& groupId : row.roleGroupIds)
        {
            const auto* group =
                MaterialRoleGroupRegistry::instance()
                    .findById(groupId);

            if (!group)
            {
                result.issues << QString(
                                     "Hiányzó szerepkörcsoport: %1")
                                     .arg(groupId.toString());

                continue;
            }

            QSet<QUuid> seenMaterials;

            // A csoport minden anyaga egy lehetséges
            // megvalósítási változat.
            for (const QUuid& materialId : group->members())
            {
                if (seenMaterials.contains(materialId))
                    continue;

                seenMaterials.insert(materialId);

                const auto* material =
                    MaterialRegistry::instance()
                        .findById(materialId);

                if (!material)
                {
                    result.issues << QString(
                                         "Ismeretlen role group anyag: %1")
                                         .arg(materialId.toString());

                    continue;
                }

                ProductAssemblyCandidate candidate;

                candidate.roleGroupId = groupId;
                candidate.materialId = materialId;

                QMap<QUuid, qint64> need;

                // Egyszerű anyag: egyetlen komponens.
                if (material->kind != MaterialKind::Bundle)
                {
                    need[materialId] = 1;
                }
                else
                {
                    const auto* definition =
                        BundleRegistry::instance()
                            .findByCode(material->bundleCode);

                    if (!definition || definition->components.isEmpty())
                    {
                        result.issues << QString(
                                             "Hiányzó bundle definíció: %1")
                                             .arg(material->bundleCode);

                        continue;
                    }

                    bool valid = true;

                    // A bundle közvetlen komponensei.
                    for (const auto& item : definition->components)
                    {
                        const auto* child =
                            MaterialRegistry::instance()
                                .findById(item.materialId);

                        if (!child ||
                            child->kind == MaterialKind::Bundle ||
                            item.count <= 0)
                        {
                            valid = false;
                            break;
                        }

                        need[item.materialId] += item.count;
                    }

                    if (!valid)
                    {
                        result.issues << QString(
                                             "Érvénytelen bundle: %1")
                                             .arg(material->bundleCode);

                        continue;
                    }
                }

                // Komponensszintű rendelkezésre állás.
                qint64 possible =
                    std::numeric_limits<qint64>::max();

                for (auto it = need.cbegin();
                     it != need.cend(); ++it)
                {
                    ProductAssemblyPartRequirement part;

                    part.materialId = it.key();
                    part.requiredQuantity = it.value();
                    part.availableQuantity =
                        available.value(it.key(), 0);

                    candidate.parts.append(part);

                    const qint64 count =
                        part.availableQuantity /
                        part.requiredQuantity;

                    possible = std::min(possible, count);
                }

                if (possible !=
                    std::numeric_limits<qint64>::max())
                {
                    candidate.assemblableCount = possible;
                }

                row.candidates.append(candidate);
            }
        }
    }

    // 5. BOM szerkezeti teljesség kiértékelése.
    //
    // Csak azokat a requesteket számoljuk,
    // amelyek eredeti anyaga az adott family
    // valamelyik RoleMap csoportjához tartozik.

    result.structurallyComplete = result.issues.isEmpty();

    for (auto& row : result.rows)
    {
        qint64 matchedUnits = 0;
        QSet<QUuid> countedRequests;

        for (const auto& req : requests)
        {
            if (countedRequests.contains(req.requestId))
                continue;

            if (req.quantity <= 0)
                continue;

            const auto* material =
                MaterialRegistry::instance()
                    .findById(req.materialId);

            if (!material)
                continue;

            // Az eredeti request-anyagot ellenőrizzük,
            // nem a bundle felbontott komponenseit.

            bool accepted = false;

            for (const QUuid& groupId : row.roleGroupIds)
            {
                const auto* group =
                    MaterialRoleGroupRegistry::instance()
                        .findById(groupId);

                if (group && group->contains(req.materialId))
                {
                    accepted = true;
                    break;
                }
            }

            if (!accepted)
                continue;

            const qint64 units =
                bomUnitsPerMaterial(*material, row.family);

            if (units <= 0)
            {
                result.issues << QString(
                                     "Nem meghatározható BOM-egység: %1")
                                     .arg(material->barcode);

                continue;
            }

            if (units >
                std::numeric_limits<qint64>::max() /
                    req.quantity)
            {
                result.issues << QString(
                                     "BOM-mennyiségi túlcsordulás: %1")
                                     .arg(material->barcode);

                continue;
            }

            const qint64 contribution =
                units * req.quantity;

            if (matchedUnits >
                std::numeric_limits<qint64>::max() -
                    contribution)
            {
                result.issues << QString(
                                     "BOM-mennyiségi túlcsordulás: %1")
                                     .arg(material->barcode);

                continue;
            }

            matchedUnits += contribution;
            countedRequests.insert(req.requestId);
        }

        // A BOM jelenleg double mennyiséget tárol.
        // A darabszámos kiértékelést csak egész,
        // nemnegatív mennyiségnél alkalmazzuk.

        const double required = row.requiredQuantity;

        const bool validQuantity =
            std::isfinite(required) &&
            required > 0.0 &&
            required <=
                static_cast<double>(
                    std::numeric_limits<qint64>::max() / 2) &&
            std::floor(required) == required;

        if (!validQuantity)
        {
            result.issues << QString(
                "Nem támogatott BOM-mennyiség.");

            row.satisfied = false;
        }
        else
        {
            const qint64 requiredUnits =
                static_cast<qint64>(required);

            row.satisfied =
                matchedUnits >= requiredUnits;
        }

        if (!row.satisfied)
            result.structurallyComplete = false;
    }

    if (!result.issues.isEmpty())
        result.structurallyComplete = false;

    // A végleges összeállíthatóságot még nem állapítjuk meg.
    result.complete = false;
    // A candidate-ek összeállíthatósága már ismert.
    // A BOM-mennyiséggel történő végleges
    // megfeleltetést még nem végezzük el.
    return result;
}