#include "materials/registry/material_registry.h"

#include "material_rolegroup_registry.h"

#include <product/registry/bom_registry.h>
#include <product/registry/material_role_registry.h>
#include <QHash>
#include <material_bundles/registry/bundle_registry.h>

#include <materials/model/material_family_utils.h>

MaterialRegistry &MaterialRegistry::instance() {
    static MaterialRegistry reg;
    return reg;
}

const MaterialMaster* MaterialRegistry::findById(const QUuid& id) const {
    for (const auto& m : _data)
        if (m.id == id)
            return &m;
    return nullptr;
}

const MaterialMaster* MaterialRegistry::findByBarcode(const QString& barcode) const {
    for (const auto& m : _data)
        if (m.barcode == barcode)
            return &m;
    return nullptr;
}

const QVector<QUuid> MaterialRegistry::findAllByFamily(MaterialFamily family) const {
    QVector<QUuid> out;
    for (const auto& m : _data)
        if (m.family == family)
            out<<m.id;
    return out;
}

bool MaterialRegistry::isBarcodeUnique(const QString& barcode) const {
    for (const auto& m : _data)
        if (m.barcode == barcode)
            return false;
    return true;
}

bool MaterialRegistry::registerData(const MaterialMaster& material) {
    if (!isBarcodeUnique(material.barcode))
        return false;
    _data.append(material);
    return true;
}

// QVector<QUuid> MaterialRegistry::generateBom(
//     QUuid typeId,
//     QUuid subtypeId) const
// {
//     QVector<QUuid> ordered;

//     // 1) BOM családok
//     QHash<MaterialFamily, double> bomFamilies =
//         BomRegistry::instance().bomMap(typeId, subtypeId);

//     // 2) Rolemap prefixek
//     QVector<MaterialRole> roles =
//         MaterialRoleRegistry::instance().findRoles(typeId, subtypeId);

//     // 3) BOM sorrend (deterministic)
//     QList<MaterialFamily> famOrder;
//     for (const auto& e : BomRegistry::instance().readAll()) {
//         if (e.productTypeId == typeId &&
//             e.productSubtypeId == subtypeId)
//         {
//             famOrder << e.family;
//         }
//     }

//     // 4) Anyagok stabil sorrendben
//     auto mats = readAll();
//     std::sort(mats.begin(), mats.end(),
//               [](const MaterialMaster& a, const MaterialMaster& b) {
//                   return a.barcode < b.barcode;
//               });

//     // 5) Családonként teljes anyaglista
//     for (MaterialFamily fam : famOrder) {

//         // prefixek gyűjtése (csillag marad!)
//         QStringList famPrefixes;
//         for (const auto& role : roles) {
//             if (role.family == fam) {
//                 famPrefixes << role.barcodePrefix.trimmed();
//             }
//         }
//         famPrefixes.sort();

//         // anyagok gyűjtése prefix + wildcard alapján
//         for (const auto& prefix : famPrefixes) {
//             for (const auto& mat : mats) {

//                 if (mat.family != fam)
//                     continue;

//                 if (!MaterialFamilyUtils::matchPrefix(mat.barcode, prefix))
//                     continue;

//                 ordered << mat.id;
//             }
//         }
//     }

//     return ordered;
// }

QVector<QUuid> MaterialRegistry::generateBom(
    QUuid typeId,
    QUuid subtypeId) const
{
    QVector<QUuid> ordered;

    // 1) BOM családok
    QHash<MaterialFamily, double> bomFamilies =
        BomRegistry::instance().bomMap(typeId, subtypeId);

    // 2) Rolemap szerepkörök (groupId-alapú)
    QVector<MaterialRole> roles =
        MaterialRoleRegistry::instance().findRoles(typeId, subtypeId);

    // 3) BOM sorrend (deterministic)
    QList<MaterialFamily> famOrder;
    for (const auto& e : BomRegistry::instance().readAll()) {
        if (e.productTypeId == typeId &&
            e.productSubtypeId == subtypeId)
        {
            famOrder << e.family;
        }
    }

    // 4) Anyagok stabil sorrendben
    auto mats = readAll();
    std::sort(mats.begin(), mats.end(),
              [](const MaterialMaster& a, const MaterialMaster& b) {
                  return a.barcode < b.barcode;
              });

    // 5) Családonként anyaglista szerepkör-csoport alapján
    for (MaterialFamily fam : famOrder)
    {
        // szerepkör-csoportok gyűjtése
        QVector<const MaterialRoleGroup*> groups;

        for (const auto& role : roles)
        {
            if (role.family != fam)
                continue;

            const auto* group =
                MaterialRoleGroupRegistry::instance().findById(role.groupId);

            if (group)
                groups.append(group);
        }

        // szerepkör-csoportok anyagai
        for (const auto* group : groups)
        {
            for (const QUuid& matId : group->members())
            {
                // csak a megfelelő család anyagai
                const MaterialMaster* mat =
                    MaterialRegistry::instance().findById(matId);

                if (!mat)
                    continue;

                if (mat->family != fam)
                    continue;

                ordered << matId;
            }
        }
    }

    return ordered;
}

// Új helper: compound ellenőrzés
bool MaterialRegistry::isCompound(const QUuid& id) const
{
    const auto* mm = findById(id);
    return mm && mm->isBundle();
}

const MaterialMaster* MaterialRegistry::findByBundleCode(const QString& bundleCode) const
{
    for (const auto& m : _data)
    {
        if (m.bundleCode == bundleCode)
            return &m;
    }
    return nullptr;
}



// void MaterialRegistry::resolveBundleIds() {
//     for (auto& m : _data) {
//         if (m.kind == MaterialKind::Compound && !m.bundleCode.isEmpty()) {
//             const auto* def = BundleRegistry::instance().findByCode(m.bundleCode);
//             if (def) {
//                 m.bundleId = def->id;
//             } else {
//                 qWarning() << "⚠️ bundleCode nem található:" << m.bundleCode;
//             }
//         }
//     }
// }
