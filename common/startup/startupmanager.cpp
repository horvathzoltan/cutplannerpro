#include "startupmanager.h"
#include "alias/registry/alias_registry.h"
#include "materials/repository/material_repository.h"
#include "materials/registry/material_registry.h"
#include "materials/model/material_master.h"
#include "../logger.h"
#include "../../model/registries/cuttingplanrequestregistry.h"
//#include "model/stockentry.h"

#include "materials/repository/material_group_repository.h"
#include "stock/registry/stockregistry.h"
#include "../../model/repositories/cuttingrequestrepository.h"
#include "leftover/repository/leftoverstockrepository.h"
#include "stock/repository/stockrepository.h"
#include "storage/repository/storagerepository.h"

#include <QSet>

#include "../../model/repositories/cuttingmachinerepository.h"
#include "../../model/registries/cuttingmachineregistry.h"
#include "../eventlogger.h"
#include "../filenamehelper.h"

#include "../color/namedcolor.h"
#include "worksheetsummary/model/worksheetsummary.h"

#include <product/repository/bom_repository.h>
#include <product/repository/material_role_repository.h>
#include <product/repository/product_calcmode_repository.h>
#include <product/repository/product_subtype_repository.h>
#include <product/repository/product_type_repository.h>

#include <product/registry/material_role_registry.h>
#include <product/registry/product_type_registry.h>
#include <product/registry/productattributeregistry.h>

#include <paint/repository/powder_consumption_repository.h>

#include <settings/settingsmanager.h>

#include <material_bundles/repository/bundle_repository.h>

#include <materials/repository/material_paintgroup_repository.h>
#include <materials/repository/material_rolegroup_repository.h>
#include <materials/repository/material_topology_repository.h>

#include <materials/registry/material_paintgroup_registry.h>
#include <materials/registry/material_topology_registry.h>

#include <worksheetsummary/registry/worksheetsummary_registry.h>

#include <worksheetsummary/repository/worksheetsummary_repository.h>

#include <worksheetsummary/worksheetsummary_builder.h>
#include "metamodelbootstrap.h"

#include <alias/repository/alias_repository.h>

