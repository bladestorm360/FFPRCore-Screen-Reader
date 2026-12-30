// Native-owner boundary for FF6 story guidance. The rule model and all route
// searches use owned worker snapshots. Native hooks only mark cancellation or
// schedule one readiness continuation; they never wait for guide work.
#include "story_model.h"
#include "zone_eater_roof.h"
#include "owzer_doors.h"
#include "sealed_gate_bridges.h"
#include "sealed_gate_chests.h"
#include "floating_continent_chests.h"
#include "sealed_gate_model.h"
#include "palace_tour.h"
#include "serpent_choices.h"
#include "cid_fishing.h"
#include <algorithm>
#include <iterator>
#include <utility>
#include "../../core/core.h"
#include "../../core/frame.h"
#include "../../core/game.h"
#include "../../core/hooks.h"
#include "../../core/log.h"
#include "../../core/modtext.h"
#include "../../core/say.h"
#include "../../core/system/system.h"
#include "../../core/text.h"
#include "../../core/worker_job.h"
#include "../../core/field/field_internal.h"
#include "../../core/field/scene_events.h"
#include "../../core/field/map_names.h"
#include "../../core/fieldnav/audio_loops.h"
#include "../../core/fieldnav/autowalk.h"
#include "../../core/fieldnav/route_readout.h"
#include "../../core/ui/preferences.h"
#include "../../core/input/input.h"

