#include "product_assembly_service.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include <product/registry/bom_registry.h>
#include <product/registry/product_subtype_registry.h>

#include <materials/model/material_master.h>
#include <materials/model/material_family_utils.h>
#include <materials/registry/material_registry.h>
#include <materials/registry/material_topology_registry.h>

#include <material_bundles/registry/bundle_registry.h>


namespace
{

QString requestLabel(const Cutting::Plan::Request& req)
{
    const QString reference = req.externalReference.trimmed();
    return reference.isEmpty()
               ? QString("tételszám nélkül")
               : QString("tételszám %1").arg(reference);
}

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
                          "%1: érvénytelen request mennyiség (%2).")
                          .arg(requestLabel(req))
                          .arg(req.quantity);

            continue;
        }

        const auto* material =
            MaterialRegistry::instance()
                .findById(req.materialId);

        if (!material)
        {
            issues << QString(
                          "%1: ismeretlen request anyag (%2).")
                          .arg(requestLabel(req),
                                req.materialId.toString());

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
                          "%1: hiányzó vagy üres bundle definíció (%2).")
                          .arg(requestLabel(req))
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
                          "%1: nem feloldható bundle (%2).")
                          .arg(requestLabel(req))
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
        row.missingQuantity = row.requiredQuantity;
        row.satisfied = false;
    }

    for (const auto& component : result.availableComponents)
    {
        const auto* material =
            MaterialRegistry::instance().findById(component.materialId);

        if (!material)
        {
            result.errors << QString("Ismeretlen normalizált komponens: %1.")
                                 .arg(component.materialId.toString());
            continue;
        }

        if (material->family == MaterialFamily::Unknown)
        {
            result.errors << QString(
                                 "Nem állapítható meg a request anyag familyje: %1.")
                                 .arg(material->barcode);
            result.nonBomComponents.append(component);
            continue;
        }

        bool assigned = false;

        for (auto& row : result.rows)
        {
            if (row.family != material->family)
                continue;

            if (component.quantity >
                std::numeric_limits<int>::max() - row.availableQuantity)
            {
                result.errors << QString(
                                     "Túlcsordulás a %1 family elérhető "
                                     "mennyiségének összesítésekor.")
                                     .arg(MaterialFamilyUtils::toString(
                                         row.family));
                assigned = true;
                break;
            }

            row.components.append(component);
            row.availableQuantity += component.quantity;
            assigned = true;
            break;
        }

        if (!assigned)
        {
            result.nonBomComponents.append(component);
        }
    }

    for (auto& row : result.rows)
    {
        row.missingQuantity =
            qMax(0, row.requiredQuantity - row.availableQuantity);
        row.satisfied =
            row.availableQuantity >= row.requiredQuantity;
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
        const double quantityPerProduct = bomMap.value(family);
        if (family == MaterialFamily::Unknown ||
            !std::isfinite(quantityPerProduct) ||
            quantityPerProduct <= 0 ||
            std::floor(quantityPerProduct) != quantityPerProduct ||
            quantityPerProduct >
                std::numeric_limits<int>::max() / productQuantity)
        {
            result.errors << QString(
                                 "Érvénytelen BOM-mennyiség vagy family: %1.")
                                 .arg(MaterialFamilyUtils::toString(family));
            result.rows.clear();
            return false;
        }

        ProductAssemblyRow row;
        row.family = family;
        row.requiredQuantity =
            static_cast<int>(quantityPerProduct) * productQuantity;
        result.rows.append(row);
    }

    return true;
}

void validateRequestMaterials(
    const QUuid& subtypeId,
    const QVector<Cutting::Plan::Request>& requests,
    ProductAssemblyResult& result)
{
    const auto& topology =
        MaterialTopologyRegistry::instance().product();

    for (const auto& req : requests)
    {
        const auto* material =
            MaterialRegistry::instance().findById(req.materialId);
        if (!material)
            continue;

        const auto subtypes =
            topology.materialToSubtypes.value(req.materialId);
        if (!subtypes.contains(subtypeId))
        {
            result.errors << QString(
                                 "%1: a kért anyag nem tartozik ehhez a "
                                 "termékváltozathoz: %2 [%3], family: %4. "
                                 "Ellenőrizendő a BOM, az anyag familyje "
                                 "vagy a keveredett request.")
                                 .arg(requestLabel(req),
                                      material->name,
                                      material->barcode,
                                      MaterialFamilyUtils::toString(
                                          material->family));
        }
    }
}

} // namespace

ProductAssemblyResult ProductAssemblyService::analyze(
    const QUuid& typeId, const QUuid& subtypeId,
    const QVector<Cutting::Plan::Request>& requests,
    int productQuantity)
{
    ProductAssemblyResult result;

    for (const auto& req : requests)
    {
        ProductAssemblyComponent requested;
        requested.requestId = req.requestId;
        requested.materialId = req.materialId;
        requested.quantity = req.quantity;
        requested.requiredLengthMm = req.requiredLength;
        result.requestedComponents.append(requested);
    }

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

    if (typeId.isNull() || subtypeId.isNull())
    {
        result.errors << "Hiányzó terméktípus vagy altípus.";
        return result;
    }

    const auto* subtype =
        ProductSubtypeRegistry::instance().findById(subtypeId);
    if (!subtype || subtype->typeId != typeId)
    {
        result.errors << "A megadott terméktípus és altípus nem összetartozó.";
        return result;
    }

    for (const auto& req : requests)
    {
        if ((!req.productTypeId.isNull() && req.productTypeId != typeId) ||
            (!req.productSubtypeId.isNull() &&
             req.productSubtypeId != subtypeId))
        {
            result.errors << QString("%1: eltérő terméktípus vagy altípus.")
                                 .arg(requestLabel(req));
            return result;
        }
    }

    validateRequestMaterials(subtypeId, requests, result);

    // 1. Requestek bontása komponensekre.
    result.availableComponents =
        normalizeRequests(requests, result.errors);

    // 2. BOM-követelmények.
    if (!buildRequirements(typeId, subtypeId, productQuantity, result))
        return result;

    // 3. Családonkénti összegzés.
    assignComponentsToFamilies(result);

    return result;
}

