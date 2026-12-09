#pragma once
#include "baked_router.h"

namespace field::exdeath_floor {
inline constexpr int map = 397;
inline constexpr baked_route::Cell center{2,6,10};
enum class Passage { North, West, East };

inline bool is_chest(int entity, baked_route::Cell cell)
{
    return (entity == 9 && cell == baked_route::Cell{2,3,5}) ||
           (entity == 10 && cell == baked_route::Cell{2,9,5});
}

constexpr Passage destination(int chest)
{
    return chest == 9 ? Passage::West : chest == 10 ? Passage::East : Passage::North;
}
constexpr bool matches(Passage passage, int layout)
{
    if (passage == Passage::West) return layout == 8;
    if (passage == Passage::East) return layout == 2;
    return layout >= 4 && layout <= 6;
}
// The native sampler runs on the adjacent stop tile. Cue on the approach
// to the desired window so the player has time to start that single step.
constexpr int cue_frame(Passage passage)
{
    return passage == Passage::West ? 5 : passage == Passage::East ? 13 : 2;
}
}
