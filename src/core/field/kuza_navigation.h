#pragma once

namespace field::ff5_kuza {
inline constexpr int merged_world_flag = 125;

inline bool floor(int map)
{
    return (map >= 343 && map <= 346) || map == 653 || map == 654;
}

inline bool active_floor(int map, bool merged)
{
    if (map == 344 || map == 345) return !merged;
    if (map == 653 || map == 654) return merged;
    return floor(map);
}

struct Passage {
    int script;
    int original_floor;
    int merged_floor;

    int destination(bool merged) const { return merged ? merged_floor : original_floor; }
};

// These three native events only choose the version of the next floor.
// The sealed room's separate story sequence can make several cutaways.
inline const Passage* passage(int map, int entity)
{
    static constexpr Passage hall{1276,344,653}, passageway{1277,345,654}, return_to_hall{1278,344,653};
    if (map == 343 && entity == 5) return &hall;
    if ((map == 344 || map == 653) && entity == 4) return &passageway;
    if ((map == 345 || map == 654) && entity == 1) return &return_to_hall;
    return nullptr;
}
}
