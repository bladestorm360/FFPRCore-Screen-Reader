#pragma once
#include "baked_router.h"
#include <array>

namespace field::ff5_boko_lap {
constexpr int world = 19;
constexpr int mount = 9;
constexpr int layout_flag = 448;
constexpr int airship_recovered = 139;
constexpr int reward_received = 246;
constexpr int coast_ready = 999;
constexpr int activation_flag(int layout) { return layout ? 443 : 432; }
struct Checkpoint {
    int entity;
    baked_route::Cell at;
    std::wstring_view script;
};
// Native placement from the merged-world initializer in both quest layouts.
inline constexpr std::array<Checkpoint, 4> checkpoints{{
    {1006,{1,121,90},L"sc_e_0278_1"}, {1004,{1,186,127},L"sc_e_0278_2"},
    {1005,{1,190,228},L"sc_e_0278_3"}, {1003,{1,103,192},L"sc_e_0278_4"}
}};
inline const Checkpoint* checkpoint(int map, int entity)
{
    if (map != world) return nullptr;
    for (const auto& checkpoint : checkpoints)
        if (checkpoint.entity == entity) return &checkpoint;
    return nullptr;
}
inline bool checkpoint(int map, int entity, const baked_route::Cell& cell)
{
    const auto* marker = checkpoint(map,entity);
    return marker && marker->at == cell;
}
inline const Checkpoint* source(int map, const baked::Object& actor)
{
    if (map != world || actor.type != baked::ObjType::Event ||
        baked::str(actor.group) != L"ev_e_0278") return nullptr;
    return checkpoint(map,actor.entity_id());
}
}
