namespace sealed_gate_chest_routes {
using namespace ffpr::ff6::sealed_gate;

bool plan(RouteSnapshot& snapshot, PathInfo& path) {
    const auto& selected = snapshot.goal;
    const int chest = bridge_chest(selected);
    if (!game::is(game::Id::FF6) || snapshot.kind != TargetKind::Interact ||
        chest < 0 || selected.avoid_other_events ||
        snapshot.map_id < 405 || snapshot.map_id > bridge_room) return false;

    const auto opened = snapshot.state.treasure_value(chest == west_chest ? 134 : 135);
    if (opened && *opened) {
        invalidate_active();
        clear_pending();
        path.reason = T(L"Destination is no longer available");
        return true;
    }
    if (snapshot.map_id != bridge_room) {
        if (native_passages::plan_transfer(snapshot, path, snapshot.map_id == 405
            ? native_passages::Transfer{406, {1,9,7}, 4}
            : native_passages::Transfer{bridge_room, {1,6,3}, 2})) return true;
        invalidate_active();
        path.reason = T(L"No safe route found");
        return true;
    }

    const Cell at = cell_of(*snapshot.submap, snapshot.position, snapshot.layer);
    if (chest == east_chest && east_bank(at)) return false;

    const auto mode = snapshot.state.local_value(bridge_room, 1);
    const auto phase = snapshot.state.local_value(bridge_room, 2);
    if (chest == west_chest && at == west_contact && mode == 1 && phase == 0) {
        invalidate_active();
        path.reason = T(L"Face south, open the treasure chest, then step east immediately.");
        return true;
    }

    const auto guide = T(L"Use the Puzzle Guide for the timed bridge crossing.");
    if (west_bank(at) && mode && at != bridge_start) {
        // The control is a step event. The preceding bank is safe in both
        // timer phases, so only offer ordinary Autowalk as far as that control.
        MapGoal start;
        start.map_id = bridge_room;
        start.cell = bridge_start;
        start.entity_id = bridge_trigger;
        start.raw_name = control_identifier(bridge_start, bridge_trigger);
        start.prefer_cardinal = true;
        const native_passages::Action control{bridge_start, bridge_trigger, L"", false};
        if (!start.raw_name.empty() &&
            native_passages::plan_leg(snapshot, path, std::move(start), TargetKind::Infer, &control)) {
            auto& phases = snapshot.active.phases;
            phases.back().action_after = *mode == 1 ? guide
                : T(L"Step on the bridge control, then use the Puzzle Guide.");
            fill_result(*snapshot.submap, phases, path);
            return true;
        }
    }
    invalidate_active();
    remember_destination(selected, snapshot.kind, snapshot.name);
    snapshot.pending.incoming_transition.reset();
    snapshot.pending.incoming_trap.reset();
    path.reason = guide;
    return true;
}

void describe_passage(const RouteSnapshot& snapshot, PathInfo& path) {
    // The cave's collision groups are bridge positions, stairs and controls.
    // A gate-free proof removes all of them and cannot identify a story lock.
    if (path.success || !game::is(game::Id::FF6) || snapshot.kind != TargetKind::Interact ||
        snapshot.map_id < 405 || snapshot.map_id > 411 ||
        snapshot.goal.map_id < 405 || snapshot.goal.map_id > 410 ||
        path.reason != T(L"Story gated")) return;
    const auto* room = baked::submap_by_map_id(snapshot.goal.map_id);
    if (!room) return;
    if (baked_by_entity_id(baked::grids(*room), snapshot.goal.entity_id,
        baked::ObjType::TreasureBox, snapshot.goal.cell, snapshot.goal.raw_name))
        path.reason = T(L"Use the Puzzle Guide to open the passage.");
}
}
