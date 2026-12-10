#include "material_topology_product.h"
#include "common/logger.h"

#include "materials/registry/material_registry.h"

#include "product/registry/product_subtype_registry.h"
#include "product/registry/product_type_registry.h"

void MaterialTopology_Product::clear()
{
    subtypeToMaterials.clear();
    materialToSubtypes.clear();
}

void MaterialTopology_Product::addRelation(
    const QUuid& subtypeId,
    const QUuid& materialId)
{
    subtypeToMaterials[subtypeId].insert(materialId);
    materialToSubtypes[materialId].insert(subtypeId);
}

void MaterialTopology_Product::debugDump() const
{
    zInfo("==============================================");
    zInfo("🔍 ProductTopology dump indul");
    zInfo("==============================================");

    if (subtypeToMaterials.isEmpty())
    {
        zWarning("⚠️ ProductTopology üres.");
        return;
    }

    for (auto it = subtypeToMaterials.begin();
         it != subtypeToMaterials.end();
         ++it)
    {
        const QUuid& subtypeId = it.key();

        const auto* subtype =
            ProductSubtypeRegistry::instance()
                .findById(subtypeId);

        QString subtypeName =
            subtype
                ? QString("%1 (%2)")
                      .arg(subtype->name)
                      .arg(subtype->code)
                : QString("Ismeretlen subtype (%1)")
                      .arg(subtypeId.toString());

        zInfo("");
        zInfo(QString("📦 %1").arg(subtypeName));

        QList<QString> materials;

        for (const QUuid& materialId : it.value())
        {
            const auto* mat =
                MaterialRegistry::instance()
                    .findById(materialId);

            if (!mat)
                continue;

            materials << QString("   ➤ %1 [%2]")
                             .arg(mat->name)
                             .arg(mat->barcode);
        }

        std::sort(materials.begin(), materials.end());

        for (const QString& line : materials)
            zInfo(line);
    }

    zInfo("");
    zInfo("==============================================");
    zInfo("🔄 Fordított index");
    zInfo("==============================================");

    for (auto it = materialToSubtypes.begin();
         it != materialToSubtypes.end();
         ++it)
    {
        const auto* mat =
            MaterialRegistry::instance()
                .findById(it.key());

        QString materialName =
            mat
                ? QString("%1 [%2]")
                      .arg(mat->name)
                      .arg(mat->barcode)
                : QString("Ismeretlen material (%1)")
                      .arg(it.key().toString());

        zInfo("");
        zInfo(QString("📦 %1").arg(materialName));

        QStringList subtypeNames;

        for (const QUuid& subtypeId : it.value())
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
    zInfo("🔚 ProductTopology dump vége");
    zInfo("==============================================");
}