#pragma once
#include "../../core/field/baked_map.h"
#include "../../core/field/baked_nav.h"
#include "../../core/modtext.h"

namespace ffpr::ff6::floating_continent {
inline constexpr int first_map = 431, save_room = 432, escape_map = 631, area = 58;
inline constexpr int switch_chest = 8, escape_chest = 10, escape_started = 292;
inline constexpr auto escape_only = L"Available during the timed escape.";
inline constexpr auto escape_cut_off = L"The collapse has cut off this chest.";
inline constexpr auto escape_onward = L"Continue through the escape route to reach this chest.";
inline constexpr auto switch_route = L"Passage switches required.";

inline bool continent(int map) { return map == first_map || map == escape_map; }
inline bool region(int map) { return continent(map) || map == save_room; }
inline bool chest_actor(int map, int actor) {
    return continent(map) && (actor == switch_chest || actor == escape_chest);
}
inline std::wstring timed_escape_gate() {
    return modtext::T(L"Story gated") + L". " + modtext::T(escape_only);
}

inline int selected_chest(const field::baked_nav::MapGoal& goal)
{
    using field::baked_route::Cell;
    if (!chest_actor(goal.map_id, goal.entity_id) || goal.object_type != int(field::baked::ObjType::TreasureBox)) return 0;
    if (goal.entity_id == switch_chest && goal.cell == Cell{2,98,40}) return switch_chest;
    if (goal.entity_id == escape_chest && goal.cell == Cell{2,103,21}) return escape_chest;
    return 0;
}
}

namespace ffpr::ff6::story {
bool request_floating_continent_chest(const field::baked_nav::MapGoal& goal, bool walking);
}
