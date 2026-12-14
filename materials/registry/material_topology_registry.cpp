#include "materials/registry/material_topology_registry.h"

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


