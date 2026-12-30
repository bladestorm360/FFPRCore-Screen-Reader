// Ports FF1 Field/EntityScanner.cs, Field/EntityDetectors/*.cs (the detector chain, in priority
// order), Field/FilterContext.cs and Core/Filters/*.cs (IEntityFilter, PathfindingFilter,
// ToLayerFilter).
//
// From the later FF2-FF5 mods: vehicle trigger pads are merged to their nearest tile when
// game::flags().has_vehicle_pads (FF2 EntityScanner.DeduplicateVehiclePads, used by FF2, FF4,
// FF5). Scenery and vehicle-hidden entities are FF1's own (FieldEntityState).
//
// EntityDetectionContext.TypeName is the entity's runtime class name. (In the C# mod it was
// the Il2CppInterop wrapper's type, usually the static type FieldEntity.)
#include <algorithm>
#include <atomic>
#include <map>
#include <unordered_set>
#include "entity_translator.h"
#include "npc_names.h"
#include "entity_filter.h"
#include "ff5_istory_b5.h"
#include "save_points.h"
#include "party_entities.h"
#include "capture_budget.h"
#include "event_labels.h"
#include "field_api.h"
#include "field_internal.h"
#include "ff6_scripted_exits.h"
#include "ff6_factory.h"
#include "ff6_phantom_train.h"
#include "ff6_narshe_arrivals.h"
#include "ff6_narshe_chest.h"
#include "ff5_flight.h"
#include "ff5_merged_world_contacts.h"
#include "kuza_navigation.h"
#include "ff5_boko_lap.h"
#include "airship_transitions.h"
#include "nautilus_surface.h"
#include "world_landmarks.h"
#include "floating_border.h"
#include "map_names.h"
#include "object_cache.h"
#include "path_search.h"
#include "baked_nav.h"
#include "../game.h"
#include "../background.h"
#include "../worker_job.h"
#include "../frame.h"
#include "../system/system.h"
#include "../say.h"
#include "../fieldnav/map_transition.h"
#include "map_state.h"
#include "../../games/ff6/sealed_gate_chests.h"
#include "../hooks.h"
#include "../il2cpp.h"
#include "../log.h"
#include "../modtext.h"
#include "../settings.h"
#include "../text.h"
#include "../ui/preferences.h"

namespace field {

// =========================================================================================
// FilterContext
// =========================================================================================
FilterContext::FilterContext()
{
    player_controller = cache::get(r::kFieldPlayerController);
    if (!player_controller) player_controller = cache::refresh(r::kFieldPlayerController);
    if (!player_controller) return;
    field_player = ref::rd<void*>(player_controller, r::fFieldPlayer);
    map_handle = ref::rd<void*>(player_controller, r::fMapHandle);
    void* tr = field_player ? unity::transform(field_player) : nullptr;
    if (tr) player_position = unity::local_position(tr);   // localPosition for pathfinding
}

namespace {

using Vec3 = unity::Vec3;
bool surface_target(const Entity& e) {
    return nautilus_surface::matches(static_cast<int>(game::current()),e.local_baked_map_id,
        {e.cell_layer,e.cell_x,e.cell_y},e.entity_id,e.audio_hint);
}
constexpr int kCanoe = 5;   // FF1Constants.TransportTypes.CANOE (the Content slot)
constexpr int kObjTransportationEventAction = 21;

bool contains(const std::wstring& s, const wchar_t* part) { return s.find(part) != std::wstring::npos; }

// =========================================================================================
// Filters (Core/Filters)
// =========================================================================================

/// PathfindingFilter (OnCycle), three ways since 2026-10-11 (user): "Current floor" lists only
/// what walking reaches on this sub-map; "Current map with vehicles" adds what a vehicle the
/// party has here reaches; "Current map" lists everything, and a target cut off on this floor
/// is routed through another floor. The old on/off setting maps to floor / map.
int pathfinding_mode()
{
    int mode = settings::get_int(ui::prefs::kPathfindingFilterMode, -1);
    if (mode < 0) mode = settings::get_bool("PathfindingFilter", false) ? ui::prefs::kFilterCurrentFloor : ui::prefs::kFilterCurrentMap;
    return std::clamp(mode, 0, ui::prefs::kPathfindingFilterModeMax);
}
int inventory_mode(int map_id)
{
    const int mode = pathfinding_mode();
    if (mode != ui::prefs::kFilterWorldMap || !game::is(game::Id::FF5)) return mode;
    // On arrival inside a town or dungeon, publish its live actors and
    // connected floors. Keep the saved filter for the return to a world map.
    const auto* map = baked::submap_by_map_id(map_id);
    return map && map->world ? mode : ui::prefs::kFilterCurrentMap;
}
bool literal_inventory() {
    return pathfinding_mode()==ui::prefs::kFilterCurrentMap||pathfinding_mode()==ui::prefs::kFilterWorldMap;
}
bool pathfinding_enabled() { return !literal_inventory(); }

bool flight_inventory(int map_id, const VehicleState& vehicle)
{
    if (!literal_inventory() || !game::is(game::Id::FF5) || !vehicle.valid ||
        !ff5_flight(vehicle.id, vehicle.type)) return false;
    const auto* map = baked::submap_by_map_id(map_id);
    return map && map->world;
}

bool pathfinding_passes(const EntityPtr& e, const FilterContext& ctx)
{
    if (!e || !e->is_alive()) return false;
    if (e->kind == Kind::Landmark && scanner::category() == Category::UniqueLocations) return true;
    if (e->hovercraft_is_carried()) return true;
    // This local synthetic row was already proved reachable in the current
    // owned vehicle snapshot; publication invalidates it on map/vehicle movement.
    if((e->aerial_transition||surface_target(*e)) && e->local_baked_map_id==current_map_id_or_user_data())return true;
    // Another floor's entry exists only under "Current map", which lists everything.
    if (e->remote()) return literal_inventory();
    if (!pathfinding_enabled()) return true;
    // A vehicle-only trigger hidden for the current vehicle is not a walking target: it is
    // reached by boarding its vehicle, so the walking path test does not apply.
    if (e->game && entity_is_hidden_by_vehicle(e->game)) return true;
    if (!ctx.player_controller) return false;
    // Read the completed baked reachability flood; no native search/window limit.
    PathInfo p = find_path_to_quick(ctx.player_position, e->position(), ctx.map_handle, ctx.field_player,
                                    e->kind == Kind::Landmark ? TargetKind::GroundSpot : TargetKind::Infer,
                                    pathfinding_mode() == ui::prefs::kFilterCurrentMapWithVehicles);
    return p.success;
}

/// ToLayerFilter: hides layer transitions (OnAdd). Its IsEnabled is the "ToLayerFilter" setting.
bool to_layer_enabled() { return settings::get_bool("ToLayerFilter", false); }

bool to_layer_passes(const EntityPtr& e) { return !(e->kind == Kind::Event && e->event_type == L"ToLayer"); }

// =========================================================================================
// Detection (EntityDetectors)
// =========================================================================================

/// EntityDetectionContext: shared data for one detection pass; the property and its object
/// type are read lazily.
struct Context {
    void* fe = nullptr;
    Vec3 position{};
    std::wstring type_name;
    std::wstring go_name;
    std::wstring go_lower;
    bool is_active = true;
    bool is_event_trigger = false;

