#pragma once

#include "baked_router.h"
#include <string_view>

namespace field::ff5_istory_b5 {
inline constexpr int map = 483;
inline constexpr int axe = 5;
inline constexpr int spike_switch = 20;
inline constexpr int drop_flag = 404;
inline constexpr int tablet_room = 484, tablet_actor = 4;
inline constexpr baked_route::Cell tablet{0,12,32};
inline constexpr baked_route::Cell west_drop{1,7,23}, east_drop{1,8,22};

inline bool exit_drop(int game, int map_id, int actor, baked_route::Cell cell)
{
    return game == 5 && map_id == map &&
        ((actor == 22 && cell == east_drop) || (actor == 23 && cell == west_drop));
}

// The hidden TreasureBox records hold the native rewards and flags. The
// scripted actors are the chests the player can actually stand beside.
struct Chest {
    int reward_actor, closed_actor, opened_actor, content;
    baked_route::Cell cell;
    std::wstring_view closed_name, opened_name;
};
inline constexpr Chest chests[] = {
    {3,35,44,183,{1,4,10},L"sc_e_0457",L"sc_e_0457:宝箱開封後"},
    {4,34,43,29,{1,16,8},L"sc_e_0453",L"sc_e_0453:宝箱開封後"}
};

inline const Chest* chest(int game, int map_id, int actor, std::wstring_view name)
{
    if (game != 5 || map_id != map) return nullptr;
    for (const auto& entry : chests) {
        if ((actor == entry.closed_actor && name == entry.closed_name) ||
            (actor == entry.opened_actor && name == entry.opened_name)) return &entry;
    }
    return nullptr;
}

inline int destination_type(int game, int map_id, int actor, std::wstring_view raw)
{
    return static_cast<int>(chest(game,map_id,actor,raw) ?
        baked::ObjType::Entity : baked::ObjType::TreasureBox);
}
}
