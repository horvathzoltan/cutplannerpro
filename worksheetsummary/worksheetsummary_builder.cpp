#include "worksheetsummary_builder.h"

#include "common/filenamehelper.h"

#include <QFile>
#include <QCryptographicHash>

#include <model/repositories/cuttingrequestrepository.h>

#include <product/service/product_variant_inference_service.h>
#include <product/service/product_bom_coverage_service.h>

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

        order.inferredResolution =
            inferred.resolution;

        order.coverage =
            ProductBomCoverageService::analyze(
                inferred.productTypeId,
                inferred.productSubtypeId,
                materialIds);

        switch (inferred.resolution)
        {
        case ProductVariantResolution::NoMatch:

            zInfo(
                QString(
                    "Worksheet inference failed: externalReference: '%1'")
                    .arg(order.externalReference));
            break;

        case ProductVariantResolution::Exact:

            order.productTypeId =
                inferred.productTypeId;

            order.productSubtypeId =
                inferred.productSubtypeId;

            if (verbose)
            {
                auto* type =
                    ProductTypeRegistry::instance()
                        .findById(
                            inferred.productTypeId);

                auto* subtype =
                    ProductSubtypeRegistry::instance()
                        .findById(
                            inferred.productSubtypeId);

                zInfo(
                    QString(
                        "Worksheet inferred EXACT: '%1' -> %2/%3 score=%4")
                        .arg(order.externalReference)
                        .arg(type ? type->name : "???")
                        .arg(subtype ? subtype->name : "???")
                        .arg(inferred.score));
            }
            break;

        case ProductVariantResolution::TypeOnly:

            order.productTypeId =
                inferred.productTypeId;

            if (verbose)
            {
                auto* type =
                    ProductTypeRegistry::instance()
                        .findById(
                            inferred.productTypeId);

                zInfo(
                    QString(
                        "Worksheet inferred TYPE ONLY: '%1' -> %2 score=%3")
                        .arg(order.externalReference)
                        .arg(type ? type->name : "???")
                        .arg(inferred.score));
            }
            break;

        case ProductVariantResolution::Ambiguous:

            zInfo(
                QString(
                    "Worksheet inference ambiguous: '%1' score=%2")
                    .arg(order.externalReference)
                    .arg(inferred.score));

            for (const auto& c : inferred.candidates)
            {
                zInfo(
                    SubtypeUtils::toProductVariantDisplayText(
                        c.productTypeId,
                        c.productSubtypeId,
                        {}));
            }
            break;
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
