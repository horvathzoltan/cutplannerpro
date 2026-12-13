#pragma once

#include "common/logger.h"
#include <QString>
#include <QUuid>

#include <product/registry/product_subtype_registry.h>
#include <product/registry/product_type_registry.h>

#include <QMap>

namespace SubtypeUtils {

//inline QString toProductVariantDisplayText(const QUuid& typeId, const QUuid& subtypeId)
//{
//    const bool typeMissing    = typeId.isNull();
//    const bool subtypeMissing = subtypeId.isNull();

//    const auto* type    = typeMissing    ? nullptr : ProductTypeRegistry::instance().findById(typeId);
//    const auto* subtype = subtypeMissing ? nullptr : ProductSubtypeRegistry::instance().findById(subtypeId);

//    // 🔹 Mindkettő hiányzik → régi CSV, nincs típus
//    if (!type && !subtype)
//        return "(ismeretlen/ismeretlen)";

//    // 🔹 Van típus, nincs altípus
//    if (type && !subtype)
//        return type->name + "/ismeretlen";

//    // 🔹 Nincs típus, van altípus
//    if (!type && subtype)
//        return "ismeretlen/" + subtype->name;

//    // 🔹 Mindkettő létezik
//    return type->name + "/" + subtype->name;
//}

// inline QString toProductVariantDisplayText(const QUuid& typeId, const QUuid& subtypeId)
// {
//     //const bool typeMissing    = typeId.isNull();
//     const bool subtypeMissing = subtypeId.isNull();

//     //const auto* type    = typeMissing    ? nullptr : ProductTypeRegistry::instance().findById(typeId);
//     const auto* subtype = subtypeMissing ? nullptr : ProductSubtypeRegistry::instance().findById(subtypeId);

//     // 🔹 Mindkettő hiányzik → régi CSV, nincs típus
//     //if (!type && !subtype)
//     //    return "(ismeretlen/ismeretlen)";

//     // 🔹 Van típus, nincs altípus
//     if (!subtype)
//         return "ismeretlen tip.";

//     // 🔹 Nincs típus, van altípus
//     //if (subtype)
//         return subtype->name;

//     // 🔹 Mindkettő létezik
//     //return type->name + "/" + subtype->name;
// }

inline QString toProductVariantDisplayText(const QUuid& typeId,
                                           const QUuid& subtypeId,
                                           const QMap<QString, QString>& attributes)
{
    QStringList parts;

    // --- TYPE ---
    if (!typeId.isNull()) {
        auto* type = ProductTypeRegistry::instance().findById(typeId);
        if (type)
            parts << type->name;
    }

    // --- SUBTYPE ---
    if (!subtypeId.isNull()) {
        auto* subtype = ProductSubtypeRegistry::instance().findById(subtypeId);
        if (subtype)
            parts << subtype->name;
    }

    // --- ATTRIBUTES ---

    if(!attributes.isEmpty()){
        QString a;
        for (auto it = attributes.begin(); it != attributes.end(); ++it) {
            if(!a.isEmpty()) a+=", ";
            //a += QString("%1=%2").arg(it.key()).arg(it.value());
            a += QString("%1").arg(it.value());
        }
        parts<<a;
    }

    if (parts.isEmpty())
        return "ismeretlen";

    return parts.join(", ");
}

} // namespace SubtypeUtils
