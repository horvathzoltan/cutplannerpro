#include "product_variant_inference_service.h"

#include <QHash>
#include <QSet>

#include "common/logger.h"
#include "product/utils/subtype_utils.h"

#include <product/registry/product_subtype_registry.h>
#include <product/registry/product_type_registry.h>

#include <materials/registry/material_topology_registry.h>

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

static void accumulateScores(
    const QVector<QUuid>& materialIds,
    QHash<ProductVariantKey,int>& scores)
{
    const auto& topology = MaterialTopologyRegistry::instance().product();

    QSet<QUuid> uniqueMaterials(materialIds.begin(),materialIds.end());

    for (const auto& materialId : uniqueMaterials)
    {
        auto it =
            topology.materialToSubtypes.find(
                materialId);

        if (it == topology.materialToSubtypes.end())
            continue;

        for (const auto& subtypeId : *it)
        {
            const auto* subtype =
                ProductSubtypeRegistry::instance()
                    .findById(subtypeId);

            if (!subtype)
                continue;

            ProductVariantKey key{
                subtype->typeId,
                subtype->id
            };

            ++scores[key];
        }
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

    if(ProductVariantInferenceService::verbose){
        zInfo(
            QString(
                "Inference candidates=%1 bestScore=%2")
                .arg(bestCandidates.size())
                .arg(bestScore));

        for (const auto& c : bestCandidates)
        {
            QString a = SubtypeUtils::toProductVariantDisplayText(c.productTypeId,c.productSubtypeId,{});
            zInfo(QString("Candidate: %1").arg(a));
        }
    }

    for (const auto& c : bestCandidates)
    {
        const int matchCount =
            scores.value(c);

        ProductVariantCandidate candidate;

        candidate.productTypeId =
            c.productTypeId;

        candidate.productSubtypeId =
            c.productSubtypeId;

        candidate.score =
            matchCount;

        candidate.matchedMaterialCount =
            matchCount;

        result.candidates.push_back(
            candidate);
    }

    if (bestCandidates.isEmpty())
    {
        result.resolution =
            ProductVariantResolution::NoMatch;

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
        result.success = true;
        result.score = bestScore;

        result.resolution =
            ProductVariantResolution::Ambiguous;

        return result;
    }

    Q_ASSERT(!typeIds.isEmpty());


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

        result.resolution =
            ProductVariantResolution::Exact;
    }
    else
    {
        result.success = true;

        result.subtypeResolved = false;

        result.score =
            bestScore;

        result.resolution =
            ProductVariantResolution::TypeOnly;
    }
    return result;
}