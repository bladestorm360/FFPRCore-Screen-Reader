// Included by baked_nav.cpp. The native landing opens the Whale's cabin or
// starts the FFV post-Ronka scene. The player performs the landing command.
void plan_story_landing(const RouteSnapshot& snapshot, const Cell& start, PathInfo& out)
{
    const auto& map = *snapshot.submap;
    const auto& grid = baked::grids(map);
    const bool post_ronka = snapshot.vehicle.id == kFf5PostRonkaAirship && game::is(game::Id::FF5);
    auto foot = walk_request(map, start);
    const auto live = live_blockers(map, grid, {});
    foot.blocked = live.hard(true, true, true);
    foot.live_hazards = foot.live_traps = true;
    foot.hazards = live.triggers;
    foot.traps = live.traps;
    if (post_ronka) live.apply_transport(foot);
    auto flight = foot;
    world_mode(flight);
    const auto can_land = [&](const Cell& cell) {
        return (!post_ronka || !vehicle_pad_at(map, cell)) &&
               baked::group_lands(flight.landing_group, baked_route::terrain_at(flight, grid, cell.x, cell.y)) &&
               baked_route::safe_landing(foot, grid, cell);
    };

    auto landing = start;
    const bool can_land_here = can_land(start);
    baked_route::Route route;
    if (post_ronka && !can_land_here && baked::wrap_width(map)==grid.width && baked::wrap_height(map)==grid.height) {
        // The return from the cutscene is close to land. Prove the nearby
        // flight before expanding a complete world flood for open sea.
        auto nearby = flight;
        nearby.max_expansions = 64;
        for (int dy = -4; dy <= 4; ++dy)
            for (int dx = -(4 - std::abs(dy)); dx <= 4 - std::abs(dy); ++dx) {
                if (planning_cancelled()) return;
                const Cell cell{start.layer, (start.x + dx + grid.width) % grid.width,
                    (start.y + dy + grid.height) % grid.height};
                if (can_land(cell)) nearby.goals.push_back(cell);
            }
        route = baked_route::find(nearby);
    }
    if (!route.found && !can_land_here) {
        const auto reach = baked_route::flood(flight);
        int best = INT_MAX;
        for (int y = 0; y < grid.height && !planning_cancelled(); ++y) {
            for (int x = 0; x < grid.width; ++x) {
                const Cell cell{start.layer, x, y};
                const int distance = reach.distance(cell);
                if (distance < 0 || distance >= best || !can_land(cell)) continue;
                best = distance;
                landing = cell;
            }
        }
        if (best == INT_MAX || planning_cancelled()) { out.error = T(L"No path found"); return; }
    }
    if (!route.found) {
        flight.goals = {landing};
        route = baked_route::find(flight);
    }
    if (!route.found) { out.error = T(L"No path found"); return; }
    Phase phase;
    phase.cells = std::move(route.cells);
    phase.transportation_id = phase.movement_transportation_id = snapshot.vehicle.id;
    phase.action_after = T(L"land");
    phase.manual_after = true;
    set_active(snapshot.map_id, start, snapshot.map_id, {phase}, 0);
    fill_result(map, {phase}, out);
}
