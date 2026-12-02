#pragma once
#include "baked_router.h"
#include <string_view>

namespace field::ronka_routes {

// FFV's original and return copies of these rooms use the same native save
// flags for their chests. The exits and switches keep their physical identities.
constexpr int chest_flag(int map, int id)
{
    if ((map == 304 || map == 646) && id >= 45 && id <= 50) return 114 + id - 45;
    if ((map == 305 || map == 647) && id >= 33 && id <= 34) return 120 + id - 33;
    return 0;
}

constexpr int other_copy(int map)
{
    switch (map) {
    case 304: return 646;
    case 646: return 304;
    case 305: return 647;
    case 647: return 305;
    default: return 0;
    }
}

constexpr int kCrystalChamber = 306;
constexpr int kCrystalEntrance = 50;
constexpr baked_route::Cell kCrystalContact{1, 23, 14};

constexpr bool crystal_floor(int map) { return map == 305 || map == 647; }

// The post-Ronka scene is an aircraft action, so it has no native map actor.
// Its Events row follows the nearest proved ordinary landing cell.
inline constexpr int kLandingWorld = 1, kLandingEvent = -500020;
inline constexpr std::wstring_view kLandingIdentity = L"ffpr:land:post_ronka";
constexpr bool landing_marker(int game, int map, int id, std::wstring_view raw)
{
    return game == 5 && map == kLandingWorld && id == kLandingEvent && raw == kLandingIdentity;
}

}
