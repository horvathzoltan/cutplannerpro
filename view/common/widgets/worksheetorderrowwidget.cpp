#include <QHBoxLayout>
#include <QLabel>
#include <QSet>

#include "worksheetorderrowwidget.h"

#include "common/emojihelper.h"
#include "materials/view/material_cell_generator.h"
#include "view/columnindexes/worksheetorderrow_columns.h"
#include <product/registry/product_subtype_registry.h>
#include <product/registry/product_type_registry.h>
#include <view/viewmodels/tablecellviewmodel.h>

#include <materials/model/material_family_utils.h>

namespace
{


QLabel* createLabel(
    const QString& text)
{
    auto* lbl = new QLabel(text);

    QFont f = lbl->font();

    f.setPointSize(
        std::max(7,f.pointSize() - 2));

    f.setItalic(true);

    lbl->setFont(f);

    lbl->setTextInteractionFlags(
        Qt::TextSelectableByMouse);

    return lbl;
}

QString assemblyCellText(
    const WorkSheetOrderInfo& order)
{
    switch (order.assembly.status())
    {
    case AssemblyStatus::Complete:
        return "🟢";

    case AssemblyStatus::Invalid:
        return "⚪";

    case AssemblyStatus::Partial:
    {
        QSet<QUuid> requestedMaterialIds;
        for (const auto& component : order.assembly.requestedComponents)
            requestedMaterialIds.insert(component.materialId);

        if (requestedMaterialIds.size() == 1)
        {
            const auto* material =
                MaterialRegistry::instance()
                    .findById(*requestedMaterialIds.cbegin());
            return material
                       ? QString("🟡 %1").arg(material->toDisplay())
                       : QString("🟡 Részleges");
        }

        QSet<QString> familyNames;
        const auto addFamilies =
            [&familyNames](
                const QVector<ProductAssemblyComponent>& components)
        {
            for (const auto& component : components)
            {
                const auto* material =
                    MaterialRegistry::instance()
                        .findById(component.materialId);
                if (material &&
                    material->family != MaterialFamily::Unknown)
                {
                    familyNames.insert(
                        MaterialFamilyUtils::toString(material->family));
                }
            }
        };

        addFamilies(order.assembly.availableComponents);
        addFamilies(order.assembly.nonBomComponents);

        QStringList sortedFamilies = familyNames.values();
        sortedFamilies.sort();
        return sortedFamilies.isEmpty()
                   ? QString("🟡 Részleges")
                   : QString("🟡 %1").arg(sortedFamilies.join(", "));
    }

    case AssemblyStatus::Unresolved:
        return "🟡";
    }

    return "⚪";
}

QString assemblyComponentText(
    const ProductAssemblyComponent& component)
{
    const auto* material =
        MaterialRegistry::instance()
            .findById(component.materialId);

    const QString materialName =
        material
            ? material->toDisplay()
            : QString("Ismeretlen anyag (%1)")
                  .arg(component.materialId.toString());

    QString line =
        QString("%1 × %2")
            .arg(component.quantity)
            .arg(materialName);

    if (material)
    {
        line += QString(" — %1")
                    .arg(MaterialFamilyUtils::toString(material->family));
    }

    if (component.requiredLengthMm > 0)
    {
        line += QString(", %1 mm")
                    .arg(component.requiredLengthMm);
    }

    if (!component.sourceBundleMaterialId.isNull())
    {
        const auto* bundle =
            MaterialRegistry::instance()
                .findById(component.sourceBundleMaterialId);
        line += QString(" (bundle: %1)")
                    .arg(bundle
                             ? bundle->toDisplay()
                             : component.sourceBundleMaterialId.toString());
    }

    return line;
}

QString assemblyTooltip(
    const ProductAssemblyResult& assembly)
{
    QStringList lines;

    switch (assembly.status())
    {
    case AssemblyStatus::Complete:
        lines << "Teljes BOM";
        break;
    case AssemblyStatus::Partial:
        lines << "Részleges vágás ezen a worksheeten";
        break;
    case AssemblyStatus::Invalid:
        lines << "Érvénytelen assembly-elemzés";
        break;
    case AssemblyStatus::Unresolved:
        lines << "A termékváltozat-felismerés nem teljes";
        break;
    }

    if (!assembly.errors.isEmpty())
    {
        lines << "";
        lines << "Hibák:";
        lines << assembly.errors;
    }

    if (!assembly.rows.isEmpty())
    {
        lines << "";
        lines << "BOM family-k:";
        for (const auto& row : assembly.rows)
        {
            const QString statusIcon =
                row.satisfied ? "✅" : "❌";
            lines << QString("%1 %2: %3/%4 db%5")
                         .arg(statusIcon)
                         .arg(MaterialFamilyUtils::toString(row.family))
                         .arg(row.availableQuantity)
                         .arg(row.requiredQuantity)
                         .arg(row.missingQuantity > 0
                                  ? QString(", hiány %1")
                                        .arg(row.missingQuantity)
                                  : QString());

            for (const auto& component : row.components)
                lines << QString("  • %1")
                             .arg(assemblyComponentText(component));
        }
    }

    if (!assembly.requestedComponents.isEmpty())
    {
        lines << "";
        lines << "Kért anyagok:";
        for (const auto& component : assembly.requestedComponents)
            lines << QString("• %1")
                         .arg(assemblyComponentText(component));
    }

    if (!assembly.nonBomComponents.isEmpty())
    {
        lines << "";
        lines << "BOM-ban nem szereplő family-k:";
        for (const auto& component : assembly.nonBomComponents)
            lines << QString("• %1")
                         .arg(assemblyComponentText(component));
    }

    if (!assembly.warnings.isEmpty())
    {
        lines << "";
        lines << "Figyelmeztetések:";
        lines << assembly.warnings;
    }

    return lines.join("\n");
}


QString inferencePrefix(
    ProductVariantResolution resolution)
{
    switch (resolution)
    {
    case ProductVariantResolution::Exact:
        return "✅ ";

    case ProductVariantResolution::TypeOnly:
        return "⚠️ ";

    case ProductVariantResolution::Ambiguous:
        return "⚠️ ";

    case ProductVariantResolution::NoMatch:
        return "❌ ";
    }

    return "";
}

QString inferenceTooltip(
    ProductVariantResolution resolution)
{
    switch (resolution)
    {
    case ProductVariantResolution::Exact:
        return
            "A termék pontosan meghatározható.";

    case ProductVariantResolution::TypeOnly:
        return
            "A típus meghatározható, "
            "az altípus nem.";

    case ProductVariantResolution::Ambiguous:
        return
            "Több lehetséges termékváltozat.";

    case ProductVariantResolution::NoMatch:
        return
            "Az anyaglista alapján nem "
            "azonosítható a termék.";
    }

    return {};
}
}

