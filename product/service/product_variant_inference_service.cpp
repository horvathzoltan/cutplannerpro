#include "product_variant_inference_service.h"

#include <QHash>
#include <QSet>

#include "common/logger.h"
#include "materials/registry/material_rolegroup_registry.h"
#include "product/registry/material_role_registry.h"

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

static void accumulateScores(
    const QVector<QUuid>& materialIds,
    QHash<ProductVariantKey,int>& scores)
{
    auto roles =
        MaterialRoleRegistry::instance()
            .readAll();

    QSet<QUuid> uniqueGroupIds;

    for (const auto& materialId : materialIds)
    {
        auto* group =
            MaterialRoleGroupRegistry::instance()
                .findByMaterialId(materialId);

        if (!group)
        {
            continue;
        }

        uniqueGroupIds.insert(
            group->id);
    }

    for (const auto& groupId : uniqueGroupIds)
    {
        for (const auto& role : roles)
        {
            if (role.groupId != groupId)
            {
                continue;
            }

            ProductVariantKey key{
                role.productTypeId,
                role.productSubtypeId
            };

            scores[key]++;
        }
    }
}

ProductVariantInferenceResult
ProductVariantInferenceService::infer(
    const QVector<QUuid>& materialIds)
{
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