StartupStatus StartupManager::runStartupSequence() {

    initMetaModels();


    StartupStatus ralColorStatus = initRalColors();
    if (!ralColorStatus.isSuccess())
        return ralColorStatus;

    StartupStatus aliasStatus = initAliasRegistry();
    if (!aliasStatus.isSuccess())
        return aliasStatus;

    StartupStatus materialStatus = initMaterialRegistry();
    if (!materialStatus.isSuccess())
        return materialStatus;

    StartupStatus groupStatus = initMaterialGroupRegistry2();
    if (!groupStatus.isSuccess())
        return groupStatus;

    StartupStatus roleGroupStatus = initMaterialRoleGroupRegistry();
    if (!roleGroupStatus.isSuccess())
        return roleGroupStatus;

    if(_isDump){
        MaterialRoleGroupRegistry::instance().debugDump();
    }


    StartupStatus paintGroupStatus = initMaterialPaintGroupRegistry();
    if (!paintGroupStatus.isSuccess())
        return paintGroupStatus;

    if(_isDump3){
        MaterialPaintGroupRegistry::instance().debugDump();
    }

    StartupStatus bundleStatus = initBundleRegistry();
    if (!bundleStatus.isSuccess())
        return bundleStatus;

    StartupStatus productTypeStatus = initProductTypeRegistry();
    if (!productTypeStatus.isSuccess())
        return productTypeStatus;

    StartupStatus productSubtypeStatus = initProductSubtypeRegistry();
    if (!productSubtypeStatus.isSuccess())
        return productSubtypeStatus;

    StartupStatus productCalcModeStatus = initProductCalcModeRegistry();
    if (!productCalcModeStatus.isSuccess())
        return productCalcModeStatus;

    if (_isDump2) {
        ProductCalcModeRegistry::instance().debugDump();
    }

    StartupStatus bomStatus = initBomRegistry();
    if (!bomStatus.isSuccess())
        return bomStatus;

    StartupStatus roleStatus = initMaterialRoleRegistry();
    if (!roleStatus.isSuccess())
        return roleStatus;

    // 🔥 Tárolási anyagcsoportok generálása gyártási csoportokból
    auto map = MaterialTopologyRepository::buildStorageGroups();
    MaterialRoleRegistry::instance().updateStorageGroupIds(map);

    if(_isDump_MaterialStorageGroupRegistry){
    // 🔍 Dump a tárolási csoportokra — ellenőrzéshez
        MaterialTopologyRegistry::instance().storage().debugDump();
    }

    MaterialTopologyRepository::buildProductTopology();

    if (_isDump_ProductTopology)
    {
        MaterialTopologyRegistry::instance().product().debugDump();
    }

    if (_isDump_ProductTopology)
    {
        MaterialTopologyRegistry::instance()
        .product()
            .debugDump();
    }

    if (_isDump_MaterialToStorage)
    {
        MaterialTopologyRepository::
            dumpMaterialStorageGroups();
    }

    if (_isDump_MaterialToProduct)
    {
        MaterialTopologyRepository::
            dumpMaterialToProductIndex();
    }

    if (_isDump_ProductToMaterial)
    {
        MaterialTopologyRepository::
            dumpProductToMaterialIndex();
    }

    if (_isDump_OrphanMaterials)
    {
        MaterialTopologyRepository::
            dumpOrphanMaterials();
    }

    if (_isDump_OrphanStorageMaterials)
    {
        MaterialTopologyRepository::
            dumpMaterialsWithoutStorageGroup();
    }
    //MaterialRegistry::instance().resolveBundleIds();

    StartupStatus storageStatus = initStorageRegistry();
    if (!storageStatus.isSuccess())
        return storageStatus;


    StartupStatus stockStatus = initStockRegistry();
    if (!stockStatus.isSuccess())
        return stockStatus;

    StartupStatus reusableStockStatus = initReusableStockRegistry();
    if (!reusableStockStatus.isSuccess())
        return reusableStockStatus;

    //CuttingRequestRepository::tryLoadFromSettings(CuttingRequestRegistry::instance());
    StartupStatus cuttingReqStatus = initCuttingRequestRegistry();
    if (!cuttingReqStatus.isSuccess())
        return cuttingReqStatus;

    StartupStatus worksheetStatus = initWorkSheetSummaryRegistry();
    if (!worksheetStatus.isSuccess())
        return worksheetStatus;

    StartupStatus cuttingMachineStatus = initCuttingMachineRegistry();
    if (!cuttingMachineStatus.isSuccess())
        return cuttingMachineStatus;

    StartupStatus productAttributeStatus = initProductAttributeRegistry();
    if (!productAttributeStatus.isSuccess())
        return productAttributeStatus;

    StartupStatus powderStatus = initPowderConsumptionRegistry();
    if (!powderStatus.isSuccess())
        return powderStatus;

    StartupStatus finalStatus = StartupStatus::success();
    finalStatus.addWarnings(ralColorStatus.warnings());
    finalStatus.addWarnings(aliasStatus.warnings());

    finalStatus.addWarnings(materialStatus.warnings());

    finalStatus.addWarnings(groupStatus.warnings());
    finalStatus.addWarnings(roleGroupStatus.warnings());
    finalStatus.addWarnings(paintGroupStatus.warnings());

    finalStatus.addWarnings(bundleStatus.warnings());

    finalStatus.addWarnings(productTypeStatus.warnings());
    finalStatus.addWarnings(productSubtypeStatus.warnings());
    finalStatus.addWarnings(bomStatus.warnings());
    finalStatus.addWarnings(roleStatus.warnings());

    finalStatus.addWarnings(stockStatus.warnings());
    finalStatus.addWarnings(reusableStockStatus.warnings());
    finalStatus.addWarnings(cuttingReqStatus.warnings());
    finalStatus.addWarnings(cuttingMachineStatus.warnings());

    finalStatus.addWarnings(productAttributeStatus.warnings());
    finalStatus.addWarnings(powderStatus.warnings());
    finalStatus.addWarnings(productCalcModeStatus.warnings());

    EventLogger::instance().zEvent(QString("🌱 Init összefoglaló: %1 anyag, %5 anyagcsoport, %2 gép, %6 tárhely, %3 rakat, %4 hulló")
                                       .arg(MaterialRegistry::instance().size())
                                       .arg(CuttingMachineRegistry::instance().size())
                                       .arg(StockRegistry::instance().size())
                                       .arg(LeftoverStockRegistry::instance().size())
                                       .arg(MaterialRoleRegistry::instance().size())
                                       .arg(StorageRegistry::instance().size())
                                   );

    return finalStatus;
}

