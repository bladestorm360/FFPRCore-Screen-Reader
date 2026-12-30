#pragma once
#include "../../core/field/baked_map.h"
#include "../../core/field/baked_nav.h"

namespace ffpr::ff6::floating_continent {
inline constexpr int first_map = 431, save_room = 432, escape_map = 631, area = 58;
inline constexpr int switch_chest = 8, escape_chest = 10, escape_started = 292;
inline constexpr int escape_waiting = 296;
inline constexpr auto escape_cut_off = L"The collapse has cut off this chest.";
inline constexpr auto escape_onward = L"Continue through the escape route to reach this chest.";
inline constexpr auto switch_route = L"Passage switches required.";

inline bool continent(int map) { return map == first_map || map == escape_map; }
inline bool region(int map) { return continent(map) || map == save_room; }
inline bool chest_actor(int map, int actor) {
    return continent(map) && (actor == switch_chest || actor == escape_chest);
}
inline bool passage_switch(int map, int actor) {
    return continent(map) && (actor == 135 || actor == 96 || actor == 87 || actor == 80);
}
inline int selected_chest(const field::baked_nav::MapGoal& goal)
{
    // Both map IDs share the native treasure actors. The scanned position
    // comes from the live transform and can differ from the authored anchor.
    return chest_actor(goal.map_id, goal.entity_id) &&
        goal.object_type == int(field::baked::ObjType::TreasureBox) ? goal.entity_id : 0;
}
}

namespace ffpr::ff6::story {
bool request_floating_continent_chest(const field::baked_nav::MapGoal& goal, bool walking);
}
