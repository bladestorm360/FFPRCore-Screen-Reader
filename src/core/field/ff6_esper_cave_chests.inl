namespace esper_cave_chests {
bool selected(const RouteSnapshot& snapshot)
{
    const auto& goal = snapshot.goal;
    return game::is(game::Id::FF6) && snapshot.kind == TargetKind::Interact &&
        snapshot.map_id >= 422 && snapshot.map_id <= 430 &&
        goal.object_type == int(baked::ObjType::TreasureBox) &&
        ((goal.map_id == 423 && goal.entity_id == 8 && goal.cell == Cell{1,14,9}) ||
         (goal.map_id == 427 && goal.entity_id == 4 && goal.cell == Cell{1,18,9}) ||
         (goal.map_id == 428 && goal.entity_id == 4 && goal.cell == Cell{1,41,34}));
}

struct Contact {
    int receipt, map, id;
    std::wstring_view script, instruction;
};
constexpr Contact statues{279, 425, 10, L"sc_e_0546", L"Continue into the statue scene."};
constexpr Contact battle{280, 425, 2, L"sc_e_0547", L"Complete the battle to open the cave pits."};
constexpr Contact sightings[]{
    {278, 424, 19, L"sc_e_0542", L"Continue through the cave scene."},
    {277, 422, 12, L"sc_e_0541", L"Continue through the cave scene."},
};

bool approach(RouteSnapshot& snapshot, const Contact& next, PathInfo& path)
{
    const auto* floor = baked::submap_by_map_id(next.map);
    if (!floor || snapshot.state.scenario_value(next.receipt) != 0 || planning_cancelled()) return false;
    const auto& objects = baked::grids(*floor).objects;
    const auto found = std::find_if(objects.begin(), objects.end(), [&](const auto& object) {
        return object.type == baked::ObjType::Event && object.entity_id() == next.id &&
            snapshot.state.active(*floor, object) && !snapshot.state.consumed(*floor, object);
    });
    if (found == objects.end()) return false;

    const auto object = snapshot.state.effective(*floor, *found);
    MapGoal contact{next.map, {object.layer,object.tx,object.ty}, false, {}, 0,
                    next.id, baked::object_identifier(*found)};
    contact.object_type = int(baked::ObjType::Event);
    contact.avoid_other_events = true;
    contact.allow_scripted_crossings = true;
    const auto chest = std::exchange(snapshot.goal, contact);
    const auto kind = std::exchange(snapshot.kind, TargetKind::Spot);
    const auto previous = std::exchange(snapshot.previous_active, {});
    // Keep prior crossing receipts under the internal target while proving
    // this leg. All published navigation still owns the selected chest.
    if (snapshot.pending.valid) snapshot.pending.goal = contact;
    PathInfo prefix;
    route_to_goal(nullptr, nullptr, contact, TargetKind::Spot, snapshot.name, prefix);
    snapshot.goal = chest;
    snapshot.kind = kind;
    snapshot.previous_active = previous;
    if (!prefix.success || prefix.blocking_party >= 0 || prefix.walk_phases.empty()) return false;

    auto& end = prefix.walk_phases.back();
    const bool waiting = prefix.npc_approach;
    if (waiting && !end.wait_for_npc) return false;
    prefix.reason = waiting ? T(L"Wait for the path to clear.") : T(next.instruction);
    // The moving actor can still occupy the passage after the sighting
    // returns control. Keep the native obstacle wait as the next walking
    // phase. Only the actual scene contact can carry the script handoff.
    if (waiting) {
        end.action_after = prefix.reason;
    } else if (!prefix.next_map_id) {
        end.manual_after = true;
        end.field_action_script = next.script;
        end.action_after = T(next.instruction);
    }
    if (waiting || prefix.next_map_id) {
        snapshot.pending.goal = chest;
        snapshot.pending.kind = kind;
    } else {
        remember_destination(chest, kind, snapshot.name);
    }
    if (!prefix.next_map_id) fill_result(*snapshot.submap, prefix.walk_phases, prefix);
    prefix.event_on_route = true;
    set_active(snapshot.map_id, chest.cell, chest.map_id, prefix.walk_phases, prefix.next_map_id);
    snapshot.active.key_approach = true;
    snapshot.active.npc_approach = waiting;
    path = std::move(prefix);
    return true;
}

void plan(RouteSnapshot& snapshot, PathInfo& path)
{
    // The bridge controls and falls are actual route edges. Keep the useful
    // direct approach whenever the current cave state/position permits it.
    snapshot.goal.allow_scripted_crossings = true;
    snapshot.goal.avoid_other_events = true;
    const auto pending = snapshot.pending;
    route_to_goal(nullptr, nullptr, snapshot.goal, snapshot.kind, snapshot.name, path);
    if (path.success || planning_cancelled()) return;

    // The statue scene exposes the battle contact; the battle exposes the
    // return pits. Route to a sighting only if it blocks the forward walk.
    const auto won = snapshot.state.scenario_value(battle.receipt);
    const auto heard = snapshot.state.scenario_value(statues.receipt);
    if (won == 0 && heard) {
        snapshot.pending = pending;
        if (approach(snapshot, *heard ? battle : statues, path)) return;
    }
    for (const auto& sighting : sightings) {
        snapshot.pending = pending;
        if (approach(snapshot, sighting, path)) return;
    }
    invalidate_active();
    clear_pending();
    if (!won || !heard) path.reason = T(L"Navigation data is loading");
}
} // namespace esper_cave_chests
