#pragma once

#include <optional>
#include "../../core/field/exdeath_floor.h"

namespace ff5::library {

inline bool manual_east_cue_crossed(double previous, field::exdeath_floor::Clock clock)
{
    // At frame 13 the reported 406 ms cue-to-contact interval overshot
    // frame 15. Speak near 1.575 seconds instead of waiting for frame 13.
    const double cue=12.6*clock.frame_seconds;
    return previous>=0 && previous<cue && clock.elapsed>=cue &&
        clock.elapsed<cue+.15*clock.frame_seconds;
}

// Only a change bracketed by two consecutive ready-field samples proves how
// recently a phase began. Use the earlier observation to bound its age.
struct TimedGuidePhase {
    static constexpr double sample_interval = .10;
    static constexpr double maximum_gap = .25;

    std::optional<int> value;
    double sampled_at = 0;
    double fresh_until = 0;

    bool observe(std::optional<int> next, double now)
    {
        const bool adjacent = value && next && now >= sampled_at && now - sampled_at <= maximum_gap;
        const bool changed = value != next;
        if (!adjacent) fresh_until = 0;
        else if (changed) fresh_until = sampled_at + 1.;
        value = next;
        sampled_at = now;
        return changed;
    }

    bool fresh(int wanted, double now) const
    {
        return value == wanted && now >= sampled_at && now - sampled_at <= maximum_gap && now < fresh_until;
    }
};

} // namespace ff5::library
