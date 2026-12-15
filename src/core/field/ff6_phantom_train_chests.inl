// These native contacts precede access to the front cars. Keep the selected
// chest across each confirmed scene, fight, jump and lever operation.
namespace phantom_train_chests {
struct Step {
    int receipt, map, entity;
    baked::ObjType type;
    std::wstring_view script;
    int next_map = 0;
};

constexpr Step journey[]{
    {107, 355, 1, baked::ObjType::Event, L"sc_e_0160"},
    {108, 355, 2, baked::ObjType::Event, L"sc_e_0161", 357},
    {109, 357, 2, baked::ObjType::Event, L"sc_e_0163"},
    {519, 361, 8, baked::ObjType::Event, L"sc_e_1050"},
    {110, 361, 6, baked::ObjType::NPC, L"sc_e_0185", 624},
    {111, 624, 1, baked::ObjType::Event, L"sc_e_0186"},
    {112, 624, 2, baked::ObjType::Event, L"sc_e_0187"},
    {113, 624, 3, baked::ObjType::Event, L"sc_e_0188", 362},
    {114, 362, 20, baked::ObjType::Entity, L"sc_e_0189", 624},
    {115, 362, 20, baked::ObjType::Entity, L"sc_e_0189"},
};
constexpr Step return_to_lever{115, 624, 22, baked::ObjType::Event, L"sc_e_0188", 362};

bool is_train(int map) { return (map >= 355 && map <= 371) || map == 624; }

bool is_chest(const MapGoal& goal)
{
    return goal.object_type == int(baked::ObjType::TreasureBox) && ff6_phantom_train::chest(goal.map_id, goal.entity_id);
}

bool prepare(RouteSnapshot& snapshot, PathInfo& path)
{
    const auto& goal = snapshot.goal;
    if (!game::is(game::Id::FF6) || snapshot.kind != TargetKind::Interact || !is_train(snapshot.map_id) ||
        !is_chest(goal) || snapshot.state.scenario_value(115) != 0 ||
        snapshot.state.scenario_value(123) != 0) return false;

    const auto* next = std::find_if(std::begin(journey), std::end(journey), [&](const Step& step) {
        return snapshot.state.scenario_value(step.receipt) != 1;
    });
    if (next == std::end(journey) || snapshot.state.scenario_value(next->receipt) != 0) return false;
    if (next->receipt == 115 && snapshot.map_id == 624) next = &return_to_lever;
    const auto* floor = baked::submap_by_map_id(next->map);
    if (!floor) return false;

    const auto selected = goal;
    const auto selected_kind = snapshot.kind;
    auto previous = std::exchange(snapshot.previous_active, {});
    path.reason = T(L"Detach the rear cars to reach this chest.");
    // Four adjacent tiles at the ghost blockade run the same native script.
    // Use an actual reachable tile from the player's current approach.
    const int last_entity = next->receipt == 519 ? 11 : next->entity;
    for (const auto& source : baked::grids(*floor).objects) {
        if (planning_cancelled()) break;
        if (source.type != next->type || source.entity_id() < next->entity || source.entity_id() > last_entity ||
            !snapshot.state.active(*floor, source) || snapshot.state.consumed(*floor, source)) continue;
        const auto object = snapshot.state.effective(*floor, source);
        const bool interact = next->type != baked::ObjType::Event;
        snapshot.goal = {next->map, {object.layer,object.tx,object.ty}, interact, {}, 0,
                         object.entity_id(), baked::object_identifier(source)};
        snapshot.goal.object_type = int(next->type);
        snapshot.kind = interact ? TargetKind::Interact : TargetKind::Spot;
        PathInfo approach;
        const bool planned = route_to_goal(nullptr, nullptr, snapshot.goal, snapshot.kind, {}, approach);
        const auto contact = snapshot.goal;
        snapshot.goal = selected;
        snapshot.kind = selected_kind;
        if (!planned || !approach.success || approach.required_trap || approach.npc_approach ||
            approach.blocking_party >= 0 || approach.walk_phases.empty()) continue;

        if (!approach.next_map_id) {
            auto& end = approach.walk_phases.back();
            if (interact && end.arrival_direction < 0) continue;
            end.manual_after = true;
            end.field_action_script = next->script;
            if (interact) {
                end.action_after = next->type == baked::ObjType::NPC ?
                    T(L"Speak to the ghost blocking the door.") : T(L"Pull the detachment lever.");
                end.arrival_interaction = route_progress::InteractionTarget{
                    contact.cell, contact.entity_id, contact.object_type, true};
            } else {
                end.action_after = T(L"Continue through the passage.");
            }
            approach.next_map_id = next->next_map;
            remember_destination(selected, selected_kind, snapshot.name);
        } else {
            // Preserve the validated arrival and transition history from the
            // normal cross-floor route while replacing its internal target.
            snapshot.pending.goal = selected;
            snapshot.pending.kind = selected_kind;
            snapshot.pending.name = snapshot.name;
        }
        approach.reason = path.reason;
        approach.event_on_route = true;
        fill_result(*snapshot.submap, approach.walk_phases, approach);
        set_active(snapshot.map_id, selected.cell, selected.map_id, approach.walk_phases, approach.next_map_id);
        snapshot.active.key_approach = true;
        snapshot.previous_active = std::move(previous);
        path = std::move(approach);
        return true;
    }
    snapshot.previous_active = std::move(previous);
    invalidate_active();
    clear_pending();
    return true;
}
} // namespace phantom_train_chests
