#include <QHBoxLayout>
#include <QLabel>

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

QString coverageIcon(
    ProductBomCoverageState state)
{
    switch (state)
    {
    case ProductBomCoverageState::Full:
        return "🟢";

    case ProductBomCoverageState::Partial:
        return "🟡";

    case ProductBomCoverageState::MaterialList:
        return "🔵";

    case ProductBomCoverageState::Unknown:
        return "⚪";
    }

    return "⚪";
}

QString coverageTooltip(
    const ProductBomCoverageResult& coverage)
{
    QStringList lines;

    switch (coverage.state)
    {
    case ProductBomCoverageState::Full:
        lines << "Teljes BOM";
        break;

    case ProductBomCoverageState::Partial:
        lines << "Részleges BOM";
        break;

    case ProductBomCoverageState::MaterialList:
        lines << "Anyaglista";
        break;

    case ProductBomCoverageState::Unknown:
        lines << "Ismeretlen";
        break;
    }

    if (!coverage.presentFamilies.isEmpty())
    {
        lines << "";
        lines << "Meglévő familyk:";

        for (const auto& family :
             coverage.presentFamilies)
        {
            lines << QString("✓ %1")
                         .arg(family);
        }
    }

    if (!coverage.missingFamilies.isEmpty())
    {
        lines << "";
        lines << "Hiányzó familyk:";

        for (const auto& family :
             coverage.missingFamilies)
        {
            lines << QString("✗ %1")
                         .arg(family);
        }
    }

    if (!coverage.materialFamilies.isEmpty())
    {
        lines << "";
        lines << "Family lista:";

        for (const auto& family :
             coverage.materialFamilies)
        {
            lines << QString("• %1")
                         .arg(family);
        }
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

    QLabel* lblCoverage =
        createLabel(
            coverageIcon(
                order.coverage.state));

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
            typeTooltipTxt += QString("%3: %1: %2 mm").arg(matName).arg(a.cutLengthMm).arg(familyName);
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

    lblCoverage->setToolTip(
        coverageTooltip(
            order.coverage));

    grid->addWidget(lblRef, row, toColumnIndex(WorkSheetOrderColumn::Ref));
    grid->addWidget(lblOwner, row, toColumnIndex(WorkSheetOrderColumn::Owner));
    grid->addWidget(lblDue, row, toColumnIndex(WorkSheetOrderColumn::Due));
    grid->addWidget(lblType, row, toColumnIndex(WorkSheetOrderColumn::TypeSubtype));
    grid->addWidget(lblCoverage, row, toColumnIndex(WorkSheetOrderColumn::BomCoverage));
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
    ui.widgets[toColumnIndex(WorkSheetOrderColumn::BomCoverage)] = lblCoverage;
    ui.widgets[toColumnIndex(WorkSheetOrderColumn::Size)] = lblSize;
    ui.widgets[toColumnIndex(WorkSheetOrderColumn::Color)] = colorVm.widget();
    ui.widgets[toColumnIndex(WorkSheetOrderColumn::Progress)] = lblProgress;

    ui.originalStyles[toColumnIndex(WorkSheetOrderColumn::Ref)] = lblRef->styleSheet();
    ui.originalStyles[toColumnIndex(WorkSheetOrderColumn::Owner)]= lblOwner->styleSheet();
    ui.originalStyles[toColumnIndex(WorkSheetOrderColumn::Due)] = lblDue->styleSheet();
    ui.originalStyles[toColumnIndex(WorkSheetOrderColumn::TypeSubtype)] = lblType->styleSheet();
    ui.originalStyles[toColumnIndex(WorkSheetOrderColumn::BomCoverage)] = lblCoverage->styleSheet();
    ui.originalStyles[toColumnIndex(WorkSheetOrderColumn::Size)] = lblSize->styleSheet();
    ui.originalStyles[toColumnIndex(WorkSheetOrderColumn::Color)] = colorVm.hasWidget()? colorVm.widget()->styleSheet() : QString();
    ui.originalStyles[toColumnIndex(WorkSheetOrderColumn::Progress)] = lblProgress->styleSheet();

    return ui;
}