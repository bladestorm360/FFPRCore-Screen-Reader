#pragma once
#include <string>
#include <string_view>
namespace field {
// Reviewed routine borders and passive bookkeeping remain native data, never
// scene destinations. Real conditional travel retains its named destination.
// This queries immutable identity metadata, independent of grouping/language.
bool event_route_only(const std::wstring& raw);
// The boarding contact and its parked model have different native roles.
inline bool ff6_blackjack_contact(int map, int id, int type, std::wstring_view raw)
{
    return map == 1 && id == 216 && type == 5 && raw == L"帝国兵領からブラックジャック号へのGotoMap";
}
inline bool ff6_airship_helm(int map, int id, int type, std::wstring_view raw)
{
    return type == 5 && ((map == 119 && id == 9 && raw == L"飛空艇を操縦") ||
                         (map == 268 && id == 4 && raw == L"飛空艇を発進するか選択"));
}
// Exact native actor contacts that present and initiate a boss encounter.
std::wstring reviewed_boss_name(const std::wstring& raw, int map_id, int entity_id, int object_type);
// A scene prompt may use physical subjects from reviewed metadata.
std::wstring scene_interaction_label(void* entity);
// The two Island Shrine controls show their current physical position.
std::wstring island_shrine_switch_label(void* entity);
std::wstring safe_event_label(void* entity, const std::wstring& type);
// Copied raw identifier only: immutable label table, safe on an owned worker.
std::wstring safe_event_label(const std::wstring& raw, const std::wstring& type);
// Copied native map/entity IDs resolve otherwise shared/empty developer names.
std::wstring safe_event_label(const std::wstring& raw, const std::wstring& type, int map_id, int entity_id, int object_type = -1);
}
