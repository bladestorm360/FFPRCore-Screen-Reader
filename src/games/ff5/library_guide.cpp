// One FFV native guide owner. Each leaf captures only its bounded story bits,
// controls and position dependencies at explicit/native-ready boundaries.
// Policy/target work and routing stay on Navigation; movement never scans actors.
#include "library_model.h"
#include "catapult_model.h"
#include "stone_model.h"
#include "book_model.h"
#include "pyramid_model.h"
#include "jachol_model.h"
#include "mechanics_model.h"
#include "boko_lap.h"
#include "ff5_internal.h"
#include "timed_guide_phase.h"
#include <algorithm>
#include <climits>
#include <type_traits>
#include <utility>
#include <variant>
#include "../../core/core.h"
#include "../../core/frame.h"
#include "../../core/hooks.h"
#include "../../core/log.h"
#include "../../core/modtext.h"
#include "../../core/say.h"
#include "../../core/worker_job.h"
#include "../../core/audio/sound.h"
#include "../../core/field/map_state.h"
#include "../../core/field/scene_events.h"
#include "../../core/field/puzzle_policy.h"
#include "../../core/field/pyramid_routes.h"
#include "../../core/fieldnav/autowalk.h"
#include "../../core/fieldnav/route_readout.h"
#include "../../core/ui/preferences.h"

