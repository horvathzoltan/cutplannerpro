#include "request.h"
#include <QRegularExpression>
#include <materials/registry/material_registry.h>

namespace Cutting {
namespace Plan {
QStringList Request::invalidReasons() const {
    QStringList errors;

    if (materialId.isNull())
        errors << "• Anyag ID hiányzik vagy érvénytelen.";

    if (requiredLength <= 0)
        errors << "• A vágáshossz nem lehet nulla vagy negatív.";

    if (quantity <= 0)
        errors << "• A darabszám nem lehet nulla vagy negatív.";

    if (quantity > 500)
        errors << "• A darabszám túl magas (max. 500).";

    if (ownerName.trimmed().isEmpty())
        errors << "• A megrendelő neve nem lett megadva.";

    if (externalReference.trimmed().isEmpty())
        errors << "• A külső hivatkozás nem lehet üres.";

    if (externalReference.length() > 64)
        errors << "• A külső hivatkozás túl hosszú (max. 64 karakter).";

    QRegularExpression unsafe("[\"';]+");
    if (unsafe.match(externalReference).hasMatch())
        errors << "• A külső hivatkozás veszélyes karaktert tartalmaz.";

    if (!dueDate.isValid())
        errors << "Érvénytelen határidő.";

    return errors;
}

bool Request::isValid() const {
    return invalidReasons().isEmpty();
}

QString Request::toString() const {
    QStringList parts;

    // 🧾 Külső hivatkozás
    if (!externalReference.isEmpty())
        parts << QString("Tételszám: \"%1\"").arg(externalReference);

    // 👤 Megrendelő neve
    if (!ownerName.isEmpty())
        parts << QString("Megrendelő: \"%1\"").arg(ownerName);

    // 📏 Hossz és mennyiség
    parts << QString("%1 mm × %2 db").arg(requiredLength).arg(quantity);

    // 🔗 Anyag UUID (mindig legyen benne)
    auto* mat = MaterialRegistry::instance().findById(materialId);
    if(mat){
        parts << QString("Anyag: %1").arg(mat->toReportLabel());
    }

    parts << QString("Határidő: %1").arg(dueDate.toString("yyyy.MM.dd"));

    // 💡 Végső összefűzés
    return parts.join(" | ");
}


QString Request::toString2() const {
    QStringList parts;

    // 🧾 Külső hivatkozás
    if (!externalReference.isEmpty())
        parts << QString("Tételszám: %1").arg(externalReference);

    if (quantity>1)
        parts << QString("%1 db").arg(quantity);

    // 👤 Megrendelő neve
    if (!ownerName.isEmpty())
        parts << QString("%1").arg(ownerName);

    // 📏 Hossz és mennyiség
    parts << QString("%1 × %2 mm").arg(fullWidth_mm).arg(fullHeight_mm);

    parts << QString("%1").arg(dueDate.toString("yyyy.MM.dd"));

    // 💡 Végső összefűzés
    return parts.join(", ");
}

QString Request::displayText()
{
    return QString("%1 • %2 • %3 mm")
        .arg(ownerName)
        .arg(externalReference)
        .arg(requiredLength);
}

QString Request::toSizeCalcModeString() const
{
    return SizeCalcModeUtils::toString(calcMode, fullWidth_mm, fullHeight_mm);
}

QString Request::toStringSide() const {
    QString sideTxt = "";

    if(rightCount>0){
        sideTxt = QString("J:%1")
        .arg(rightCount);
    }
    if(leftCount>0){
        if(!sideTxt.isEmpty()) sideTxt += "-";
        sideTxt += QString("B:%1")
                       .arg(leftCount);
    }

    return sideTxt;
}

} //endof namespace Plan
} //endof namespace Cutting
