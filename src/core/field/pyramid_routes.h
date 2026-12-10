#pragma once
#include "baked_router.h"

namespace field::pyramid_routes {
inline constexpr int fifth_floor = 419;
inline constexpr int fall_door_flag = 400;
inline constexpr int timed_floor = 424;

inline bool timed_chest(int map, int actor, baked_route::Cell cell)
{
    return map == timed_floor && ((actor == 84 && cell == baked_route::Cell{1,9,13}) ||
        (actor == 86 && cell == baked_route::Cell{1,15,13}) ||
        (actor == 88 && cell == baked_route::Cell{1,12,10}));
}

constexpr int timed_chest_receipt(int actor)
{
    return actor == 84 ? 184 : actor == 86 ? 186 : actor == 88 ? 185 : -1;
}

constexpr bool in_pyramid(int map)
{
    return map >= 410 && map <= 426;
}

constexpr bool in_fall_pocket(baked_route::Cell cell)
{
    return cell.layer == 1 &&
        ((cell.x > 16 && cell.y < 11) || (cell.x == 16 && cell.y < 7));
}
}
