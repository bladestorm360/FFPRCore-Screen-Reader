#pragma once

#include <string_view>

namespace field::ff6_factory {
constexpr bool first_floor(int map) { return map == 396 || map == 643; }
constexpr bool local_route(int from, int to)
{
    return (first_floor(from) || from == 397) && (first_floor(to) || to == 397);
}

constexpr bool crane(int map, int actor, std::wstring_view raw)
{
    return first_floor(map) && actor == 52 && raw == L"クレーン";
}
}