namespace ff5::library {
namespace {
namespace autowalk = ffpr::fieldnav::autowalk;
namespace readout = ffpr::fieldnav::route_readout;
readout::Guide guide_readout;
worker_job::Owner work;
bool active=false,pending=false,resume_readout=false;
uint64_t context=0;
std::optional<field::baked_nav::MapGoal> preview;
std::wstring instruction;
std::wstring rule_id;
int finish_map=0,finish_source=0;bool finish_departed=false;
unsigned finish_types=0;
bool observe_waypoint_arrival=true;
bool follow_walk=false,windowed_walk=false;
bool walk_after_event=false;
bool follow_karnak=false;
bool karnak_replan=false;
std::optional<field::baked_nav::MapGoal> pyramid_chest;
std::optional<int> exdeath_auto_chest;
std::optional<field::baked_route::Cell> exdeath_landing;
std::optional<int> exdeath_manual_cue;
int karnak_chest_receipt=-1, karnak_story_receipt=-1;
constexpr int jachol_timed_map=284, pyramid_timed_map=424;
constexpr int pyramid_area=65;
constexpr wchar_t jachol_skull_name[]=L"sc_e_0226_3:壁が移動し、道ができる";
constexpr char phase_watch_label[]="FF5.Library.TimedPhase";
constexpr char exdeath_timing_label[]="FF5.Library.ExdeathTiming";
TimedGuidePhase phase_clock;
int timed_map=0;
unsigned rule_types(int map){return mechanics::types(map)|mechanics::context_types(map,rule_id);}
std::optional<int> boko_bank(int map) {
 if(map!=boko::world)return {};
 const auto vehicle=field::current_vehicle();
 if(!vehicle.valid||vehicle.id!=boko::mount||
    field::map_state::ready_scenario_flag(boko::airship_recovered)!=1||
    field::map_state::ready_scenario_flag(field::ff5_boko_lap::coast_ready)!=1||
    field::map_state::ready_scenario_flag(boko::reward_received)!=0)return {};
 const auto layout=field::map_state::ready_scenario_flag(boko::layout_flag);
 if(!layout)return {};
 const auto activation=boko::activation_flag(*layout);
 return field::map_state::ready_scenario_flag(activation)==1?std::optional<int>(activation):std::nullopt;
}
bool supports(int map){return supported(map)||catapult::supported(map)||stone::supported(map)||book::supported(map)||pyramid::supported(map)||jachol::supported(map)||rule_types(map)||boko_bank(map).has_value();}
field::puzzle_policy::Kind kind() {
 const auto types=finish_departed&&finish_map==field::current_map_id()&&finish_types?finish_types:rule_types(field::current_map_id());if(types==2)return field::puzzle_policy::Kind::Other;if(types==3)return field::puzzle_policy::Kind::Unknown;
 return book::supported(field::current_map_id())||catapult::supported(field::current_map_id())?
  field::puzzle_policy::Kind::Other:field::puzzle_policy::Kind::Navigation;
}
bool enabled(){if(pyramid_chest&&field::current_map_id()==pyramid_timed_map)return true;const field::puzzle_policy::Policy policy{ui::prefs::navigation_puzzle_guidance(),ui::prefs::other_puzzle_guidance()};return rule_types(field::current_map_id())==3?policy.any():policy.allows(kind());}
bool publication_enabled(unsigned types){return types?field::puzzle_policy::Policy{ui::prefs::navigation_puzzle_guidance(),ui::prefs::other_puzzle_guidance()}.allows_mask(types):enabled();}
bool ready(){return !menu_state::any_active()&&!queries::is("ModMenu.IsOpen")&&!queries::is("GameStatePatches.IsInputTransitionBlocked")&&
 queries::is("GameStatePatches.IsFieldNavigationReady")&&!queries::is("BattleStateHelper.IsInBattle");}
std::optional<int> current_timed_phase(int map,std::optional<int> skull_active)
{
 if(map==pyramid_timed_map){
  const auto phase=field::map_state::area_value_on_loaded_map(map,pyramid_area,0);
  return phase==0||phase==1 ? phase : std::nullopt;
 }
 if(map!=jachol_timed_map||skull_active!=1)return {};
 const auto hidden=field::map_state::entity_hidden(map,8,jachol_skull_name);
 return hidden ? std::optional<int>(*hidden ? 0 : 1) : std::nullopt;
}
bool phase_ready(int phase,int map)
{
 if(phase<0)return true;
 if(field::current_map_id()!=map||timed_map!=map)return false;
 return phase_clock.fresh(phase,frame::now());
}
void stop_timed_phase()
{
 if(!timed_map)return;
 timed_map=0;
 phase_clock={};
 frame::cancel_label(phase_watch_label);
}
void watch_timed_phase(int map,std::optional<int> initial);
std::wstring wait_note(int map){return T(map==284?L"Wait for the skull switch to appear.":L"Wait for the floor to change.");}
bool during_event(){return active&&!queries::is("BattleStateHelper.IsInBattle")&&
 (menu_state::any_active()||queries::is("MessageChoice.IsOpen")||queries::is("MessageWindowPatches.IsInDialogue"));}
void retire(){
 frame::cancel_label("FF5.Library.KarnakCutoff");
 if(preview)field::baked_nav::clear_preview_destination(*preview);
 preview.reset();
}
void stop(bool announce) {
 guide_readout.cancel();
 frame::cancel_label(exdeath_timing_label);
 stop_timed_phase();
 const bool was=active;active=pending=resume_readout=false;++context;work.cancel();retire();instruction.clear();rule_id.clear();
 if((follow_walk||follow_karnak)&&autowalk::following_guide())autowalk::cancel();
 follow_walk=windowed_walk=walk_after_event=false;
 follow_karnak=karnak_replan=false;karnak_chest_receipt=karnak_story_receipt=-1;
 if(exdeath_auto_chest&&autowalk::following_guide())autowalk::cancel();
 exdeath_auto_chest.reset();exdeath_landing.reset();exdeath_manual_cue.reset();
 pyramid_chest.reset();
 finish_map=finish_source=0;finish_departed=false;finish_types=0;
 observe_waypoint_arrival=true;
 frame::cancel_label("FF5.Library.Ready");if(was&&announce)ffpr::say(T(L"Puzzle guide stopped"),true);
}
Snapshot capture() {
 Snapshot s;s.map=field::current_map_id();s.locale=modtext::lang();
 if(!supported(s.map))return s;
 for(size_t i=0;i<flags.size();++i)s.values[i]=field::map_state::scenario_flag(flags[i]);
 const auto observed=controls(s.map);
 for(size_t i=0;i<observed.size();++i)s.hidden[i]=field::map_state::entity_hidden(s.map,observed[i].id,observed[i].raw);
 if(!field::baked_nav::player_cell(field::map_handle(),field::player(),s.player))s.map=0;
 return s;
}
using CurrentSnapshot=std::variant<Snapshot,catapult::Snapshot,stone::Snapshot,book::Snapshot,pyramid::Snapshot,jachol::Snapshot,mechanics::Snapshot,boko::Snapshot>;
CurrentSnapshot capture_current(){
 if(const auto bank=boko_bank(field::current_map_id())){
  boko::Snapshot s;s.map=boko::world;s.locale=modtext::lang();
  if(!field::baked_nav::player_cell(field::map_handle(),field::player(),s.player)){s.map=0;return s;}
  for(size_t i=0;i<s.receipts.size();++i)s.receipts[i]=field::map_state::ready_scenario_flag(*bank+1+static_cast<int>(i));
  if(preview&&preview->map_id==s.map)s.last_checkpoint=preview->entity_id;
  return s;
 }
 if(rule_types(field::current_map_id())){
  mechanics::Snapshot s;s.map=field::current_map_id();s.flags=field::map_state::snapshot();s.locale=modtext::lang();s.policy={ui::prefs::navigation_puzzle_guidance(),ui::prefs::other_puzzle_guidance()};s.guide_id=rule_id;
  if(!field::baked_nav::player_cell(field::map_handle(),field::player(),s.player))s.map=0;
  if(karnak::is_castle(s.map) && s.flags.scenario[42]==1 && s.flags.scenario[43]==1 &&
     s.flags.scenario[46]==1 && s.flags.scenario[47]==0) {
   s.karnak_seconds=ffpr::ff5::karnak_seconds_remaining();
   s.karnak_route=karnak::Route(std::clamp(settings::get_int(karnak::preference,0),0,int(karnak::Route::AllChests)));
  }
  if(s.map==field::exdeath_floor::map) {
   const auto selected=field::selected();
   if(selected.valid && selected.category==1 &&
      (!selected.remote_map_id || selected.remote_map_id==s.map) &&
      (selected.entity_id==9 || selected.entity_id==10)) {
    const int flag=selected.entity_id==9 ? 155 : 156;
    if(s.flags.treasure[flag]==0)s.exdeath_chest=selected.entity_id;
   }
   if(s.player==field::exdeath_floor::center) {
    const auto hidden=field::map_state::entity_hidden(s.map,27,L"床を止める");
    if(hidden)s.exdeath_stop_visible=!*hidden;
    else if(field::map_state::exdeath_floor_reader())s.exdeath_stop_visible=true;
   }
  }
  return s;
 }
 if(jachol::supported(field::current_map_id())){
  jachol::Snapshot s;s.map=field::current_map_id();s.locale=modtext::lang();s.flags=field::map_state::snapshot();
  if(s.map==284){
   if(s.flags.scenario[407]==1){
    s.skull_hidden=field::map_state::entity_hidden(s.map,8,jachol_skull_name);
    watch_timed_phase(s.map,s.skull_hidden ? std::optional<int>(*s.skull_hidden ? 0 : 1) : std::nullopt);
    s.fresh=phase_clock.fresh(1,frame::now());
   }
   else if(s.flags.scenario[407]==0&&s.flags.scenario[408]==1)s.chest_door_hidden=field::map_state::entity_hidden(284,6,L"sc_e_0433:扉が開く");
  }
  if(!field::baked_nav::player_cell(field::map_handle(),field::player(),s.player))s.map=0;return s;
 }
 if(pyramid::supported(field::current_map_id())){
  pyramid::Snapshot s;s.map=field::current_map_id();s.locale=modtext::lang();s.flags=field::map_state::snapshot();
  if(s.map==413){s.corridor_hidden[0]=field::map_state::entity_hidden(413,1,L"sc_e_0293:壁から蛇(2F通路)");
   if(s.corridor_hidden[0]==true){s.corridor_hidden[1]=field::map_state::entity_hidden(413,117,L"白い蛇A");s.corridor_hidden[2]=field::map_state::entity_hidden(413,118,L"白い蛇B");}}
  if(s.map==421&&s.flags.scenario[391]==1&&s.flags.scenario[392]==0)s.last_sand_switch_hidden=field::map_state::entity_hidden(421,12,L"sc_e_0520:③の流砂が止まる");
  if(s.map==pyramid_timed_map){
   s.chest=pyramid_chest;
   const auto phase=s.flags.current_area_id==pyramid_area?s.flags.area[0]:std::nullopt;
   s.flags.area[0]=phase;
   if(timed_map!=s.map&&s.flags.current_map_id!=s.map)
    LOGF("[PyramidTiming] loaded map %d, interpreter map %d, area %d, phase %d",
        s.map,s.flags.current_map_id,s.flags.current_area_id,phase.value_or(-1));
   watch_timed_phase(s.map,phase==0||phase==1 ? phase : std::nullopt);
   s.phase_fresh=phase&&phase_clock.fresh(*phase,frame::now());
  }
  if(!field::baked_nav::player_cell(field::map_handle(),field::player(),s.player))s.map=0;return s;
 }
 if(book::supported(field::current_map_id())){
  book::Snapshot s;s.map=field::current_map_id();s.locale=modtext::lang();
  for(size_t i=0;i<book::flags.size();++i)s.values[i]=field::map_state::scenario_flag(book::flags[i]);
  if(s.map==159)return s;
  if(s.values[0]==1&&s.values[1]==1&&s.values[2]==1){s.gate_hidden=field::map_state::entity_hidden(160,58,L"壁のコリジョン");return s;}
  const auto observed=book::pickups();
  for(size_t i=0;i<observed.size();++i)if(s.values[i]==0&&s.values[i+3]==0)s.hidden[i]=field::map_state::entity_hidden(160,observed[i].id,observed[i].raw);
  return s;
 }
 if(stone::supported(field::current_map_id())){
  stone::Snapshot s;s.map=field::current_map_id();s.locale=modtext::lang();
  if(s.map==373)return s;
  if(s.map==372){s.stairs_hidden=field::map_state::entity_hidden(372,11,L"壁のコリジョン");return s;}
  for(size_t i=0;i<stone::flags.size();++i)s.values[i]=field::map_state::scenario_flag(stone::flags[i]);return s;
 }
 if(!catapult::supported(field::current_map_id()))return capture();
 catapult::Snapshot s;s.map=field::current_map_id();s.locale=modtext::lang();
 for(size_t i=0;i<catapult::flags.size();++i)s.values[i]=field::map_state::scenario_flag(catapult::flags[i]);
 if(s.values[4]==1)return s; // native final receipt retires earlier actor dependencies
 const auto observed=catapult::controls(s.map);
 for(size_t i=0;i<observed.size();++i)s.hidden[i]=field::map_state::entity_hidden(s.map,observed[i].id,observed[i].raw);
 if(!field::baked_nav::player_cell(field::map_handle(),field::player(),s.player))s.map=0;
 return s;
}
void invalidate();

void replan_karnak()
{
 if (!active || rule_id!=L"karnak_escape") return;
 guide_readout.cancel();
 if (autowalk::following_guide()) autowalk::cancel();
 karnak_replan=true;
 invalidate();
}

bool watch_karnak_cutoff(int seconds, double requested)
{
 auto check_at=requested+std::max(0,seconds-karnak::exit_seconds-1);
 // The native clock can pause or battle can take control before the estimated
 // crossing. Verify the live clock on the ready field before changing goals.
 if (check_at<=frame::now()) {
  const auto current=ffpr::ff5::karnak_seconds_remaining();
  if (current && *current<=karnak::exit_seconds) {replan_karnak();return false;}
 }
 frame::every_frame([check_at]() mutable {
  if (!active || rule_id!=L"karnak_escape" || !preview) return false;
  const auto now=frame::now();
  if (now<check_at || !ready()) return true;
  const auto current=ffpr::ff5::karnak_seconds_remaining();
  if (!current) return false;
  if (*current>karnak::exit_seconds) {
   check_at=now+std::max(.10,double(*current-karnak::exit_seconds-1));
   return true;
  }
  // A manually stopped walk may still have a spoken guide preview.
  if (!autowalk::following_guide()) follow_karnak=false;
  replan_karnak();
  return false;
 }, "FF5.Library.KarnakCutoff", INT_MAX);
 return true;
}

void start_exdeath_timing(field::exdeath_floor::Passage passage, bool interrupt)
{
 using namespace field::exdeath_floor;
 const auto clock=passage==Passage::East ? field::map_state::exdeath_floor_clock() : std::function<bool(Clock&)>{};
 const auto read=clock ? std::function<std::optional<int>()>{} : field::map_state::exdeath_floor_reader();
 auto* map_handle=field::map_handle();auto* player=field::player();
 const auto stop=(clock||read)?std::find_if(cardinal_stops.begin(),cardinal_stops.end(),[&](const auto& contact){
  return field::baked_nav::walk_edge(map_handle,player,center,contact.cell,true);
 }):cardinal_stops.end();
 if(stop==cardinal_stops.end()){
  LOGF("[ExdeathTiming] no usable animation reader or stop contact");
  instruction=T(L"Timing unavailable. Wait on the moving floor.");
  ffpr::say(instruction,interrupt);
  return;
 }
 const auto destination=T(passage==Passage::West?L"West":passage==Passage::East?L"East":L"North");
 const auto direction=T(stop->direction);
 instruction=TF(L"{0}. On cue, move one step {1}.",{destination,direction});
 ffpr::say(instruction,interrupt);
 const int cue=field::exdeath_floor::cue_frame(passage);
 if(clock)LOGF("[ExdeathTiming] armed on 7F with the fractional east cue");
 else LOGF("[ExdeathTiming] armed on 7F at cue frame %d",cue);
 // Keep native observation only while the guide is active on the center
 // tile. Space calls across full cycles so speech has time to finish.
 frame::every_frame([clock,read,cue,direction,previous=-1,previous_elapsed=-1.,next=frame::now()+2.,first=true]() mutable {
  if(!active||!ready()||field::current_map_id()!=field::exdeath_floor::map)return false;
  field::baked_route::Cell at;
  if(!field::baked_nav::player_cell(field::map_handle(),field::player(),at)||at!=field::exdeath_floor::center)return false;
  Clock sample{};
  bool entered=false;
  int cue_frame_seen=cue;
  if(clock) {
   if(!clock(sample))return false;
   entered=manual_east_cue_crossed(previous_elapsed,sample);
   if(entered)cue_frame_seen=static_cast<int>(sample.elapsed/sample.frame_seconds);
   previous_elapsed=sample.elapsed;
  } else {
   const auto phase=read();
   if(!phase)return false;
   entered=*phase==cue&&previous!=cue;
   previous=*phase;
  }
  if(entered) {
   const double now=frame::now();
   if(now>=next){
    next=now+1.5;
    const bool tone=sound::play_puzzle_timing_cue();
    ffpr::say(direction,true);
    if(first){
     exdeath_manual_cue=cue_frame_seen;
     if(clock)LOGF("[ExdeathTiming] first direction issued at %.3fs, tone queued=%d",sample.elapsed,int(tone));
     else LOGF("[ExdeathTiming] first direction issued, tone queued=%d",int(tone));
     first=false;
    }
   }
  }
  return true;
 },exdeath_timing_label,INT_MAX);
}

void start_exdeath_autowalk(field::exdeath_floor::Passage passage, uint64_t token)
{
 using namespace field::exdeath_floor;
 std::vector<field::baked_nav::GuideTarget> targets;
 for(const auto& contact:cardinal_stops){
  auto& target=targets.emplace_back();
  target.goal.map_id=map;target.goal.cell=contact.cell;target.goal.entity_id=contact.entity;
  target.goal.raw_name=L"床を止める";target.goal.avoid_other_events=true;
 }
 field::baked_nav::request_guidance(std::move(targets),[token,passage](field::PathInfo path) {
  if(!active||context!=token||!ready()||field::current_map_id()!=map||!exdeath_auto_chest)return;
  if(path.success&&path.guidance_index>=0&&path.guidance_index<static_cast<int>(cardinal_stops.size())&&
     path.walk_phases.size()==1&&path.walk_phases.front().cells.size()==2){
   const auto& contact=cardinal_stops[static_cast<size_t>(path.guidance_index)];
   const auto& cells=path.walk_phases.front().cells;
   const auto clock=field::map_state::exdeath_floor_clock();
   if(clock&&cells.front()==center&&cells.back()==contact.cell&&
      autowalk::start_timed_step(path,[clock,passage](double duration)->std::optional<bool>{
      Clock now;
      if(!clock(now))return {};
      if(!automatic_window(passage,now,duration))return false;
      LOGF("[ExdeathTiming] input window at %.3fs, native tile duration %.3fs",now.elapsed,duration);
      return true;
     },[contact]{exdeath_landing=contact.cell;LOGF("[ExdeathTiming] timed movement sent to contact %d",contact.entity);}))return;
  }
  exdeath_auto_chest.reset();
  start_exdeath_timing(passage,true);
 });
}

void refresh(bool explicit_request, bool resumed = false) {
 if(!enabled()){stop(false);if(explicit_request)ffpr::say(T(field::puzzle_policy::disabled_key(kind())),true);return;}
 if(!ready())return;
 if(!explicit_request&&!resumed&&guide_readout.resuming())return;
 if(!explicit_request&&follow_walk&&autowalk::following_guide())return;
 if(!explicit_request&&follow_karnak&&autowalk::active())return;
 if(!explicit_request&&exdeath_auto_chest&&!exdeath_landing&&autowalk::following_guide())return;
 if(!data::game_data_ready()||!field::baked_nav::prepared()){if(explicit_request)ffpr::say(T(L"Navigation data is loading"),true);return;}
 if(!supports(field::current_map_id())){const bool complete=finish_map==field::current_map_id()&&finish_departed;stop(false);if(complete)ffpr::say(T(L"Puzzle guide finished"),explicit_request);return;}
 finish_map=finish_source=0;finish_departed=false;finish_types=0;
 const double requested=frame::now();auto snapshot=capture_current();
 if(std::visit([](const auto& s){return s.map==0;},snapshot)){++context;work.cancel();retire();if(explicit_request)ffpr::say(T(L"Navigation data is loading"),true);return;}
 auto* mechanics_state=std::get_if<mechanics::Snapshot>(&snapshot);
 if(mechanics_state&&mechanics_state->map==field::exdeath_floor::map){
  const auto& flags=mechanics_state->flags;
  const auto layout=flags.current_map_id==mechanics_state->map&&flags.current_area_id==40?flags.area[0]:std::nullopt;
  const auto phase=layout?flags.local[0]:std::nullopt;
  if(exdeath_manual_cue&&mechanics_state->player!=field::exdeath_floor::center){
   LOGF("[ExdeathTiming] manual cue %d returned at %d,%d, script sampled frame %d, stopped layout %d",
        *exdeath_manual_cue,mechanics_state->player.x,mechanics_state->player.y,phase.value_or(-1),layout.value_or(-1));
   exdeath_manual_cue.reset();
  }
  if(explicit_request){
   exdeath_auto_chest=ui::prefs::autowalk_enabled()?std::optional{mechanics_state->exdeath_chest}:std::nullopt;
   exdeath_landing.reset();
   exdeath_manual_cue.reset();
  } else if(exdeath_auto_chest){
   mechanics_state->exdeath_chest=*exdeath_auto_chest;
   if(exdeath_landing){
    if(mechanics_state->player==field::exdeath_floor::center)return;
    LOGF("[ExdeathTiming] returned at %d,%d, script sampled frame %d, stopped layout %d",
         mechanics_state->player.x,mechanics_state->player.y,phase.value_or(-1),layout.value_or(-1));
    if(mechanics_state->player!=*exdeath_landing||(layout&&
       (!field::exdeath_floor::matches(field::exdeath_floor::destination(*exdeath_auto_chest),*layout)||
        (phase&&field::exdeath_floor::layout_for_frame(*phase)!=*layout)))){
     stop(false);ffpr::say(T(L"Autowalk stopped"));return;
    }
   }
  }
 }
 const auto cutoff_clock=mechanics_state ? mechanics_state->karnak_seconds : std::optional<int>{};
 if(!explicit_request&&follow_karnak&&!karnak_replan) {
  const auto* state=mechanics_state;
  if(!state || (karnak_chest_receipt>=0 && state->flags.treasure[size_t(karnak_chest_receipt)]!=1) ||
     (karnak_story_receipt>=0 && state->flags.scenario[size_t(karnak_story_receipt)]!=1))return;
 }
 const bool karnak_changed=std::exchange(karnak_replan,false);
 const auto resume=[] {refresh(false,true);};
 const auto readout_token=explicit_request||resumed||follow_walk||follow_karnak||exdeath_auto_chest||pyramid_chest||ui::prefs::auto_route_readout()?guide_readout.begin(resume):0;
 active=true;const auto token=++context;work.cancel();const auto epoch=work.epoch();const auto generation=epoch->load();
 std::visit([epoch,generation](auto& s){s.cancelled=[epoch,generation]{return epoch->load()!=generation;};},snapshot);
 worker_job::start(work,std::move(snapshot),[](const CurrentSnapshot& s){return std::visit([](const auto& input){
   if constexpr(std::is_same_v<std::decay_t<decltype(input)>,Snapshot>)return plan(input,data::game_json("puzzles"));
   else if constexpr(std::is_same_v<std::decay_t<decltype(input)>,catapult::Snapshot>)return catapult::plan(input,data::game_json("puzzles"));
   else if constexpr(std::is_same_v<std::decay_t<decltype(input)>,stone::Snapshot>)return stone::plan(input,data::game_json("puzzles"));
   else if constexpr(std::is_same_v<std::decay_t<decltype(input)>,book::Snapshot>)return book::plan(input,data::game_json("puzzles"));
   else if constexpr(std::is_same_v<std::decay_t<decltype(input)>,pyramid::Snapshot>)return pyramid::plan(input,data::game_json("puzzles"));
   else if constexpr(std::is_same_v<std::decay_t<decltype(input)>,jachol::Snapshot>)return jachol::plan(input,data::game_json("puzzles"));
   else if constexpr(std::is_same_v<std::decay_t<decltype(input)>,boko::Snapshot>)return boko::plan(input);
   else return mechanics::plan(input,data::game_json("puzzles"));
  },s);},
  [token,requested,explicit_request,cutoff_clock,karnak_changed,readout_token,resume](Plan result) {
   if(!active||context!=token||(readout_token&&!readout::current(readout_token))||!ready()||result.map!=field::current_map_id()||!publication_enabled(result.puzzle_types))return;
   if(!result.supported){stop(false);if(explicit_request)ffpr::say(T(L"No puzzle guide for this map"),true);return;}
   rule_id=result.guide_id;
   if(explicit_request) {
    follow_karnak=rule_id==L"karnak_escape"&&ui::prefs::autowalk_enabled();
    if(follow_karnak||result.map==field::exdeath_floor::map)follow_walk=false;
   }
   observe_waypoint_arrival=result.observe_waypoint_arrival;
   if(!phase_ready(result.floor_phase,result.phase_map)){retire();instruction=wait_note(result.phase_map);ffpr::say(instruction,explicit_request);return;}
   if(result.finished){const bool opened_chest=pyramid_chest.has_value();stop(false);if(!opened_chest)ffpr::say(result.note.empty()?T(L"Puzzle guide finished"):result.note,explicit_request);return;}
   if(result.exdeath_timing) {
    retire();
    if(readout_token){
     frame::cancel_label(exdeath_timing_label);
     if(exdeath_auto_chest)start_exdeath_autowalk(*result.exdeath_timing,token);
     else start_exdeath_timing(*result.exdeath_timing,explicit_request);
    }
    return;
   }
   if(result.targets.empty()){
    retire();instruction=result.note;
    if(!instruction.empty())ffpr::say(instruction,explicit_request||result.map==pyramid_timed_map);
    return;
   }
   retire();
   if(!readout_token) {
    if(karnak_changed&&cutoff_clock&&*cutoff_clock<=karnak::exit_seconds)
     ffpr::say(T(L"Time is short. Head for the exit."),false);
    return;
   }
   for(auto& target:result.targets)target.goal.spoken_leg_limit=readout::leg_limit();
   auto targets=std::make_shared<std::vector<field::baked_nav::GuideTarget>>(result.targets);
   field::baked_nav::request_guidance(std::move(result.targets),[targets,token,requested,explicit_request,phase=result.floor_phase,phase_map=result.phase_map,finish=result.finish_map,source=result.map,types=result.puzzle_types,chest=result.karnak_treasure_flag,cutoff_clock,readout_token,resume](field::PathInfo path) {
    if(!active||context!=token||!readout::current(readout_token)||!ready()||!publication_enabled(types))return;
    if(!phase_ready(phase,phase_map)){for(const auto& target:*targets)field::baked_nav::clear_preview_destination(target.goal);retire();instruction=wait_note(phase_map);ffpr::say(instruction,explicit_request);return;}
    if(path.success&&finish){finish_map=finish;finish_source=source;finish_departed=false;finish_types=types;}
    preview.reset();instruction.clear();
    if(path.guidance_index>=0&&path.guidance_index<int(targets->size())) {
     preview=(*targets)[size_t(path.guidance_index)].goal;instruction=(*targets)[size_t(path.guidance_index)].instruction;
    }
    if(exdeath_auto_chest&&exdeath_landing&&source==field::exdeath_floor::map){
     const int endpoint=*exdeath_auto_chest<0?4:*exdeath_auto_chest;
     // A quicksave can leave the saved map identifiers unset. Only a
     // production route to the intended endpoint may substitute for the receipt.
     if(!path.success||!preview||preview->entity_id!=endpoint){stop(false);ffpr::say(T(L"No path to the next step"));return;}
    }
    if(path.success&&preview&&chest>=0&&cutoff_clock&&!watch_karnak_cutoff(*cutoff_clock,requested))return;
    if(exdeath_auto_chest&&source==field::exdeath_floor::map&&ui::prefs::autowalk_enabled()&&
       path.success&&preview&&path.step_count>0&&!path.walk_phases.empty()) {
     const auto& chosen=(*targets)[size_t(path.guidance_index)];
     const auto entity=chosen.goal.entity_id;
     if(entity==4||entity==9||entity==10){exdeath_auto_chest.reset();exdeath_landing.reset();}
     autowalk::start(path,&chosen.goal,chosen.kind,{},false);
     if(autowalk::following_guide()) {
      guide_readout.cancel();
      return;
     }
    }
    if(follow_karnak&&ui::prefs::autowalk_enabled()&&path.success&&preview&&!path.walk_phases.empty()) {
     karnak_chest_receipt=chest;
     karnak_story_receipt=chest>=0 ? -1 : preview->entity_id==29 ? 245 : 47;
     const auto& chosen=(*targets)[size_t(path.guidance_index)];
     autowalk::start(path,&chosen.goal,chosen.kind,{},false);
     if(autowalk::following_guide()) {
      guide_readout.cancel();
      // The native chest interaction supplies its own audio. A manual chest
      // or a rapid-escape instruction still needs the guide's cue.
      if(chest<0||!ui::prefs::auto_interact_enabled())ffpr::say(instruction,false);
      return;
     }
    }
    if(pyramid_chest&&source==pyramid_timed_map&&path.success&&
       path.next_map_id==field::pyramid_routes::sliding_room) {
     // The phase guide ends at the matching stair. The ordinary walker
     // owns the arrival and the interaction with the same selected chest.
     const auto goal=*pyramid_chest;
     const auto name=T(L"Treasure Chest");
     field::baked_nav::remember_destination(goal,field::TargetKind::Interact,name);
     if(follow_walk&&ui::prefs::autowalk_enabled()) {
      stop(false);
      autowalk::start(path,&goal,field::TargetKind::Interact,name);
      return;
     }
    }
    if(follow_walk&&ui::prefs::autowalk_enabled()&&preview&&
       (explicit_request||path.step_count>0||phase>=0)) {
     const auto& chosen=(*targets)[size_t(path.guidance_index)];
     // Freshness is conservatively set to the earlier phase sample plus one
     // second. Both native phases last three seconds. The walker checks the
     // remaining margin with the native tile duration before taking a step.
     const bool started=phase>=0 ? autowalk::start_windowed_guide_leg(path,phase_clock.fresh_until+2.0) :
      autowalk::start_guide_leg(path,chosen.goal,chosen.kind);
     if(started) {
      windowed_walk=phase>=0;
      guide_readout.cancel();
      if(!instruction.empty())ffpr::say(instruction,false);
      return;
     }
    }
    auto line=path.success?path.description:(!path.reason.empty()?path.reason:T(L"No path to the next step"));
    if(path.success&&!path.guidance.empty()){if(!line.empty())line+=L". ";line+=path.guidance;}
    const speech::Timing timing{speech::Feature::Directions,requested,requested};
    // A timed crossing can expire while unrelated speech is queued.
    const bool immediate=explicit_request||(source==pyramid_timed_map&&phase>=0);
    if(ui::prefs::mod_warnings_enabled()&&!path.warning.empty())ffpr::say_sequence({path.warning,std::move(line)},immediate,timing);
    else ffpr::say(line,immediate,timing);
    readout::follow(path,readout_token,resume);
   });
  },background::Lane::Navigation);
}
void schedule() {
 if(!active||pending)return;pending=true;
 frame::every_frame([]{
  if(!active||!pending)return false;
  if(!ready()||((follow_walk||(exdeath_auto_chest&&!exdeath_landing))&&autowalk::following_guide()))return true;
  const bool walk_requested=std::exchange(walk_after_event,false)&&ui::prefs::autowalk_enabled();
  if(walk_requested)follow_walk=true;
  pending=false;refresh(walk_requested,std::exchange(resume_readout,false));return false;
 },"FF5.Library.Ready",INT_MAX);
}
void invalidate(){if(!active||(follow_karnak&&autowalk::following_guide()))return;++context;work.interrupt();schedule();}
void timed_phase_changed(int map) {
 if(!active||field::current_map_id()!=map)return;
 // An invariant staging/exit leg can remain active through a phase change.
 if(follow_walk&&autowalk::following_guide()&&!windowed_walk)return;
 field::baked_nav::interrupt_requests();
 retire();instruction=wait_note(map);
 actions::run("Autowalk.Cancel");
 // Manual timing must produce a fresh cue even with automatic route
 // readout disabled. A key repeat is unnecessary after the initial request.
 if(map==pyramid_timed_map)resume_readout=true;
 invalidate();
}
void watch_timed_phase(int map,std::optional<int> initial)
{
 if(timed_map==map)return;
 stop_timed_phase();
 timed_map=map;
 phase_clock.observe(initial,frame::now());
 // The game owns the timed scripts. Sample only an active guide's single
 // settled phase, outside the scripts, timer callbacks and loading phases.
 frame::every_frame([map,next=frame::now()+TimedGuidePhase::sample_interval]() mutable {
  const auto now=frame::now();
  if(now<next)return true;
  next=now+TimedGuidePhase::sample_interval;
  if(!active||timed_map!=map)return false;
  if(!ready()){phase_clock={};return true;}
  if(field::current_map_id()!=map){stop_timed_phase();return false;}
  const auto skull_active=map==jachol_timed_map ? field::map_state::scenario_flag(407) : std::nullopt;
  const auto phase=current_timed_phase(map,skull_active);
  if(phase_clock.observe(phase,now))timed_phase_changed(map);
  if(skull_active==0){
   stop_timed_phase();
   return false;
  }
  return true;
 },phase_watch_label,INT_MAX);
}
void next() {
 if(!enabled()){stop(false);ffpr::say(T(field::puzzle_policy::disabled_key(kind())),true);return;}
 if(during_event()&&!ready()){
  // Keep the explicit walk request for the native-ready continuation, which
  // chooses the appropriate regular, timed or Karnak route from live state.
  walk_after_event=ui::prefs::autowalk_enabled()&&!follow_walk&&!follow_karnak&&!exdeath_auto_chest;
  if(!instruction.empty())ffpr::say(instruction,true);
  return;
 }
 if(ready()){
  walk_after_event=false;
  if(exdeath_auto_chest&&autowalk::following_guide()){autowalk::cancel(true);stop(false);return;}
  if(follow_walk&&autowalk::following_guide()){
   if(!instruction.empty())ffpr::say(instruction,true);
   return;
  }
  follow_walk=ui::prefs::autowalk_enabled();
  refresh(true);
 }
}
void next_pyramid_chest(bool walking, bool continued)
{
 if(!ready()||field::current_map_id()!=pyramid_timed_map)return;
 field::baked_nav::MapGoal goal;
 if(continued){
  field::TargetKind kind;
  std::wstring name;
  if(!field::baked_nav::pending_goal(goal,kind,name))return;
 }else{
  const auto selected=field::selected();
  if(!selected.valid)return;
  goal.map_id=selected.remote_map_id?selected.remote_map_id:pyramid_timed_map;
  goal.cell={selected.cell_layer,selected.cell_x,selected.cell_y};
  if(!selected.remote_map_id&&!field::baked_nav::cell_at(field::map_handle(),selected.position,goal.cell))return;
  goal.entity_id=selected.entity_id;
 }
 if(!field::pyramid_routes::timed_passage_chest(goal.map_id,goal.entity_id,goal.cell))return;
 goal.object_type=int(field::baked::ObjType::TreasureBox);
 const bool same=pyramid_chest&&pyramid_chest->map_id==goal.map_id&&pyramid_chest->entity_id==goal.entity_id;
 if(same&&autowalk::following_guide()){
  if(!instruction.empty())ffpr::say(instruction,true);
  return;
 }
 if(!same)stop(false);
 pyramid_chest=std::move(goal);
 follow_walk=walking&&ui::prefs::autowalk_enabled();
 refresh(true);
}
void move() {
 if(active&&rule_id==L"boko_lap") {
  if(!preview||!ready()||autowalk::following_guide())return;
  const auto bank=boko_bank(field::current_map_id());
  if(!bank){stop(false);return;}
  field::baked_route::Cell at;
  if(!field::baked_nav::player_cell(field::map_handle(),field::player(),at)||at!=preview->cell)return;
  const auto checkpoint=std::find_if(boko::checkpoints.begin(),boko::checkpoints.end(),
      [&](const auto& point){return point.entity==preview->entity_id;});
  if(checkpoint!=boko::checkpoints.end()&&
     field::map_state::ready_scenario_flag(*bank+1+static_cast<int>(checkpoint-boko::checkpoints.begin()))==1){
   retire();invalidate();
  }
  return;
 }
 // Only the policy's one-cell step-off waypoint needs movement observation.
 // Script controls advance on native ready events, never proximity alone.
 if(!active||(follow_walk&&autowalk::following_guide())||!observe_waypoint_arrival||!preview||preview->entity_id>=0||preview->map_id!=field::current_map_id()||!ready())return;
 field::baked_route::Cell at;if(field::baked_nav::player_cell(field::map_handle(),field::player(),at)&&at==preview->cell){retire();invalidate();}
}
int install() {
 actions::define("GameModule.PuzzleGuidePolicyChanged",[]{stop(false);});
 actions::define("GameModule.PuzzleGuide",[]{hooks::guarded("FF5.Library.Next",[]{next();});});
 actions::define("GameModule.PyramidChestDirections",[]{next_pyramid_chest(false,false);});
 actions::define("GameModule.PyramidChestWalk",[]{next_pyramid_chest(true,false);});
 actions::define("GameModule.PyramidChestContinue",[]{next_pyramid_chest(true,true);});
 actions::define("GameModule.PyramidChestContinueDirections",[]{next_pyramid_chest(false,true);});
 actions::define("GameModule.PyramidChestSelectionChanged",[]{if(pyramid_chest)stop(false);});
 actions::define("GameModule.StopPuzzleGuide",[]{stop(true);});
 actions::define("GameModule.PuzzleGuideMove",[]{if(active)move();});
 actions::define("GameModule.GuidedWalkArrived",[]{if(follow_walk)move();});
 actions::define("GameModule.FieldStateChanged",[]{invalidate();});
 actions::define("GameModule.GuidedWalkReturnedAfterBattle",[]{if(follow_karnak)replan_karnak();else if(follow_walk)invalidate();});
 actions::define("GameModule.GuidedWalkCancelled",[]{if(exdeath_auto_chest||pyramid_chest)stop(false);else follow_walk=windowed_walk=false;});
 actions::define("GameModule.AutowalkDisabled",[]{
  walk_after_event=false;
  if(exdeath_auto_chest){exdeath_auto_chest.reset();exdeath_landing.reset();resume_readout=true;invalidate();return;}
  if(!follow_walk&&!follow_karnak)return;
  follow_walk=windowed_walk=follow_karnak=false;
  // Turning off an active guided walk requests one spoken replacement.
  resume_readout=true;
  invalidate();
 });
 actions::define("Settings.Changed.KarnakEscapeRoute",[]{replan_karnak();});
 queries::define("GameModule.HasPuzzleGuide",[]{return supports(field::current_map_id());});
 queries::define("GameModule.PuzzleGuideActive",[]{return active;});
 queries::define("GameModule.PuzzleGuideDuringEvent",[]{return during_event();});
 events::on(events::Kind::MapChanging,[]{
  if(pyramid_chest)stop(false);
  if(active&&timed_map==pyramid_timed_map){guide_readout.cancel();retire();resume_readout=true;}
  stop_timed_phase();frame::cancel_label(exdeath_timing_label);
  exdeath_auto_chest.reset();exdeath_landing.reset();exdeath_manual_cue.reset();
  if(active){finish_departed=finish_map&&finish_source==field::current_map_id();++context;work.interrupt();}
 });
 events::on(events::Kind::MenuOpened,[]{if(exdeath_auto_chest)stop(false);});
 for(auto event:{events::Kind::MapChanged,events::Kind::BattleEnd,events::Kind::DialogueClosed,events::Kind::MenuClosed})
  events::on(event,[]{invalidate();});
 events::on(events::Kind::BattleEntering,[]{
  if(active&&timed_map==pyramid_timed_map){
   guide_readout.cancel();retire();instruction=wait_note(pyramid_timed_map);resume_readout=true;
  }
  stop_timed_phase();frame::cancel_label(exdeath_timing_label);
  if(active){++context;work.interrupt();}
 });
 events::on(events::Kind::TitleScreen,[]{stop(false);});
 events::on(events::Kind::SceneLoaded,[]{if(field::scene_name()==L"Title")stop(false);});
 return 0;
}
core::Install installed{"FF5.LibraryGuide",&install,516,game::kFF5};
}
}
