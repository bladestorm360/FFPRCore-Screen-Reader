#pragma once
#include "baked_router.h"
#include <cmath>

namespace field::exdeath_floor {
inline constexpr int map = 397;
inline constexpr baked_route::Cell center{2,6,10};
enum class Passage { North, West, East };
struct Stop {
    baked_route::Cell cell;
    int entity;
    const wchar_t* direction;
};
inline constexpr int frame_count = 16;

constexpr Stop stop(Passage passage)
{
    if (passage == Passage::West) return {{2,5,10},33,L"Left"};
    if (passage == Passage::East) return {{2,7,10},29,L"Right"};
    return {{2,6,9},27,L"Up"};
}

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
constexpr int alignment_frame(Passage passage)
{
    return passage == Passage::West ? 7 : passage == Passage::East ? 15 : 4;
}

// The interpreter inverts the 0.4 PlayAnim rate, making each asset frame
// last 125 ms. The west cue worked at frame 4. The east cue at frame 12
// landed on the preceding encounter, so it gives the player a shorter lead.
constexpr int cue_frame(Passage passage)
{
    return alignment_frame(passage) - (passage == Passage::East ? 2 : 3);
}

struct Clock {
    double elapsed; // seconds at the current playback rate
    double frame_seconds;
};

inline bool automatic_window(Passage passage, Clock clock, double move_seconds)
{
    // Center the expected arrival in a safe frame. The two readiness budgets
    // below allow the native movement and stop script to land on adjacent
    // gameplay updates without ever scheduling at an alignment's boundary.
    const double expected = clock.elapsed + move_seconds + .025;
    const double cycle = clock.frame_seconds * frame_count;
    const double arrival = expected < cycle ? expected : expected - cycle;
    const double midpoint = (alignment_frame(passage) + .5) * clock.frame_seconds;
    return std::abs(arrival - midpoint) <= .025;
}
}
