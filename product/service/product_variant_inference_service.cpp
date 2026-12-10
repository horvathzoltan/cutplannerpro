#include "product_variant_inference_service.h"

#include <QHash>
#include <QSet>

#include "common/logger.h"
#include "materials/registry/material_rolegroup_registry.h"
#include "product/registry/material_role_registry.h"

#include <product/registry/product_subtype_registry.h>
#include <product/registry/product_type_registry.h>

#include <materials/registry/material_registry.h>
#include "material_bundles/registry/bundle_registry.h"

#include <materials/registry/material_group_registry.h>


bool ProductVariantInferenceService::verbose = false;

namespace
{

struct ProductVariantKey
{
    QUuid productTypeId;
    QUuid productSubtypeId;

    bool operator==(const ProductVariantKey& other) const
    {
        return productTypeId == other.productTypeId
               && productSubtypeId == other.productSubtypeId;
    }
};

inline size_t qHash(
    const ProductVariantKey& key,
    size_t seed)
{
    return
        qHash(key.productTypeId, seed)
        ^
        qHash(key.productSubtypeId, seed);
}

}

static QSet<QUuid> expandBomMaterials(
    const QVector<QUuid>& bomMaterials)
{
    QSet<QUuid> result;

    for (const auto& materialId : bomMaterials)
    {
        const auto* material =
            MaterialRegistry::instance()
                .findById(materialId);

        if (!material)
        {
            continue;
        }

        result.insert(materialId);

        if (!material->hasBundle())
        {
            continue;
        }

        const auto components =
            BundleRegistry::instance()
                .componentsOf(
                    material->bundleCode);

        for (const auto& component : components)
        {
            const auto* compMat =
                MaterialRegistry::instance()
                    .findById(
                        component.materialId);

            if(ProductVariantInferenceService::verbose){
                zInfo(
                    QString(
                        "EXPAND %1 -> %2")
                        .arg(material->barcode)
                        .arg(compMat
                                 ? compMat->barcode
                                 : "NULL"));
               }

            result.insert(
                component.materialId);
        }
    }

    return result;
}

static void accumulateScores(
    const QVector<QUuid>& materialIds,
    QHash<ProductVariantKey,int>& scores)
{


    const auto types =
        ProductTypeRegistry::instance()
            .readAll();

    const auto subtypes =
        ProductSubtypeRegistry::instance()
            .readAll();

    QSet<QUuid> uniqueMaterials(
        materialIds.begin(),
        materialIds.end());

    for (const auto& type : types)
    {
        for (const auto& subtype : subtypes)
        {
            auto bomMaterials =
                MaterialRegistry::instance()
                    .generateBom(
                        type.id,
                        subtype.id);

            const auto expandedBomMaterials =
                expandBomMaterials(
                    bomMaterials);

            for (const auto& matId : bomMaterials)
            {
                auto* mat =
                    MaterialRegistry::instance()
                        .findById(matId);

                if (mat)
                {
                    if(ProductVariantInferenceService::verbose){
                        zInfo(
                            QString(
                                "BOM %1/%2 -> %3")
                                .arg(type.name)
                                .arg(subtype.name)
                                .arg(mat->barcode));
                    }
                }
            }

            ProductVariantKey key{
                type.id,
                subtype.id
            };

            int score = 0;

            for (const auto& materialId : uniqueMaterials)
            {
                const auto* mat =
                    MaterialRegistry::instance()
                        .findById(materialId);

                if(ProductVariantInferenceService::verbose){
                   zInfo(
                    QString(
                        "REQUEST -> %1 (%2)")
                        .arg(mat ? mat->barcode : "NULL")
                        .arg(materialId.toString()));
                }

                bool found =
                    expandedBomMaterials.contains(
                        materialId);

                if (found)
                {
                    const auto* mat =
                        MaterialRegistry::instance()
                            .findById(materialId);

                    if(ProductVariantInferenceService::verbose){
                    zInfo(
                        QString(
                            "MATCH -> %1")
                            .arg(mat ? mat->barcode : "NULL"));
                    }
                    ++score;
                }
            }

            if (score > 0)
            {
                scores[key] = score;
            }
        }
    }
}

ProductVariantInferenceResult
ProductVariantInferenceService::infer(
    const QVector<QUuid>& materialIds)
{


    for (auto id : materialIds)
    {
        auto* mat =
            MaterialRegistry::instance()
                .findById(id);

        auto* group =
            MaterialGroupRegistry::instance()
                .findByMaterialId(id);

        zInfo(
            QString(
                "INFER material=%1 group=%2")
                .arg(mat ? mat->barcode : "?")
                .arg(group ? group->barcode : "<none>"));
    }

    ProductVariantInferenceResult result;

    QHash<ProductVariantKey,int> scores;

    accumulateScores(
        materialIds,
        scores);


    int bestScore = 0;


    QVector<ProductVariantKey> bestCandidates;

    for (auto it = scores.begin();
         it != scores.end();
         ++it)
    {
        if (it.value() > bestScore)
        {
            bestScore = it.value();

            bestCandidates.clear();
            bestCandidates.push_back(
                it.key());
        }
        else if (it.value() == bestScore)
        {
            bestCandidates.push_back(
                it.key());
        }
    }

    if(ProductVariantInferenceService::verbose){
        zInfo(
            QString(
                "Inference candidates=%1 bestScore=%2")
                .arg(bestCandidates.size())
                .arg(bestScore));

        for (const auto& c : bestCandidates)
        {
            zInfo(
                QString(
                    "Candidate type=%1 subtype=%2")
                    .arg(c.productTypeId.toString())
                    .arg(c.productSubtypeId.toString()));
        }
    }

    if (bestCandidates.isEmpty())
    {
        return result;
    }

    QSet<QUuid> typeIds;

    for (const auto& c : bestCandidates)
    {
        typeIds.insert(
            c.productTypeId);
    }

    if (typeIds.size() > 1)
    {
        return result;
    }

    result.productTypeId =
        *typeIds.begin();

    result.typeResolved = true;

    if (bestCandidates.size() == 1)
    {
        result.productSubtypeId =
            bestCandidates.first()
                .productSubtypeId;

        result.subtypeResolved =
            true;

        result.success = true;

        result.score =
            bestScore;
    }
    else
    {
        result.success = true;

        result.subtypeResolved = false;

        result.score =
            bestScore;
    }
    return result;
}