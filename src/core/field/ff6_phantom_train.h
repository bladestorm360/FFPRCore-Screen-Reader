#pragma once

#include <string_view>

namespace field::ff6_phantom_train {
inline constexpr int side_room = 365;
inline constexpr int chest_before_scene = 2;
inline constexpr int chest_after_scene = 6;
inline constexpr int chest_scene_done = 117;
inline constexpr std::wstring_view chest_placement = L"sc_e_0202:ジークフリードと戦闘し宝を奪われる";

inline bool scripted_chest(int game, int map, int actor, std::wstring_view placement)
{
    return game == 6 && map == side_room && actor == chest_before_scene && placement == chest_placement;
}

inline bool chest(int map, int actor)
{
    return (map == 363 && actor == 10) || (map == 369 && actor >= 7 && actor <= 10) ||
        (map == side_room && (actor == chest_before_scene || actor == chest_after_scene));
}
}
