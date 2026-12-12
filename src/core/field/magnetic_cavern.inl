// The Black Chocobo leaves from its Chocobo Village NPC interaction and returns there
// when dismounted. It is not a parked aircraft that a surface snapshot can
// offer to the normal vehicle planner. Keep the cavern selected across the
// forest entrance and the mount's scripted return to the world.
void prepare_magnetic_cavern_prefix(RouteSnapshot& snapshot, PathInfo& path)
{
    constexpr int forest_id = 160, black_chocobo_transport = 7;
    if (path.success || snapshot.goal.avoid_other_events ||
        !magnetic_cavern_target(snapshot.goal, snapshot.kind) ||
        (snapshot.vehicle.valid && snapshot.vehicle.id == black_chocobo_transport)) return;

    const bool entering = snapshot.map_id == 1;
    const auto& map = *snapshot.submap;
    const auto& objects = baked::grids(map).objects;
    PathInfo best;
    std::optional<TrapVisit> arrival;
    const auto talk = TF(L"Talk to {0}.", {T(L"Black Chocobo")});
    for (const auto& object : objects) {
        if (planning_cancelled()) return;
        const int id = object.entity_id();
        if (entering ? (object.type != baked::ObjType::GotoMap || id != 82 || object.a != forest_id)
                     : (object.type != baked::ObjType::NPC || (id != 12 && id != 14))) continue;
        if (!snapshot.state.active(map, object)) continue;

        auto approach = snapshot;
        approach.active = {};
        approach.previous_active.reset();
        approach.pending = {};
        const Cell target{object.layer, object.tx, object.ty};
        const auto raw = baked::object_identifier(object);
        approach.goal = {snapshot.map_id, target, !entering, {}, 0, entering ? -1 : id, raw};
        approach.kind = entering ? TargetKind::Transition : TargetKind::Interact;
        PathInfo route;
        {
            SnapshotScope scope(approach);
            if (!entering) {
                const auto* actor = selected_live_npc(approach);
                if (!actor) continue;
                approach.goal.cell = actor->cell;
            }
            route_to_goal(nullptr, nullptr, approach.goal, approach.kind, approach.name, route);
        }
        if (!route.success || route.next_map_id || route.required_trap || route.npc_approach || route.walk_phases.empty() ||
            (best.success && best.step_count <= route.step_count)) continue;

        auto& phase = route.walk_phases.back();
        if (phase.cells.empty()) continue;
        if (entering) {
            const auto end = phase.cells.back();
            if (!object.contains(end.x, end.y)) continue;
            const auto* forest = baked::submap_by_map_id(forest_id);
            const auto* point = forest ? point_in(*forest, object.b, snapshot.state) : nullptr;
            if (!point) continue;
            arrival = TrapVisit{snapshot.map_id, id, forest_id, object.tx, object.ty, end,
                {point->layer, point->tx, point->ty}};
        } else if (phase.arrival_direction >= 0) {
            phase.arrival_interaction = route_progress::InteractionTarget{approach.goal.cell, id, int(object.type), true};
        }
        if (phase.action_after.empty()) phase.action_after = talk;
        phase.manual_after = true;
        best = std::move(route);
    }
    if (!best.success) return;

    path = {};
    fill_result(map, best.walk_phases, path);
    if (best.walk_phases.back().action_after == talk) {
        auto brief_phases = best.walk_phases;
        brief_phases.back().action_after.clear();
        path.description = path.step_count ? describe_phases(brief_phases, false, &map) + L", " + talk : talk;
    }
    path.event_on_route = best.event_on_route;
    path.verify_interaction_on_arrival = !entering;
    path.next_map_id = entering ? forest_id : 1;
    set_active(snapshot.map_id, snapshot.goal.cell, snapshot.goal.map_id, best.walk_phases, path.next_map_id);
    snapshot.active.key_approach = true;
    remember_destination(snapshot.goal, snapshot.kind, snapshot.name);
    snapshot.pending.incoming_trap.reset();
    snapshot.pending.incoming_transition = std::move(arrival);
}

void finish_magnetic_cavern_return_at_boarding(RouteSnapshot& snapshot, PathInfo& path)
{
    if (!game::is(game::Id::FF4) || snapshot.map_id != 1 || !snapshot.goal.storyline ||
        !path.success || !path.next_map_id || snapshot.state.scenario_value(98) != 1 ||
        snapshot.state.scenario_value(38) != 0) return;
    const auto& goal = snapshot.goal;
    if (!((goal.map_id == 100 && goal.entity_id == 10) || (goal.map_id == 98 && goal.entity_id == 36))) return;

    // Model 7 invokes sc_bchoco_0001 when boarded in the world. Keep the
    // measured foot approach. The game flies back to the forest and restores
    // control there, so later directions need the actual return position.
    const auto& phases = path.walk_phases;
    const auto boarding = std::find_if(phases.begin(), phases.end(), [](const Phase& phase) {
        return phase.vehicle_before == route_progress::VehicleAction::ConfirmBoard &&
            phase.transportation_id == 7 && !phase.action_before.empty();
    });
    if (boarding == phases.end() || boarding == phases.begin() || !boarding->action_cell) return;
    const auto& foot = *std::prev(boarding);
    if (foot.cells.empty() || foot.cells.back() != *boarding->action_cell || foot.manual_after ||
        foot.movement_transportation_id != 0) return;
    std::vector<Phase> approach(phases.begin(), boarding);
    approach.back().arrival_direction = boarding->vehicle_direction;
    approach.back().action_after = boarding->action_before;
    approach.back().manual_after = true;
    const auto& map = *snapshot.submap;
    const auto live = live_blockers(map, baked::grids(map), {});
    path = {};
    fill_result(map, approach, path);
    path.event_on_route = event_on_route(approach.back().cells, live.triggers);
    set_active(snapshot.map_id, goal.cell, goal.map_id, approach, 0);
    snapshot.active.key_approach = true;
    remember_destination(goal, snapshot.kind, snapshot.name);
    snapshot.pending.incoming_trap.reset();
    snapshot.pending.incoming_transition.reset();
}
