// Preserve the selected chest or magicite while following the Factory's
// native conveyor and moving platform. The chest continues past the doorway.
bool prepare_ff6_factory_pickup(RouteSnapshot& snapshot, PathInfo& path)
{
    constexpr int basement = 397, disposal_room = 398, save_room = 399;
    constexpr Cell disposal_entrance{1,13,10}, save_room_return{1,6,9};
    const auto& goal = snapshot.goal;
    const int map = snapshot.map_id;
    if (!game::is(game::Id::FF6) || snapshot.kind != TargetKind::Interact ||
        (!ff6_factory::local_route(map, basement) && map != disposal_room && map != save_room)) return false;
    const auto is_type = [&](baked::ObjType type) {
        return goal.object_type < 0 || goal.object_type == int(type);
    };
    const bool research_chest = goal.map_id == 401 && goal.entity_id == 6 &&
        goal.cell == Cell{1,10,19} && is_type(baked::ObjType::TreasureBox);
    if (!research_chest) {
        if (goal.map_id != disposal_room || map == disposal_room || !is_type(baked::ObjType::AnimEntity))
            return false;
        const bool shiva = goal.entity_id == 1 && goal.cell == Cell{1,12,9};
        const bool ifrit = goal.entity_id == 11 && goal.cell == Cell{1,6,11};
        if ((!shiva && !ifrit) || snapshot.state.scenario_value(shiva ? 190 : 189) != 0) return false;
    }

    const auto destination = goal;
    const auto kind = snapshot.kind;
    const auto leg = [&](const MapGoal& contact, std::wstring_view script, const std::wstring& instruction,
                         bool native_prompt = false) {
        if (planning_cancelled()) return false;
        auto previous = std::exchange(snapshot.previous_active, {});
        const auto active = snapshot.active;
        const auto pending = snapshot.pending;
        snapshot.goal = contact;
        snapshot.kind = contact.examine ? TargetKind::Interact : TargetKind::Spot;
        if (snapshot.pending.valid) snapshot.pending.goal = contact;
        PathInfo approach;
        const bool planned = route_to_goal(nullptr, nullptr, contact, snapshot.kind, {}, approach);
        snapshot.goal = destination;
        snapshot.kind = kind;
        snapshot.previous_active = std::move(previous);
        if (!planned || !approach.success || approach.required_trap || approach.npc_approach ||
            approach.blocking_party >= 0 || approach.walk_phases.empty()) {
            snapshot.active = active;
            snapshot.pending = pending;
            return false;
        }
        if (!approach.next_map_id) {
            auto& end = approach.walk_phases.back();
            if (contact.examine && end.arrival_direction < 0) {
                snapshot.active = active;
                snapshot.pending = pending;
                return false;
            }
            end.manual_after = true;
            end.action_after = instruction;
            end.native_interaction_prompt = native_prompt;
            end.field_action_script = script;
            if (contact.examine) end.arrival_interaction = route_progress::InteractionTarget{
                contact.cell, contact.entity_id, contact.object_type, true};
            fill_result(*snapshot.submap, approach.walk_phases, approach);
        }
        snapshot.pending.goal = destination;
        remember_destination(destination, kind, snapshot.name);
        set_active(map, destination.cell, destination.map_id, approach.walk_phases, approach.next_map_id);
        snapshot.active.key_approach = true;
        path = std::move(approach);
        return true;
    };
    const auto activate = [&](const baked::Submap& floor, const baked::Object& object, Cell cell,
                              std::wstring_view script, const std::wstring& instruction, bool native_prompt = false) {
        const bool examine = object.type != baked::ObjType::Event;
        MapGoal contact{floor.first_map_id,cell,examine,{},0,object.entity_id(),baked::object_identifier(object)};
        contact.object_type = int(object.type);
        return leg(contact, script, instruction, native_prompt);
    };

    if (map == save_room) return leg(MapGoal{disposal_room,save_room_return}, {}, {});
    if (map == disposal_room) {
        if (snapshot.state.scenario_value(190) != 0) return false;
        const bool cleared = snapshot.state.scenario_value(186) == 1 || snapshot.state.scenario_value(188) == 1;
        const bool spoke_after_battle = snapshot.state.scenario_value(185) == 1;
        const int id = cleared ? 1 : spoke_after_battle ? 14 : 13;
        const auto type = cleared ? baked::ObjType::AnimEntity :
            spoke_after_battle ? baked::ObjType::Entity : baked::ObjType::NPC;
        for (const auto& actor : snapshot.obstacles) {
            if (actor.id != id || actor.type != int(type) || !actor.enabled || !actor.navigation_available ||
                actor.cell.layer != 1) continue;
            const auto& grid = baked::grids(*snapshot.submap);
            const auto* object = baked_by_entity_id(grid, id, type, actor.cell, actor.raw_name);
            if (!object || !snapshot.state.active(*snapshot.submap,*object)) continue;
            const auto label = translate_entity_name_snapshot(
                id == 14 ? L"シヴァ" : actor.raw_name, disposal_room, id);
            return activate(*snapshot.submap, *object, actor.cell,
                cleared ? L"sc_e_0400" : spoke_after_battle ? L"sc_e_0397" : L"sc_e_0394",
                TF(L"Interact: {0}", {label}), true);
        }
        return false;
    }

    // Once past the conveyor, the actual moving platform is a normal route
    // edge. Until then, route to an operable conveyor switch.
    if (map == basement && leg(MapGoal{disposal_room,disposal_entrance}, {}, {})) return true;
    const auto* floor = baked::submap_by_map_id(basement);
    if (!floor) return false;
    if (map == basement && snapshot.state.scenario_value(183) == 0) {
        for (const auto& actor : baked::grids(*floor).objects) {
            if (actor.type != baked::ObjType::Event || actor.entity_id() < 31 || actor.entity_id() > 33 ||
                baked::str(actor.group) != L"ev_e_0393" || !snapshot.state.active(*floor,actor)) continue;
            if (activate(*floor, actor, {actor.layer,actor.tx,actor.ty}, L"sc_e_0393",
                         T(L"Continue through the passage."))) return true;
        }
    }
    for (const auto& actor : baked::grids(*floor).objects) {
        if (actor.type != baked::ObjType::Entity || (actor.entity_id() != 42 && actor.entity_id() != 43) ||
            baked::object_identifier(actor) != L"移動床で進む") continue;
        if (map == basement && std::none_of(snapshot.obstacles.begin(), snapshot.obstacles.end(), [&](const auto& live) {
            return live.id == actor.entity_id() && live.type == int(actor.type) && live.enabled &&
                live.navigation_available && live.cell == Cell{actor.layer,actor.tx,actor.ty};
        })) continue;
        if (activate(*floor,actor,{actor.layer,actor.tx,actor.ty},L"sc_e_0389",
                     T(L"Activate the conveyor"))) return true;
    }
    return map != basement && leg(MapGoal{disposal_room,disposal_entrance}, {}, {});
}
