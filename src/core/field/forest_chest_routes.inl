namespace forest_chests {
using forest_routes::west;
using forest_routes::east;
constexpr int middle = 379, after_refuge = 383;
constexpr int fire = 119, entrance_opened = 338;

const baked::Object* object_at(int map, Cell cell, int id, baked::ObjType type)
{
    const auto* submap = baked::submap_by_map_id(map);
    if (!submap) return nullptr;
    for (const auto& object : baked::grids(*submap).objects)
        if (object.type == type && object.entity_id() == id && Cell{object.layer,object.tx,object.ty} == cell)
            return &object;
    return nullptr;
}

MapGoal target(int map, const baked::Object& object, bool examine)
{
    MapGoal goal;
    goal.map_id = map;
    goal.cell = {object.layer,object.tx,object.ty};
    goal.entity_id = object.entity_id();
    goal.raw_name = baked::object_identifier(object);
    goal.object_type = static_cast<int>(object.type);
    goal.examine = examine;
    goal.avoid_other_events = goal.allow_scripted_crossings = true;
    return goal;
}
}

bool plan_forest_chest(RouteSnapshot& snapshot, PathInfo& path)
{
    using namespace forest_chests;
    if (!game::is(game::Id::FF5) || snapshot.kind != TargetKind::Interact ||
        snapshot.map_id < west || snapshot.map_id > after_refuge || snapshot.state.scenario_value(fire) == 1) return false;
    const auto& requested = snapshot.goal;
    if (requested.transportation_id ||
        (requested.map_id != west && requested.map_id != middle && requested.map_id != east && requested.map_id != after_refuge) ||
        (requested.object_type >= 0 && requested.object_type != static_cast<int>(baked::ObjType::TreasureBox))) return false;
    const auto* chest = object_at(requested.map_id, requested.cell, requested.entity_id, baked::ObjType::TreasureBox);
    if (!chest || (!requested.raw_name.empty() && requested.raw_name != baked::object_identifier(*chest))) return false;
    const MapGoal selected = requested;
    // The northern chest can be opened during the fire or in its later form.
    // Do not direct the player into the scene while they are pursuing treasure.
    if ((selected.map_id != middle && selected.entity_id == 20) || selected.map_id == after_refuge) {
        invalidate_active();
        clear_pending();
        path.error = L"No path found";
        path.reason = T(L"Story gated");
        return true;
    }
    // The entrance and far-side maps list the same chest actors. Their
    // walkable sections use different native entrances and landings.
    const int shared_floor = forest_routes::chest_floor(selected.map_id, selected.entity_id);
    const int map = shared_floor ? shared_floor : selected.map_id;
    const auto* actual = object_at(map, selected.cell, selected.entity_id, baked::ObjType::TreasureBox);
    // The introduction records 118 without spawning the first passage. A
    // later map reload can spawn it via that same receipt. Use the native
    // door if it is already present, or the first tree's own receipt.
    const bool first_passage_closed = snapshot.state.scenario_value(storyline::kForestFirstTreeOpened) != 1 &&
        !(snapshot.map_id == west && std::any_of(snapshot.obstacles.begin(), snapshot.obstacles.end(), [](const auto& row) {
            return row.type == int(baked::ObjType::GotoMap) && row.id == 3 && row.cell == Cell{1,33,33} &&
                row.enabled && row.applies;
        }));
    const Pending prior = snapshot.pending;
    const auto plan_leg = [&](const MapGoal& leg, TargetKind kind, const wchar_t* script = nullptr) {
        if (planning_cancelled()) return false;
        snapshot.goal = leg;
        snapshot.kind = kind;
        snapshot.protect_forest_chests = true;
        snapshot.forest_first_passage_closed = first_passage_closed;
        PathInfo candidate;
        const bool planned = route_to_goal(nullptr, nullptr, leg, kind, snapshot.name, candidate);
        if (!script) annotate_selected_interaction(snapshot, candidate);
        snapshot.protect_forest_chests = false;
        snapshot.forest_first_passage_closed = false;
        snapshot.goal = selected;
        snapshot.kind = TargetKind::Interact;

        if (!planned || !candidate.success || candidate.required_trap || candidate.event_on_route ||
            candidate.npc_approach || candidate.blocking_party >= 0 || candidate.walk_phases.empty() ||
            (candidate.next_map_id && !snapshot.pending.incoming_transition)) {
            snapshot.pending = prior;
            return false;
        }
        if (!candidate.next_map_id && script) {
            auto& end = candidate.walk_phases.back();
            if (kind == TargetKind::Interact) {
                if (end.arrival_direction < 0) return false;
                end.action_after = TF(L"Interact: {0}", {T(L"Tree")});
                end.native_interaction_prompt = true;
                end.arrival_interaction = route_progress::InteractionTarget{leg.cell, leg.entity_id, leg.object_type, true};
            } else {
                end.action_after = TF(L"Step on {0}.", {T(L"Scene trigger")});
            }
            end.manual_after = true;
            end.field_action_script = script;
            fill_result(*snapshot.submap, candidate.walk_phases, candidate);
        }
        if (snapshot.pending.valid || script) {
            if (!snapshot.pending.valid) remember_destination(selected, snapshot.kind, snapshot.name);
            // Retain the actual first native crossing and the selected chest.
            snapshot.pending.goal = selected;
            snapshot.pending.kind = snapshot.kind;
        }
        snapshot.active.target = selected.cell;
        snapshot.active.goal_map_id = selected.map_id;
        snapshot.active.key_approach = script != nullptr;
        snapshot.active.phases = candidate.walk_phases;
        path = std::move(candidate);
        return true;
    };
    if (actual && plan_leg(target(map, *actual, true), TargetKind::Interact)) return true;

    struct Prerequisite { int flag, map, id; Cell cell; baked::ObjType type; const wchar_t* script; };
    constexpr Prerequisite gates[] = {
        {entrance_opened, west, 45, {1,13,48}, baked::ObjType::Event, L"sc_e_0118"},
        {storyline::kForestFirstTreeOpened, west, 60, {1,33,31}, baked::ObjType::Entity, L"sc_e_0260"},
        {storyline::kForestSecondTreeOpened, middle, 17, {1,54,25}, baked::ObjType::Entity, L"sc_e_0261"},
    };
    if (snapshot.state.scenario_value(117) == 1) {
        for (const auto& gate : gates) {
            if ((map == west && gate.flag != entrance_opened) || (map == middle && gate.map == middle) ||
                (gate.flag == storyline::kForestFirstTreeOpened && !first_passage_closed) ||
                snapshot.state.scenario_value(gate.flag) != 0) continue;
            const auto* object = object_at(gate.map, gate.cell, gate.id, gate.type);
            const auto* floor = baked::submap_by_map_id(gate.map);
            if (!object || !snapshot.state.active(*floor, *object)) continue;
            const bool examine = gate.type == baked::ObjType::Entity;
            if (plan_leg(target(gate.map, *object, examine), examine ? TargetKind::Interact : TargetKind::Infer, gate.script))
                return true;
        }
    }
    invalidate_active();
    clear_pending();
    path.error = L"No path found";
    path.reason = T(L"No safe route found");
    return true;
}
