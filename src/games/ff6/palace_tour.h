#pragma once

namespace ffpr::ff6::story {
constexpr bool palace_tour_map(int map) { return map >= 165 && map <= 179; }
inline constexpr int palace_tour_started = 229;
inline constexpr int palace_tour_ended = 255;

// Read the exact native 240-second clock on the ready field owner.
bool palace_tour_timer_running();
}
