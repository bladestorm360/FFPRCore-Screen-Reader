// The two controls operate the same conveyor. The native action hides both
// controls and the belt blockers. Keep the selected scene through that action.
void prepare_ff6_factory_conveyor(RouteSnapshot& snapshot, PathInfo& path)
{
    const auto& goal = snapshot.goal;
    if (path.success || !game::is(game::Id::FF6) || snapshot.map_id != 397 ||
        goal.map_id != 397 || !goal.storyline || goal.entity_id < 31 || goal.entity_id > 33 ||
        snapshot.state.scenario_value(183) != 0 || !snapshot.submap) return;

    const auto selected = goal;
    const auto kind = snapshot.kind;
    auto previous = std::exchange(snapshot.previous_active, {});
    const auto active = snapshot.active;
    const auto pending = snapshot.pending;
    const auto& objects = baked::grids(*snapshot.submap);
    for (const auto& actor : snapshot.obstacles) {
        if (planning_cancelled()) break;
        const bool upper_control = actor.id == 42 && actor.cell == Cell{1,24,17};
        const bool lower_control = actor.id == 43 && actor.cell == Cell{1,24,18};
        if (actor.type != kObjEntity || !actor.enabled || !actor.applies ||
            (!upper_control && !lower_control)) continue;
        const auto* control = baked_by_entity_id(objects, actor.id, baked::ObjType::Entity,
                                                  actor.cell, actor.raw_name);
        if (!control || baked::str(control->group) != L"entity_default" ||
            baked::object_identifier(*control) != L"移動床で進む") continue;

        snapshot.goal = {397, actor.cell, true, {}, 0, actor.id, actor.raw_name};
        snapshot.goal.object_type = kObjEntity;
        snapshot.kind = TargetKind::Interact;
        PathInfo approach;
        const bool planned = route_to_goal(nullptr, nullptr, snapshot.goal, snapshot.kind, {}, approach);
        snapshot.goal = selected;
        snapshot.kind = kind;
        if (!planned || !approach.success || approach.next_map_id || approach.required_trap ||
            approach.event_on_route || approach.npc_approach || approach.blocking_party >= 0 ||
            approach.walk_phases.empty() || approach.walk_phases.back().arrival_direction < 0) continue;

        auto& end = approach.walk_phases.back();
        end.manual_after = true;
        end.action_after = T(L"Activate the conveyor");
        end.field_action_script = L"sc_e_0389";
        end.arrival_interaction = route_progress::InteractionTarget{actor.cell, actor.id, kObjEntity, true};
        fill_result(*snapshot.submap, approach.walk_phases, approach);
        set_active(snapshot.map_id, selected.cell, selected.map_id, approach.walk_phases, 0);
        snapshot.active.key_approach = true;
        remember_destination(selected, kind, snapshot.name);
        snapshot.pending.incoming_transition.reset();
        snapshot.pending.incoming_trap.reset();
        snapshot.previous_active = std::move(previous);
        path = std::move(approach);
        return;
    }
    snapshot.previous_active = std::move(previous);
    snapshot.active = active;
    snapshot.pending = pending;
}
