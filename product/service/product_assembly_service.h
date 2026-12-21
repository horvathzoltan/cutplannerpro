#pragma once

#include <QVector>

#include <model/cutting/plan/request.h>
#include <product/model/product_assembly_result.h>

class ProductAssemblyService
{
public:
    using Requests = QVector<Cutting::Plan::Request>;

    static ProductAssemblyResult analyze(
        const QUuid& typeId, const QUuid& subtypeId,
        const Requests& requests,
        int productQuantity);
};