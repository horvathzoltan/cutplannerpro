#include "product_bom_coverage_service.h"

#include <QSet>

#include <materials/model/material_family.h>
#include <materials/model/material_family_utils.h>
#include <materials/model/material_master.h>
#include <materials/registry/material_registry.h>

ProductBomCoverageResult
ProductBomCoverageService::analyze(
    const QUuid& productTypeId,
    const QUuid& productSubtypeId,
    const QVector<QUuid>& materialIds)
{
    ProductBomCoverageResult result;

    QSet<QString> presentFamilies;

    for (const auto& materialId : materialIds)
    {
        const MaterialMaster* material =
            MaterialRegistry::instance()
                .findById(materialId);

        if (!material)
            continue;

        presentFamilies.insert(
            MaterialFamilyUtils::toString(
                material->family));
    }

    result.materialFamilies =
        QStringList(
            presentFamilies.begin(),
            presentFamilies.end());

    if (productSubtypeId.isNull())
    {
        result.state =
            ProductBomCoverageState::MaterialList;

        return result;
    }

    QVector<QUuid> bom =
        MaterialRegistry::instance()
            .generateBom(
                productTypeId,
                productSubtypeId);

    QSet<QString> expectedFamilies;

    for (const auto& materialId : bom)
    {
        const MaterialMaster* material =
            MaterialRegistry::instance()
                .findById(materialId);

        if (!material)
            continue;

        expectedFamilies.insert(
            MaterialFamilyUtils::toString(
                material->family));
    }

    for (const auto& family : expectedFamilies)
    {
        if (presentFamilies.contains(family))
        {
            result.presentFamilies.push_back(
                family);
        }
        else
        {
            result.missingFamilies.push_back(
                family);
        }
    }

    result.state =
        result.missingFamilies.isEmpty()
            ? ProductBomCoverageState::Full
            : ProductBomCoverageState::Partial;

    return result;
}