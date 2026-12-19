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

    // A BOM által előírt mennyiség.
    double requiredQuantity = 0.0;

    // Az aktív RoleMap szerinti csoportok.
    QVector<QUuid> roleGroupIds;

    // Lehetséges konkrét megvalósítások.
    QVector<ProductAssemblyCandidate> candidates;

    // A familyhez rendelt normalizált komponensek.
    QVector<ProductAssemblyComponent> components;

    // Végleges family-teljesülés.
    bool satisfied = false;
};

struct ProductAssemblyResult
{
    // Szerkezeti BOM-megfelelés.
    bool structurallyComplete = false;

    // Végleges termék-összeállíthatóság.
    bool complete = false;

    // BOM-követelmények familykre bontva.
    QVector<ProductAssemblyRow> rows;

    // Az összes normalizált komponens.
    QVector<ProductAssemblyComponent> availableComponents;

    // BOM-familyhez nem rendelt komponensek.
    QVector<ProductAssemblyComponent> unassignedComponents;

    // Feloldási és kiértékelési problémák.
    QStringList issues;
};