#include "product_assembly_service.h"

#include <QSet>
#include <QHash>
#include <QMap>

#include <algorithm>
#include <limits>

#include <product/registry/bom_registry.h>
#include <product/registry/material_role_registry.h>

#include <materials/model/material_master.h>
#include <materials/registry/material_registry.h>

#include <material_bundles/registry/bundle_registry.h>
#include <materials/registry/material_rolegroup_registry.h>



namespace
{

QVector<ProductAssemblyComponent> normalizeRequests(
    const QVector<Cutting::Plan::Request>& requests,
    QStringList& issues)
{
    QVector<ProductAssemblyComponent> result;

    for (const auto& req : requests)
    {
        if (req.quantity <= 0)
        {
            issues << QString(
                          "Érvénytelen request mennyiség: %1")
                          .arg(req.requestId.toString());

            continue;
        }

        const auto* material =
            MaterialRegistry::instance()
                .findById(req.materialId);

        if (!material)
        {
            issues << QString(
                          "Ismeretlen request anyag: %1")
                          .arg(req.materialId.toString());

            continue;
        }

        // 1. Egyszerű anyag.

        if (material->kind != MaterialKind::Bundle)
        {
            ProductAssemblyComponent component;

            component.requestId = req.requestId;
            component.materialId = req.materialId;
            component.quantity = req.quantity;
            component.requiredLengthMm = req.requiredLength;

            result.append(component);
            continue;
        }

        // 2. Bundle definíció.

        const auto* definition =
            BundleRegistry::instance()
                .findByCode(material->bundleCode);

        if (!definition || definition->components.isEmpty())
        {
            issues << QString(
                          "Hiányzó vagy üres bundle definíció: %1")
                          .arg(material->bundleCode);

            continue;
        }

        // 3. Bundle validáció.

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
            issues << QString(
                          "Nem feloldható bundle: %1")
                          .arg(material->bundleCode);

            continue;
        }

        // 4. Bundle komponensek normalizálása.

        for (const auto& item : definition->components)
        {
            ProductAssemblyComponent component;

            component.requestId = req.requestId;
            component.materialId = item.materialId;
            component.quantity = req.quantity * item.count;
            component.requiredLengthMm = req.requiredLength;

            component.sourceBundleMaterialId =
                req.materialId;

            result.append(component);
        }
    }

    return result;
}

void assignComponentsToFamilies(
    ProductAssemblyResult& result)
{
    result.unassignedComponents.clear();

    for (auto& row : result.rows)
        row.components.clear();

    for (const auto& source : result.availableComponents)
    {
        ProductAssemblyComponent component = source;

        const auto* material =
            MaterialRegistry::instance()
                .findById(component.materialId);

        if (!material)
        {
            result.issues << QString(
                                 "Ismeretlen komponens: %1")
                                 .arg(component.materialId.toString());

            result.unassignedComponents.append(component);
            continue;
        }

        // Bundle esetén az eredeti bundle anyagát
        // vizsgáljuk a RoleGroup-tagsághoz.

        const QUuid roleMaterialId =
            component.sourceBundleMaterialId.isNull()
                ? component.materialId
                : component.sourceBundleMaterialId;

        bool assigned = false;

        for (auto& row : result.rows)
        {
            if (row.family != material->family)
                continue;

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
            assigned = true;
            break;
        }

        if (!assigned)
            result.unassignedComponents.append(component);
    }
}



bool buildRequirements(
    const QUuid& typeId,
    const QUuid& subtypeId,
    ProductAssemblyResult& result)
{
    // 1. BOM lekérése.

    const auto bomMap =
        BomRegistry::instance()
            .bomMap(typeId, subtypeId);

    if (bomMap.isEmpty())
    {
        result.issues << "Nem található BOM.";
        return false;
    }

    // 2. Aktív RoleMap lekérése.

    const auto roles =
        MaterialRoleRegistry::instance()
            .findRoles(typeId, subtypeId);

    // 3. Familyk determinisztikus rendezése.

    QList<MaterialFamily> families = bomMap.keys();

    std::sort(
        families.begin(),
        families.end(),
        [](MaterialFamily a, MaterialFamily b)
        {
            return static_cast<int>(a) <
                   static_cast<int>(b);
        });

    // 4. BOM-követelmények felépítése.

    result.rows.clear();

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

        // Hiányzó RoleMap-kapcsolat diagnosztikája.

        if (row.roleGroupIds.isEmpty())
        {
            result.issues << QString(
                                 "Nincs aktív RoleMap a BOM-familyhez: %1")
                                 .arg(static_cast<int>(family));
        }

        result.rows.append(row);
    }

    return true;
}