StartupStatus StartupManager::initMaterialRegistry() {
    bool loaded = MaterialRepository::loadFromCSV(MaterialRegistry::instance());
    if (!loaded){
        EventLogger::instance().zEvent("❌ Nem sikerült betölteni az anyagtörzset");

        return StartupStatus::failure("❌ Nem sikerült betölteni az anyagtörzset a CSV fájlból.");
    }

    const auto& all = MaterialRegistry::instance().readAll();

    if (!hasMinimumMaterials(2)){
        EventLogger::instance().zEvent("❌ túl kevés adat az anyagtörzsben");

        return StartupStatus::failure(
            QString("⚠️ Túl kevés anyag található a törzsben (%1 db). Legalább 2 szükséges.")
                .arg(all.size()));
    }

    StartupStatus status = StartupStatus::success();

    // 🔎 Validáció: csoportban szereplő ismeretlen anyagok
    QSet<QUuid> knownMaterials;
    for (const auto& mat : all)
        knownMaterials.insert(mat.id);

    const auto& groupList = MaterialGroupRegistry::instance().readAll();
    QStringList invalidGroups;

    for (const auto& group : groupList) {
        for (const auto& mid : group.members()) {
            if (!knownMaterials.contains(mid)) {
                invalidGroups << group.name;
                break;
            }
        }
    }

    if (!invalidGroups.isEmpty()) {
        EventLogger::instance().zEvent("⚠️ az anyagcsoport adatai hibás elemeket tartalmaznak.");
        status.addWarning(
            QString("⚠️ %1 csoport olyan anyagot tartalmaz, ami nincs a törzsben.\nEllenőrizd a groups.csv fájlt: %2")
                .arg(invalidGroups.size())
                .arg(invalidGroups.join(", "))
            );
    }

    EventLogger::instance().zEvent(StatusHelper::getMessage(status.isSuccess(),"anyagtörzs init"));
    return status;
}

StartupStatus StartupManager::initStorageRegistry() {
    bool loaded = StorageRepository::loadFromCSV(StorageRegistry::instance());
    if (!loaded){
        EventLogger::instance().zEvent("❌ Nem sikerült betölteni a raktár törzset");

        return StartupStatus::failure("❌ Nem sikerült betölteni a storage.csv fájlból a raktár törzset.");
    }

    const auto& entries = StorageRegistry::instance().readAll();
    if (entries.isEmpty()){
        EventLogger::instance().zEvent("❌ nincs adat a raktár törzsben");

        return StartupStatus::failure("⚠️ A raktár törzs üres. Legalább 1 raktári bejegyzés szükséges.");
    }

    StartupStatus status = StartupStatus::success();

    // 🔎 Validáció: parentId mezők csak létező bejegyzésre mutassanak
    QSet<QUuid> knownIds;
    for (const auto& entry : entries)
        knownIds.insert(entry.id);

    QStringList invalidParentRefs;
    for (const auto& entry : entries) {
        if (!entry.parentId.isNull() && !knownIds.contains(entry.parentId)) {
            invalidParentRefs << entry.name;
        }
    }

    if (!invalidParentRefs.isEmpty()) {
        EventLogger::instance().zEvent("❌ a raktár törzs adatai hibás elemeket tartalmaznak.");
        status.addWarning(
            QString("⚠️ %1 storage elem nem létező szülőre hivatkozik.\nÉrintett bejegyzések: %2")
                .arg(invalidParentRefs.size())
                .arg(invalidParentRefs.join(", "))
            );
    }

    EventLogger::instance().zEvent(StatusHelper::getMessage(status.isSuccess(),"raktár törzs init"));
    return status;
}


StartupStatus StartupManager::initStockRegistry() {
    bool loaded = StockRepository::loadFromCSV(StockRegistry::instance());
    if (!loaded){
        EventLogger::instance().zEvent("❌ Nem sikerült betölteni a készletet");
        return StartupStatus::failure("❌ Nem sikerült betölteni a készletet a CSV fájlból).");
    }
    const auto& all = MaterialRegistry::instance().readAll();

    if (all.isEmpty()){
        EventLogger::instance().zEvent("❌ nincs adat a készletben");

        return StartupStatus::failure("⚠️ A készlet üres. Legalább 1 tétel szükséges a működéshez.");
    }

    StartupStatus status = StartupStatus::success();

    // 🔎 Validáció: minden stock-entry ismert anyagra hivatkozzon
    QSet<QUuid> knownMaterials;
    for (const auto& mat : all)
        knownMaterials.insert(mat.id);

    QStringList invalidStockItems;

    for (const auto& entry : all) {
        if (!knownMaterials.contains(entry.id)) {
            invalidStockItems << entry.id.toString();
        }
    }

    if (!invalidStockItems.isEmpty()) {
        EventLogger::instance().zEvent("❌ a készlet adatai hibás elemeket tartalmaznak.");
        status.addWarning(
            QString("⚠️ %1 készletelem nem létező anyagra hivatkozik.\nEllenőrizd a stock.csv fájlt.\nÉrintett azonosítók:\n%2")
                .arg(invalidStockItems.size())
                .arg(invalidStockItems.join(", "))
            );
    }

    EventLogger::instance().zEvent(StatusHelper::getMessage(status.isSuccess(),"készlet init"));
    return status;
}


