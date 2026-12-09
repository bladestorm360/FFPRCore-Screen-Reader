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
// The stop contact samples the rotating floor after the player's single step.
// The native playback scale gives the nominal 50 ms asset frames a period of
// 20 ms. The previous two-frame offset landed one frame after the west window
// when the step crossed the next rotation in the recorded gameplay attempt.
constexpr int cue_frame(Passage passage)
{
    constexpr int lead_frames = 3;
    const int alignment = passage == Passage::West ? 7 : passage == Passage::East ? 15 : 4;
    return alignment - lead_frames;
}
}
