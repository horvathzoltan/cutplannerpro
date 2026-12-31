#pragma once

#include <QVector>
#include <QUuid>
#include <QStringList>

#include <materials/model/material_family.h>

#include "product_assembly_component.h"

enum class AssemblyStatus { Complete, Partial, Unresolved, Invalid };

struct ProductAssemblyRow
{
    MaterialFamily family = MaterialFamily::Unknown;

    int requiredQuantity  = 0;
    int availableQuantity = 0;
    int missingQuantity = 0;

    QVector<ProductAssemblyComponent> components;

    bool satisfied = false;
};

struct ProductAssemblyResult
{
    QVector<ProductAssemblyRow> rows;

    // A worksheeten ténylegesen kért anyagok, bundle-felbontás előtt.
    QVector<ProductAssemblyComponent> requestedComponents;

    // Bundle-felbontás utáni, family szerint vizsgált komponensek.
    QVector<ProductAssemblyComponent> availableComponents;

    // Olyan komponensek, amelyek familyje nem szerepel a BOM-ban.
    QVector<ProductAssemblyComponent> nonBomComponents;

    QStringList errors;
    QStringList warnings;
    bool productVariantUnresolved = false;

    bool complete() const { return status() == AssemblyStatus::Complete; }

    AssemblyStatus status() const
    {
        if (!errors.isEmpty())
            return AssemblyStatus::Invalid;

        if (productVariantUnresolved)
            return AssemblyStatus::Unresolved;

        if (rows.isEmpty())
            return AssemblyStatus::Invalid;

        bool allSatisfied = true;
        for (const auto& r : rows)
        {
            if (!r.satisfied)
            {
                allSatisfied = false;
                break;
            }
        }

        return allSatisfied
                   ? AssemblyStatus::Complete
                   : AssemblyStatus::Partial;
    }
};