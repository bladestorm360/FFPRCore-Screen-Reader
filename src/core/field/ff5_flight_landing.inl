// Included by baked_nav.cpp next to the landing planner. Prefer a proved
// landing beside the exit when it is within one tile of a direct flight line.
struct AdjacentLanding {
    baked_route::Route flight;
    baked_route::Route walk;
};

std::optional<AdjacentLanding> adjacent_flight_landing(const baked_route::Request& foot,
                                                       const baked_route::Request& ride,
                                                       const baked::Grids& grid,
                                                       const std::vector<Cell>& occupied,
                                                       bool ground_spot,
                                                       int max_expansions=1024)
{
    if (foot.goals.size() != 1 || ride.landing_group <= 0 ||
        baked::wrap_width(*ride.submap) != grid.width || baked::wrap_height(*ride.submap) != grid.height)
        return {};
    const auto target = foot.goals.front();
    const auto legal_landing = [&](const Cell& at) {
        return std::find(occupied.begin(), occupied.end(), at) == occupied.end() &&
            baked_route::transport_layer_open(ride, grid, ride.vehicle_group, at.x, at.y) &&
            baked::group_lands(ride.landing_group, baked_route::terrain_at(foot, grid, at.x, at.y)) &&
            baked_route::safe_landing(foot, grid, at);
    };
    // While directly above a legal landmark, land there. The nearby
    // approach below still handles exits that must be entered on foot.
    if (ground_spot && ride.start == target && legal_landing(target)) {
        const baked_route::Route at_target{true, {target}};
        return AdjacentLanding{at_target, at_target};
    }
    const auto distance_from_aircraft = [&](const Cell& cell) {
        const int dx = std::abs(ride.start.x - cell.x), dy = std::abs(ride.start.y - cell.y);
        return std::min(dx, grid.width - dx) + std::min(dy, grid.height - dy);
    };
    // A one-tile detour on the cardinal grid adds two movements.
    const int direct_limit = distance_from_aircraft(target) + 2;

    auto approach = ride;
    approach.max_expansions = max_expansions;
    std::array<Cell, 8> adjacent{};
    const auto count = baked_route::world_predecessors(foot, target, adjacent);
    for (size_t i = 0; i < count; ++i) {
        const auto& landing = adjacent[i];
        if (distance_from_aircraft(landing) + 1 > direct_limit || !legal_landing(landing)) continue;
        approach.goals.push_back(landing);
    }
    if (approach.goals.empty()) return {};
    auto flight = baked_route::find(approach);
    if (!flight.found || flight.steps() + 1 > direct_limit) return {};
    baked_route::Route walk;
    walk.found = true;
    walk.cells = {flight.cells.back(), target};
    return AdjacentLanding{std::move(flight), std::move(walk)};
}
