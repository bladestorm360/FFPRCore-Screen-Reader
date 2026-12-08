#pragma once

namespace field::forest_routes {
inline constexpr int west = 377, east = 381;
inline constexpr int last_shared_chest = 20;

// These floors have the same actor IDs and treasure flags, but their native
// arrivals serve different walkable parts of the forest.
constexpr int chest_floor(int map, int actor)
{
    if (map != west && map != east) return 0;
    if (actor == 8 || actor == 10) return west;
    return actor >= 16 && actor <= last_shared_chest ? east : 0;
}

constexpr bool same_chest(int left_map, int left_actor, int right_map, int right_actor)
{
    return left_actor == right_actor && chest_floor(left_map,left_actor) && chest_floor(right_map,right_actor);
}
}