    void* property()
    {
        if (!property_resolved_) { property_ = entity_property(fe); property_resolved_ = true; }
        return property_;
    }
    int object_type()
    {
        if (object_type_ == -2) object_type_ = object_type_of(property());
        return object_type_;
    }

private:
    void* property_ = nullptr;
    bool property_resolved_ = false;
    int object_type_ = -2;
};

enum class Result { NotHandled, Skip, Detected };

struct Detection {
    Result result = Result::NotHandled;
    EntityPtr entity;
};

Detection skip() { return {Result::Skip, nullptr}; }
Detection not_handled() { return {}; }
Detection detected(EntityPtr e) { return {Result::Detected, std::move(e)}; }

EntityPtr make(Kind kind, Context& c, const std::wstring& name)
{
    auto e = std::make_shared<Entity>();
    e->kind = kind;
    if (void* property = c.property(); property && r::fPropEntityId.get() >= 0)
        e->entity_id = ref::rd<int32_t>(property, r::fPropEntityId);
    e->game = c.fe;
    e->game_class = il2cpp::object_class(c.fe);
    e->pos = c.position;
    e->name = name;
    e->converted_name = name;
    e->audio_hint = (c.property() ? ref::rd_str(c.property(),r::fPropName) : std::wstring()).substr(0,256);
    e->raw_name_known=!e->audio_hint.empty();
    if (e->audio_hint.empty()) e->audio_hint = c.go_name.substr(0,256);
    e->audio_door = (kind==Kind::MapExit || kind==Kind::Event || kind==Kind::ScriptTrigger)
        && (contains(c.go_lower,L"door") || contains(e->audio_hint,L"ドア") || contains(e->audio_hint,L"扉"));
    return e;
}

/// The game module's placeholder list (game::Flags::placeholder_entity), asked with the raw
/// property name, or the object name when the property has none or says "NPC": FF2's
/// IsPlaceholderEntity, applied where its EntityScanner applied it (NPCs, event triggers and
/// interactive objects). No list in the other games.
bool placeholder(Context& c)
{
    bool (*fn)(const wchar_t*) = game::flags().placeholder_entity;
    if (!fn) return false;
    std::wstring raw = c.property() ? ref::rd_str(c.property(), r::fPropName) : std::wstring();
    if (text::is_blank(raw) || raw == L"NPC") raw = c.go_name;
    return fn(raw.c_str());
}

// This native control manually launches the ship and chooses its vehicle in
// the arrival script. Keep the underlying event so it routes to an interaction.
bool ff5_airship_control(int map, int id, int object_type, std::wstring_view raw)
{
    if (!game::is(game::Id::FF5) || object_type != int(baked::ObjType::Entity)) return false;
    return (map == 296 && id == 44 && raw == L"ワールドマップ") ||
           (map == 606 && id == 6 && raw == L"sc_e_XXXX:次元の狭間から出る");
}

bool cave_submarine_control(int map, int id, int object_type, std::wstring_view raw)
{
    // The merged-world Cave Submarine copies board the craft via Confirm.
    // The event row keeps that approach even though it belongs in Vehicles.
    return game::is(game::Id::FF5) && (map == 620 || map == 622 || map == 624) && id == 63 &&
        object_type == int(baked::ObjType::Entity) && raw == L"海底へ";
}

EntityPtr make_event(Context& c, const std::wstring& type)
{
    EntityPtr e = make(Kind::Event, c, safe_event_label(c.fe, type));
    e->event_type = type;
    if (type == L"Interactive" || type == L"Interactive Object") {
        const int map = current_map_id_or_user_data();
        if (ff5_airship_control(map, e->entity_id, c.object_type(), e->audio_hint) ||
            cave_submarine_control(map, e->entity_id, c.object_type(), e->audio_hint)) {
            e->event_type = L"Vehicle";
        } else if (auto name = reviewed_boss_name(e->audio_hint, map, e->entity_id, c.object_type()); !name.empty()) {
            e->name = e->converted_name = std::move(name);
            e->event_type = L"NPC";
        }
    }
    return e;
}

EntityPtr make_vehicle(Context& c, const std::wstring& name, int type, const std::wstring& message_id = L"",
                       int transportation_id = 0)
{
    EntityPtr e = make(Kind::Vehicle, c, name);
    e->transport_id = type;
    e->transportation_id = transportation_id;
    e->message_id = message_id;
    return e;
}

EntityPtr make_exit(Context& c, const std::wstring& name, int dest_id, const std::wstring& dest_name)
{
    EntityPtr e = make(Kind::MapExit, c, name);
    e->dest_map_id = dest_id;
    e->dest_name = dest_name;
    return e;
}

/// PlayerFilter (0): the player is never a target.
Detection player_filter(Context& c)
{
    if (contains(c.type_name, L"FieldPlayer") || contains(c.go_lower, L"player")) return skip();
    return not_handled();
}

/// VehicleDetector (10): vehicles from Transportation.ModelList (VehicleTypeMap). Before the
/// visual-effect filter, since vehicles use ResidentCharaEntity game objects.
Detection vehicle_detector(Context& c)
{
    int type = 0;
    int transportation_id = 0;
    std::wstring message_id;
    if (!vehicle_type_of(c.fe, type, transportation_id, message_id)) return not_handled();
    // The canoe is an auto-used key item (summoned at canals), not a walk-to vehicle.
    if (type == kCanoe) return skip();
    std::wstring name = vehicle_display_name(transportation_id, type, message_id);
    if (name.empty()) name = T(L"Vehicle");   // FF2's table has no name for this type
    return detected(make_vehicle(c, name, type, message_id, transportation_id));
}

/// VisualEffectFilter (20): party members, visual effects and inactive objects.
Detection visual_effect_filter(Context& c)
{
    // They are physical route blockers, not new NPC destinations. Navigation
    // captures them before applying this display-only detector chain.
    if(party_entities::is_native(c.fe))return skip();
    const std::wstring& lower = c.go_lower;
    if (contains(lower, L"residentchara") || contains(lower, L"resident")) return skip();
    if (!c.is_event_trigger) {
        if (contains(lower, L"fieldeffect") || contains(lower, L"scrolldummy") || contains(lower, L"scroll") ||
            contains(lower, L"tileanim") || contains(lower, L"pointin") || contains(lower, L"opentrigger") ||
            (contains(lower, L"effect") && !contains(lower, L"object")))
            return skip();
    }
    if (!c.is_active) return skip();
    return not_handled();
}

EntityPtr create_map_exit(Context& c)
{
    int dest = goto_map_destination_id(c.fe);
    std::wstring dest_name = resolve_map_name(dest);
    const ff6_narshe::ArrivalLabel* arrival = nullptr;
    if (game::is(game::Id::FF6) && (dest == 3 || dest == 18)) {
        const int origin = current_map_id_or_user_data();
        if (ff6_narshe::names_arrival(origin, dest))
            arrival = ff6_narshe::arrival(origin, dest, goto_map_arrival_point(c.fe));
    }
    ff6_narshe::append_arrival(dest_name, arrival);
    std::wstring exit_name = !dest_name.empty() ? TF(L"Exit to {0}", {dest_name}) : T(L"Exit");
    auto exit=make_exit(c,exit_name,dest,dest_name);
    if (arrival) exit->named_arrival_point = arrival->point;
    exit->audio_exit=true;
    return exit;
}

// Scripted movement edges can land on another part of the same floor.
bool leaves_floor(int origin, int destination) {
    return destination > 0 && destination != origin;
}

bool ff6_blackjack_model(int map, int id, int type, std::wstring_view raw)
{
    return map == 1 && id == 219 && type == int(baked::ObjType::AnimEntity) && raw == L"帝国兵領のブラックジャック号";
}

Detection ff6_scripted_contact_detector(Context& c)
{
    if (!game::is(game::Id::FF6)) return not_handled();
    const auto type = c.object_type();
    if (type != int(baked::ObjType::Entity) && type != int(baked::ObjType::AnimEntity) &&
        type != int(baked::ObjType::Event)) return not_handled();
    auto* property = c.property();
    if (!property || r::fPropEntityId.get() < 0) return not_handled();
    const auto id = ref::rd<int32_t>(property, r::fPropEntityId);
    namespace gate_contact = ffpr::ff6::sealed_gate;
    if (id == gate_contact::gate_approach || (id >= 8 && id <= 10)) {
        const int map = current_map_id_or_user_data();
        const bool approach = gate_contact::gate_trigger(map, id, type);
        if (approach || gate_contact::gate_barrier(map, id, type)) {
            if (approach ? map_state::ready_scenario_flag(gate_contact::gate_scene) == 1 :
                           id != gate_contact::blocked_gate) return skip();
            auto gate = make(Kind::Event, c, T(L"Sealed Gate"));
            gate->event_type = L"Interactive Object";
            return detected(std::move(gate));
        }
    }
    if (id != 4 && id != 9 && id != 10 && id != 197 && id != 216 && id != 219) return not_handled();
    const auto map = current_map_id_or_user_data();
    if (map != 1 && map != 3 && map != 119 && map != 121 && map != 185 && map != 268) return not_handled();
    const auto raw = ref::rd_str(property, r::fPropName);
    if (const int destination = ff6_scripted_exits::door_destination(map, id, type, raw)) {
        const auto name = resolve_map_name(destination);
        auto exit = make_exit(c, TF(L"Exit to {0}", {name}), destination, name);
        exit->audio_exit = exit->audio_door = true;
        return detected(std::move(exit));
    }
    if (ff6_airship_helm(map, id, type, raw)) return detected(make_event(c, L"Interactive Object"));
    if (ff6_blackjack_model(map, id, type, raw)) return skip();
    if (!ff6_blackjack_contact(map, id, type, raw)) return not_handled();

    // Follow the scripted contact's native approach and interaction.
    auto entity = make_event(c, L"Event");
    entity->event_type = L"Vehicle";
    return detected(std::move(entity));
}

/// GotoMapDetector (50): map exits (GotoMapEventEntity, ObjectType 3).
/// (PropertyTelepoPoint).
Detection goto_map_detector(Context& c)
{
    if (r::kGotoMapEventEntity.is(c.fe)) return detected(create_map_exit(c));
    if (contains(c.go_lower, L"gotomap") || c.object_type() == 3) return detected(create_map_exit(c));

    if (game::is(game::Id::FF6) && c.object_type() == kObjTransportationEventAction) {
        auto* property = c.property();
        if (r::kPropertyEvent.is(property)) {
            const auto raw = ref::rd_str(property,r::fPropName);
            const int destination = ff6_scripted_exits::landing_destination(current_map_id_or_user_data(),
                ref::rd<int32_t>(property,r::fEventScriptId),raw);
            if (destination) {
                const auto name = resolve_map_name(destination);
                auto exit = make_exit(c,TF(L"Exit to {0}",{name}),destination,name);
                exit->vehicle_pad = raw;
                exit->audio_exit = true;
                return detected(exit);
            }
        }
    }

    if(c.is_event_trigger&&baked_nav::prepared()&&!entity_is_scenery(c.fe)&&!placeholder(c)) {
        // Prepared immutable ID index: no script parsing/grid decoding or
        // whole-map scan on this native callback. Each game supplies its own bake.
        const int map_id=current_map_id_or_user_data();
        const auto* map=baked::submap_by_map_id(map_id);
        auto* property=c.property();
        if(map&&property) {
            baked_route::Cell cell;
            if(baked_nav::cell_at(field::map_handle(),c.position,cell)) {
                const int id=ref::rd<int32_t>(property,r::fPropEntityId);
                const auto raw=ref::rd_str(property,r::fPropName);
                // The owned worker publishes one reachable Saronia event,
                // independently of native scene-actor detector availability.
                if(game::is(game::Id::FF3)&&current_map_id_or_user_data()==4&&raw==L"飛空艇大破"&&r::kPropertyEvent.is(property)&&
                   air_transitions::saronia_entry(3,4,ref::rd<int32_t>(property,r::fEventScriptId),raw))return skip();
                if(map->world && event_route_only(raw))return skip();
                if(map->world && air_transitions::possible_raw(static_cast<int>(game::current()),current_map_id_or_user_data(),raw) && r::kPropertyEvent.is(property) &&
                   air_transitions::match(3,current_map_id_or_user_data(),ref::rd<int32_t>(property,r::fEventScriptId),raw))return skip();
                if(baked::transition_helper_at(baked::grids(*map),id,raw,cell.x,cell.y))return skip();
                const auto* branch = game::is(game::Id::FF6) ? ff6_scripted_exits::branch(map_id, id, raw) : nullptr;
                if (branch && baked::world_exit_at(baked::grids(*map), id, raw, cell.x, cell.y, branch->before)) {
                    const int destination = branch->destination(map_state::ready_scenario_flag(branch->receipt));
                    std::wstring name;
                    if (branch == &ff6_scripted_exits::vector) name = resolve_map_name(branch->before);
                    else if (branch == &ff6_scripted_exits::phantom_forest && destination == branch->after) name = T(L"World Map");
                    else if (destination) name = resolve_map_name(destination);
                    auto entity = make_exit(c, name.empty() ? T(L"Map Exit") : TF(L"Exit to {0}", {name}), destination, name);
                    entity->audio_exit = true;
                    return detected(entity);
                }
                if(game::is(game::Id::FF5)) {
                    const auto* passage=ff5_kuza::passage(map_id,id);
                    const bool sealed_exit=ff5_kuza::sealed_room_exit(map_id,id);
                    const int script=(passage||sealed_exit)&&r::kPropertyEvent.is(property)
                        ? ref::rd<int32_t>(property,r::fEventScriptId) : 0;
                    if(passage&&script==passage->script) {
                        const auto merged=map_state::ready_scenario_flag(ff5_kuza::merged_world_flag);
                        const int destination=passage->destination(merged==1);
                        const auto name=resolve_map_name(destination);
                        auto exit=make_exit(c,TF(L"Exit to {0}",{name}),merged?destination:0,name);
                        exit->audio_exit=true;
                        return detected(exit);
                    }
                    if (sealed_exit && script == ff5_kuza::sealed_room_script) {
                        const auto destination=ff5_kuza::sealed_room_destination(map_state::ready_scenario_flag);
                        if (destination && *destination > 0) {
                            const auto name=resolve_map_name(*destination);
                            auto exit=make_exit(c,TF(L"Exit to {0}",{name}),*destination,name);
                            exit->audio_exit=true;
                            return detected(exit);
                        }
                    }
                }
                if(const auto* exit=baked::world_exit_at(baked::grids(*map),id,raw,cell.x,cell.y);
                   exit&&leaves_floor(map_id,exit->a)&&!(exit->d&baked::kAutomaticCurrent)) {
                    const auto* target=baked::submap_by_map_id(exit->a);
                    const auto destination=target&&target->world?T(L"World Map"):resolve_map_name(exit->a);
                    auto entity=make_exit(c,TF(L"Exit to {0}",{destination}),exit->a,destination);
                    entity->audio_exit=true;return detected(entity);
                }
                if(baked::branching_world_exit_at(baked::grids(*map),id,raw,cell.x,cell.y)) {
                    const auto destination=T(L"World Map");
                    auto exit=make_exit(c,TF(L"Exit to {0}",{destination}),0,destination);
                    exit->audio_exit=true;
                    exit->branching_world_exit=true;
                    return detected(exit);
                }
            }
        }
    }
    void* prop = c.property();
    if (prop && r::kPropertyTelepoPoint.is(prop)) {
        return skip(); // Teleport return-cache metadata; no native entity is created
    }
    return not_handled();
}

/// TreasureChestDetector (60): FieldTresureBox (the game's spelling), then names.
Detection treasure_detector(Context& c)
{
    if (game::is(game::Id::FF6) && c.object_type() == int(baked::ObjType::Entity) &&
        current_map_id_or_user_data() == 16 && c.property() && r::fPropEntityId.get() >= 0) {
        baked_route::Cell cell;
        if (baked_nav::cell_at(field::map_handle(), c.position, cell)) {
            const auto state = ff6_narshe::chest_state(6, 16, ref::rd<int32_t>(c.property(), r::fPropEntityId),
                ref::rd_str(c.property(), r::fPropName), cell.layer, cell.x, cell.y);
            if (state != ff6_narshe::ChestState::Other) {
                auto chest = make(Kind::TreasureChest, c, T(L"Treasure Chest"));
                chest->locked_chest = state == ff6_narshe::ChestState::Locked;
                chest->opened = state == ff6_narshe::ChestState::Open;
                return detected(std::move(chest));
            }
        }
    }
    if (game::is(game::Id::FF6) && current_map_id_or_user_data() == ff6_phantom_train::side_room &&
        c.property() && c.object_type() == int(baked::ObjType::Entity) && r::fPropEntityId.get() >= 0 &&
        ff6_phantom_train::scripted_chest(6, ff6_phantom_train::side_room,
            ref::rd<int32_t>(c.property(), r::fPropEntityId), ref::rd_str(c.property(), r::fPropName))) {
        return detected(make(Kind::TreasureChest, c, T(L"Treasure Chest")));
    }
    if (game::is(game::Id::FF5) && current_map_id_or_user_data() == ff5_istory_b5::map &&
        c.property() && r::fPropEntityId.get() >= 0) {
        const int actor = ref::rd<int32_t>(c.property(),r::fPropEntityId);
        if (r::kPropertyTresureBox.is(c.property()) && (actor == 3 || actor == 4)) return skip();
        if (c.object_type() == int(baked::ObjType::Entity)) {
            const auto raw = ref::rd_str(c.property(),r::fPropName);
            if (const auto* chest = ff5_istory_b5::chest(5,ff5_istory_b5::map,actor,raw)) {
                baked_route::Cell cell;
                if (!baked_nav::cell_at(field::map_handle(),c.position,cell) ||
                    cell.x != chest->cell.x || cell.y != chest->cell.y) return skip();
                auto name = ui::prefs::spoil_treasure_chest_contents_enabled() ?
                    resolve_item_name(chest->content) : std::wstring{};
                auto entity = make(Kind::TreasureChest,c,name.empty() ? T(L"Treasure Chest") : name);
                entity->opened = actor == chest->opened_actor;
                return detected(std::move(entity));
            }
        }
    }
    bool hit = r::kFieldTresureBox.is(c.fe);
    if (!hit) {
        const std::wstring& lower = c.go_lower;
        hit = contains(lower, L"treasure") || contains(lower, L"tresure") || contains(lower, L"chest") ||
              contains(c.type_name, L"Treasure") || contains(c.type_name, L"Tresure");
    }
    if (!hit) return not_handled();
    if (game::is(game::Id::FF5) && current_map_id_or_user_data() == 183 &&
        r::kPropertyTresureBox.is(c.property()) && r::fPropEntityId.get() >= 0 &&
        filter_worker::shop_display_chest(5,183,ref::rd<int32_t>(c.property(),r::fPropEntityId))) return skip();
    bool opened = treasure_opened(c.fe);
    std::wstring contents = ui::prefs::spoil_treasure_chest_contents_enabled() ? treasure_contents(c.property()) : std::wstring();
    EntityPtr e = make(Kind::TreasureChest, c, !contents.empty() ? contents : T(L"Treasure Chest"));
    e->opened = opened;
    e->pickup=r::kPropertyTresureBox.is(c.property()) && ref::rd<bool>(c.property(),r::fTreasurePickUp);
    if(e->pickup && opened)return skip();
    if(e->pickup && contents.empty())e->name=T(L"Treasure");
    return detected(e);
}

/// NPCDetector (70): talk targets and scripted contact encounters. CanAction is
/// deliberately false for action 9 (FF6's Terra defense and moving monsters).
Detection npc_detector(Context& c)
{
    if (!r::kFieldNonPlayer.is(c.fe)) return not_handled();
    if (!npc_navigation_available(c.fe)) return skip();
    const int map = current_map_id_or_user_data();
    if(baked::submap_by_map_id(map)) {
        baked_route::Cell cell;
        // Native staging can leave a script-bearing actor active at (30000,
        // 30000). Physical map bounds, not distance from the player, decide
        // whether that live actor can be a destination.
        if(!baked_nav::cell_at(field::map_handle(),c.position,cell))return skip();
    }
    // FF2's vehicle spawn NPCs (the Dreadnought flying over the world map, the airship) have an
    // action but no script or message; the game's CanAction cannot tell (user, 2026-10-10).
    if (placeholder(c)) {
        void* property = c.property();
        const bool scripted = property && r::kPropertyEvent.is(property) && ref::rd<int32_t>(property, r::fEventScriptId) > 0;
        const bool message = property && r::kPropertyTalk.is(property) && !ref::rd_str(property, r::fTalkMessageKey).empty();
        // A ready, native-actionable NPC with a script/message is a talk target,
        // including animals/monsters that share names with cutscene placeholders.
        if (!scripted && !message) return skip();
    }

    EntityPtr e = make(Kind::NPC, c, npc_navigation_name(c.fe, &c.go_name));
    if (game::is(game::Id::FF6) && ff6_factory::crane(map, e->entity_id, e->audio_hint))
        e->event_type = L"Interactive Object";
    e->shop = contains(c.go_lower, L"shop") || contains(c.go_lower, L"merchant");
    return detected(e);
}

/// SavePointDetector (80).
Detection save_point_detector(Context& c)
{
    // Type 9 is authoritative even when the engine's GameObject name says
    // EventTriggerEntity. FF6's tutorial and asset-256 animation are separate.
    if(c.object_type()==9)return detected(make(Kind::SavePoint,c,T(L"Save Point")));
    if(game::is(game::Id::FF6)) {
        const auto raw=c.property()?ref::rd_str(c.property(),r::fPropName):std::wstring();
        if(c.object_type()==10 && save_points::animation(raw))return skip();
        return not_handled();
    }
    if (contains(c.go_lower, L"save") || contains(c.type_name, L"Save"))
        return detected(make(Kind::SavePoint, c, T(L"Save Point")));
    return not_handled();
}

Detection try_create_vehicle(Context& c)
{
    std::wstring name = vehicle_name_from_property(c.go_name, c.type_name);
    int type = vehicle_type_from_name(name);
    // Unknown types (0) and the canoe (an auto-used key item summoned out of bounds) are skipped.
    if (type == 0 || type == kCanoe) return skip();
    return detected(make_vehicle(c, name, type));
}

/// TransportDetector (90): PropertyTransportation, then names.
Detection transport_detector(Context& c)
{
    void* prop = entity_property(c.fe);
    if (prop && r::kPropertyTransportation.is(prop)) return try_create_vehicle(c);
    if (contains(c.type_name, L"Transport") || contains(c.go_lower, L"ship") || contains(c.go_lower, L"canoe") ||
        contains(c.go_lower, L"airship"))
        return try_create_vehicle(c);
    return not_handled();
}

/// DoorStairsDetector (100): doors, stairs, ladders and entrances as map exits.
Detection door_stairs_detector(Context& c)
{
    const std::wstring& lower = c.go_lower;
    if (contains(lower, L"door") || contains(lower, L"stairs") || contains(lower, L"ladder") || contains(lower, L"entrance")) {
        int dest = goto_map_destination_id(c.fe);
        std::wstring dest_name = resolve_map_name(dest);
        return detected(make_exit(c, T(L"Exit"), dest, dest_name));
    }
    return not_handled();
}

/// ToLayerDetector (110): SwitchLayerEventEntity / ObjectType 4 / toupper, tobottom, tolayer*.
Detection to_layer_detector(Context& c)
{
    bool layer = r::kSwitchLayerEventEntity.is(c.fe);
    if (!layer && c.object_type() == 4) layer = true;   // MapConstants.ObjectType.ToLayer
    if (!layer) {
        const std::wstring& lower = c.go_lower;
        if (lower == L"toupper" || lower == L"tobottom" || text::starts_with(lower, L"tolayer")) layer = true;
    }
    if (!layer) return not_handled();
    return detected(make_event(c, L"ToLayer"));
}

/// EventTriggerDetector (120): every other EventTriggerEntity, scenery excepted.
Detection event_trigger_detector(Context& c)
{
    if (!c.is_event_trigger) return not_handled();
    if (entity_is_scenery(c.fe) || placeholder(c)) return skip();
    if (game::is(game::Id::FF5) && current_map_id_or_user_data() == ff5_boko_lap::world) {
        auto* property = c.property();
        if (property && r::fPropEntityId.get() >= 0) {
            const auto* marker = ff5_boko_lap::checkpoint(ff5_boko_lap::world,
                ref::rd<int32_t>(property,r::fPropEntityId));
            if (marker) {
                // Visited contacts move off the route, into their staging tile.
                baked_route::Cell at;
                if (!baked_nav::cell_at(map_handle(),c.position,at) || at != marker->at) return skip();
            }
        }
    }
    return detected(make_event(c, L"Event"));
}

std::wstring_view ff4_non_destination(int map, int id, int type)
{
    // Both Lunar Whale interiors have a separate Fat Chocobo conversation
    // contact bound to the same native service as the named NPC.
    if (type == int(baked::ObjType::Entity) && ((map == 161 && id == 101) || (map == 357 && id == 15)))
        return L"でぶチョコボ会話用";
    // These Overworld Lunar Whale puppets belong to the emergence and
    // storage scenes. The real craft is discovered through its vehicle model.
    if (map == 1 && type == int(baked::ObjType::AnimEntity)) {
        if (id == 1086) return L"魔導船（水引版）";
        if (id == 1127) return L"魔導船格納";
    }
    return {};
}

/// InteractiveEntityDetector (130): FieldMapObjectDefault and any IInteractiveEntity left.
Detection interactive_detector(Context& c)
{
    if (entity_is_scenery(c.fe) || placeholder(c)) return skip();
    if (game::is(game::Id::FF5) && (c.object_type() == int(baked::ObjType::Entity) ||
                                   c.object_type() == int(baked::ObjType::AnimEntity))) {
        auto* property = c.property();
        if (property && r::fPropEntityId.get() >= 0) {
            const int id = ref::rd<int32_t>(property, r::fPropEntityId);
            // Kuza uses a staging cell for its healing pot until the attendant
            // places it on the floor. Listing the staged actor invents a target.
            if (id == 50 && c.object_type() == int(baked::ObjType::Entity) && current_map_id_or_user_data() == 343 &&
                ref::rd_str(property, r::fPropName) == L"回復のツボ") {
                baked_route::Cell actual;
                if (!baked_nav::cell_at(map_handle(),c.position,actual) || (actual.x == 0 && actual.y == 0)) return skip();
            }
            // The merged-world arrival scene leaves its pirate ship puppet
            // behind. Its animation can move it away from the editor position.
            if (id == 500 && c.object_type() == int(baked::ObjType::AnimEntity) &&
                current_map_id_or_user_data() == ff5_merged_world::map &&
                ref::rd_str(property, r::fPropName) == L"海賊船") return skip();
            // Surgate's opened barrel starts outside the room until the
            // first inspection relocates it. Check its actual native position.
            if (id == 67 && c.object_type() == int(baked::ObjType::Entity) &&
                current_map_id_or_user_data() == 160 && ref::rd_str(property, r::fPropName) == L"sc_e_0362：開封後") {
                baked_route::Cell actual;
                if (!baked_nav::cell_at(map_handle(), c.position, actual)) return skip();
            }
        }
    }
    if (game::is(game::Id::FF4)) {
        if (auto* property=c.property(); property && r::fPropEntityId.get()>=0) {
            const auto expected=ff4_non_destination(current_map_id_or_user_data(),
                ref::rd<int32_t>(property,r::fPropEntityId),c.object_type());
            if (!expected.empty() && expected==ref::rd_str(property,r::fPropName)) return skip();
        }
    }

    if (r::kFieldMapObjectDefault.is(c.fe)) {
        if (!call_virtual_bool(r::mMapObjectGetCanAction, c.fe)) return skip();
        return detected(make_event(c, L"Interactive Object"));
    }

    if (implements(c.fe, r::kIInteractiveEntity)) {
        // ObjectType 0 + PointIn = entry points (not useful to navigate to)
        if (c.object_type() == 0 && contains(c.go_lower, L"pointin")) return skip();
        return detected(make_event(c, L"Interactive"));
    }
    return not_handled();
}

using Detector = Detection (*)(Context&);
// Sorted by priority: 0, 10, 20, 50, 60, 70, 80, 90, 100, 110, 120, 130.
const Detector kDetectors[] = {
    &player_filter, &vehicle_detector, &visual_effect_filter, &ff6_scripted_contact_detector, &goto_map_detector, &treasure_detector,
    &npc_detector, &save_point_detector, &transport_detector, &door_stairs_detector, &to_layer_detector,
    &event_trigger_detector, &interactive_detector,
};

/// ConvertToNavigableEntity: the first detector that skips or detects decides.
EntityPtr convert(void* fe)
{
    if (!live_entity(fe)) return nullptr;
    Context c;
    c.fe = fe;
    void* tr = unity::transform(fe);
    if (!tr) return nullptr;
    c.position = unity::local_position(tr);
    c.type_name = text::widen(il2cpp::object_class_name(fe));
    c.go_name = unity::name(fe);
    c.go_lower = text::lower(c.go_name);
    // Present in the scene, or hidden by the game only while the player is in another vehicle
    c.is_active = unity::active_in_hierarchy(fe) || entity_is_hidden_by_vehicle(fe);
    c.is_event_trigger = r::kEventTriggerEntity.is(fe);

    for (Detector d : kDetectors) {
        Detection det = d(c);
        if (det.result == Result::Skip) return nullptr;
        if (det.result == Result::Detected) return det.entity;
    }
    return nullptr;
}

// =========================================================================================
// EntityScanner state
// =========================================================================================

std::vector<std::pair<void*, EntityPtr>> g_entity_map;   // FieldEntity -> conversion, in insertion order
std::vector<EntityPtr> g_entities;
std::array<std::vector<EntityPtr>, kCategoryCount> g_category_views;
std::vector<EntityPtr> g_audio_entities; // ungrouped physical current-map registry
uint64_t g_audio_revision = 1;
std::vector<Vec3> g_exit_positions; // worker-compiled unfiltered live exits, for wall tones
int g_index = 0;
Category g_category = Category::All;
std::vector<EntityPtr>& filtered_view() { return g_category_views[static_cast<size_t>(g_category)]; }

const std::vector<EntityPtr>& prepare_landmarks(int map_id)
{
    auto& view = g_category_views[static_cast<size_t>(Category::UniqueLocations)];
    if (!view.empty() && view.front()->local_baked_map_id == map_id) return view;
    view.clear();
    if (!world_landmarks::present(game::current(), map_id) || !ffpr::system::is_field_navigation_ready()) return view;
    const auto* map = baked::submap_by_map_id(map_id);
    if (!map || !map->world) return view;

    // A map has at most five fixed rows. Publish them on the native owner
    // from immutable geometry before any pose-sensitive filter work.
    for (const auto& marker : world_landmarks::markers) {
        if (!game::is(marker.game) || marker.map != map_id) continue;
        auto entity = std::make_shared<Entity>();
        entity->kind = Kind::Landmark;
        entity->local_baked_map_id = map_id;
        entity->cell_layer = marker.cell.layer;
        entity->cell_x = marker.cell.x;
        entity->cell_y = marker.cell.y;
        entity->pos = {(marker.cell.x + .5f - map->width * .5f) * 16,
                       (map->height * .5f - marker.cell.y - .5f) * 16, 0};
        entity->name = marker.number ? TF(marker.label, {std::to_wstring(marker.number)}) : T(marker.label);
        view.push_back(std::move(entity));
    }
    return view;
}

bool g_views_ready = false;
bool g_view_stationary_inventory=false;
bool g_navigation_filtered = false;
int g_view_vehicle = 0;
std::optional<Vec3> g_view_origin;
double g_view_captured_at = 0;
int g_last_scanned_map_id = -1;
worker_job::Owner g_filter_work;
bool g_filter_pending = false;
std::optional<Vec3> g_filter_origin;
int g_filter_vehicle = 0;
uint64_t g_filter_generation = 0;

// The other floors' entries (baked data), built once per map while the filter is "Current
// map" (user, 2026-10-11); appended after the live entities.
std::vector<EntityPtr> g_remote;
int g_remote_map_id = -1;
int g_remote_filter_mode = -1;

// Selected entity identity, to keep focus across re-sorts
EntityPtr g_sel;
bool g_sel_has = false;
Vec3 g_sel_pos{};
Category g_sel_category = Category::All;
std::wstring g_sel_name;
int g_sel_remote = 0;            // another floor's entry: its floor and cell identify it
int g_sel_cx = 0, g_sel_cy = 0;
int g_sel_layer = -1;
int g_sel_entity_id = -1;
int g_sel_map = 0;
int g_sel_transportation_id = 0;
uint64_t g_selection_revision = 0;

bool player_local_position(Vec3& out)
{
    // GetPlayerPosition: the cached controller only (no refresh), as FF1.
    void* pc = cache::get(r::kFieldPlayerController);
    void* fp = pc ? ref::rd<void*>(pc, r::fFieldPlayer) : nullptr;
    void* tr = fp ? unity::transform(fp) : nullptr;
    if (!tr) return false;
    out = unity::local_position(tr);
    return true;
}

/// FF2 EntityScanner.VehiclePadName: the developer name of a vehicle trigger pad tile.
std::wstring vehicle_pad_name(const EntityPtr& e)
{
    if (!e->vehicle_pad.empty())
        return e->remote() ? std::to_wstring(e->remote_map_id) + L":" + e->vehicle_pad : e->vehicle_pad;
    if (e->kind != Kind::Event || !live_entity(e->game)) return L"";
    void* prop = entity_property(e->game);
    if (!prop || ref::rd<int32_t>(prop, r::fPropObjectType) != kObjTransportationEventAction) return L"";
    return ref::rd_str(prop, r::fPropName);
}

// Preserve the existing remote story-variant identity guard exactly. Naming cleanup is
// independent of entity inclusion: no new/broader deduplication is authorized here.
std::wstring remote_guard_base(const std::wstring& name)
{
    size_t end = name.size();
    while (end > 0 && is_decimal_digit(name[end - 1])) --end;
    if (end == 0 || end == name.size()) return name;
    size_t base_end = end;
    while (base_end > 0 && name[base_end - 1] == L' ') --base_end;
    return base_end == 0 ? name : name.substr(0, base_end);
}

/// The entries of the other floors (user, 2026-10-11: "destinations from other floors need to
/// be visible ... current map should include all dungeon floors, town floors etc"): the talk
/// targets, chests, save points, actionable events/interactions and outward exits connected by
/// exits and warps without crossing a world map, from the baked data
/// (baked_nav::connected_objects). Named as the live list names them, the floor's title after
/// the name ("Potion (Kashuan Keep 2F)"); NPCs are numbered within their floor as on this one.
/// Story groups and chest opened state are projected from a copied native flag snapshot.
/// Formatting reads native names on the main thread in bounded batches.
struct RemoteRow { baked_nav::RemoteObject object; std::wstring floor, name, destination; };
struct RemoteInput { std::vector<RemoteRow> rows; std::wstring locale; std::function<bool()> cancelled; };
struct RemoteBuilder {
    std::vector<baked_nav::RemoteObject> objects;
    RemoteInput input;
    size_t next = 0;
    bool (*placeholder_fn)(const wchar_t*) = game::flags().placeholder_entity;
    explicit RemoteBuilder(std::vector<baked_nav::RemoteObject> values) : objects(std::move(values)) {
        input.locale = modtext::lang();
    }
    bool step() {
        CaptureBudget budget;
        for (; next < objects.size() && budget.available(); ++next) {
            const auto& object = objects[next];
            if (object.redundant_return) continue;
            if (game::is(game::Id::FF4)) {
                const auto expected=ff4_non_destination(object.map_id,object.entity_id,int(object.type));
                if (!expected.empty() && expected==object.raw_name) continue;
            }
            RemoteRow row; row.object = object; row.floor = resolve_map_name(object.map_id);
            if (game::is(game::Id::FF6)) {
                const auto type = int(object.type);
                if (ff6_blackjack_model(object.map_id, object.entity_id, type, object.raw_name)) continue;
                if (const int dest = ff6_scripted_exits::door_destination(
                        object.map_id, object.entity_id, type, object.raw_name)) {
                    row.object.world_exit = true;
                    row.object.dest_map_id = dest;
                    row.destination = resolve_map_name(dest);
                    input.rows.push_back(std::move(row));
                    continue;
                }
                if (ff6_blackjack_contact(object.map_id, object.entity_id, type, object.raw_name)) {
                    row.object.world_exit = false;
                    row.object.event_type = L"Vehicle";
                } else if (ff6_airship_helm(object.map_id, object.entity_id, type, object.raw_name)) {
                    row.object.world_exit = false;
                    row.object.event_type = L"Interactive Object";
                }
            }
            if(row.object.world_exit) {
                if(object.dest_map_id==0 || leaves_floor(object.map_id,object.dest_map_id)) {
                    const auto* target=baked::submap_by_map_id(object.dest_map_id);
                    row.destination=object.dest_map_id==0||(target&&target->world)?T(L"World Map"):resolve_map_name(object.dest_map_id);
                    input.rows.push_back(std::move(row));continue;
                }
                // The baked edge still owns movement, but its landing is on
                // this floor. Publish the native action with its event label.
                row.object.world_exit=false;
                row.object.event_type=object.type==baked::ObjType::Entity||object.type==baked::ObjType::AnimEntity?
                    L"Interactive Object":L"Event";
            }
            if (!row.object.event_type.empty()) {
                if (row.object.event_type != L"Warp Tile" && placeholder_fn && placeholder_fn(object.raw_name.c_str())) continue;
                input.rows.push_back(std::move(row));
                continue;
            }
            switch (object.type) {
            case baked::ObjType::NPC:
            case baked::ObjType::ShopNPC:
                if (placeholder_fn && placeholder_fn(object.raw_name.c_str()) && !object.scripted) continue;
                row.name = translate_entity_name_for_actor(object.raw_name,object.map_id,object.entity_id,
                    object.map_id == 192 && ui::prefs::storyline_spoilers_enabled());
                break;
            case baked::ObjType::TreasureBox:
                if (ui::prefs::spoil_treasure_chest_contents_enabled() && object.content_id > 0) row.name = resolve_item_name(object.content_id);
                break;
            case baked::ObjType::GotoMap: {
                row.destination = resolve_map_name(object.dest_map_id);
                const auto* arrival = game::is(game::Id::FF6) ?
                    ff6_narshe::arrival(object.map_id, object.dest_map_id, object.dest_point) : nullptr;
                ff6_narshe::append_arrival(row.destination, arrival);
                row.object.dest_point = arrival ? arrival->point : 0;
                break;
            }
            case baked::ObjType::SavePoint: break;
            default: continue;
            }
            input.rows.push_back(std::move(row));
        }
        return next < objects.size();
    }
};
std::vector<EntityPtr> build_remote(RemoteInput& input) {
    modtext::LocaleScope locale(input.locale);
    std::vector<EntityPtr> result;
    std::unordered_set<std::wstring> seen;
    for (auto& row : input.rows) {
        if (input.cancelled && input.cancelled()) return {};
        const auto& object = row.object;
        auto entity = std::make_shared<Entity>(); // new owned mod data; no engine pointers
        entity->entity_id = object.entity_id;
        entity->audio_hint = object.raw_name;
        entity->raw_name_known=!object.raw_name.empty();
        entity->remote_map_id = object.map_id; entity->cell_layer = object.cell.layer;
        entity->cell_x = object.cell.x; entity->cell_y = object.cell.y; entity->floor_name = std::move(row.floor);
        if (object.type == baked::ObjType::TransportationEventAction) entity->vehicle_pad = object.raw_name;
        std::wstring base;
        if(object.world_exit) {
            entity->kind=Kind::MapExit;entity->dest_map_id=object.dest_map_id;
            entity->branching_world_exit=object.dest_map_id==0;
            entity->dest_name=row.destination;entity->audio_exit=true;
            entity->name=TF(L"Exit to {0}",{entity->dest_name});
        } else if (!object.event_type.empty()) {
            entity->kind = Kind::Event; entity->event_type = object.event_type;
            const auto native_type = static_cast<int>(object.type);
            if (baked::game_number() == 6 &&
                (ffpr::ff6::sealed_gate::gate_trigger(object.map_id, object.entity_id, native_type) ||
                 ffpr::ff6::sealed_gate::gate_barrier(object.map_id, object.entity_id, native_type))) {
                entity->name = T(L"Sealed Gate");
            } else {
                entity->name = reviewed_boss_name(object.raw_name, object.map_id, object.entity_id, native_type);
                if (entity->name.empty())
                    entity->name = safe_event_label(object.raw_name, object.event_type, object.map_id, object.entity_id, native_type);
                else
                    entity->event_type = L"NPC";
            }
            if (ff5_airship_control(object.map_id, object.entity_id, native_type, object.raw_name) ||
                cave_submarine_control(object.map_id, object.entity_id, native_type, object.raw_name))
                entity->event_type = L"Vehicle";
        } else switch (object.type) {
        case baked::ObjType::NPC:
        case baked::ObjType::ShopNPC:
            entity->kind = Kind::NPC; entity->shop = object.shop;
            entity->name = row.name.empty() || row.name == L"NPC" ? T(L"NPC") : std::move(row.name);
            if (baked::game_number() == 6 && ff6_factory::crane(object.map_id, object.entity_id, object.raw_name))
                entity->event_type = L"Interactive Object";
            base = remote_guard_base(entity->name); break;
        case baked::ObjType::TreasureBox:
            entity->kind = Kind::TreasureChest;
            entity->pickup=object.pickup;
            entity->locked_chest = object.locked_chest;
            entity->opened_known = object.opened.has_value(); entity->opened = object.opened.value_or(false);
            entity->name = row.name.empty() ? T(object.pickup?L"Treasure":L"Treasure Chest") : std::move(row.name); break;
        case baked::ObjType::SavePoint: entity->kind = Kind::SavePoint; entity->name = T(L"Save Point"); break;
        case baked::ObjType::GotoMap:
            entity->kind = Kind::MapExit; entity->dest_map_id = object.dest_map_id; entity->dest_name = std::move(row.destination);
            entity->named_arrival_point = object.dest_point;
            entity->name = entity->dest_name.empty() ? T(L"Exit") : TF(L"Exit to {0}", {entity->dest_name}); break;
        default: continue;
        }
        entity->converted_name = entity->name;
        const std::wstring where = entity->kind == Kind::Event
            ? std::to_wstring(object.entity_id) + L":" + object.group + L":" + std::to_wstring(object.cell.layer) + L":" + std::to_wstring(object.cell.x) + L"," + std::to_wstring(object.cell.y)
            // Two doors to the same destination can occupy disconnected parts
            // of one floor (FF1 Ice B1). Preserve physical identity here; the
            // existing reachability-aware exit grouping chooses a usable door.
            : entity->kind == Kind::MapExit ? std::to_wstring(object.map_id) + L":" + std::to_wstring(object.entity_id) + L":" + object.raw_name + L":" +
                std::to_wstring(object.cell.layer) + L":" + std::to_wstring(object.cell.x) + L"," + std::to_wstring(object.cell.y) + L":" + std::to_wstring(object.dest_map_id)
            : std::to_wstring(object.cell.x) + L"," + std::to_wstring(object.cell.y);
        const std::wstring key = entity->floor_name + L"\n" + std::to_wstring(static_cast<int>(entity->kind)) + L"\n" +
            (entity->kind == Kind::NPC ? base : entity->name) + L"\n" + where;
        if (!seen.insert(key).second) continue; // exact repeated identity/unchanged non-exit variant guard
        result.push_back(std::move(entity));
    }
    return result;
}

// Owned row snapshots: native positions/pad labels are copied in bounded batches.
// No EntityPtr, engine object or owner callback is sent to the compute worker.
using namespace filter_worker;

void cancel_filter() {
    g_filter_work.cancel(); ++g_filter_generation; g_filter_pending = false;
    frame::cancel_label("EntityScanner.FilterCapture");
    frame::cancel_label("EntityScanner.FilterPublish");
}
void save_selected_identifier();
void apply_filter() {
    cancel_filter();
    const double captured_at = frame::now();
    g_filter_pending = true;
    const auto generation = g_filter_generation;
    const auto selection_revision = g_selection_revision;
    const auto map_id = current_map_id_or_user_data();
    auto entities = std::make_shared<std::vector<EntityPtr>>(g_entities); // owner registry only
    const auto& landmarks = prepare_landmarks(map_id);
    entities->insert(entities->end(), landmarks.begin(), landmarks.end());
    auto input = std::make_shared<FilterInput>();
    input->state=std::make_shared<map_state::Resolver>();
    input->category = g_category; input->sort = player_local_position(input->player);
    input->pads = game::flags().has_vehicle_pads; input->exits = settings::get_bool("MapExitFilter", false);
    input->events = settings::get_bool(ui::prefs::kEventGroupFilter,ui::prefs::kEventGroupFilterDefault);
    input->reachable_only=!literal_inventory();
    input->story_gates = input->reachable_only&&settings::get_bool(ui::prefs::kStoryGateFilter,ui::prefs::kStoryGateFilterDefault);
    input->storyline_spoilers = ui::prefs::storyline_spoilers_enabled();
    input->entrance_suffixes = settings::get_bool(ui::prefs::kEntranceSuffixes,ui::prefs::kEntranceSuffixesDefault);
    input->navigation = baked_nav::begin_exit_capture(!input->reachable_only||pathfinding_mode() == ui::prefs::kFilterCurrentMapWithVehicles,
        input->exits || input->events || input->story_gates,input->story_gates);
    input->world = input->navigation && baked_nav::exit_snapshot_world(*input->navigation);
    const bool navigation_filtered = input->navigation != nullptr;
    const int vehicle = input->navigation ? baked_nav::exit_snapshot_vehicle(*input->navigation) : 0;
    g_filter_origin = input->sort ? std::optional<Vec3>(input->player) : std::nullopt;
    g_filter_vehicle = vehicle;
    const auto epoch = g_filter_work.epoch(); const auto epoch_generation = epoch->load();
    input->cancelled = [epoch,epoch_generation] { return epoch->load() != epoch_generation; };
    input->layer = to_layer_enabled(); input->selected_has = g_sel_has;
    input->selected_position = g_sel_pos; input->selected_category = g_sel_category; input->selected_name = g_sel_name;
    input->selected_remote = g_sel_remote; input->selected_x = g_sel_cx; input->selected_y = g_sel_cy;
    input->selected_entity_id = g_sel_entity_id;
    input->selected_map = g_sel_map;
    input->selected_transportation_id = g_sel_transportation_id;
    input->selected_raw=g_sel&&g_sel->raw_name_known?g_sel->audio_hint:std::wstring();
    baked_nav::MapGoal continued;
    TargetKind continued_kind=TargetKind::Infer;
    std::wstring continued_name;
    input->continued_goal = baked_nav::pending_goal(continued, continued_kind, continued_name);
    input->continued_aerial=continued_kind==TargetKind::AirshipTransition;
    input->continued_chest=continued.object_type==static_cast<int>(baked::ObjType::TreasureBox);
    input->current_map = map_id; input->continued_map = continued.map_id;
    input->continued_x = continued.cell.x; input->continued_y = continued.cell.y;
    input->continued_entity_id = continued.entity_id;
    input->continued_raw=continued.raw_name;
    const auto continued_raw=input->continued_raw;
    const int continued_map = input->continued_map, continued_x = input->continued_x, continued_y = input->continued_y,
        continued_id = input->continued_entity_id;
    auto obstacles = std::make_shared<EntityCursor>(); // native pointers remain in this closure
    obstacles->cache_frame_roots=game::is(game::Id::FF3)&&map_id==1;
    auto capture_rows = [entities, input, obstacles, captured = false, next = size_t(0), generation, selection_revision, map_id, continued_map, continued_x, continued_y, continued_id, continued_raw, captured_at, navigation_filtered, vehicle]() mutable {
        if (generation != g_filter_generation) return false;
        if (!ffpr::system::is_field_navigation_ready() || map_id != current_map_id_or_user_data()) { cancel_filter(); return false; }
        CaptureBudget budget;
        for (; next < entities->size() && budget.available(); ++next) {
            const auto& entity = (*entities)[next];
            FilterRow row;
            row.index = next; row.kind = entity->kind; row.category = entity->category();
            row.entity_id = entity->entity_id;
            row.transportation_id = entity->transportation_id;
            row.raw_name=entity->raw_name_known?entity->audio_hint:std::wstring();
            row.position = entity->position(); row.numbering_position = entity->pos;
            row.remote_map = entity->remote_map_id; row.cell_x = entity->cell_x; row.cell_y = entity->cell_y;
            row.cell_layer = entity->cell_layer;
            row.cell_valid = entity->local_baked_map_id != 0;
            if (!row.remote_map && !row.cell_valid && (input->events || input->entrance_suffixes || input->story_gates ||
                row.kind==Kind::SavePoint || save_points::companion(static_cast<int>(game::current()),row.raw_name))) {
                const int layer = entity->game ? game_object_layer(entity->game)-9 : -1;
                row.cell_layer = layer>=0 && layer<=2 ? layer : -1;
            }
            if (!row.remote_map && !row.cell_valid && ((input->continued_goal && map_id == continued_map) ||
                (input->selected_has && map_id == input->selected_map && row.entity_id == input->selected_entity_id))) {
                baked_route::Cell cell;
                row.cell_valid = baked_nav::cell_at(field::map_handle(), row.position, cell);
                if (row.cell_valid) { row.cell_x = cell.x; row.cell_y = cell.y; }
            }
            row.destination = entity->dest_map_id;
            row.named_arrival_point = entity->named_arrival_point;
            row.destination_name=entity->dest_name.substr(0,256);
            // Reapply from the original label so toggle changes never accumulate
            // suffixes, and disabling the preference restores the game label.
            row.name = entity->kind == Kind::MapExit || row.category==Category::Objects ? entity->converted_name : entity->name;
            row.event_type = entity->event_type;
            if (input->pads) row.pad = vehicle_pad_name(entity);
            if (row.category == Category::Objects) row.label = {row.name,-1};
            else if (row.kind == Kind::NPC) row.label = npc_display_label(entity->converted_name);
            row.selected = entity == g_sel;
            input->rows.push_back(std::move(row));
        }
        if (next < entities->size()) return true;
        if (input->navigation && !captured) {
            bool more = true;
            while (budget.available()) {
                void* entity = nullptr;
                if (!(more = obstacles->next(entity))) break;
                if (entity) baked_nav::capture_exit_obstacle(*input->navigation,entity);
            }
            if (more) return true;
            baked_nav::finish_exit_capture(*input->navigation);
            captured = true;
        }
        const auto origin = input->sort ? std::optional<Vec3>(input->player) : std::nullopt;
        // An inventory can search many remote exits. Its owned snapshot
        // must not hold up an explicit route or a walking continuation.
        const auto lane = navigation_filtered ? background::Lane::NavigationInventory : background::Lane::Navigation;
        worker_job::start(g_filter_work, std::move(*input), &filter_worker::build_categories,
            [entities, generation, selection_revision, map_id, continued_map, continued_x, continued_y, continued_id, continued_raw, origin, captured_at, navigation_filtered, vehicle](Categories filtered) {
                if (generation != g_filter_generation || map_id != current_map_id_or_user_data()) return;
                for(const auto& [candidate,kind]:std::array<std::pair<const std::optional<baked_nav::AirTransitionTarget>*,Kind>,3>{{
                    {&filtered.surface_target,Kind::MapExit},{&filtered.air_target,Kind::MapExit},{&filtered.story_target,Kind::Event}}})if(*candidate) {
                    const auto& target=**candidate;auto entity=std::make_shared<Entity>();
                    const bool surface=candidate==&filtered.surface_target;
                    entity->kind=kind;entity->local_baked_map_id=map_id;entity->aerial_transition=!surface;entity->audio_exit=kind==Kind::MapExit;
                    entity->entity_id=target.goal.entity_id;entity->audio_hint=target.goal.raw_name;entity->raw_name_known=true;
                    entity->cell_layer=target.goal.cell.layer;entity->cell_x=target.goal.cell.x;entity->cell_y=target.goal.cell.y;
                    entity->pos=target.position;entity->name=entity->converted_name=target.name;entity->dest_map_id=target.destination_map;
                    if(kind==Kind::MapExit)entity->dest_name=T(surface||map_id==1?L"Surface World":L"Floating Continent");
                    else entity->event_type=L"Event";
                    entities->push_back(std::move(entity));
                }
                auto result = std::make_shared<Categories>(std::move(filtered));
                auto handles = std::make_shared<std::array<std::vector<EntityPtr>, kCategoryCount>>(); // native owner registry only
                auto audio_handles=std::make_shared<std::vector<EntityPtr>>();
                auto publish_rows = [entities, result, handles, named = size_t(0), ordered = size_t(0), view = size_t(0),
                                    audio_handles,audio_next=size_t(0),generation, selection_revision, map_id, continued_map, continued_x, continued_y, continued_id, continued_raw, origin, captured_at, navigation_filtered, vehicle]() mutable {
                    if (generation != g_filter_generation) return false;
                    if (!ffpr::system::is_field_navigation_ready() || map_id != current_map_id_or_user_data()) {
                        cancel_filter(); return false;
                    }
                    CaptureBudget budget;
                    auto& all = result->views[0];
                    for (; named < all.names.size() && budget.available(); ++named)
                        (*entities)[named]->name = std::move(all.names[named]);
                    for (; view < handles->size() && budget.available(); ++view, ordered = 0) {
                        const auto& order = result->views[view].order;
                        for (; ordered < order.size() && budget.available(); ++ordered)
                            (*handles)[view].push_back((*entities)[order[ordered]]);
                        if (ordered < order.size()) return true;
                    }
                    if (named < all.names.size() || view < handles->size()) return true;
                    for(;audio_next<result->audio_order.size()&&budget.available();++audio_next)
                        audio_handles->push_back((*entities)[result->audio_order[audio_next]]);
                    if(audio_next<result->audio_order.size())return true;
                    if (navigation_filtered) {
                        Vec3 at; const auto transport = field::current_vehicle();
                        const bool shared_pose = flight_inventory(map_id, transport);
                        if (!origin || (transport.valid ? transport.id : 0)!=vehicle ||
                            (!shared_pose && (!player_local_position(at) || at.x!=origin->x || at.y!=origin->y || at.z!=origin->z))) {
                            g_views_ready=false; apply_filter(); return false;
                        }
                    }
                    // An input selecting a newly recreated handle can race this
                    // older snapshot. Its old restoration index has no authority
                    // over the newer user choice. Rebuild from that identity.
                    const auto& incoming=(*handles)[static_cast<size_t>(g_category)];
                    if(selection_revision!=g_selection_revision && g_sel_has &&
                       std::find(incoming.begin(),incoming.end(),g_sel)==incoming.end()) {
                        apply_filter();return false;
                    }
                    g_category_views.swap(*handles); g_exit_positions.swap(all.exits);
                    g_audio_entities.swap(*audio_handles);
                    ++g_audio_revision;
                    auto& current = result->views[static_cast<size_t>(g_category)];
                    // Input can move selection while this refresh is running. Keep
                    // the latest owner-side identity, not the capture's old index.
                    const auto selected = std::find(filtered_view().begin(), filtered_view().end(), g_sel);
                    if (g_sel && selected != filtered_view().end())
                        g_index = static_cast<int>(selected - filtered_view().begin());
                    else if (g_sel_has) g_index = current.restored; // -1 keeps a missing target unselected
                    baked_nav::MapGoal goal; TargetKind kind; std::wstring name;
                    const bool continued_current = current.continued >= 0 && baked_nav::pending_goal(goal, kind, name)
                        && goal.map_id == continued_map && goal.cell.x == continued_x && goal.cell.y == continued_y
                        && goal.entity_id == continued_id && goal.raw_name==continued_raw;
                    if (continued_current) g_index = current.continued;
                    if (g_index >= static_cast<int>(filtered_view().size())) g_index = g_sel_has ? -1 : 0;
                    const bool first_ready = g_view_captured_at == 0;
                    g_views_ready = true;
                    g_view_stationary_inventory=result->stationary_inventory;
                    g_view_origin = origin;
                    g_navigation_filtered = navigation_filtered; g_view_vehicle = vehicle;
                    g_view_captured_at = captured_at;
                    g_filter_pending = false;
                    if (first_ready) {
                        LOGF("[EntityScanner] published map %d: %zu rows in %.1f ms across frames",
                             map_id, g_category_views[0].size(), (frame::now() - captured_at) * 1000);
                    }
                    if (continued_current || (g_sel_has && g_index >= 0 && current.restored >= 0)) {
                        save_selected_identifier();
                    }
                    if (continued_current) {
                        LOGF("[EntityScanner] destination kept through the transition: %ls", name.c_str());
                    }
                    return false;
                };
                if (publish_rows()) frame::every_frame(std::move(publish_rows), "EntityScanner.FilterPublish", INT_MAX);
            }, lane);
        return false;
    };
    if (capture_rows()) frame::every_frame(std::move(capture_rows), "EntityScanner.FilterCapture", INT_MAX);
}

void clear_selected_identifier()
{
    ++g_selection_revision;
    g_sel.reset();
    g_sel_has = false;
    g_sel_name.clear();
    g_sel_remote = 0;
    g_sel_entity_id = -1;
    g_sel_layer = -1;
    g_sel_map = 0;
    g_sel_transportation_id = 0;
}

void save_selected_identifier()
{
    EntityPtr e = scanner::current_entity();
    if (!e) return;
    ++g_selection_revision;
    g_sel = e;
    g_sel_has = true;
    g_sel_pos = e->position();
    g_sel_category = e->category();
    g_sel_name = e->name;
    g_sel_remote = e->remote_map_id;
    g_sel_cx = e->cell_x;
    g_sel_cy = e->cell_y;
    g_sel_layer = e->cell_layer;
    g_sel_entity_id = e->entity_id;
    g_sel_map = e->remote() ? e->remote_map_id : current_map_id_or_user_data();
    g_sel_transportation_id = e->kind == Kind::Vehicle ? e->transportation_id : 0;
    if (!e->remote()) {
        baked_route::Cell cell;
        if (baked_nav::cell_at(field::map_handle(), e->position(), cell)) {
            g_sel_cx = cell.x;
            g_sel_cy = cell.y;
            if (e->kind == Kind::TreasureChest && e->game) g_sel_layer = game_object_layer(e->game) - 9;
        } else g_sel_layer = -1;
    }
}

void ensure_correct_map()
{
    int id = current_map_id_or_user_data();
    if (id > 0 && id != g_last_scanned_map_id) scanner::force_rescan();
}

} // namespace

// =========================================================================================
// scanner API
// =========================================================================================
namespace scanner {
void remember_selection() { save_selected_identifier(); }
bool remembered_chest(baked_nav::MapGoal& goal, std::wstring& name)
{
    if (!g_sel || !g_sel_has || g_sel->kind != Kind::TreasureChest ||
        g_sel_map <= 0 || g_sel_entity_id < 0 || g_sel_layer < 0 || g_sel_layer > 2) return false;
    goal = {};
    goal.map_id = g_sel_map;
    goal.cell = {g_sel_layer, g_sel_cx, g_sel_cy};
    goal.entity_id = g_sel_entity_id;
    if (g_sel->raw_name_known && g_sel->audio_hint.size() < 256) goal.raw_name = g_sel->audio_hint;
    goal.object_type = ff5_istory_b5::destination_type(static_cast<int>(game::current()),goal.map_id,
                                                      goal.entity_id,goal.raw_name);
    name = g_sel_name;
    return true;
}
void clear_selection() { clear_selected_identifier(); }
void when_filter_ready(std::function<void()> ready, bool existing_selection) {
    if (!ffpr::system::is_field_navigation_ready() || ffpr::system::input_transition_blocked()) return;
    const bool fixed_landmarks = g_category == Category::UniqueLocations;
    if (fixed_landmarks) prepare_landmarks(current_map_id_or_user_data());
    else ensure_correct_map();
    // Directions to a selected destination do not require re-sorting every
    // destination or preparing another reachability flood after each move.
    // The route captures current pose, vehicle and live gates independently.
    // Cold entry, map/settings invalidation and dead selections still wait.
    if (existing_selection && g_sel && current_entity() == g_sel && g_sel->is_alive() &&
        g_last_scanned_map_id == current_map_id_or_user_data()) {
        // Each explicit request supersedes the refresh, even at the same pose.
        // Never queue a list flood ahead of the interactive route. Restart from
        // fresh native collections after its answer; repeated input retires this
        // continuation too. Keep the published view and exact selected identity.
        cancel_navigation_work();
        const int map_id = current_map_id_or_user_data();
        ready();
        frame::every_frame([map_id] {
            if (!ffpr::system::is_field_navigation_ready() ||
                ffpr::system::input_transition_blocked() || map_id != current_map_id_or_user_data()) return false;
            if (baked_nav::request_pending()) return true;
            // The completed explicit route already observed fresh world
            // power/vehicles. Reuse its unchanged list generation when the
            // qualified stationary predicate passes, instead of immediately
            // queuing another whole world behind every directions request.
            if(game::is(game::Id::FF3)&&(map_id==1||map_id==3||map_id==4))scan_entities();
            else schedule_scan();
            return false;
        }, "EntityScanner.RefreshAfterDirections", INT_MAX);
        return;
    }
    if (fixed_landmarks) { ready(); return; }
    if (g_views_ready && g_navigation_filtered) {
        Vec3 at; const auto transport=field::current_vehicle();
        if (flight_inventory(current_map_id_or_user_data(), transport)) { ready(); return; }
        if (!g_view_origin || !player_local_position(at) || at.x!=g_view_origin->x || at.y!=g_view_origin->y || at.z!=g_view_origin->z ||
            (transport.valid ? transport.id : 0)!=g_view_vehicle) {
            g_views_ready=false; apply_filter();
        }
    }
    const int map_id = current_map_id_or_user_data();
    auto attempt = [map_id, ready = std::move(ready)]() mutable {
        if (!ffpr::system::is_field_navigation_ready() || ffpr::system::input_transition_blocked() || map_id != current_map_id_or_user_data()) return false;
        // A live refresh must not put each browse input behind a full map scan.
        // Map/settings invalidation clears readiness; ordinary refresh keeps it.
        if (!g_views_ready) return true;
        if (!pathfinding_enabled()) { ready(); return false; }
        if (!baked_nav::available(field::map_handle())) { ffpr::say(T(L"Navigation map data unavailable")); return false; }
        baked_nav::request_reachability(pathfinding_mode() == ui::prefs::kFilterCurrentMapWithVehicles, std::move(ready));
        return false;
    };
    // Keep only the latest command waiting for an initial view. Repeated keys
    // during a cold entry must not queue stale selections or speech.
    frame::cancel_label("EntityScanner.Ready");
    if (attempt()) frame::every_frame(std::move(attempt), "EntityScanner.Ready", INT_MAX);
}

namespace {
std::atomic<uint64_t> g_scan_generation{0};
uint64_t g_state_revision = 1, g_converted_revision = 0;
bool g_scan_running = false;
worker_job::Owner g_scan_work;
void finish_scan(int map_id, bool remote_ready = false)
{
    g_entities.clear();
    const auto* map=baked::submap_by_map_id(map_id);
    if(inventory_mode(map_id)!=ui::prefs::kFilterWorldMap||(map&&map->world))
        for (auto& kv : g_entity_map) g_entities.push_back(kv.second);
    if (literal_inventory()) {
        g_entities.insert(g_entities.end(), g_remote.begin(), g_remote.end());
    } else if (g_remote_map_id != -1) {
        g_remote.clear();
        g_remote_map_id = -1;
    }
    g_last_scanned_map_id = map_id;
    apply_filter();
    if (g_index >= static_cast<int>(filtered_view().size())) g_index = g_sel_has ? -1 : 0;
    // Selection is restored by the asynchronous filter publication.
}
}

void cancel_scan()
{
    ++g_scan_generation;
    g_scan_work.cancel();
    g_scan_running = false;
    frame::cancel_label("EntityScanner.Scan");
    frame::cancel_label("EntityScanner.ScanRemote");
}
void cancel_navigation_work()
{
    cancel_scan();
    cancel_filter();
    frame::cancel_label("EntityScanner.Ready");
    frame::cancel_label("EntityScanner.RefreshAfterDirections");
}
void interrupt_navigation_work()
{
    ++g_scan_generation;
    ++g_filter_generation;
    g_scan_work.interrupt();
    g_filter_work.interrupt();
    g_scan_running = false;
    g_filter_pending = false;
}
void invalidate_map()
{
    cancel_scan();
    cancel_filter();
    g_entity_map.clear();
    g_remote_map_id = -1;
    g_remote.clear();
    g_entities.clear();
    for (auto& view : g_category_views) view.clear();
    ++g_audio_revision;
    g_views_ready = false;
    g_view_stationary_inventory=false;
    g_view_origin.reset();
    g_navigation_filtered=false; g_view_vehicle=0;
    g_view_captured_at = 0;
    g_exit_positions.clear();
    g_audio_entities.clear();
    g_index = g_sel_has ? -1 : 0;
    g_last_scanned_map_id = -1;
}
bool needs_scan(int map_id) { return map_id != g_last_scanned_map_id && !g_scan_running; }

void schedule_scan()
{
    cancel_scan();
    const uint64_t generation = g_scan_generation;
    g_scan_running = true;
    struct Scan {
        int map_id = 0;
        EntityCursor cursor;
        std::wstring asset;
        bool captured = false;
        size_t prune = 0;
        double started = 0;
        uint64_t revision = 0;
    };
    auto scan = std::make_shared<Scan>();
    scan->revision = g_state_revision;
    const auto session = ffpr::system::main_game_generation();
    frame::every_frame([scan, generation, session]() mutable {
        if (generation != g_scan_generation) return false;
        if (session != ffpr::system::main_game_generation()) { g_scan_running = false; return false; }
        if (!ffpr::system::is_field_navigation_ready()) {
            // A queued Player state can precede native readiness. Retain the
            // scan only before taking any native observations; map and battle
            // boundaries retire this generation independently.
            if (!scan->map_id) return true;
            g_scan_running = false;
            return false;
        }
        if (ffpr::fieldnav::map_transition::is_screen_fading()) return true;
        if (!baked_nav::prepared()) return true; // atomic readiness only, never parse/wait
        if (!scan->map_id) {
            scan->map_id = current_map_id_or_user_data();
            if (scan->map_id <= 0) { g_scan_running = false; return false; }
            scan->cursor.cache_frame_roots=game::is(game::Id::FF3)&&scan->map_id==1;
            scan->started = frame::now();
            scan->asset = current_map_asset_name();
        }
        if (scan->map_id != current_map_id_or_user_data()) { g_scan_running = false; return false; }
        // Read one current native collection slot at a time. No eager list copy,
        // deferred stale list pointer or full native allocation precedes the batch.
        bool more = !scan->captured;
        CaptureBudget budget;
        for (; more && budget.available();) {
            void* fe = nullptr;
            if (!(more = scan->cursor.next(fe))) break;
            if (!fe) continue;
            auto known = std::find_if(g_entity_map.begin(), g_entity_map.end(), [fe](const auto& kv) { return kv.first == fe; });
            if (known != g_entity_map.end() && known->second && known->second->is_alive() &&
                scan->revision == g_converted_revision) continue;
            // These exact fixed border actors are owned by the consolidated
            // continent provider, never individually listed. Reject them before
            // Unity ancestor/name conversion, including the negative results
            // that the former conversion cache rebuilt on every input.
            if(floating_border::identify(fe,scan->map_id))continue;
            if (!scan->asset.empty() && !entity_on_current_map(fe, scan->asset)) continue;
            auto entity = hooks::guarded_r("EntityScanner.Convert", EntityPtr(), [fe] { return convert(fe); });
            if (entity) {
                if (known != g_entity_map.end()) known->second = std::move(entity);
                else g_entity_map.emplace_back(fe, std::move(entity));
            } else if (known != g_entity_map.end()) known->second.reset();
        }
        if (more) return true;
        scan->captured = true;
        for (; scan->prune < g_entity_map.size() && budget.available(); ++scan->prune) {
            auto& entry = g_entity_map[scan->prune];
            if (!scan->cursor.seen.count(entry.first) || !entry.second || !entry.second->is_alive()) entry.second.reset();
        }
        if (scan->prune < g_entity_map.size()) return true;
        g_entity_map.erase(std::remove_if(g_entity_map.begin(), g_entity_map.end(), [](const auto& entry) {
            return !entry.second;
        }), g_entity_map.end());
        g_converted_revision = scan->revision;
        const int filter_mode=inventory_mode(scan->map_id);
        if (literal_inventory() && (g_remote_map_id != scan->map_id||g_remote_filter_mode!=filter_mode)) {
            map_state::Resolver state; // Copy live flags here; worker receives no game pointers.
            const int map_id = scan->map_id;
            const double started = scan->started;
            auto epoch = g_scan_work.epoch(); const auto work_generation = epoch->load();
            const auto cancelled = [epoch,work_generation] { return epoch->load() != work_generation; };
            struct Projection { int map_id; map_state::Resolver state; std::function<bool()> cancelled; bool worlds; };
            worker_job::start(g_scan_work, Projection{map_id, std::move(state), cancelled,filter_mode==ui::prefs::kFilterWorldMap},
                [](Projection& input) { return input.worlds?baked_nav::world_objects_snapshot(input.map_id,input.state,input.cancelled):baked_nav::connected_objects_snapshot(input.map_id, input.state, input.cancelled); },
                [map_id, started, generation,filter_mode](std::vector<baked_nav::RemoteObject> objects) mutable {
                    if (generation != g_scan_generation) return;
                    if (map_id != current_map_id_or_user_data()) { g_scan_running = false; return; }
                    if (!ffpr::system::is_field_navigation_ready()) { g_scan_running = false; return; }
                    auto builder = std::make_shared<RemoteBuilder>(std::move(objects));
                    builder->input.cancelled = [generation] { return generation != g_scan_generation; };
                    auto format_remote = [map_id, started, generation, builder,filter_mode]() mutable {
                        if (generation != g_scan_generation) return false;
                        if (map_id != current_map_id_or_user_data()) { g_scan_running = false; return false; }
                        if (!ffpr::system::is_field_navigation_ready()) { g_scan_running = false; return false; }
                        if (ffpr::fieldnav::map_transition::is_screen_fading()) return true;
                        bool failed = true;
                        const bool more = hooks::guarded_r("EntityScanner.FormatRemote", false, [&] {
                            const bool result = builder->step(); failed = false; return result;
                        });
                        if (failed) { g_scan_running = false; return false; }
                        if (more) return true;
                        worker_job::start(g_scan_work, std::move(builder->input), &build_remote,
                            [map_id, started, generation,filter_mode](std::vector<EntityPtr> remote) {
                                if (generation != g_scan_generation || map_id != current_map_id_or_user_data()) return;
                                g_remote = std::move(remote); g_remote_map_id = map_id;g_remote_filter_mode=filter_mode;
                                finish_scan(map_id, true); g_scan_running = false;
                                LOGF("[EntityScanner] ready map %d: %zu live, %zu remote; %.1f ms elapsed across frames",
                                    map_id, g_entity_map.size(), g_remote.size(), (frame::now() - started) * 1000);
                            });
                        return false;
                    };
                    if (format_remote()) frame::every_frame(std::move(format_remote), "EntityScanner.ScanRemote", INT_MAX);
                });
            return false;
        }
        // No remote projection is needed for this current filter.
        finish_scan(scan->map_id, true);
        g_scan_running = false;
        LOGF("[EntityScanner] ready map %d: %zu live; %.1f ms elapsed across frames",
             scan->map_id, g_entity_map.size(), (frame::now() - scan->started) * 1000);
        return false;
    }, "EntityScanner.Scan", INT_MAX);
}

void scan_entities()
{
    // Every browse/directions input asks for a refresh. Until the first view
    // publishes, a second scan would cancel the map's only pending filter job.
    // Keep that job through repeated input, including slow remote exit groups.
    if (g_scan_running || (!g_views_ready && g_filter_pending)) return;
    // A qualified FFIII world snapshot has no currently live NPCs. Re-capturing
    // and filtering its actors on every stationary arrow competes with that
    // arrow's fresh route on the Navigation worker. Native script/map/battle
    // changes retire these views through refresh_state/invalidate_map.
    // Reuse only the already published views at the exact same pose/vehicle/
    // script revision. Explicit browse/directions still capture live blockers.
    if(game::is(game::Id::FF3)&&(g_last_scanned_map_id==1||g_last_scanned_map_id==3||g_last_scanned_map_id==4)&&current_map_id_or_user_data()==g_last_scanned_map_id&&
       g_views_ready&&g_view_stationary_inventory&&g_navigation_filtered&&!g_filter_pending&&g_view_origin&&
       g_converted_revision==g_state_revision&&!g_entities.empty()&&baked_nav::prepared()&&
       std::none_of(g_entities.begin(),g_entities.end(),[](const auto& e){return e&&e->kind==Kind::NPC;})) {
        const auto* map=baked::submap_by_map_id(g_last_scanned_map_id);
        if(map&&map->world) {
            Vec3 at;const auto vehicle=field::current_vehicle();
            if(player_local_position(at)&&at.x==g_view_origin->x&&at.y==g_view_origin->y&&at.z==g_view_origin->z&&
               (vehicle.valid?vehicle.id:0)==g_view_vehicle)return;
        }
    }
    schedule_scan();
}

void refresh_state()
{
    // Native script return is the invalidation signal, not an interaction-count
    // guess. Doors, repeatable conversations and puzzle warps remain available
    // whenever the native action/state still permits them.
    ++g_state_revision;
    g_remote_map_id = -1;
    cancel_filter();
    schedule_scan();
}

void force_rescan()
{
    if (g_scan_running) return;
    g_entity_map.clear();
    schedule_scan();
}

void next_entity()
{
    if (g_category != Category::UniqueLocations) ensure_correct_map();
    if (filtered_view().empty()) {
        scan_entities();
        if (filtered_view().empty()) return;
    }
    int n = static_cast<int>(filtered_view().size());
    FilterContext ctx;
    int start = g_index;
    for (int attempts = 0; attempts < n; ++attempts) {
        g_index = (g_index + 1) % n;
        if (pathfinding_passes(filtered_view()[static_cast<size_t>(g_index)], ctx)) {
            save_selected_identifier();
            return;
        }
    }
    g_index = start;
}

void previous_entity()
{
    if (g_category != Category::UniqueLocations) ensure_correct_map();
    if (filtered_view().empty()) {
        scan_entities();
        if (filtered_view().empty()) return;
    }
    int n = static_cast<int>(filtered_view().size());
    FilterContext ctx;
    if (g_index < 0) g_index = 0;
    int start = g_index;
    for (int attempts = 0; attempts < n; ++attempts) {
        g_index = (g_index - 1 + n) % n;
        if (pathfinding_passes(filtered_view()[static_cast<size_t>(g_index)], ctx)) {
            save_selected_identifier();
            return;
        }
    }
    g_index = start;
}

bool no_reachable_entities()
{
    if (!pathfinding_enabled() || filtered_view().empty()) return false;
    FilterContext ctx;
    for (auto& e : filtered_view())
        if (pathfinding_passes(e, ctx)) return false;
    return true;
}

bool select_first_reachable()
{
    if (filtered_view().empty()) return false;
    FilterContext ctx;
    int n = static_cast<int>(filtered_view().size());
    for (int i = 0; i < n; ++i) {
        int idx = (std::max(g_index, 0) + i) % n;
        if (pathfinding_passes(filtered_view()[static_cast<size_t>(idx)], ctx)) {
            g_index = idx;
            save_selected_identifier();
            return true;
        }
    }
    return false;
}

void reapply_filter()
{
    g_views_ready = false;
    apply_filter();
    if (g_index >= static_cast<int>(filtered_view().size())) g_index = 0;
}

void set_filter_to_layer(bool)
{
    // FilterToLayer's setter: the filter state is the setting itself; re-apply at once.
    reapply_filter();
}

void set_category(Category c)
{
    if (g_category == c) return;
    g_category = c;
    clear_selected_identifier();
    // Every published generation already contains this view. If the map is still
    // being captured, let its pending worker prepare all views together.
    g_index = 0;
    if (c == Category::UniqueLocations) return;
    if (g_views_ready && literal_inventory() && game::is(game::Id::FF5) &&
        g_last_scanned_map_id == current_map_id_or_user_data() &&
        flight_inventory(g_last_scanned_map_id, field::current_vehicle())) {
        // The inventory already contains every category. The normal refresh
        // can update the sort order after the new selection has spoken.
        return;
    }
    Vec3 at;
    if (g_views_ready && player_local_position(at) && (!g_view_origin ||
        at.x != g_view_origin->x || at.y != g_view_origin->y || at.z != g_view_origin->z)) {
        // Preserve nearest-first category entry after movement. Refresh only the
        // small live row snapshot/sort, without waiting for a full entity scan.
        g_views_ready = false;
        apply_filter();
    }
}

Category category() { return g_category; }

EntityPtr current_entity()
{
    if (g_category != Category::UniqueLocations) ensure_correct_map();
    if (filtered_view().empty() || g_index < 0 || g_index >= static_cast<int>(filtered_view().size())) return nullptr;
    auto entity = filtered_view()[static_cast<size_t>(g_index)];
    return entity && entity->is_alive() ? entity : nullptr;
}

int current_index() { return g_index; }
int count() { return static_cast<int>(filtered_view().size()); }
double captured_at() { return g_view_captured_at; }

std::vector<unity::Vec3> map_exit_positions()
{
    // GetMapExitPositions: every MapExitEntity of the unfiltered list (wall-tone suppression)
    return g_exit_positions;
}

} // namespace scanner

std::vector<unity::Vec3> map_exit_positions() { return scanner::map_exit_positions(); }

int capture_soundscape(sound::scape::Snapshot& output,size_t& next,uint64_t& revision)
{
    const auto& entities=g_audio_entities;
    if(g_last_scanned_map_id!=current_map_id_or_user_data()) return -1;
    if(!revision) revision=g_audio_revision;
    if(revision!=g_audio_revision || entities.size()>sound::scape::max_rows) return -1;
    const double until=frame::now()+.00025;
    size_t count=0;
    while(next<entities.size() && count++<512 && frame::now()<until) {
        const auto& e=entities[next++];
        if(!e || e->remote() || e->kind == Kind::Landmark || !e->is_alive()) continue;
        sound::scape::Row row;
        row.id=uint64_t(reinterpret_cast<uintptr_t>(e.get()));
        switch(e->kind) {
        case Kind::TreasureChest: row.kind=sound::scape::Kind::Chest; row.opened=e->is_opened(); break;
        case Kind::NPC: row.kind=e->category()==Category::Objects?sound::scape::Kind::Event:sound::scape::Kind::NPC; break;
        case Kind::MapExit: row.kind=sound::scape::Kind::Exit; break;
        case Kind::SavePoint: row.kind=sound::scape::Kind::SavePoint; break;
        case Kind::Vehicle: row.kind=sound::scape::Kind::Vehicle; break;
        case Kind::ScriptTrigger: row.kind=sound::scape::Kind::Script; break;
        default: row.kind=sound::scape::Kind::Event; break;
        }
        const auto position=e->position();
        row.x=position.x/16; row.north=position.y/16; row.layer=e->cell_layer;
        row.destination=e->dest_map_id; row.door=e->audio_door;
        row.world_exit=(e->branching_world_exit||e->aerial_transition||surface_target(*e))&&e->kind==Kind::MapExit;
        if(const auto* destination=baked::submap_by_map_id(row.destination))row.world_exit|=destination->world;
        if(e->game) {
            const int layer=game_object_layer(e->game)-9;if(layer>=0&&layer<=2)row.layer=layer;
            auto* property=entity_property(e->game);
            if(property&&r::kPropertyEvent.is(property)) {
                row.script=ref::rd<int32_t>(property,r::fEventScriptId);
                row.action=ref::rd<int32_t>(property,r::fEventActionId);
            }
        }
        row.verified_exit=e->audio_exit;
        row.hint=e->audio_hint; row.event_type=e->event_type;
        output.rows.push_back(std::move(row));
    }
    return next==entities.size()?1:0;
}

} // namespace field
