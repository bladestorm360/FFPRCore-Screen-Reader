// Ordinary native input only: no transform writes, MoveTo calls or script execution.
#include "autowalk.h"
#include "autowalk_diagnostics.h"
#include "autowalk_route.h"
#include "autowalk_transition.h"
#include "native_steering.h"
#include "../core.h"
#include "../frame.h"
#include "../hooks.h"
#include "../il2cpp.h"
#include "../input/input.h"
#include "../input/bindings.h"
#include "../json.h"
#include "../modtext.h"
#include "../say.h"
#include "../field/baked_map.h"
#include "../field/ff6_factory.h"
#include "../field/ff5_submarine_pair.h"
#include "../field/ff5_boko_lap.h"
#include "../field/ff6_phantom_train.h"
#include "../field/object_cache.h"
#include "../field/pyramid_routes.h"
#include "../field/scene_events.h"
#include "../ui/preferences.h"
#include "../log.h"
#include <cmath>

namespace ffpr::fieldnav::autowalk {
static void stop_walk(bool announce, bool keep_pending,
                      std::source_location source = std::source_location::current());

#include "autowalk_diagnostics.inl"

namespace {
ref::Class kInputDevice{"", "InputDevice"};
ref::Method mInputAxis{kInputDevice, "get_InputAxis", 0};
ref::Class kController{"Last.Map", "FieldPlayerController"};
ref::Class kKeyController{"Last.Map", "FieldPlayerKeyController"};
ref::Class kAirshipController{"Last.Map", "FieldPlayerKeyAirshipController"};
ref::Method mAirshipUpdate{kAirshipController, "LateUpdateObserveInput", 0};
ref::Method mAirshipKey{kAirshipController, "OnKey", 1}, mAirshipKeyUp{kAirshipController, "OnKeyUp", 1};
ref::Method mAirshipAxis{kAirshipController, "OnTouchPadCallback", 1};
ref::Field fShiftUp{kAirshipController, "isDownShiftUp"}, fShiftDown{kAirshipController, "isDownShiftDown"};
ref::Class kFieldMap{"", "FieldMap"};
ref::Field fFieldController{kFieldMap, "fieldController"};
ref::Class kFieldController{"Last.Map", "FieldController"};
ref::Method mRotation{kFieldController, "GetZAxisRotateBirdCamera", 0};
ref::Field fInputEnable{kController, "<InputEnable>k__BackingField"};
ref::Field fPlayer{kController, "fieldPlayer"};
ref::Class kTouch{"Last.Map","FieldPlayerTouchBaseController"};
ref::Class kChoice{"Last.Map","FieldPlayerKeyTwoStepController"};
using AirshipUpdate = void (*)(void*, const void*);
struct Profile {
    ref::Class& cls;
    ref::Method update, axis;
    ref::Field acceleration;
    ref::Field* translation=nullptr;
    ref::Field* left_scale=nullptr;
    ref::Field* right_scale=nullptr;
    AirshipUpdate original=nullptr;
    bool hooked=false, touch_airship=false, key_bird=false;
    Profile(ref::Class& type,bool air=false,bool key=false):
        cls(type), update(cls,"LateUpdateObserveInput",0),axis(cls,"OnTouchPadCallback",1),
        acceleration(cls,"rotateAccelerator"),touch_airship(air),key_bird(key) {}
};
ref::Class kTouchAirship{"Last.Map","FieldPlayerTouchAirshipController"};
ref::Class kKeyBird{"Last.Map","FieldPlayerKeyGroundBirdController",game::kFF3|game::kFF5|game::kFF6};
ref::Class kTouchBird{"Last.Map","FieldPlayerTouchGroundBirdController",game::kFF3|game::kFF5|game::kFF6};
ref::Field fTranslation{kTouchAirship,"isTranslationMode"};
ref::Field fLeftScale{kKeyBird,"leftFastRotateScale"},fRightScale{kKeyBird,"rightFastRotateScale"};
Profile g_touch_airship{kTouchAirship,true};
Profile g_key_bird{kKeyBird,false,true};
Profile g_touch_bird{kTouchBird};
bool g_airship_hooked=false;
Profile* profile(void* c) {
    for(auto* p:{&g_touch_airship,&g_key_bird,&g_touch_bird})if(p->cls.is(c))return p;
    return nullptr;
}
ref::Class kEntity{"Last.Entity.Field", "FieldEntity"};
ref::Method mIsMoving{kEntity, "get_IsMoving", 0};
ref::Class kTimedPlayer{"Last.Entity.Field", "FieldPlayer", game::kFF5|game::kFF6};
ref::Method mTimedTileDuration{kTimedPlayer, "GetMoveSpeed", 0};
ref::Class kInteractionObserver{"Last.Map", "InteractiveTargetObserver"};
ref::Method mSearchInteractions{kInteractionObserver, "SearchInteractiveArea", 0};
ref::Class kEventProcedure{"Last.Map", "EventProcedure"};
ref::Method mOpenTrigger{kEventProcedure, "EventOpenTrigger", 3};
ref::Method mRunScript{kEventProcedure, "EventRunScript", 2};
using AxisFn = unity::Vec2 (*)(void*, const void*);
AxisFn o_InputAxis = nullptr;
using SearchInteractions = void (*)(void*, const void*);
SearchInteractions o_search_interactions = nullptr;
void (*g_guide_interaction_observer)(void*) = nullptr;
int g_observed_guide_entity = -1;
GuideContactPosition g_locate_guide_contact = nullptr;
std::optional<Cell> g_live_guide_contact;
std::optional<uint64_t> g_guide_contact_frame, g_guide_turn_frame;
constexpr double kMovingContactRetrySeconds = .12;
struct ContactTurn { Cell stance; int direction; double until; };
std::optional<ContactTurn> g_contact_turn;
bool g_interact_hooked = false;
bool g_hooked = false, g_active = false, g_has_goal = false;
bool g_planning = false;
bool g_keep_destination = true;
// Native input only marks a blocked edge. The existing owner update requests
// one fresh snapshot at a time; the Navigation worker does every detour search.
// Temporary waits retry silently. Their instructions belong to manual routing.
bool g_replan_needed=false;
double g_retry_at=0, g_retry_until=0;
struct FactoryDisplacement {
    int map;
    Cell at;
    bool fresh_plan = true;
};
std::optional<FactoryDisplacement> g_factory_displacement;
uint64_t g_walk_generation=0;
enum class BattlePause { None, Fighting, Returning };
BattlePause g_battle_pause = BattlePause::None;
bool g_exit_approach = false;
bool g_verify_interaction = false;
Transition g_transition;
int g_map = 0, g_next_map = 0, g_width = 0, g_height = 0;
Route* g_route = nullptr;
field::baked_nav::MapGoal* g_goal = nullptr;
std::wstring g_storyline_arrival_instruction;
bool (*g_storyline_arrival)() = nullptr;
field::TargetKind g_kind = field::TargetKind::Spot;
std::wstring* g_name = nullptr;
double g_progress_at = 0;
double g_turn_started=0;
float g_turn_angle=0;
bool g_turning=false;
Cell g_last_cell;
bool g_have_cell = false;
constexpr int kRiftDesertMap = 525;
const field::baked::Grids* g_rift_sand = nullptr;
struct RiftSandHandoff {
    Cell approach;
    double deadline;
};
std::optional<RiftSandHandoff> g_rift_slide;
VehicleAction g_vehicle_action = VehicleAction::None;
int g_vehicle_id = 0, g_vehicle_source_id = 0, g_key_action = -1;
uint64_t g_key_frame = 0;
bool g_key_offered = false;
Cell g_vehicle_action_cell;
double g_vehicle_deadline = 0;
constexpr double kVehicleHandoffSeconds = 10.0;
double g_boundary_deadline = 0;
Cell g_boundary_target;
VehicleAction g_boundary_action = VehicleAction::None;
int g_boundary_vehicle = 0;
const void* g_entity_identity = nullptr; // identity only, never dereferenced
void* g_flight_axis_owner = nullptr; // release only through this controller's native input callback
int g_entity_map = 0;
struct InteractionArrival {
    field::route_progress::InteractionTarget target;
    Cell standing_cell;
    int direction;
    const void* identity; // compared only while the same field is ready
    const void* observed_by = nullptr;
    double deadline;
    Result result;
    std::wstring instruction;
    std::wstring_view field_action_script;
};
std::optional<InteractionArrival> g_interaction;
std::optional<Cell> g_interaction_approach; // owned endpoint of the last verified walk edge
bool g_native_door = false;
std::optional<uint64_t> g_door_script_frame;
struct FieldActionWait {
    double deadline = 0;
    bool started = false;
    bool returned = false;
    std::wstring instruction;
    std::wstring_view script;
    bool script_accepted = false;
    bool manual = false;
};
std::optional<FieldActionWait> g_field_action_wait;
// FFV can queue a shelf action before the Event state owns the controller.
// Controller input remains free during the handoff. No route work starts
// until the exact script and the native return have both been observed.
constexpr double kShelfStartSeconds = 3.;
struct StepContact { std::wstring_view script; double deadline; };
std::optional<StepContact> g_step_contact;
struct TimedStep {
    std::function<std::optional<bool>(double)> window;
    std::function<void()> sent;
    double deadline;
    std::optional<uint64_t> offered_frame;
};
std::optional<TimedStep> g_timed_step;
struct CrossingWindow {
    double deadline;
    int steps;
    double interaction_margin;
    bool unadmitted = true;
};
std::optional<CrossingWindow> g_crossing_window;
struct ConfirmedPrerequisite {
    field::route_progress::InteractionTarget target;
    int direction;
};
std::optional<ConfirmedPrerequisite> g_last_prerequisite;

struct DoorScope {
    bool previous;
    explicit DoorScope(bool opening) : previous(std::exchange(g_native_door, opening)) {}
    ~DoorScope() { g_native_door = previous; }
};

bool walking_to_goal()
{
    return g_active && g_has_goal && !g_interaction && !g_field_action_wait && !g_transition.waiting() &&
        g_vehicle_action == VehicleAction::None;
}

bool step_contact_pending()
{
    return g_step_contact && frame::now() < g_step_contact->deadline;
}

void wait_for_step_contact(std::wstring_view script, std::wstring instruction = {})
{
    g_field_action_wait = FieldActionWait{frame::now() + kShelfStartSeconds, false, false,
        std::move(instruction), script};
    g_step_contact.reset();
}

using OpenTrigger = void (*)(void*, int32_t, void*, int32_t, const void*);
OpenTrigger o_open_trigger = nullptr;
void d_open_trigger(void* self, int32_t link, void* trigger, int32_t sound, const void* mi)
{
    if (!frame::on_main_thread()) { o_open_trigger(self, link, trigger, sound, mi); return; }
    const DoorScope source{walking_to_goal() && trigger};
    o_open_trigger(self, link, trigger, sound, mi);
}

bool is_walk_open_script(std::wstring_view name)
{
    const auto* map = field::baked::submap_by_map_id(g_map);
    if (!map) return false;
    const auto* record = data::game_json("mapstate").get(field::baked::name_of(*map));
    const auto* rows = record ? record->get(L"walk_open") : nullptr;
    if (!rows || rows->arr.size() > 16) return false;
    for (const auto& row : rows->arr) {
        const auto* asset = row.get(L"asset");
        if (asset && asset->is_string() && asset->s == name) return true;
    }
    return false;
}

using RunScript = bool (*)(void*, void*, void*, const void*);
RunScript o_run_script = nullptr;
bool d_run_script(void* self, void* name, void* callbacks, const void* mi)
{
    std::wstring_view expected;
    if (name && frame::on_main_thread()) {
        if (g_field_action_wait && !g_field_action_wait->returned) expected = g_field_action_wait->script;
        else if (step_contact_pending()) expected = g_step_contact->script;
    }
    const bool shelf = !expected.empty() && hooks::guarded_r("Autowalk.ShelfScript", false, [&] {
        return il2cpp::read_field<int32_t>(name, static_cast<int32_t>(il2cpp::kStringLengthOff)) ==
            static_cast<int>(expected.size()) && ref::str(name) == expected;
    });
    const bool step_starts = shelf && !g_field_action_wait;
    if (step_starts) wait_for_step_contact(expected);
    const auto generation = shelf ? g_walk_generation : 0;
    const bool accepted = o_run_script(self, name, callbacks, mi);
    if (shelf && generation == g_walk_generation && g_field_action_wait && g_field_action_wait->script == expected) {
        if (accepted) g_field_action_wait->script_accepted = true;
        else if (step_starts && !g_field_action_wait->started) g_field_action_wait.reset();
    }
    const bool walk_open = accepted && name && frame::on_main_thread() && walking_to_goal() &&
        hooks::guarded_r("Autowalk.DoorScript", false, [&] {
            const auto length = il2cpp::read_field<int32_t>(name, static_cast<int32_t>(il2cpp::kStringLengthOff));
            return length > 0 && length <= 48 && is_walk_open_script(ref::str(name));
        });
    // The script action calls this through IEventAccessor, then immediately
    // requests Gimmick/Event. FFIV inlines the action into its coroutine.
    // Keep only a one-frame receipt for that native state request.
    if (walk_open) g_door_script_frame = frame::count();
    return accepted;
}

bool safe_context()
{
    return input::game_window_focused() && !input::suppress_game_input() && !menu_state::any_active()
        && !queries::is("BattleStateHelper.IsInBattle") && !queries::is("MessageWindowPatches.IsInDialogue")
        && !queries::is("PuzzleGameState.IsActive");
}

bool context_ok()
{
    return safe_context() && input::field_active() && queries::is("GameStatePatches.IsFieldNavigationReady")
        && !queries::is("MapTransitionPatches.IsScreenFading");
}

bool controller_supported(void* pc)
{
    const auto p=profile(pc);
    return p?p->hooked : kAirshipController.is(pc)?g_airship_hooked : kKeyController.is(pc)||kTouch.is(pc);
}
bool controller_ok(void* player)
{
    void* pc = field::player_controller();
    return player && pc && unity::active_in_hierarchy(pc) && controller_supported(pc)
        && ref::rd<void*>(pc, fPlayer) == player && ref::rd<bool>(pc, fInputEnable);
}

bool landed_player_ready()
{
    if (!context_ok()) return false;
    auto* player = field::player();
    return controller_ok(player) && !ref::call<bool>(mIsMoving, player);
}

void clear_vehicle_handoff()
{
    g_vehicle_action = VehicleAction::None;
    g_key_action = -1;
    g_key_offered = false;
}

void fail_vehicle_handoff()
{
    cancel();
    ffpr::say(T(L"Autowalk stopped. The vehicle action did not complete."));
}

bool player_cell(void* map, void* pl, Cell& cell)
{
    if (field::baked_nav::player_cell(map, pl, cell)) return true;
    // During native vehicle handoff the layer can be temporarily unavailable. Use
    // the current baked dimensions and last verified layer; walk_edge still requires a bake.
    if (g_width <= 0 || g_height <= 0) return false;
    const auto pos = unity::local_position(unity::transform(pl));
    cell.x = static_cast<int>(std::floor(g_width * .5f + pos.x / 16.f));
    cell.y = static_cast<int>(std::floor(g_height * .5f - pos.y / 16.f));
    cell.layer = g_last_cell.layer;
    return true;
}

bool rift_sand_at(const Cell& cell)
{
    return g_rift_sand && (field::baked::current_bits(*g_rift_sand,cell.layer,cell.x,cell.y) & 15);
}

bool following_moving_contact()
{
    return g_locate_guide_contact && !g_keep_destination && g_has_goal &&
        g_goal->map_id == g_map && g_kind == field::TargetKind::Interact &&
        g_goal->entity_id == g_observed_guide_entity;
}

void begin(const field::PathInfo& path, bool speak_path=true)
{
    if (!g_route) g_route = new Route();
    g_map = field::current_map_id(); g_next_map = path.next_map_id;
    if (g_factory_displacement && g_factory_displacement->map != g_map) g_factory_displacement.reset();
    g_rift_slide.reset();
    g_rift_sand = nullptr;
    if (g_has_goal && game::is(game::Id::FF5) && g_map == kRiftDesertMap) {
        if (const auto* room = field::baked::submap_by_map_id(g_map))
            g_rift_sand = &field::baked::grids(*room); // already prepared by the route worker
    }
    const bool local_world_exit = g_has_goal && g_goal->map_id == g_map && path.wraps &&
        g_kind == field::TargetKind::Transition && g_next_map == 0;
    g_route->set(path.walk_phases, path.map_width, path.map_height, path.wraps, path.loop_axes, local_world_exit);
    g_verify_interaction = path.verify_interaction_on_arrival && path.step_count > 0;
    g_transition.set_next(g_next_map);
    g_exit_approach = path.walk_phases.size() == 1 && path.walk_phases.front().cells.size() <= 1;
    g_width = path.map_width; g_height = path.map_height;
    g_have_cell = false;
    if (!path.walk_phases.empty() && !path.walk_phases.front().cells.empty())
        g_last_cell = path.walk_phases.front().cells.front();
    g_progress_at = frame::now();
    g_interaction_approach.reset();
    g_step_contact.reset();
    if (!g_verify_interaction && path.walk_phases.size() == 1 &&
        path.walk_phases.front().cells.size() == 1 && path.walk_phases.front().arrival_interaction)
        g_interaction_approach = path.walk_phases.front().cells.front();
    // An already-reached manual stance still needs Confirm before the expected map is possible.
    if (g_exit_approach && (path.walk_phases.front().manual_after || g_interaction_approach))
        g_exit_approach = false;
    g_active = true;
    diagnostics::accept(g_map, path);
    // The asynchronous scanner may finish after movement is ready. Keep its destination
    // token even on the final floor until arrival/cancellation, so it and the beacon select
    // the same target rather than the first entry on that floor.
    if (g_has_goal && g_keep_destination) field::baked_nav::remember_destination(*g_goal, g_kind, *g_name);
    // A temporary prefix ends in a manual wait instruction. Announce the
    // usable route if a subsequent attempt finds a way through.
    if (speak_path && ui::prefs::speak_autowalk_path_enabled() &&
        !path.walk_phases.empty() && !path.walk_phases.back().wait_for_npc)
        ffpr::say(path.full_description.empty() ? path.description : path.full_description, false);
}

void retry_obstacle()
{
    g_step_contact.reset();
    if(!g_replan_needed && g_retry_at<frame::now())g_retry_at=frame::now();
    if(g_retry_until==0)g_retry_until=frame::now()+30.0;
    g_replan_needed=true;
}

bool steer_to_moving_contact(void* map, void* player, const Cell& at, const Step* step)
{
    if (!following_moving_contact()) return false;
    const auto now_frame = frame::count();
    if (g_guide_contact_frame != now_frame) {
        g_guide_contact_frame = now_frame;
        Cell live;
        g_live_guide_contact = g_locate_guide_contact(map, live) ? std::optional<Cell>(live) : std::nullopt;
    }
    const bool can_walk = step && step->result == Result::Move;
    const int no_direction = -2;
    int direction = no_direction;
    if (const auto& live = g_live_guide_contact) {
        const int dx = live->x - at.x, dy = live->y - at.y;
        if (std::abs(dx) + std::abs(dy) <= 1)
            direction = dx > 0 ? 1 : dx < 0 ? 3 : dy > 0 ? 2 : dy < 0 ? 0 : -1;
    } else if (step && step->interaction && step->interaction->entity_id == g_observed_guide_entity) {
        direction = step->face_direction;
    }
    if (direction != no_direction) {
        if (!g_contact_turn || g_contact_turn->stance != at || g_contact_turn->direction != direction)
            g_contact_turn = ContactTurn{at, direction, frame::now() + kMovingContactRetrySeconds};
        if (frame::now() < g_contact_turn->until) {
            if (direction >= 0 && g_guide_turn_frame != now_frame) {
                g_guide_turn_frame = now_frame;
                field::face_player(player, direction);
            }
            return true;
        }
    } else g_contact_turn.reset();
    // A missing or newer pose does not veto an existing walk edge. The
    // native movement check below still validates every actual step.
    if (can_walk) return false;
    if (!g_planning && !g_replan_needed) {
        g_interaction_approach.reset();
        retry_obstacle();
    }
    return true;
}

void replan_from_current_position()
{
    if (!g_has_goal) { cancel(true); return; }
    g_interaction_approach.reset();
    g_exit_approach = false;
    g_transition.clear();
    g_turning = false;
    retry_obstacle();
}

void finish_arrival(Result result, std::wstring instruction, bool faced, bool prerequisite = false)
{
    const bool cave_route=!g_keep_destination&&game::is(game::Id::FF6)&&queries::is("FF6.SealedGate.RouteActive");
    const bool cave_handoff=cave_route&&queries::is("FF6.SealedGate.InternalAutowalkLeg");
    const char* guide_arrival = nullptr;
    if (!g_keep_destination) {
        if (cave_route) guide_arrival = "GameModule.GuidedWalkArrived";
        else if (queries::is("PuzzleGuide.OwnsAutowalk")) guide_arrival = "PuzzleGuide.WalkArrived";
        else if (actions::defined("GameModule.GuidedWalkArrived") &&
                 queries::is("GameModule.PuzzleGuideActive"))
            guide_arrival = "GameModule.GuidedWalkArrived";
    }
    // Dive and Surface stop movement for the native command. The paired
    // world arrival still needs the route's target and planned crossing.
    const auto pair = game::is(game::Id::FF5) ? field::ff5_submarine_pair(g_map) : field::SubmersibleMaps{};
    const bool depth_change = result == Result::Action && g_has_goal && g_keep_destination &&
        pair.surface && g_next_map == (g_map == pair.surface ? pair.seabed : pair.surface);
    // A manually operated forest tree must keep the selected chest available
    // for the next directions or Autowalk request.
    const bool forest_tree = prerequisite && g_has_goal && g_keep_destination &&
        game::is(game::Id::FF5) && (g_map == 377 || g_map == 379);
    const bool train_chest = prerequisite && g_has_goal && g_keep_destination &&
        game::is(game::Id::FF6) && field::ff6_phantom_train::chest(g_goal->map_id, g_goal->entity_id);
    const bool narshe_mine = prerequisite && g_has_goal && g_keep_destination &&
        game::is(game::Id::FF6) && g_map == 3 && g_goal->map_id >= 320 && g_goal->map_id <= 322;
    const bool factory_handoff = result == Result::Action && g_has_goal && g_keep_destination &&
        game::is(game::Id::FF6) && field::ff6_factory::local_route(g_map, g_next_map);
    auto storyline_instruction = result != Result::Action && !prerequisite && g_next_map == 0 ?
        std::move(g_storyline_arrival_instruction) : std::wstring{};
    stop_walk(false, depth_change || forest_tree || train_chest || narshe_mine || factory_handoff);
    if (!cave_handoff&&result == Result::Action) {
        if (instruction.empty()) ffpr::say(T(L"Autowalk stopped"), false);
        else ffpr::say(T(L"Autowalk stopped") + L", " + instruction);
    }
    else if(!cave_handoff)ffpr::say(T(L"Arrived") + (faced || instruction.empty() ? L"" : L", " + instruction), false);
    if (!storyline_instruction.empty()) ffpr::say(storyline_instruction, false);
    if (guide_arrival) {
        const auto generation = g_walk_generation;
        frame::next_frame([generation, guide_arrival] {
            if (generation == g_walk_generation) actions::run(guide_arrival);
        }, "Autowalk.PuzzleArrived");
    }
}

void begin_interaction_arrival(const Step& step, void* player, const Cell& at)
{
    g_interaction_approach.reset();
    const auto& target = *step.interaction;
    const bool faced = step.face_direction >= 0 && field::face_player(player, step.face_direction);
    const bool observed_by_guide = g_guide_interaction_observer && target.entity_id == g_observed_guide_entity;
    if (target.continue_route && g_last_prerequisite &&
        target.entity_id == g_last_prerequisite->target.entity_id &&
        target.object_type == g_last_prerequisite->target.object_type &&
        target.cell == g_last_prerequisite->target.cell && step.face_direction == g_last_prerequisite->direction) {
        finish_arrival(step.result, step.instruction, true, target.continue_route);
        return;
    }
    if (!faced || observed_by_guide || (!target.puzzle_action && !ui::prefs::auto_interact_enabled()) ||
        (!g_interact_hooked && !field::autowalk_uses_key_confirm(field::player_controller()))) {
        if (!observed_by_guide && g_keep_destination && g_has_goal && target.continue_route) {
            // Keep the exact destination while the player owns Confirm. The
            // native event entry and return drive the next route from live state.
            g_last_prerequisite = ConfirmedPrerequisite{target, step.face_direction};
            g_field_action_wait = FieldActionWait{.script=step.field_action_script, .manual=true};
            if (!step.instruction.empty()) ffpr::say(step.instruction, false);
        } else finish_arrival(step.result, step.instruction, faced, target.continue_route);
        return;
    }
    const bool selected_here = !target.continue_route && g_has_goal &&
        g_goal->map_id == g_map && g_entity_map == g_map && g_goal->entity_id == target.entity_id;
    g_interaction = InteractionArrival{target, at, step.face_direction,
        selected_here ? g_entity_identity : nullptr, nullptr, frame::now() + .25,
        step.result, step.instruction, step.field_action_script};
}

void check_interaction_arrival()
{
    auto& arrival = *g_interaction;
    if (!context_ok() || field::current_map_id() != g_map) { cancel(); return; }
    auto* player = field::player();
    auto* map = field::map_handle();
    Cell at;
    if (!map || !controller_ok(player) || !unity::alive(player) ||
        ref::call<bool>(mIsMoving, player) || !field::baked_nav::player_cell(map, player, at) ||
        !(at == arrival.standing_cell)) { cancel(); return; }
    if ((!arrival.target.puzzle_action && !ui::prefs::auto_interact_enabled()) || frame::now() >= arrival.deadline ||
        (g_crossing_window && frame::now() >= g_crossing_window->deadline)) {
        finish_arrival(arrival.result, arrival.instruction, true, arrival.target.continue_route);
        return;
    }
    auto* controller = field::player_controller();
    void* candidate = nullptr;
    if (field::autowalk_uses_key_confirm(controller)) {
        if (!field::autowalk_key_confirm_ready(player)) return;
    } else {
        // These native controllers still need an observation after the turn.
        const auto* observed_by = std::exchange(arrival.observed_by, nullptr);
        if (!observed_by) return;
        candidate = field::autowalk_interaction_candidate(map, player, observed_by, arrival.direction,
            arrival.target, arrival.identity);
        if (!candidate) return;
    }
    auto action = std::move(arrival);
    LOGF("[Autowalk] requesting route Confirm on map %d, actor %d at (%d,%d) L%d",
        g_map, action.target.entity_id, action.target.cell.x, action.target.cell.y, action.target.cell.layer);
    const bool continue_route = g_has_goal && action.target.continue_route;
    if (continue_route) {
        // The native call can request Event immediately, or change the map ID
        // inside its script with no separate ChangeMap state (ship elevators).
        // Arm continuation before confirming. Neither wait emits movement.
        if (!g_transition.begin(frame::now())) {
            g_last_prerequisite = ConfirmedPrerequisite{action.target, action.direction};
            const auto script = action.field_action_script;
            g_field_action_wait = FieldActionWait{frame::now() + (script.empty() ? 1. : kShelfStartSeconds),
                false, false, action.instruction, script};
        }
        g_interaction.reset();
    } else {
        cancel(); // the selected target owns the final action
    }
    const auto generation = g_walk_generation;
    const bool dispatched = field::confirm_autowalk_interaction(map, controller, player, action.direction,
        action.target, action.identity, candidate);
    if (!dispatched && generation == g_walk_generation && context_ok())
        finish_arrival(action.result, std::move(action.instruction), true, action.target.continue_route);
}

void d_search_interactions(void* observer, const void* mi)
{
    o_search_interactions(observer, mi);
    // Store an identity only. The field owner checks it on the next input
    // update, after real input has had the opportunity to cancel.
    if ((g_interaction || g_guide_interaction_observer) && frame::on_main_thread() &&
        kInteractionObserver.is(observer)) {
        if (g_interaction) g_interaction->observed_by = observer;
        if (g_guide_interaction_observer) g_guide_interaction_observer(observer);
    }
}

unity::Vec2 axis(unity::Vec2 native)
{
    if (!g_active) return native;
    // During a reviewed shelf handoff the axis is game-owned. The regular
    // input owner still honours manual keys, controller input and cancellation.
    if (g_field_action_wait && !g_field_action_wait->script.empty() &&
        (!g_field_action_wait->manual || g_field_action_wait->started)) return native;
    if (std::fabs(native.x) > .1f || std::fabs(native.y) > .1f) {
        diagnostics::decision(diagnostics::Decision::NativeAxis, "native-axis-override", {-1, -1, -1}, native);
        cancel(true); return native; // native remaps/touch input take immediate priority
    }
    if (g_transition.waiting()) return native;
    if (g_rift_slide) return native; // native Gimmick owns the entire slide, including turns
    if (g_field_action_wait) return {};
    if (!safe_context()) { if (!step_contact_pending()) cancel(); return native; }
    if (g_interaction) return {};
    if ((g_planning || g_replan_needed) && !following_moving_contact()) return {};
    if (g_vehicle_action != VehicleAction::None) {
        // Native loading and vehicle animation retain their own input and
        // pointers. Resume only on a settled, ready owner in the same field.
        if (!context_ok()) return native;
        auto* player = field::player();
        if (!controller_ok(player) || ref::call<bool>(mIsMoving, player)) return {};
        if (field::current_map_id() != g_map) { cancel(); return native; }
        if (frame::count() <= g_key_frame) return {};
        const auto vehicle = g_key_offered ? field::current_vehicle() : field::VehicleState{};
        const bool boarded = vehicle.valid && vehicle.id == g_vehicle_id;
        const bool completed = g_vehicle_action == VehicleAction::ConfirmBoard ? boarded :
            vehicle.valid && (vehicle.type == 1 || vehicle.type == 5);
        if (completed) {
            g_route->complete_vehicle_action(); g_vehicle_action = VehicleAction::None;
            g_progress_at = frame::now(); g_have_cell = false;
        } else {
            if (frame::now() >= g_vehicle_deadline) fail_vehicle_handoff();
            return {};
        }
    }
    if (!context_ok()) {
        if (step_contact_pending()) return native;
        if (g_interaction_approach && frame::now() - g_progress_at <= 2.) return {};
        if (g_boundary_deadline > frame::now()) return {};
        if (g_has_goal && g_exit_approach && g_transition.begin(frame::now())) return native;
        cancel(); return native;
    }
    void* pl = field::player();
    void* map = field::map_handle();
    if (pl && map && unity::alive(pl) && field::current_map_id() == g_map && !controller_ok(pl)
        && g_has_goal && g_exit_approach && g_transition.begin(frame::now())) return native;
    if (!pl || !map || !unity::alive(pl) || !controller_ok(pl) || field::current_map_id() != g_map) {
        if (step_contact_pending()) return native;
        if (g_interaction_approach && frame::now() - g_progress_at <= 2.) return {};
        if (pl && map && field::current_map_id() == g_map && g_boundary_deadline > frame::now()) return {};
        cancel(); return native;
    }
    // A move may take several frames. Wait until the actual native move has finished before
    // comparing cells or turning; crossing a cell boundary mid-animation is not arrival.
    if (ref::call<bool>(mIsMoving, pl)) {
        g_progress_at = frame::now();
        return {};
    }
    Cell at;
    if (!player_cell(map, pl, at)) { cancel(); return native; }
    if (g_boundary_deadline > 0 && at == g_boundary_target) {
        const auto vehicle = field::current_vehicle();
        const bool correct = vehicle.valid && (g_boundary_action == VehicleAction::WalkOn
            ? vehicle.id == g_boundary_vehicle : vehicle.type == 1 || vehicle.type == 5);
        g_boundary_deadline = 0;
        if (!correct) { replan_from_current_position(); return {}; }
    }
    if (!g_have_cell || !(at == g_last_cell)) {
        // Publishing another route to the same vetoed edge is not progress.
        // Only an actual completed displacement resets the retry episode.
        if(!(at==g_last_cell)) {
            g_retry_at=g_retry_until=0;
        }
        g_last_cell = at; g_have_cell = true; g_progress_at = frame::now();
    }
    if (g_has_goal && g_goal->map_id == g_map && g_entity_map == g_map && g_entity_identity) {
        const auto target = field::selected();
        Cell cell;
        if (target.valid && !target.remote_map_id && target.identity == g_entity_identity &&
            field::baked_nav::cell_at(map, target.position, cell) &&
            (cell.x != g_goal->cell.x || cell.y != g_goal->cell.y)) {
            if (target.npc && g_kind == field::TargetKind::Interact) {
                // Hold native input until the existing worker recomputes a
                // legal adjacent/facing position for this same live actor.
                cell.layer = g_goal->cell.layer;
                g_goal->cell = cell;
                g_goal->cells.clear();
                retry_obstacle();
                return {};
            }
            cancel(); ffpr::say(T(L"Autowalk stopped. Destination moved.")); return {};
        }
    }
    if (g_planning || g_replan_needed) {
        steer_to_moving_contact(map, pl, at, nullptr);
        return {};
    }
    std::optional<PrecisionPosition> precise_position;
    // One position read scoped to FF1's reviewed pit room; ordinary movement
    // keeps its existing observation/callback path.
    if(game::is(game::Id::FF1)&&g_map==91) {
        const auto origin=field::baked_nav::world_of(map,{at.layer,0,0});
        void* transform=unity::transform(pl);if(!transform){cancel();return native;}
        const auto current=unity::local_position(transform);
        precise_position=PrecisionPosition{(current.x-origin.x)/8.,(origin.y-current.y)/8.};
    }
    const Step step = g_route->next(at,precise_position);
    if (steer_to_moving_contact(map, pl, at, &step))
        return {};
    if (step.result == Result::Move) {
        if (g_crossing_window && g_crossing_window->unadmitted) {
            const auto seconds = ref::call<float>(mTimedTileDuration,pl);
            if (!(seconds >= .04 && seconds <= .5) ||
                frame::now() + g_crossing_window->steps * seconds +
                    g_crossing_window->interaction_margin >= g_crossing_window->deadline) {
                finish_arrival(Result::Action,T(L"Wait here for Go now."),false);
                return {};
            }
            g_crossing_window->unadmitted = false;
        }
        if (g_timed_step) {
            const auto now=frame::now();
            if (now>=g_timed_step->deadline) { cancel(true); return {}; }
            if (g_timed_step->offered_frame) {
                // More than one native query can read the same input frame.
                // Never send the step again in a later frame after a veto.
                if (*g_timed_step->offered_frame!=frame::count()) return {};
            } else {
                const auto seconds=ref::call<float>(mTimedTileDuration,pl);
                const auto open=seconds>=.04 && seconds<=.5 ? g_timed_step->window(seconds) : std::nullopt;
                if (!open) { cancel(true); return {}; }
                g_progress_at=now;
                if (!*open) return {};
            }
        }
        if (frame::now() - g_progress_at > 2.0) {
            diagnostics::decision(diagnostics::Decision::Stalled, "movement-stalled", at);
            // An actor can enter after walk_edge's check but before native
            // movement accepts the axis. A stalled tile needs the same fresh
            // obstacle search as an immediate native veto.
            if(g_has_goal)retry_obstacle();
            else {cancel();ffpr::say(T(L"Autowalk blocked"));}
            return {};
        }
        unity::Vec2 wanted=step.precision?unity::Vec2{step.axis_x,step.axis_y}:
            unity::Vec2{static_cast<float>(step.x),static_cast<float>(step.y)};
        // FFV's ground key callback adds 16 times this axis to the current
        // position. Center this desert leg so a turn sheds a native offset.
        const bool center_rift = g_has_goal && g_map==kRiftDesertMap && g_goal->map_id==kRiftDesertMap && g_goal->entity_id==10 &&
            game::is(game::Id::FF5) && kKeyController.is(field::player_controller());
        const bool legal=step.precision?field::baked_nav::walk_precision_edge(map,pl,step.precision_from,step.precision_to):
            field::baked_nav::walk_edge(map,pl,at,step.next,step.goal_edge,step.vehicle_action,step.transportation_id,
                                       center_rift ? &wanted : nullptr);
        if(!legal) {
            diagnostics::decision(diagnostics::Decision::EdgeVeto, "edge-veto", at, wanted);
            if(g_has_goal)retry_obstacle();
            else {cancel();ffpr::say(T(L"Autowalk blocked"));}
            return {};
        }
        if (g_timed_step && !g_timed_step->offered_frame) {
            g_timed_step->offered_frame=frame::count();
            g_timed_step->deadline=frame::now()+1.;
            if (g_timed_step->sent) g_timed_step->sent();
        }
        g_exit_approach = step.goal_edge && !step.manual_endpoint && g_next_map > 0;
        if (!step.field_action_script.empty() && !g_step_contact && g_has_goal)
            g_step_contact = StepContact{step.field_action_script, frame::now() + kShelfStartSeconds};
        g_interaction_approach = step.interaction_approach && !g_verify_interaction ?
            std::optional<Cell>(step.next) : std::nullopt;
        if (step.vehicle_action == VehicleAction::WalkOn || step.vehicle_action == VehicleAction::WalkOff) {
            g_boundary_deadline = frame::now() + 10.0;
            g_boundary_target = step.next; g_boundary_action = step.vehicle_action; g_boundary_vehicle = step.transportation_id;
        }
        if (rift_sand_at(step.next)) g_rift_slide = RiftSandHandoff{at, frame::now() + 10.0};
        void* controller=field::player_controller();
        auto* special=profile(controller);
        if (special || kAirshipController.is(controller)) {
            void* fc = ref::rd<void*>(field::cache::get(kFieldMap), fFieldController);
            const float angle = fc ? ref::call<float>(mRotation, fc) : NAN;
            if (!std::isfinite(angle)) { cancel(); return {}; }
            if(special && (!special->touch_airship || !ref::rd<bool>(controller,*special->translation))) {
                const float a=ref::rd<float>(controller,special->acceleration);
                const float l=special->key_bird?ref::rd<float>(controller,*special->left_scale):1.f;
                const float r=special->key_bird?ref::rd<float>(controller,*special->right_scale):1.f;
                if(!std::isfinite(a)||!std::isfinite(l)||!std::isfinite(r)) {cancel();return {};}
                const auto result=steer(wanted.x,wanted.y,angle,a,l,r);
                if(!result.y) {
                    if(!g_turning) {g_turning=true;g_turn_started=frame::now();g_turn_angle=angle;}
                    if(std::fabs(std::remainder(angle-g_turn_angle,360.f))>.01f) {g_turn_angle=angle;g_progress_at=frame::now();}
                    if(frame::now()-g_turn_started>15 || frame::now()-g_progress_at>2) {cancel();ffpr::say(T(L"Autowalk blocked"));return {};}
                } else g_turning=false;
                diagnostics::offer(at, step.next, {result.x, result.y});
                return {result.x,result.y};
            }
            const float radians = angle * 0.017453292519943295f;
            // Native MoveToAxis rotates its input by the bird camera angle.
            wanted = {wanted.x * std::cos(radians) + wanted.y * std::sin(radians),
                      -wanted.x * std::sin(radians) + wanted.y * std::cos(radians)};
        }
        diagnostics::offer(at, step.next, wanted);
        return wanted;
    }
    if(step.result==Result::Wait) {
        if (g_has_goal) retry_obstacle();
        else cancel();
        return {};
    }
    if (step.result == Result::Arrived && !step.interaction && g_next_map > 0 && g_has_goal) {
        g_transition.begin(frame::now()); return {};
    }
    if (step.result == Result::Action && g_verify_interaction && g_has_goal &&
        step.vehicle_action == VehicleAction::None) {
        retry_obstacle();
        return {};
    }
    if (step.interaction) {
        begin_interaction_arrival(step, pl, at);
        return {};
    }
    if (step.result == Result::Action && step_contact_pending() && step.field_action_script == g_step_contact->script) {
        wait_for_step_contact(step.field_action_script, step.instruction);
        return {};
    }
    const bool faced = step.face_direction >= 0 && field::face_player(pl, step.face_direction);
    if (step.result == Result::Action && step.vehicle_action != VehicleAction::None) {
        if (step.face_direction >= 0 && !faced) { fail_vehicle_handoff(); return {}; }
        const auto source = field::current_vehicle();
        const auto native_key = field::vehicle_world_key();
        if (!native_key || !source.valid || (step.vehicle_action == VehicleAction::ConfirmBoard ?
            source.id == step.transportation_id : source.id != step.transportation_id)) {
            fail_vehicle_handoff();
            return {};
        }
        g_vehicle_action = step.vehicle_action; g_vehicle_id = step.transportation_id;
        g_vehicle_source_id = source.id;
        g_vehicle_action_cell = at;
        g_key_action = static_cast<int>(*native_key);
        // FieldMap polls its configured world action before ObserveInput reads
        // this axis. Aircraft can bind it to Back. Publish one edge for the
        // next complete input frame.
        g_key_frame = frame::count() + 1;
        g_key_offered = false;
        g_vehicle_deadline = frame::now() + kVehicleHandoffSeconds;
        return {};
    }
    if (step.result == Result::Action && step.random_transfer && g_has_goal && g_keep_destination && g_next_map > 0) {
        g_field_action_wait = FieldActionWait{.manual=true};
        if (!step.instruction.empty()) ffpr::say(step.instruction, false);
        return {};
    }
    if (step.result == Result::OffRoute) {
        LOGF("[Autowalk] route displaced on map %d at (%d,%d) L%d",g_map,at.x,at.y,at.layer);
        if (field::ff6_factory::local_route(g_map,g_map) && game::is(game::Id::FF6)) {
            // A fresh route gets one chance to recover this settled mismatch.
            // Two steps to the same bad landing still count as a loop.
            if (g_factory_displacement && g_factory_displacement->map == g_map && g_factory_displacement->at == at) {
                cancel();
                ffpr::say(T(L"Autowalk blocked"));
                return {};
            }
            g_factory_displacement = FactoryDisplacement{g_map,at};
        }
        replan_from_current_position();
    } else {
        finish_arrival(step.result, step.instruction, faced);
    }
    return {};
}

unity::Vec2 d_InputAxis(void* self, const void* mi)
{
    const auto native = o_InputAxis(self, mi);
    // A failed route/lifetime check must release the walk, never keep the previous axis.
    try { return axis(native); }
    catch (...) { cancel(); ref::call_failed_note("Autowalk.InputAxis"); return native; }
}

AirshipUpdate o_airship_update;
void d_airship_update(void* self, const void* mi)
{
    // Only the native input route is changed. Both shoulder inputs select the
    // game's cardinal-movement branch; its collision, speed and animation remain native.
    const bool eligible = kAirshipController.is(self) && self == field::player_controller();
    if (eligible && (g_active || g_flight_axis_owner == self)) {
        // LateUpdate consumes the axis cached by the PREVIOUS input observation
        // before reading InputDevice again. Publish this frame's route intent through
        // the normal native callback first; otherwise a corner/stop has one extra move.
        const auto wanted = axis(o_InputAxis(nullptr, nullptr));
        ref::call<void>(mAirshipAxis, self, wanted);
        g_flight_axis_owner = g_active ? self : nullptr;
    }
    const bool driving = g_active && context_ok() && eligible && controller_ok(field::player());
    const bool up = driving && !ref::rd<bool>(self, fShiftUp);
    const bool down = driving && !ref::rd<bool>(self, fShiftDown);
    if (up) ref::call<void>(mAirshipKey, self, int32_t{2});
    if (down) ref::call<void>(mAirshipKey, self, int32_t{3});
    o_airship_update(self, mi);
    if (unity::alive(self)) {
        if (up) ref::call<void>(mAirshipKeyUp, self, int32_t{2});
        if (down) ref::call<void>(mAirshipKeyUp, self, int32_t{3});
    }
}

void special_update(Profile& p,void* self,const void* mi) {
    const bool eligible=p.cls.is(self) && self==field::player_controller();
    if(eligible && (g_active || g_flight_axis_owner==self)) {
        const auto wanted=axis(o_InputAxis(nullptr,nullptr));
        ref::call<void>(p.axis,self,wanted);
        g_flight_axis_owner=g_active?self:nullptr;
    }
    p.original(self,mi);
}
void d_touch_airship(void* self,const void* mi) {special_update(g_touch_airship,self,mi);}
void d_key_bird(void* self,const void* mi) {special_update(g_key_bird,self,mi);}
void d_touch_bird(void* self,const void* mi) {special_update(g_touch_bird,self,mi);}

int install()
{
    g_touch_airship.translation=&fTranslation;
    g_key_bird.left_scale=&fLeftScale;g_key_bird.right_scale=&fRightScale;
    g_hooked = mIsMoving.ptr() && hooks::attach(mInputAxis, &d_InputAxis, &o_InputAxis);
    g_interact_hooked = g_hooked && hooks::attach(mSearchInteractions, &d_search_interactions, &o_search_interactions);
    const bool native_confirm_hooked = g_hooked && field::install_field_autowalk_confirm();
    const bool open_hooked = g_hooked && hooks::attach(mOpenTrigger, &d_open_trigger, &o_open_trigger);
    const bool script_hooked = g_hooked && game::in(game::kFF4|game::kFF5|game::kFF6) &&
        hooks::attach(mRunScript, &d_run_script, &o_run_script);
    g_airship_hooked = hooks::attach(mAirshipUpdate, &d_airship_update, &o_airship_update) && mAirshipAxis.ptr();
    g_touch_airship.hooked=hooks::attach(g_touch_airship.update,&d_touch_airship,&g_touch_airship.original) && g_touch_airship.axis.ptr();
    if(game::in(game::kFF3|game::kFF5|game::kFF6)) {
        g_key_bird.hooked=hooks::attach(g_key_bird.update,&d_key_bird,&g_key_bird.original) && g_key_bird.axis.ptr();
        g_touch_bird.hooked=hooks::attach(g_touch_bird.update,&d_touch_bird,&g_touch_bird.original) && g_touch_bird.axis.ptr();
    }
    actions::define("Settings.Changed.Autowalk", [] {
        if (ui::prefs::autowalk_enabled()) return;
        cancel();
        if (actions::defined("PuzzleGuide.AutowalkDisabled")) actions::run("PuzzleGuide.AutowalkDisabled");
        if (actions::defined("GameModule.AutowalkDisabled")) actions::run("GameModule.AutowalkDisabled");
    });
    queries::define("Autowalk.IsActive", [] { return active(); });
    actions::define("Autowalk.Cancel", [] { cancel(); });
    events::on(events::Kind::BattleEntering, [] {
        if (g_battle_pause == BattlePause::Fighting) return;
        g_battle_pause = g_active && g_has_goal ? BattlePause::Fighting : BattlePause::None;
        g_active = g_planning = false;
        g_rift_slide.reset();
        ++g_walk_generation;
        clear_vehicle_handoff();
        g_boundary_deadline = 0;
        g_interaction.reset();
        g_interaction_approach.reset();
        g_field_action_wait.reset();
        g_step_contact.reset();
        g_timed_step.reset();
        g_crossing_window.reset();
        g_last_prerequisite.reset();
        g_door_script_frame.reset();
    });
    events::on(events::Kind::BattleStart, [] { if (g_battle_pause == BattlePause::None) cancel(); });
    events::on(events::Kind::BattleEnd, [] {
        if (g_battle_pause == BattlePause::Fighting) g_battle_pause = BattlePause::Returning;
    });
    events::on(events::Kind::PartyChanging, [] {
        g_active=g_planning=false;
        g_rift_slide.reset();
        clear_vehicle_handoff();
        g_battle_pause = BattlePause::None;
        g_interaction.reset();
        g_interaction_approach.reset();
        g_field_action_wait.reset();
        g_step_contact.reset();
        g_timed_step.reset();
        g_crossing_window.reset();
        g_last_prerequisite.reset();
        g_door_script_frame.reset();
    });
    events::on(events::Kind::MenuOpened, [] { if (g_battle_pause == BattlePause::None) cancel(); });
    events::on(events::Kind::SceneLoaded, [] {
        if (field::scene_name() == L"Title") { cancel(); diagnostics::start(nullptr); }
    });
    events::on(events::Kind::MapChanging, [] {
        if (!g_active) {g_planning=false;return;}
        g_rift_slide.reset();
        clear_vehicle_handoff();
        g_interaction.reset();
        g_interaction_approach.reset();
        g_field_action_wait.reset();
        g_step_contact.reset();
        g_last_prerequisite.reset();
        g_door_script_frame.reset();
        if (g_next_map > 0 && g_has_goal) {
            g_transition.begin(frame::now());
        } else cancel();
    });
    events::on(events::Kind::MapChanged, [] {
        if (!g_active || !g_transition.waiting()) return;
        const int arrival = field::current_map_id();
        const double now = frame::now();
        if (!g_transition.map_ready(arrival,now)) {
            if (!g_has_goal || !g_keep_destination || arrival<=0) { cancel(true); return; }
            // A warp can choose a different landing than the route expected.
            // Keep the goal and wait for the controller on the actual map.
            g_transition.set_next(arrival);
            g_transition.begin(now);
            g_transition.map_ready(arrival,now);
        }
        const auto generation = g_walk_generation;
        frame::cancel_label("Autowalk.Continue");
        frame::every_frame([generation, arrival] {
            if (generation != g_walk_generation || !g_active || !g_transition.waiting()) return false;
            if (g_transition.expired(frame::now())) {
                diagnostics::decision(diagnostics::Decision::ContinuationExpired, "continuation-expired");
                cancel(true); return false;
            }
            if (g_planning && field::baked_nav::request_pending()) return true;
            // The planner may discard a result during native placement. Keep this
            // arrival in charge until a route is accepted from the settled player.
            g_planning = false;
            if (!g_transition.can_resume(landed_player_ready()) || field::current_map_id() != arrival) return true;
            if (g_storyline_arrival && g_storyline_arrival()) return false;
            if (!g_keep_destination && g_goal->map_id == arrival &&
                queries::is("FF6.CidFishing.OwnsLanding")) {
                // Arm the exact destination contact before the terminal leg
                // takes its first step on the ready beach or cabin floor.
                stop_walk(false, false);
                actions::run("FF6.CidFishing.Landed");
                return false;
            }
            if (g_keep_destination && game::is(game::Id::FF5) &&
                field::current_map_id() == field::pyramid_routes::timed_floor &&
                field::pyramid_routes::timed_passage_chest(g_goal->map_id,g_goal->entity_id,g_goal->cell) &&
                actions::defined("GameModule.PyramidChestContinue")) {
                stop_walk(false,true);
                actions::run("GameModule.PyramidChestContinue");
                return false;
            }
            g_planning = true;
            field::baked_nav::request_route(*g_goal, g_kind, *g_name, [generation, arrival](field::PathInfo path) {
                if (generation != g_walk_generation || !g_planning || !g_active ||
                    !g_transition.waiting()) return;
                g_planning = false;
                if (!landed_player_ready() || field::current_map_id() != arrival) {
                    diagnostics::decision(diagnostics::Decision::LandingRejected, "landing-plan-rejected");
                    return;
                }
                if (!path.success || path.walk_phases.empty()) {
                    cancel(); ffpr::say(path.reason.empty() ? T(L"No path") : path.reason); return;
                }
                begin(path);
            }, g_keep_destination);
            return g_transition.waiting();
        }, "Autowalk.Continue", 3600);
    });
    return int(g_hooked) + int(g_interact_hooked) + int(native_confirm_hooked) + int(open_hooked) + int(script_hooked);
}
core::Install s_install{"Autowalk", &install, 120};
}

bool active() { return g_active || g_planning || g_battle_pause != BattlePause::None; }
bool travelling()
{
    return frame::on_main_thread() && g_active && !g_planning && !g_replan_needed &&
        !g_transition.waiting() && !g_field_action_wait && !g_interaction;
}
bool following_guide() { return active() && !g_keep_destination; }
bool following_guide_contact(int map, int entity_id)
{
    return g_active && following_moving_contact() && g_map == map && g_observed_guide_entity == entity_id;
}
bool field_action_started(bool scripted)
{
    const auto script_frame = std::exchange(g_door_script_frame, std::nullopt);
    // The state can be requested before or inside the exact script call.
    // The two Relm sightings use Gimmick; the same acceptance check proves
    // the script owns the contact before allowing the route to resume.
    if (step_contact_pending() && (scripted || (game::is(game::Id::FF6) &&
        (g_step_contact->script == L"sc_e_0541" || g_step_contact->script == L"sc_e_0542"))))
        wait_for_step_contact(g_step_contact->script);
    if (g_field_action_wait && !g_field_action_wait->started) {
        if (g_field_action_wait->manual && g_next_map > 0 && g_next_map != g_map && g_transition.begin(frame::now())) {
            g_field_action_wait.reset();
            return true;
        }
        g_field_action_wait->started = true;
        g_field_action_wait->deadline = frame::now() + 30.;
        return true;
    }
    if (!walking_to_goal() || ((!g_native_door || scripted) &&
        (!script_frame || *script_frame != frame::count()))) return false;
    // Retire any obsolete route completion. MapTransition invalidates the
    // snapshot when the native field returns.
    g_planning = false;
    ++g_walk_generation;
    g_field_action_wait = FieldActionWait{frame::now() + 30.0, true};
    return true;
}
void field_action_returned(int map_id)
{
    if (g_field_action_wait && g_field_action_wait->started && map_id == g_map) g_field_action_wait->returned = true;
}
bool set_guide_interaction_observer(void (*observer)(void*), int entity_id, GuideContactPosition locate)
{
    if (!g_interact_hooked) return false;
    g_guide_interaction_observer = observer;
    g_observed_guide_entity = entity_id;
    g_locate_guide_contact = locate;
    g_guide_contact_frame.reset();
    g_guide_turn_frame.reset();
    g_live_guide_contact.reset();
    g_contact_turn.reset();
    return true;
}

void cancel(bool announce, std::source_location source)
{
    stop_walk(announce, false, source);
}

static void stop_walk(bool announce, bool keep_pending, std::source_location source)
{
    const bool was_active = active();
    diagnostics::stop(source);
    const bool notify_guide = was_active && !g_keep_destination && announce;
    g_battle_pause = BattlePause::None;
    if (g_planning) field::baked_nav::cancel_requests();
    g_planning = false;
    g_active = false;
    ++g_walk_generation;
    g_replan_needed=false;g_retry_at=g_retry_until=0;
    g_factory_displacement.reset();
    g_rift_slide.reset();
    g_rift_sand = nullptr;
    g_turning=false;
    g_verify_interaction = false;
    g_interaction.reset();
    g_interaction_approach.reset();
    g_contact_turn.reset();
    g_guide_contact_frame.reset();
    g_guide_turn_frame.reset();
    g_live_guide_contact.reset();
    g_field_action_wait.reset();
    g_step_contact.reset();
    g_storyline_arrival_instruction.clear();
    g_storyline_arrival = nullptr;
    g_timed_step.reset();
    g_crossing_window.reset();
    g_last_prerequisite.reset();
    g_door_script_frame.reset();
    clear_vehicle_handoff();
    g_boundary_deadline = 0;
    g_transition.clear();
    frame::cancel_label("Autowalk.");
    if (was_active) {
        if (g_keep_destination && !keep_pending) {
            field::baked_nav::clear_pending();
            frame::cancel_label("BakedNav.ContinuePending");
        } else if (!g_keep_destination && g_goal) field::baked_nav::clear_preview_destination(*g_goal);
        if (announce) ffpr::say(T(L"Autowalk stopped"));
    }
    if (notify_guide && actions::defined("GameModule.GuidedWalkCancelled"))
        actions::run("GameModule.GuidedWalkCancelled");
    if (notify_guide && actions::defined("PuzzleGuide.WalkCancelled")) actions::run("PuzzleGuide.WalkCancelled");
}
bool stop_requested()
{
    if (!active()) return false;
    cancel(true); return true;
}
void request(field::baked_nav::MapGoal goal, field::TargetKind kind, std::wstring name,
             bool keep_destination, bool announce_start)
{
    cancel();
    if (!context_ok()) return;
    // An explicit destination replaces the preceding guide. Retire its
    // queued work before it can claim the shared planner after a battle.
    if (keep_destination && actions::defined("PuzzleGuide.YieldToAutowalk"))
        actions::run("PuzzleGuide.YieldToAutowalk");
    g_planning = true;
    g_keep_destination = keep_destination;
    if (!keep_destination) {
        if (!g_goal) g_goal = new field::baked_nav::MapGoal();
        *g_goal = goal;
    }
    // Separate copies avoid unspecified argument evaluation moving the goal/name
    // before request_route receives them.
    auto completion = [goal, kind, name, keep_destination, announce_start](field::PathInfo path) {
        if (!g_planning || !context_ok()) return;
        g_planning = false;
        start(path, &goal, kind, name, keep_destination, announce_start);
    };
    field::baked_nav::request_route(std::move(goal), kind, std::move(name), std::move(completion), keep_destination);
}
void start(const field::PathInfo& path, const field::baked_nav::MapGoal* goal, field::TargetKind kind,
           const std::wstring& name, bool keep_destination, bool announce_start)
{
    cancel();
    if (!path.success || path.walk_phases.empty()) {
        if (keep_destination) field::baked_nav::clear_pending();
        else if (goal) field::baked_nav::clear_preview_destination(*goal);
        ffpr::say(!path.reason.empty() ? path.reason : T(L"No path")); return;
    }
    void* pl = field::player();
    void* controller=field::player_controller();
    if(g_hooked && context_ok() && pl && !controller_ok(pl) && (!controller || controller_supported(controller)) && goal) {
        const auto target=*goal;
        const auto requested_map=field::current_map_id();
        const double deadline=frame::now()+.75;
        g_planning=true;
        ffpr::say(T(L"Autowalk is waiting for player input."));
        g_keep_destination = keep_destination;
        frame::every_frame([target,kind,name,requested_map,deadline,keep_destination,announce_start] {
            if(!g_planning)return false;
            if(!safe_context() || requested_map!=field::current_map_id()) {cancel();return false;}
            if(context_ok() && controller_ok(field::player())) {request(target,kind,name,keep_destination,announce_start);return false;}
            if(frame::now()>=deadline) {cancel();ffpr::say(T(L"Autowalk could not start. Player input is disabled."));return false;}
            return true;
        },"Autowalk.InputReady",120);
        return;
    }
    if (!g_hooked || !context_ok() || !pl || !controller_ok(pl)) {
        if (keep_destination) field::baked_nav::clear_pending();
        const wchar_t* reason=kChoice.is(controller)?L"Choose an option before starting autowalk.":
            !g_hooked || (controller && !controller_supported(controller))?L"Autowalk input hook is unavailable.":
            !context_ok()?L"Autowalk is waiting for player input.":L"Autowalk could not start. Player input is disabled.";
        LOGF("[Autowalk] start rejected hook=%d context=%d player=%d controller=%d",g_hooked,context_ok(),pl!=nullptr,field::player_controller()!=nullptr);
        ffpr::say(T(reason)); return;
    }
    if (ref::call<bool>(mIsMoving, pl)) {
        if (keep_destination) field::baked_nav::clear_pending();
        ffpr::say(T(L"Stop moving before starting autowalk")); return;
    }
    g_has_goal = goal != nullptr; g_kind = kind; g_keep_destination = keep_destination;
    g_entity_identity = nullptr; g_entity_map = field::current_map_id();
    if (keep_destination && goal && goal->map_id == g_entity_map && queries::is("NavigationTargetTracker.IsEntity")) {
        const auto selected = field::selected();
        if (selected.native_identity && !selected.remote_map_id && selected.entity_id == goal->entity_id)
            g_entity_identity = selected.identity;
    }
    if (!g_goal) g_goal = new field::baked_nav::MapGoal();
    if (!g_name) g_name = new std::wstring();
    if (goal) *g_goal = *goal;
    *g_name = name;
    diagnostics::start(goal);
    if (announce_start) ffpr::say(T(L"Autowalk started"));
    if (!path.warning.empty() && ui::prefs::mod_warnings_enabled()) ffpr::say(path.warning, false);
    const bool cave_handoff=!keep_destination&&game::is(game::Id::FF6)&&queries::is("FF6.SealedGate.InternalAutowalkLeg");
    begin(path,!cave_handoff);
}

void request_storyline(std::vector<field::baked_nav::GuideTarget> candidates, bool (*on_arrival)())
{
    cancel();
    if (!context_ok() || candidates.empty()) return;
    actions::run("PuzzleGuide.YieldToAutowalk");
    g_planning = true;
    g_keep_destination = true;
    const auto generation = g_walk_generation;
    auto goals = candidates;
    field::baked_nav::request_storyline_guidance(std::move(candidates),
        [generation, on_arrival, goals = std::move(goals)](field::PathInfo path) {
            if (!g_planning || generation != g_walk_generation || !context_ok()) return;
            g_planning = false;
            const int index = path.guidance_index;
            if (!path.success || index < 0 || static_cast<size_t>(index) >= goals.size()) {
                start(path);
                return;
            }
            const auto& selected = goals[index];
            start(path, &selected.goal, selected.kind);
            if (active()) {
                g_storyline_arrival_instruction = selected.instruction;
                g_storyline_arrival = on_arrival;
            }
        }, true);
}

bool start_moving_guide_leg(const field::PathInfo& path, const field::baked_nav::MapGoal& goal)
{
    if (!g_locate_guide_contact || g_observed_guide_entity != goal.entity_id || !context_ok() ||
        goal.map_id != field::current_map_id() || !ui::prefs::autowalk_enabled()) return false;
    if (path.success && !path.next_map_id && !path.required_trap && !path.walk_phases.empty()) {
        start(path, &goal, field::TargetKind::Interact, {}, false);
    } else {
        // A moving contact can invalidate its first snapshot. Start from
        // the verified current stance so the normal owner can replan it.
        Cell at;
        if (!field::baked_nav::player_cell(field::map_handle(), field::player(), at)) return false;
        field::PathInfo stance;
        stance.success = true;
        stance.walk_phases.emplace_back().cells.push_back(at);
        start(stance, &goal, field::TargetKind::Interact, {}, false);
    }
    return following_guide();
}
bool refresh_guide_contact()
{
    if (!g_active || !context_ok() || !following_moving_contact() ||
        field::current_map_id() != g_map) return false;
    if (g_planning) {
        ++g_walk_generation;
        field::baked_nav::cancel_requests();
        g_planning = false;
    }
    g_contact_turn.reset();
    g_retry_at = g_retry_until = 0;
    replan_from_current_position();
    return true;
}
bool start_timed_step(const field::PathInfo& path, std::function<std::optional<bool>(double)> window,
                      std::function<void()> sent)
{
    if(!window || !game::is(game::Id::FF5) || !context_ok() || !ui::prefs::autowalk_enabled() ||
       field::current_map_id()!=397 || !mTimedTileDuration.ptr() || path.step_count!=1 ||
       path.walk_phases.size()!=1 || path.walk_phases.front().cells.size()!=2 || path.next_map_id)return false;
    start(path,nullptr,field::TargetKind::Spot,{},false);
    if(!g_active)return false;
    g_timed_step=TimedStep{std::move(window),std::move(sent),frame::now()+8.,{}};
    return true;
}
bool start_windowed_guide_leg(const field::PathInfo& path, double safe_until)
{
    if (!path.success || path.next_map_id || path.walk_phases.empty() || path.walk_phases.size()>3 ||
        path.step_count < 0 || path.step_count > 16 || !mTimedTileDuration.ptr() ||
        !ui::prefs::autowalk_enabled() || !context_ok() || !controller_ok(field::player()))
        return false;
    int steps=0;
    for (const auto& phase : path.walk_phases) {
        if (phase.cells.empty() || phase.cells.size()>17 || !phase.precision.empty() ||
            phase.manual_displacement_steps || phase.wait_for_npc ||
            phase.vehicle_before!=VehicleAction::None)
            return false;
        steps+=static_cast<int>(phase.cells.size())-1;
    }
    if (steps!=path.step_count) return false;
    const auto& end = path.walk_phases.back();
    if (!path.step_count && !end.arrival_interaction) return false;
    const double deadline = safe_until - .20;
    const double interaction_margin = end.arrival_interaction ? .25 : 0.;
    if (!(frame::now() + interaction_margin < deadline)) return false;
    const bool announce=!(game::is(game::Id::FF6)&&queries::is("FF6.SealedGate.InternalAutowalkLeg"));
    if(!announce&&ref::call<bool>(mIsMoving,field::player()))return false;
    start(path,nullptr,field::TargetKind::Spot,{},false,announce);
    if (!g_active) return false;
    g_crossing_window = CrossingWindow{deadline,path.step_count,interaction_margin};
    return true;
}
void input_updated()
{
    if (queries::is("GameStatePatches.IsInputTransitionBlocked")) return;
    if (!active()) return;
    // Battle commands belong entirely to the game. A result can arrive before
    // the field, its controller or the player pose is restored.
    if (g_battle_pause != BattlePause::None &&
        (g_battle_pause == BattlePause::Fighting || !queries::is("GameStatePatches.IsFieldNavigationReady"))) return;
    if (!input::game_window_focused() || !ui::prefs::autowalk_enabled() || input::suppress_game_input()) {
        cancel(); return;
    }
    using K = input::Key;
    namespace b=input::bindings;
    const bool request_key=b::navigation_request_pressed();
    // While waiting for the player's confirmation, native movement still
    // cancels through the axis hook and opening a menu cancels as usual.
    if (!g_field_action_wait || !g_field_action_wait->manual) {
        const bool review_allowed=input::field_active() && input::interception_enabled();
        bool manual_key=false;
        if(!request_key)for(int i=0;i<int(K::Count);++i)
            if((i<int(K::LeftShift)||i>int(K::RightWindows)) && input::key_pressed(K(i)) &&
                !(review_allowed && b::entity_review_key(K(i)))) {manual_key=true;break;}
        const auto pad_owned = [review_allowed](int physical) {
            return b::navigation_controller_input(physical) || (review_allowed && b::entity_review_controller_input(physical));
        };
        const auto stick_manual = [&pad_owned](float x,float y,int base) {
            return (y>.5f&&!pad_owned(base)) || (y<-.5f&&!pad_owned(base+1))
                 || (x<-.5f&&!pad_owned(base+2)) || (x>.5f&&!pad_owned(base+3));
        };
        bool manual_pad=stick_manual(input::left_stick_x(),input::left_stick_y(),b::kLeftUp)
            || stick_manual(input::right_stick_x(),input::right_stick_y(),b::kRightUp)
            || (input::left_trigger()>.5f&&!pad_owned(b::kLeftTrigger))
            || (input::right_trigger()>.5f&&!pad_owned(b::kRightTrigger));
        for(int i=0;i<input::kButtonCount;++i)manual_pad|=input::button_pressed(i)&&!pad_owned(i);
        if (manual_key || (manual_pad && !request_key)) { cancel(true); return; }
    }
    if (g_vehicle_action != VehicleAction::None && frame::now() >= g_vehicle_deadline) {
        fail_vehicle_handoff();
        return;
    }
    if (g_transition.waiting()) {
        if (g_transition.expired(frame::now())) cancel(true);
        return;
    }
    if (g_rift_slide) {
        if (frame::now() >= g_rift_slide->deadline) { cancel(true); return; }
        if (!context_ok()) return;
        if (field::current_map_id() != g_map) { cancel(); return; }
        auto* player = field::player();
        auto* map = field::map_handle();
        Cell landed;
        if (!map || !controller_ok(player) || ref::call<bool>(mIsMoving,player) ||
            !player_cell(map,player,landed) || landed == g_rift_slide->approach || rift_sand_at(landed)) return;
        // A single sand run can turn and cover several route cells. Take
        // the observed resting tile as the start of the next planned leg.
        g_rift_slide.reset();
        g_retry_at = g_retry_until = 0;
        replan_from_current_position();
    }
    if (g_field_action_wait) {
        if (request_key) return;
        if (g_field_action_wait->deadline > 0 && frame::now() >= g_field_action_wait->deadline) {
            auto instruction = std::move(g_field_action_wait->instruction);
            if (instruction.empty()) cancel(true);
            else finish_arrival(Result::Action, std::move(instruction), true);
            return;
        }
        if (!g_field_action_wait->returned || !context_ok()) return;
        if (!g_field_action_wait->script.empty() && !g_field_action_wait->script_accepted) {
            cancel(true); return;
        }
        if (field::current_map_id() != g_map) { cancel(); return; }
        auto* player = field::player();
        if (!controller_ok(player) || ref::call<bool>(mIsMoving, player)) return;
        if (g_has_goal && game::is(game::Id::FF5) &&
            field::ff5_boko_lap::checkpoint(g_goal->map_id,g_goal->entity_id,g_goal->cell)) {
            // A selected checkpoint is complete once its native contact
            // returns. The lap guide then reads that receipt for its next leg.
            finish_arrival(Result::Arrived,{},true);
            return;
        }
        g_field_action_wait.reset();
        g_replan_needed = false;
        g_retry_at = g_retry_until = 0;
        retry_obstacle();
    }
    if (queries::is("BattleStateHelper.IsInBattle") || menu_state::any_active()
        || queries::is("MessageWindowPatches.IsInDialogue") || queries::is("PuzzleGameState.IsActive")) {
        cancel(); return;
    }
    if (g_interaction) {
        if (!request_key) check_interaction_arrival();
        return;
    }
    if (g_battle_pause == BattlePause::Returning) {
        if (request_key || !context_ok()) return;
        auto* player = field::player();
        if (!controller_ok(player) || ref::call<bool>(mIsMoving, player)) return;
        const int landed_map = field::current_map_id();
        if (landed_map <= 0) return;
        if (!g_keep_destination && actions::defined("GameModule.GuidedWalkReturnedAfterBattle")) {
            // Timed guides can re-evaluate their objective before movement.
            // The field owns input here and the battle prefix has finished.
            cancel();
            actions::run("GameModule.GuidedWalkReturnedAfterBattle");
            return;
        }
        g_map = landed_map;
        g_battle_pause = BattlePause::None;
        g_transition.clear();
        clear_vehicle_handoff();
        g_boundary_deadline = 0;
        g_active = true;
        g_replan_needed = false;
        g_retry_at = g_retry_until = 0;
        retry_obstacle();
    }
    if(g_replan_needed) {
        if(!g_has_goal || field::current_map_id()!=g_map) {cancel();return;}
        if(frame::now()>=g_retry_until) {cancel();ffpr::say(T(L"Autowalk stopped"));return;}
        if(g_planning || frame::now()<g_retry_at || !context_ok())return;
        auto* player=field::player();
        if(!controller_ok(player) || ref::call<bool>(mIsMoving,player))return;
        if (g_factory_displacement && std::exchange(g_factory_displacement->fresh_plan,false))
            field::baked_nav::discard_active_route();
        g_planning=true;
        const auto generation=g_walk_generation;
        field::baked_nav::request_route(*g_goal,g_kind,*g_name,[generation](field::PathInfo path) {
            if(generation!=g_walk_generation || !g_active || !g_planning || !g_replan_needed)return;
            g_planning=false;
            if(!context_ok() || field::current_map_id()!=g_map) {cancel();return;}
            const bool moving_contact = following_moving_contact();
            if (moving_contact && (!path.success || path.walk_phases.empty() || path.next_map_id || path.required_trap)) {
                g_retry_at = frame::now() + kMovingContactRetrySeconds;
                return;
            }
            if(!path.success || path.walk_phases.empty()) {
                cancel();ffpr::say(path.reason.empty()?T(L"No path"):path.reason);return;
            }
            const auto& terminal=path.walk_phases.back();
            const bool waiting=terminal.wait_for_npc;
            // Standing beside the same patrol: keep zero input and retry with
            // a new capture twice a second. No growing queue or repeated speech.
            if(waiting && path.step_count==0) {
                g_retry_at=frame::now()+(moving_contact ? kMovingContactRetrySeconds : .5);
                return;
            }
            g_replan_needed=false;g_retry_at=frame::now()+(moving_contact ? kMovingContactRetrySeconds : .5);
            begin(path,!moving_contact);
        }, g_keep_destination);
        return;
    }
    if (g_planning && !g_active) return; // no native movement while worker plans or input handoff settles
    if (g_interaction_approach && !g_planning && !g_replan_needed) {
        if (request_key) return;
        // The native input getter can be skipped at the end of a move. The regular
        // input tick may service this one planned endpoint once the field is ready.
        auto* player = context_ok() ? field::player() : nullptr;
        if (!player || !controller_ok(player)) {
            if (frame::now() - g_progress_at > 2.) cancel();
            return;
        }
        auto* map = field::map_handle();
        if (!map || field::current_map_id() != g_map) { cancel(); return; }
        Cell at;
        if (ref::call<bool>(mIsMoving, player) || !field::baked_nav::player_cell(map, player, at) ||
            at != *g_interaction_approach) return;
        const auto step = g_route->next(at);
        if (steer_to_moving_contact(map, player, at, &step)) g_interaction_approach.reset();
        else if (step.interaction) begin_interaction_arrival(step, player, at);
        else g_interaction_approach.reset();
        return;
    }
    if (g_vehicle_action == VehicleAction::None && g_boundary_deadline <= frame::now() && (!context_ok() || !controller_ok(field::player()))) {
        if (step_contact_pending()) return;
        if (!g_has_goal || !g_exit_approach || !g_transition.begin(frame::now())) cancel();
    }
}
bool virtual_key(int action, bool up)
{
    if (!virtual_input_active() || g_key_action != action || !context_ok()) return false;
    const auto now = frame::count();
    if (up) return g_key_offered && now == g_key_frame + 1;
    if (now != g_key_frame || g_vehicle_action == VehicleAction::None) return false;
    if (g_key_offered) return true;
    auto* player = field::player();
    auto* map = field::map_handle();
    Cell at;
    if (!map || !controller_ok(player) || field::current_map_id() != g_map ||
        ref::call<bool>(mIsMoving, player) || !field::baked_nav::player_cell(map, player, at) ||
        at != g_vehicle_action_cell) return false;
    const auto source = field::current_vehicle();
    const auto native_key = field::vehicle_world_key();
    if (!source.valid || source.id != g_vehicle_source_id || !native_key ||
        static_cast<int>(*native_key) != action) return false;
    g_key_offered = true;
    return true;
}
bool virtual_input_active()
{
    if (!frame::on_main_thread() || !g_active || g_key_action < 0) return false;
    const auto now = frame::count();
    return now == g_key_frame || now == g_key_frame + 1;
}
}
