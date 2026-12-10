namespace pyramid_passages {
struct Action {
    Cell cell;
    int entity;
    const wchar_t* script;
    bool examine;
    const wchar_t* raw_name = nullptr;
};

struct Transfer {
    int map;
    Cell arrival;
    int entity;
    bool fall = false;
};

// Prove the immediate leg using the same owned route planner as ordinary
// directions. Retain the selected goal and the exact native transition.
bool plan_leg(RouteSnapshot& snapshot, PathInfo& path, MapGoal leg, TargetKind kind,
              const Action* action = nullptr, const Transfer* transfer = nullptr)
{
    if (planning_cancelled()) return false;
    leg.avoid_other_events = leg.allow_scripted_crossings = true;
    const auto selected = snapshot.goal;
    const auto selected_kind = snapshot.kind;
    auto prior_route = std::move(snapshot.active);
    auto prior_pending = std::move(snapshot.pending);
    snapshot.active = {};
    snapshot.pending = {};
    snapshot.goal = leg;
    snapshot.kind = kind;
    PathInfo approach;
    route_to_goal(nullptr, nullptr, leg, kind, {}, approach);
    snapshot.goal = selected;
    snapshot.kind = selected_kind;

    const auto receipt = transfer && transfer->fall
        ? snapshot.pending.incoming_trap : snapshot.pending.incoming_transition;
    const auto* terminal = approach.walk_phases.empty() ? nullptr : &approach.walk_phases.back();
    const bool fits = transfer
        ? approach.next_map_id == transfer->map && receipt &&
            receipt->map_id == snapshot.map_id && receipt->entity_id == transfer->entity &&
            receipt->arrival == transfer->arrival && approach.required_trap == transfer->fall
        : action && terminal && !approach.next_map_id && !approach.required_trap &&
            (action->examine ? terminal->arrival_direction >= 0 :
                (!terminal->cells.empty() && terminal->cells.back() == action->cell));
    if (!fits || !approach.success || approach.event_on_route || approach.npc_approach ||
        approach.blocking_party >= 0 || !terminal || planning_cancelled()) {
        snapshot.active = std::move(prior_route);
        snapshot.pending = std::move(prior_pending);
        return false;
    }
    auto& last = approach.walk_phases.back();
    if (action) {
        last.action_after = T(action->examine ? L"Operate the switch." :
            L"Cross this trigger, then request guidance again.");
        last.manual_after = true;
        last.field_action_script = action->script;
        if (action->examine)
            last.arrival_interaction = route_progress::InteractionTarget{
                action->cell, action->entity, leg.object_type, true};
    } else if (!transfer->fall) {
        // The scripted stair into the side room goes to a fixed adjacent
        // floor. Announce it as an exit, including the destination name.
        const auto map_token = L"\uE000" + std::to_wstring(transfer->map) + L"\uE001";
        last.action_after = TF(L"take the exit to {0}", {map_token});
    }
    fill_result(*snapshot.submap, approach.walk_phases, approach);
    snapshot.pending = std::move(prior_pending);
    remember_destination(selected, selected_kind, snapshot.name);
    snapshot.pending.incoming_trap = transfer && transfer->fall ? receipt : std::nullopt;
    snapshot.pending.incoming_transition = transfer && !transfer->fall ? receipt : std::nullopt;
    set_active(snapshot.map_id, selected.cell, selected.map_id, approach.walk_phases, approach.next_map_id);
    snapshot.active.key_approach = true;
    snapshot.active.requires_trap = approach.required_trap;
    path = std::move(approach);
    return true;
}

bool plan_action(RouteSnapshot& snapshot, PathInfo& path, const Action& action)
{
    const auto type = action.examine ? baked::ObjType::Entity : baked::ObjType::Event;
    const auto& objects = baked::grids(*snapshot.submap).objects;
    const auto contact = std::find_if(objects.begin(), objects.end(), [&](const auto& object) {
        if (object.type != type || object.entity_id() != action.entity ||
            Cell{object.layer,object.tx,object.ty} != action.cell) return false;
        const auto raw = baked::object_identifier(object);
        if (action.raw_name) return raw == action.raw_name;
        const auto script_length = std::wstring_view(action.script).size();
        return raw.starts_with(action.script) && (raw.size() == script_length || raw[script_length] == L':');
    });
    if (contact == objects.end()) return false;
    if (action.examine) {
        // A prefix may confirm only the current visible native switch.
        const auto observed = std::find_if(snapshot.obstacles.begin(), snapshot.obstacles.end(), [&](const auto& actor) {
            return actor.id == action.entity && actor.cell == action.cell && actor.type == int(type) &&
                actor.enabled && actor.applies && actor.raw_name == baked::object_identifier(*contact);
        });
        if (observed == snapshot.obstacles.end()) return false;
    } else if (!snapshot.state.active(*snapshot.submap, *contact)) {
        return false;
    }

    MapGoal prerequisite;
    prerequisite.map_id = snapshot.map_id;
    prerequisite.cell = action.cell;
    prerequisite.entity_id = action.entity;
    prerequisite.raw_name = baked::object_identifier(*contact);
    prerequisite.object_type = int(type);
    prerequisite.examine = action.examine;
    return plan_leg(snapshot, path, std::move(prerequisite),
                    action.examine ? TargetKind::Interact : TargetKind::Spot, &action);
}

bool plan_transfer(RouteSnapshot& snapshot, PathInfo& path, const Transfer& transfer)
{
    MapGoal arrival;
    arrival.map_id = transfer.map;
    arrival.cell = transfer.arrival;
    return plan_leg(snapshot, path, std::move(arrival), TargetKind::Spot, nullptr, &transfer);
}
}

