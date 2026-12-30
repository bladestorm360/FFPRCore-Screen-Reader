// Ports FF1 Core/EntityNavigationManager.cs, Core/CategoryManager.cs and, from
// Core/FFI_ScreenReaderMod.cs: CycleNext, CyclePrevious, AnnounceCurrentEntity,
// AnnounceEntityOnly, ForceEntityRescan, CycleNextCategory, CyclePreviousCategory,
// ResetToAllCategory, GetSelectedEntity, GetCurrentMapId (navigation.cpp), AnnounceCurrentMap,
// the filter reactions of TogglePathfindingFilter / ToggleMapExitFilter / ToggleToLayerFilter,
// and OnSceneLoaded (the scene-loaded event; see scene_events.h).
//
// NavigationTargetTracker lives in src/core/fieldnav; this file reaches it through the actions
// "NavigationTargetTracker.MarkEntity" and "NavigationTargetTracker.Clear".
//
// Actions defined: Mod.CycleNext, Mod.CyclePrevious, Mod.AnnounceCurrentEntity,
// Mod.AnnounceEntityOnly, Mod.ForceEntityRescan, Mod.CycleNextCategory,
// Mod.CyclePreviousCategory, Mod.ResetToAllCategory, Mod.AnnounceCurrentMap,
// Settings.Changed.PathfindingFilter, Settings.Changed.MapExitFilter,
// Settings.Changed.ToLayerFilter.
#include "baked_nav.h"
#include "field_api.h"
#include "field_internal.h"
#include "exdeath_floor.h"
#include "guidance_text.h"
#include "pyramid_routes.h"
#include "ff5_flight.h"
#include "ronka_routes.h"
#include "forest_routes.h"
#include "target_kind.h"
#include "nautilus_surface.h"
#include "world_landmarks.h"
#include "map_names.h"
#include "object_cache.h"
#include "scene_events.h"
#include "storyline.h"
#include "ff5_istory_b5.h"
#include "map_state.h"
#include "../../games/ff6/sealed_gate_chests.h"
#include "../../games/ff6/floating_continent_chests.h"
#include "../core.h"
#include "../frame.h"
#include "../game.h"
#include "../fieldnav/autowalk.h"
#include "../fieldnav/audio_loops.h"
#include "../fieldnav/route_readout.h"
#include "../ui/preferences.h"
#include "../hooks.h"
#include "../log.h"
#include "../modtext.h"
#include "../say.h"
#include "../system/system.h"
#include "../text.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace field {

std::wstring category_name(Category c)
{
    switch (c) {
    case Category::All: return T(L"All");
    case Category::Chests: return T(L"Treasure Chests");
    case Category::NPCs: return T(L"NPCs");
    case Category::MapExits: return T(L"Map Exits");
    case Category::Events: return T(L"Events");
    case Category::Vehicles: return T(L"Vehicles");
    case Category::SavePoints: return T(L"Save Points");
    case Category::Objects: return T(L"Objects");
    case Category::Storyline: return T(L"Storyline");
    case Category::UniqueLocations: return T(L"Unique Locations");
    }
    return T(L"Unknown");
}

