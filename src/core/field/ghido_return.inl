// On the return from Ghido, the southwest passage into the stone chamber
// puts the stone in its southwest chest. The center door leads back to the
// submarine. Stop at each native choice and replan from the new door state.
void prepare_ghido_return(RouteSnapshot& snapshot, PathInfo& path)
{
    constexpr int chamber = 371;
    const auto& goal = snapshot.goal;
    const bool departure = goal.map_id == 369 || goal.map_id == 618 || goal.map_id == 619 ||
        (goal.map_id == 370 && goal.cell == Cell{0,18,5});
    if (path.success || !departure || snapshot.map_id < 370 || snapshot.map_id > 375 ||
        !game::is(game::Id::FF5) || goal.transportation_id || planning_cancelled() ||
        path.reason != T(L"Story gated") || snapshot.state.scenario_value(117) != 1) return;

    MapGoal prerequisite;
    prerequisite.map_id = chamber;
    prerequisite.cell = {0,9,13};
    prerequisite.avoid_other_events = prerequisite.allow_scripted_crossings = true;
    const bool in_chamber = snapshot.map_id == chamber;
    bool carrying = false;
    if (in_chamber) {
        constexpr std::array chest_ids{30,29,28,31,32};
        constexpr std::array chest_cells{Cell{0,7,9}, Cell{0,11,9}, Cell{0,9,11}, Cell{0,7,13}, Cell{0,11,13}};
        constexpr size_t center = 2;
        std::optional<size_t> stone;
        for (size_t i = 0; i <= chest_ids.size(); ++i) {
            const auto value = snapshot.state.scenario_value(174 + i);
            if (!value || (*value != 0 && *value != 1)) return;
            if (*value != (i == center ? 0 : 1)) continue;
            if (stone) return; // Exactly one chest or the party can hold the stone.
            stone = i;
        }
        if (!stone || *stone == center) return;
        carrying = *stone == chest_ids.size();
        const size_t target = carrying ? center : *stone;
        const auto& objects = baked::grids(*snapshot.submap).objects;
        const auto chest = std::find_if(objects.begin(), objects.end(), [&](const auto& entry) {
            return entry.type == baked::ObjType::Entity && entry.entity_id() == chest_ids[target] &&
                Cell{entry.layer, entry.tx, entry.ty} == chest_cells[target];
        });
        if (chest == objects.end() || !snapshot.state.active(*snapshot.submap, *chest)) return;
        prerequisite.examine = true;
        prerequisite.cell = chest_cells[target];
        prerequisite.entity_id = chest->entity_id();
        prerequisite.raw_name = baked::object_identifier(*chest);
        prerequisite.object_type = static_cast<int>(chest->type);
    }

    const auto discard = [] { invalidate_active(); clear_pending(); };
    PathInfo prefix;
    if (!route_to_goal(nullptr, nullptr, prerequisite, in_chamber ? TargetKind::Interact : TargetKind::Spot, {}, prefix) ||
        !prefix.success || prefix.required_trap || prefix.npc_approach || prefix.blocking_party >= 0 ||
        prefix.walk_phases.empty()) {
        discard();
        return;
    }
    if (in_chamber) {
        auto& last = prefix.walk_phases.back();
        if (prefix.next_map_id || last.cells.empty() || last.arrival_direction < 0) {
            discard();
            return;
        }
        last.action_after = T(carrying ? L"Place the stone in the center chest and choose Yes." : L"Take the stone and choose Yes.");
        last.manual_after = true;
        last.arrival_interaction = route_progress::InteractionTarget{
            prerequisite.cell, prerequisite.entity_id, prerequisite.object_type, true};
        fill_result(*snapshot.submap, prefix.walk_phases, prefix);
        prefix.reason = T(L"Stone must be moved");
        remember_destination(goal, snapshot.kind, snapshot.name);
    } else {
        if (!prefix.next_map_id || !snapshot.pending.incoming_transition) {
            discard();
            return;
        }
        // Keep the real first transfer but resume toward the original destination.
        snapshot.pending.goal = goal;
        snapshot.pending.kind = snapshot.kind;
        snapshot.pending.name = snapshot.name;
    }
    set_active(snapshot.map_id, goal.cell, goal.map_id, prefix.walk_phases, prefix.next_map_id);
    snapshot.active.key_approach = true;
    path = std::move(prefix);
}
