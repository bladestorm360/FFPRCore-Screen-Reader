#pragma once

#include <array>
#include <string_view>

namespace field::ff5_merged_world {
inline constexpr int map = 19;
inline constexpr int phantom_village = 177;
inline constexpr std::wstring_view village_identifier = L"29:蜃気楼の街";
inline constexpr std::array village_actors{110,1052,1053};
inline constexpr std::array<std::array<int,3>,5> village_layouts{{
    {171,173,175}, {172,174,171}, {173,175,172}, {173,171,173}, {171,172,174},
}};

// The world initializer picks one layout and moves three foot-only actors.
// Each actor keeps its identity and row while its column can change.
inline bool village_pose(int actor, int x, int y)
{
    const int slot = y - 232;
    if (slot < 0 || slot >= int(village_actors.size()) || village_actors[slot] != actor) return false;
    for (const auto& layout : village_layouts)
        if (layout[slot] == x) return true;
    return false;
}

// Immutable editor footprints for foot-only scripts. The bounded native
// movement check has no copy of the worker's per-transport trigger mask.
inline bool static_foot_contact(int x, int y)
{
    return (x == 83 && y == 147) || (x == 171 && y >= 232 && y <= 234);
}
}
