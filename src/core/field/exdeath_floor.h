#pragma once
#include "baked_router.h"
#include <algorithm>
#include <array>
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
// Every contact invokes the same stop script. Prefer the north contact, which
// retains a route to all three objectives after a favorable stop.
inline constexpr std::array cardinal_stops{
    Stop{{2,6,9},27,L"Up"}, Stop{{2,7,10},29,L"Right"},
    Stop{{2,6,11},31,L"Down"}, Stop{{2,5,10},33,L"Left"}};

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

// The native script branches on the sampled frame. Frame 16 is the
// exact end of the loop and falls through to the same outcome as frame 0.
constexpr int layout_for_frame(int phase)
{
    return phase<0 || phase>frame_count ? 0 : 1+std::min(phase,frame_count-phase);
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
    // The stop script samples on tile arrival. Reserve part of the window
    // for dispatch, animation update order and input-frame jitter. Both ends
    // must stay in one contiguous group of frames for the intended passage.
    const double arrival=clock.elapsed+move_seconds;
    const double margin=clock.frame_seconds*.10;
    const auto first=static_cast<int>(std::floor((arrival-margin)/clock.frame_seconds));
    const auto last=static_cast<int>(std::floor((arrival+.050+margin)/clock.frame_seconds));
    for(int phase=first;phase<=last;++phase)
        if(!matches(passage,layout_for_frame((phase+frame_count)%frame_count)))return false;
    return true;
}
}
