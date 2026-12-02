// Included by baked_nav.cpp. The native landing opens the Whale's cabin or
// starts the FFV post-Ronka scene. The player performs the landing command.
bool post_ronka_landing_available(const RouteSnapshot& snapshot)
{
    return game::is(game::Id::FF5) && snapshot.map_id == ronka_routes::kLandingWorld &&
        snapshot.submap && snapshot.submap->world && snapshot.vehicle.valid &&
        snapshot.vehicle.id == kFf5PostRonkaAirship && snapshot.state.scenario_value(74) == 1 &&
        snapshot.state.scenario_value(75) == 0;
}

baked_route::Route find_story_landing(const RouteSnapshot& snapshot, const Cell& start, bool post_ronka)
{
    const auto& map = *snapshot.submap;
    const auto& grid = baked::grids(map);
    if (!baked::in_bounds(grid, start.x, start.y) || planning_cancelled()) return {};
    auto foot = walk_request(map, start);
    const auto live = live_blockers(map, grid, {});
    foot.blocked = live.hard(true, true, true);
    foot.live_hazards = foot.live_traps = true;
    foot.hazards = live.triggers;
    foot.traps = live.traps;
    if (post_ronka) live.apply_transport(foot);
    auto flight = foot;
    world_mode(flight);
    const auto occupied = occupied_landing_cells(map, snapshot.vehicle.id, start.layer);
    const auto can_land = [&](const Cell& cell) {
        return (!post_ronka || !vehicle_pad_at(map, cell)) &&
               std::find(occupied.begin(), occupied.end(), cell) == occupied.end() &&
               baked::group_lands(flight.landing_group, baked_route::terrain_at(flight, grid, cell.x, cell.y)) &&
               baked_route::safe_landing(foot, grid, cell);
    };

    if (can_land(start)) return {true, {start}};
    if (post_ronka && baked::wrap_width(map)==grid.width && baked::wrap_height(map)==grid.height) {
        // The return from the cutscene is close to land. Prove the nearby
        // flight before expanding a complete world flood for open sea.
        auto nearby = flight;
        nearby.max_expansions = 64;
        for (int dy = -4; dy <= 4; ++dy)
            for (int dx = -(4 - std::abs(dy)); dx <= 4 - std::abs(dy); ++dx) {
                if (planning_cancelled()) return {};
                const Cell cell{start.layer, (start.x + dx + grid.width) % grid.width,
                    (start.y + dy + grid.height) % grid.height};
                if (can_land(cell)) nearby.goals.push_back(cell);
            }
        auto route = baked_route::find(nearby);
        if (route.found) return route;
    }
    if (post_ronka) {
        const auto closest = baked_route::nearest_world_cell(flight, can_land);
        if (!closest) return {};
        flight.goals = {*closest};
        return baked_route::find(flight);
    }
    const auto reach = baked_route::flood(flight);
    int best = INT_MAX;
    Cell landing;
    for (int y = 0; y < grid.height && !planning_cancelled(); ++y) {
        for (int x = 0; x < grid.width; ++x) {
            const Cell cell{start.layer, x, y};
            const int distance = reach.distance(cell);
            if (distance < 0 || distance >= best || !can_land(cell)) continue;
            best = distance;
            landing = cell;
        }
    }
    if (best == INT_MAX || planning_cancelled()) return {};
    flight.goals = {landing};
    return baked_route::find(flight);
}

void plan_story_landing(const RouteSnapshot& snapshot, const Cell& start, PathInfo& out, bool post_ronka)
{
    auto route = find_story_landing(snapshot, start, post_ronka);
    if (!route.found) { out.error = T(L"No path found"); return; }
    Phase phase;
    phase.cells = std::move(route.cells);
    phase.transportation_id = phase.movement_transportation_id = snapshot.vehicle.id;
    phase.action_after = T(L"land");
    phase.manual_after = true;
    set_active(snapshot.map_id, start, snapshot.map_id, {phase}, 0);
    fill_result(*snapshot.submap, {phase}, out);
}