// StartupStatus StartupManager::initMaterialGroupRegistry() {
//     bool loaded = MaterialGroupRepository::loadFromCsv(MaterialGroupRegistry::instance());
//     if (!loaded){
//         EventLogger::instance().zEvent("❌ Nem sikerült betölteni az anyagcsoportokat");

//         return StartupStatus::failure("❌ Nem sikerült betölteni az anyagcsoportokat a groups.csv fájlból.");
//     }

//     int count = MaterialGroupRegistry::instance().readAll().size();
//     if (count == 0){
//         EventLogger::instance().zEvent("❌ nincs adat az anyagcsoportokban");

//         return StartupStatus::failure("⚠️ Nem található egyetlen anyagcsoport sem. Lehet, hogy üres vagy hibás a fájl.");
//     }

//     EventLogger::instance().zEvent(StatusHelper::getMessage(true,"anyagcsoport init"));
//     return StartupStatus::success();
// }

StartupStatus StartupManager::initMaterialGroupRegistry2() {
    bool loaded = MaterialGroupRepository::loadFromMsff(MaterialGroupRegistry::instance());
    if (!loaded){
        EventLogger::instance().zEvent("❌ Nem sikerült betölteni az anyagcsoportokat (MSFF)");

        return StartupStatus::failure(
            "❌ Nem sikerült betölteni az anyagcsoportokat a materialgroups.msff fájlból."
            );
    }

    int count = MaterialGroupRegistry::instance().readAll().size();
    if (count == 0){
        EventLogger::instance().zEvent("❌ nincs adat az anyagcsoportokban (MSFF)");

        return StartupStatus::failure(
            "⚠️ Nem található egyetlen anyagcsoport sem. Lehet, hogy üres vagy hibás az MSFF fájl."
            );
    }

    EventLogger::instance().zEvent(StatusHelper::getMessage(true,"anyagcsoport init (MSFF)"));
    return StartupStatus::success();
}


bool StartupManager::hasMinimumMaterials(int minCount) {
    return MaterialRegistry::instance().readAll().size() >= minCount;
}

StartupStatus StartupManager::initReusableStockRegistry() {
    bool loaded = LeftoverStockRepository::loadFromCSV(LeftoverStockRegistry::instance());
    if (!loaded){
        EventLogger::instance().zEvent("❌ Nem sikerült betölteni a maradék készletet");
        return StartupStatus::failure("❌ Nem sikerült betölteni a maradék készletet a leftovers.csv fájlból.");
    }


    const auto& all = LeftoverStockRegistry::instance().readAll();

    if (all.isEmpty()){
        EventLogger::instance().zEvent("❌ nincs adat a maradék készletben");

        return StartupStatus::failure("⚠️ A maradék készlet üres. Legalább 1 tétel szükséges a működéshez.");
    }

    StartupStatus status = StartupStatus::success();

    // 🔎 Validáció: minden reusable-stock-entry ismert anyagra hivatkozzon
    QSet<QUuid> knownMaterials;
    for (const auto& mat : MaterialRegistry::instance().readAll())
        knownMaterials.insert(mat.id);

    QStringList invalidReusableStockItems;

    for (const auto& entry : all) {
        if (!knownMaterials.contains(entry.materialId)) {
            invalidReusableStockItems << entry.barcode;
        }
    }

    if (!invalidReusableStockItems.isEmpty()) {
        EventLogger::instance().zEvent("❌ a maradék készlet adatai hibás elemeket tartalmaznak.");

        status.addWarning(
            QString("⚠️ %1 maradék készletelem nem létező anyagra hivatkozik.Ellenőrizd a leftovers.csv fájlt.Érintett vonalkódok:%2")
                .arg(invalidReusableStockItems.size())
                .arg(invalidReusableStockItems.join(", "))
            );
    }

    EventLogger::instance().zEvent(StatusHelper::getMessage(status.isSuccess(),"maradék készlet init"));
    return status;
}

