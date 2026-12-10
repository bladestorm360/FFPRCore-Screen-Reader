#pragma once

#include <optional>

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

inline constexpr int sealed_room_script = 2233;
inline bool sealed_room_exit(int map, int entity)
{
    return map == 346 && entity == 3;
}

// The ordinary sc_e_0420 branches return directly to the castle passage.
// Zero identifies the cutaway branch. Missing receipts leave it unresolved.
inline std::optional<int> sealed_room_destination(auto&& flag)
{
    const auto merged = flag(merged_world_flag);
    if (merged == 0) return 345;
    if (merged != 1) return {};
    const auto pending = flag(152);
    if (pending == 0) return 654;
    const auto opened = flag(154);
    if (opened == 1) return 654;
    const auto defeated = flag(256);
    if (defeated == 1) return 654;
    const auto fork = flag(142), trench = flag(148), falls = flag(150);
    if (fork == 1 && trench == 1 && falls == 1) return 654;
    if (pending == 1 && opened == 0 && defeated == 0 && (fork == 0 || trench == 0 || falls == 0)) return 0;
    return {};
}
}
