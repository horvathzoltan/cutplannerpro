#pragma once

#include "meta/meta.h"
#include <QUuid>
#include <materials/registry/material_registry.h>


// 1 rekord = 1 konkrét levágott anyag
// egy darab konkrét munkadarab reprezentációja annak anyagával és hosszával
struct WorkSheetMaterialInfo
{
    QUuid materialId;
    int cutLengthMm = 0;
    int quantity = 0;

private:
    static MetaData<WorkSheetMaterialInfo> _meta;

public:
    static MetaData<WorkSheetMaterialInfo>& Meta();
    static void MetaInit();
};