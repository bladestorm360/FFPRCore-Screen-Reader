// The actual Falls entrance is on a land pocket reached through the seabed
// cave. Retain the surface entrance as the selected destination.
NautilusJourney ff5_istory_approach(const MapGoal& goal, const SubmersibleMaps& pair)
{
    constexpr int surface=19, seabed=29, cave=620, actor=75;
    constexpr Cell falls{1,56,44}, entrance{1,57,65};
    if(pair.surface!=surface || goal.map_id!=surface || goal.entity_id!=35 || goal.cell!=falls ||
       g_route_snapshot->state.scenario_value(146)!=1) return {};
    const auto* underwater=baked::submap_by_map_id(seabed);
    const auto* doorway=underwater ? baked::world_exit_at(baked::grids(*underwater),actor,
        L"30:海底洞窟",entrance.x,entrance.y,cave) : nullptr;
    if(!doorway || !g_route_snapshot->state.active(*underwater,*doorway) ||
       g_route_snapshot->state.consumed(*underwater,*doorway)) return {};

    MapGoal gateway{seabed,entrance,false,{},0,actor,baked::object_identifier(*doorway)};
    if(planning_map_id()==surface) return ff5_submersible_world_journey(gateway,pair);

    const auto* room=baked::submap_by_map_id(cave);
    const auto* arrival=room ? point_in(*room,doorway->b,g_route_snapshot->state) : nullptr;
    if(!arrival || planning_vehicle().id!=pair.submerged) return {};
    auto approach=*g_route_snapshot;
    approach.goal=gateway;
    approach.kind=TargetKind::Transition;
    approach.active={};
    approach.previous_active.reset();
    approach.pending={};
    PathInfo path;
    {
        SnapshotScope scope(approach);
        if(!route_to_goal(nullptr,nullptr,gateway,approach.kind,{},path)) return {};
    }
    if(!path.success || path.required_trap || (path.next_map_id && path.next_map_id!=cave) ||
       path.walk_phases.empty() || path.walk_phases.back().cells.empty() ||
       path.walk_phases.back().cells.back()!=entrance) return {};

    return {true,cave,path.step_count,actor,entrance,{arrival->layer,arrival->tx,arrival->ty},
            std::move(path.walk_phases)};
}
