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



void assignComponentsToFamilies(ProductAssemblyResult& result)
{
    for (auto& row : result.rows)
    {
        row.components.clear();
        row.availableQuantity = 0;
    }

    for (const auto& component : result.availableComponents)
    {
        const auto* material =
            MaterialRegistry::instance().findById(component.materialId);

        if (!material)
        {
            result.errors << QString("Ismeretlen komponens: %1")
            .arg(component.materialId.toString());
            result.unassignedComponents.append(component);
            continue;
        }

        bool assigned = false;

        for (auto& row : result.rows)
        {
            if (row.family != material->family)
                continue;

            row.components.append(component);
            row.availableQuantity += component.quantity;
            assigned = true;
            break;
        }

        if (!assigned)
        {
            result.warnings << QString("Nem BOM-családba tartozó anyag: %1")
                                   .arg(material->barcode);
            result.unassignedComponents.append(component);
        }
    }
}


bool buildRequirements(const QUuid& typeId,
                       const QUuid& subtypeId,
                       int productQuantity,
                       ProductAssemblyResult& result)
{
    const auto bomMap = BomRegistry::instance().bomMap(typeId, subtypeId);

    if (bomMap.isEmpty())
    {
        result.errors << "Nem található BOM.";
        return false;
    }

    QList<MaterialFamily> families = bomMap.keys();
    std::sort(families.begin(), families.end(),
              [](MaterialFamily a, MaterialFamily b)
              { return static_cast<int>(a) < static_cast<int>(b); });

    result.rows.clear();

    for (MaterialFamily family : families)
    {
        ProductAssemblyRow row;
        row.family = family;
        row.requiredQuantity =
            qRound(bomMap.value(family)) * productQuantity;
        result.rows.append(row);
    }

    return true;
}

// A termékhez aktívan elfogadott anyagok: a RoleMap aktív csoportjainak
// tagjai, plusz a bennük lévő bundle-ök komponensei.
// Üres halmaz = a RoleMap nem olvasható -> a szűrést kihagyjuk.
// A termékhez aktívan elfogadott anyagok:
// az aktív RoleGroupok tagjai + a bennük lévő bundle-ök komponensei.
QSet<QUuid> buildAcceptedMaterialIds(const QUuid& typeId,
                                     const QUuid& subtypeId,
                                     QStringList& warnings)
{
    QSet<QUuid> accepted;

    const auto roleMap =
        BomRegistry::instance().bomRoleMap(typeId, subtypeId);

    for (auto it = roleMap.cbegin(); it != roleMap.cend(); ++it)
    {
        const QString groupKey = it.key();

        const auto* group =
            MaterialRoleGroupRegistry::instance().findByBarcode(groupKey);

        if (!group)
        {
            warnings << QString("Ismeretlen RoleGroup: %1").arg(groupKey);
            continue;
        }

        for (const QUuid& materialId : group->members())
        {
            accepted.insert(materialId);

            const auto* material =
                MaterialRegistry::instance().findById(materialId);

            if (!material || material->kind != MaterialKind::Bundle)
                continue;

            const auto* definition =
                BundleRegistry::instance().findByCode(material->bundleCode);

            if (!definition)
                continue;   // a hibás bundle-t a normalizeRequests jelzi

            for (const auto& item : definition->components)
                accepted.insert(item.materialId);
        }
    }

    return accepted;
}

void filterAcceptedComponents(ProductAssemblyResult& result,
                              const QSet<QUuid>& accepted)
{
    if (accepted.isEmpty())
    {
        result.warnings << "RoleMap szűrés nem alkalmazva.";
        return;
    }

    QVector<ProductAssemblyComponent> kept;

    for (const auto& c : result.availableComponents)
    {
        if (accepted.contains(c.materialId))
        {
            kept.append(c);
            continue;
        }

        const auto* m = MaterialRegistry::instance().findById(c.materialId);
        result.warnings << QString("Nem elfogadott anyag ehhez a termékhez: %1")
                               .arg(m ? m->barcode : c.materialId.toString());
        result.unassignedComponents.append(c);
    }

    result.availableComponents = kept;
}

void evaluateRows(ProductAssemblyResult& result)
{
    for (auto& row : result.rows)
        row.satisfied = row.availableQuantity >= row.requiredQuantity;
}

} // namespace

ProductAssemblyResult ProductAssemblyService::analyze(
    const QUuid typeId, const QUuid subtypeId,
    const QVector<Cutting::Plan::Request>& requests,
    int productQuantity)
{
    ProductAssemblyResult result;

    if (requests.isEmpty())
    {
        result.errors << "Nincsenek requestek.";
        return result;
    }

    if (productQuantity <= 0)
    {
        result.errors << "Érvénytelen termékmennyiség.";
        return result;
    }

    // const QUuid typeId    = requests.first().productTypeId;
    // const QUuid subtypeId = requests.first().productSubtypeId;

    if (typeId.isNull() || subtypeId.isNull())
    {
        result.errors << "Hiányzó terméktípus vagy altípus.";
        return result;
    }

    for (const auto& req : requests)
    {
        if (req.productTypeId != typeId || req.productSubtypeId != subtypeId)
        {
            result.errors << "Eltérő terméktípus vagy altípus.";
            return result;
        }
    }

    // 1. BOM-követelmények
    if (!buildRequirements(typeId, subtypeId, productQuantity, result))
        return result;

    // 2. Requestek bontása komponensekre
    result.availableComponents = normalizeRequests(requests, result.errors);

    // 3. RoleMap szerinti szűrés komponensszinten
    filterAcceptedComponents(
        result,
        buildAcceptedMaterialIds(typeId, subtypeId, result.warnings));

    // 4. Családonkénti összegzés
    assignComponentsToFamilies(result);

    // 5. Teljesülés
    evaluateRows(result);

    // az analyze() végén, csak ideiglenesen:
    QStringList dummy;
    for (const QUuid& id : buildAcceptedMaterialIds(typeId, subtypeId, dummy))
        if (const auto* m = MaterialRegistry::instance().findById(id))
            zInfo(m->barcode);
    return result;
}

