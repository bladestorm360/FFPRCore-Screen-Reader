#pragma once

namespace field {
struct SubmersibleMaps {
    int surface, seabed, sailing, submerged;
};

// Both native FFV pairs preserve the craft's world tile when changing maps.
inline constexpr SubmersibleMaps ff5_submarine_pair(int map)
{
    if (map == 12 || map == 18) return {12, 18, 8, 8};
    if (map == 19 || map == 29) return {19, 29, 18, 13};
    return {};
}
}
