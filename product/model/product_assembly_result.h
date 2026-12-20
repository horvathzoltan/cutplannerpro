#pragma once

#include <QVector>
#include <QUuid>
#include <QStringList>

#include <materials/model/material_family.h>

#include "product_assembly_component.h"

enum class AssemblyStatus { Complete, Partial, Invalid };

struct ProductAssemblyRow
{
    MaterialFamily family = MaterialFamily::Unknown;

    int requiredQuantity  = 0;
    int availableQuantity = 0;

    QVector<ProductAssemblyComponent> components;

    bool satisfied = false;
};

struct ProductAssemblyResult
{
    QVector<ProductAssemblyRow> rows;

    // Az összes normalizált, elfogadott komponens.
    QVector<ProductAssemblyComponent> availableComponents;

    // Nem számított komponensek (RoleMap szerint elutasított, vagy BOM-on kívüli család).
    QVector<ProductAssemblyComponent> unassignedComponents;

    QStringList errors;    // blokkolók: ismeretlen anyag, hibás bundle, nincs BOM
    QStringList warnings;  // tájékoztató: elutasított komponens, többlet

    bool complete() const { return status() == AssemblyStatus::Complete; }

    AssemblyStatus status() const
    {
        if (!errors.isEmpty() || rows.isEmpty())
            return AssemblyStatus::Invalid;

        int satisfied = 0, touched = 0;
        for (const auto& r : rows)
        {
            if (r.satisfied)             ++satisfied;
            if (r.availableQuantity > 0) ++touched;
        }

        if (satisfied == rows.size())
            return AssemblyStatus::Complete;

        return touched > 0 ? AssemblyStatus::Partial
                           : AssemblyStatus::Invalid;
    }
};