StartupStatus StartupManager::initCuttingRequestRegistry() {
    QString planFileName = SettingsManager::instance().cuttingPlanFileName();
    auto result = CuttingRequestRepository::tryLoadFromSettings(CuttingPlanRequestRegistry::instance(), planFileName);
    //if (!loaded)
    //    return StartupStatus::failure("❌ Nem sikerült betölteni a vágási igényeket a beállított vágási terv fájlból.");

    switch (result) {
    case CuttingPlanLoadResult::NoFileConfigured:
        zInfo("ℹ️ Nincs vágási terv konfigurálva — ez nem hiba.");
        return StartupStatus::success();

    case CuttingPlanLoadResult::FileMissing:
        EventLogger::instance().zEvent("❌ vágási terv fájl nem található");
        //return StartupStatus::failure("❌ A beállított vágási terv fájl nem található.");
        return StartupStatus::success();

    case CuttingPlanLoadResult::LoadError:
        EventLogger::instance().zEvent("❌ vágási terv fájl nem olvasható");
        //return StartupStatus::failure("❌ Nem sikerült betölteni a vágási igényeket — fájl hibás vagy olvashatatlan.");
        return StartupStatus::success();

    case CuttingPlanLoadResult::Success:
        break;
    }

    const auto& all = CuttingPlanRequestRegistry::instance().readAll();

    // 💡 Check: file might be valid but intentionally empty (just header)
    if (all.isEmpty() && CuttingRequestRepository::wasLastFileEffectivelyEmpty()) {        
        zInfo("ℹ️ Nincsenek vágási igények — új terv indítása vagy adat még nem érkezett");
        return StartupStatus::success();
    }

    if (all.isEmpty()){
        EventLogger::instance().zEvent("❌ nincs adat az vágási igényekben");

        return StartupStatus::failure("⚠️ A vágási igény lista üres. Legalább 1 tétel szükséges.");
    }

    StartupStatus status = StartupStatus::success();

    // 🔎 Validáció: minden request ismert anyagra hivatkozzon
    QSet<QUuid> knownMaterials;
    for (const auto& mat : MaterialRegistry::instance().readAll())
        knownMaterials.insert(mat.id);

    QStringList invalidRequests;
    for (const Cutting::Plan::Request &req : all) {
        if (!knownMaterials.contains(req.materialId)) {
            QString desc = req.toString();
            invalidRequests << desc; // vagy req.id.toString() ha azonosító kell
        }
    }

    if (!invalidRequests.isEmpty()) {
        EventLogger::instance().zEvent("⚠️ vágási terv adatai hibás elemeket tartalmaznak.");
        status.addWarning(            
            QString("⚠️ %1 vágási igény nem létező anyagra hivatkozik.\nEllenőrizd a cuttingrequests.csv fájlt.\nÉrintett azonosítók:\n%2")
                .arg(invalidRequests.size())
                .arg(invalidRequests.join(", "))
            );
    }

    EventLogger::instance().zEvent(StatusHelper::getMessage(status.isSuccess(),"vágási terv init"));
    return status;
}

StartupStatus StartupManager::initCuttingMachineRegistry() {
    bool loaded = CuttingMachineRepository::loadFromCsv(CuttingMachineRegistry::instance());
    if (!loaded){
        EventLogger::instance().zEvent("❌ Nem sikerült betölteni a vágógépeket");
        return StartupStatus::failure("❌ Nem sikerült betölteni a vágógépeket a cuttingmachines.csv fájlból.");
    }

    const auto& machines = CuttingMachineRegistry::instance().readAll();
    if (machines.isEmpty()){
        EventLogger::instance().zEvent("❌ nincs adat a vágőgépekben");

        return StartupStatus::failure("⚠️ A vágógép törzs üres. Legalább 1 gép szükséges a működéshez.");
    }

    StartupStatus status = StartupStatus::success();

    // 🔎 Validáció: minden géphez legyen legalább 1 kompatibilis anyagtípus
    QStringList machinesWithoutMaterials;
    for (const auto& machine : machines) {
        if (machine.compatibleMaterials.isEmpty())
            machinesWithoutMaterials << machine.name;
    }

    if (!machinesWithoutMaterials.isEmpty()) {
        EventLogger::instance().zEvent("❌ a vágógépek adatai hibás elemeket tartalmaznak.");

        status.addWarning(
            QString("⚠️ %1 vágógéphez nincs megadva kompatibilis anyagtípus.\nÉrintett gépek: %2")
                .arg(machinesWithoutMaterials.size())
                .arg(machinesWithoutMaterials.join(", ")));
    }

    EventLogger::instance().zEvent(StatusHelper::getMessage(status.isSuccess(),"vágógépek init"));
    return status;
}