// Use the same contacts as Shift+G when the selected route must leave the
// northern 5F fall pocket. The second contact shuts the wall behind us.
void prepare_pyramid_fall_exit(RouteSnapshot& snapshot, PathInfo& path)
{
    using namespace pyramid_routes;
    const auto& goal = snapshot.goal;
    if (snapshot.map_id != fifth_floor || !game::is(game::Id::FF5) ||
        (path.success && !path.event_on_route && !path.required_trap) ||
        !in_pyramid(goal.map_id) || goal.transportation_id || planning_cancelled() ||
        !in_fall_pocket(cell_of(*snapshot.submap, snapshot.position, snapshot.layer)) ||
        (goal.map_id == fifth_floor && (in_fall_pocket(goal.cell) ||
            (goal.entity_id == 32 && goal.cell == Cell{1,16,7}))))
        return;

    const auto open = snapshot.state.scenario_value(fall_door_flag);
    if (!open || (*open != 0 && *open != 1)) return;
    constexpr pyramid_passages::Action contacts[] = {
        {{1,16,5}, 31, L"sc_e_0301_1", false}, {{1,16,7}, 32, L"sc_e_0301_2", false}
    };
    pyramid_passages::plan_action(snapshot, path, contacts[*open]);
}

// The side room initializes with its wall closed on every entrance from 6F.
// A graph search to the chest's standing tile cannot pass that wall. Plan the
// real stairs, reachable switches and one verified return fall independently.
bool plan_pyramid_sixth_floor_chest(RouteSnapshot& snapshot, PathInfo& path)
{
    using namespace pyramid_passages;
    using pyramid_routes::fifth_floor;
    const auto& goal = snapshot.goal;
    constexpr int quicksand = 421, side_room = 422, seventh_floor = 423;
    if (goal.map_id != side_room || snapshot.kind != TargetKind::Interact ||
        goal.transportation_id || !game::is(game::Id::FF5) || planning_cancelled()) return false;
    if (snapshot.map_id != fifth_floor && snapshot.map_id != quicksand &&
        snapshot.map_id != side_room && snapshot.map_id != seventh_floor) return false;
    constexpr std::pair<int,int> chests[] = {{59,5}, {64,6}, {65,13}, {66,14}};
    if (std::none_of(std::begin(chests), std::end(chests), [&](const auto& chest) {
            return goal.entity_id == chest.first && goal.cell == Cell{2,chest.second,7};
        })) return false;
    if (goal.object_type >= 0 && goal.object_type != int(baked::ObjType::TreasureBox)) return false;
    const auto* room = baked::submap_by_map_id(side_room);
    if (!room) return false;
    const auto& objects = baked::grids(*room).objects;
    const auto chest = std::find_if(objects.begin(), objects.end(), [&](const auto& object) {
        return object.type == baked::ObjType::TreasureBox && object.entity_id() == goal.entity_id &&
            Cell{object.layer,object.tx,object.ty} == goal.cell &&
            (goal.raw_name.empty() || baked::object_identifier(object) == goal.raw_name);
    });
    if (chest == objects.end() || !snapshot.state.active(*room, *chest) ||
        snapshot.state.consumed(*room, *chest)) return false;

    switch (snapshot.map_id) {
    case fifth_floor:
        if (pyramid_routes::in_fall_pocket(cell_of(*snapshot.submap,snapshot.position,snapshot.layer))) return false;
        return plan_transfer(snapshot, path, {quicksand, {1,5,7}, 6});
    case seventh_floor:
        return plan_transfer(snapshot, path, {quicksand, {1,15,12}, 53});
    case side_room:
        return snapshot.state.scenario_value(388) == 0 &&
            plan_action(snapshot, path, {{2,9,10}, 49, L"sc_e_0302", true});
    default:
        break;
    }
    if (plan_transfer(snapshot, path, {side_room, {2,17,13}, 4})) return true;
    if (plan_action(snapshot, path, {{1,6,6}, 10, L"sc_e_0520", true})) return true;
    // From the lower platforms, either of the two southern falls can land
    // below the 5F wall and return the party to the first quicksand switch.
    const auto at = cell_of(*snapshot.submap, snapshot.position, snapshot.layer);
    if (at.layer != 1 || at.y < 11) return false;
    const auto& saved = snapshot.pending;
    if (saved.valid && saved.goal.map_id == side_room && saved.goal.entity_id == goal.entity_id &&
        std::any_of(saved.completed_traps.begin(), saved.completed_traps.end(), [](const auto& visit) {
            return visit.map_id == quicksand && (visit.entity_id == 8 || visit.entity_id == 9) &&
                visit.destination == fifth_floor;
        })) return false;
    return plan_transfer(snapshot, path, {fifth_floor, {1,29,20}, 9, true}) ||
        plan_transfer(snapshot, path, {fifth_floor, {1,31,15}, 8, true});
}

