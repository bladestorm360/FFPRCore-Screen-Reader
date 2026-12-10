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

constexpr int istory_surface = 19, istory_lamp_room = 484, istory_lamp_entry = 765;
constexpr Cell istory_upper_falls{1,54,42}, istory_lamp{0,12,7};

bool istory_lamp_entrance_goal(const MapGoal& goal, TargetKind kind)
{
    return game::is(game::Id::FF5) && kind == TargetKind::Transition && goal.map_id == istory_surface &&
        goal.entity_id == istory_lamp_entry && goal.cell == istory_upper_falls;
}

void prepare_istory_lamp(RouteSnapshot& snapshot, PathInfo& path)
{
    const auto& selected = snapshot.goal;
    const bool entrance = istory_lamp_entrance_goal(selected,snapshot.kind);
    if (!entrance && (path.success || !game::is(game::Id::FF5) || snapshot.kind != TargetKind::Interact ||
        selected.map_id != istory_lamp_room || selected.entity_id != 21 || selected.cell != istory_lamp)) return;
    const bool surface = snapshot.map_id == istory_surface;
    if (!surface && (snapshot.map_id < 476 || snapshot.map_id > istory_lamp_room)) return;
    path.reason = TF(L"Requires {0}",{T(L"Boko")});
    // The lower dungeon and the Lamp ledge are separate. Give the native
    // prerequisite there and continue once the party reaches the overworld.
    if (!surface) return;

    const auto* world = baked::submap_by_map_id(istory_surface);
    const auto* room = baked::submap_by_map_id(istory_lamp_room);
    if (!world || !room) return;
    const auto& grid = baked::grids(*world);
    // The developer label on actor 765 refers to the Rift. The actor's
    // native script ID instead resolves to the Boko-only B6 entrance.
    const auto native = std::find_if(grid.objects.begin(),grid.objects.end(),[](const auto& object) {
        return object.type == baked::ObjType::Event && object.entity_id() == istory_lamp_entry &&
            object.a == 1228 && object.contains(istory_upper_falls.x,istory_upper_falls.y);
    });
    const auto* arrival = point_in(*room,2,snapshot.state);
    if (native == grid.objects.end() || !arrival || !snapshot.state.active(*world,*native)) return;

    auto approach = snapshot;
    approach.active = {};
    approach.previous_active.reset();
    approach.pending = {};
    PathInfo next;
    std::optional<TrapVisit> crossing;
    if (snapshot.vehicle.id == ff5_boko_lap::mount) {
        auto movement = walk_request(*world,cell_of(*world,snapshot.position,1));
        world_mode(movement);
        const auto live = live_blockers(*world,grid,{istory_upper_falls});
        movement.blocked = live.hard();
        movement.directional = live.directional;
        live.apply_transport(movement);
        movement.live_hazards = movement.live_traps = true;
        movement.hazards = live.triggers;
        movement.traps = live.traps;
        movement.goals = {istory_upper_falls};
        movement.terminal_goal = movement.allow_trap_goal = true;
        const auto route = baked_route::find(movement);
        if (!route.found || route.cells.size() < 2) return;
        Phase leg;
        leg.cells = route.cells;
        leg.movement_transportation_id = ff5_boko_lap::mount;
        fill_result(*world,{leg},next);
        next.next_map_id = istory_lamp_room;
        crossing = TrapVisit{istory_surface,istory_lamp_entry,istory_lamp_room,istory_upper_falls.x,
            istory_upper_falls.y,istory_upper_falls,{arrival->layer,arrival->tx,arrival->ty}};
    } else {
        const auto boko = std::find_if(snapshot.vehicles.begin(),snapshot.vehicles.end(),[](const auto& model) {
            return model.transportation_id == ff5_boko_lap::mount;
        });
        if (boko == snapshot.vehicles.end()) return;
        approach.goal = {istory_surface,cell_of(*world,boko->pos,1),false,{},ff5_boko_lap::mount};
        approach.kind = TargetKind::Spot;
        {
            SnapshotScope scope(approach);
            if (!route_to_goal(nullptr,nullptr,approach.goal,approach.kind,{},next)) return;
        }
        if (!next.success || next.required_trap || next.walk_phases.empty()) return;
        crossing = approach.pending.incoming_transition;
    }
    if (next.next_map_id && !crossing) return;
    set_active(snapshot.map_id,selected.cell,selected.map_id,next.walk_phases,next.next_map_id);
    snapshot.active.key_approach = snapshot.vehicle.id != ff5_boko_lap::mount;
    remember_destination(selected,snapshot.kind,snapshot.name);
    snapshot.pending.incoming_transition = crossing;
    snapshot.pending.incoming_trap.reset();
    path = std::move(next);
}