namespace {
namespace readout = ffpr::fieldnav::route_readout;

void speak(const std::wstring& t) { ffpr::say(t, true); }

bool guided_selection_active()
{
    return queries::is("FF6.SealedGate.RouteActive") ||
           queries::is("FF6.FloatingContinent.ChestRouteActive");
}

void mark_entity()
{
    scanner::remember_selection();
    if (actions::defined("NavigationTargetTracker.MarkEntity")) actions::run("NavigationTargetTracker.MarkEntity");
}

void clear_target()
{
    if (actions::defined("NavigationTargetTracker.Clear")) actions::run("NavigationTargetTracker.Clear");
}

// =========================================================================================
// EntityNavigationManager
// =========================================================================================
int g_nav_last_scanned_map_id = -1;
uint64_t g_category_generation = 0; // event identity, including a return to the same enum
Category g_current_category = Category::All;
storyline::Selection g_storyline_selection;
storyline::BranchSelection g_storyline_branch;
std::optional<int> g_storyline_save_slot;

struct StorylineView {
    storyline::Stage stage;
    storyline::BranchId branch = storyline::BranchId::Campaign;
    std::wstring_view branch_name_key{};
    int ordinal = 0;
    int total = 0;
    std::wstring_view notice{};
    int branch_number = 0;
    bool public_branch_name = false;
};

struct StorylineRoute {
    storyline::BranchId branch;
    storyline::Objective objective;
    bool walking;
    bool local_guide;
    uint64_t readout_token = 0;
    int origin_map = 0;
    int contact_map = 0;
    uint64_t game_session = 0;
};
std::optional<StorylineRoute> g_storyline_route;

bool storyline_route_in_current_game()
{
    return g_storyline_route && g_storyline_route->game_session == ffpr::system::main_game_generation();
}

void retire_storyline_route()
{
    if (g_storyline_route && g_storyline_route->local_guide)
        actions::run("PuzzleGuide.YieldToAutowalk");
    g_storyline_route.reset();
}

/// EnsureFieldContext: the player is on an active field map and no menu is open.
bool ensure_field_context(bool report_missing = true)
{
    if (!queries::is("GameStatePatches.IsFieldNavigationReady") ||
        queries::is("GameStatePatches.IsInputTransitionBlocked") ||
        queries::is("BattleStateHelper.IsInBattle")) return false;
    if (menu_state::any_active()) return false;

    void* map = cache::get_or_refresh(r::kFieldMap);
    if (!map || !unity::active_in_hierarchy(map)) {
        if (report_missing) speak(T(L"Not on map"));
        return false;
    }
    void* pc = cache::get_or_refresh(r::kFieldPlayerController);
    if (!pc || !ref::rd<void*>(pc, r::fFieldPlayer)) {
        if (report_missing) speak(T(L"Not on map"));
        return false;
    }
    return true;
}

StorylineView storyline_view(int direction = 0, bool inspect = false)
{
    storyline::Stage stage;
    std::vector<storyline::Branch> branches;
    if (game::is(game::Id::FF1)) {
        storyline::Ff1Receipts receipts;
        map_state::read_scenario_flags(receipts);
        stage = storyline::ff1_stage(receipts, current_map_id());
    } else if (game::is(game::Id::FF2)) {
        storyline::Ff2Receipts receipts;
        storyline::Ff2Keywords keywords;
        map_state::read_scenario_flags(receipts);
        if (receipts[0] == 1 && receipts[82] == 0)
            map_state::read_keyword_flags(storyline::kFirstFf2Keyword, keywords);
        stage = storyline::ff2_stage(receipts, keywords);
    } else if (game::is(game::Id::FF3)) {
        storyline::Ff3Receipts receipts;
        map_state::read_scenario_flags(receipts);
        const int map = current_map_id();
        const auto unei_joined = map == 142 && receipts[80] == 1 && receipts[81] == 0 ?
            map_state::local_value(map, 1) : std::nullopt;
        stage = storyline::ff3_stage(receipts, map, unei_joined);
    } else if (game::is(game::Id::FF4)) {
        storyline::Ff4Receipts receipts;
        map_state::read_scenario_flags(receipts);
        stage = storyline::ff4_stage(receipts);
    } else if (game::is(game::Id::FF5)) {
        storyline::Ff5Receipts receipts;
        map_state::read_scenario_flags(receipts);
        const int map = current_map_id();
        stage = storyline::ff5_stage(receipts, map);
        if (stage.objective)
            stage.local_guide = storyline::ff5_local_guide(stage.objective->id, map);
        branches = storyline::ff5_branches(receipts, map);
    } else if (game::is(game::Id::FF6)) {
        storyline::Ff6Receipts receipts;
        map_state::read_scenario_flags(receipts);
        const int map = current_map_id();
        const auto meat = receipts[125] == 1 && receipts[126] == 0 ? map_state::has_dried_meat() : std::nullopt;
        const auto escort = map == 67 && receipts[101] == 1 && receipts[42] == 0 ?
            map_state::local_value(map, 1) : std::nullopt;
        stage = storyline::ff6_stage(receipts, map, meat, escort);
        if (map == 584) {
            branches = storyline::ff6_branches(receipts, map, {});
        } else {
            const bool ruin_travel = receipts[297] == 1 && receipts[306] == 1;
            const bool falcon = ruin_travel && receipts[353] == 1 && receipts[591] == 0;
            const bool need_reunion_party = falcon && (receipts[370] == 0 ||
                (receipts[391] == 1 && receipts[392] == 0) || (receipts[393] == 1 && receipts[398] == 0));
            const bool need_weapon = falcon && receipts[298] == 1 && receipts[372] == 1 && receipts[375] == 0;
            const bool need_scene_party = receipts[0] == 1 && (receipts[41] == 1 || ruin_travel);
            const auto state = need_scene_party || need_reunion_party || need_weapon || ruin_travel ?
                map_state::ff6_reunion_state(map, need_scene_party || need_reunion_party, need_weapon) :
                map_state::Ff6ReunionState{};
            if (ruin_travel) branches = storyline::ff6_branches(receipts, map, state);
            auto scenes = storyline::ff6_character_scenes(receipts, map, state);
            // Keep an already-selected scene's completion/unavailability
            // receipt, even if it was the last playable optional destination.
            if (branches.empty() && std::any_of(scenes.begin(), scenes.end(), [](const auto& scene) {
                    return scene.stage.objective.has_value() || scene.id == g_storyline_branch.id;
                })) branches.push_back({storyline::BranchId::Campaign, {}, stage});
            if (!branches.empty()) branches.insert(branches.end(), scenes.begin(), scenes.end());
        }
    }
    // The game writes CurrentSlotId after saves as well as loads. Keep the
    // route's existing branch preferences while it belongs to this game.
    auto slot = g_storyline_save_slot;
    if (!storyline_route_in_current_game() && (!branches.empty() || slot))
        slot = ffpr::system::current_storyline_save_slot();
    if (!branches.empty()) {
        const auto key = slot && *slot > 0 ? "StorylineDestinationSlot" + std::to_string(*slot) : std::string{};
        auto selection = g_storyline_branch;
        if (slot && slot != g_storyline_save_slot) {
            int preferred = key.empty() ? 0 : settings::get_int(key.c_str(), 0);
            if (preferred < 0 || preferred > static_cast<int>(storyline::BranchId::HireShadowKohlingen)) preferred = 0;
            selection.id = static_cast<storyline::BranchId>(preferred);
        }
        const auto previous = selection.id;
        // The former separate Rift entry is now FFV's main route.
        if (game::is(game::Id::FF5) && previous == storyline::BranchId::Rift)
            selection.id = storyline::BranchId::Campaign;
        const auto choice = selection.resolve(branches, direction);
        if (!inspect) {
            g_storyline_branch = selection;
            if (slot) g_storyline_save_slot = slot;
            if (!key.empty() && selection.id != previous)
                settings::set_int(key.c_str(), static_cast<int>(selection.id));
        }
        if (choice.branch)
            return {choice.branch->stage, choice.branch->id, choice.branch->name_key,
                    choice.ordinal, choice.total, choice.notice, choice.branch_number, choice.branch->public_name};
        return {stage, storyline::BranchId::Campaign, {}, 0, 0, choice.notice};
    }
    if (!inspect && slot && slot != g_storyline_save_slot) {
        g_storyline_branch = {};
        g_storyline_save_slot.reset();
    }
    if (!stage.objective) {
        if (!inspect) g_storyline_selection = {};
        return {stage};
    }
    auto selection = g_storyline_selection;
    stage.objective = selection.resolve(*stage.objective, stage.advice, direction != 0);
    if (!inspect) g_storyline_selection = selection;
    return {stage};
}

std::wstring storyline_label(const StorylineView& view)
{
    const bool spoilers = ui::prefs::storyline_spoilers_enabled();
    std::wstring label;
    if ((spoilers || view.public_branch_name) && !view.branch_name_key.empty()) {
        if (view.branch_name_key.starts_with(L"MSG_")) {
            label = get_message(std::wstring{view.branch_name_key});
            if (label == view.branch_name_key) label.clear();
        } else {
            label = T(view.branch_name_key);
        }
    } else if (!spoilers && view.branch_number > 0) {
        label = TF(L"Side story {0}", {std::to_wstring(view.branch_number)});
    }
    if (label.empty()) label = T(storyline::selection_label_key(view.stage, spoilers));
    if (view.total > 1)
        label += L" " + TF(L"({0} of {1})", {std::to_wstring(view.ordinal), std::to_wstring(view.total)});
    return label;
}

void announce_storyline(const StorylineView& view, speech::Timing timing = {}, std::wstring category = {})
{
    std::vector<std::wstring> messages;
    if (!category.empty()) messages.push_back(std::move(category));
    if (!view.notice.empty()) messages.push_back(T(view.notice));
    if (view.notice.empty() || !view.stage.complete) messages.push_back(storyline_label(view));
    ffpr::say_sequence(std::move(messages), true, timing);
}

void route_to_storyline(bool walking, double requested_at, bool automatic = false);

bool hand_storyline_walk_to_guide()
{
    if (g_current_category != Category::Storyline || !g_storyline_route ||
        !g_storyline_route->walking || g_storyline_route->local_guide) return false;
    if (!storyline_route_in_current_game()) {
        ffpr::fieldnav::autowalk::cancel();
        return true;
    }
    if (g_storyline_route->contact_map != current_map_id() || !ui::prefs::autowalk_enabled() ||
        !ensure_field_context(false)) return false;
    const auto view = storyline_view(0, true);
    if (view.branch != g_storyline_route->branch || !view.stage.objective ||
        !view.stage.local_guide || !view.notice.empty()) return false;
    // Release the incoming walk before the guide captures the landing tile.
    // Two route owners must not plan or move from this arrival concurrently.
    ffpr::fieldnav::autowalk::cancel();
    route_to_storyline(true, frame::now(), true);
    return true;
}

void review_storyline_on_field_return()
{
    if (g_current_category != Category::Storyline ||
        (!g_storyline_route && g_storyline_branch.id == storyline::BranchId::Campaign))
        return;
    frame::cancel_label("Storyline.FieldReturn");
    frame::every_frame([generation = g_category_generation] {
        if (generation != g_category_generation || g_current_category != Category::Storyline) return false;
        if (!ensure_field_context(false)) return true;
        // Native main-game initialization changes the route owner, including
        // when the player reloads the same numbered slot.
        if (g_storyline_route && !storyline_route_in_current_game()) {
            if (g_storyline_route->walking) ffpr::fieldnav::autowalk::cancel();
            readout::cancel();
            baked_nav::clear_pending();
            retire_storyline_route();
            g_storyline_branch = {};
            g_storyline_selection = {};
            g_storyline_save_slot.reset();
        }
        const auto view = storyline_view();
        if (!view.notice.empty()) {
            if (g_storyline_route && g_storyline_route->walking) ffpr::fieldnav::autowalk::cancel();
            retire_storyline_route();
            if (view.stage.complete) ffpr::say(T(view.notice), false);
            else ffpr::say_sequence({T(view.notice), storyline_label(view)}, false);
        } else if (g_storyline_route && view.branch == g_storyline_route->branch && view.stage.objective &&
                   (*view.stage.objective != g_storyline_route->objective ||
                    view.stage.local_guide != g_storyline_route->local_guide ||
                    (g_storyline_route->contact_map == g_storyline_route->origin_map &&
                     current_map_id() != g_storyline_route->origin_map))) {
            const auto route = *g_storyline_route;
            const bool active = route.walking ? ui::prefs::autowalk_enabled() && ffpr::fieldnav::autowalk::active() :
                ui::prefs::auto_route_readout() && readout::current(route.readout_token);
            // The FFVI walker owns this arrival until the native controller
            // is usable. Its continuation then delegates before replanning.
            if (route.walking && game::is(game::Id::FF6) && !route.local_guide && view.stage.local_guide &&
                current_map_id() != route.origin_map && current_map_id() == route.contact_map) return false;
            if (active) route_to_storyline(route.walking, frame::now(), true);
        }
        return false;
    }, "Storyline.FieldReturn", 120);
}

void route_to_storyline(bool walking, double requested_at, bool automatic)
{
    const auto view = storyline_view();
    const auto& stage = view.stage;
    const auto& objective = stage.objective;
    g_storyline_route.reset();
    if (!objective || !view.notice.empty()) { announce_storyline(view); return; }
    if (!stage.instruction.empty()) {
        readout::cancel();
        ffpr::fieldnav::autowalk::cancel();
        speak(T(stage.instruction));
        return;
    }
    if (view.ordinal > 0 || (walking && game::is(game::Id::FF6)))
        g_storyline_route = StorylineRoute{
            .branch = view.branch, .objective = *objective, .walking = walking,
            .local_guide = stage.local_guide, .origin_map = current_map_id(),
            .game_session = ffpr::system::main_game_generation()};
    if (stage.local_guide && actions::defined("GameModule.PuzzleGuide")) {
        readout::cancel();
        if (walking && game::is(game::Id::FF6) && actions::run("GameModule.StorylineWalk")) return;
        if (!actions::run("GameModule.StorylineRoute")) actions::run("GameModule.PuzzleGuide");
        return;
    }
    const int map = current_map_id();
    if (storyline::ff5_ronka_ascent(objective->id, map)) {
        const auto vehicle = current_vehicle();
        if (vehicle.valid && vehicle.id == kFf5RonkaAirship && vehicle.type == 8) {
            readout::cancel();
            ffpr::fieldnav::autowalk::cancel();
            speak(T(L"Press Confirm, choose Fly higher with Up, then press Confirm again."));
            return;
        }
    }
    if (!baked_nav::prepared()) { speak(T(L"Navigation map data unavailable")); return; }
    storyline::Ff5RouteContext route_context;
    if (objective->id == storyline::kFf5ForkTower && map == 19 && current_vehicle().id <= 1) {
        const auto vehicles = saved_world_vehicles();
        route_context.recover_shrine_airship = std::any_of(vehicles.begin(), vehicles.end(), [](const auto& craft) {
            return craft.map == 19 && craft.id == 7;
        });
    }
    if ((objective->id == storyline::kFf5RiftEntrance || objective->id == storyline::kFf5TrenchEntrance) &&
        map == 19 && current_vehicle().id <= 1) {
        // Completing Istory Falls can leave the airship in its underwater
        // form. Read the native saved vehicle records on this request only.
        const auto vehicles = saved_world_vehicles();
        route_context.retrieve_submarine = std::any_of(vehicles.begin(), vehicles.end(), [](const auto& craft) {
            return craft.map == 29 && craft.id == 13;
        }) && std::none_of(vehicles.begin(), vehicles.end(), [](const auto& craft) {
            return craft.map == 19 && (craft.id == 7 || craft.id == 17 || craft.id == 18 || craft.id == 19);
        });
    }
    if (game::is(game::Id::FF5) && map == 465)
        route_context.trench_passage_open = map_state::area_value(map, 2);
    if (map == 543 && game::is(game::Id::FF5)) {
        if (const auto* floor = baked::submap_by_map_id(map)) {
            const auto& objects = baked::grids(*floor).objects;
            const auto actor = std::find_if(objects.begin(), objects.end(), [](const auto& object) {
                return object.type == baked::ObjType::Entity && object.entity_id() == 13;
            });
            if (actor != objects.end())
                route_context.rift_tree_hidden = map_state::entity_hidden(map, 13, baked::object_identifier(*actor));
        }
    }
    auto candidates = storyline::contacts(*objective, map, route_context);
    if (candidates.empty()) { speak(T(L"Navigation map data unavailable")); return; }
    if (g_storyline_route) g_storyline_route->contact_map = candidates.front().goal.map_id;

    if (walking) {
        readout::cancel();
        if (g_storyline_route) {
            for (auto& candidate : candidates)
                candidate.instruction = T(guidance_text::instruction(candidate.instruction,candidate.kind==TargetKind::Interact));
            ffpr::fieldnav::autowalk::request_storyline(std::move(candidates),
                game::is(game::Id::FF6) ? &hand_storyline_walk_to_guide : nullptr);
            return;
        }
        auto target = std::move(candidates.front());
        // Continuing a walk speaks directions. Keep the title on the
        // selection channel so a saved route cannot replay it later.
        ffpr::fieldnav::autowalk::request(std::move(target.goal), target.kind, {});
        return;
    }
    for (auto& candidate : candidates) {
        candidate.goal.moving_flight_directions = true;
        candidate.goal.spoken_leg_limit = readout::leg_limit();
        candidate.instruction = T(guidance_text::instruction(candidate.instruction,candidate.kind==TargetKind::Interact));
    }
    const auto token = readout::begin([] {
        if (g_current_category == Category::Storyline) route_to_storyline(false, frame::now(), true);
    });
    if (g_storyline_route) g_storyline_route->readout_token = token;
    baked_nav::request_storyline_guidance(std::move(candidates),
        [generation = g_category_generation, branch = view.branch, id = objective->id, requested_at, token, automatic](PathInfo path) {
            if (!readout::current(token) || generation != g_category_generation ||
                g_current_category != Category::Storyline || !ensure_field_context()) return;
            const auto current = storyline_view(0, true);
            if (current.branch != branch || !current.stage.objective || current.stage.objective->id != id) return;
            auto message = path.success && !path.description.empty() ? path.description :
                (!path.reason.empty() ? path.reason : T(L"No path"));
            if (path.success && !path.guidance.empty()) message += L" " + path.guidance;
            const speech::Timing timing{speech::Feature::Directions, requested_at, requested_at};
            if (!path.warning.empty() && ui::prefs::mod_warnings_enabled()) ffpr::say_sequence({path.warning, message}, !automatic, timing);
            else ffpr::say(message, !automatic, timing);
            readout::follow(path, token, [generation, branch, id] {
                if (generation != g_category_generation || g_current_category != Category::Storyline) return;
                const auto current = storyline_view(0, true);
                if (current.branch == branch && current.stage.objective && current.stage.objective->id == id)
                    route_to_storyline(false, frame::now(), true);
            });
        }, ui::prefs::auto_route_readout());
}

/// Refresh live deltas asynchronously; browsing uses the prepared category views.
void refresh_entities_if_needed()
{
    if (g_current_category == Category::UniqueLocations) return;
    int id = current_map_id();
    bool map_changed = id != g_nav_last_scanned_map_id && id > 0 && g_nav_last_scanned_map_id > 0;
    if (map_changed) {
        // Refresh (not Clear) the cached controller: an early return later in the action would
        // otherwise leave the entry empty and collapse the field context.
        cache::refresh(r::kFieldPlayerController);
        scanner::force_rescan();
        g_nav_last_scanned_map_id = id;
        clear_target();
    } else {
        scanner::scan_entities();
        if (g_nav_last_scanned_map_id <= 0 && id > 0) g_nav_last_scanned_map_id = id;
    }
}

/// Where a route to this entity ends (field_api.h TargetKind): beside and facing an NPC or
/// chest, on an exit, on a vehicle or save point; an event by what is baked at its cell.
TargetKind target_kind_of(const Entity& e)
{
    if(nautilus_surface::matches(static_cast<int>(game::current()),e.local_baked_map_id,
        {e.cell_layer,e.cell_x,e.cell_y},e.entity_id,e.audio_hint))return TargetKind::Spot;
    if (game::is(game::Id::FF6) && e.category() == Category::Objects &&
        (e.remote() ? e.remote_map_id : current_map_id()) == ffpr::ff6::sealed_gate::gate_room &&
        e.entity_id == ffpr::ff6::sealed_gate::gate_approach) return TargetKind::Infer;
    return navigation_target_kind(e.kind,e.category(),e.aerial_transition,!e.vehicle_pad.empty());
}

// Only targets on the player's map share its coordinate space.
std::wstring straight_line_bearing(int map_id, unity::Vec3 player, unity::Vec3 target)
{
    unity::Vec3 delta{target.x - player.x, target.y - player.y, 0};
    if (!std::isfinite(delta.x) || !std::isfinite(delta.y)) return {};
    if (const auto* map = baked::submap_by_map_id(map_id)) {
        if (const int width = baked::wrap_width(*map)) delta.x = std::remainder(delta.x, width * 16.f);
        if (const int height = baked::wrap_height(*map)) delta.y = std::remainder(delta.y, height * 16.f);
    }
    const auto distance = std::hypot(delta.x, delta.y);
    if (distance == 0) return TF(L"{0} in a straight line", {format_steps(0)});
    return TF(L"{0} in a straight line", {format_steps(distance) + L" " + direction_name({}, delta)});
}

/// Only the selected object is evaluated. Native capture and owned route work are
/// asynchronous; the independent browse request cannot replace beacon/walk plans.
void format_current_entity(std::function<void(std::wstring)> publish)
{
    baked_nav::cancel_browse_route();
    const auto e = scanner::current_entity();
    if (!e) { publish({}); return; }
    const auto ordinal = L" " + TF(L"({0} of {1})", {text::num(scanner::current_index() + 1), text::num(scanner::count())});
    if(e->hovercraft_is_carried()) {publish(e->format_description({},false,{})+ordinal);return;}
    FilterContext ctx;
    const auto position = e->position();
    const int map_id = e->kind == Kind::Landmark ? e->local_baked_map_id : current_map_id();
    bool flying_world = false;
    if (game::is(game::Id::FF5) && !e->remote() && e->kind != Kind::Landmark) {
        if (const auto* map = baked::submap_by_map_id(map_id); map && map->world) {
            const auto vehicle = current_vehicle();
            flying_world = vehicle.valid && ff5_flight(vehicle.id, vehicle.type);
        }
    }
    if (e->kind == Kind::Landmark || flying_world) {
        // A bearing stays useful while flying and does not claim the exit is
        // reachable. Backslash proves a route and a legal landing separately.
        const auto bearing = ctx.field_player ? straight_line_bearing(map_id, ctx.player_position, position) : std::wstring();
        publish(e->format_description(ctx.player_position, false, bearing) + ordinal);
        return;
    }
    baked_nav::MapGoal goal;
    goal.map_id = e->remote()?e->remote_map_id:map_id;
    goal.entity_id = e->entity_id;
    if(e->kind==Kind::Vehicle)goal.transportation_id=e->transportation_id;
    if (e->raw_name_known) goal.raw_name = e->audio_hint;
    if (e->kind == Kind::MapExit && !e->vehicle_pad.empty())
        goal.object_type = int(baked::ObjType::TransportationEventAction);
    if(e->kind==Kind::TreasureChest)goal.object_type=ff5_istory_b5::destination_type(
        static_cast<int>(game::current()),goal.map_id,goal.entity_id,goal.raw_name);
    if(e->remote())goal.cell={e->cell_layer,e->cell_x,e->cell_y};
    else if (!baked_nav::cell_at(ctx.map_handle, position, goal.cell)) {
        publish(e->format_description({}, false, T(L"Navigation map data unavailable")) + ordinal); return;
    }
    bool switch_chest_before_escape = false;
    if (game::is(game::Id::FF6) && e->kind == Kind::TreasureChest && !e->is_opened()) {
        using namespace ffpr::ff6::floating_continent;
        if (const int chest = selected_chest(goal)) {
            const auto started = map_state::ready_scenario_flag(escape_started);
            std::wstring note;
            if (chest == escape_chest && started == 0) note = T(L"Story gated");
            if (chest == escape_chest && started == 1) {
                if (const auto stage = map_state::area_value_on_loaded_map(map_id, area, 1)) {
                    if (*stage < 10) note = T(escape_onward);
                    if (*stage >= 11) note = T(escape_cut_off);
                }
            }
            switch_chest_before_escape = chest == switch_chest && started != 1;
            if (switch_chest_before_escape &&
                map_state::area_value_on_loaded_map(map_id, area, 5) == 0) note = T(switch_route);
            if (!note.empty()) { publish(e->format_description({}, false, note) + ordinal); return; }
        }
    }
    const auto generation = g_category_generation;
    baked_nav::request_browse_route(goal, target_kind_of(*e),
        [e, position, map_id = goal.map_id, generation, switch_chest_before_escape,
         publish = std::move(publish)](baked_nav::BrowseRoute path) {
            if (generation != g_category_generation || scanner::current_entity() != e ||
                !ensure_field_context() || !e->is_alive()) return;
            const auto now = e->position();
            // The Phantom Village accessory seller can move during browse.
            // His fixed counter relays use the same aisle in either pose.
            const bool accessory_counter = game::is(game::Id::FF5) && map_id == 183 &&
                !e->remote() && e->kind == Kind::NPC && e->entity_id == 19;
            const bool direct = path.direct &&
                (accessory_counter || (now.x == position.x && now.y == position.y && now.z == position.z));
            FilterContext current;
            std::wstring note;
            if (!direct) {
                const bool destination_floor = e->remote() && path.via_map_id == map_id && !path.via_arrival_label;
                auto via = path.via_map_id > 0 && !destination_floor ?
                    baked_nav::map_name_of(path.via_map_id) : std::wstring();
                if (path.via_arrival_label && !via.empty()) via += L", " + T(path.via_arrival_label);
                note = !via.empty() ? TF(L"Requires travelling through {0} first", {via}) : path.reason;
                if (switch_chest_before_escape && note == T(L"Story gated"))
                    note = T(ffpr::ff6::floating_continent::switch_route);
                if (note.empty() && path.same_floor_detour && !e->remote() && current.field_player)
                    note = straight_line_bearing(map_id, current.player_position, now);
                if (note.empty() && !destination_floor && !path.same_floor_detour)
                    note = T(L"Not directly reachable");
            }
            if (!direct && !e->remote() && note == T(L"Story gated") && current.field_player) {
                const auto bearing = straight_line_bearing(map_id, current.player_position, now);
                if (!bearing.empty()) note += L". " + bearing;
            }
            const auto ordinal = L" " + TF(L"({0} of {1})", {text::num(scanner::current_index() + 1), text::num(scanner::count())});
            publish(e->format_description(current.player_position, direct, note) + ordinal);
        });
}

void request_continued_readout(const baked_nav::MapGoal& goal, TargetKind kind, const std::wstring& name);

void announce_ready_entity(bool walking, double requested_at, bool automatic = false)
{
    const EntityPtr e = scanner::current_entity();
    baked_nav::MapGoal walk_goal;
    TargetKind kind=TargetKind::Infer;
    std::wstring name;
    if(!e) {
        // During a floor transition local rows can publish before the remote
        // target is restored. The stable pending destination owns that gap;
        // category/browse changes already clear it. Never select another chest.
        if (scanner::remembered_chest(walk_goal, name)) kind = TargetKind::Interact;
        else if(!baked_nav::pending_goal(walk_goal,kind,name)) {
            speak(T(L"No entity selected"));return;
        }
    } else {
        if(e->hovercraft_is_carried()) {speak(e->format_description({},false,{}));return;}
        mark_entity();
        FilterContext ctx;
        if (!ctx.field_player || !unity::transform(ctx.field_player)) {
            speak(T(L"Cannot determine directions"));return;
        }
        kind=target_kind_of(*e);
        if(e->remote()) {
            walk_goal.map_id=e->remote_map_id;
            walk_goal.cell={e->cell_layer,e->cell_x,e->cell_y};
        } else {
            if(!baked_nav::cell_at(ctx.map_handle,e->position(),walk_goal.cell)) {
                speak(T(L"Navigation map data unavailable"));return;
            }
            walk_goal.map_id=current_map_id();
            if(e->game && (kind==TargetKind::Interact || kind==TargetKind::Infer || kind==TargetKind::Transition)) {
                const int layer = game_object_layer(e->game) - 9;
                if (layer >= 0 && layer <= 2) walk_goal.cell.layer = layer;
                walk_goal.object_type = object_type_of(entity_property(e->game));
            }
        }
        walk_goal.entity_id=e->entity_id;
        if(e->kind==Kind::Vehicle)walk_goal.transportation_id=e->transportation_id;
        if (e->kind == Kind::MapExit && !e->vehicle_pad.empty())
            walk_goal.object_type = int(baked::ObjType::TransportationEventAction);
        if(e->raw_name_known&&e->audio_hint.size()<256)walk_goal.raw_name=e->audio_hint;
        if(e->kind==Kind::TreasureChest)walk_goal.object_type=ff5_istory_b5::destination_type(
            static_cast<int>(game::current()),walk_goal.map_id,walk_goal.entity_id,walk_goal.raw_name);
        const auto floor=e->remote()?e->floor_name:current_map_name();
        name=e->display_name()+(floor.empty()?std::wstring():L" ("+floor+L")");
    }
    if (!automatic && game::is(game::Id::FF6)) {
        if(kind==TargetKind::Interact&&(!e||!e->is_opened())&&
           ffpr::ff6::story::request_floating_continent_chest(walk_goal,walking))return;
        if(kind==TargetKind::Interact&&ffpr::ff6::story::request_sealed_gate_chest(walk_goal,walking))return;
        if(kind==TargetKind::Transition&&ffpr::ff6::story::request_sealed_gate_exit(walk_goal,walking))return;
    }
    if ((!e || (e->kind == Kind::TreasureChest && (!e->is_opened() ||
            pyramid_routes::sliding_chest(walk_goal.map_id, walk_goal.entity_id, walk_goal.cell)))) &&
        game::is(game::Id::FF5) && current_map_id() == pyramid_routes::timed_floor &&
        pyramid_routes::timed_passage_chest(walk_goal.map_id, walk_goal.entity_id, walk_goal.cell)) {
        const char* action = !e ?
            (walking ? "GameModule.PyramidChestContinue" : "GameModule.PyramidChestContinueDirections") :
            (walking ? "GameModule.PyramidChestWalk" : "GameModule.PyramidChestDirections");
        if (actions::defined(action)) {
            readout::cancel();
            actions::run(action);
            return;
        }
    }
    // The center ends the static path. Let the live floor guide own the
    // selected chest's next step, including when Autowalk is enabled.
    if (!automatic && e && e->kind == Kind::TreasureChest && game::is(game::Id::FF5) &&
        current_map_id() == exdeath_floor::map && walk_goal.map_id == exdeath_floor::map &&
        exdeath_floor::is_chest(walk_goal.entity_id, walk_goal.cell)) {
        if (!e->is_opened()) {
            readout::cancel();
            if (actions::run(walking ? "GameModule.PuzzleGuide" : "GameModule.ExdeathChestDirections")) return;
        }
    }
    if (walking) {
        readout::cancel();
        ffpr::fieldnav::autowalk::request(walk_goal, kind, name);
    } else {
        walk_goal.moving_flight_directions = true;
        walk_goal.spoken_leg_limit = readout::leg_limit();
        const auto token = readout::begin([walk_goal, kind, name] {
            request_continued_readout(walk_goal, kind, name);
        });
        baked_nav::request_route(walk_goal, kind, name, [e, walk_goal, category_generation = g_category_generation, requested_at, token, automatic](PathInfo p) {
            if(!readout::current(token)||category_generation!=g_category_generation||!ensure_field_context())return;
            const auto selected=scanner::current_entity();
            if(e) {if(selected!=e||!e->is_alive())return;}
            else if(selected) {
                // A restored row may appear while the worker runs. Accept only
                // the same destination; a new manual selection owns its output.
                baked_route::Cell cell{selected->cell_layer,selected->cell_x,selected->cell_y};
                const int map=selected->remote()?selected->remote_map_id:current_map_id();
                if(!selected->remote()&&!baked_nav::cell_at(field::map_handle(),selected->position(),cell))return;
                const bool same_chest=game::is(game::Id::FF5)&&selected->kind==Kind::TreasureChest&&
                    walk_goal.object_type==static_cast<int>(baked::ObjType::TreasureBox)&&
                    ((ronka_routes::other_copy(walk_goal.map_id)==map&&ronka_routes::chest_flag(map,selected->entity_id)&&
                      selected->entity_id==walk_goal.entity_id) ||
                     forest_routes::same_chest(walk_goal.map_id,walk_goal.entity_id,map,selected->entity_id)) &&
                    cell.x==walk_goal.cell.x&&cell.y==walk_goal.cell.y;
                if(!same_chest&&(map!=walk_goal.map_id||!(cell==walk_goal.cell)||selected->entity_id!=walk_goal.entity_id||
                   (!walk_goal.raw_name.empty()&&selected->audio_hint!=walk_goal.raw_name)))return;
            }
            auto message = p.success && !p.description.empty() ? p.description : (!p.reason.empty() ? p.reason : T(L"No path"));
            if (!p.success && p.reason == T(L"Story gated") && selected && !selected->remote()) {
                FilterContext current;
                if (current.field_player) {
                    const auto bearing = straight_line_bearing(walk_goal.map_id, current.player_position, selected->position());
                    if (!bearing.empty()) message += L". " + bearing;
                }
            }
            const speech::Timing timing{speech::Feature::Directions, requested_at, requested_at};
            if (!p.warning.empty() && ui::prefs::mod_warnings_enabled()) ffpr::say_sequence({p.warning, message}, !automatic, timing);
            else ffpr::say(message, !automatic, timing);
            readout::follow(p, token, [selected, category_generation] {
                if (category_generation == g_category_generation && scanner::current_entity() == selected && ensure_field_context())
                    announce_ready_entity(false, frame::now(), true);
            });
        });
    }
}

/// Resolve the current grouped representative before directions/autowalk capture.
void announce_current_entity(bool walking = false)
{
    const double requested_at=frame::now();
    if (!ensure_field_context()) return;
    baked_nav::cancel_browse_route();
    if (g_current_category == Category::Storyline) { route_to_storyline(walking, requested_at); return; }
    refresh_entities_if_needed();
    scanner::when_filter_ready([walking,requested_at,generation=g_category_generation] {
        if (generation==g_category_generation && ensure_field_context()) announce_ready_entity(walking,requested_at);
    }, true);
}

/// Shared keyboard/controller policy; autowalk speech remains its independent setting.
void navigate_to_entity()
{
    if (!ensure_field_context()) return;
    baked_nav::cancel_browse_route();
    if (ffpr::fieldnav::autowalk::stop_requested()) { retire_storyline_route(); return; }
    const double requested_at=frame::now();
    if (g_current_category == Category::Storyline) {
        route_to_storyline(ui::prefs::autowalk_enabled(), requested_at);
        return;
    }
    refresh_entities_if_needed();
    scanner::when_filter_ready([requested_at,generation=g_category_generation] {
        if (generation!=g_category_generation || !ensure_field_context()) return;
        mark_entity();
        const bool walking = ui::prefs::autowalk_enabled();
        if (game::is(game::Id::FF6) && ffpr::ff6::floating_continent::region(current_map_id())) {
            const auto target = scanner::current_entity();
            if (target && target->kind==Kind::TreasureChest && !target->is_opened() &&
                ffpr::ff6::floating_continent::chest_actor(
                    target->remote()?target->remote_map_id:current_map_id(),target->entity_id)) {
                announce_ready_entity(walking,requested_at);
                return;
            }
        }
        // The cave owns bridge directions and its optional directional pings.
        // Ordinary beacon-only navigation can't arm the timed route.
        if(game::is(game::Id::FF6)&&ffpr::ff6::sealed_gate::cave_room(current_map_id())) {
            const auto target=scanner::current_entity();
            const bool bridge_stair=target&&!target->remote()&&target->kind==Kind::MapExit&&
                current_map_id()==ffpr::ff6::sealed_gate::bridge_room&&(target->entity_id==2||target->entity_id==3);
            if(bridge_stair||(target?target->kind==Kind::TreasureChest:g_current_category==Category::Chests)) {
                announce_ready_entity(walking,requested_at);
                return;
            }
        }
        if (ui::prefs::audio_beacons_enabled()) {
            if (walking || ui::prefs::beacon_with_directions_enabled())
                ffpr::fieldnav::audio_loops::restart_beacon();
            else { actions::run("Mod.RestartEntityBeacon"); return; }
        }
        announce_ready_entity(walking,requested_at);
    }, true);
}

void present_continued_readout(PathInfo path, const baked_nav::MapGoal& goal, TargetKind kind,
                               const std::wstring& name, uint64_t generation, uint64_t token)
{
    if (!readout::current(token) || generation != g_category_generation || !ensure_field_context()) return;
    auto message = path.success && !path.description.empty() ? path.description :
        (!path.reason.empty() ? path.reason : T(L"No path"));
    if (!path.warning.empty() && ui::prefs::mod_warnings_enabled()) ffpr::say_sequence({path.warning, message}, false);
    else ffpr::say(message, false);
    const auto refresh = [goal, kind, name] { request_continued_readout(goal, kind, name); };
    readout::follow(path, token, [refresh, generation] {
        if (generation == g_category_generation) refresh();
    }, refresh);
}

void request_continued_readout(const baked_nav::MapGoal& goal, TargetKind kind, const std::wstring& name)
{
    if (!ensure_field_context()) return;
    if (game::is(game::Id::FF5) && current_map_id() == pyramid_routes::timed_floor &&
        pyramid_routes::timed_passage_chest(goal.map_id, goal.entity_id, goal.cell) &&
        actions::defined("GameModule.PyramidChestContinueDirections")) {
        actions::run("GameModule.PyramidChestContinueDirections");
        return;
    }
    const auto token = readout::begin([goal, kind, name] { request_continued_readout(goal, kind, name); });
    auto next_goal = goal;
    next_goal.spoken_leg_limit = readout::leg_limit();
    baked_nav::request_route(std::move(next_goal), kind, name,
        [goal, kind, name, generation = g_category_generation, token](PathInfo next) {
            present_continued_readout(std::move(next), goal, kind, name, generation, token);
        });
}

void announce_entity_only(speech::Timing timing = {})
{
    if (!ensure_field_context()) return;
    if (g_current_category == Category::Storyline) { announce_storyline(storyline_view(), timing); return; }
    refresh_entities_if_needed();

    if (!scanner::current_entity()) {
        std::wstring cat = category_name(scanner::category());
        if (scanner::count() == 0) ffpr::say(TF(L"No {0} found", {cat}), true, timing);
        else ffpr::say(T(L"No entity selected"), true, timing);
        return;
    }
    mark_entity();
    format_current_entity([timing](std::wstring announcement) {
        if (!announcement.empty()) ffpr::say(announcement, true, timing);
    });
}

void cycle(bool next)
{
    const double requested_at = frame::now();
    if (!ensure_field_context()) return;
    if (game::is(game::Id::FF5) && current_map_id() == pyramid_routes::timed_floor)
        actions::run("GameModule.PyramidChestSelectionChanged");
    const bool guided_destination=guided_selection_active();
    if(!guided_destination)readout::cancel();
    baked_nav::cancel_browse_route();
    if (!guided_destination&&!ffpr::fieldnav::autowalk::active()) baked_nav::cancel_requests();
    if (g_current_category == Category::Storyline) {
        retire_storyline_route();
        ffpr::fieldnav::autowalk::cancel(true);
        ++g_category_generation;
        baked_nav::clear_pending();
        announce_storyline(storyline_view(next ? 1 : -1));
        return;
    }
    refresh_entities_if_needed();
    const auto generation = g_category_generation;
    scanner::when_filter_ready([next, generation, requested_at] {
        if (generation != g_category_generation) return;
        if (!ensure_field_context()) return;
        const auto previous = scanner::current_entity();
        if (next) scanner::next_entity(); else scanner::previous_entity();
        // A one-row list wraps back to the same entity. Preserve the walk
        // and its transition history when that command only reviews it.
        const bool selection_changed=scanner::current_entity()!=previous;
        if (selection_changed) {
            readout::cancel();
            ffpr::fieldnav::autowalk::cancel(true);
            actions::run("FF6.StoryGuide.SelectionChanged");
        }
        if ((selection_changed||!guided_selection_active())&&!ffpr::fieldnav::autowalk::active())
            baked_nav::clear_pending();
        const speech::Timing timing{speech::Feature::EntityBrowse, requested_at, scanner::captured_at()};
        if (scanner::no_reachable_entities()) { ffpr::say(T(L"No reachable entities"), true, timing); return; }
        mark_entity(); announce_entity_only(timing);
    });
}

// =========================================================================================
// CategoryManager
// =========================================================================================
Category adjacent_category(Category from, bool next)
{
    // The public category IDs also belong to the scanner and beacon. Keep
    // those IDs stable and order the stops here for both input directions.
    constexpr std::array<Category, kCategoryCount> order{
        Category::All, Category::Chests, Category::NPCs, Category::MapExits, Category::UniqueLocations,
        Category::Events, Category::Vehicles, Category::SavePoints, Category::Objects, Category::Storyline};
    const int step = next ? 1 : -1;
    int index = static_cast<int>(std::find(order.begin(), order.end(), from) - order.begin());
    Category candidate;
    do {
        index = (index + step + kCategoryCount) % kCategoryCount;
        candidate = order[index];
    } while ((candidate == Category::SavePoints && !game::in(game::kFF4|game::kFF5|game::kFF6)) ||
             (candidate == Category::Storyline && !game::in(game::kFF1|game::kFF2|game::kFF3|game::kFF4|game::kFF5|game::kFF6)) ||
             (candidate == Category::UniqueLocations && !world_landmarks::present(game::current(), current_map_id())));
    return candidate;
}

void announce_category_change(double requested_at)
{
    retire_storyline_route();
    actions::run("FF6.StoryGuide.SelectionChanged");
    if (game::is(game::Id::FF5) && current_map_id() == pyramid_routes::timed_floor)
        actions::run("GameModule.PyramidChestSelectionChanged");
    readout::cancel();
    const auto generation = ++g_category_generation;
    baked_nav::cancel_browse_route();
    if (!ffpr::fieldnav::autowalk::active()) baked_nav::cancel_requests();
    std::wstring category_text = TF(L"Category: {0}", {category_name(g_current_category)});
    baked_nav::clear_pending();   // the selection moves to the category's first entity
    if (g_current_category == Category::Storyline) {
        g_storyline_selection = {};
        clear_target();
        announce_storyline(storyline_view(), {speech::Feature::EntityCategory, requested_at, requested_at},
                           std::move(category_text));
        return;
    }

    // Refresh so the new category's nearest entity is the current selection.
    refresh_entities_if_needed();
    const Category requested = g_current_category;
    scanner::when_filter_ready([requested, generation, requested_at, category_text = std::move(category_text)] {
    if (generation != g_category_generation || requested != g_current_category || !ensure_field_context()) return;

    // Obey the pathfinding filter: select the nearest reachable entity. None reachable (or an
    // empty category): the category name only ("No reachable entities" is for cycling).
    if (!scanner::select_first_reachable()) {
        ffpr::say(category_text, true, {speech::Feature::EntityCategory, requested_at, scanner::captured_at()});
        return;
    }
    // The category and its first entity, which becomes the navigation target.
    mark_entity();
    const speech::Timing timing{speech::Feature::EntityCategory, requested_at, scanner::captured_at()};
    format_current_entity([category_text, timing](std::wstring description) {
        if (description.empty()) ffpr::say(category_text, true, timing);
        else ffpr::say_sequence({category_text, description}, true, timing);
    });
    });
}

void category_next()
{
    const double requested_at = frame::now();
    if (!ensure_field_context()) return;
    g_current_category = adjacent_category(g_current_category,true);
    scanner::set_category(g_current_category);
    announce_category_change(requested_at);
}

void category_previous()
{
    const double requested_at = frame::now();
    if (!ensure_field_context()) return;
    g_current_category = adjacent_category(g_current_category,false);
    scanner::set_category(g_current_category);
    announce_category_change(requested_at);
}

void category_reset_to_all()
{
    const double requested_at = frame::now();
    if (!ensure_field_context()) return;
    if (g_current_category == Category::All) {
        ++g_category_generation;
        readout::cancel();
        speak(T(L"Already in All category"));
        return;
    }
    g_current_category = Category::All;
    scanner::set_category(g_current_category);
    announce_category_change(requested_at);
}

// =========================================================================================
// FFI_ScreenReaderMod
// =========================================================================================
void force_entity_rescan()
{
    if (!ensure_field_context()) return;
    scanner::force_rescan();
    speak(T(L"Entity scan complete"));
}

void announce_current_map()
{
    if (queries::is("GameStatePatches.IsInputTransitionBlocked")) return;
    std::wstring name = hooks::guarded_r("Mod.AnnounceCurrentMap", std::wstring(), [] { return current_map_name(); });
    speak(name.empty() ? T(L"Unknown location") : name);
}

// --- OnSceneLoaded -----------------------------------------------------------------------
std::wstring g_scene_name;
std::wstring g_previous_scene_name;

ref::Class kSceneManager{"UnityEngine.SceneManagement", "SceneManager"};
ref::Method mInternalSceneLoaded{kSceneManager, "Internal_SceneLoaded", 2};
ref::Class kScene{"UnityEngine.SceneManagement", "Scene"};
ref::Method mSceneGetNameInternal{kScene, "GetNameInternal", 1};

// static void Internal_SceneLoaded(Scene scene, LoadSceneMode mode): Scene is { int m_Handle }.
using SceneLoaded_t = void (*)(int32_t scene, int32_t mode, const void* mi);
SceneLoaded_t o_SceneLoaded = nullptr;

void d_SceneLoaded(int32_t scene, int32_t mode, const void* mi)
{
    o_SceneLoaded(scene, mode, mi);   // the game's sceneLoaded handlers first
    hooks::guarded("Field.OnSceneLoaded", [&] {
        std::wstring name = ref::str(ref::call_static<void*>(mSceneGetNameInternal, scene));
        LOGF("[ComponentCache] Scene loaded: %ls", name.c_str());
        g_previous_scene_name = g_scene_name;
        g_scene_name = name;

        // Additive UI loading does not destroy the live field. Preserve valid
        // entries instead of forcing scene-wide lookups during every UI preload.
        // Every cache read still rejects destroyed Unity objects.
        // Lifecycle producers may register the incoming object before this native
        // scene event. Keep validated entries; get() retires destroyed objects and
        // new Init/StateInit observations replace them. Title ends the field session.
        if (name == L"Title") {
            cache::clear(r::kFieldMap);
            cache::clear(r::kFieldPlayerController);
        }

        // Everything else of FF1's OnSceneLoaded runs in the areas that own it, from this
        // event (fieldnav: audio stop and location tracker reset).
        events::fire(events::Kind::SceneLoaded);
    });
}

int install()
{
    actions::define("EntityScanner.MainMenuOpening", [] {
        // Stationary world1 views are reusable only until an actual native
        // menu entry. Spell use may change entry conditions at the same pose.
        if (!game::is(game::Id::FF3) || current_map_id() != 1) return;
        baked_nav::invalidate();
        scanner::invalidate_map();
    });
    actions::define("Mod.CycleNext", [] { cycle(true); });
    actions::define("Mod.CyclePrevious", [] { cycle(false); });
    actions::define("Mod.AnnounceCurrentEntity", [] { announce_current_entity(); });
    actions::define("Mod.NavigateToEntity", [] { navigate_to_entity(); });
    actions::define("Mod.AnnounceEntityOnly", [] { announce_entity_only(); });
    actions::define("Mod.ForceEntityRescan", [] { force_entity_rescan(); });
    actions::define("Mod.CycleNextCategory", [] { category_next(); });
    actions::define("Mod.CyclePreviousCategory", [] { category_previous(); });
    actions::define("Mod.ResetToAllCategory", [] { category_reset_to_all(); });
    actions::define("Mod.AnnounceCurrentMap", [] { announce_current_map(); });
    actions::define("Storyline.FieldReturned", [] { review_storyline_on_field_return(); });

    // The toggles store the setting; the scanner reads the filter settings live, so the
    // reactions only re-apply the list as FF1's setters did.
    actions::define("Settings.Changed.PathfindingFilter", [] { scanner::invalidate_map(); scanner::scan_entities(); });
    actions::define("Settings.Changed.SpoilTreasureChestContents", [] { scanner::invalidate_map(); scanner::scan_entities(); });
    actions::define("Settings.Changed.MapExitFilter", [] { scanner::reapply_filter(); });
    actions::define("Settings.Changed.EventGroupFilter", [] { scanner::reapply_filter(); });
    actions::define("Settings.Changed.StoryGateFilter", [] { scanner::reapply_filter(); });
    actions::define("Settings.Changed.StorylineSpoilers", [] {
        if (game::is(game::Id::FF5) && current_map_id() >= 167 && current_map_id() <= 176) scanner::reapply_filter();
        if (game::is(game::Id::FF6) && current_map_id() >= 190 && current_map_id() <= 193) {
            scanner::invalidate_map();
            scanner::scan_entities();
        }
    });
    actions::define("Settings.Changed.EntranceSuffixes", [] { scanner::reapply_filter(); });
    actions::define("Settings.Changed.ToLayerFilter", [] { scanner::set_filter_to_layer(true); });

    // A route that goes on past a transition (user, 2026-10-11): 0.8 s after "Entering X", the
    // next leg to the remembered destination from where the player arrived.
    events::on(events::Kind::MapChanged, [] {
        if (guided_selection_active() || ffpr::fieldnav::autowalk::active() || readout::battle_refresh_pending() ||
            readout::guide_transition_pending()) return;
        const auto generation = g_category_generation;
        frame::every_frame([generation] {
            if (generation != g_category_generation) return false;
            if (queries::is("GameStatePatches.IsInputTransitionBlocked") ||
                !queries::is("GameStatePatches.IsFieldNavigationReady") ||
                queries::is("BattleStateHelper.IsInBattle")) return true;
            if (!ensure_field_context()) return false;
            if (g_current_category == Category::UniqueLocations && !world_landmarks::present(game::current(), current_map_id())) {
                g_current_category = Category::All;
                scanner::set_category(g_current_category);
                baked_nav::clear_pending();
            }
            hooks::guarded("BakedNav.ContinuePending", [generation] {
                if (!ui::prefs::auto_route_readout()) { baked_nav::continue_pending(); return; }
                baked_nav::MapGoal goal;
                TargetKind kind;
                std::wstring name;
                if (!baked_nav::pending_goal(goal, kind, name)) return;
                if (game::is(game::Id::FF5) && current_map_id() == pyramid_routes::timed_floor &&
                    pyramid_routes::sliding_chest(goal.map_id, goal.entity_id, goal.cell)) {
                    request_continued_readout(goal, kind, name);
                    return;
                }
                const auto token = readout::begin({});
                baked_nav::continue_pending([goal, kind, name, token, generation](PathInfo path) {
                    present_continued_readout(std::move(path), goal, kind, name, generation, token);
                });
            });
            return false;
        }, "BakedNav.ContinuePending", INT_MAX);
    });
    events::on(events::Kind::BattleEntering, [] {
        ++g_category_generation;
        scanner::interrupt_navigation_work();
        baked_nav::interrupt_requests();
    });
    events::on(events::Kind::PartyChanging, [] {
        ++g_category_generation;
        scanner::interrupt_navigation_work();
        baked_nav::interrupt_requests();
    });
    events::on(events::Kind::BattleStart, [] {
        ++g_category_generation;
        scanner::cancel_navigation_work();
        frame::cancel_label("BakedNav.ContinuePending");
        baked_nav::invalidate();
    });
    events::on(events::Kind::BattleEnd, [] {
        scanner::refresh_state();
        review_storyline_on_field_return();
    });
    events::on(events::Kind::MapChanging, [] {
        ++g_category_generation;
        scanner::cancel_navigation_work();
        frame::cancel_label("BakedNav.ContinuePending");
        baked_nav::invalidate();
    });
    events::on(events::Kind::SceneLoaded, [] {
        if (scene_name() == L"Title") {
            readout::cancel();
            g_storyline_selection = {};
            g_storyline_branch = {};
            g_storyline_save_slot.reset();
            g_storyline_route.reset();
            scanner::clear_selection();
            scanner::invalidate_map(); baked_nav::clear_pending(true); baked_nav::invalidate();
        }
    });

    int n = hooks::attach(mInternalSceneLoaded, &d_SceneLoaded, &o_SceneLoaded) ? 1 : 0;
    if (!n) LOGF("[Field] SceneManager.Internal_SceneLoaded not hooked: no scene-loaded event");
    return n;
}
core::Install s_install{"Field.EntityNavigation", &install, 100};

} // namespace