StartupStatus StartupManager::initRalColors()
{
    auto fnh = FileNameHelper::instance();

    QList<RalSource> ralSources = {
        { RalSystem::Classic, fnh.getRalClassicCsvFile() },
        { RalSystem::Design,  fnh.getRalDesignCsvFile() },
        { RalSystem::Plastic1,  fnh.getRalPlastic1CsvFile() },
        { RalSystem::Plastic2,  fnh.getRalPlastic2CsvFile() }
    };

    bool ok = NamedColor::initRalColors(ralSources);

    StartupStatus status = StartupStatus::success();

    if (!ok) {
        EventLogger::instance().zEvent("❌ a RAL színek adatai hibás elemeket tartalmaznak.");

        status.addWarning(
            QString("⚠️ Nem sikerült a RAL színeket initelni.")
            );
    }

    EventLogger::instance().zEvent(StatusHelper::getMessage(status.isSuccess(),"RAL szinek init"));
    return status;
}


StartupStatus StartupManager::initProductTypeRegistry() {
    bool loaded = ProductTypeRepository::loadFromCSV(ProductTypeRegistry::instance());
    if (!loaded) {
        EventLogger::instance().zEvent("❌ Nem sikerült betölteni a product type törzset");
        return StartupStatus::failure("❌ Nem sikerült betölteni a product_type.csv fájlból.");
    }

    const auto& all = ProductTypeRegistry::instance().readAll();
    if (all.isEmpty()) {
        EventLogger::instance().zEvent("❌ nincs adat a product type törzsben");
        return StartupStatus::failure("⚠️ A product type törzs üres. Legalább 1 típus szükséges.");
    }

    EventLogger::instance().zEvent(StatusHelper::getMessage(true, "product type init"));
    return StartupStatus::success();
}

StartupStatus StartupManager::initProductSubtypeRegistry() {
    bool loaded = ProductSubtypeRepository::loadFromCSV(ProductSubtypeRegistry::instance());
    if (!loaded) {
        EventLogger::instance().zEvent("❌ Nem sikerült betölteni a product subtype törzset");
        return StartupStatus::failure("❌ Nem sikerült betölteni a product_subtype.csv fájlból.");
    }

    const auto& all = ProductSubtypeRegistry::instance().readAll();
    if (all.isEmpty()) {
        EventLogger::instance().zEvent("❌ nincs adat a product subtype törzsben");
        return StartupStatus::failure("⚠️ A product subtype törzs üres. Legalább 1 altípus szükséges.");
    }

    EventLogger::instance().zEvent(StatusHelper::getMessage(true, "product subtype init"));
    return StartupStatus::success();
}

StartupStatus StartupManager::initBomRegistry() {
    bool loaded = BomRepository::loadFromCSV(BomRegistry::instance());
    if (!loaded) {
        EventLogger::instance().zEvent("❌ Nem sikerült betölteni a BOM törzset");
        return StartupStatus::failure("❌ Nem sikerült betölteni a bom.csv fájlból.");
    }

    const auto& all = BomRegistry::instance().readAll();
    if (all.isEmpty()) {
        return StartupStatus::failure("⚠️ A BOM törzs üres.");
    }

    EventLogger::instance().zEvent(StatusHelper::getMessage(true, "BOM init"));
    return StartupStatus::success();
}

StartupStatus StartupManager::initMaterialRoleRegistry() {
    auto& helper = FileNameHelper::instance();
    QString fn = helper.getMaterialRoleCsvFile();

    MaterialRoleRepository repo;
    auto roles = repo.load(fn);

    if (roles.isEmpty()) {
        return StartupStatus::failure("❌ material_role.csv üres vagy hibás");
    }

    MaterialRoleRegistry::instance().load(roles);

    zInfo(QString("✅ %1 rolemap sor importálva: %2")
              .arg(roles.size())
              .arg(fn));

    return StartupStatus::success();
}

StartupStatus StartupManager::initProductAttributeRegistry()
{
    ProductAttributeRegistry::instance().initDefaults();
    zInfo("✅ ProductAttributeRegistry feltöltve");
    return StartupStatus::success();
}

StartupStatus StartupManager::initPowderConsumptionRegistry()
{
    bool loaded = PowderConsumptionRepository::loadFromCSV(PowderConsumptionRegistry::instance());
    if (!loaded) {
        EventLogger::instance().zEvent("❌ Nem sikerült betölteni a festési normákat");
        return StartupStatus::failure("❌ Nem sikerült betölteni a powder_consumption.csv fájlból.");
    }

    if (PowderConsumptionRegistry::instance().isEmpty()) {
        EventLogger::instance().zEvent("❌ nincs adat a festési normákban");
        return StartupStatus::failure("⚠️ A festési normák törzse üres. Legalább 1 sor szükséges.");
    }

    EventLogger::instance().zEvent(StatusHelper::getMessage(true, "festési normák init"));
    return StartupStatus::success();
}

