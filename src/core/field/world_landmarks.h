#pragma once

#include "baked_router.h"
#include "../game.h"

namespace field::world_landmarks {

struct Marker {
    game::Id game;
    int map;
    baked_route::Cell cell;
    const wchar_t* label;
    int number = 0;
};

// Checked against the installed encounter grids and native airship landing masks.
// Number the FFV chain from Crescent westward. The forest's interior is a walking
// destination: the ordinary land route can use the clear terrain around it.
inline constexpr Marker markers[] = {
    {game::Id::FF5, 1, {1,183,231}, L"Prototype Island {0}", 1},
    {game::Id::FF5, 1, {1,171,231}, L"Prototype Island {0}", 2},
    {game::Id::FF5, 1, {1,165,235}, L"Prototype Island {0}", 3},
    {game::Id::FF5, 1, {1,156,233}, L"Prototype Island {0}", 4},
    {game::Id::FF5, 1, {1,136,230}, L"Prototype Island {0}", 5},
    {game::Id::FF6, 1, {1,233,46}, L"Triangle Island"},
    {game::Id::FF6, 2, {1,237,50}, L"Triangle Island"},
    {game::Id::FF6, 2, {1,197,50}, L"Dinosaur Forest"},
};

inline const Marker* find(game::Id title, int map, const baked_route::Cell& cell) {
    for (const auto& marker : markers)
        if (marker.game == title && marker.map == map && marker.cell == cell) return &marker;
    return nullptr;
}

inline bool present(game::Id title, int map) {
    for (const auto& marker : markers)
        if (marker.game == title && marker.map == map) return true;
    return false;
}

} // namespace field::world_landmarks
