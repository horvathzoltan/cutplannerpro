#include "materials/registry/material_storagegroupregistry.h"

MaterialTopologyRegistry& MaterialTopologyRegistry::instance()
{
    static MaterialTopologyRegistry inst;
    return inst;
}

void MaterialTopologyRegistry::clearAll()
{
    _storageGroups.clear();
    _manufacturing.clear();
    _product.clear();
}


