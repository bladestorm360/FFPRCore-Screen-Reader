// Before the Black Chocobo has been released onto the merged world, the native
// village interaction is the only way to start its flight. Each prefix ends at
// a real contact. A new observation owns the next leg after loading or boarding.
void prepare_ff5_phoenix_prefix(RouteSnapshot& snapshot, PathInfo& path)
{
    namespace world = ff5_merged_world;
    constexpr int bird_release = 256 + 21;
    constexpr int bird_actor = 80;
    constexpr auto bird_name = L"sc_e_0277:チョコボに乗る";
    constexpr auto board_script = L"sc_e_0277";
    const bool surface = snapshot.map_id == world::map;
    const bool in_village = snapshot.map_id >= world::phantom_village && snapshot.map_id <= 186;
    if ((path.success && !in_village) || !ff5_phoenix_target(snapshot.goal,snapshot.kind) ||
        snapshot.goal.avoid_other_events || planning_cancelled()) return;
    if (snapshot.vehicle.valid && snapshot.vehicle.id == kFf5BlackChocobo) return;

    if ((!surface && !in_village) || snapshot.state.scenario_value(bird_release) != 0) {
        if (!path.success) path.reason = TF(L"Requires {0}",{T(L"Black Chocobo")});
        return;
    }

    const auto* village = baked::submap_by_map_id(world::phantom_village);
    if (!village) return;
    const auto& village_grid = baked::grids(*village);
    const auto bird = std::find_if(village_grid.objects.begin(),village_grid.objects.end(),[&](const auto& object) {
        return object.type == baked::ObjType::NPC && object.entity_id() == bird_actor &&
            baked::object_identifier(object) == bird_name && snapshot.state.active(*village,object);
    });
    if (bird == village_grid.objects.end()) return;

    PathInfo best;
    Pending onward;
    auto attempt = [&](MapGoal goal, TargetKind kind, const baked::Object* village_exit) {
        auto approach = snapshot;
        approach.goal = std::move(goal);
        approach.kind = kind;
        approach.active = {};
        approach.previous_active.reset();
        approach.pending = {};
        PathInfo leg;
        {
            SnapshotScope scope(approach);
            if (approach.map_id == world::phantom_village) {
                const auto* native = selected_live_npc(approach);
                if (!native) return;
                approach.goal.cell = native->cell;
            }
            if (!route_to_goal(nullptr,nullptr,approach.goal,kind,{},leg)) return;
        }
        if (!leg.success || leg.required_trap || leg.npc_approach || leg.walk_phases.empty() ||
            leg.walk_phases.back().cells.empty() || (best.success && best.step_count <= leg.step_count)) return;
        auto& terminal = leg.walk_phases.back();
        if (village_exit) {
            const auto end = terminal.cells.back();
            const auto* arrival = point_in(*village,village_exit->b,snapshot.state);
            if (leg.next_map_id || end != approach.goal.cell || !arrival) return;
            approach.pending.incoming_transition = TrapVisit{world::map,village_exit->entity_id(),
                world::phantom_village,end.x,end.y,end,{arrival->layer,arrival->tx,arrival->ty}};
            leg.next_map_id = world::phantom_village;
            const auto map_token = L"" + std::to_wstring(world::phantom_village) + L"";
            terminal.action_after = TF(L"take the exit to {0}",{map_token});
        } else if (!leg.next_map_id) {
            if (snapshot.map_id != world::phantom_village || terminal.arrival_direction < 0) return;
            terminal.arrival_interaction = route_progress::InteractionTarget{
                approach.goal.cell,bird_actor,int(baked::ObjType::NPC),true};
            terminal.action_after = TF(L"Talk to {0}.",{T(L"Black Chocobo")});
            terminal.manual_after = true;
            terminal.field_action_script = board_script;
            leg.next_map_id = world::map;
            leg.verify_interaction_on_arrival = true;
        }
        fill_result(*snapshot.submap,leg.walk_phases,leg);
        onward = std::move(approach.pending);
        best = std::move(leg);
    };

    if (surface) {
        const auto& grid = baked::grids(*snapshot.submap);
        for (const auto& actor : snapshot.obstacles) {
            if (planning_cancelled()) return;
            if (!actor.trigger || !world::village_pose(actor.id,actor.cell.x,actor.cell.y)) continue;
            const auto* exit = baked::world_exit_at(grid,actor.id,actor.raw_name,actor.cell.x,actor.cell.y,world::phantom_village);
            if (!exit) continue;
            attempt({world::map,{1,actor.cell.x,actor.cell.y},false,{},0,actor.id,actor.raw_name},
                    TargetKind::Transition,exit);
        }
    } else {
        attempt({world::phantom_village,{bird->layer,bird->tx,bird->ty},false,{},0,bird_actor,bird_name},
                TargetKind::Interact,nullptr);
    }
    if (!best.success) return;
    set_active(snapshot.map_id,snapshot.goal.cell,snapshot.goal.map_id,best.walk_phases,best.next_map_id);
    snapshot.active.key_approach = true;
    remember_destination(snapshot.goal,snapshot.kind,snapshot.name);
    snapshot.pending.incoming_transition = std::move(onward.incoming_transition);
    snapshot.pending.incoming_trap = std::move(onward.incoming_trap);
    path = std::move(best);
}
