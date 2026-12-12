// check-sources: field/map_state_program.cpp field/baked_map.cpp field/baked_router.cpp json.cpp text.cpp ../games/ff5/library_model.cpp ../games/ff5/catapult_model.cpp ../games/ff5/stone_model.cpp ../games/ff5/book_model.cpp ../games/ff5/pyramid_model.cpp ../games/ff5/jachol_model.cpp ../games/ff5/mechanics_model.cpp
// Actual native-reader + Library adapter. Native-shaped fields only; no game.
#define FFPR_LIBRARY_OWNER_CHECK
#define main retained_mapstate_native_main
#include "mapstate_native_check.cpp"
#undef main
#include "../src/games/ff5/library_guide.cpp"
#include "../src/core/fieldnav/route_readout.cpp"
namespace owner {
bool ready=true,menu=false,battle=false,busy=false,position_valid=true;
bool nav_guidance=true,other_guidance=true;
bool automatic_readout=true,full_readout=false;
int route_legs=3;
field::Target selected_entity;
field::VehicleState vehicle;
int timing_tones = 0;
bool timing_audio = true;
std::optional<field::baked_route::Cell> blocked_stop;
std::function<std::optional<bool>(double)> timed_window;
std::function<void()> timed_sent;
bool auto_walk=false,auto_interact=false,walk_active=false,mod_menu_open=false;
int karnak_route=0;
std::optional<int> karnak_time;
std::optional<field::baked_nav::MapGoal> walking_goal;
std::optional<field::baked_nav::MapGoal> pending_chest;
std::optional<field::baked_nav::MapGoal> remembered_chest;
bool walking_keeps_destination=false;
double window_deadline=0.;
double phase_test_time=1.;int interruptions=0;
std::map<std::string,actions::Fn> actions;
std::map<std::string,std::function<bool()>> queries;
std::map<int,std::pair<std::string,frame::Step>> tasks;int next_task=0;
std::vector<frame::Task> posts,jobs;
std::vector<std::wstring> spoken;
std::vector<field::baked_nav::GuideTarget> targets;
std::function<void(field::PathInfo)> publish;
std::optional<field::baked_nav::MapGoal> beacon;
field::baked_route::Cell position{1,8,12};int routes=0,clears=0,cases=0;
std::vector<std::wstring> names;std::vector<fixture::ControlProperty> properties;std::vector<fixture::Control> actors;
thread_local std::wstring locale=L"en";
void check(bool value,const char* why){++cases;fixture::expect(value,why);}
void event(events::Kind kind){for(const auto& fn:fixture::event_handlers[kind])fn();}
void pulse(){std::vector<int> ids;for(const auto& [id,task]:tasks)ids.push_back(id);for(int id:ids){auto it=tasks.find(id);if(it!=tasks.end()&&!it->second.second())tasks.erase(id);}}
void drain(){auto work=std::move(jobs);jobs.clear();std::thread worker([&]{for(auto& fn:work)fn();});worker.join();auto ready_posts=std::move(posts);posts.clear();for(auto& fn:ready_posts)fn();}
bool same(const field::baked_nav::MapGoal& a,const field::baked_nav::MapGoal& b){return a.map_id==b.map_id&&a.cell==b.cell&&a.entity_id==b.entity_id&&a.raw_name==b.raw_name;}
void respond(size_t index=0,int next_map=0,int steps=0){if(!publish||index>=targets.size()){check(false,"a real pending route is required for publication");return;}field::PathInfo path;path.success=true;path.guidance_index=int(index);path.description=L"Owned route";path.guidance=targets[index].instruction;path.next_map_id=next_map;path.step_count=steps;
 field::route_progress::Phase phase;phase.cells={position};path.walk_phases.push_back(std::move(phase));
 beacon=targets[index].goal;auto callback=std::move(publish);publish={};callback(std::move(path));}
void native_scene(int map) {
 fixture::current_map=map;fixture::running_game=game::Id::FF5;fixture::hidden_control=fixture::hidden_parent=fixture::bad_control=fixture::missing_control=fixture::dead_control=false;
 names.clear();properties.clear();actors.clear();fixture::controls.clear();names.reserve(64);properties.reserve(64);actors.reserve(64);
 json::Value records;json::parse(fixture::read("data/ff5/mapstate.json"),records);field::map_state::Flags values;values.scenario.fill(0);values.global.fill(0);values.local.fill(0);values.area.fill(0);values.treasure.fill(0);
 for(int bit=0;bit<1024;++bit)values.scenario[size_t(bit)]=(fixture::scenario.values[size_t(bit)/32]>>(bit%32))&1;
 for(size_t i=0;i<values.area.size()&&i<fixture::area.values.size();++i)values.area[i]=fixture::area.values[i];
 const auto* room=field::baked::submap_by_map_id(map);if(!room)return;
 const auto* record=records.get(field::baked::name_of(*room));const auto selected=record?field::map_state::project(*record,values):field::map_state::Selection{};
 // Build native-shaped actors from the independently baked identities and
 // actual initializer group/Hide facts, never the guide's watched-ID list.
 for(const auto& object:field::baked::grids(*room).objects) {
  if(object.entity_id()<=0||(object.type!=field::baked::ObjType::Event&&object.type!=field::baked::ObjType::Entity&&object.type!=field::baked::ObjType::NPC))continue;
  const auto group=field::baked::str(object.group);if(group!=L"entity_default"&&!selected.groups.count(group))continue;
  names.push_back(field::baked::object_identifier(object));properties.push_back({object.entity_id(),&names.back()});
  const auto entry=selected.entities.find(object.entity_id());const bool hidden=entry!=selected.entities.end()&&entry->second.visible==false;
  actors.push_back({&properties.back(),hidden});fixture::controls.push_back(&actors.back());
 }
}
void flags(std::initializer_list<int> set){fixture::scenario.values.fill(0);for(int bit:set)fixture::scenario.values[size_t(bit)/32]|=1u<<(bit%32);}
}
namespace modtext {
LocaleScope::LocaleScope(std::wstring language){previous_=owner::locale;owner::locale=std::move(language);}
LocaleScope::~LocaleScope(){owner::locale=*previous_;}
const std::wstring& lang(){return owner::locale;}
std::wstring T(std::wstring_view value){return std::wstring(value);}
std::wstring TF(std::wstring_view key,std::initializer_list<std::wstring> args){std::wstring out(key);int i=0;for(const auto& arg:args){auto token=L"{"+std::to_wstring(i++)+L"}";auto at=out.find(token);if(at!=out.npos)out.replace(at,token.size(),arg);}return out;}
}
namespace data {bool game_data_ready(){return true;}}
namespace settings {
int get_int(const char* key,int fallback){const std::string_view name=key;return name==ff5::karnak::preference?owner::karnak_route:name==ui::prefs::kRouteLegsPerReadout?owner::route_legs:fallback;}
bool get_bool(const char* key,bool fallback){
 const std::string_view name=key;
 if(name==ui::prefs::kNavigationPuzzleGuidance)return owner::nav_guidance;
 if(name==ui::prefs::kOtherPuzzleGuidance)return owner::other_guidance;
 if(name==ui::prefs::kAutowalk)return owner::auto_walk;
 if(name==ui::prefs::kAutoInteract)return owner::auto_interact;
 if(name==ui::prefs::kAutoRouteReadout)return owner::automatic_readout;
 if(name==ui::prefs::kFullRouteReadout)return owner::full_readout;
 return fallback;
}
}
namespace ffpr::ff5 {std::optional<int> karnak_seconds_remaining(){fixture::native();return owner::karnak_time;}}
namespace ffpr::fieldnav::autowalk {
bool active(){return owner::walk_active;}
bool following_guide(){return owner::walk_active&&!owner::walking_keeps_destination;}
void cancel(bool){owner::walk_active=owner::walking_keeps_destination=false;}
void start(const field::PathInfo& path,const field::baked_nav::MapGoal* goal,field::TargetKind,const std::wstring&,bool keep) {
    fixture::native();
    owner::check(goal && keep==(path.next_map_id==425),"only the final Pyramid stair hands the selected chest to the ordinary walker");
    if (goal) owner::walking_goal=*goal;
    owner::walking_keeps_destination=keep;
    owner::walk_active=goal!=nullptr;
}
bool start_timed_step(const field::PathInfo& path,std::function<std::optional<bool>(double)> window,std::function<void()> sent) {
    fixture::native();
    owner::timed_window=std::move(window);owner::timed_sent=std::move(sent);
    return owner::walk_active=path.success&&path.step_count==1;
}
bool start_windowed_guide_leg(const field::PathInfo& path,double safe_until) {
    fixture::native();
    owner::window_deadline=safe_until;
    return owner::walk_active=path.success;
}
}
namespace field {
void* player(){fixture::native();return reinterpret_cast<void*>(1);}
VehicleState current_vehicle(){fixture::native();return owner::vehicle;}
Target selected(){fixture::native();return owner::selected_entity;}
std::wstring translate_entity_name_snapshot(const std::wstring& value){return value;}
const std::wstring& scene_name(){static std::wstring scene=L"Field";return scene;}
}
namespace sound {
bool play_puzzle_timing_cue(){fixture::native();if(!owner::timing_audio)return false;++owner::timing_tones;return true;}
}
namespace log_ { void write(const char*,...) {} }
namespace field::baked_nav {
bool walk_edge(void*,void*,const baked_route::Cell&,const baked_route::Cell& to,bool,
               route_progress::VehicleAction,int,unity::Vec2*){fixture::native();return owner::blocked_stop!=to;}
unity::Vec3 world_of(void*,const baked_route::Cell& cell){return {float(cell.x),float(cell.y),0};}
bool prepared(){return true;}
void interrupt_requests(){++owner::interruptions;}
bool player_cell(void*,void*,baked_route::Cell& cell){fixture::native();cell=owner::position;return owner::position_valid;}
bool cell_at(void*,unity::Vec3 position,baked_route::Cell& cell){
 fixture::native();cell={1,int(position.x),int(position.y)};return owner::position_valid;
}
bool pending_goal(MapGoal& goal,TargetKind& kind,std::wstring&){
 fixture::native();if(!owner::pending_chest)return false;
 goal=*owner::pending_chest;kind=TargetKind::Interact;return true;
}
void remember_destination(const MapGoal& goal,TargetKind kind,const std::wstring&){
 fixture::native();owner::check(kind==TargetKind::Interact,"the selected chest keeps its interaction kind across the stair");
 owner::remembered_chest=goal;
}
void clear_preview_destination(const MapGoal& goal){++owner::clears;if(owner::beacon&&owner::same(goal,*owner::beacon))owner::beacon.reset();}
void request_guidance(std::vector<GuideTarget> targets,std::function<void(PathInfo)> publish,const map_state::Flags*,const DefenseContext*){
 fixture::native();++owner::routes;owner::targets=std::move(targets);owner::publish=std::move(publish);}
}
namespace ffpr {
void say(std::wstring_view value,bool){fixture::native();owner::spoken.emplace_back(value);}
void say(std::wstring_view value,bool interrupt,speech::Timing){say(value,interrupt);}
void say_sequence(std::vector<std::wstring> values,bool interrupt,speech::Timing){for(const auto& value:values)say(value,interrupt);}
}
namespace menu_state {bool any_active(){return owner::menu;}}
namespace ffpr::system {bool input_transition_blocked(){return !owner::ready;}}
namespace actions {
void define(const char* name,Fn fn){owner::actions[name]=std::move(fn);}
bool defined(const char* name){return owner::actions.count(name)>0;}
bool run(const char* name){const auto it=owner::actions.find(name);if(it==owner::actions.end())return false;it->second();return true;}
}
namespace queries {
void define(const char* name,std::function<bool()> fn){owner::queries[name]=std::move(fn);}
bool is(const char* name){if(std::string(name)=="GameStatePatches.IsFieldNavigationReady")return owner::ready;
 if(std::string(name)=="GameStatePatches.IsInputTransitionBlocked")return !owner::ready;
 if(std::string(name)=="BattleStateHelper.IsInBattle")return owner::battle;
 if(std::string(name)=="ModMenu.IsOpen")return owner::mod_menu_open;
 const auto it=owner::queries.find(name);return it!=owner::queries.end()&&it->second();}
}
namespace frame {
double now(){return owner::phase_test_time;}
int every_frame(Step step,const char* label,int){const int id=++owner::next_task;owner::tasks[id]={label,std::move(step)};return id;}
void cancel_label(const char* prefix){for(auto it=owner::tasks.begin();it!=owner::tasks.end();)if(it->second.first.rfind(prefix,0)==0)it=owner::tasks.erase(it);else ++it;}
void post(Task task){owner::posts.push_back(std::move(task));}
}
namespace background {bool post(std::function<void()> job,Lane lane){owner::check(lane==Lane::Navigation,"Library work stays on Navigation");if(owner::busy)return false;owner::jobs.push_back(std::move(job));return true;}}
#ifndef FFPR_LIBRARY_OWNER_MAIN
#define FFPR_LIBRARY_OWNER_MAIN main
#endif
int FFPR_LIBRARY_OWNER_MAIN(){
 std::setvbuf(stdout,nullptr,_IONBF,0);
 using namespace owner;
 if(retained_mapstate_native_main())return 1;fixture::wrong_owner=0;
 auto data=fixture::read("data/ff5/maps.bin");if(!field::baked::load(data.data(),data.size())||!json::parse(fixture::read("data/ff5/puzzles.json"),fixture::records))return 2;
 fixture::current=&fixture::storage;fixture::storage.scenario=&fixture::scenario_flags;fixture::scenario_flags.bits=&fixture::scenario;fixture::scenario_flags.length=1024;fixture::scenario.length=128;
 ff5::library::installed.fn();flags({});native_scene(275);
 position={1,8,11};  // Native B1 arrival in the failure log.
 const int before=fixture::native_control_reads;actions::run("GameModule.PuzzleGuide");
 check(fixture::native_control_reads-before==8,"one explicit upper capture reads exactly eight controls");
 check(jobs.size()==1&&routes==0,"no layout or route work runs inline on native owner");
 drain();check(routes==1&&!targets.empty()&&targets.front().goal.entity_id==9,
               "the logged B1 position resolves the live accessor and selects the first bookshelf");
 respond();check(beacon.has_value(),"first published guide retains beacon preview");
 const auto first_speech=spoken.size();actions::run("GameModule.PuzzleGuide");drain();respond();
 check(spoken.size()==first_speech+1&&beacon.has_value(),"identical explicit repeat speaks and does not erase its new preview");
 menu=true;ready=false;const int before_repeat=fixture::native_control_reads;actions::run("GameModule.PuzzleGuide");
 check(fixture::native_control_reads==before_repeat&&spoken.size()==first_speech+2,"menu repeat uses owned instruction without a native layout read");menu=false;
 for(int i=0;i<30;++i)actions::run("GameModule.FieldStateChanged");
 check(tasks.size()==1,"one ready continuation coalesces a native event burst");
 for(int i=0;i<100;++i)pulse();check(fixture::native_control_reads==before_repeat,"blocked frames never poll the layout");
 ready=true;pulse();check(fixture::native_control_reads==before_repeat+8,"one ready capture after the complete event burst");drain();respond();
 const auto before_move=fixture::native_control_reads;for(int i=0;i<100;++i)actions::run("GameModule.PuzzleGuideMove");
 check(fixture::native_control_reads==before_move&&tasks.empty(),"ordinary movement never scans controls or treats contact proximity as completion");
 actions::run("GameModule.PuzzleGuide");const auto before_cancel=spoken.size();event(events::Kind::MapChanging);drain();
 check(spoken.size()==before_cancel,"map epoch rejects queued stale advice");
 const auto watched=std::find_if(properties.begin(),properties.end(),[](const auto& value){return value.id==9;});
 if(watched==properties.end())return 2;
 const auto original=watched->name;std::wstring wrong=L"unrelated control";watched->name=&wrong;
 const auto incomplete=ff5::library::capture();bool missing=false;for(size_t i=0;i<8;++i)missing|=!incomplete.hidden[i];
 check(missing,"exact native raw identity mismatch stays unknown");watched->name=original;
 fixture::controls.assign(65,&fixture::control);const auto over=fixture::native_control_reads;const auto malformed=ff5::library::capture();
 check(fixture::native_control_reads==over,"over-budget native list is rejected before any control lookup");check(!malformed.hidden[0],"over-budget actor list never establishes a completed operation");native_scene(275);
 position_valid=false;actions::run("GameModule.PuzzleGuide");check(spoken.back()==L"Navigation data is loading","missing actual player position gives a loading answer");position_valid=true;
 flags({48,49,163,396});native_scene(283);position={1,5,10};actions::run("GameModule.PuzzleGuide");drain();
 check(!targets.empty()&&targets.front().goal.entity_id==1,"Byblos49 continues to actual Mid interaction instead of declaring completion");respond();
 flags({50});native_scene(272);actions::run("GameModule.PuzzleGuide");drain();
 check(spoken.back()==L"Puzzle guide finished"&&!queries::is("GameModule.PuzzleGuideActive"),"Mid50 plus actual exterior ends guide");
 native_scene(256);check(!queries::is("GameModule.HasPuzzleGuide"),"independent engine-room authored guide remains available");
 flags({});native_scene(275);position={1,8,12};actions::run("GameModule.PuzzleGuide");actions::run("GameModule.StopPuzzleGuide");drain();
 check(!queries::is("GameModule.PuzzleGuideActive")&&tasks.empty(),"stop retires callbacks and ready work");
 flags({48,163,396});native_scene(281);position={1,5,13};
 const auto lower_before=fixture::native_control_reads;auto lower=ff5::library::capture();
 check(lower.map==281&&fixture::native_control_reads==lower_before+5,"lower observation reads exactly five controls");
 check(std::all_of(lower.hidden.begin(),lower.hidden.begin()+5,[](auto value){return value.has_value();}),"every exact lower control resolves in the native initialized group");
 const auto lower_actor=std::find_if(actors.begin(),actors.end(),[](const auto& actor){return actor.property->id==13;});
 if(lower_actor==actors.end())return 2;
 lower_actor->own_hidden=!lower_actor->own_hidden;auto shifted=ff5::library::capture();
 check(shifted.hidden[0]!=lower.hidden[0],"per-control native visibility distinguishes the flagless lower layout");
 fixture::hidden_parent=true;const auto parent=ff5::library::capture();
 check(!parent.hidden[0],"an inactive parent cannot establish a lower-layout receipt");fixture::hidden_parent=false;
 actions::run("GameModule.StopPuzzleGuide");flags({});native_scene(275);position={1,8,12};busy=true;
 const auto busy_before=fixture::native_control_reads;actions::run("GameModule.PuzzleGuide");const auto busy_routes=routes;
 for(int i=0;i<40;++i)pulse();
 check(jobs.empty()&&routes==busy_routes&&fixture::native_control_reads==busy_before+8,"busy Navigation retries the owned job without inline work or repeated native capture");
 busy=false;pulse();drain();check(routes==busy_routes+1,"queued Library advice resumes when Navigation accepts it");respond();
 actions::run("GameModule.PuzzleGuide");drain();auto stale_route=std::move(publish);publish={};
 const auto route_speech=spoken.size();event(events::Kind::MapChanging);field::PathInfo stale;stale.success=true;stale.guidance_index=0;stale.description=L"Stale";
 if(!stale_route)return 2;stale_route(stale);check(spoken.size()==route_speech,"map cancellation rejects an already-requested route continuation");
 actions::run("GameModule.StopPuzzleGuide");
 // Native-shaped post-operation witness275:0:131 is independently present in
 // the closed comparison graph. Its occupied next contact is14, not9: native9
 // has already hidden itself. A ready position on9 with fresh-entry visibility
 // was not a valid witness for the table's step-off operation.
 for(size_t i=0;i<ff5::library::controls(275).size();++i){const auto& watched=ff5::library::controls(275)[i];
  for(auto& actor:actors)if(actor.property->id==watched.id&&*static_cast<const std::wstring*>(actor.property->name)==watched.raw)actor.own_hidden=bool((131>>i)&1);
 }
 const auto* upper=field::baked::submap_by_map_id(275);const auto contact=std::find_if(field::baked::grids(*upper).objects.begin(),field::baked::grids(*upper).objects.end(),[](const auto& object){return object.entity_id()==14&&field::baked_route::step_event(object);});
 if(contact==field::baked::grids(*upper).objects.end())return 2;position={contact->layer,contact->tx,contact->ty};
 actions::run("GameModule.PuzzleGuide");drain();const auto waypoint=std::find_if(targets.begin(),targets.end(),[](const auto& target){return target.goal.entity_id<0;});
 check(waypoint!=targets.end(),"standing on a contact offers the actual policy step-off alternative");
 if(waypoint!=targets.end()){
  const auto index=size_t(waypoint-targets.begin());const auto destination=waypoint->goal.cell;respond(index);
  const auto step_reads=fixture::native_control_reads;position=destination;actions::run("GameModule.PuzzleGuideMove");
  check(!beacon&&tasks.size()==1&&fixture::native_control_reads==step_reads,"step-off arrival retires its preview and schedules native-ready continuation without scanning controls");
  pulse();check(fixture::native_control_reads==step_reads+8,"one ready continuation captures the layout after the physical step-off");drain();respond();
 }
 event(events::Kind::TitleScreen);check(!queries::is("GameModule.PuzzleGuideActive")&&tasks.empty(),"title retirement cancels all Library ownership");
 flags({});native_scene(293);check(queries::is("GameModule.HasPuzzleGuide"),"same FFV owner dispatches the Catapult leaf");
 const auto cat_reads=fixture::native_control_reads;const auto cat_routes=routes;actions::run("GameModule.PuzzleGuide");
 check(fixture::native_control_reads==cat_reads+5&&jobs.size()==1&&routes==cat_routes,"Catapult captures exactly five controls without inline policy or routing");
 drain();check(!targets.empty()&&targets.front().goal.entity_id==30,"Catapult starts at the required planter, not the optional hint switch");respond();
 const auto cat_repeat=fixture::native_control_reads;const auto cat_speech=spoken.size();menu=true;ready=false;actions::run("GameModule.PuzzleGuide");
 check(fixture::native_control_reads==cat_repeat&&spoken.size()==cat_speech+1,"Catapult native-menu repeat uses owned advice");
 for(int i=0;i<30;++i)actions::run("GameModule.FieldStateChanged");for(int i=0;i<30;++i)pulse();
 check(tasks.size()==1&&fixture::native_control_reads==cat_repeat,"Catapult blocked event burst coalesces without observation polling");
 menu=false;ready=true;pulse();drain();respond();
 const auto cat_moves=fixture::native_control_reads;for(int i=0;i<100;++i)actions::run("GameModule.PuzzleGuideMove");
 check(fixture::native_control_reads==cat_moves,"Catapult movement never scans controls");
 position_valid=false;actions::run("GameModule.PuzzleGuide");check(spoken.back()==L"Navigation data is loading"&&jobs.empty()&&!beacon,"Catapult missing current position retires the preview and never guesses entry contact");position_valid=true;
 flags({309,310,311});native_scene(293);actions::run("GameModule.PuzzleGuide");drain();
 check(!targets.empty()&&targets.front().goal.entity_id==23&&targets.front().goal.cell.x==-2,"Catapult retains exact staged book identity for authoritative live-pose routing");respond();
 flags({309,310,311,312});native_scene(293);actions::run("GameModule.PuzzleGuide");drain();
 check(!targets.empty()&&targets.front().goal.entity_id==18,"Catapult native book receipt selects final switch");respond();
 flags({313});native_scene(293);fixture::controls.clear();const auto done_reads=fixture::native_control_reads;actions::run("GameModule.PuzzleGuide");drain();
 check(spoken.back()==L"Puzzle guide finished"&&!queries::is("GameModule.PuzzleGuideActive")&&fixture::native_control_reads==done_reads,"Catapult final native receipt finishes without obsolete actor dependencies");
 flags({});native_scene(293);actions::run("GameModule.PuzzleGuide");const auto before_switch=spoken.size();event(events::Kind::MapChanging);native_scene(275);drain();
 check(spoken.size()==before_switch,"map change rejects queued advice from the other FFV leaf");actions::run("GameModule.StopPuzzleGuide");
 flags({});native_scene(371);check(queries::is("GameModule.HasPuzzleGuide"),"same FFV owner supports Ghido");
 const auto stone_reads=fixture::native_control_reads;actions::run("GameModule.PuzzleGuide");drain();
 check(fixture::native_control_reads==stone_reads&&!targets.empty()&&targets.front().goal.entity_id==28,"Ghido reads seven story bits without scanning chest actors");respond();
 flags({176,179});native_scene(371);actions::run("GameModule.PuzzleGuide");drain();check(!targets.empty()&&targets.front().goal.entity_id==30,"carried stone selects native northwest chest");respond();
 flags({174,176});native_scene(371);actions::run("GameModule.PuzzleGuide");drain();check(!targets.empty()&&targets.front().goal.map_id==370&&targets.front().goal.entity_id==15,"NW receipt selects the actual first switch");respond();
 native_scene(372);const auto gate_reads=fixture::native_control_reads;actions::run("GameModule.PuzzleGuide");drain();
 check(fixture::native_control_reads==gate_reads+1&&!targets.empty()&&targets.front().goal.entity_id==15,"secret-stair floor observes only exact current gate11");respond();
 const auto gate=std::find_if(actors.begin(),actors.end(),[](const auto& actor){return actor.property->id==11;});if(gate==actors.end())return 2;gate->own_hidden=true;
 actions::run("GameModule.FieldStateChanged");pulse();drain();check(!targets.empty()&&targets.front().goal.map_id==373,"native hidden-gate receipt selects the final physical exit");respond();
 native_scene(373);fixture::controls.clear();const auto final_reads=fixture::native_control_reads;actions::run("GameModule.PuzzleGuide");drain();
 check(spoken.back()==L"Puzzle guide finished"&&fixture::native_control_reads==final_reads&&!queries::is("GameModule.PuzzleGuideActive"),"actual final floor retires Ghido observations and owner");
 flags({});native_scene(160);check(queries::is("GameModule.HasPuzzleGuide"),"same FFV owner supports Surgate");
 const auto book_reads=fixture::native_control_reads;actions::run("GameModule.PuzzleGuide");check(jobs.size()==1&&fixture::native_control_reads==book_reads+3,"Surgate observes exactly three outstanding floor books before worker dispatch");drain();
 check(!targets.empty()&&targets.front().goal.entity_id==17,"empty arrangement selects first native book");respond();
 const auto book_repeat=fixture::native_control_reads;const auto book_speech=spoken.size();menu=true;ready=false;actions::run("GameModule.PuzzleGuide");
 check(fixture::native_control_reads==book_repeat&&spoken.size()==book_speech+1,"Surgate menu repeat uses the current owned instruction");
 for(int i=0;i<30;++i)actions::run("GameModule.FieldStateChanged");for(int i=0;i<30;++i)pulse();check(tasks.size()==1&&fixture::native_control_reads==book_repeat,"Surgate native-ready invalidations coalesce without blocked-frame actor scans");menu=false;ready=true;pulse();drain();respond();
 const auto book_moves=fixture::native_control_reads;for(int i=0;i<100;++i)actions::run("GameModule.PuzzleGuideMove");check(fixture::native_control_reads==book_moves,"Surgate ordinary movement never scans books");
 flags({524});native_scene(160);const auto held_reads=fixture::native_control_reads;actions::run("GameModule.PuzzleGuide");drain();check(fixture::native_control_reads==held_reads+2&&targets.size()==3&&targets.front().goal.entity_id==21,"held book retires its floor actor and selects exact native shelf alternatives");respond();
 flags({});native_scene(160);const auto lost=std::find_if(actors.begin(),actors.end(),[](const auto& a){return a.property->id==17;});if(lost==actors.end())return 2;lost->own_hidden=true;
 actions::run("GameModule.PuzzleGuide");drain();check(!targets.empty()&&targets.front().goal.entity_id==1,"actual missing book selects the real reset exit");respond();
 native_scene(159);const auto corridor_reads=fixture::native_control_reads;actions::run("GameModule.PuzzleGuide");drain();check(fixture::native_control_reads==corridor_reads&&!targets.empty()&&targets.front().goal.map_id==160&&targets.front().goal.entity_id<0,"return corridor uses a safe future-floor waypoint with no actor reads");respond();
 flags({521,522,523});native_scene(160);const auto final_wall=std::find_if(actors.begin(),actors.end(),[](const auto& a){return a.property->id==58;});if(final_wall==actors.end())return 2;final_wall->own_hidden=false;
 const auto librarian_reads=fixture::native_control_reads;actions::run("GameModule.PuzzleGuide");drain();check(fixture::native_control_reads==librarian_reads+1&&!targets.empty()&&targets.front().goal.entity_id==20,"complete arrangement observes only wall58 before the librarian action");respond();
 final_wall->own_hidden=true;actions::run("GameModule.FieldStateChanged");pulse();drain();check(spoken.back()==L"Puzzle guide finished"&&!queries::is("GameModule.PuzzleGuideActive"),"actual native wall receipt completes Surgate and retires preview");
 native_scene(159);fixture::controls.clear();const auto outside_reads=fixture::native_control_reads;actions::run("GameModule.PuzzleGuide");drain();check(spoken.back()==L"Puzzle guide finished"&&fixture::native_control_reads==outside_reads,"completed corridor retires all earlier actor dependencies");
 ff5::library::stop(false);flags({});native_scene(293);actions::run("GameModule.PuzzleGuide");drain();auto held_type_route=publish;
 other_guidance=false;actions::run("GameModule.PuzzleGuidePolicyChanged");const auto quiet=spoken.size();
 if(held_type_route){field::PathInfo p;p.success=true;p.guidance_index=0;p.guidance=L"Stale clue";held_type_route(p);}
 check(!ff5::library::active&&spoken.size()==quiet,"non-navigation toggle quietly retires held Catapult work");
 const int old_calls=fixture::native_control_reads,old_routes=routes;actions::run("GameModule.PuzzleGuide");
 check(fixture::native_control_reads==old_calls&&routes==old_routes&&spoken.back()==L"Non-navigation puzzle guidance is off","disabled clue solution does not scan actors or route");
 nav_guidance=false;other_guidance=true;native_scene(272);actions::run("GameModule.PuzzleGuide");
 check(!ff5::library::active&&spoken.back()==L"Navigation puzzle guidance is off","library maze has independent navigation ownership");
 nav_guidance=other_guidance=true;
 auto_walk=true;karnak_time=600;flags({42,43,46,353});native_scene(102);position={1,4,7};
 fixture::storage.treasure=&fixture::treasure_flags;fixture::treasure_flags.bits=&fixture::treasure;
 fixture::treasure_flags.length=1024;fixture::treasure.length=128;fixture::treasure.values.fill(0);
 actions::run("GameModule.PuzzleGuide");drain();
 check(!targets.empty()&&targets[0].goal.map_id==100&&targets[0].goal.entity_id==7,
       "the default Karnak route starts with Ribbon");
 respond();
 check(walk_active&&walking_goal&&walking_goal->entity_id==7,
       "Shift+G hands the finished route to autowalk");
 const int before_chest=routes;
 native_scene(100);position={1,7,15};
 event(events::Kind::MapChanged);event(events::Kind::BattleEnd);pulse();drain();
 check(routes==before_chest,"an active guided walk keeps its own floor and battle continuation");
 walk_active=false;
 actions::run("GameModule.FieldStateChanged");pulse();drain();
 check(routes==before_chest,"proximity or a canceled walk does not advance the treasure queue");
 fixture::treasure.values[88/32]|=1u<<(88%32);karnak_time=510;
 actions::run("GameModule.FieldStateChanged");pulse();drain();
 check(routes==before_chest+1&&!targets.empty()&&targets[0].goal.map_id==108,
       "the native Ribbon receipt advances once to the Elven Mantle");
 respond();
 mod_menu_open=true;karnak_route=int(ff5::karnak::Route::EquipmentOnly);
 actions::run("Settings.Changed.KarnakEscapeRoute");pulse();drain();
 check(!walk_active&&routes==before_chest+1,"a menu choice waits to plan until the overlay closes");
 mod_menu_open=false;pulse();drain();
 check(routes==before_chest+2&&!targets.empty()&&targets[0].goal.map_id==108,
       "closing the mod menu applies the new route choice to the current walk");
 respond();
 walk_active=false;karnak_time=180;
 actions::run("GameModule.GuidedWalkReturnedAfterBattle");pulse();drain();
 check(routes==before_chest+3&&!targets.empty()&&targets[0].goal.entity_id==29,
       "returning from an en-route battle at 3:00 sends the guide to the courtyard");
 respond();
 actions::run("GameModule.StopPuzzleGuide");
 check(!walk_active,"stopping Karnak guidance releases only its owned walk");
 auto_walk=false;karnak_route=0;karnak_time=181;
 fixture::treasure.values.fill(0);native_scene(102);position={1,4,7};
 const int manual_routes=routes;
 actions::run("GameModule.PuzzleGuide");drain();
 check(routes==manual_routes+1&&!targets.empty()&&targets[0].goal.entity_id==7,
       "manual guidance selects the same equipment-first objective");
 respond();
 check(!walk_active&&spoken.back()==L"Owned route. Open the chest.","manual guidance speaks without starting Autowalk");
 karnak_time=180;phase_test_time+=1;
 pulse();pulse();drain();
 check(routes==manual_routes+2&&!targets.empty()&&targets[0].goal.entity_id==29,
       "the live cutoff redirects spoken guidance without a new request");
 respond();
 actions::run("GameModule.StopPuzzleGuide");
 karnak_time=600;
 for (const bool walk : {false,true}) {
  for (const bool interact : {false,true}) {
   auto_walk=walk;auto_interact=interact;
   const auto speech_before=spoken.size();
   actions::run("GameModule.PuzzleGuide");drain();respond();
   check(walk_active==walk,"a usable Karnak route starts walking only when Autowalk is on");
   if (!walk) check(spoken.back()==L"Owned route. Open the chest.",
                    "Auto-interact alone never replaces the spoken route");
   else if (!interact) check(spoken.back()==L"Open the chest.","a guided walk keeps the manual chest cue");
   else check(spoken.size()==speech_before,"a guided walk with Auto-interact leaves chest speech to native interaction");
   actions::run("GameModule.StopPuzzleGuide");
  }
 }
 auto_walk=auto_interact=true;
 actions::run("GameModule.PuzzleGuide");drain();
 mod_menu_open=true;auto_walk=false;automatic_readout=false;
 actions::run("GameModule.AutowalkDisabled");
 const int after_disable=routes;
 respond();pulse();drain();
 check(!walk_active&&routes==after_disable,"disabling Autowalk retires the queued walking route during the menu");
 mod_menu_open=false;pulse();drain();respond();
 check(!walk_active&&spoken.back()==L"Owned route. Open the chest.",
       "disabling Autowalk gives one manual readout even with automatic continuation off");
 actions::run("GameModule.StopPuzzleGuide");
 automatic_readout=true;
 flags({});native_scene(275);position={1,8,11};
 route_legs=1;
 const auto say_chunk=[&](bool limited){
  if(!publish||targets.empty()){check(false,"the chunk needs a pending guide route");return;}
  field::PathInfo path;path.success=true;path.guidance_index=0;path.step_count=2;
  path.description=L"1 North";path.readout_limited=limited;
  field::route_progress::Phase phase;phase.cells={{1,8,11},{1,8,10},{1,8,9}};
  path.walk_phases={phase};
  if(limited)path.readout_cells={{1,8,11},{1,8,10}};
  auto callback=std::move(publish);publish={};callback(std::move(path));
 };
 actions::run("GameModule.PuzzleGuide");drain();
 check(targets.front().goal.spoken_leg_limit==1,"Shift+G passes the configured leg count to the real planner");
 say_chunk(true);check(spoken.back()==L"1 North","a partial guide route speaks only the current walking chunk");
 const int chunk_routes=routes;
 ffpr::fieldnav::route_readout::motion_input();position={1,8,10};pulse();drain();
 check(routes==chunk_routes+1,"completing a spoken Library chunk requests exactly one route from the new tile");
 respond();actions::run("GameModule.StopPuzzleGuide");
 automatic_readout=false;position={1,8,11};
 actions::run("GameModule.PuzzleGuide");drain();say_chunk(true);
 const int silent_routes=routes;
 ffpr::fieldnav::route_readout::motion_input();position={1,8,10};pulse();drain();
 check(routes==silent_routes,"reaching a Library chunk remains silent with automatic readout off");
 full_readout=true;actions::run("GameModule.PuzzleGuide");drain();
 check(targets.front().goal.spoken_leg_limit==0,"Shift+G uses the same full route setting as the pathfinder");
 respond();actions::run("GameModule.StopPuzzleGuide");
 // A single manual request owns the next actionable phase even when
 // automatic directions are off. A battle invalidates that clock.
 automatic_readout=false;auto_walk=false;nav_guidance=true;
 flags({135,136});native_scene(424);position={1,12,16};
 fixture::storage.map_id=424;fixture::user.area_id=65;
 fixture::area.values[0]=0;phase_test_time=100.;
 const auto phase_tick=[&](int phase){
  fixture::area.values[0]=phase;phase_test_time+=.11;pulse();pulse();drain();
 };
 const int before_pyramid=routes;
 actions::run("GameModule.PuzzleGuide");drain();
 check(routes==before_pyramid&&!spoken.empty()&&spoken.back()==L"Wait for the floor to change.",
       "one request starts observation without assuming the current phase is fresh");
 phase_tick(1);
 check(routes==before_pyramid+1,"a new Pyramid phase issues directions without another key press");
 respond();
 const int before_pyramid_battle=routes;
 battle=true;event(events::Kind::BattleEntering);phase_tick(0);
 check(routes==before_pyramid_battle,"Pyramid timing suspends without issuing a route in battle");
 battle=false;event(events::Kind::BattleEnd);pulse();drain();
 check(routes==before_pyramid_battle,"the first post-battle phase sample does not authorize movement");
 phase_tick(1);
 check(routes==before_pyramid_battle+1,"fresh timing resumes the requested Pyramid route after battle");
 respond();actions::run("GameModule.StopPuzzleGuide");
 fixture::treasure.values.fill(0);
 selected_entity={};
 selected_entity.valid=true;
 selected_entity.entity_id=86;
 selected_entity.position={15.f,13.f,0.f};
 position={1,15,12};
 actions::run("GameModule.PyramidChestDirections");drain();
 check(!targets.empty()&&targets.front().goal.entity_id==86&&targets.front().kind==field::TargetKind::Interact,
       "ordinary directions open the timed guide for the exact selected chest");
 respond();
 check(spoken.back()==L"Owned route. Open the chest.","the phase-invariant east stance retains the actual chest action");
 actions::run("GameModule.PyramidChestSelectionChanged");
 check(!ff5::library::active,"browsing another entity cancels the timed chest request");
 selected_entity={};auto_walk=true;position={1,12,16};
 pending_chest.emplace();
 pending_chest->map_id=424;pending_chest->cell={1,15,13};pending_chest->entity_id=86;
 actions::run("GameModule.PyramidChestContinue");drain();
 check(!targets.empty()&&targets.front().goal.cell==field::baked_route::Cell{1,13,15},
       "the remote Autowalk handoff preserves the east chest before the scanner restores it");
 respond();
 actions::run("GameModule.StopPuzzleGuide");
 pending_chest.reset();
 // A quicksave can restore the playable floor and area before the
 // interpreter has assigned its map ID. Keep observing that area's timer.
 native_scene(424);fixture::storage.map_id=0;fixture::user.area_id=65;
 fixture::area.values[0]=0;position={1,11,15};
 selected_entity.valid=true;selected_entity.entity_id=84;
 selected_entity.position={9.f,13.f,0.f};
 check(!field::map_state::area_value(424,0),"the old periodic reader rejects the quick-loaded editor map ID");
 check(field::map_state::area_value_on_loaded_map(424,65,0)==0&&
       !field::map_state::area_value_on_loaded_map(424,64,0)&&
       !field::map_state::area_value_on_loaded_map(423,65,0),
       "the ready loaded floor admits its current area only");
 const int before_quickload=routes;
 actions::run("GameModule.PyramidChestWalk");drain();
 check(routes==before_quickload&&spoken.back()==L"Wait for the floor to change.",
       "a quick-loaded floor never treats its initial phase as fresh");
 phase_tick(1);
 check(routes==before_quickload+1&&!targets.empty()&&targets.front().goal.cell==field::baked_route::Cell{1,11,13},
       "a quick-loaded chest starts on a proved phase without another key press");
 respond();actions::run("GameModule.StopPuzzleGuide");
 // Both key paths use the real guide owner and hand the exact original
 // chest back to ordinary navigation only after the route to its stair.
 flags({135,136,137});native_scene(424);fixture::storage.map_id=424;
 position={1,10,10};selected_entity={};
 pending_chest.emplace();
 pending_chest->map_id=425;pending_chest->entity_id=102;pending_chest->cell={1,9,8};
 for(const bool walk:{false,true}) {
  auto_walk=walk;remembered_chest.reset();
  actions::run(walk?"GameModule.PyramidChestContinue":"GameModule.PyramidChestContinueDirections");drain();
  check(!targets.empty()&&same(targets.front().goal,*pending_chest),
        "the selected chest reaches its west stair even after taking the tablet");
  respond(0,425);
  check(remembered_chest&&same(*remembered_chest,*pending_chest),
        "the final stair remembers the exact chest, including for manual directions");
  check(walk?walk_active&&walking_keeps_destination&&walking_goal&&same(*walking_goal,*pending_chest):!walk_active,
        "Autowalk continues to the selected chest while manual directions stay manual");
  event(events::Kind::MapChanging);
  check(walk_active==walk,"leaving the timed floor preserves the ordinary chest walk");
  ffpr::fieldnav::autowalk::cancel();
 }
 pending_chest.reset();
 // Shift+G is dispatched to an active quest only while riding Boko.
 fixture::current_map=19;fixture::storage.map_id=19;fixture::user.area_id=1;
 vehicle={true,9,9,{}};position={1,120,90};auto_walk=false;automatic_readout=false;
 flags({125,139,999});
 check(!queries::is("GameModule.HasPuzzleGuide"),"mounting alone does not start a world lap");
 flags({125,139,432,999});
 check(queries::is("GameModule.HasPuzzleGuide"),"Boko and the active quest expose Shift+G");
 actions::run("GameModule.PuzzleGuide");drain();
 check(targets.size()==4&&targets.front().goal.entity_id==1006,"manual guidance offers the nearest reachable checkpoint first");
 respond(0,0,1);
 check(!walk_active&&spoken.back()==L"Owned route. Ride Boko onto the checkpoint.","manual guidance preserves speech and leaves movement with the player");
 position={1,121,90};
 const auto before_receipt=routes;
 actions::run("GameModule.PuzzleGuideMove");pulse();drain();
 check(routes==before_receipt,"entering a waypoint alone does not record a native checkpoint");
 flags({125,139,432,433,999});actions::run("GameModule.PuzzleGuideMove");pulse();drain();
 actions::run("GameModule.PuzzleGuide");drain();
 check(targets.size()==3&&targets.front().goal.entity_id!=1006,"manual continuation excludes native recorded checkpoints");
 respond(0,0,5);actions::run("GameModule.StopPuzzleGuide");
 auto_walk=true;position={1,185,127};
 flags({125,139,443,444,448,999});
 actions::run("GameModule.PuzzleGuide");drain();respond(0,0,1);
 check(walk_active&&walking_goal&&walking_goal->entity_id==1004,"Shift+G starts Autowalk for the alternate native bank");
 position={1,186,127};
 ffpr::fieldnav::autowalk::cancel();
 flags({125,139,443,444,445,448,999});
 actions::run("GameModule.GuidedWalkArrived");pulse();drain();
 check(targets.size()==2&&targets.front().goal.entity_id!=1004,"a recorded Autowalk arrival automatically requests the next checkpoint");
 respond(0,0,5);ffpr::fieldnav::autowalk::cancel();
 flags({125,139,443,444,445,446,447,448,999});
 actions::run("GameModule.FieldStateChanged");pulse();drain();
 check(!ff5::library::active&&spoken.back().starts_with(L"All checkpoints recorded."),
       "the last native receipt ends movement and gives the turn-in instruction");
 vehicle={};
 check(!queries::is("GameModule.HasPuzzleGuide"),"leaving Boko removes lap guidance");

 // Reproduce the Trench handoff with a real guide request still outstanding.
 fixture::storage.map_id=473;fixture::user.area_id=46;
 flags({});fixture::area.values[0]=1;native_scene(473);position={2,31,12};
 actions::run("GameModule.PuzzleGuide");drain();
 check(queries::is("GameModule.PuzzleGuideActive")&&publish&&!targets.empty()&&
       targets.front().goal.map_id==473,"the Trench switch guide has an outstanding route");
 auto late_switch_route=std::exchange(publish,{});
 walk_active=walking_keeps_destination=true;
 const auto before_chest_speech=spoken.size();
 const int before_chest_route=routes;
 actions::run("GameModule.PuzzleGuidePolicyChanged");
 event(events::Kind::BattleEntering);
 event(events::Kind::BattleEnd);
 actions::run("GameModule.FieldStateChanged");pulse();drain();
 if(late_switch_route){field::PathInfo path;path.success=true;path.step_count=1;path.guidance_index=0;late_switch_route(path);}
 check(walk_active&&walking_keeps_destination&&!queries::is("GameModule.PuzzleGuideActive")&&
       routes==before_chest_route&&spoken.size()==before_chest_speech,
       "a retired Trench guide cannot restart or replace the chest walk on battle return");
 ffpr::fieldnav::autowalk::cancel();
 actions::run("GameModule.PuzzleGuide");drain();
 check(queries::is("GameModule.PuzzleGuideActive")&&routes==before_chest_route+1,
       "an explicit guide request can pick up from the live Trench switch state");
 actions::run("GameModule.PuzzleGuidePolicyChanged");publish={};
 automatic_readout=false;
 for(const bool keep_autowalk:{true,false}) {
  auto_walk=false;flags({});native_scene(160);
  actions::run("GameModule.PuzzleGuide");drain();respond(0,0,1);
  check(!walk_active&&!targets.empty()&&targets.front().goal.entity_id==17,"Surgate starts with manual directions to the first book");
  menu=true;ready=false;auto_walk=true;
  const int before_book_repeat=routes;
  actions::run("GameModule.PuzzleGuide");pulse();drain();
  check(!walk_active&&routes==before_book_repeat,"requesting Autowalk during the book interaction preserves native menu input");
  if(!keep_autowalk){auto_walk=false;actions::run("GameModule.AutowalkDisabled");}
  flags({524});native_scene(160);menu=false;ready=true;
  event(events::Kind::MenuClosed);pulse();drain();
  if(keep_autowalk) {
   check(routes==before_book_repeat+1&&!targets.empty()&&targets.front().goal.entity_id==21,
         "native book receipt selects the shelf after menu readiness");
   if(publish)respond(0,0,1);
   check(walk_active&&walking_goal&&walking_goal->entity_id==21,"Surgate resumes Autowalk when requested while the native book menu was open");
  } else {
   check(routes==before_book_repeat&&!walk_active,"disabling Autowalk cancels the pending walk before native menu close");
  }
  actions::run("GameModule.StopPuzzleGuide");
 }
 automatic_readout=true;full_readout=false;route_legs=3;
 check(fixture::wrong_owner==0,"no native read or speech on layout worker");
 std::printf("FFV native guide owner: %d cases/%d failures; bounded controls, no blocked-frame/movement scans, cancellation/repeat/preview/native completion verified\n",cases,fixture::failures);return fixture::failures?1:0;
}
