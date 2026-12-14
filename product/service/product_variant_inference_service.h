#pragma once

#include <QUuid>
#include <QVector>
#include <QString>

enum class ProductVariantResolution
{
    NoMatch,
    TypeOnly,
    Exact,
    Ambiguous
};

struct ProductVariantCandidate
{
    QUuid productTypeId;
    QUuid productSubtypeId;

    int score = 0;

    int matchedMaterialCount = 0;
};

struct ProductVariantInferenceResult
{
    QUuid productTypeId;
    QUuid productSubtypeId;

    int score = 0;

    bool success = false;

    bool typeResolved = false;
    bool subtypeResolved = false;

    QString explanation;

    ProductVariantResolution resolution = ProductVariantResolution::NoMatch;
    QVector<ProductVariantCandidate> candidates;
};

class ProductVariantInferenceService
{
public:
    static constexpr bool verbose = true;

    static ProductVariantInferenceResult infer(
        const QVector<QUuid>& materialIds);
};