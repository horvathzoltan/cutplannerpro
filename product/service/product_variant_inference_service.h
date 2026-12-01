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

    QString explanation;
};

class ProductVariantInferenceService
{
public:

    static ProductVariantInferenceResult infer(
        const QVector<QUuid>& materialIds);
};