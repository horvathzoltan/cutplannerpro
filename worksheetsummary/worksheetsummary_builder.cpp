#include "worksheetsummary_builder.h"

#include "common/filenamehelper.h"

#include <QFile>
#include <QCryptographicHash>

#include <algorithm>

#include <model/repositories/cuttingrequestrepository.h>

#include <product/service/product_assembly_service.h>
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
    QMap<QString, QVector<Cutting::Plan::Request>> orderRequests;

    for (const auto& req : requests)
    {
        const QString reference =
            req.externalReference.trimmed();

        auto orderIt =
            orders.find(reference);

        if (orderIt == orders.end())
        {
            WorkSheetOrderInfo order;
            order.externalReference = reference;
            order.ownerName = req.ownerName;
            order.dueDate = req.dueDate;
            order.productTypeId = req.productTypeId;
            order.productSubtypeId = req.productSubtypeId;
            order.requiredColor = req.requiredColor;
            order.requiredSurface = req.surface;
            order.quantity = req.quantity;
            order.fullWidth_mm = req.fullWidth_mm;
            order.fullHeight_mm = req.fullHeight_mm;
            order.calcMode = req.calcMode;
            order.attributes = req.attributes;
            orderIt = orders.insert(reference, order);
        }

        auto& order = orderIt.value();

        WorkSheetMaterialInfo matInfo;
        matInfo.materialId = req.materialId;
        matInfo.cutLengthMm = req.requiredLength;
        matInfo.quantity = req.quantity;
        order.materials.push_back(matInfo);

        ProductAssemblyComponent requestedComponent;
        requestedComponent.requestId = req.requestId;
        requestedComponent.materialId = req.materialId;
        requestedComponent.quantity = req.quantity;
        requestedComponent.requiredLengthMm = req.requiredLength;
        order.assembly.requestedComponents.push_back(requestedComponent);

        orderRequests[reference].push_back(req);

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
        const auto& groupedRequests =
            orderRequests[it.key()];

        const bool quantityConsistent =
            std::all_of(
                groupedRequests.cbegin(),
                groupedRequests.cend(),
                [&order](const Cutting::Plan::Request& req)
                {
                    return req.quantity == order.quantity;
                });
        if (!quantityConsistent)
        {
            order.assembly.errors
                << "A tételszámhoz tartozó requestek darabszáma eltér; "
                   "az order mennyisége nem állapítható meg egyértelműen.";
            continue;
        }

        QVector<QUuid> materialIds;
        materialIds.reserve(groupedRequests.size());

        QUuid explicitTypeId;
        QUuid explicitSubtypeId;
        bool conflictingVariant = false;

        for (const auto& req : groupedRequests)
        {
            materialIds.push_back(req.materialId);

            if (!req.productTypeId.isNull())
            {
                if (!explicitTypeId.isNull() &&
                    explicitTypeId != req.productTypeId)
                {
                    conflictingVariant = true;
                }
                explicitTypeId = req.productTypeId;
            }

            if (!req.productSubtypeId.isNull())
            {
                if (!explicitSubtypeId.isNull() &&
                    explicitSubtypeId != req.productSubtypeId)
                {
                    conflictingVariant = true;
                }
                explicitSubtypeId = req.productSubtypeId;

                const auto* subtype =
                    ProductSubtypeRegistry::instance()
                        .findById(req.productSubtypeId);
                if (!subtype ||
                    (!explicitTypeId.isNull() &&
                     explicitTypeId != subtype->typeId))
                {
                    conflictingVariant = true;
                }
                else
                {
                    explicitTypeId = subtype->typeId;
                }
            }
        }

        if (conflictingVariant)
        {
            order.assembly.errors
                << "A tételszámhoz tartozó requestek terméktípusa vagy altípusa eltér.";
            continue;
        }

        QUuid effectiveTypeId = explicitTypeId;
        QUuid effectiveSubtypeId = explicitSubtypeId;

        if (effectiveTypeId.isNull() || effectiveSubtypeId.isNull())
        {
            const auto inferred =
                ProductVariantInferenceService::infer(materialIds);

            order.inferredResolution = inferred.resolution;

            if (inferred.resolution == ProductVariantResolution::Exact)
            {
                if ((!effectiveTypeId.isNull() &&
                     effectiveTypeId != inferred.productTypeId) ||
                    (!effectiveSubtypeId.isNull() &&
                     effectiveSubtypeId != inferred.productSubtypeId))
                {
                    order.assembly.errors
                        << "Az explicit és az inferált termékváltozat eltér.";
                    continue;
                }

                effectiveTypeId = inferred.productTypeId;
                effectiveSubtypeId = inferred.productSubtypeId;
            }
            else if (inferred.resolution == ProductVariantResolution::TypeOnly)
            {
                if (!effectiveTypeId.isNull() &&
                    effectiveTypeId != inferred.productTypeId)
                {
                    order.assembly.errors
                        << "Az explicit és az inferált terméktípus eltér.";
                    continue;
                }

                effectiveTypeId = inferred.productTypeId;
            }

            if (verbose)
            {
                if (inferred.resolution == ProductVariantResolution::Exact)
                {
                    const auto* type =
                        ProductTypeRegistry::instance()
                            .findById(inferred.productTypeId);
                    const auto* subtype =
                        ProductSubtypeRegistry::instance()
                            .findById(inferred.productSubtypeId);

                    zInfo(
                        QString("Worksheet inferred EXACT: '%1' -> %2/%3 score=%4")
                            .arg(order.externalReference)
                            .arg(type ? type->name : "???")
                            .arg(subtype ? subtype->name : "???")
                            .arg(inferred.score));
                }
                else
                {
                    zInfo(
                        QString("Worksheet inference unresolved: '%1' resolution=%2")
                            .arg(order.externalReference)
                            .arg(static_cast<int>(inferred.resolution)));
                }
            }
        }
        else
        {
            order.inferredResolution =
                ProductVariantResolution::Exact;
        }

        order.productTypeId = effectiveTypeId;
        order.productSubtypeId = effectiveSubtypeId;

        if (!effectiveTypeId.isNull() &&
            effectiveSubtypeId.isNull() &&
            order.inferredResolution == ProductVariantResolution::TypeOnly)
        {
            order.assembly.productVariantUnresolved = true;
            order.assembly.warnings
                << "A terméktípus ismert, de az altípus nem azonosítható.";
            continue;
        }

        if (effectiveTypeId.isNull() || effectiveSubtypeId.isNull())
        {
            switch (order.inferredResolution)
            {
            case ProductVariantResolution::NoMatch:
                order.assembly.errors
                    << "Az anyagok alapján nem azonosítható a termékváltozat.";
                break;
            case ProductVariantResolution::TypeOnly:
                break;
            case ProductVariantResolution::Ambiguous:
                order.assembly.errors
                    << "Az anyagok alapján több termékváltozat lehetséges.";
                break;
            case ProductVariantResolution::Exact:
                order.assembly.errors
                    << "Hiányzik a terméktípus vagy az altípus.";
                break;
            }
            continue;
        }

        QVector<Cutting::Plan::Request> assemblyRequests =
            groupedRequests;

        for (auto& req : assemblyRequests)
        {
            if (req.productTypeId.isNull())
                req.productTypeId = effectiveTypeId;
            if (req.productSubtypeId.isNull())
                req.productSubtypeId = effectiveSubtypeId;
        }

        order.assembly =
            ProductAssemblyService::analyze(
                effectiveTypeId,
                effectiveSubtypeId,
                assemblyRequests,
                order.quantity);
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