StartupStatus StartupManager::initBundleRegistry() {
    bool loaded = BundleRepository::loadFromCsv(BundleRegistry::instance());
    if (!loaded) {
        EventLogger::instance().zEvent("❌ Nem sikerült betölteni a bundle definíciókat");
        return StartupStatus::failure("❌ Nem sikerült betölteni a bundle definíciókat a bundles.csv fájlból.");
    }

    int count = BundleRegistry::instance().readAll().size();
    if (count == 0) {
        EventLogger::instance().zEvent("❌ nincs bundle definíció");
        return StartupStatus::failure("⚠️ Nem található egyetlen bundle definíció sem.");
    }

    EventLogger::instance().zEvent(StatusHelper::getMessage(true, "bundle definíciók init"));
    return StartupStatus::success();
}

StartupStatus StartupManager::initMaterialRoleGroupRegistry()
{
    // 1) MSFF beolvasás
    bool loaded = MaterialRoleGroupRepository::loadFromMsff(
        MaterialRoleGroupRegistry::instance()
        );

    if (!loaded) {
        EventLogger::instance().zEvent("❌ Nem sikerült betölteni a szerepkör-csoportokat (MSFF)");
        return StartupStatus::failure(
            "❌ Nem sikerült betölteni a szerepkör-csoportokat a materialrolegroups.msff fájlból."
            );
    }

    // 2) Üres-e?
    int count = MaterialRoleGroupRegistry::instance().readAll().size();
    if (count == 0) {
        EventLogger::instance().zEvent("❌ nincs adat a szerepkör-csoportokban (MSFF)");
        return StartupStatus::failure(
            "⚠️ Nem található egyetlen szerepkör-csoport sem. Lehet, hogy üres vagy hibás az MSFF fájl."
            );
    }

    // 3) Siker
    EventLogger::instance().zEvent(
        StatusHelper::getMessage(true, "szerepkör-csoport init (MSFF)")
        );

    return StartupStatus::success();
}


StartupStatus StartupManager::initProductCalcModeRegistry()
{
    // 1) MSFF beolvasás
    bool loaded = ProductCalcModeRepository::loadFromMsff(
        ProductCalcModeRegistry::instance()
        );

    if (!loaded) {
        EventLogger::instance().zEvent("❌ Nem sikerült betölteni a méretszámítási módokat (MSFF)");
        return StartupStatus::failure(
            "❌ Nem sikerült betölteni a méretszámítási módokat a product_calcmodes.msff fájlból."
            );
    }

    // 2) Üres-e?
    int count = ProductCalcModeRegistry::instance().readAll().size();
    if (count == 0) {
        EventLogger::instance().zEvent("❌ nincs adat a méretszámítási módokban (MSFF)");
        return StartupStatus::failure(
            "⚠️ Nem található egyetlen méretszámítási mód sem. Lehet, hogy üres vagy hibás az MSFF fájl."
            );
    }

    // 3) Dump (ha kérted)
    if (_isDump) {
        ProductCalcModeRegistry::instance().debugDump();
    }

    // 4) Siker
    EventLogger::instance().zEvent(
        StatusHelper::getMessage(true, "méretszámítási módok init (MSFF)")
        );

    return StartupStatus::success();
}

StartupStatus StartupManager::initMaterialPaintGroupRegistry()
{
    auto& registry = MaterialPaintGroupRegistry::instance();
    registry.clearAll();

    MaterialPaintGroupRepository repo;
    bool loaded = repo.loadFromMsff(registry);

    if (!loaded) {
        EventLogger::instance().zEvent("❌ Nem sikerült betölteni a festési csoportokat (MSFF)");
        return StartupStatus::failure(
            "❌ Nem sikerült betölteni a festési csoportokat a material_paintgroups.msff fájlból."
            );
    }

    const int count = registry.readAll().size();
    if (count == 0) {
        EventLogger::instance().zEvent("❌ nincs adat a festési csoportokban (MSFF)");
        return StartupStatus::failure(
            "⚠️ Nem található egyetlen festési csoport sem. Lehet, hogy üres vagy hibás az MSFF fájl."
            );
    }

    EventLogger::instance().zEvent(StatusHelper::getMessage(true, "festési csoportok init (MSFF)"));
    return StartupStatus::success();
}

