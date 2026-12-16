#pragma once

#include <QVector>

#include <model/cutting/plan/request.h>
#include <product/model/product_assembly_result.h>

class ProductAssemblyService
{
public:
    static ProductAssemblyResult analyze(
        const QVector<Cutting::Plan::Request>& requests);
};