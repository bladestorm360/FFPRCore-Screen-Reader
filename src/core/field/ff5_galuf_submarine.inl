// A surfaced submarine is boarded from compatible shore. Route to that
// shore on foot, including the two entrances of Gil Cave, without treating
// the submarine's water tile as a walking or dungeon-arrival goal.
bool plan_ff5_galuf_submarine(RouteSnapshot& snapshot, Cell start, PathInfo& path)
{
    using namespace storyline;
    const auto* surface = baked::submap_by_map_id(kFf5GalufSurface);
    const auto* seabed = baked::submap_by_map_id(kFf5GalufSeabed);
    const auto* model = baked::transport(kFf5GalufSubmarine);
    if (!surface || !seabed || !model || planning_cancelled()) return false;
    const auto& grid = baked::grids(*surface);
    const Cell boat = snapshot.goal.cell;
    if (!baked::in_bounds(grid, boat.x, boat.y)) return false;

    const auto publish = [&](std::vector<Phase> phases, int next = 0,
                             std::optional<TrapVisit> transition = {}, bool event_on_route = false) {
        if (planning_cancelled()) return false;
        set_active(snapshot.map_id, boat, kFf5GalufSurface, phases, next);
        fill_result(*snapshot.submap, phases, path);
        path.next_map_id = next;
        path.event_on_route = event_on_route;
        if (transition) {
            remember_destination(snapshot.goal, snapshot.kind, snapshot.name);
            snapshot.pending.incoming_transition = *transition;
            snapshot.pending.incoming_trap.reset();
        } else clear_pending();
        return true;
    };
    const bool aboard = snapshot.map_id == kFf5GalufSurface && snapshot.vehicle.valid &&
                       snapshot.vehicle.id == kFf5GalufSubmarine;
    std::vector<Phase> phases;
    if (aboard) {
        Phase dive;
        dive.cells = {start};
        dive.transportation_id = dive.movement_transportation_id = kFf5GalufSubmarine;
        phases.push_back(std::move(dive));
    } else {
        auto foot = walk_request(*surface, start);
        if (snapshot.map_id == kFf5GalufSurface) {
            const auto live = live_blockers(*surface, grid, {});
            foot.blocked = live.hard();
            foot.directional = live.directional;
            live.apply_transport(foot);
            foot.live_hazards = foot.live_traps = true;
            foot.hazards = live.triggers;
            foot.traps = live.traps;
        } else {
            // The actual approach and boarding edge are checked again after
            // the native map transition supplies current terrain and actors.
            map_state::add_obstacles(snapshot.state, *surface, foot, true, false, true);
        }
        constexpr int sides[][2]{{0,-1},{1,0},{0,1},{-1,0}};
        std::vector<Cell> shores;
        for (const auto& side : sides) {
            const Cell shore{1, (boat.x + side[0] + grid.width) % grid.width,
                                (boat.y + side[1] + grid.height) % grid.height};
            if (boarding_approach::allowed(foot, *model, shore, boat)) shores.push_back(shore);
        }
        if (shores.empty()) return false;
        foot.goals = shores;
        foot.goals_open = false;
        if (snapshot.map_id == kFf5GalufSurface) {
            auto movement = foot;
            world_mode(movement);
            if (movement.vehicle_group == 0) {
                const auto walk = baked_route::find(foot);
                if (walk.found) {
                    Phase approach;
                    approach.cells = walk.cells;
                    approach.movement_transportation_id = 0;
                    phases.push_back(std::move(approach));
                }
            } else {
                vehicle_journey_route(*surface, grid, movement, shores, phases);
            }
        }
        if (phases.empty()) {
            auto shore = snapshot.goal;
            shore.cells = std::move(shores);
            shore.examine = true; // Require the actual boarding stance, including on remote floors.
            const auto leg = find_across(nullptr, nullptr, shore, true, false);
            if (!leg.found || leg.on_this_map || leg.cells.empty()) return false;
            const TrapVisit transition{snapshot.map_id, leg.trap_entity, leg.next_map_id, leg.trap_x,
                                      leg.trap_y, leg.cells.back(), leg.trap_arrival};
            return publish(leg.phases, leg.next_map_id, transition, leg.event_on_route);
        }
        const auto stance = phases.back().cells.back();
        Phase board;
        board.cells = {stance, boat};
        board.transportation_id = board.movement_transportation_id = kFf5GalufSubmarine;
        board.vehicle_before = route_progress::VehicleAction::WalkOn;
        auto name = planning_vehicle_name(kFf5GalufSubmarine, model->type, baked::str(model->message));
        describe_boarding(board, grid, stance, boat, name.empty() ? T(L"Vehicle") : name);
        phases.push_back(std::move(board));
    }
    if (!snapshot.goal.storyline) return publish(std::move(phases));
    // The native Dive action keeps the current world coordinates. Prove the
    // deep-water contact on both maps and leave menu interaction to the player.
    auto underwater = walk_request(*seabed, boat);
    underwater.vehicle_group = model->group;
    if (baked::attribute(grid, boat.x, boat.y) != 16 ||
        !baked_route::open(underwater, baked::grids(*seabed), boat)) return false;
    phases.back().action_after = T(L"dive here");
    phases.back().manual_after = true;
    const TrapVisit dive{kFf5GalufSurface, -300020, kFf5GalufSeabed, boat.x, boat.y, boat, boat};
    return publish(std::move(phases), kFf5GalufSeabed, dive);
}

bool plan_ff5_moore_entrance(RouteSnapshot& snapshot, PathInfo& path)
{
    constexpr Cell inner_exit{1,56,121};
    if (!game::is(game::Id::FF5) || snapshot.kind != TargetKind::Transition ||
        (snapshot.map_id != 12 && snapshot.map_id != 18) ||
        snapshot.goal.map_id != 12 || snapshot.goal.entity_id != 201 || snapshot.goal.cell != inner_exit ||
        snapshot.state.scenario_value(117) != 1 || snapshot.state.scenario_value(119) != 0) return false;

    // The active forest entrance cuts the only approach from the Moore
    // basin to the inner world marker. Lead into the forest at its front
    // entrance while that native door is active, keeping the selected row.
    const auto* world = baked::submap_by_map_id(12);
    if (!world) return false;
    const auto& objects = baked::grids(*world).objects;
    const auto door = std::find_if(objects.begin(), objects.end(), [](const auto& object) {
        return object.type == baked::ObjType::GotoMap && object.a == 377 && object.b == 1 &&
            object.entity_id() == 52 && object.tx == 35 && object.ty == 116;
    });
    if (door == objects.end() || !snapshot.state.active(*world, *door)) return false;

    const auto selected = snapshot.goal;
    auto& approach = snapshot.goal;
    approach.cell = {door->layer, door->tx, door->ty};
    approach.cells.clear();
    approach.entity_id = door->entity_id();
    approach.raw_name = baked::object_identifier(*door);
    if (snapshot.pending.valid && snapshot.pending.goal.map_id == selected.map_id &&
        snapshot.pending.goal.cell == selected.cell && snapshot.pending.goal.entity_id == selected.entity_id &&
        snapshot.pending.goal.raw_name == selected.raw_name)
        snapshot.pending.goal = approach;
    const bool planned = route_to_goal(nullptr, nullptr, approach, snapshot.kind, snapshot.name, path);
    snapshot.goal = selected;
    if (snapshot.pending.valid) snapshot.pending.goal = selected;
    if (snapshot.active.valid) snapshot.active.target = selected.cell;
    return planned;
}