StartupStatus StartupManager::initWorkSheetSummaryRegistry()
{
    auto& fnh =
        FileNameHelper::instance();

    auto fn1 = fnh.getWorkSheetSummaryFilePath();
    auto& wssr = WorkSheetSummaryRegistry::instance();

    WorkSheetSummaryRepository::loadFromFile(wssr,fn1);

    zInfo(
        QString("📦 %1 cache rekord betöltve")
            .arg(wssr.size()));

    QStringList files =
        fnh.findAllCuttingPlans();

    QStringList filesDeleted;
    for (auto& summary : wssr.readAll())
    {
        if (!files.contains(summary.fileName))
        {
            filesDeleted.push_back(summary.fileName);

            zInfo(
                QString("🗑️ Törölt worksheet: %1")
                    .arg(summary.fileName));

            summary.presence =
                WorkSheetPresence::Missing;
        }
    }

    QStringList newFiles;
    QStringList filesToBuild;
    QStringList filesCached;


    for (const QString& file : files)
    {
        WorkSheetSummary* summary =wssr.findByFileName(file);

        if (!summary)
        {
            // zInfo(
            //     QString("🆕 Új worksheet: %1")
            //         .arg(file));

            newFiles.push_back(file);
            filesToBuild.push_back(file);

            continue;
        }

        if(verbose)
        {
            zInfo(
                QString("♻️ Cache-ben már szerepel: %1")
                    .arg(file));
        }
        summary->presence =
            WorkSheetPresence::Present;
        filesCached.push_back(file);
    }


    QStringList filesChanged;
    QStringList filesUnchanged;

    for (const auto& file : filesCached)
    {
        auto* summary =wssr.findByFileName(file);

        if (worksheetChanged(file, summary))
        {
            filesChanged.push_back(file);
            filesToBuild.push_back(file);
        }
        else
        {
            filesUnchanged.push_back(file);
        }
    }

    zInfo(
        QString(
            "%1 új, %2 cache-elt, %3 törölt - "
            "%4 változott, %5 változatlan, "
            "%6 buildelendő")
            .arg(newFiles.size())
            .arg(filesCached.size())
            .arg(filesDeleted.size())
            .arg(filesChanged.size())
            .arg(filesUnchanged.size())
            .arg(filesToBuild.size())
        );

    int rebuiltCount = 0;

    for (const auto& file : filesToBuild)
    {
        auto summaryOpt =
            WorkSheetSummaryBuilder::build(file);

        if (!summaryOpt.has_value())
        {
            continue;
        }

        wssr.registerData(summaryOpt.value());

        ++rebuiltCount;
    }

    bool saved = WorkSheetSummaryRepository::saveToFile(wssr,fn1);

    if (!saved)
    {
        return StartupStatus::failure(
            "❌ Nem sikerült menteni a worksheet cache-t.");
    }


    zInfo(
        QString(
            "🔨 %1 worksheet újraépítve")
            .arg(rebuiltCount));

    return StartupStatus::success();
}

bool StartupManager::worksheetChanged(
    const QString& fileName,
    const WorkSheetSummary* summary)
{
    if (!summary)
    {
        return true;
    }

    QByteArray currentHash =
        WorkSheetSummaryBuilder::
        calculateFileHash(
            fileName);

    return currentHash !=
           summary->fileHash;
}

void StartupManager::initMetaModels()
{
    MetaModelBootstrap::Init();
    MetaModelBootstrap::Finalize();
    MetaModelBootstrap::Seal();
}


StartupStatus StartupManager::initAliasRegistry()
{
    bool loaded =
        AliasRepository::loadFromFile(
            AliasRegistry::instance(),
            FileNameHelper::instance().getAliasFilePath());

    if (!loaded)
    {
        EventLogger::instance().zEvent(
            "❌ Nem sikerült betölteni az alias törzset");

        return StartupStatus::failure(
            "❌ Nem sikerült betölteni az alias törzset.");
    }

    AliasRegistry& ar = AliasRegistry::instance();

    //const auto& all = AliasRegistry::instance().readAll();

    if (ar.isEmpty())
    {
        EventLogger::instance().zEvent(
            "❌ nincs adat az alias törzsben");

        return StartupStatus::failure(
            "⚠️ Az alias törzs üres.");
    }

    zInfo(
        QString(
            "✅ %1 alias betöltve")
            .arg(ar.size()));

    if (_isDump4)
    {
        AliasRegistry::instance().debugDump();
    }

    EventLogger::instance().zEvent(
        StatusHelper::getMessage(
            true,
            "alias törzs init"));

    return StartupStatus::success();
}
