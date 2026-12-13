#pragma once

#include <QUuid>
#include <QVector>
#include <QString>

struct ProductVariantInferenceResult
{
    QUuid productTypeId;
    QUuid productSubtypeId;

    int score = 0;

    bool success = false;

    bool typeResolved = false;
    bool subtypeResolved = false;

    QString explanation;
};

class ProductVariantInferenceService
{
public:
    static constexpr bool verbose = true;

    static ProductVariantInferenceResult infer(
        const QVector<QUuid>& materialIds);
};