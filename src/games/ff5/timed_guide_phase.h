#pragma once

#include <optional>

namespace ff5::library {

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
