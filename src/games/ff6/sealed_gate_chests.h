#pragma once
#include "../../core/field/baked_map.h"
#include "../../core/field/baked_nav.h"

namespace ffpr::ff6::sealed_gate {
using field::baked_route::Cell;
inline constexpr int bridge_room = 407;
inline constexpr int west_chest = 7, east_chest = 8;
inline constexpr Cell west_cell{1,8,10}, east_cell{1,19,6};
inline constexpr Cell bridge_start{1,8,4}, west_contact{1,8,9}, east_shelf{1,15,4};
inline constexpr int bridge_trigger = 12;

inline std::wstring control_identifier(Cell cell, int entity) {
    const auto* room = field::baked::submap_by_map_id(bridge_room);
    if (!room) return {};
    for (const auto& object : field::baked::grids(*room).objects)
        if (object.type == field::baked::ObjType::Event && object.entity_id() == entity &&
            Cell{object.layer,object.tx,object.ty} == cell)
            return field::baked::object_identifier(object);
    return {};
}

inline int bridge_chest(const field::baked_nav::MapGoal& goal) {
    if (goal.map_id != bridge_room) return -1;
    return (goal.entity_id == west_chest && goal.cell == west_cell) ||
        (goal.entity_id == east_chest && goal.cell == east_cell) ? goal.entity_id : -1;
}

inline bool west_bank(Cell at) {
    return at.layer == 1 && at.x <= 8 && at.y <= 8;
}

inline bool east_bank(Cell at) {
    return at.layer == 1 && at.x >= east_shelf.x && at.y <= east_cell.y;
}
}

namespace ffpr::ff6::story {
// Called by the Pathfinder after it resolves an explicit interaction request.
bool request_sealed_gate_chest(const field::baked_nav::MapGoal& goal, bool walking);
}
