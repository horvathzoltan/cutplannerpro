#pragma once

#include "worksheetsummary/model/worksheetsummary.h"
#include <QString>
#include <QStringList>

namespace StatusHelper{
inline QString getMessage(bool b, const QString& msg){
    return (b?"✅ ":"❌ ")+msg+(b?" ok":" sikertelen");
    }
}

// 🌱 Indulási állapotot leíró struktúra
struct StartupStatus {
private:
    bool _ok = false;
    QString _errorMessage;
    QStringList _warnings;

public:
    static StartupStatus success() {
        StartupStatus s;
        s._ok = true;
        return s;
    }

    static StartupStatus failure(const QString& msg) {
        StartupStatus s;
        s._ok = false;
        s._errorMessage = msg;
        return s;
    }

    void addWarning(const QString& warning) {
        _warnings.append(warning);
    }

    void addWarnings(const QStringList& warnings) {
        _warnings.append(warnings);
    }

    bool isSuccess(){return _ok; }

    QStringList warnings() const { return _warnings; }
    QString errorMessage() const { return _errorMessage; }
};

// 🚀 Indítási logikát vezérlő osztály
class StartupManager {
public:
    StartupStatus runStartupSequence();

private:

    bool _isDump = false;
    bool _isDump_MaterialStorageGroupRegistry = false;
    bool _isDump_ProductTopology = false;

    bool _isDump_MaterialToStorage = false;
    bool _isDump_MaterialToProduct = false;
    bool _isDump_ProductToMaterial = false;
    bool _isDump_OrphanMaterials = false;
    bool _isDump_OrphanStorageMaterials = false;

    bool _isDump2 = false;
    bool _isDump3 = false;
    bool _isDump4 = false;
    bool verbose = false;

    bool hasMinimumMaterials(int minCount);

    StartupStatus initMaterialRegistry();
    //StartupStatus initMaterialGroupRegistry();
    StartupStatus initMaterialGroupRegistry2();
    StartupStatus initMaterialRoleGroupRegistry();

    StartupStatus initStockRegistry();
    StartupStatus initCuttingRequestRegistry();
    StartupStatus initReusableStockRegistry();
    StartupStatus initStorageRegistry();
    StartupStatus initCuttingMachineRegistry(); // ✂️ Vágógépek betöltése
    StartupStatus initRalColors();
    StartupStatus initProductTypeRegistry();
    StartupStatus initProductSubtypeRegistry();
    StartupStatus initBomRegistry();
    StartupStatus initMaterialRoleRegistry();
    StartupStatus initProductAttributeRegistry();
    StartupStatus initPowderConsumptionRegistry();
    StartupStatus initBundleRegistry();
    StartupStatus initProductCalcModeRegistry();
    StartupStatus initMaterialPaintGroupRegistry();
    StartupStatus initAliasRegistry();

    StartupStatus initWorkSheetSummaryRegistry();
    bool worksheetChanged(
        const QString& fileName,
        const WorkSheetSummary* summary);

    void initMetaModels();
};
