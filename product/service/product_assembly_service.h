#pragma once

#include <QHash>
#include <QString>
#include <QVector>

#include <model/cutting/plan/request.h>
#include <product/model/product_assembly_result.h>

class ProductAssemblyService
{
public:
    using Requests = QVector<Cutting::Plan::Request>;
    using ProductQuantities = QHash<QString, int>;
    using Results = QHash<QString, ProductAssemblyResult>;

    static ProductAssemblyResult analyze(
        const QUuid typeId, const QUuid subtypeId,
        const Requests& requests,
        int productQuantity);
};