bool plan_pyramid_timed_floor(RouteSnapshot& snapshot, PathInfo& path)
{
    const auto& goal = snapshot.goal;
    if (snapshot.kind != TargetKind::Interact || goal.avoid_other_events ||
        !pyramid_routes::timed_passage_chest(goal.map_id, goal.entity_id, goal.cell) ||
        !game::is(game::Id::FF5)) return false;
    using namespace pyramid_routes;
    using pyramid_passages::plan_transfer;
    const auto at = cell_of(*snapshot.submap, snapshot.position, snapshot.layer);
    const bool sliding = goal.map_id == sliding_room;
    if (snapshot.map_id == 423) {
        // Use the real stair and its lower landing. The current phase of the
        // next floor cannot prove or rule out access to a chest over time.
        return plan_transfer(snapshot, path, {timed_floor, {1,12,16}, 73});
    }
    if (snapshot.map_id == sliding_room) {
        if (sliding) {
            // Each pair of chests has a safe approach from its own stair.
            // A slide can push the leader back to the preceding tile, so
            // never use the generic event-warning fallback in this room.
            snapshot.goal.avoid_other_events = true;
            route_to_goal(nullptr, nullptr, goal, snapshot.kind, snapshot.name, path);
            snapshot.goal.avoid_other_events = false;
            if (path.success && !path.event_on_route && !path.next_map_id && !path.required_trap) return true;
        }
        constexpr pyramid_passages::Transfer west{timed_floor, {1,5,8}, 78};
        constexpr pyramid_passages::Transfer east{timed_floor, {1,19,8}, 80};
        const bool east_first = sliding && at.x >= 13;
        if (plan_transfer(snapshot, path, east_first ? east : west)) return true;
        if (plan_transfer(snapshot, path, east_first ? west : east)) return true;
        return sliding;
    }
    if (snapshot.map_id == 426 && sliding)
        return plan_transfer(snapshot, path, {sliding_room, {1,12,7}, 1});
    if (snapshot.map_id != timed_floor) return false;
    if (sliding && sliding_chest_wing(at, goal.cell)) {
        if (goal.cell.x < 12 ? plan_transfer(snapshot, path, {sliding_room, {1,5,11}, 61}) :
                              plan_transfer(snapshot, path, {sliding_room, {1,19,11}, 63})) return true;
        invalidate_active();
        path.reason = T(L"No safe route found");
        return true;
    }
    // The phase-aware guide owns movement on this floor. Browsing cannot
    // substitute a fall for a timed crossing. A stable stance beside a
    // side chest already has an ordinary, phase-independent interaction.
    if (!sliding && goal.entity_id != 88 && at == Cell{1,goal.cell.x,12}) return false;
    invalidate_active();
    path.reason = T(L"Wait for the floor to change.");
    return true;
}

bool plan_pyramid_treasure_room_return(RouteSnapshot& snapshot, PathInfo& path)
{
    using namespace pyramid_passages;
    const auto& goal = snapshot.goal;
    if (!game::is(game::Id::FF5) || snapshot.kind != TargetKind::Interact ||
        (snapshot.map_id != 422 && snapshot.map_id != 421)) return false;
    const bool seventh_chest = goal.map_id == 423 && goal.object_type == int(baked::ObjType::TreasureBox);
    if (!seventh_chest && !pyramid_routes::timed_passage_chest(goal.map_id, goal.entity_id, goal.cell)) return false;
    if (snapshot.map_id == 422)
        return plan_transfer(snapshot, path, {421, {1,15,9}, 47});

    // The side-room stair returns east of the quicksand, after entry to
    // that room reset all three controls. The second switch is reachable
    // from this side. In live play it leaves the third switch visible.
    const auto at = cell_of(*snapshot.submap, snapshot.position, snapshot.layer);
    const auto second = snapshot.state.scenario_value(391);
    const auto third = snapshot.state.scenario_value(392);
    if (at.layer != 1 || !second || !third) return false;
    if (plan_transfer(snapshot, path, {423, {1,23,19}, 5})) return true;
    if (*second == 0 && at.x >= 12 && at.y <= 12)
        return plan_action(snapshot, path, {{1,13,6}, 11, L"sc_e_0520_1", true,
                                            L"sc_e_0520:②の流砂が止まる"});
    if (*second == 1 && *third == 0)
        return plan_action(snapshot, path, {{1,6,11}, 12, L"sc_e_0520_2", true,
                                            L"sc_e_0520:③の流砂が止まる"});
    return false;
}
