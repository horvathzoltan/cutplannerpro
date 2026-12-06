#include "alias.h"

#include <meta_binders/csv/AliasType_CsvBinding.h>

//#include "meta_binders/csv/WorkSheetPresence_CsvBinding.h"


/*
#include "meta/meta.h"

private:
    static MetaData<WorkSheetSummary> _meta;
public:
    static MetaData<WorkSheetSummary>& Meta();
    static void MetaInit();
*/

MetaData<Alias> Alias::_meta;

MetaData<Alias>& Alias::Meta(){
    if(!_meta.isInitialized())
        MetaInit();

    return _meta;
}

void Alias::MetaInit()
{
    if(_meta.isInitialized())
        return;

    AddMetaBase(Alias);

    AddMetaField(type);
    AddMetaField(alias);
    AddMetaField(value);

    _meta.Bind<AliasType_CsvBinding>("type",BindContext::CsvExport);


    _meta.setInitialized();
    _meta.RegisterSelf();
}