OrderRowUi WorkSheetOrderRowWidget::insertRow(
    QGridLayout* grid,
    int row,
    const WorkSheetOrderInfo& order)
{
    // auto* type =
    //     ProductTypeRegistry::instance()
    //         .findById(
    //             order.productTypeId);

    // auto* subtype =
    //     ProductSubtypeRegistry::instance()
    //         .findById(
    //             order.productSubtypeId);

    // QString typeText =
    //     type
    //         ? type->name
    //         : QString();

    // QString subtypeText =
    //     subtype
    //         ? subtype->name
    //         : QString();
    QString typeTxt = inferencePrefix(order.inferredResolution)
                      +
                      order.toProductVariantDisplayText();


    QString sizeTxt = order.toSizeCalcModeString();

    QLabel* lblRef =
        createLabel(
            order.externalReference + ".");

    QLabel* lblOwner =
        createLabel(
            order.ownerName);

    QString dueDateStr = order.dueDate.isValid() ? order.dueDate.toString("yyyy.MM.dd.") : "";
    int daysLeft = QDate::currentDate().daysTo(order.dueDate);
    QString iconKey = EmojiHelper::priorityIconFor_emoji(daysLeft);

    QLabel* lblDue = createLabel( iconKey + " " + dueDateStr);

    // auto typeTxt = typeText;
    // if(!subtypeText.isEmpty()){
    //     if(!typeTxt.isEmpty()) typeTxt += " / ";
    //      typeTxt += subtypeText;
    // }

    QLabel* lblType = createLabel(typeTxt);

    QLabel* lblAssembly =
        createLabel(assemblyCellText(order));

    QLabel* lblSize = createLabel(sizeTxt);

    QLabel* lblProgress =
        createLabel(
            QString("%1/%2")
                .arg(order.completedCount)
                .arg(order.requestCount));


    //const MaterialMaster* mat = MaterialRegistry::instance().findById(order.materialId);
    const MaterialMaster* mat = nullptr;

    if (!order.materials.isEmpty())
    {
        mat =
            MaterialRegistry::instance()
                .findById(
                    order.materials.first().materialId);
    }


    TableCellViewModel colorVm;

    if (mat)
    {
        colorVm = CellGenerators::requestColorCell(
                order.requiredColor,
                order.requiredSurface,
                mat->color,
                mat->surface,
                mat->paintingMode);
    }
    else
    {
        colorVm =
            TableCellViewModel::fromText(
            "⚠️ Hiányzó anyag",
            "A materialId nem található a MaterialRegistry-ben");
    }

    QString typeTooltipTxt = "";

    if(!order.materials.isEmpty()){
        for(auto&a:order.materials){
            if(!typeTooltipTxt.isEmpty())
                typeTooltipTxt += "\n";
            const MaterialMaster* mat = MaterialRegistry::instance().findById(a.materialId);
            QString matName = mat? mat->toDisplay() : "Ismeretlen anyag";
            QString familyName = mat? MaterialFamilyUtils::toString(mat->family) : "Ismeretlen család";
            typeTooltipTxt += QString("%4 × %1: %3: %2 mm")
                                  .arg(matName)
                                  .arg(a.cutLengthMm)
                                  .arg(familyName)
                                  .arg(a.quantity);
        }
    } else{
        typeTooltipTxt = "Üres anyaglista";
    }
    lblRef->setToolTip(typeTooltipTxt);

    QString tooltip =
        inferenceTooltip(
            order.inferredResolution);

    if (!typeTooltipTxt.isEmpty())
    {
        tooltip += "\n\n";
        tooltip += typeTooltipTxt;
    }

    lblType->setToolTip(tooltip);

    lblAssembly->setToolTip(assemblyTooltip(order.assembly));

    grid->addWidget(lblRef, row, toColumnIndex(WorkSheetOrderColumn::Ref));
    grid->addWidget(lblOwner, row, toColumnIndex(WorkSheetOrderColumn::Owner));
    grid->addWidget(lblDue, row, toColumnIndex(WorkSheetOrderColumn::Due));
    grid->addWidget(lblType, row, toColumnIndex(WorkSheetOrderColumn::TypeSubtype));
    grid->addWidget(lblAssembly, row, toColumnIndex(WorkSheetOrderColumn::Assembly));
    grid->addWidget(lblSize, row, toColumnIndex(WorkSheetOrderColumn::Size));

    if (colorVm.hasWidget())
    {
        auto f = lblRef->font();
        auto styleTxt = QString("font-style: italic;font-size: %1pt;").arg(f.pointSize());
        colorVm.setStyleSheet(styleTxt);

        colorVm.apply();

        grid->addWidget(colorVm.widget(), row, toColumnIndex(WorkSheetOrderColumn::Color));
    }

    grid->addWidget(lblProgress, row, toColumnIndex(WorkSheetOrderColumn::Progress));

    OrderRowUi ui;

    ui.widgets[toColumnIndex(WorkSheetOrderColumn::Ref)]= lblRef;
    ui.widgets[toColumnIndex(WorkSheetOrderColumn::Owner)]= lblOwner;
    ui.widgets[toColumnIndex(WorkSheetOrderColumn::Due)] = lblDue;
    ui.widgets[toColumnIndex(WorkSheetOrderColumn::TypeSubtype)] = lblType;
    ui.widgets[toColumnIndex(WorkSheetOrderColumn::Assembly)] = lblAssembly;
    ui.widgets[toColumnIndex(WorkSheetOrderColumn::Size)] = lblSize;
    ui.widgets[toColumnIndex(WorkSheetOrderColumn::Color)] = colorVm.widget();
    ui.widgets[toColumnIndex(WorkSheetOrderColumn::Progress)] = lblProgress;

    ui.originalStyles[toColumnIndex(WorkSheetOrderColumn::Ref)] = lblRef->styleSheet();
    ui.originalStyles[toColumnIndex(WorkSheetOrderColumn::Owner)]= lblOwner->styleSheet();
    ui.originalStyles[toColumnIndex(WorkSheetOrderColumn::Due)] = lblDue->styleSheet();
    ui.originalStyles[toColumnIndex(WorkSheetOrderColumn::TypeSubtype)] = lblType->styleSheet();
    ui.originalStyles[toColumnIndex(WorkSheetOrderColumn::Assembly)] = lblAssembly->styleSheet();
    ui.originalStyles[toColumnIndex(WorkSheetOrderColumn::Size)] = lblSize->styleSheet();
    ui.originalStyles[toColumnIndex(WorkSheetOrderColumn::Color)] = colorVm.hasWidget()? colorVm.widget()->styleSheet() : QString();
    ui.originalStyles[toColumnIndex(WorkSheetOrderColumn::Progress)] = lblProgress->styleSheet();

    return ui;
}