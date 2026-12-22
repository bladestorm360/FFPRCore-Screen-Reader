#include "event_labels.h"
#include "field_internal.h"
#include "map_state.h"
#include "../modtext.h"
#include <algorithm>
#include <iterator>
#include <string_view>

namespace field {
bool event_route_only(const std::wstring& raw) {
    const auto* identity=data::game_json("eventlabels").get(raw);
    return identity && identity->is_string() && (identity->s==L"World map transition" || identity->s==L"@route-only");
}
namespace {
ref::Class kDefaultProperty{"Last.Map","PropertyDefaultEntity"};
ref::Field fAsset{kDefaultProperty,"<AssetId>k__BackingField"};
std::wstring label_text(const std::wstring& label)
{
    // This reviewed metadata is pruned by both navigation producers. Keep a
    // safe generic fallback for callers that format before the baked filter.
    if (label == L"@route-only") return T(L"Event trigger");
    // Exact reviewed actor names reuse the game-specific entity catalog. This
    // payload is a proper name, never a script description or future outcome.
    constexpr std::wstring_view prefix = L"@name:";
    if (label.starts_with(prefix)) {
        const auto key = label.substr(prefix.size());
        const auto* entry = data::game_json("translation").get(key);
        if (entry && entry->is_object()) {
            if (modtext::lang() == L"ja") return key;
            const auto* value = entry->get(modtext::lang());
            if (!value) value = entry->get(L"en");
            if (value && value->is_string() && !value->s.empty()) return value->s;
        }
        return T(L"Interactive object");
    }
    return T(label);
}
}
std::wstring reviewed_boss_name(const std::wstring& raw, int map_id, int entity_id, int object_type)
{
    if (map_id <= 0 || entity_id < 0 || (object_type != 5 && object_type != 10)) return {};
    const auto key = L"@boss:" + std::to_wstring(map_id) + L":" + std::to_wstring(entity_id) +
        L":" + std::to_wstring(object_type) + L":" + raw;
    const auto* label = data::game_json("eventlabels").get(key);
    return label && label->is_string() && label->s.starts_with(L"@name:") ? label_text(label->s) : std::wstring();
}
namespace {
const json::Value* event_label(const std::wstring& raw, int map_id, int entity_id, int object_type)
{
    const auto& labels = data::game_json("eventlabels");
    if (map_id > 0 && entity_id >= 0) {
        const auto key = L"@object:" + std::to_wstring(map_id) + L":" + std::to_wstring(entity_id) +
            L":" + std::to_wstring(object_type) + L":" + raw;
        if (const auto* label = labels.get(key); label && label->is_string() && !label->s.empty()) return label;
    }
    const auto* label = labels.get(raw);
    return label && label->is_string() && !label->s.empty() ? label : nullptr;
}

const json::Value* event_label(void* entity)
{
    void* property = entity_property(entity);
    if (!property) return nullptr;
    if (kDefaultProperty.is(property)) {
        const auto asset = ref::rd<int32_t>(property, fAsset);
        const auto* label = data::game_json("eventlabels").get(L"@sprite:" + std::to_wstring(asset));
        if (label && label->is_string() && !label->s.empty()) return label;
    }
    return event_label(ref::rd_str(property, r::fPropName), current_map_id_or_user_data(),
                       ref::rd<int32_t>(property, r::fPropEntityId), ref::rd<int32_t>(property, r::fPropObjectType));
}

std::wstring event_fallback(const std::wstring& type)
{
    return type == L"Event" ? T(L"Event trigger") : T(L"Interactive object");
}
}

std::wstring scene_interaction_label(void* entity)
{
    // Keep reviewed physical subjects. Navigation metadata can also name
    // story outcomes, unrevealed characters and destinations.
    static constexpr std::wstring_view physical[] = {
        L"Altar", L"Bed", L"Bell", L"Book", L"Bookshelf", L"Bridge", L"Bucket", L"Cave entrance",
        L"Chain", L"Chest", L"Crystal", L"Door", L"Elevator", L"Engine", L"Escalator", L"Flame",
        L"Fountain", L"Gate", L"Helm", L"Hole", L"Iron gate", L"Ladder", L"Left", L"Lever", L"Locked Treasure Chest", L"Magic Circle", L"Mirror",
        L"Moving platform", L"Orb", L"Passage", L"Passage barrier", L"Piano", L"Pot", L"Right", L"Rock",
        L"Save Point", L"Stairs", L"Statue", L"Switch", L"Sword", L"Tablet", L"Telescope",
        L"Treasure Chest", L"Tree Roots", L"Urn", L"Vent", L"Wall", L"Warp Tile", L"Water current", L"Well", L"Window",
    };
    if (const auto* label = event_label(entity)) {
        const std::wstring_view name = label->s;
        // FFV's reviewed labels identify physical return controls. Other
        // titles also use these names for scripted vehicle acquisition.
        if (std::ranges::find(physical, name) != std::end(physical) ||
            ((name == L"Airship" || name == L"Submarine") && game::is(game::Id::FF5)) ||
            ((name == L"Blackjack" || name == L"@name:フック") && game::is(game::Id::FF6)))
            return label_text(label->s);
    }
    return T(L"Scene trigger");
}

std::wstring island_shrine_switch_label(void* entity)
{
    if (!game::is(game::Id::FF5) || current_map_id_or_user_data() != 430) return {};
    const auto* label = event_label(entity);
    if (!label || (label->s != L"Left switch" && label->s != L"Right switch")) return {};
    // The same flags select the vent destination and the visible lever pose.
    // Each manual switch writes only its own flag. Read it on the field owner.
    const int flag = label->s == L"Left switch" ? 167 : 168;
    auto name = label_text(label->s);
    const auto down = map_state::ready_scenario_flag(flag);
    if (down) return TF(L"{0}, {1}", {name, T(*down ? L"Down" : L"Up")});
    return name;
}

std::wstring safe_event_label(void* entity, const std::wstring& type)
{
    if (type == L"ToLayer") return T(L"Layer transition");
    if (type == L"Warp Tile") return T(L"Warp Tile");
    if (auto name = island_shrine_switch_label(entity); !name.empty()) return name;
    if (const auto* label = event_label(entity)) return label_text(label->s);
    return event_fallback(type);
}
std::wstring safe_event_label(const std::wstring& raw, const std::wstring& type)
{
    return safe_event_label(raw, type, 0, -1);
}
std::wstring safe_event_label(const std::wstring& raw, const std::wstring& type, int map_id, int entity_id, int object_type)
{
    if (type == L"ToLayer") return T(L"Layer transition");
    if (type == L"Warp Tile") return T(L"Warp Tile");
    if (const auto* label = event_label(raw, map_id, entity_id, object_type))
        return label_text(label->s);
    // Unknown future identifiers never fall back to raw names or unrevealed dialogue.
    return event_fallback(type);
}
}
