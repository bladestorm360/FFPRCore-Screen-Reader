#pragma once
#include <optional>
#include <string_view>

namespace field::ff6_scripted_exits {
struct Branch {
    int receipt, before, after;
    int destination(std::optional<int> value) const
    {
        return value == 0 ? before : value == 1 ? after : 0;
    }
};
inline constexpr Branch vector{226, 143, 149};
inline constexpr Branch vector_factory{194, 396, 643};
inline constexpr Branch phantom_forest{123, 354, 1};

// These world-map pads land at their named dungeons after native party setup.
// The Falcon cabin used during that sequence is a staging map.
constexpr int landing_destination(int map, int script, std::wstring_view raw)
{
    if (map != 2) return 0;
    if (script == 820 && raw == L"フェニックスの洞窟入口") return 497;
    if (script == 994 && raw == L"瓦礫の塔入口") return 542;
    return 0;
}

constexpr bool has_branch(int map)
{
    return map == 1 || map == 143 || map == 165 || map == 353;
}

constexpr bool vector_world_entry(int map, int actor, std::wstring_view raw)
{
    return map == 1 && (actor == 220 || actor == 221) && raw == L"帝国首都ベクタへのGotoMap";
}

constexpr const Branch* branch(int map, int actor, std::wstring_view raw)
{
    if (vector_world_entry(map, actor, raw))
        return &vector;
    if (map == 165 && actor >= 59 && actor <= 67 && raw == L"帝国城から帝国首都ベクタへのGotoMap")
        return &vector;
    if (map == 143 && actor >= 28 && actor <= 30 && raw == L"魔導研究所へ")
        return &vector_factory;
    if (map == 353 && actor == 5 && raw == L"迷いの森3から迷いの森4orワールドマップへのGoto")
        return &phantom_forest;
    return nullptr;
}

// These doors always have the same destination. Their scripts can also
// start a scene after the transfer.
constexpr int door_destination(int map, int id, int type, std::wstring_view raw)
{
    if (type != 2) return 0;
    if (map == 121 && id == 9 && raw == L"GotoMap&セッツァーとシドの会話イベント") return 122;
    if (map == 3 && id == 197 && raw == L"GotoMapとインイベントsc_e_0431用トリガー") return 16;
    if (map == 185 && id == 10 && raw == L"GotoMapとインイベントsc_e_0540用トリガー") return 180;
    return 0;
}
}
