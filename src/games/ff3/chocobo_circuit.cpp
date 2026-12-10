// FFIII's circuit is a guide to native movement, not a quest-state writer.
// State and native reads stay on the field owner; route work uses copied snapshots.
#include "chocobo_circuit.h"
#include "puzzle_guide.h"
#include "../../core/field/baked_nav.h"
#include "../../core/field/field_api.h"
#include "../../core/field/map_state.h"
#include "../../core/field/scene_events.h"
#include "../../core/fieldnav/autowalk.h"
#include "../../core/fieldnav/route_readout.h"
#include "../../core/core.h"
#include "../../core/hooks.h"
#include "../../core/modtext.h"
#include "../../core/say.h"
#include "../../core/text.h"
#include "../../core/ui/preferences.h"

namespace ff3::chocobo_circuit {
namespace {
using field::baked_route::Cell;
namespace readout = ffpr::fieldnav::route_readout;
namespace autowalk = ffpr::fieldnav::autowalk;
readout::Guide guide_readout;
bool active = false, have_cell = false, follow_walk = false;
int step = 0;
Cell last_cell{};
uint64_t epoch = 0;

// Native menus can remain active while a route worker finishes; never publish over one.
bool ready() {
    return !menu_state::any_active() && !queries::is("GameStatePatches.IsInputTransitionBlocked") &&
        queries::is("GameStatePatches.IsFieldNavigationReady") &&
        !queries::is("BattleStateHelper.IsInBattle");
}
bool mounted() { const auto v = field::current_vehicle(); return v.valid && v.id == 12; }
field::baked_nav::MapGoal goal() {
    field::baked_nav::MapGoal g; g.map_id=1; g.cell=points[step]; return g;
}
void retire(bool clear, bool cancel_readout = true) {
    if(cancel_readout)guide_readout.cancel();
    if (active && clear) field::baked_nav::clear_preview_destination(goal());
    if (active && follow_walk && autowalk::following_guide()) autowalk::cancel();
    ++epoch; active=false; step=0; have_cell=false; follow_walk=false;
}
void invalid_vehicle() { retire(true); ffpr::say(T(L"Ride a chocobo on this world map to use this guide"), true); }
void announce(bool interrupt) {
    if (!active || !ready() || field::current_map_id()!=1 || !ui::prefs::navigation_puzzle_guidance()) return;
    if (!mounted()) { invalid_vehicle(); return; }
    const wchar_t* key = step==0 ? L"Go to the circuit starting point" :
        step==5 ? L"Cross the circuit checkpoint" : step==13 ? L"Return to the circuit starting point" : L"Follow the circuit";
    auto line=T(key);
    if(ui::prefs::puzzle_guide_verbose())
        line=TF(L"Step {0} of {1}: {2}", {text::num(step+1),text::num(14),line});
    if (follow_walk && autowalk::following_guide()) {
        if (interrupt) ffpr::say(line,true);
        return;
    }
    const int requested_step=step; const auto requested_epoch=++epoch;
    auto destination=goal();destination.spoken_leg_limit=readout::leg_limit();
    const auto resume=[requested_step] {if(active&&step==requested_step)announce(false);};
    const auto readout_token=guide_readout.begin(resume);
    field::baked_nav::request_route(std::move(destination), field::TargetKind::Spot, L"",
        [requested_epoch,requested_step,line=std::move(line),interrupt,readout_token,resume](field::PathInfo info) mutable {
            if (!readout::current(readout_token) || !active || epoch!=requested_epoch || step!=requested_step || !ready() || field::current_map_id()!=1 || !ui::prefs::navigation_puzzle_guidance()) return;
            if (!mounted()) { invalid_vehicle(); return; }
            if (follow_walk && ui::prefs::autowalk_enabled() &&
                autowalk::start_guide_leg(info,goal(),field::TargetKind::Spot)) {
                guide_readout.cancel();
                return;
            }
            if (info.readout_limited) line=info.description;
            else if (info.success) {
                const auto& directions=info.description;
                if (!directions.empty() && directions!=T(L"No movement needed")) line+=L". "+directions;
            } else line+=L". "+(!info.reason.empty()?info.reason:T(L"No path to the next step"));
            if (ui::prefs::mod_warnings_enabled() && !info.warning.empty())
                ffpr::say_sequence({info.warning,std::move(line)},interrupt);
            else ffpr::say(line,interrupt);
            readout::follow(info,readout_token,resume);
        },false);
}
// The checkpoint sets only bit 192. Reaching the return cell is not proof it fired.
void finish() {
    const auto recorded=field::map_state::scenario_flag(192);
    retire(true);
    ffpr::say(T(!recorded ? L"Circuit completion could not be checked" :
        *recorded ? L"Chocobo circuit recorded" : L"Circuit route finished, but the game has not recorded it"),true);
}
void advance_at(const Cell& cell, bool interrupt, bool requested = false) {
    if (!(cell==points[step])) return;
    if (step==13) { finish(); return; }
    guide_readout.cancel();
    field::baked_nav::clear_preview_destination(goal());
    ++step; ++epoch;
    const bool verbose=ui::prefs::puzzle_guide_verbose();
    if(verbose)ffpr::say(T(L"Step done"),interrupt);
    if(requested||follow_walk||ui::prefs::auto_route_readout())announce(interrupt&&!verbose);
}
void next() {
    if(!ui::prefs::navigation_puzzle_guidance()){retire(true);ffpr::say(T(L"Navigation puzzle guidance is off"),true);return;}
    if (!ready()) return;
    if (field::current_map_id()!=1 || !mounted()) { if(active) invalid_vehicle(); return; }
    follow_walk=ui::prefs::autowalk_enabled();
    if (active) {
        if (follow_walk && autowalk::following_guide()) { announce(true); return; }
        // The last movement input can precede native arrival; repeat observes it again.
        Cell cell;
        if (field::baked_nav::player_cell(field::map_handle(),field::player(),cell)) {
            last_cell=cell; have_cell=true;
            if (cell==points[step]) { advance_at(cell,true,true); return; }
        }
        announce(true); return;
    }
    const auto recorded=field::map_state::scenario_flag(192);
    if (recorded && *recorded) { ffpr::say(T(L"Chocobo circuit recorded"),true); return; }
    active=true; step=0; have_cell=false; ++epoch;
    const bool verbose=ui::prefs::puzzle_guide_verbose();
    if(verbose)ffpr::say(T(L"Chocobo circuit guide"),true);
    Cell cell;
    if (field::baked_nav::player_cell(field::map_handle(),field::player(),cell)) {
        last_cell=cell; have_cell=true;
        if (cell==points[0]) { advance_at(cell,!verbose,true); return; }
    }
    announce(!verbose);
}
void move() {
    if (!active || !ready() || field::current_map_id()!=1 ||
        (follow_walk && autowalk::following_guide())) return;
    Cell cell;
    if (!field::baked_nav::player_cell(field::map_handle(),field::player(),cell)) return;
    if (have_cell && cell==last_cell) return;
    last_cell=cell; have_cell=true;
    if (!mounted()) { invalid_vehicle(); return; }
    advance_at(cell,true);
}
void stop() { if (!active) return; retire(true); ffpr::say(T(L"Puzzle guide stopped"),true); }
int install() {
    actions::define("GameModule.PuzzleGuidePolicyChanged",[]{::ff3::puzzles::stop(false);retire(true);});
    // One registration owns FFIII's guide dispatch. Form puzzles and the
    // native chocobo circuit never overwrite one another's actions/queries.
    actions::define("GameModule.PuzzleGuide",[]{hooks::guarded("FF3.PuzzleGuide.Next",[]{
        if(::ff3::puzzles::active()||::ff3::puzzles::supported(field::current_map_id())){retire(true);::ff3::puzzles::next();}
        else {::ff3::puzzles::stop(false);next();}
    });});
    actions::define("GameModule.StopPuzzleGuide",[]{if(::ff3::puzzles::active())::ff3::puzzles::stop(true);else stop();});
    actions::define("GameModule.PuzzleGuideMove",[]{if(::ff3::puzzles::active())::ff3::puzzles::move();else move();});
    actions::define("GameModule.GuidedWalkArrived",[]{if(::ff3::puzzles::active())::ff3::puzzles::field_returned();else move();});
    actions::define("GameModule.FieldStateChanged",[]{::ff3::puzzles::field_returned();});
    actions::define("GameModule.GuidedWalkCancelled",[]{::ff3::puzzles::walk_cancelled();follow_walk=false;});
    actions::define("GameModule.AutowalkDisabled",[]{::ff3::puzzles::walk_cancelled();follow_walk=false;});
    queries::define("GameModule.HasPuzzleGuide",[]{return ::ff3::puzzles::active()||::ff3::puzzles::supported(field::current_map_id())||(field::current_map_id()==1 && (active || mounted()));});
    queries::define("GameModule.PuzzleGuideActive",[]{return active||::ff3::puzzles::active();});
    queries::define("GameModule.PuzzleGuideDuringEvent",[]{return ::ff3::puzzles::repeatable();});
    events::on(events::Kind::MapChanging,[]{retire(false,false);});
    events::on(events::Kind::BattleEntering,[]{retire(false,false);});
    events::on(events::Kind::TitleScreen,[]{retire(false);});
    events::on(events::Kind::SceneLoaded,[]{if(field::scene_name()==L"Title")retire(false);});
    return 0;
}
core::Install s_install{"FF3.ChocoboCircuit",&install,515,game::kFF3};
}
}
