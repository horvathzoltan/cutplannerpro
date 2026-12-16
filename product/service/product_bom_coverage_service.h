#pragma once

#include <QStringList>
#include <QUuid>
#include <QVector>

enum class ProductBomCoverageState
{
    Unknown,
    Full,
    Partial,
    MaterialList
};

struct ProductBomCoverageResult
{
    ProductBomCoverageState state =
        ProductBomCoverageState::Unknown;

    QStringList presentFamilies;
    QStringList missingFamilies;

    // Ha nincs ismert subtype, akkor ezt
    // jelenítjük meg coverage helyett.
    QStringList materialFamilies;
};

class ProductBomCoverageService
{
public:

    static ProductBomCoverageResult analyze(
        const QUuid& productTypeId,
        const QUuid& productSubtypeId,
        const QVector<QUuid>& materialIds);
};