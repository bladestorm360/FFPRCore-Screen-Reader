#pragma once
#include "../../core/field/baked_map.h"
#include "../../core/field/baked_nav.h"

namespace ffpr::ff6::sealed_gate {
using field::baked_route::Cell;
inline constexpr int bridge_room = 407;
inline constexpr bool cave_room(int map) {return map>=405&&map<=411;}
inline constexpr int west_chest = 7, east_chest = 8;
inline constexpr Cell west_cell{1,8,10}, east_cell{1,19,6};
inline constexpr Cell bridge_start{1,8,4}, west_contact{1,8,9}, east_shelf{1,15,4};
inline constexpr Cell west_chest_shelf{1,9,9}; // stable in both phases beside the timed contact
inline constexpr Cell north_exit{1,6,1}, south_exit{1,18,15};
inline constexpr int bridge_trigger = 12;
inline constexpr int gate_room = 411, gate_scene = 225;
inline constexpr int gate_approach = 5, blocked_gate = 9;
inline bool gate_trigger(int map, int entity, int type) {
    return map == gate_room && entity == gate_approach && type == int(field::baked::ObjType::Event);
}
inline bool gate_barrier(int map, int entity, int type) {
    return map == gate_room && entity >= 8 && entity <= 10 && type == int(field::baked::ObjType::Entity);
}
inline int bridge_exit(const field::baked_nav::MapGoal& goal) {
    if(goal.map_id!=bridge_room)return 0;
    if(goal.entity_id==2&&goal.cell==north_exit)return 2;
    if(goal.entity_id==3&&goal.cell==south_exit)return 3;
    return 0;
}
struct CaveChest {int map;int entity;Cell cell;};
// Indexed by the native treasure receipts 132 through 145.
inline constexpr CaveChest chests[]{
    {405,6,{1,17,14}}, {406,6,{1,7,20}},
    {407,7,west_cell}, {407,8,east_cell},
    {408,31,{2,16,23}}, {408,13,{1,34,11}}, {408,33,{2,58,30}},
    {408,15,{1,75,23}}, {408,17,{1,100,6}}, {409,5,{1,12,10}},
    {410,7,{1,6,11}}, {410,8,{1,7,9}}, {410,9,{1,9,7}}, {410,10,{1,10,7}}
};
inline constexpr int first_receipt=132;
inline int chest_receipt(const field::baked_nav::MapGoal& goal) {
    for(size_t i=0;i<std::size(chests);++i) {
        const auto& chest=chests[i];
        if(chest.map==goal.map_id&&chest.entity==goal.entity_id&&chest.cell==goal.cell)
            return first_receipt+static_cast<int>(i);
    }
    return -1;
}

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
bool request_sealed_gate_exit(const field::baked_nav::MapGoal& goal, bool walking);
}
