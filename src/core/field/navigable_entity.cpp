// Ports FF1 Field/NavigableEntity.cs (NavigableEntity and its TreasureChest, NPC, MapExit,
// SavePoint, Event, ScriptTrigger and Vehicle subclasses as one tagged struct).
//
// Vehicle names are game content, so each game keeps its own table (from that game's mod:
// FF1 NavigableEntity.cs, FF2 NavigableEntity.cs, FF3 NavigableEntity.cs, FF4 VehicleEntity.cs,
// FF5 NavigableEntity.cs, FF6 Field/NavigableEntity.cs). FF4, FF5 and FF6 prefer the vehicle's
// own message id.
#include <cmath>
#include <cstdio>
#include <cwctype>
#include "field_internal.h"
#include "ff5_flight.h"
#include "baked_map.h"
#include "baked_nav.h"
#include "ff5_flight.h"
#include "ronka_routes.h"
#include "../game.h"
#include "../fieldnav/vehicle_landing.h"
#include "../modtext.h"
#include "../text.h"
#include "../ui/preferences.h"

namespace field {
namespace {

constexpr float kRad2Deg = 57.29578f;

std::wstring burning_home_battle_name(const Entity& entity)
{
    if (!entity.raw_name_known || !entity.audio_hint.starts_with(L"sc_e_05") ||
        (entity.kind != Kind::NPC && entity.kind != Kind::Event) || !game::is(game::Id::FF6)) return {};

    // The twelve flame NPCs and the door ambush use Balloon formations.
    // Match the map, actor and script so the labels cannot leak to other rows.
    const int map = entity.remote() ? entity.remote_map_id : current_map_id();
    if (map == 420 && entity.kind == Kind::Event && entity.entity_id == 1 &&
        entity.audio_hint.starts_with(L"sc_e_0539:")) {
        return T(ui::prefs::storyline_spoilers_enabled() ? L"Battle with Flame Eater" : L"Boss Battle");
    }
    if (map == 414 && entity.kind == Kind::Event && entity.entity_id == 5 &&
        entity.audio_hint.starts_with(L"sc_e_0532:")) {
        return T(ui::prefs::storyline_spoilers_enabled() ? L"Battle with Balloons" : L"Battle");
    }
    if (entity.kind != Kind::NPC) return {};
    struct Flame {
        int map, entity_id;
        std::wstring_view script;
    };
    static constexpr Flame flames[] = {
        {413, 1, L"sc_e_0525:"}, {413, 2, L"sc_e_0526:"}, {413, 3, L"sc_e_0527:"},
        {414, 1, L"sc_e_0528:"}, {414, 2, L"sc_e_0529:"}, {414, 3, L"sc_e_0530:"}, {414, 4, L"sc_e_0531:"},
        {415, 1, L"sc_e_0533:"}, {415, 2, L"sc_e_0534:"}, {415, 3, L"sc_e_0535:"},
        {417, 1, L"sc_e_0536:"}, {417, 2, L"sc_e_0537:"},
    };
    for (const auto& flame : flames) {
        if (map == flame.map && entity.entity_id == flame.entity_id && entity.audio_hint.starts_with(flame.script)) {
            return T(ui::prefs::storyline_spoilers_enabled() ? L"Battle with Balloons" : L"Battle");
        }
    }
    return {};
}

/// .NET "F<n>" formatting: the exact value rounded half away from zero.
std::wstring fixed(float v, int decimals)
{
    double scale = decimals == 0 ? 1.0 : std::pow(10.0, decimals);
    double rounded = std::round(static_cast<double>(v) * scale) / scale;
    wchar_t buf[64];
    swprintf(buf, 64, L"%.*f", decimals, rounded);
    return buf;
}

std::wstring capitalize_first(std::wstring s)
{
    if (!s.empty() && std::iswlower(s[0])) s[0] = static_cast<wchar_t>(std::towupper(s[0]));
    return s;
}

std::wstring vehicle_name_ff1(int id)
{
    switch (id) {
    case 1: return T(L"Player");
    case 2: return T(L"Ship");
    case 3: return T(L"Airship");
    case 5: return T(L"Canoe");
    case 7: return T(L"LowFlying Airship");
    default: return TF(L"Vehicle {0}", {text::num(id)});
    }
}

/// FF2: null for anything that is not a vehicle (the caller falls back to the scanned name).
std::wstring vehicle_name_ff2(int id)
{
    switch (id) {
    case 2: return T(L"Ship");
    case 3:
    case 7:
    case 8: return T(L"Airship");
    case 5: return T(L"Canoe");
    case 6: return T(L"Submarine");
    case 9:
    case 10: return T(L"Chocobo");
    default: return L"";
    }
}

std::wstring vehicle_name_ff3(int id)
{
    switch (id) {
    case 1: return T(L"Player");
    case 2: return T(L"Ship");
    case 3:
    case 7:
    case 8: return T(L"Airship");
    case 6: return T(L"Submarine");
    case 0:
    case 4:
    case 5: return T(L"Vehicle");
    default: return TF(L"Vehicle {0}", {text::num(id)});
    }
}

std::wstring vehicle_name_ff4(int id)
{
    switch (id) {
    case 1: return T(L"Player");
    case 2: return T(L"Ship");
    case 3: return T(L"Enterprise");
    case 4: return T(L"Symbol");
    case 5: return T(L"Content");
    case 6: return T(L"Submarine");
    case 7: return T(L"Hovercraft");
    case 8: return T(L"Special Airship");
    case 9: return T(L"Yellow Chocobo");
    case 10: return T(L"Black Chocobo");
    case 11: return T(L"Boko");
    case 12: return T(L"Magical Armor");
    default: return TF(L"Vehicle {0}", {text::num(id)});
    }
}

std::wstring vehicle_name_ff5(int id)
{
    switch (id) {
    case 2: return T(L"ship");
    case 3: return T(L"airship");
    case 6: return T(L"submarine");
    case 7: return T(L"wind drake");
    case 9: return T(L"chocobo");
    case 10: return T(L"black chocobo");
    default: return T(L"Vehicle") + L" " + text::num(id);
    }
}

/// FF6 VehicleEntity.GetVehicleName's fallback table (MapConstants.TransportationType).
std::wstring vehicle_name_ff6(int id)
{
    switch (id) {
    case 2: return T(L"Ship");
    case 3: return T(L"Airship");
    case 6: return T(L"Submarine");
    case 7: return T(L"Low Flying Airship");
    case 8: return T(L"Special Airship");
    case 9: return T(L"Yellow Chocobo");
    case 10: return T(L"Black Chocobo");
    case 11: return T(L"Boko");
    case 12: return T(L"Magical Armor");
    default: return TF(L"Vehicle {0}", {text::num(id)});
    }
}

} // namespace

float vec_distance(unity::Vec3 a, unity::Vec3 b)
{
    float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return static_cast<float>(std::sqrt(static_cast<double>(dx * dx + dy * dy + dz * dz)));
}

/// NavigableEntity.GetDirection / FieldNavigationHelper.GetDirection.
std::wstring direction_name(unity::Vec3 from, unity::Vec3 to)
{
    float dx = to.x - from.x, dy = to.y - from.y;
    float angle = std::atan2(dx, dy) * kRad2Deg;
    if (angle < 0) angle += 360;
    if (angle >= 337.5 || angle < 22.5) return T(L"North");
    if (angle >= 22.5 && angle < 67.5) return T(L"Northeast");
    if (angle >= 67.5 && angle < 112.5) return T(L"East");
    if (angle >= 112.5 && angle < 157.5) return T(L"Southeast");
    if (angle >= 157.5 && angle < 202.5) return T(L"South");
    if (angle >= 202.5 && angle < 247.5) return T(L"Southwest");
    if (angle >= 247.5 && angle < 292.5) return T(L"West");
    if (angle >= 292.5 && angle < 337.5) return T(L"Northwest");
    return T(L"Unknown");
}

/// NavigableEntity.FormatSteps: "{steps:F1} step(s)", 16 units per step.
std::wstring format_steps(float distance)
{
    float steps = distance / 16.0f;
    std::wstring label = std::fabs(steps - 1.0f) < 0.1f ? T(L"step") : T(L"steps");
    return fixed(steps, 1) + L" " + label;
}

/// EventEntity.LocalizeTypeName: the raw English type is the internal key (ToLayerFilter
/// matches "ToLayer"); only the announcement is localized.
std::wstring localize_type_name(const std::wstring& type_name)
{
    if (type_name == L"Event" || type_name == L"NPC" || type_name == L"Vehicle") return T(type_name);
    if (type_name == L"Interactive Object") return T(L"Interactive Object");
    if (type_name == L"Interactive") return T(L"Interactive");
    if (type_name == L"Warp Tile") return T(L"Warp Tile");
    if (type_name == L"ToLayer") return T(L"Layer transition");
    if (type_name == L"Hidden Trigger") return T(L"Hidden Trigger");
    return type_name;
}

/// VehicleEntity.GetVehicleName's per-type fallback tables (the old mods' words). Empty = no
/// name (FF2's null). The game's own names come first: field::vehicle_display_name.
std::wstring vehicle_name(int id, const std::wstring& message_id)
{
    switch (game::current()) {
    case game::Id::FF2: return vehicle_name_ff2(id);
    case game::Id::FF3: return vehicle_name_ff3(id);
    case game::Id::FF4:
    case game::Id::FF5:
    case game::Id::FF6: {
        if (!message_id.empty()) {
            std::wstring msg = get_message(message_id, true);
            if (!msg.empty()) return msg;
        }
        if (game::is(game::Id::FF6)) return vehicle_name_ff6(id);
        return game::is(game::Id::FF4) ? vehicle_name_ff4(id) : vehicle_name_ff5(id);
    }
    default: return vehicle_name_ff1(id);
    }
}

// --- field_api.h -----------------------------------------------------------------------------

std::wstring vehicle_game_name(int transportation_id, const std::wstring& message_id)
{
    if (game::is(game::Id::FF5) && ff5_sailing_airship_flight(transportation_id))
        return T(L"Airship in sailing mode");
    // 1. The transportation master's own name (every game: the GPS labels use the same keys).
    if (!message_id.empty()) {
        std::wstring msg = text::clean(get_message(message_id, true));
        if (!msg.empty()) return msg;
    }
    // 2. A row without a message_id: the game module's key-item name for it (FF2's canoe and
    //    snowcraft, FF3's canoe). "<IC_IOBJ>Snowcraft": the icon markup is stripped.
    if (transportation_id > 0 && game::flags().vehicle_message_id) {
        if (const wchar_t* key = game::flags().vehicle_message_id(transportation_id)) {
            std::wstring msg = text::clean(get_message(key, true));
            if (!msg.empty()) return msg;
        }
    }
    return {};
}

std::wstring vehicle_display_name(int transportation_id, int type, const std::wstring& message_id)
{
    std::wstring name = vehicle_game_name(transportation_id, message_id);
    if (!name.empty()) return name;
    // 3. The old mods' per-type words.
    return vehicle_name(type, message_id);
}

// --- Entity --------------------------------------------------------------------------------

Category Entity::category() const
{
    switch (kind) {
    case Kind::TreasureChest: return Category::Chests;
    // The factory crane uses a native character actor for movement and
    // interaction. Its presentation is an object while its pose stays live.
    case Kind::NPC: return event_type == L"Interactive Object" ? Category::Objects : Category::NPCs;
    case Kind::MapExit: return Category::MapExits;
    case Kind::Vehicle: return Category::Vehicles;
    case Kind::SavePoint: return Category::SavePoints;
    case Kind::Landmark: return Category::UniqueLocations;
    // Scripted contacts keep their native activation and consumption.
    // Browsing can identify the actor or vehicle that the contact operates.
    case Kind::Event:
        if (event_type == L"NPC") return Category::NPCs;
        if (event_type == L"Vehicle") return Category::Vehicles;
        return event_type == L"Interactive Object" || event_type == L"Interactive"
            ? Category::Objects : Category::Events;
    default: return Category::Events;   // Event, ScriptTrigger
    }
}

int Entity::priority() const
{
    switch (kind) {
    case Kind::MapExit: return 1;
    case Kind::SavePoint: return 2;
    case Kind::TreasureChest: return 3;
    case Kind::NPC: return 4;
    case Kind::ScriptTrigger: return 5;
    case Kind::Event: return 8;
    case Kind::Vehicle: return 10;
    case Kind::Landmark: return 8;
    }
    return 8;
}

bool Entity::blocks_pathing() const
{
    return kind == Kind::TreasureChest || kind == Kind::NPC || kind == Kind::MapExit;
}

bool Entity::is_interactive() const
{
    return kind != Kind::Landmark && (kind != Kind::TreasureChest || !is_opened());
}

/// IsAlive: the backing FieldEntity is still present (vehicle-only triggers stay listed while
/// the game hides them for another vehicle). A ScriptTrigger has no backing entity.
bool Entity::is_alive() const
{
    if (local_baked_map_id) {
        if (local_baked_map_id != current_map_id()) return false;
        if (ronka_routes::landing_marker(static_cast<int>(game::current()), local_baked_map_id, entity_id, audio_hint)) {
            const auto vehicle = current_vehicle();
            return vehicle.valid && vehicle.id == kFf5PostRonkaAirship;
        }
        return true;
    }
    if (kind == Kind::ScriptTrigger) return true;
    if (remote()) return true;   // another floor, from the baked data: nothing live to check
    if (!game || !live_entity(game)) return false;
    if (game_class && il2cpp::object_class(game) != game_class) return false;
    if (hovercraft_is_carried()) return true; // attached cargo remains listable without an active boarding collider
    if (kind == Kind::NPC && !npc_navigation_available(game)) return false;
    if(kind==Kind::TreasureChest && pickup && is_opened())return false;
    if(kind==Kind::NPC && baked::submap_by_map_id(current_map_id())) {
        baked_route::Cell cell;
        if(!baked_nav::cell_at(field::map_handle(),position(),cell))return false;
    }
    if (kind == Kind::Event && r::kFieldMapObjectDefault.is(game) &&
        !call_virtual_bool(r::mMapObjectGetCanAction, game)) return false;
    return entity_is_present(game);
}

bool Entity::hovercraft_is_carried() const
{
    return kind==Kind::Vehicle && transportation_id==2 && game::is(game::Id::FF4) &&
           ffpr::fieldnav::vehicle_landing::hovercraft_carried()==std::optional<bool>(true);
}

/// Position: NPCs and vehicles read the live position. Other rows keep the
/// position from the scan.
unity::Vec3 Entity::position() const
{
    if ((kind == Kind::NPC || kind == Kind::Vehicle) && live_entity(game)) {
        if (void* tr = unity::transform(game)) {
            // The cargo transform is parented to the Enterprise. Its local
            // offset is relative to that aircraft, whose pose is map-local.
            if(hovercraft_is_carried())
                if(void* carrier=unity::parent(tr))return unity::local_position(carrier);
            return unity::local_position(tr);
        }
    }
    return pos;
}

/// TreasureChestEntity.IsOpened: read live from the game entity.
bool Entity::is_opened() const
{
    if (live_entity(game) && r::kFieldTresureBox.is(game)) return treasure_opened(game);
    return opened;
}

std::wstring Entity::display_name() const
{
    // Read the preference when speaking so it also applies to cached rows.
    // The original names keep identifying the same live and remote routes.
    if (auto battle = burning_home_battle_name(*this); !battle.empty()) return battle;
    if (kind == Kind::TreasureChest && locked_chest) return T(L"Locked Treasure Chest");
    // Remote chests use copied save flags; unknown state must not become Unopened.
    const auto chest_name = kind == Kind::TreasureChest && !ui::prefs::spoil_treasure_chest_contents_enabled()
        ? T(pickup?L"Treasure":L"Treasure Chest") : name;
    if(kind==Kind::TreasureChest && pickup)return chest_name;
    if (remote() && kind == Kind::TreasureChest && !opened_known) return chest_name;
    switch (kind) {
    case Kind::TreasureChest:
        return TF(is_opened() ? L"Opened {0}" : L"Unopened {0}", {chest_name});
    case Kind::NPC:
        return shop ? name + L" (" + T(L"shop") + L")" : name;
    case Kind::Vehicle: {
        std::wstring n = vehicle_display_name(transportation_id, transport_id, message_id);
        if (n.empty()) return name;
        // FF5's names reuse lowercase keys that "On {0}" speaks mid-sentence; its entity list
        // capitalises the first letter for display only.
        return game::is(game::Id::FF5) ? capitalize_first(n) : n;
    }
    default:
        return name;
    }
}

std::wstring Entity::type_name() const
{
    switch (kind) {
    case Kind::TreasureChest: return T(pickup?L"Treasure":L"Treasure Chest");
    case Kind::NPC: return event_type == L"Interactive Object" ? T(L"Interactive Object") : T(L"NPC");
    case Kind::MapExit: return T(L"Map Exit");
    case Kind::SavePoint: return T(L"Save Point");
    case Kind::Vehicle: return T(L"Vehicle");
    case Kind::Landmark: return T(L"Landmark");
    default: return localize_type_name(event_type);   // Event, ScriptTrigger
    }
}

/// Distances require a current direct route; floor/state labels are independent of it.
std::wstring Entity::format_description(unity::Vec3 player_pos, bool directly_reachable,
                                        const std::wstring& route_note) const
{
    if(hovercraft_is_carried())return display_name()+L" ("+T(L"Carried by the Enterprise")+L") - "+type_name();
    // Another floor (user, 2026-10-11): "{name} ({floor}) - {type}". Steps and a direction
    // mean nothing across floors.
    if (remote()) return display_name() + L" (" + floor_name + L")" +
        (route_note.empty()?std::wstring():L" ("+route_note+L")") + L" - " + type_name();
    if (!directly_reachable)
        return display_name() + (route_note.empty() ? std::wstring() : L" (" + route_note + L")") + L" - " + type_name();
    unity::Vec3 p = position();
    float distance = vec_distance(player_pos, p);
    std::wstring dir = direction_name(player_pos, p);
    return display_name() + L" (" + format_steps(distance) + L" " + dir + L") - " + type_name();
}

} // namespace field
