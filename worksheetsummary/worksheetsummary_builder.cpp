#include "worksheetsummary_builder.h"

#include "common/filenamehelper.h"

#include <QFile>
#include <QCryptographicHash>

#include <model/repositories/cuttingrequestrepository.h>

#include <product/service/product_variant_inference_service.h>

#include <product/registry/product_subtype_registry.h>
#include <product/registry/product_type_registry.h>

bool WorkSheetSummaryBuilder::verbose = false;

QByteArray
WorkSheetSummaryBuilder::calculateFileHash(
    const QString& fileName)
{
    QString filePath =
        FileNameHelper::instance()
            .getCuttingPlanFilePath(
                fileName);

    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly))
    {
        return {};
    }

    QByteArray content =
        file.readAll();

    return
        QCryptographicHash::hash(
            content,
            QCryptographicHash::Sha256);
}

QVector<WorkSheetOrderInfo>
WorkSheetSummaryBuilder::buildOrderInfos(
    const QVector<Cutting::Plan::Request>& requests)
{
    QMap<QString, WorkSheetOrderInfo> orders;

    for (const auto& req : requests)
    {
        auto& order =
            orders[req.externalReference];

        if (order.externalReference.isEmpty())
        {
            order.externalReference =req.externalReference;
            order.ownerName =req.ownerName;
            order.dueDate =req.dueDate;
            order.productTypeId =req.productTypeId;
            order.productSubtypeId =req.productSubtypeId;
            order.requiredColor =req.requiredColor;
            order.requiredSurface =req.surface;
            order.quantity =req.quantity;
            order.fullWidth_mm =req.fullWidth_mm;
            order.fullHeight_mm =req.fullHeight_mm;
            order.calcMode =req.calcMode;
        }

        WorkSheetMaterialInfo matInfo;
        matInfo.materialId = req.materialId;
        matInfo.cutLengthMm = req.requiredLength;
        order.materials.push_back(matInfo);

        ++order.requestCount;

        switch (req.state)
        {
        case Cutting::Plan::RequestState::Cut:
            ++order.completedCount;
            break;

        case Cutting::Plan::RequestState::NotCut:
            ++order.uncompletedCount;
            break;

        case Cutting::Plan::RequestState::Unknown:
            ++order.undefinedCount;
            break;
        }
    }

    for (auto it = orders.begin();
         it != orders.end();
         ++it)
    {
        auto& order = it.value();

        if (!order.productTypeId.isNull())
        {
            continue;
        }

        QVector<QUuid> materialIds;

        for (const auto& mat : order.materials)
        {
            materialIds.push_back(
                mat.materialId);
        }

        auto inferred =
            ProductVariantInferenceService::infer(materialIds);

        if (inferred.success)
        {
            order.productTypeId =
                inferred.productTypeId;

            order.productSubtypeId =
                inferred.productSubtypeId;

            auto* type =
                ProductTypeRegistry::instance()
                    .findById(
                        inferred.productTypeId);

            auto* subtype =
                ProductSubtypeRegistry::instance()
                    .findById(
                        inferred.productSubtypeId);

            QString typeName =
                type
                    ? type->name
                    : "???";

            QString subtypeName =
                subtype
                    ? subtype->name
                    : "???";

            if(verbose){
                zInfo(
                    QString(
                    "Worksheet inferred: externalReference: '%1' -> %2/%3 score=%4")
                    .arg(order.externalReference)
                    .arg(typeName)
                    .arg(subtypeName)
                    .arg(inferred.score));
            }

        }

        else
        {
            zInfo(
                QString(
                    "Worksheet inference failed: externalReference: '%1'")
                    .arg(order.externalReference));
        }


    }

    return orders.values().toVector();
}

std::optional<WorkSheetSummary>
WorkSheetSummaryBuilder::build(
    const QString& fileName)
{
    WorkSheetSummary summary;

    summary.fileName =
        fileName;

    summary.filePath =
        FileNameHelper::instance()
            .getCuttingPlanFilePath(
                fileName);

    if (!FileHelper::isExists(summary.filePath))
    {
        return std::nullopt;
    }

    summary.fileHash =
        calculateFileHash(
            fileName);

    summary.presence =
        WorkSheetPresence::Present;

    auto requests =
        CuttingRequestRepository::loadRequests(
            summary.filePath);

    summary.orders =
        buildOrderInfos(
            requests);

    return summary;
}
