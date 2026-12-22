#pragma once
#include "baked_router.h"
#include "../modtext.h"

namespace field::ff6_narshe {

struct ArrivalLabel {
    int map, point;
    baked_route::Cell cell;
    const wchar_t* name;
};

// Several exits share a map ID. Their PointIns land on different paths and
// levels. The baked cells also identify the arrival after the native handoff.
inline constexpr ArrivalLabel arrival_labels[]{
    {3, 14, {2,27,8}, L"Upper West Bridge"},
    {3, 15, {1,11,36}, L"Lower West Bridge"},
    {3, 16, {1,23,44}, L"Lower West Ledge"},
    {3, 17, {1,15,57}, L"Southwest Approach"},
    {3, 18, {1,38,1}, L"North Street"},
    {18, 2, {1,31,22}, L"Lower Mine Entrance"},
    {18, 3, {2,36,25}, L"East Bridge End"},
    {18, 4, {2,23,10}, L"Upper West Ledge"},
    {18, 5, {2,32,10}, L"Upper East Ledge"},
};

constexpr bool mine_floor(int map)
{
    return (map >= 317 && map <= 327) || (map >= 632 && map <= 639);
}

constexpr bool names_arrival(int from, int to)
{
    return (to == 3 && from == 18) || ((to == 3 || to == 18) && mine_floor(from));
}

constexpr const ArrivalLabel* arrival(int from, int to, int point)
{
    if (point > 0 && names_arrival(from, to))
        for (const auto& row : arrival_labels)
            if (row.map == to && row.point == point) return &row;
    return nullptr;
}

inline const ArrivalLabel* arrival(int from, int to, baked_route::Cell cell)
{
    if (names_arrival(from, to))
        for (const auto& row : arrival_labels)
            if (row.map == to && row.cell == cell) return &row;
    return nullptr;
}

inline void append_arrival(std::wstring& name, const ArrivalLabel* label)
{
    if (label) name += L", " + T(label->name);
}

} // namespace field::ff6_narshe