// --- scene_events.h --------------------------------------------------------------------------
const std::wstring& scene_name() { return g_scene_name; }
const std::wstring& previous_scene_name() { return g_previous_scene_name; }

// --- field_api.h selection -------------------------------------------------------------------

/// FFI_ScreenReaderMod.GetSelectedEntity: EntityScanner.CurrentEntity.
Target selected()
{
    Target t;
    hooks::guarded("Field.Selected", [&] {
        EntityPtr e = scanner::current_entity();
        if (!e || e->hovercraft_is_carried()) return; // carried cargo is a list row, not a navigation target
        t.valid = true;
        t.position = e->position();
        t.name = e->display_name();
        t.identity = e->game ? e->game : static_cast<const void*>(e.get());
        t.native_identity = e->game != nullptr;
        t.category = static_cast<int>(e->category());
        t.remote_map_id = e->remote_map_id;
        t.cell_layer = e->cell_layer;
        t.cell_x = e->cell_x;
        t.cell_y = e->cell_y;
        t.entity_id = e->entity_id;
        t.transportation_id=e->kind==Kind::Vehicle?e->transportation_id:0;
        t.npc = e->kind == Kind::NPC;
    });
    return t;
}

/// Event-bound, asynchronous scan after native field readiness.
void request_rescan()
{
    // A script may finish before an older route worker returns. Retire its
    // captured gates/actions even when the player and map have not moved.
    baked_nav::invalidate();
    scanner::refresh_state();
    if(actions::defined("PuzzleGuide.FieldReturned"))actions::run("PuzzleGuide.FieldReturned");
    if(actions::defined("GameModule.FieldStateChanged"))actions::run("GameModule.FieldStateChanged");
}

} // namespace field
