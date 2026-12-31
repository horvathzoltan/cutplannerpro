#pragma once

#include "calculation/sizecalcmode.h"
#include "common/surface/surfacetype.h"
#include "product/service/product_variant_inference_service.h"
#include "product/model/product_assembly_result.h"
#include "product/utils/subtype_utils.h"
#include "worksheetmaterialinfo.h"
#include <QDate>
#include <QString>
#include <QUuid>
#include <common/color/namedcolor.h>
#include "meta/meta.h"


struct WorkSheetOrderInfo
{
    QUuid id = QUuid::createUuid();

    QString externalReference;
    QString ownerName;

    int quantity = 0;

    int fullWidth_mm = 0;
    int fullHeight_mm = 0;
    SizeCalcMode calcMode = SizeCalcMode::Unknown;

    QDate dueDate;

    QUuid productTypeId;
    QUuid productSubtypeId;

    int requestCount = 0;

    int completedCount = 0;
    int uncompletedCount = 0;
    int undefinedCount = 0;

    NamedColor requiredColor;
    SurfaceSpecification requiredSurface = {};
    QVector<WorkSheetMaterialInfo> materials;

    QMap<QString, QString> attributes;

    ProductVariantResolution
        inferredResolution =
        ProductVariantResolution::NoMatch;

    ProductAssemblyResult assembly;

    bool requiresAttention() const
    {
        return
            undefinedCount > 0 ||
            uncompletedCount > 0;
    }

    QString toSizeCalcModeString() const
    {
        const bool hasWidth = fullWidth_mm > 0;
        const bool hasHeight = fullHeight_mm > 0;

        if (!hasWidth && !hasHeight)
            return "Nincs méret";

        if (hasWidth && !hasHeight)
            return QString("w=%1").arg(fullWidth_mm);

        if (!hasWidth && hasHeight)
            return QString("h=%1").arg(fullHeight_mm);

        return SizeCalcModeUtils::toString(calcMode, fullWidth_mm, fullHeight_mm);
    }

    QString toProductVariantDisplayText() const
    {
        return SubtypeUtils::toProductVariantDisplayText(productTypeId,productSubtypeId,attributes);
    }

private:
    static MetaData<WorkSheetOrderInfo> _meta;
public:
    static MetaData<WorkSheetOrderInfo>& Meta();
    static void MetaInit();


};






