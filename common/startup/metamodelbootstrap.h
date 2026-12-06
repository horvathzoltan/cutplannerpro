#pragma once

#include <worksheetsummary/model/worksheetsummary.h>

#include <meta/metaregistry.h>

#include <alias/model/alias.h>

namespace MetaModelBootstrap{
    inline void Init()
    {
        WorkSheetSummary::MetaInit();
        WorkSheetOrderInfo::MetaInit();
        WorkSheetMaterialInfo::MetaInit();
        Alias::MetaInit();
    }

    inline void Finalize(){
        MetaRegistry::Finalize();
    }

    inline void Seal(){
        MetaRegistry::Seal();
    }
}