namespace ffpr::ff6::story {
namespace {
namespace readout = fieldnav::route_readout;
namespace autowalk = fieldnav::autowalk;
namespace fishing = ::ff6::cid_fishing;
readout::Guide guide_readout;
ref::Class kUser{"Last.Management", "UserDataManager",game::kFF6};
ref::Method mParty{kUser,"set_CorpsSlotIndex",1};
ref::Class kSaveManager{"Last.Map","SaveMapManager",game::kFF6};
ref::Class kSaveData{"Last.Map","SaveMapData",game::kFF6};
ref::Class kPartyData{"Last.Map","SaveMapPartyData",game::kFF6};
ref::Method mSaveInstance{kSaveManager,"get_Instance",0};
ref::Field fSaveData{kSaveManager,"<SaveData>k__BackingField"};
ref::Field fOtherParties{kSaveData,"otherPartyDataList"};
ref::Field fPartyMap{kPartyData,"mapId"};
ref::Field fSavedPlayer{kPartyData,"<PlayerEntity>k__BackingField"},fSavedJson{kPartyData,"playerEntity"};
ref::Class kSavedEntity{"Last.Map","SaveEntityData",game::kFF6};
ref::Field fSavedPosition{kSavedEntity,"position"};
using Party=void(*)(void*,int32_t,const void*);
Party o_party=nullptr;
worker_job::Owner g_work;
uint64_t g_context=0;
bool g_active=false,g_refresh=false,g_party_cleanup=false;
bool g_follow_walk=false;
bool g_storyline_route=false;
bool g_palace_tour=false;
bool g_fishing_guide=false;
constexpr int kNarsheLightMap = 320;
bool g_light_guide=false;
uint64_t g_south_figaro_cider_clue_session=0;
std::optional<uint64_t> g_opera_score_offer_session;
std::optional<field::baked_route::Cell> g_walk_endpoint,g_timed_origin;
std::optional<field::baked_route::Cell> g_manual_endpoint;
int g_finish_on_exit=0;
std::vector<int> g_finish_through;
bool g_check_exit=false;
int g_finish_on_scenario=-1;
int g_slot=-1,g_pending_slot=-1,g_count=1;
// FFVI CanPartySwitching reads ScenarioFlag3 slot45. The stored party count
// can remain above one when loading an ordinary map that disables switching.
constexpr size_t kPartySwitching = 2 * 256 + 45;
std::optional<field::baked_nav::MapGoal> g_last_goal;
std::wstring g_repeat_instruction;
unsigned g_repeat_types=0;
field::puzzle_policy::Policy policy(){
    if(g_storyline_route)return {true,true};
    return field::puzzle_policy::navigation_only(ui::prefs::navigation_puzzle_guidance());
}
bool repeat_solution_goal(const field::baked_nav::MapGoal& goal) {
    return (goal.map_id==466&&goal.entity_id==0)||(goal.map_id==386&&goal.entity_id==11)||(goal.map_id==408&&goal.entity_id==34)||
        (goal.map_id==540&&goal.entity_id==2)||(goal.map_id==60&&goal.entity_id==1)||(goal.map_id==41&&goal.entity_id==12)||
        (goal.map_id==50&&(goal.entity_id==11||goal.entity_id==6))||(goal.map_id==52&&goal.entity_id==1)||
        (goal.map_id==48&&goal.entity_id==19)||(goal.map_id==218&&goal.entity_id==5)||(goal.map_id==88&&goal.entity_id==10)||
        (goal.map_id==377&&(goal.entity_id==1||goal.entity_id==2));
}
bool epitaph_repeat_available() {
    // Native tomb/clock/bridge/coral choices own their focus. Repeat only the last
    // published instruction for these exact controls, never a route,
    // snapshot or remembered instruction from another field context.
    return g_active&&policy().allows_mask(g_repeat_types)&&!g_repeat_instruction.empty()&&g_last_goal&&
        repeat_solution_goal(*g_last_goal)&&field::current_map_id()==g_last_goal->map_id&&
        !queries::is("BattleStateHelper.IsInBattle")&&
        (queries::is("MessageChoice.IsOpen")||queries::is("MessageWindowPatches.IsInDialogue"));
}
int river_fork_map() {
    if (!queries::is("MessageChoice.IsOpen") || queries::is("BattleStateHelper.IsInBattle")) return 0;
    const int map = field::current_map_id();
    // The first fork has three options. A two-option window on that map is
    // the boarding confirmation. Only actual river navigation owns a hint.
    if (map == 345 && queries::is("MessageChoice.HasThreeOptions")) return map;
    return map == 347 ? map : 0;
}
std::array<std::optional<field::baked_nav::MapGoal>,3> g_party_goals;
struct RoofPending {
    field::baked_route::Cell start;
    field::baked_nav::GuideTarget target;
    std::vector<field::baked_route::Cell> cells;
    bool armed=false;
};
std::optional<RoofPending> g_roof_pending;
bool g_roof_resume=false;
bool g_owzer_pending=false,g_owzer_armed=false,g_owzer_posted=false;
bool g_owzer_available=false;
struct BridgeObservation {int phase;double at;};
struct BridgePending {
    Plan::BridgeCrossing crossing;
    std::optional<BridgeObservation> previous;
};
std::optional<BridgePending> g_bridge_pending;
int g_route_chest=-1; // explicit Pathfinder request, never set by the Puzzle Guide
int g_floating_chest=0;
bool g_floating_escape_guide=false;
bool g_revisit_chest=false; // open at selection, rather than collected on this route
int g_route_exit=0;
bool g_cave_puzzle=false;
bool g_cave_walk_handoff=false;
bool g_cave_walk_started=false;
bool g_bridge_beacon=false;
bool owns_sealed_route() {
    return g_active&&(g_route_chest>=0||g_route_exit>0||g_cave_puzzle);
}
void announce_cave_walk_start() {
    if(owns_sealed_route()&&g_follow_walk&&!std::exchange(g_cave_walk_started,true))
        ffpr::say(T(L"Autowalk started"));
}
void use_bridge_beacon(bool active) {
    if(std::exchange(g_bridge_beacon,active)!=active)
        fieldnav::audio_loops::set_guide_beacon(active?sealed_gate::bridge_room:0);
}
void cancel_owzer(){g_owzer_pending=g_owzer_armed=false;}
bool owzer_position() {
    field::baked_route::Cell at;
    return field::current_map_id()==445&&field::baked_nav::player_cell(field::map_handle(),field::player(),at)&&
        at==field::baked_route::Cell{1,23,23};
}

// Native SaveMapData.AddOtherPartyData indexes this array by the same zero-based
// corps slot used by SwitchCorps. Read at most three ready records, copy names,
// and discard every native pointer before submitting the guide worker. A missing
// slot is unknown; never invent a parked party or restore a stale mod position.
void capture_parties(Snapshot& snapshot) {
    if(snapshot.map!=318&&snapshot.map!=19)return;
    void* manager=ref::call_static<void*>(mSaveInstance);
    void* saved=ref::rd<void*>(manager,fSaveData);
    void* parties=ref::rd<void*>(saved,fOtherParties);
    const int length=unity::array_length(parties);
    if(length!=3)return;
    for(int i=0;i<3;++i)if(void* row=unity::array_at(parties,i)) {
        auto& party=snapshot.parties[static_cast<size_t>(i)];party.map=ref::rd<int32_t>(row,fPartyMap);
        if(party.map!=snapshot.map)continue;
        if(void* player=ref::rd<void*>(row,fSavedPlayer))party.position=ref::rd<unity::Vec3>(player,fSavedPosition);
        else party.serialized=ref::rd_str_bounded(row,fSavedJson,16384);
    }
}

bool ready() {
    return queries::is("GameStatePatches.IsFieldNavigationReady") &&
        !queries::is("GameStatePatches.IsInputTransitionBlocked") &&
        !queries::is("BattleStateHelper.IsInBattle") && !menu_state::any_active();
}
bool floating_escape_available(int map) {
    using namespace floating_continent;
    return region(map) && ready() && !queries::is("MessageChoice.IsOpen") &&
        field::map_state::ready_scenario_flag(escape_started)==1 &&
        field::map_state::ready_scenario_flag(escape_waiting)==0;
}
bool palace_tour_ready() {
    return ready() && field::map_state::scenario_flag(palace_tour_started)==1 &&
        field::map_state::scenario_flag(palace_tour_ended)==0 && palace_tour_timer_running();
}
void next(bool explicit_request, bool allow_walk = true);
void stop(bool announce);
void release_roof(bool explicit_request);
bool roof_attention();
void schedule_refresh();
void observe_manual_endpoint() {
    if(!owns_sealed_route()||!g_manual_endpoint||!ready())return;
    field::baked_route::Cell at;
    if(field::baked_nav::player_cell(field::map_handle(),field::player(),at)&&at==*g_manual_endpoint) {
        g_manual_endpoint.reset();
        if(g_bridge_pending)fieldnav::audio_loops::set_guide_beacon(sealed_gate::bridge_room);
        g_bridge_pending.reset();
        schedule_refresh();
    }
}
void watch_manual_endpoint(field::baked_route::Cell endpoint) {
    if(g_manual_endpoint&&*g_manual_endpoint==endpoint)return;
    g_manual_endpoint=endpoint;
    const auto context=g_context;
    frame::cancel_label("FF6.SealedGate.Stance");
    frame::every_frame([context,at=frame::now()]() mutable {
        if(context!=g_context||!g_manual_endpoint||!g_active)return false;
        const auto now=frame::now();
        if(now<at)return true;
        at=now+.05;
        observe_manual_endpoint();
        return g_manual_endpoint.has_value();
    },"FF6.SealedGate.Stance",INT_MAX);
}
void forget_walk() {
    g_follow_walk=false;
    g_cave_walk_handoff=false;
    g_cave_walk_started=false;
    g_walk_endpoint.reset();
    g_timed_origin.reset();
    g_manual_endpoint.reset();
    frame::cancel_label("FF6.SealedGate.Stance");
}
bool start_timed_crossing(const field::PathInfo& path,field::baked_route::Cell endpoint,double deadline=0) {
    if(!g_follow_walk||!ui::prefs::autowalk_enabled())return false;
    // The exact published crossing owns only these cells. A collision veto
    // must never request a general route through the timed hazard.
    g_cave_walk_handoff=owns_sealed_route();
    if(deadline) {
        if(!autowalk::start_windowed_guide_leg(path,deadline)) {
            g_cave_walk_handoff=false;
            return false;
        }
        g_timed_origin=path.walk_phases.front().cells.front();
    } else {
        autowalk::start(path,nullptr,field::TargetKind::Spot,{},false,!g_cave_walk_handoff);
        g_timed_origin.reset();
    }
    if(!autowalk::following_guide()) {g_cave_walk_handoff=false;return false;}
    g_walk_endpoint=endpoint;
    announce_cave_walk_start();
    return true;
}
bool start_timed_crossing(const std::vector<field::baked_route::Cell>& cells,double deadline=0,
                          bool collect_west=false) {
    field::PathInfo path;
    path.success=true;path.step_count=static_cast<int>(cells.size())-1;
    path.walk_phases.resize(1);
    path.walk_phases.front().cells=cells;
    if(collect_west) {
        auto& end=path.walk_phases.front();
        end.arrival_direction=2;
        end.arrival_interaction=field::route_progress::InteractionTarget{
            sealed_gate::west_cell,sealed_gate::west_chest,int(field::baked::ObjType::TreasureBox),false,true};
    }
    return start_timed_crossing(path,cells.back(),deadline);
}
void watch_bridge(Plan::BridgeCrossing crossing) {
    const auto start=crossing.cells.front();
    LOGF("[FF6.SealedGate] Watching bridge %d phase %d from (%d,%d) L%d",
         crossing.mode,crossing.phase,start.x,start.y,start.layer);
    g_bridge_pending=BridgePending{std::move(crossing),{}};
    fieldnav::audio_loops::set_guide_beacon(sealed_gate::bridge_room);
    frame::cancel_label("FF6.SealedGate.Phase");
    frame::every_frame([context=g_context,next_sample=frame::now()]() mutable {
        if(context!=g_context||!g_bridge_pending||!owns_sealed_route())return false;
        const auto now=frame::now();
        if(now<next_sample)return true;
        next_sample=now+.05;
        auto& pending=*g_bridge_pending;
        int mode=0,phase=-1;
        if(!roof_attention()||!sealed_bridge_phase(mode,phase)||mode!=pending.crossing.mode) {
            if(pending.previous&&pending.previous->phase==pending.crossing.phase)
                fieldnav::audio_loops::set_guide_beacon(sealed_gate::bridge_room);
            pending.previous.reset();
            return true;
        }
        // A matching phase can open again after a missed window. A first or
        // interrupted observation can't date the opening already in progress.
        // The last closed sample gives a conservative start for the native
        // three-second window and leaves the movement owner's safety margin.
        const auto previous=std::exchange(pending.previous,BridgeObservation{phase,now});
        if(!previous)LOGF("[FF6.SealedGate] Observed active bridge %d phase %d",mode,phase);
        if(previous&&previous->phase==pending.crossing.phase&&phase!=previous->phase)
            fieldnav::audio_loops::set_guide_beacon(sealed_gate::bridge_room);
        if(!previous||previous->phase==phase||phase!=pending.crossing.phase||now-previous->at>.25||
            autowalk::following_guide())return true;
        const auto& leg=pending.crossing;
        field::baked_route::Cell at;
        if(!field::baked_nav::player_cell(field::map_handle(),field::player(),at)||at!=leg.cells.front())return true;
        LOGF("[FF6.SealedGate] Open bridge %d phase %d, %s",mode,phase,g_follow_walk?"Autowalk":"directions");
        const double safe_until=previous->at+3.;
        fieldnav::audio_loops::set_guide_beacon(sealed_gate::bridge_room,leg.cells,safe_until);
        if(g_follow_walk) {
            if(!start_timed_crossing(leg.cells,safe_until,leg.collect_west))
                LOGF("[FF6.SealedGate] Autowalk could not take bridge %d phase %d in this window",mode,phase);
        }
        else {
            watch_manual_endpoint(leg.cells.back());
            ffpr::say(leg.cue_directions.empty()?T(L"Go now."):T(L"Go now.")+L" "+leg.cue_directions,true);
        }
        return true;
    },"FF6.SealedGate.Phase",INT_MAX);
}
void retire_preview() {
    if(g_last_goal)field::baked_nav::clear_preview_destination(*g_last_goal);
    g_last_goal.reset();
}
void complete_guide() {
    const bool cave_walk=g_cave_walk_started;
    const bool cave_exit=g_route_exit>0;
    if(cave_exit)field::baked_nav::clear_pending();
    stop(false);
    if(cave_walk||!cave_exit)ffpr::say(T(cave_walk?L"Arrived":L"Puzzle guide finished"),false);
}
// One native event may produce several ready callbacks. Coalesce that pending
// observation, not speech text. A new explicit guide request always speaks.
void schedule_refresh() {
    if(g_refresh)return;
    g_refresh=true;
    frame::every_frame([] {
        if(!g_refresh)return false;
        if(!ready())return true;
        g_refresh=false;
        if(g_floating_escape_guide&&!floating_escape_available(field::current_map_id())) {
            stop(false);
            return false;
        }
        if(g_light_guide && field::current_map_id()!=kNarsheLightMap) {
            fieldnav::audio_loops::set_guide_beacon(0);
            g_light_guide=false;
        }
        if(g_party_cleanup) {
            g_party_cleanup=false;
            field::baked_nav::clear_pending(true);
            field::baked_nav::invalidate();
            field::scanner::invalidate_map();
            actions::run("Autowalk.Cancel");
            actions::run("NavigationTargetTracker.Clear");
            ffpr::fieldnav::audio_loops::stop_all();
            ffpr::fieldnav::audio_loops::start_if_enabled();
        }
        if(g_check_exit) {
            g_check_exit=false;
            const int arrived=field::current_map_id();
            const bool completed=g_finish_on_exit>0&&arrived==g_finish_on_exit;
            // A long return can pass normal playable floors. Preserve only
            // explicitly reviewed continuations; every older immediate-exit
            // guide retains its wrong-exit cancellation behavior.
            if(completed||std::find(g_finish_through.begin(),g_finish_through.end(),arrived)==g_finish_through.end()) {
                g_finish_on_exit=0;g_finish_through.clear();
            }
            if(completed) {
                complete_guide();
                return false;
            }
        }
        const auto flags=field::map_state::snapshot();
        // Native persistent receipts (Opera177, Dreamscape train449) survive
        // their battle/scene boundaries. Reuse this
        // existing ready-state snapshot; add no native read, hook or callback.
        if(g_finish_on_scenario>=0&&g_finish_on_scenario<1024&&
           flags.scenario[static_cast<size_t>(g_finish_on_scenario)]==1) {
            complete_guide();return false;
        }
        g_count=flags.global[5].value_or(1);
        if(g_count>1&&g_pending_slot>=0&&g_pending_slot<3&&g_pending_slot!=g_slot) {
            if(g_slot>=0&&g_slot<3)g_party_goals[static_cast<size_t>(g_slot)]=std::move(g_last_goal);
            g_slot=g_pending_slot;
            g_last_goal=std::move(g_party_goals[static_cast<size_t>(g_slot)]);
            if(flags.scenario[kPartySwitching]==1)
                ffpr::say(TF(L"Party {0}",{text::num(g_slot+1)}),false);
        }
        g_pending_slot=-1;
        if(g_roof_resume) {
            g_roof_resume=false;
            if(g_active&&g_roof_pending&&g_roof_pending->armed)release_roof(false);
            return false;
        }
        if(g_active&&(g_follow_walk||g_light_guide||owns_sealed_route()||g_palace_tour||g_fishing_guide||g_floating_chest)&&!autowalk::following_guide()&&
           !g_roof_pending&&!g_bridge_pending&&!g_owzer_pending)next(false);
        // The shared readout handles eligible route continuations. Defense
        // and timed crossings keep their own native alert producers.
        return false;
    },"FF6.StoryGuide.Ready",INT_MAX);
}
void stop(bool announce) {
    if(g_follow_walk&&autowalk::following_guide())autowalk::cancel();
    forget_walk();
    use_bridge_beacon(false);
    if (std::exchange(g_light_guide,false)) fieldnav::audio_loops::set_guide_beacon(0);
    guide_readout.cancel();
    g_active=false;++g_context;g_work.cancel();retire_preview();
    g_palace_tour=false;
    g_fishing_guide=false;
    fishing::cancel_contact();
    g_bridge_pending.reset();
    frame::cancel_label("FF6.SealedGate.Phase");
    g_route_chest=-1;
    if(g_floating_chest)field::baked_nav::clear_pending();
    g_floating_chest=0;
    g_floating_escape_guide=false;
    g_revisit_chest=false;
    g_route_exit=0;
    g_cave_puzzle=false;
    g_repeat_instruction.clear();
    g_repeat_types=0;
    cancel_owzer();
    g_roof_pending.reset();g_roof_resume=false;
    g_finish_on_exit=0;g_finish_through.clear();g_check_exit=false;g_finish_on_scenario=-1;
    for(auto& goal:g_party_goals)goal.reset();
    if(announce)ffpr::say(T(L"Puzzle guide stopped"),true);
}
bool roof_position(field::baked_route::Cell& out) {
    return field::current_map_id()==504&&field::baked_nav::player_cell(field::map_handle(),field::player(),out);
}
// Compare physical steps, never speech text. A changed native path needs a new
// preview; the short timed cue must never release different memorized directions.
bool roof_cells(const field::PathInfo& path,std::vector<field::baked_route::Cell>& out) {
    if(!path.success||path.walk_phases.empty()||path.walk_phases.size()>3)return false;
    for(const auto& phase:path.walk_phases) {
        if(phase.manual_after||phase.wait_for_npc||!phase.precision.empty()||!phase.action_before.empty()||!phase.action_after.empty()||
           phase.vehicle_before!=field::route_progress::VehicleAction::None||phase.manual_displacement_steps)return false;
        for(const auto& cell:phase.cells) {
            if(cell.layer!=1)return false;
            if(!out.empty()&&out.back()==cell)continue;
            if(out.size()>=128||(!out.empty()&&std::abs(out.back().x-cell.x)+std::abs(out.back().y-cell.y)!=1))return false;
            out.push_back(cell);
        }
    }
    return out.size()>1;
}
void roof_wait(bool interrupt) {ffpr::say(T(L"Wait here for Go now."),interrupt);}
void roof_changed(bool interrupt) {
    g_roof_pending.reset();g_roof_resume=false;
    ffpr::say(T(L"Your position changed."),interrupt);
    if(g_follow_walk)schedule_refresh();
}
bool roof_attention() {
    return input::game_window_focused()&&!queries::is("ModMenu.IsOpen")&&!queries::is("ReviewBuffer.IsActive")&&
        !queries::is("TextInputWindow.IsOpen")&&!queries::is("ConfirmationDialog.IsOpen");
}
void release_roof(bool explicit_request) {
    if(!g_active||!g_roof_pending||!g_roof_pending->armed||!ready()||!ui::prefs::navigation_puzzle_guidance())return;
    if(!roof_attention()){g_roof_pending->armed=false;g_roof_resume=false;return;}
    field::baked_route::Cell at;
    if(!roof_position(at)||!(at==g_roof_pending->start)){roof_changed(explicit_request);return;}
    Snapshot timing;timing.map=504;capture_roof_timer(timing);
    if(!timing.roof_seconds) {
        if(explicit_request)ffpr::say(T(L"Roof timing is not ready. Wait in a safe area."),true);
        return;
    }
    if(!roof_fresh(timing)) {if(explicit_request)roof_wait(true);return;}
    const auto expected=*g_roof_pending;
    const auto context=++g_context;g_work.cancel();const double requested=frame::now();
    field::baked_nav::request_guidance({expected.target},[context,expected,explicit_request,requested](field::PathInfo path) {
        if(context!=g_context||!g_active||!ready()||!g_roof_pending||!ui::prefs::navigation_puzzle_guidance())return;
        const auto discard=[&] {field::baked_nav::clear_preview_destination(expected.target.goal);field::baked_nav::invalidate();};
        if(!roof_attention()){discard();g_roof_pending->armed=false;g_roof_resume=false;return;}
        field::baked_route::Cell here;
        if(!roof_position(here)||!(here==expected.start)){discard();roof_changed(true);return;}
        std::vector<field::baked_route::Cell> current;
        if(!roof_cells(path,current)||current!=expected.cells) {
            discard();g_roof_pending.reset();
            // Changed geometry is not a failure to memorize. Rebuild the route
            // through the normal explicit-preview path before another Go cue.
            next(true);return;
        }
        Snapshot now;now.map=504;capture_roof_timer(now);
        if(!roof_fresh(now)){discard();if(explicit_request)roof_wait(true);return;}
        g_last_goal=expected.target.goal;g_roof_pending.reset();g_roof_resume=false;
        if(start_timed_crossing(path,current.back(),frame::now()+*now.roof_seconds))return;
        ffpr::say(T(L"Go now."),true,{speech::Feature::Directions,requested,requested});
    });
}
void next(bool explicit_request, bool allow_walk) {
    if(g_route_chest<0&&g_route_exit==0&&!g_floating_chest&&!policy().any()){stop(false);if(explicit_request)ffpr::say(T(L"Puzzle guidance is off"),true);return;}
    if(g_floating_chest&&ready()&&!floating_continent::region(field::current_map_id())) {
        stop(false);return;
    }
    if((g_route_chest>=0||g_route_exit>0)&&(!ready()||!sealed_gate::cave_room(field::current_map_id()))) {
        stop(false);return;
    }
    // A guide can first be requested while a native choice owns input. Arm
    // the next field leg without sending input to the choice itself.
    const auto walk_after_choice = [explicit_request, allow_walk] {
        return (explicit_request ? allow_walk : (g_active && g_follow_walk)) && ui::prefs::autowalk_enabled();
    };
    if (const int map = river_fork_map()) {
        if (!explicit_request) return;
        // Only an explicit request reads the journey bit. The popup keeps
        // the cursor, and no field work starts until native control returns.
        const auto completed = field::map_state::scenario_flag(50);
        const bool continue_walk = walk_after_choice();
        stop(false);
        if (completed == 0) {g_active = true; g_follow_walk = continue_walk; g_finish_on_scenario = 50;}
        ffpr::say(T(map == 347 ? L"Lethe second fork choice" : L"Lethe first fork choice"), true);
        return;
    }
    if(serpent::choice_available()) {
        auto instruction=serpent::choice_instruction();
        if(ui::prefs::navigation_puzzle_guidance()) {
            const bool continue_walk=walk_after_choice();stop(false);
            g_active=true;g_follow_walk=continue_walk;
        }
        if(!instruction.empty())ffpr::say(instruction,explicit_request);
        return;
    }
    if(epitaph_repeat_available()) {ffpr::say(g_repeat_instruction,explicit_request);return;}
    if(explicit_request&&ready()) {
        g_follow_walk=allow_walk&&ui::prefs::autowalk_enabled();
        if(g_follow_walk&&autowalk::following_guide()) {
            if(g_fishing_guide) autowalk::refresh_guide_contact();
            return;
        }
    }
    if(g_active&&g_bridge_pending) {
        field::baked_route::Cell at;
        if(roof_attention()&&field::current_map_id()==407&&
            field::baked_nav::player_cell(field::map_handle(),field::player(),at)&&
            !g_bridge_pending->crossing.cells.empty()&&at==g_bridge_pending->crossing.cells.front()) {
            if(!explicit_request)return;
            if(g_follow_walk)announce_cave_walk_start();
            else ffpr::say(T(L"Wait here for Go now."),true);
            return;
        }
        g_bridge_pending.reset();
    }
    if(g_active&&g_owzer_pending) {
        if(ready()&&roof_attention()&&owzer_position()) {
            g_owzer_armed=true;ffpr::say(T(L"Wait here for Go now."),explicit_request);return;
        }
        cancel_owzer();
    }
    if(g_active&&g_roof_pending) {
        // Readiness can be confirmed while the native ceiling animation owns
        // input. Change only the mod's pending intent; observe no native actor.
        if(!ready()){g_roof_pending->armed=true;roof_wait(explicit_request);return;}
        field::baked_route::Cell at;
        if(roof_position(at)&&at==g_roof_pending->start) {
            g_roof_pending->armed=true;release_roof(explicit_request);return;
        }
        g_roof_pending.reset();g_roof_resume=false;
    }
    if(!ready())return;
    const double requested_at=frame::now();
    const int map=field::current_map_id();
    const bool floating_puzzle=!g_storyline_route&&!g_floating_chest&&floating_continent::region(map);
    if((floating_puzzle||g_floating_escape_guide)&&!floating_escape_available(map)) {
        stop(false);
        return;
    }
    const bool palace=palace_tour_map(map);
    if(g_palace_tour&&!palace) {
        stop(false);
        if(!explicit_request)return;
        g_follow_walk=allow_walk&&ui::prefs::autowalk_enabled();
    }
    g_cave_puzzle=sealed_gate::cave_room(map);
    if(!supported_map(map)){stop(false);return;}
    if(!data::game_data_ready()||!field::baked_nav::prepared()) {
        if(explicit_request)ffpr::say(T(L"Navigation data is loading"));return;
    }
    use_bridge_beacon(map==sealed_gate::bridge_room);
    const bool light = map == kNarsheLightMap;
    if (light || g_light_guide) fieldnav::audio_loops::set_guide_beacon(light ? map : 0);
    g_light_guide = light;
    g_repeat_instruction.clear();
    const bool starting=!g_active;
    Snapshot snapshot=capture_snapshot();
    if(palace&&!snapshot.palace_tour_timer) {
        stop(false);
        return;
    }
    g_palace_tour=palace;
    g_floating_escape_guide=floating_puzzle;
    if(starting&&g_route_chest>=0)
        g_revisit_chest=snapshot.flags.treasure[g_route_chest]==1;
    if(snapshot.flags.global[4]&&*snapshot.flags.global[4]>=0&&*snapshot.flags.global[4]<3)g_slot=*snapshot.flags.global[4];
    g_count=snapshot.flags.global[5].value_or(1);
    g_active=true;const auto context=++g_context;g_work.cancel();
    const auto resume=[] {if(g_active)next(false);};
    const auto readout_token=guide_readout.begin(resume);
    const auto epoch=g_work.epoch();const auto generation=epoch->load();
    snapshot.cancelled=[epoch,generation]{return epoch->load()!=generation;};
    const int chest=g_route_chest;
    const int floating_chest=g_floating_chest;
    const int exit=g_route_exit;
    const bool revisit=g_revisit_chest;
    const auto planning=[chest,floating_chest,exit,revisit](const Snapshot& state) {
        if(floating_chest)return plan_floating_continent_chest(state,floating_chest);
        if(chest>=0)return sealed_gate_chest_plan(state,chest,revisit);
        return exit>0 ? sealed_gate_exit_plan(state,exit) : plan(state);
    };
    worker_job::start(g_work,std::move(snapshot),planning,[context,explicit_request,requested_at,starting,readout_token,resume,chest,floating_chest,exit,revisit](Plan result) {
        if(!readout::current(readout_token)||context!=g_context||!g_active||!ready()||result.map!=field::current_map_id()||!policy().allows_mask(result.puzzle_types))return;
        if(g_palace_tour&&!palace_tour_timer_running()){stop(false);return;}
        if(!result.supported||result.finished) {
            if(g_palace_tour&&result.finished){complete_guide();return;}
            if(chest>=0&&result.finished) {
                field::baked_nav::clear_pending();
                if(g_cave_walk_started){complete_guide();return;}
            }
            stop(false);
            if((explicit_request||revisit)&&!result.note.empty())ffpr::say(result.note,explicit_request);
            return;
        }
        // The timed guide hands off at the edge. Only Storyline follows the
        // native departure through the subsequent scenes.
        g_finish_on_exit=g_floating_escape_guide?0:result.finish_on_exit;
        if(g_floating_escape_guide)g_finish_through.clear();
        else g_finish_through=std::move(result.finish_through);
        g_finish_on_scenario=g_floating_escape_guide?-1:result.finish_on_scenario;
        g_fishing_guide=!g_storyline_route && result.map>=190 && result.map<=fishing::beach &&
            result.targets.size()==1 &&
            fishing::is_contact(result.targets.front().goal.map_id,result.targets.front().goal.entity_id);
        const bool contact_here = g_fishing_guide && result.map==result.targets.front().goal.map_id;
        const bool armed_contact = contact_here &&
            fishing::arm_contact(result.map,result.targets.front().goal.entity_id);
        if(!armed_contact) fishing::cancel_contact();
        std::wstring prefix;
        if(chest<0&&!floating_chest&&exit==0&&starting&&ui::prefs::puzzle_guide_verbose()&&(!result.bridge||!result.bridge->immediate)) {
            prefix=TF(L"Puzzle guide: {0}",{field::baked_nav::map_name_of(result.map)})+L". ";
            if(!result.introduction.empty())prefix+=result.introduction+L" ";
        }
        if(result.bridge) {
            retire_preview();g_bridge_pending.reset();
            field::baked_route::Cell at;
            if(!roof_attention()||
                result.bridge->cells.empty()||
                (result.bridge->cells.size()==1&&!result.bridge->collect_west)||
                result.bridge->cells.size()>7||!field::baked_nav::player_cell(field::map_handle(),field::player(),at)||
                !(at==result.bridge->cells.front())) {
                ffpr::say(T(L"Story guidance is waiting for current game state."),explicit_request);return;
            }
            if(result.bridge->immediate&&result.bridge->phase>=0) {
                int mode=0,phase=-1;
                if(!sealed_bridge_phase(mode,phase)||mode!=result.bridge->mode||phase!=result.bridge->phase)return;
            }
            const bool cave=owns_sealed_route();
            if(result.bridge->immediate||result.bridge->phase<0) {
                if(start_timed_crossing(result.bridge->cells,0,result.bridge->collect_west))return;
                if(cave&&!g_follow_walk&&result.bridge->cells.size()>1)
                    watch_manual_endpoint(result.bridge->cells.back());
            }
            if(!result.bridge->immediate&&result.bridge->phase>=0) {
                watch_bridge(std::move(*result.bridge));
                if(g_follow_walk){announce_cave_walk_start();return;}
            }
            ffpr::say(prefix+result.note,explicit_request,{speech::Feature::Directions,requested_at,requested_at});return;
        }
        if(result.targets.empty()) {
            retire_preview();
            if(result.owzer_door_wait) {
                cancel_owzer();
                if(!g_owzer_available||!roof_attention()||!owzer_position()) {
                    ffpr::say(T(L"Story guidance is waiting for current game state."),explicit_request);return;
                }
                g_owzer_pending=true;
                g_owzer_armed=true;
                if(g_follow_walk){roof_wait(false);return;}
            }
            if(!result.note.empty())ffpr::say(prefix+result.note,explicit_request,
                {speech::Feature::Directions,requested_at,requested_at});
            return;
        }
        // A release script can make the plate just left eligible again. Keep
        // the still-pending objective across that native refresh, or guidance
        // would send the same party straight back to the old plate.
        if(g_last_goal&&!result.defense) {
            const auto same=[&](const field::baked_nav::GuideTarget& target) {
                const auto& goal=target.goal;
                return goal.map_id==g_last_goal->map_id &&
                    (goal.entity_id>=0 ? goal.entity_id==g_last_goal->entity_id&&goal.raw_name==g_last_goal->raw_name : goal.cell==g_last_goal->cell);
            };
            const auto pending=std::find_if(result.targets.begin(),result.targets.end(),same);
            if(pending!=result.targets.end())std::rotate(result.targets.begin(),pending,std::next(pending));
        }
        // The roof preview must describe the complete memorized crossing
        // before its separate native Go cue releases that exact path.
        if(!result.roof_timed)
            for(auto& target:result.targets)target.goal.spoken_leg_limit=readout::leg_limit();
        auto goals=std::make_shared<std::vector<field::baked_nav::GuideTarget>>(result.targets);
        field::baked_nav::request_guidance(std::move(result.targets),[context,explicit_request,requested_at,types=result.puzzle_types,prefix=std::move(prefix),goals,hold_note=std::move(result.hold_note),roof_timed=result.roof_timed,roof_start=result.roof_start,readout_token,resume,armed_contact](field::PathInfo path) {
            if(!readout::current(readout_token)||context!=g_context||!g_active||!ready()||!policy().allows_mask(types))return;
            if(g_palace_tour&&!palace_tour_timer_running()){stop(false);return;}
            if(armed_contact) {
                // The native interaction may start while the first route
                // is still on the worker. Retire that old result.
                if(!fishing::contact_armed()) return;
                if (g_follow_walk && goals->size() == 1 &&
                    autowalk::start_moving_guide_leg(path, goals->front().goal)) {
                    g_last_goal = goals->front().goal;
                    g_walk_endpoint.reset();
                    g_timed_origin.reset();
                    guide_readout.cancel();
                    return;
                }
            }
            if(roof_timed) {
                guide_readout.cancel();
                const auto discard=[&] {
                    retire_preview();for(const auto& goal:*goals)field::baked_nav::clear_preview_destination(goal.goal);
                    field::baked_nav::invalidate();
                };
                if(!roof_attention()){discard();return;}
                field::baked_route::Cell here;std::vector<field::baked_route::Cell> cells;
                if(!roof_position(here)||!(here==roof_start)){discard();roof_changed(true);return;}
                if(path.guidance_index>=0&&path.guidance_index<static_cast<int>(goals->size())&&roof_cells(path,cells)) {
                    RoofPending pending;pending.start=here;pending.target=(*goals)[static_cast<size_t>(path.guidance_index)];pending.cells=std::move(cells);
                    // A spoken preview waits for the next native cycle, so
                    // its directions can be heard before the movement cue.
                    pending.armed=true;
                    discard();
                    g_roof_pending=std::move(pending);
                    if(g_follow_walk){release_roof(false);return;}
                    ffpr::say(TF(L"Next safe area: {0}. Wait for Go now.",{path.description}),explicit_request,
                        {speech::Feature::Directions,requested_at,requested_at});return;
                }
                discard();
                ffpr::say(!path.reason.empty()?path.reason:T(L"Story guidance is waiting for current game state."),explicit_request,
                    {speech::Feature::Directions,requested_at,requested_at});return;
            }
            if(!path.success&&!hold_note.empty()) {
                retire_preview();
                ffpr::say(prefix+hold_note,explicit_request,{speech::Feature::Directions,requested_at,requested_at});
                return;
            }
            if(path.guidance_index>=0&&path.guidance_index<static_cast<int>(goals->size())) {
                const auto& chosen=(*goals)[static_cast<size_t>(path.guidance_index)];
                g_last_goal=chosen.goal;
                const auto& instruction=chosen.instruction;
                if(owns_sealed_route()&&path.success&&!path.walk_phases.empty()) {
                    auto& end=path.walk_phases.back();
                    if(auto& interaction=end.arrival_interaction;
                        interaction&&chosen.goal.map_id==408&&interaction->object_type==int(field::baked::ObjType::Entity)&&
                        (interaction->entity_id==69||interaction->entity_id==65||interaction->entity_id==60||
                         interaction->entity_id==38||interaction->entity_id==36))
                        interaction->puzzle_action=true;
                    const bool needs_input=end.manual_after||end.arrival_interaction.has_value();
                    const bool at_opened_chest=g_route_chest>=0&&g_revisit_chest&&
                        chosen.goal.map_id==field::current_map_id()&&!path.next_map_id&&
                        !needs_input&&!path.npc_approach&&path.blocking_party<0;
                    if(!end.cells.empty()&&g_follow_walk&&ui::prefs::autowalk_enabled()&&
                        (path.step_count>0||end.arrival_interaction||at_opened_chest)) {
                        // Stop at the exact native handoff. The cave owner
                        // selects the next leg from the ready room or receipt.
                        const bool at_chest=at_opened_chest||(end.arrival_interaction&&
                            end.arrival_interaction->object_type==int(field::baked::ObjType::TreasureBox));
                        g_cave_walk_handoff=!at_chest;
                        autowalk::start(path,nullptr,chosen.kind,{},false,!g_cave_walk_started);
                        if(autowalk::following_guide()) {
                            g_walk_endpoint=end.cells.back();
                            g_timed_origin.reset();
                            g_cave_walk_started=true;
                            return;
                        }
                        g_cave_walk_handoff=false;
                    }
                    if(!g_follow_walk&&!needs_input&&!at_opened_chest&&!path.next_map_id&&path.step_count>0&&!end.cells.empty())
                        watch_manual_endpoint(end.cells.back());
                }
                if (g_light_guide && chosen.goal.avoid_other_events && path.success && path.walk_phases.size()==1)
                    fieldnav::audio_loops::set_guide_beacon(kNarsheLightMap,path.walk_phases.front().cells);
                if(path.success&&repeat_solution_goal(*g_last_goal)&&instruction.size()<=512)
                    {g_repeat_instruction=instruction;g_repeat_types=types;}
                const bool score_here=field::current_map_id()==113 && chosen.goal.map_id==113 &&
                    chosen.goal.entity_id==1 && chosen.goal.raw_name==L"台本";
                if (score_here && g_follow_walk && ui::prefs::autowalk_enabled() && path.success &&
                    !path.next_map_id && !path.walk_phases.empty()) {
                    auto& end=path.walk_phases.back();
                    if (end.arrival_interaction && end.arrival_interaction->entity_id==1 && !end.cells.empty()) {
                        // Keep the facing and release native input at the score.
                        // No interaction or replanning can confirm it for the player.
                        end.arrival_interaction.reset();
                        end.manual_after=false;
                        autowalk::start(path,nullptr,field::TargetKind::Spot,{},false);
                        if (autowalk::following_guide()) {
                            g_walk_endpoint=end.cells.back();
                            g_timed_origin.reset();
                            guide_readout.cancel();
                            return;
                        }
                    }
                }
                if(!score_here&&g_follow_walk&&ui::prefs::autowalk_enabled()&&
                    (explicit_request||path.step_count>0)&&
                    autowalk::start_guide_leg(path,chosen.goal,chosen.kind,!g_light_guide||explicit_request)) {
                    const auto& end=path.walk_phases.back();
                    if(!path.next_map_id&&!end.manual_after&&!end.arrival_interaction&&!end.cells.empty()&&end.cells.back()==chosen.goal.cell)
                        g_walk_endpoint=end.cells.back();
                    else g_walk_endpoint.reset();
                    g_timed_origin.reset();
                    guide_readout.cancel();
                    if(!path.defense_warning.empty())ffpr::say(path.defense_warning,false);
                    if(!instruction.empty())ffpr::say(instruction,false);
                    return;
                }
            }
            auto line=path.defense_warning;
            const auto append=[&](const std::wstring& text){if(text.empty())return;if(!line.empty())line+=L" ";line+=text;};
            append(prefix);
            if(path.success){append(owns_sealed_route()&&!path.full_description.empty()?path.full_description:path.description);append(path.guidance);}
            else append(!path.reason.empty()?path.reason:T(L"No path to the next step"));
            const speech::Timing timing{speech::Feature::Directions,requested_at,requested_at};
            if(ui::prefs::mod_warnings_enabled()&&!path.warning.empty())ffpr::say_sequence({path.warning,std::move(line)},explicit_request,timing);
            else ffpr::say(line,explicit_request,timing);
            readout::follow(path,readout_token,resume);
        },result.anticipated_release?&*result.anticipated_release:nullptr,result.defense?&*result.defense:nullptr);
    },background::Lane::Navigation);
}
void d_party(void* self,int32_t slot,const void* mi) {
    // This producer may run inside a map/battle continuation. Only epochs and
    // flags change before the original; all cleanup/readout waits for readiness.
    hooks::guarded("FF6.StoryGuide.PartyChanging",[] {
        ++g_context;g_work.interrupt();events::fire(events::Kind::PartyChanging);
    });
    o_party(self,slot,mi);
    hooks::guarded("FF6.StoryGuide.PartyChanged",[slot] {
        g_party_cleanup=true;g_pending_slot=slot;schedule_refresh();
    });
}
int install() {
    actions::define("GameModule.PuzzleGuidePolicyChanged",[]{stop(false);});
    actions::define("GameModule.PuzzleGuide",[]{hooks::guarded("FF6.StoryGuide.Next",[]{
        if(g_storyline_route||g_route_chest>=0||g_floating_chest)stop(false);
        g_storyline_route=false;next(true);
    });});
    actions::define("GameModule.StorylineRoute",[]{hooks::guarded("FF6.StoryGuide.StorylineRoute",[]{
        if(!g_storyline_route)stop(false);
        g_storyline_route=true;next(true,false);
    });});
    actions::define("GameModule.StorylineWalk",[]{hooks::guarded("FF6.StoryGuide.StorylineWalk",[]{
        if(!g_storyline_route)stop(false);
        g_storyline_route=true;next(true);
    });});
    actions::define("GameModule.StopPuzzleGuide",[]{stop(true);});
    queries::define("FF6.CidFishing.OwnsLanding",[]{
        return g_active&&g_follow_walk&&g_fishing_guide&&g_last_goal&&
            field::current_map_id()==g_last_goal->map_id&&
            fishing::is_contact(g_last_goal->map_id,g_last_goal->entity_id);
    });
    actions::define("FF6.CidFishing.Landed",[]{next(false);});
    actions::define("GameModule.GuidedWalkArrived",[]{
        if(!g_follow_walk||!g_walk_endpoint)return;
        const auto endpoint=std::exchange(g_walk_endpoint,std::nullopt);
        const auto origin=std::exchange(g_timed_origin,std::nullopt);
        field::baked_route::Cell at;
        if(!ready()||!field::baked_nav::player_cell(field::map_handle(),field::player(),at)||
           (at!=*endpoint&&(!origin||at!=*origin)))return;
        // The walker has already spoken arrival at a stable chest contact.
        // Retire that route so a later manual pickup cannot speak it again.
        if(g_route_chest>=0&&!g_cave_walk_handoff) {
            field::baked_nav::clear_pending();
            stop(false);
            return;
        }
        if(g_bridge_pending) {
            if(at!=*endpoint)return; // Native input declined this window. Keep watching.
            fieldnav::audio_loops::set_guide_beacon(sealed_gate::bridge_room);
            g_bridge_pending.reset();
        }
        if (g_last_goal && field::current_map_id()==113 && g_last_goal->map_id==113 &&
            g_last_goal->entity_id==1 && g_last_goal->raw_name==L"台本") {
            g_opera_score_offer_session=system::main_game_generation();
            stop(false);
            ffpr::say(T(L"You can read the score here. Start Autowalk again when ready."),false);
            return;
        }
        schedule_refresh();
    });
    actions::define("GameModule.GuidedWalkCancelled",[]{stop(false);});
    actions::define("GameModule.PuzzleGuideMove",[]{observe_manual_endpoint();});
    actions::define("FF6.StoryGuide.SelectionChanged",[]{if(g_route_chest>=0||g_route_exit>0||g_floating_chest)stop(false);});
    actions::define("GameModule.AutowalkDisabled",[]{
        forget_walk();
        if(owns_sealed_route()) {
            g_bridge_pending.reset();
            schedule_refresh();
            return;
        }
        if(g_roof_pending)g_roof_pending->armed=false;
        g_owzer_armed=false;
    });
    actions::define("GameModule.FieldStateChanged",[]{
        if(g_active){
            if(g_light_guide)fieldnav::audio_loops::set_guide_beacon(kNarsheLightMap);
            if(owns_sealed_route()) {
                if(g_bridge_beacon)fieldnav::audio_loops::set_guide_beacon(sealed_gate::bridge_room);
                g_bridge_pending.reset();
                g_manual_endpoint.reset();
            }
            ++g_context;g_work.interrupt();schedule_refresh();
        }
    });
    actions::define("FF6.SouthFigaroCiderClue",[]{
        const auto session=system::main_game_generation();
        if(g_south_figaro_cider_clue_session==session)return;
        g_south_figaro_cider_clue_session=session;
        if(g_active){++g_context;g_work.interrupt();schedule_refresh();}
    });
    queries::define("GameModule.HasPuzzleGuide",[]{
        if(river_fork_map()!=0||serpent::choice_available())return true;
        const int map=field::current_map_id();
        if(palace_tour_map(map))return palace_tour_ready();
        if(floating_continent::region(map))return floating_escape_available(map);
        return supported_map(map);
    });
    queries::define("GameModule.PuzzleGuideActive",[]{return g_active;});
    queries::define("FF6.SealedGate.RouteActive",[]{return owns_sealed_route();});
    queries::define("FF6.FloatingContinent.ChestRouteActive",[]{return g_floating_chest!=0;});
    queries::define("FF6.SealedGate.InternalAutowalkLeg",[]{return owns_sealed_route()&&g_cave_walk_handoff;});
    queries::define("GameModule.PuzzleGuideRepeatDuringEvent",[]{return !g_storyline_route&&epitaph_repeat_available();});
    queries::define("GameModule.PuzzleGuideReadyDuringEvent",[]{return river_fork_map()!=0||serpent::choice_available()||(g_active&&g_roof_pending.has_value());});
    events::on(events::Kind::MapChanging,[]{++g_context;g_work.interrupt();g_walk_endpoint.reset();g_roof_pending.reset();g_roof_resume=false;g_repeat_instruction.clear();cancel_owzer();fishing::cancel_contact();});
    events::on(events::Kind::BattleEntering,[]{++g_context;g_work.interrupt();g_finish_on_exit=0;g_finish_through.clear();g_check_exit=false;g_roof_pending.reset();g_roof_resume=false;cancel_owzer();fishing::cancel_contact();});
    const auto discard_light_leg = [] {
        if(g_light_guide)fieldnav::audio_loops::set_guide_beacon(kNarsheLightMap);
    };
    events::on(events::Kind::MapChanging,discard_light_leg);
    events::on(events::Kind::BattleEntering,discard_light_leg);
    events::on(events::Kind::BattleEnd,[]{if(g_active)schedule_refresh();});
    for(auto event:{events::Kind::MenuClosed,events::Kind::DialogueClosed})
        events::on(event,[]{if(g_active&&g_follow_walk)schedule_refresh();});
    events::on(events::Kind::MapChanged,[]{if(g_active){g_check_exit=g_finish_on_exit>0;schedule_refresh();}});
    events::on(events::Kind::SceneLoaded,[]{
        if(field::scene_name()!=L"Title")return;
        g_south_figaro_cider_clue_session=0;
        g_opera_score_offer_session.reset();
        stop(false);g_slot=g_pending_slot=-1;g_refresh=g_party_cleanup=false;
        frame::cancel_label("FF6.StoryGuide.Ready");
    });
    events::on(events::Kind::MapChanging,[]{use_bridge_beacon(false);g_bridge_pending.reset();g_manual_endpoint.reset();});
    events::on(events::Kind::BattleEntering,[]{use_bridge_beacon(false);g_bridge_pending.reset();});
    const bool roof=install_roof_timer(+[]{g_roof_resume=true;schedule_refresh();},+[]{
        return g_active&&g_roof_pending&&g_roof_pending->armed&&field::current_map_id()==504;
    });
    g_owzer_available=install_owzer_doors(+[]{return g_active&&g_owzer_pending&&g_owzer_armed;},+[]{
        if(g_owzer_posted)return;
        g_owzer_posted=true;const auto context=g_context;const auto opened=frame::now();
        frame::next_frame([context,opened]{
            g_owzer_posted=false;
            if(context!=g_context||!g_active||!g_owzer_pending||!g_owzer_armed||!ui::prefs::navigation_puzzle_guidance())return;
            if(!ready()||!roof_attention()||!owzer_position()){cancel_owzer();return;}
            // A delayed scheduler must wait for another native opening. The
            // one-cell cue uses only the first quarter of the one-second window.
            const auto age=frame::now()-opened;if(age<0||age>.25)return;
            cancel_owzer();
            if(!start_timed_crossing({{1,23,23},{1,23,22}},opened+1.))ffpr::say(T(L"Go now."),true);
        },"FF6.Owzer.LeftDoor");
    });
    return (hooks::attach(mParty,&d_party,&o_party)?1:0)+(roof?1:0)+(g_owzer_available?1:0)+serpent::install_choices();
}
core::Install s_install{"FF6.StoryGuide",&install,515,game::kFF6};
}
bool request_sealed_gate_chest(const field::baked_nav::MapGoal& goal,bool walking) {
    using namespace sealed_gate;
    const int chest=chest_receipt(goal);
    if(chest<0||!ready()||!cave_room(field::current_map_id()))return false;
    if(walking&&g_follow_walk&&g_route_chest==chest&&g_bridge_pending) {
        stop(false);
        ffpr::say(T(L"Autowalk stopped"));
        return true;
    }
    if(g_route_chest!=chest)stop(false);
    g_storyline_route=false;
    g_route_chest=chest;
    field::baked_nav::remember_destination(goal,field::TargetKind::Interact,T(L"Treasure Chest"));
    next(true,walking);
    return true;
}
bool request_sealed_gate_exit(const field::baked_nav::MapGoal& goal,bool walking) {
    using namespace sealed_gate;
    const int exit=bridge_exit(goal);
    if(!exit||!ready()||field::current_map_id()!=bridge_room)return false;
    if(walking&&g_follow_walk&&g_route_exit==exit&&g_bridge_pending) {
        stop(false);
        ffpr::say(T(L"Autowalk stopped"));
        return true;
    }
    if(g_route_exit!=exit)stop(false);
    g_storyline_route=false;
    g_route_exit=exit;
    field::baked_nav::remember_destination(goal,field::TargetKind::Transition,
        field::map_exit_name(exit==2?406:408));
    next(true,walking);
    return true;
}
bool request_floating_continent_chest(const field::baked_nav::MapGoal& goal, bool walking) {
    using namespace floating_continent;
    const int chest = selected_chest(goal);
    if (!chest || !ready() || !region(field::current_map_id())) return false;
    if (chest == switch_chest && field::map_state::ready_scenario_flag(escape_started) == 1) return false;
    if (g_floating_chest != chest) stop(false);
    g_storyline_route = false;
    g_floating_chest = chest;
    field::baked_nav::remember_destination(goal, field::TargetKind::Interact, T(L"Treasure Chest"));
    next(true, walking);
    return true;
}
Snapshot capture_snapshot() {
    Snapshot snapshot;snapshot.map=field::current_map_id();snapshot.flags=field::map_state::snapshot();snapshot.locale=modtext::lang();
    snapshot.south_figaro_cider_clue=g_south_figaro_cider_clue_session==system::main_game_generation();
    snapshot.offer_opera_score=g_follow_walk&&g_opera_score_offer_session!=system::main_game_generation();
    snapshot.palace_tour_timer=palace_tour_map(snapshot.map)&&snapshot.flags.scenario[palace_tour_started]==1&&
        snapshot.flags.scenario[palace_tour_ended]==0&&palace_tour_timer_running();
    snapshot.guidance=policy();
    snapshot.storyline_spoilers=ui::prefs::storyline_spoilers_enabled();
    if(!field::baked_nav::player_cell(field::map_handle(),field::player(),snapshot.player))snapshot.map=0;
    capture_parties(snapshot);capture_roof_timer(snapshot);return snapshot;
}
}
