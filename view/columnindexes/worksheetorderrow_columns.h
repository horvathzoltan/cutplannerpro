#pragma once


#include <cstddef>
enum class WorkSheetOrderColumn
{
    Ref = 0,
    Owner,
    Due,
    TypeSubtype,
    BomCoverage,
    Size,
    Color,
    Progress,

    Count
};

inline constexpr std::size_t ColumnCount = static_cast<std::size_t>(WorkSheetOrderColumn::Count);
static_assert( ColumnCount == 8);

inline constexpr std::size_t toColumnIndex( WorkSheetOrderColumn column)
{
    return static_cast<std::size_t>(column);
}

// jelezni, hogy valaki eltolta az oszloprendet:
//static_assert( toColumnIndex( WorkSheetOrderColumn::Count) == 7);

