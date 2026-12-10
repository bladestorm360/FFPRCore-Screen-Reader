#pragma once
#include "baked_router.h"

namespace field::pyramid_routes {
inline constexpr int fifth_floor = 419;
inline constexpr int fall_door_flag = 400;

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