void buildCandidates(ProductAssemblyResult& result)
{
    auto& materials = MaterialRegistry::instance();
    auto& roleGroups = MaterialRoleGroupRegistry::instance();
    auto& bundles = BundleRegistry::instance();

    for (auto& row : result.rows)
    {
        row.candidates.clear();

        for (const QUuid& groupId : row.roleGroupIds)
        {
            QSet<QUuid> seenMaterials;
            const auto* group = roleGroups.findById(groupId);

            if (!group)
            {
                result.issues << QString(
                                     "Hiányzó RoleGroup: %1")
                                     .arg(groupId.toString());

                continue;
            }

            for (const QUuid& materialId : group->members())
            {
                if (seenMaterials.contains(materialId))
                    continue;

                const auto* material = materials.findById(materialId);

                if (!material)
                {
                    result.issues << QString(
                                         "Ismeretlen RoleGroup anyag: %1")
                                         .arg(materialId.toString());

                    continue;
                }

                if (material->family != row.family)
                {
                    result.issues << QString(
                                         "Eltérő family a RoleGroupban: %1")
                                         .arg(material->barcode);

                    continue;
                }

                ProductAssemblyCandidate candidate;

                candidate.roleGroupId = groupId;
                candidate.materialId = materialId;

                QMap<QUuid, qint64> requirements;

                if (material->kind != MaterialKind::Bundle)
                {
                    // Simple anyag: egy darab saját magából.
                    requirements[materialId] = 1;
                }
                else
                {
                    const auto* definition =
                        bundles.findByCode(material->bundleCode);

                    if (!definition || definition->components.isEmpty())
                    {
                        result.issues << QString(
                                             "Hiányzó bundle definíció: %1")
                                             .arg(material->bundleCode);

                        continue;
                    }

                    bool valid = true;

                    for (const auto& component : definition->components)
                    {
                        const auto* child =
                            materials.findById(component.materialId);

                        if (!child ||
                            child->kind == MaterialKind::Bundle ||
                            child->family != row.family ||
                            component.count <= 0)
                        {
                            valid = false;
                            break;
                        }

                        requirements[component.materialId] +=
                            component.count;
                    }

                    if (!valid)
                    {
                        result.issues << QString(
                                             "Érvénytelen bundle összetétel: %1")
                                             .arg(material->bundleCode);

                        continue;
                    }
                }

                for (auto it = requirements.cbegin();
                     it != requirements.cend(); ++it)
                {
                    ProductAssemblyPartRequirement part;

                    part.materialId = it.key();
                    part.requiredQuantity = it.value();

                    // A K6 számolja ki.
                    part.availableQuantity = 0;

                    candidate.parts.append(part);
                }

                // A K6 számolja ki.
                candidate.assemblableCount = 0;

                row.candidates.append(candidate);
                seenMaterials.insert(materialId);
            }
        }
    }
}

void evaluateCandidates(ProductAssemblyResult& result)
{
    // Közös, normalizált komponensmennyiségek.
    QHash<QUuid, qint64> available;

    for (const auto& component : result.availableComponents)
    {
        if (component.quantity <= 0)
            continue;

        available[component.materialId] += component.quantity;
    }

    // Candidate-ek kiértékelése familynként.
    for (auto& row : result.rows)
    {
        for (auto& candidate : row.candidates)
        {
            qint64 assemblable =
                std::numeric_limits<qint64>::max();

            if (candidate.parts.isEmpty())
            {
                candidate.assemblableCount = 0;
                continue;
            }

            for (auto& part : candidate.parts)
            {
                part.availableQuantity =
                    available.value(part.materialId, 0);

                if (part.requiredQuantity <= 0)
                {
                    assemblable = 0;
                    break;
                }

                const qint64 possible =
                    part.availableQuantity /
                    part.requiredQuantity;

                assemblable = std::min(assemblable, possible);
            }

            candidate.assemblableCount =
                assemblable ==
                        std::numeric_limits<qint64>::max()
                    ? 0
                    : assemblable;
        }
    }
}


void evaluateFamilies(ProductAssemblyResult& result)
{
    for (auto& row : result.rows)
    {
        row.satisfied = false;

        if (row.requiredQuantity <= 0)
            continue;

        for (const auto& candidate : row.candidates)
        {
            if (candidate.bomUnits <= 0)
                continue;

            if (candidate.assemblableCount <= 0)
                continue;

            const qint64 availableUnits =
                candidate.assemblableCount *
                candidate.bomUnits;

            if (availableUnits >= row.requiredQuantity)
            {
                row.satisfied = true;
                break;
            }
        }
    }
}

} // namespace

ProductAssemblyResult
ProductAssemblyService::analyze(
    const QVector<Cutting::Plan::Request>& requests)
{
    ProductAssemblyResult result;

    // A teljességet a K6-K7 számítja majd ki.
    result.structurallyComplete = false;
    result.complete = false;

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

    // 1. Elvárt BOM szerkezet felépítése.

    if (!buildRequirements(typeId, subtypeId, result))
        return result;

    // 2. Requestek normalizálása.

    result.availableComponents =
        normalizeRequests(requests, result.issues);

    // 3. Komponensek BOM-familyhez rendelése
    // és RoleGroup-egyezések meghatározása.

    assignComponentsToFamilies(result);


    // 4. Megengedett összeállítási lehetőségek.

    buildCandidates(result);

    // 5. Candidate-ek komponensmennyiségeinek kiértékelése.

    evaluateCandidates(result);


    // 6. BOM-familyk mennyiségi kiértékelése.

    evaluateFamilies(result);

    return result;
}