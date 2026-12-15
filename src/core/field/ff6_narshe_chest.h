#pragma once

#include <string_view>

namespace field::ff6_narshe {
enum class ChestState { Other, Locked, Closed, Open };

// Three native Entity placements share the seventh chest's sprite and tile.
// The active group supplies its state. The six normal chests have save flags.
inline ChestState chest_state(int game, int map, int actor, std::wstring_view raw, int layer, int x, int y)
{
    if (game != 6 || map != 16 || layer != 1 || x != 6 || y != 10) return ChestState::Other;
    if (actor == 22 && raw == L"鍵がかかっている") return ChestState::Locked;
    if (actor == 19 && raw == L"カラッポ！") return ChestState::Closed;
    if (actor == 24 && raw == L"カラッポ！_開封後") return ChestState::Open;
    return ChestState::Other;
}
}
