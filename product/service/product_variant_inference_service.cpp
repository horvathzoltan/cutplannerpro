#include "product_variant_inference_service.h"

#include <QHash>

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



ProductVariantInferenceResult
ProductVariantInferenceService::infer(
    const QVector<QUuid>& materialIds)
{
    ProductVariantInferenceResult result;

    QHash<ProductVariantKey,int> scores;
    //QHash<QString,int> scores;


    auto roles =
        MaterialRoleRegistry::instance()
            .readAll();

    for (const auto& materialId : materialIds)
    {
        auto* group =
            MaterialRoleGroupRegistry::instance()
                .findByMaterialId(materialId);

        if (!group)
        {
            continue;
        }

        for (const auto& role : roles)
        {
            if (role.groupId != group->id)
            {
                continue;
            }

            ProductVariantKey key{
                role.productTypeId,
                role.productSubtypeId
            };

            // QString key =
            //     inferredTypeId.toString()
            //     + "|"
            //     + inferredSubtypeId.toString();

            scores[key]++;
        }
    }

    int bestScore = 0;

    for (auto it = scores.begin();
         it != scores.end();
         ++it)
    {
        if (it.value() > bestScore)
        {
            bestScore = it.value();

            result.productTypeId =
                it.key().productTypeId;

            result.productSubtypeId =
                it.key().productSubtypeId;

            result.score =
                it.value();

            result.success = true;
        }
    }


    return result;
}