#pragma once

#include "leftover/model/leftoverstockentry.h"
#include "material_bundles/model/bundle_definition.h"
#include "material_bundles/registry/bundle_registry.h"

struct BundleSplitResult {
    LeftoverStockEntry updatedOriginal;                 // hiányos bundle
    QVector<LeftoverStockEntry> newLeftovers;           // kivett komponensekből képzett leftoverek
};

class BundleSplitEngine
{
public:
    static BundleSplitResult applySplit(
        const LeftoverStockEntry& original,
        const QVector<BundleComponentLength>& remaining,
        const QVector<BundleComponentLength>& removed);
};
