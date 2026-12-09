#pragma once
#include "material_topology_storagegroups.h"

#include <QMap>
#include <QUuid>


// MaterialSearchDialog
// MaterialRegistry::generateBom()
// MaterialSelector::rankMaterials()

class MaterialTopologyRegistry
{
public:


    struct MaterialTopology_Manufacturing
    {
        void clear(){};
    };

    struct MaterialTopology_Product
    {
        void clear(){};
    };

private:
    MaterialTopologyRegistry() = default;

    // -----------------------------------------------------------------
    // StorageGroups
    //
    // Gyakorlati, gyártásközeli material-csoportok.
    //
    // Egy szerepkörhöz (RoleGroup) tartozó anyaghalmazokat tárol.
    // Tartalmazhat bundle-öket, bundle-komponenseket és egyéb
    // közvetlenül kapcsolódó anyagokat.
    //
    // Tipikus felhasználók:
    //   - MaterialSearchDialog
    //   - gyártási anyagválasztás
    //   - storage audit
    //
    // Kérdésre válaszol:
    //
    //   "Ehhez a szerepkörhöz milyen anyagok tartoznak?"
    //
    // -----------------------------------------------------------------
    MaterialTopology_StorageGroups _storageGroups;

    // -----------------------------------------------------------------
    // ManufacturingTopology
    //
    // Gyártási topológia.
    //
    // A BOM és a role-map alapján épül fel.
    // Kizárólag azokat az anyagokat tartalmazza,
    // amelyek ténylegesen felhasználhatók az adott
    // type/subtype gyártásához.
    //
    // Tipikus felhasználók:
    //
    //   - MaterialRegistry::generateBom()
    //   - AddInputDialog
    //   - MaterialSelector
    //
    // Kérdésre válaszol:
    //
    //   "Miből gyártjuk ezt a terméket?"
    //
    // -----------------------------------------------------------------
    MaterialTopology_Manufacturing _manufacturing;


    // -----------------------------------------------------------------
    // ProductTopology
    //
    // Elméleti termék-anyag kapcsolatrendszer.
    //
    // Nem csak a BOM-ban szereplő anyagokat tartalmazza,
    // hanem minden olyan anyagot, amely az adott termékhez
    // kapcsolódik (MaterialGroup, alternatívák,
    // helyettesítők stb.).
    //
    // Tipikus felhasználók:
    //
    //   - ProductVariantInferenceService
    //   - MaterialSearchDialog
    //   - keresés és ajánlás
    //
    // Kérdésre válaszol:
    //
    //   "Milyen termékekhez kapcsolódik ez az anyag?"
    //   "Milyen anyagok kapcsolódnak ehhez a subtype-hoz?"
    //
    // -----------------------------------------------------------------
    MaterialTopology_Product _product;

public:
    static MaterialTopologyRegistry& instance();

    MaterialTopology_StorageGroups& storage() { return _storageGroups;}
    const MaterialTopology_StorageGroups& storage() const { return _storageGroups;}


    MaterialTopology_Manufacturing& manufacturing() { return _manufacturing;}
    const MaterialTopology_Manufacturing& manufacturing() const { return _manufacturing;}

    MaterialTopology_Product& product() { return _product;}
    const MaterialTopology_Product& product() const { return _product;}


    void clearAll();
};
