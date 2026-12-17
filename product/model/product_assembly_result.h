#pragma once

#include <QVector>
#include <QUuid>
#include <QStringList>

#include <materials/model/material_family.h>

#include "product_assembly_component.h"
#include "product_assembly_requirement.h"

struct ProductAssemblyRow
{
    MaterialFamily family = MaterialFamily::Unknown;

    double requiredQuantity = 0.0;

    QVector<QUuid> roleGroupIds;

    // A family lehetséges összeállításai.
    QVector<ProductAssemblyCandidate> candidates;

    // Végleges BOM-megfelelés.
    bool satisfied = false;

    // A requestekből normalizált komponensek.
    QVector<ProductAssemblyComponent> components;
};

struct ProductAssemblyResult
{
    // A BOM szerkezeti követelményei teljesülnek.
    bool structurallyComplete = false;

    // Végleges összeállíthatóság.
    // Ezt egyelőre nem állítjuk true értékre.
    bool complete = false;

    QVector<ProductAssemblyRow> rows;

    // A requestekből normalizált összes komponens.
    QVector<ProductAssemblyComponent> availableComponents;
    QVector<ProductAssemblyComponent> unassignedComponents;

    QStringList issues;
};