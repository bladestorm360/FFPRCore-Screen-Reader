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

bool prepare_istory_spike_hazard(RouteSnapshot& snapshot, PathInfo& path)
{
    using namespace ff5_istory_b5;
    if (!game::is(game::Id::FF5) || snapshot.map_id < 476 || snapshot.map_id > map ||
        snapshot.state.scenario_value(drop_flag) != 0) return false;
    const auto& selected = snapshot.goal;
    const bool tablet_goal = snapshot.kind == TargetKind::Interact && selected.map_id == tablet_room &&
        selected.entity_id == tablet_actor && selected.cell == tablet;
    const bool drop_goal = snapshot.kind == TargetKind::Transition &&
        exit_drop(5,selected.map_id,selected.entity_id,selected.cell);
    if (!tablet_goal && !drop_goal) return false;

    const auto* floor = baked::submap_by_map_id(map);
    if (!floor) return false;
    const auto& grid = baked::grids(*floor);
    auto walk = walk_request(*floor,cell_of(*snapshot.submap,snapshot.position,snapshot.layer));
    walk.goals_open = false;
    baked_route::Goals approach;
    approach.face = true;
    for (const auto& hole : {east_drop,west_drop}) {
        if (drop_goal && selected.cell != hole) continue;
        approach.faced.push_back(hole);
        for (const auto& [dx,dy] : {std::pair{0,-1},std::pair{1,0},std::pair{0,1},std::pair{-1,0}}) {
            const Cell at{hole.layer,hole.x+dx,hole.y+dy};
            if (baked_route::open(walk,grid,at) && !baked_route::terminal_transition(walk,grid,at))
                approach.cells.push_back(at);
        }
    }
    if (approach.cells.empty()) return false;
    if (snapshot.map_id != map) {
        // Keep the selected tablet or exit across the native floor arrival.
        // The actual B5 state owns the view of the spikes after the drop.
        MapGoal edge{map,approach.cells.front(),true,approach.cells};
        if (!route_to_goal(nullptr,nullptr,edge,TargetKind::Spot,snapshot.name,path) ||
            !path.success || !path.next_map_id || !snapshot.pending.valid) return false;
        snapshot.pending.goal = selected;
        snapshot.pending.kind = snapshot.kind;
        snapshot.active.target = selected.cell;
        snapshot.active.goal_map_id = selected.map_id;
        return true;
    }

    // The powered spike actors are real obstacles and the drops are hidden.
    // Directions end beside the hazard without inventing a floor transition.
    const auto live = live_blockers(*floor,grid,{});
    walk.goals = approach.cells;
    walk.blocked = live.hard();
    walk.directional = live.directional;
    walk.live_hazards = walk.live_traps = true;
    walk.hazards = live.triggers;
    walk.traps = live.traps;
    live.apply_transport(walk);
    const auto route = baked_route::find(walk);
    path.reason = T(L"Raised spikes cover the holes.");
    if (!route.found) {
        invalidate_active();
        clear_pending();
        return true;
    }
    Phase phase;
    phase.cells = route.cells;
    annotate_facing(phase,approach);
    phase.action_after = phase.arrival_facing;
    phase.arrival_facing.clear();
    phase.manual_after = true;
    fill_result(*floor,{phase},path);
    path.warning = path.reason;
    remember_destination(selected,snapshot.kind,snapshot.name);
    set_active(map,selected.cell,selected.map_id,path.walk_phases,0);
    snapshot.active.key_approach = true;
    return true;
}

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
        leg.action_after = T(L"take the exit");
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
