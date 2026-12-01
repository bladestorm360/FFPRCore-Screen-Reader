// The last Ronka stair is blocked by a native door. Guide to its ordinary
// switch while keeping the selected Storyline destination across floors.
void prepare_ronka_switch_prefix(RouteSnapshot& snapshot, PathInfo& path)
{
    constexpr int level_four = 304, final_floor = 305;
    constexpr int persistent_level_four = 646, persistent_final_floor = 647;
    constexpr int switch_id = 58, door_id = 78;
    constexpr Cell switch_cell{1,25,31}, door_cell{1,25,38};
    const auto& goal = snapshot.goal;
    const int map = snapshot.map_id;
    const bool interior = (map >= 300 && map <= final_floor) || map == 633 ||
                          map == 639 || map == 640 || map == persistent_level_four ||
                          map == persistent_final_floor;
    // The alternate level-four copy is reached through the return event from
    // below. The usual descent from the airship reaches the original floor.
    if (path.success || !game::is(game::Id::FF5) || !goal.storyline || goal.avoid_other_events ||
        !snapshot.submap || !interior ||
        snapshot.state.scenario_value(72) != 1 || snapshot.state.scenario_value(73) != 0 ||
        (goal.map_id != final_floor && goal.map_id != persistent_final_floor) ||
        goal.entity_id != 1 ||
        snapshot.kind != TargetKind::Interact ||
        !remote_foot_context(*snapshot.submap) || planning_cancelled()) return;

    const int floor = goal.map_id == persistent_final_floor ? persistent_level_four : level_four;
    if (map == floor && std::none_of(snapshot.obstacles.begin(), snapshot.obstacles.end(),
        [&](const auto& actor) {
            return actor.type == kObjEntity && actor.id == door_id && actor.cell == door_cell &&
                   actor.enabled && actor.applies;
        })) return;

    const auto* room = baked::submap_by_map_id(floor);
    if (!room) return;
    const auto& grid = baked::grids(*room);
    const auto* control = baked_by_entity_id(grid, switch_id, baked::ObjType::Entity, switch_cell,
                                             L"sc_e_0228:通路⑳が開く");
    if (!control || control->layer != switch_cell.layer || control->tx != switch_cell.x ||
        control->ty != switch_cell.y || !snapshot.state.active(*room, *control)) return;

    const auto original_goal = goal;
    const auto original_kind = snapshot.kind;
    auto previous = std::exchange(snapshot.previous_active, {});
    auto active = std::exchange(snapshot.active, {});
    auto pending = std::exchange(snapshot.pending, {});
    snapshot.goal = {floor, switch_cell, true, {}, 0, switch_id, baked::object_identifier(*control)};
    snapshot.goal.object_type = static_cast<int>(control->type);
    snapshot.kind = TargetKind::Interact;
    PathInfo approach;
    route_to_goal(nullptr, nullptr, snapshot.goal, snapshot.kind, {}, approach);
    snapshot.goal = original_goal;
    snapshot.kind = original_kind;
    snapshot.previous_active = std::move(previous);
    if (!approach.success || approach.required_trap || approach.walk_phases.empty() ||
        (map != floor && !snapshot.pending.incoming_transition)) {
        snapshot.active = std::move(active);
        snapshot.pending = std::move(pending);
        return;
    }

    if (map == floor && !approach.npc_approach) {
        auto& end = approach.walk_phases.back();
        end.manual_after = true;
        end.action_after = T(L"Examine the switch");
        end.arrival_interaction = route_progress::InteractionTarget{
            switch_cell, switch_id, static_cast<int>(control->type), true};
        fill_result(*snapshot.submap, approach.walk_phases, approach);
        snapshot.active.phases = approach.walk_phases;
    }

    snapshot.active.target = original_goal.cell;
    snapshot.active.goal_map_id = original_goal.map_id;
    snapshot.active.key_approach = true;
    const auto transition = snapshot.pending.incoming_transition;
    remember_destination(original_goal, original_kind, snapshot.name);
    snapshot.pending.incoming_transition = transition;
    path = std::move(approach);
}
