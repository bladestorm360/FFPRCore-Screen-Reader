// check-sources: text.cpp json.cpp
// Actual movement/input detours with bounded native owners; no game is launched.
#include <map>
#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include "../src/core/text.h"
#include "../src/core/fieldnav/autowalk.cpp"
#include "../src/core/fieldnav/route_readout.cpp"
#include "../src/core/field/facing.cpp"
#include "../src/core/audio/movement_sounds.cpp"
#include "../src/core/input/input_passthrough.cpp"
namespace fixture {
bool static_puzzle_walk=false, module_puzzle_walk=false;
bool sealed_gate_handoff=false;
bool sealed_gate_route=false;
int static_puzzle_arrivals=0, module_puzzle_arrivals=0;
struct Node { void* player=nullptr; void* controller=nullptr; bool enabled=true, airship=false, moving=false, up=false, down=false; float angle=0; unity::Vec2 cached{}; int mode=0;float acceleration=0,left_scale=1,right_scale=1;bool translation=false;
    void* observer=nullptr; void* candidate=nullptr; bool observing=true, moving_to_destination=false; unity::Vec2 heading{}; void* entities=nullptr; };
Node player, controller, map, field_controller;
Node interaction_observer, wrong_observer;
struct Interactive { int id = 19, type = 5, floor = 1; bool active = true, actionable = true, opened = false; unity::Vec3 position{2,1,0}; };
Interactive interactible, wrong_interactible;
int fishing_entity_count=4, fishing_entity_reads=0;
void* guide_entity(void*, int id, const void*) {
    ++fishing_entity_reads;
    return interactible.id==id ? &interactible : nullptr;
}
bool auto_walk=true, auto_interact=false, request_pressed=false, face_available=true;
std::function<void()> autowalk_setting_changed;
std::function<void()> yield_puzzle;
int interaction_calls=0, guided_battle_returns=0;
int confirm_keys=0, confirm_taps=0;
int fishing_events_queued=0;
void* same_cell_interaction=nullptr;
void* forward_interaction=nullptr;
bool native_accepts_confirm=true;
bool guide_can_replan=false;
bool fishing_landing=false;
int fishing_landings=0;
bool dispatched_while_walking=false;
void* dispatched_candidate=nullptr;
bool confirm_starts_event=false;
uint64_t tick=10; double seconds=1;
bool ready=true, focus=true, menu=false, manual=false, edge_open=true;
bool review_key=false;
float review_stick=0.f;
field::baked::Grids rift_grid;
int cancel_key=0;
bool automatic_readout=false, speak_walk_path=false, transition_blocked=false, pose_ready=true;
int pose_reads=0, obstacle_queries=0;
int discarded_routes=0;
unity::Vec3 attempted_destination{};
game::Id game=game::Id::FF1;
field::VehicleState vehicle{true,1,1,L""};
field::baked_route::Cell cell{1,1,1};
field::Target selected_target;
field::baked_nav::MapGoal last_requested;
int facing = -1;
int map_id=1,precision_queries=0;unity::Vec3 position{};
unity::Vec2 native{};
unity::Vec2 moved{};int calls=0, airship_calls=0, key_calls=0, cleaned=0; bool shoulders=false;
std::map<events::Kind,std::vector<events::Handler>> handlers;
std::vector<frame::Step> waits;int requests=0;
std::vector<frame::Task> wall_checks;
std::vector<std::function<void(field::PathInfo)>> route_results;
bool route_request_pending = false;
std::vector<std::wstring> spoken;
std::vector<std::string> walk_trace;
struct ScriptName { uint64_t header[2]{}; int32_t size=0; const wchar_t* text=nullptr; };
static_assert(offsetof(ScriptName,size)==il2cpp::kStringLengthOff);
bool door_changes_state = true;
void start_native_door(bool script) {
    if (!door_changes_state) return;
    ffpr::fieldnav::autowalk::field_action_started(script);
    ready = false;
}
void open_trigger(void*, int32_t, void*, int32_t, const void*) { start_native_door(false); }
bool run_script(void*, void*, void*, const void*) { return door_changes_state; }
void step() { ++tick; seconds+=.016; }
bool moving(void* o,const void*) { return static_cast<Node*>(o)->moving; }
float tile_duration(void*,const void*) { return game==::game::Id::FF6 ? .24f : .08f; }
bool moving_to_destination(void* o,const void*) { return static_cast<Node*>(o)->moving_to_destination; }
void look_at(void* self, unity::Vec2 heading, bool, const void*) {
    static_cast<Node*>(self)->heading = heading;
    facing = heading.y > 0 ? 0 : heading.x > 0 ? 1 : heading.y < 0 ? 2 : 3;
}
void take_action(void*, void* target, const void*) {
    ++interaction_calls;
    dispatched_while_walking |= ffpr::fieldnav::autowalk::active();
    dispatched_candidate = target;
    if (confirm_starts_event) start_native_door(true);
}
void* request_entity_action(void*, void* target, const void*) {
    if (!native_accepts_confirm) return nullptr;
    if (game == ::game::Id::FF6) {
        // A field animation alone cannot queue either fishing script.
        ++fishing_events_queued;
        dispatched_candidate = target;
        return target;
    }
    // Bookshelves and chests queue their actions here. Some native event
    // types need no later FieldPlayer.TakeAction call.
    take_action(&player, target, nullptr);
    return target;
}
bool find_confirm_target(void*, unity::Vec2 query, void** target, void*, const void*) {
    *target = query.x == 0 ? same_cell_interaction : forward_interaction;
    return *target != nullptr;
}
void confirm_key(void* owner, int key, const void*) {
    if (key != 0 || player.moving_to_destination) return;
    ++confirm_keys;
    void* target = nullptr;
    // The native current-cell search reads the out argument, independently
    // of the Boolean used by its forward search.
    field::d_find_confirm_target(owner, {0,0}, &target, nullptr, nullptr);
    if (!target && !field::d_find_confirm_target(owner, {1,0}, &target, nullptr, nullptr)) return;
    if (target) field::d_request_action(nullptr, target, nullptr);
}
void confirm_tap(void*, void* target, const void*) {
    ++confirm_taps;
    field::d_request_action(nullptr, target, nullptr);
}
void search_interactions(void*, const void*) {}
float angle(void* o,const void*) { return static_cast<Node*>(o)->angle; }
void on_key(void* o,int k,const void*) { ++key_calls; if(k==2)static_cast<Node*>(o)->up=true; if(k==3)static_cast<Node*>(o)->down=true; }
void on_key_up(void* o,int k,const void*) { ++key_calls; if(k==2)static_cast<Node*>(o)->up=false; if(k==3)static_cast<Node*>(o)->down=false; }
void touch(void* o,unity::Vec2 value,const void*) {static_cast<Node*>(o)->cached=value;}
void flight(void* o,const void*) { ++airship_calls;auto& n=*static_cast<Node*>(o);shoulders=n.up&&n.down;
 const float radians=field_controller.angle*.017453292519943295f;
 moved={n.cached.x*std::cos(radians)-n.cached.y*std::sin(radians),n.cached.x*std::sin(radians)+n.cached.y*std::cos(radians)};
 // Recovered native phase order: consume stored axis, then observe next input.
 n.cached=ffpr::fieldnav::autowalk::d_InputAxis(nullptr,nullptr);
}
unity::Vec2 native_axis(void*,const void*) { ++calls;return native; }
bool native_key(void*,int,const void*) { ++calls;return false; }
bool listener(void*,void*,int,bool,bool,const void*) { ++calls;return false; }
}
namespace core { Install::Install(const char* n,int(*f)(),int o,uint8_t g):name(n),fn(f),order(o),games(g){} }
namespace ref {
Class::Class(const char*n,const char*c,uint8_t g,const char*a):ns(n),name(c),games(g),assembly(a){}
Method::Method(Class&c,const char*n,int a):cls(c),name(n),argc(a){}
Field::Field(Class&c,const char*n,const char*a):cls(c),name(n),alt(a){}
bool Class::is(void* p){
 if(!p || !game::in(games))return false;const std::string type=name;
 if(type=="FieldController")return p==&fixture::map;
 if(type=="FieldPlayer")return p==&fixture::player;
 if(type=="FieldTresureBox")return (p==&fixture::interactible||p==&fixture::wrong_interactible)&&
    static_cast<fixture::Interactive*>(p)->type==int(field::baked::ObjType::TreasureBox);
 if(type=="InteractiveTargetObserver")return p==&fixture::interaction_observer||p==&fixture::wrong_observer;
 auto*n=static_cast<fixture::Node*>(p);
 if(type=="FieldPlayerKeyAirshipController")return n->airship;
 if(type=="FieldPlayerKeyController")return !n->airship&&(n->mode==0||n->mode==6);
 if(type=="FieldPlayerTouchBaseController")return n->mode==1||n->mode==2||n->mode==4||n->mode==5;
 if(type=="FieldPlayerTouchRouteMoveController")return n->mode==1;
 if(type=="FieldPlayerTouchAirshipController")return n->mode==5;
 if(type=="FieldPlayerKeyGroundBirdController")return n->mode==3;
 if(type=="FieldPlayerTouchGroundBirdController")return n->mode==4;
 if(type=="FieldPlayerKeyTwoStepController")return n->mode==7;
 return type=="FieldPlayerController";
}
int32_t Field::get(){std::string n=name;if(n=="fieldPlayer"||n=="fieldPlayerEntity")return offsetof(fixture::Node,player);if(n=="fieldController")return offsetof(fixture::Node,controller);if(n=="<InputEnable>k__BackingField")return offsetof(fixture::Node,enabled);if(n=="isDownShiftUp")return offsetof(fixture::Node,up);if(n=="isDownShiftDown")return offsetof(fixture::Node,down);if(n=="rotateAccelerator")return offsetof(fixture::Node,acceleration);if(n=="leftFastRotateScale")return offsetof(fixture::Node,left_scale);if(n=="rightFastRotateScale")return offsetof(fixture::Node,right_scale);if(n=="isTranslationMode")return offsetof(fixture::Node,translation);
 if(n=="interactiveTargetObserver")return offsetof(fixture::Node,observer);
 if(n=="interactiveTargetEntity")return offsetof(fixture::Node,candidate);
 if(n=="isObserving")return offsetof(fixture::Node,observing);
 if(n=="directionVector")return offsetof(fixture::Node,heading);
 if(n=="entityList")return offsetof(fixture::Node,entities);
 if(n=="<EntityId>k__BackingField")return offsetof(fixture::Interactive,id);
 if(n=="isOpen")return offsetof(fixture::Interactive,opened);
 return -1;}
void* Method::ptr(){std::string n=name;if(n=="get_IsMoving")return reinterpret_cast<void*>(&fixture::moving);if(n=="GetZAxisRotateBirdCamera")return reinterpret_cast<void*>(&fixture::angle);if(n=="OnTouchPadCallback")return reinterpret_cast<void*>(&fixture::touch);if(n=="OnKey")return reinterpret_cast<void*>(&fixture::on_key);if(n=="OnKeyUp")return reinterpret_cast<void*>(&fixture::on_key_up);
 if(n=="GetMoveSpeed")return reinterpret_cast<void*>(&fixture::tile_duration);
 if(n=="LookAt"&&fixture::face_available)return reinterpret_cast<void*>(&fixture::look_at);
 if(n=="OnKeyDown")return reinterpret_cast<void*>(&fixture::confirm_key);
 if(n=="get_IsMovingDestPosition")return reinterpret_cast<void*>(&fixture::moving_to_destination);
 if(n=="IsExistInteractiveIconByPosition")return reinterpret_cast<void*>(&fixture::find_confirm_target);
 if(n=="RequestEntityAction")return reinterpret_cast<void*>(&fixture::request_entity_action);
 if(n=="TakeAction")return reinterpret_cast<void*>(&fixture::take_action);
 if(n=="GetFieldEntity")return reinterpret_cast<void*>(&fixture::guide_entity);
 return nullptr;}
il2cpp::Method* Method::get(){return reinterpret_cast<il2cpp::Method*>(ptr());}
std::wstring rd_str(void* key,Field&){return key==&fixture::cancel_key?L"Cancel":L"Action";}
std::wstring str(void* name){return static_cast<fixture::ScriptName*>(name)->text;}
void call_failed_note(const char*){std::abort();}
}
namespace il2cpp {
Method* find_method_overload(Class*, const char*, int, Class*) { return reinterpret_cast<Method*>(&fixture::confirm_tap); }
void* method_pointer(Method* method) { return reinterpret_cast<void*>(method); }
}
il2cpp::Class* ref::Class::get() { return nullptr; }
namespace unity {bool alive(void*p){return p!=nullptr;}bool active_in_hierarchy(void*p){return p!=nullptr;}void*transform(void*p){return p;}
int list_count(void* p){return p==&fixture::fishing_entity_count ? fixture::fishing_entity_count : 0;}
Vec3 local_position(void* p){if(p==&fixture::interactible||p==&fixture::wrong_interactible)return static_cast<fixture::Interactive*>(p)->position;return fixture::position;}}
namespace log_ {
void write(const char* format, ...)
{
    if (!std::string_view(format).starts_with("[AutowalkTrace]")) return;
    char line[512];
    va_list args;
    va_start(args, format);
    const int written = std::vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    if (written < 0 || static_cast<size_t>(written) >= sizeof(line)) std::abort();
    fixture::walk_trace.emplace_back(line);
}
}
namespace hooks {
bool attach_raw(ref::Method& method, void*, void** original) {
    *original = method.ptr();
    return true;
}
void note_fault(const char*){std::abort();}
}
namespace game {Id current(){return fixture::game;}}
namespace frame {bool on_main_thread(){return true;}uint64_t count(){return fixture::tick;}double now(){return fixture::seconds;}void cancel_label(const char*){}int every_frame(Step fn,const char*,int){fixture::waits.push_back(std::move(fn));return 1;}}
namespace frame {void after_seconds(double,Task fn,const char*){fixture::wall_checks.push_back(std::move(fn));}}
namespace frame {void next_frame(Task fn,const char*){fixture::waits.push_back([fn=std::move(fn)]{fn();return false;});}}
namespace actions {
void define(const char* name,Fn handler){
    if(std::string_view(name)=="Settings.Changed.Autowalk") fixture::autowalk_setting_changed=std::move(handler);
}
bool defined(const char* name) {
    if (std::string_view(name)=="FF6.CidFishing.Landed") return fixture::fishing_landing;
    if (std::string_view(name)=="GameModule.GuidedWalkArrived") return fixture::module_puzzle_walk;
    if (std::string_view(name)=="PuzzleGuide.YieldToAutowalk") return bool(fixture::yield_puzzle);
    return fixture::guide_can_replan && std::string_view(name)=="GameModule.GuidedWalkReturnedAfterBattle";
}
bool run(const char* name) {
    if (std::string_view(name)=="FF6.CidFishing.Landed") {++fixture::fishing_landings;return true;}
    if (std::string_view(name)=="PuzzleGuide.WalkArrived") {++fixture::static_puzzle_arrivals;return true;}
    if (std::string_view(name)=="GameModule.GuidedWalkArrived") {++fixture::module_puzzle_arrivals;return true;}
    if (!defined(name)) return false;
    if (std::string_view(name)=="PuzzleGuide.YieldToAutowalk") {fixture::yield_puzzle();return true;}
    ++fixture::guided_battle_returns;
    return true;
}
}
namespace events {void on(Kind kind,Handler handler){fixture::handlers[kind].push_back(std::move(handler));} void fire(Kind kind){for(auto& handler:fixture::handlers[kind])handler();} }
namespace queries {
void define(const char*, std::function<bool()>) {}
bool is(const char* name) {
    const std::string_view key = name;
    if (key=="FF6.CidFishing.OwnsLanding") return fixture::fishing_landing;
    if (key == "PuzzleGuide.OwnsAutowalk") return fixture::static_puzzle_walk;
    if (key == "GameModule.PuzzleGuideActive") return fixture::module_puzzle_walk;
    if (key == "FF6.SealedGate.RouteActive") return fixture::sealed_gate_route;
    if (key == "FF6.SealedGate.InternalAutowalkLeg") return fixture::sealed_gate_handoff;
    if (key == "GameStatePatches.IsFieldNavigationReady") return fixture::ready;
    if (key == "GameStatePatches.IsInputTransitionBlocked") return fixture::transition_blocked;
    if (key == "ControllerRouter.IsFieldActive") return fixture::ready;
    if (key == "MoveStateHelper.IsOnFoot") return fixture::vehicle.type==1;
    return key == "NavigationTargetTracker.IsEntity" && fixture::selected_target.valid;
}
}
namespace settings {int get_int(const char*,int d){return d;} bool get_bool(const char*k,bool d){const std::string_view key=k;if(key==ui::prefs::kAutowalk)return fixture::auto_walk;if(key==ui::prefs::kAutoInteract)return fixture::auto_interact;if(key==ui::prefs::kAutoRouteReadout)return fixture::automatic_readout;if(key==ui::prefs::kSpeakAutowalkPath)return fixture::speak_walk_path;return d;}void set_bool(const char*,bool){} }
namespace data {
const json::Value& game_json(const char*) {
    static const auto records = [] {
        json::Value value;
        if (!json::parse(R"({"DoorFloor":{"walk_open":[{"asset":"door"}]}})", value)) std::abort();
        return value;
    }();
    return records;
}
}
namespace menu_state {bool any_active(){return fixture::menu;} }
namespace ffpr::system {
bool is_field_navigation_ready(){return fixture::ready;}
bool input_transition_blocked(){return fixture::transition_blocked;}
}
namespace field::cache {void*get(ref::Class&t){return std::string(t.name)=="FieldMap"?&fixture::map:&fixture::controller;}void*get_or_refresh(ref::Class&t){return get(t);} }
namespace field {
std::optional<VehicleWorldKey> vehicle_world_key()
{
    const bool flight_profile = fixture::controller.mode == 3 || fixture::controller.airship;
    return flight_profile ? VehicleWorldKey::Back : VehicleWorldKey::Confirm;
}
namespace baked {
const Submap* submap_by_map_id(int id) { static const Submap map{}; return id==101 || (id==525 && fixture::rift_grid.width) ? &map : nullptr; }
const Grids& grids(const Submap&) { return fixture::rift_grid; }
std::wstring name_of(const Submap&) { return L"DoorFloor"; }
}
namespace r {
ref::Class kFieldController{"Last.Map","FieldController"}, kIInteractiveEntity{"Last.Entity.Field","IInteractiveEntity"};
ref::Class kFieldTresureBox{"Last.Entity.Field","FieldTresureBox"};
ref::Field fPropEntityId{kFieldController,"<EntityId>k__BackingField"};
ref::Field fEntityList{kFieldController,"entityList"};
ref::Field fTresureIsOpen{kFieldTresureBox,"isOpen"};
}
bool entity_is_active(void* target){return (target==&fixture::interactible||target==&fixture::wrong_interactible)&&static_cast<fixture::Interactive*>(target)->active;}
bool implements(void* target, ref::Class&){return target==&fixture::interactible||target==&fixture::wrong_interactible;}
void* entity_property(void* target){return target;}
int object_type_of(void* target){return static_cast<fixture::Interactive*>(target)->type;}
int game_object_layer(void* target){return static_cast<fixture::Interactive*>(target)->floor+9;}
bool call_virtual_bool(ref::Method&, void* target){return static_cast<fixture::Interactive*>(target)->actionable;}
bool confirm_blocked_move(void*,unity::Vec3 destination){++fixture::obstacle_queries;fixture::attempted_destination=destination;return !fixture::edge_open;}
void*player_controller(){return &fixture::controller;}
void*player(){return &fixture::player;}void*map_handle(){return &fixture::map;}int current_map_id(){return fixture::map_id;}Target selected(){return fixture::selected_target;}
VehicleState current_vehicle(){return fixture::vehicle;}const std::wstring&scene_name(){static std::wstring s=L"Field";return s;}
namespace baked_nav {bool player_cell(void*,void*,baked_route::Cell&c){++fixture::pose_reads;c=fixture::cell;return fixture::pose_ready;}bool cell_at(void*,unity::Vec3 position,baked_route::Cell&c){c={fixture::cell.layer,static_cast<int>(position.x),static_cast<int>(position.y)};return true;}
bool walk_edge(void*,void*,const baked_route::Cell&,const baked_route::Cell& to,bool,
               route_progress::VehicleAction,int,unity::Vec2* centered_axis) {
    if (centered_axis) *centered_axis={to.x-fixture::position.x/16.f,-to.y-fixture::position.y/16.f};
    return fixture::edge_open;
}
void clear_preview_destination(const MapGoal&) {}
void discard_active_route(){++fixture::discarded_routes;}
unity::Vec3 world_of(void*,const baked_route::Cell& cell){return {cell.x*16.f,-cell.y*16.f,0};}
bool walk_precision_edge(void*,void*,const route_progress::PrecisionPoint&,const route_progress::PrecisionPoint&){++fixture::precision_queries;return fixture::edge_open;}
void remember_destination(const MapGoal&,TargetKind,const std::wstring&){}void clear_pending(bool){++fixture::cleaned;}
void cancel_requests(){++fixture::cleaned;fixture::route_request_pending=false;}
bool request_pending(){return fixture::route_request_pending;}
void request_route(MapGoal goal,TargetKind,std::wstring,std::function<void(PathInfo)> callback,bool) {
    fixture::last_requested=std::move(goal);
    const int request=++fixture::requests;
    fixture::route_request_pending=true;
    fixture::route_results.push_back([request, callback=std::move(callback)](PathInfo path) {
        if(request==fixture::requests)fixture::route_request_pending=false;
        callback(std::move(path));
    });
}
void request_storyline_guidance(std::vector<GuideTarget>, std::function<void(PathInfo)> callback, bool) {
    ++fixture::requests;
    fixture::route_results.push_back(std::move(callback));
}
}
}
namespace modtext {std::wstring T(std::wstring_view s){return std::wstring(s);}std::wstring TF(std::wstring_view s,std::initializer_list<std::wstring>a){return text::format(s,a);} }
namespace fixture {bool last_speech_interrupt=false;}
namespace ffpr {void say(std::wstring_view value,bool interrupt){fixture::spoken.emplace_back(value);fixture::last_speech_interrupt=interrupt;} }
namespace sound {void play_wall_bump(){} void play_footstep(){}}
namespace input {
bool game_window_focused(){return fixture::focus;}bool suppress_game_input(){return false;}bool field_active(){return true;}bool any_key_pressed(){return fixture::manual;}bool key_pressed(Key k){return (fixture::manual && k==Key::W) || (fixture::review_key && k==Key::LeftBracket);}bool key_in_use(Key){return false;}
bool shift_held(){return false;}bool ctrl_held(){return false;}bool alt_held(){return false;}float left_trigger(){return 0;}float right_trigger(){return 0;}float left_stick_x(){return 0;}float left_stick_y(){return 0;}float right_stick_x(){return 0;}float right_stick_y(){return fixture::review_stick;}
bool button_pressed(int){return false;}bool button_held(int){return false;}bool button_released(int){return false;}bool gamepad_available(){return false;}
namespace router {bool is_button_consumed(int){return false;}bool is_stick_pulse_down(int){return false;}bool is_stick_pulse_up(int){return false;}}
namespace gamepad {bool lstick_up_pressed(){return false;}bool lstick_down_pressed(){return false;}bool lstick_left_pressed(){return false;}bool lstick_right_pressed(){return false;}bool lstick_up_held(){return false;}bool lstick_down_held(){return false;}bool lstick_left_held(){return false;}bool lstick_right_held(){return false;}}
}
namespace input::bindings {
bool remapped_keyboard_in_use(){return false;}
bool event_guide_keyboard_in_use(){return false;}
bool battle_party_keyboard_in_use(){return false;}
bool consumed(int){return false;}
bool navigation_request_pressed(){return fixture::request_pressed;}
bool navigation_controller_input(int){return false;}
bool entity_review_key(Key key){return key==Key::LeftBracket;}
bool entity_review_controller_input(int physical){return physical==kRightUp;}
bool keyboard_in_use(Context c){
    for(Key k:{Key::UpArrow,Key::DownArrow,Key::LeftArrow,Key::RightArrow,Key::I})if(key_in_use(k))return true;
    if(c==Context::Results)for(Key k:{Key::W,Key::A,Key::S,Key::D,Key::F7,Key::F8,Key::F5})if(key_in_use(k))return true;
    return false;
}
}

template<class Expect> void check_door_continuation(Expect expect)
{
    namespace walk = ffpr::fieldnav::autowalk;
    using field::TargetKind;
    fixture::game = game::Id::FF5;
    fixture::ready = fixture::focus = fixture::pose_ready = true;
    fixture::map_id = 101;
    fixture::controller = {};
    fixture::controller.player = &fixture::player;
    fixture::player = {};
    fixture::cell = {1,19,10};
    fixture::vehicle = {true,1,1,L""};
    fixture::native = {};
    walk::o_open_trigger = &fixture::open_trigger;
    walk::o_run_script = &fixture::run_script;
    field::PathInfo path;
    path.success = true;
    path.next_map_id = 100;
    walk::Phase approach;
    approach.cells = {{1,19,10}, {1,20,10}, {1,21,10}, {1,22,10}};
    path.walk_phases = {approach};
    const field::baked_nav::MapGoal destination{99, {1,4,5}};
    auto start = [&] {
        fixture::ready = true;
        fixture::cell = approach.cells.front();
        walk::start(path, &destination, TargetKind::Spot);
        expect(walk::d_InputAxis(nullptr, nullptr).x == 1, "Autowalk approaches an intermediate door");
    };
    auto open = [&] { walk::d_open_trigger(nullptr, 15, &fixture::map, 1, nullptr); };
    auto resume = [&] {
        const int before = fixture::requests;
        const int poses = fixture::pose_reads;
        const auto paused = walk::d_InputAxis(nullptr, nullptr);
        walk::input_updated();
        expect(!paused.x && !paused.y && walk::active() && fixture::requests == before &&
            fixture::pose_reads == poses, "Door opening holds movement and avoids native pose or route work");
        walk::field_action_returned(102);
        fixture::ready = true;
        walk::input_updated();
        expect(fixture::requests == before, "An unrelated map's field return cannot renew the route");
        walk::field_action_returned(101);
        walk::field_action_returned(101);
        fixture::controller.enabled = false;
        walk::input_updated();
        expect(fixture::requests == before, "The returned door waits for its native controller");
        fixture::controller.enabled = true;
        fixture::player.moving = true;
        walk::input_updated();
        expect(fixture::requests == before, "The returned door waits for final native placement");
        fixture::player.moving = false;
        fixture::cell = approach.cells[1];
        walk::input_updated();
        walk::input_updated();
        expect(fixture::requests == before + 1 && fixture::last_requested.map_id == destination.map_id &&
            fixture::last_requested.cell == destination.cell, "Door return renews the original destination once");
        auto renewed = path;
        renewed.walk_phases[0].cells.erase(renewed.walk_phases[0].cells.begin());
        fixture::route_results.back()(renewed);
        expect(walk::active() && walk::d_InputAxis(nullptr, nullptr).x == 1,
            "Refreshed autowalk moves through the door and continues toward the next map");
        walk::cancel();
    };
    start();
    open();
    resume();
    start();
    fixture::ScriptName confirmed{{},4,L"door"};
    expect(walk::d_run_script(nullptr, &confirmed, nullptr, nullptr),
        "Scripted door hook preserves the native result");
    fixture::start_native_door(true);
    resume();
    start();
    fixture::ScriptName unrelated{{},5,L"event"};
    walk::d_run_script(nullptr, &unrelated, nullptr, nullptr);
    fixture::start_native_door(true);
    walk::input_updated();
    expect(!walk::active(), "An unrelated native script still cancels autowalk");
    start();
    walk::d_run_script(nullptr, &confirmed, nullptr, nullptr);
    fixture::step();
    fixture::start_native_door(true);
    walk::input_updated();
    expect(!walk::active(), "A script acceptance expires before an unrelated later phase");
    start();
    fixture::door_changes_state = false;
    open();
    fixture::door_changes_state = true;
    expect(walk::active() && walk::d_InputAxis(nullptr, nullptr).x == 1,
        "An already opened door without a native pause does not hold input");
    open();
    fixture::manual = true;
    walk::input_updated();
    fixture::manual = false;
    expect(!walk::active(), "Manual input still cancels autowalk while the door opens");
    start();
    open();
    const int before_battle = fixture::requests;
    events::fire(events::Kind::BattleEntering);
    events::fire(events::Kind::BattleStart);
    walk::field_action_returned(101);
    fixture::manual = true;
    walk::input_updated();
    fixture::manual = false;
    expect(walk::active() && !walk::g_field_action_wait && fixture::requests == before_battle &&
        walk::d_InputAxis(nullptr, nullptr).x == 0,
        "The battle retires the door wait, keeps the destination and owns native input");
    events::fire(events::Kind::BattleEnd);
    events::fire(events::Kind::MapChanging);
    events::fire(events::Kind::MapChanged);
    walk::input_updated();
    expect(fixture::requests == before_battle, "Battle end alone cannot restart movement");
    fixture::ready = true;
    fixture::map_id = 100;
    fixture::player.moving = true;
    walk::input_updated();
    expect(fixture::requests == before_battle, "Battle return waits for final placement");
    fixture::player.moving = false;
    walk::input_updated();
    walk::input_updated();
    expect(fixture::requests == before_battle + 1 && fixture::last_requested.map_id == destination.map_id &&
        fixture::last_requested.cell == destination.cell, "Battle return replans the same destination from the landed floor");
    fixture::route_results.back()(path);
    expect(walk::d_InputAxis(nullptr, nullptr).x == 1, "Autowalk resumes moving after battle");
    walk::cancel();
    fixture::guide_can_replan = true;
    walk::start(path, &destination, TargetKind::Spot, {}, false);
    const int before_guide = fixture::requests;
    events::fire(events::Kind::BattleEntering);
    events::fire(events::Kind::BattleEnd);
    walk::input_updated();
    expect(fixture::guided_battle_returns == 1 && fixture::requests == before_guide &&
        !walk::active(), "A timed guide rechecks its objective before borrowing field movement again");
    fixture::guide_can_replan = false;

    fixture::map_id = 473;
    fixture::cell = approach.cells.front();
    field::baked_nav::MapGoal chest{473, approach.cells.back()};
    chest.entity_id = 11;
    const int before_chest = fixture::requests;
    bool puzzle_released = false;
    fixture::yield_puzzle = [&] { puzzle_released = fixture::requests == before_chest; };
    walk::request(chest, TargetKind::Interact, L"Treasure Chest");
    expect(puzzle_released && fixture::requests == before_chest + 1,
           "requesting a selected destination retires dormant puzzle work before claiming the planner");
    path.next_map_id = 0;
    fixture::route_results.back()(path);
    events::fire(events::Kind::BattleEntering);
    events::fire(events::Kind::BattleStart);
    events::fire(events::Kind::BattleEnd);
    walk::input_updated();
    expect(fixture::requests == before_chest + 2 && fixture::last_requested.map_id == chest.map_id &&
           fixture::last_requested.entity_id == chest.entity_id && fixture::last_requested.cell == chest.cell,
           "battle return requests the exact chest that replaced the puzzle guide");
    fixture::route_results.back()(path);
    expect(walk::d_InputAxis(nullptr, nullptr).x == 1, "the resumed chest route drives native movement");
    walk::cancel();
    fixture::yield_puzzle = {};
}

template<class Expect> void check_arrival_interaction(Expect expect)
{
    namespace walk = ffpr::fieldnav::autowalk;
    using field::TargetKind;
    fixture::game = game::Id::FF4;
    fixture::map_id = 270;
    fixture::ready = fixture::focus = true;
    fixture::controller = {};
    fixture::controller.player = &fixture::player;
    fixture::player = {};
    fixture::map.observer = &fixture::interaction_observer;
    fixture::interaction_observer.player = &fixture::player;
    fixture::interaction_observer.candidate = &fixture::interactible;
    fixture::cell = {1,1,1};
    fixture::vehicle = {true,1,1,L""};
    fixture::native = {};
    fixture::selected_target = {};
    fixture::auto_interact = false;
    walk::o_search_interactions = &fixture::search_interactions;
    field::baked_nav::MapGoal destination{270, {1,2,1}};
    destination.entity_id = fixture::interactible.id;
    walk::Phase arrival;
    arrival.cells = {fixture::cell};
    arrival.arrival_direction = 1;
    arrival.arrival_interaction = field::route_progress::InteractionTarget{{1,2,1},destination.entity_id,5};
    field::PathInfo path;
    path.success = true;
    path.walk_phases = {arrival};
    auto finish_walking = [&] {
        walk::start(path, &destination, TargetKind::Interact);
        const auto axis = walk::d_InputAxis(nullptr, nullptr);
        expect(!axis.x && !axis.y, "The arrival turns in place with no extra movement");
    };
    auto native_observation = [](void* owner = &fixture::interaction_observer) {
        walk::d_search_interactions(owner, nullptr);
        fixture::step();
        walk::input_updated();
    };
    finish_walking();
    expect(fixture::facing == 1 && !walk::active() && fixture::interaction_calls == 0,
           "The default-off setting still turns on a zero-step interaction route");
    fixture::auto_interact = true;
    fixture::selected_target.valid = true;
    fixture::selected_target.native_identity = true;
    fixture::selected_target.entity_id = fixture::interactible.id;
    fixture::selected_target.identity = &fixture::interactible;
    fixture::selected_target.position = fixture::interactible.position;
    finish_walking();
    walk::input_updated();
    expect(walk::active() && fixture::interaction_calls == 0,
           "A previously cached target cannot fire before native search after the turn");
    native_observation(&fixture::wrong_observer);
    expect(walk::active() && fixture::interaction_calls == 0, "A different observer cannot authorize the action");
    fixture::interaction_observer.candidate = &fixture::wrong_interactible;
    native_observation();
    expect(fixture::interaction_calls == 0, "A different live entity sharing the ID and cell is rejected");
    fixture::interaction_observer.candidate = &fixture::interactible;
    native_observation();
    native_observation();
    expect(!walk::active() && fixture::interaction_calls == 1 && !fixture::dispatched_while_walking &&
           fixture::dispatched_candidate == &fixture::interactible,
           "The exact candidate receives one native action after movement is released");

    fixture::selected_target = {};
    destination = {271,{1,9,9}};
    path.walk_phases.back().manual_after = true;
    path.walk_phases.back().action_after = L"Operate the switch.";
    path.walk_phases.back().arrival_interaction = field::route_progress::InteractionTarget{{1,2,1},19,5};
    finish_walking();
    fixture::interactible.floor = 2;
    native_observation();
    expect(walk::active() && fixture::interaction_calls == 1, "A candidate on the wrong floor stays manual");
    fixture::seconds += .26;
    walk::input_updated();
    expect(!walk::active() && fixture::spoken.back() == L"Autowalk stopped, Operate the switch.",
           "A candidate that never matches falls back to the normal instruction");
    fixture::interactible.floor = 1;
    finish_walking();
    fixture::manual = true;
    native_observation();
    fixture::manual = false;
    expect(!walk::active() && fixture::interaction_calls == 1, "Manual input cancels a pending interaction");
    finish_walking();
    fixture::request_pressed = true;
    native_observation();
    expect(walk::active() && fixture::interaction_calls == 1 && walk::stop_requested(),
           "The navigation stop key wins before any pending automatic interaction");
    fixture::request_pressed = false;
    finish_walking();
    fixture::interactible.actionable = false;
    native_observation();
    expect(walk::active() && fixture::interaction_calls == 1, "Native CanAction veto prevents dispatch");
    fixture::interactible.actionable = true;
    native_observation();
    expect(!walk::active() && fixture::interaction_calls == 2, "A known switch prerequisite works once");
    destination = {270,{1,2,1}};
    destination.entity_id = fixture::interactible.id;
    destination.object_type = int(field::baked::ObjType::TreasureBox);
    destination.avoid_other_events = true;
    path.walk_phases[0] = arrival;
    path.walk_phases[0].arrival_interaction->object_type = destination.object_type;
    fixture::interactible.type = destination.object_type;
    fixture::interactible.opened = true;
    finish_walking();
    native_observation();
    expect(walk::active() && fixture::interaction_calls == 2, "An already opened chest cannot be confirmed again");
    fixture::interactible.opened = false;
    native_observation();
    expect(!walk::active() && fixture::interaction_calls == 3, "A chest receives native confirm at its verified approach");

    auto queue_guided_chest = [&] {
        walk::start(path, &destination, TargetKind::Interact, {}, false);
        walk::d_InputAxis(nullptr, nullptr);
        expect(walk::following_guide() && walk::g_interaction, "A guided chest uses the same pending interaction owner");
    };
    queue_guided_chest();
    fixture::auto_interact = false;
    native_observation();
    expect(!walk::active() && fixture::interaction_calls == 3,
           "Turning off Auto-interact cancels the pending guided chest confirm");

    fixture::auto_interact = true;
    queue_guided_chest();
    fixture::auto_walk = false;
    fixture::autowalk_setting_changed();
    fixture::auto_walk = true;
    native_observation();
    expect(!walk::active() && fixture::interaction_calls == 3,
           "Turning off Autowalk retires the guided action even if the setting is turned back on");
    fixture::auto_interact = false;
    path.walk_phases[0].arrival_interaction->puzzle_action = true;
    queue_guided_chest();
    fixture::interactible.actionable = false;
    native_observation();
    expect(walk::active() && fixture::interaction_calls == 3,
           "A timed puzzle interaction preserves the native action veto");
    fixture::interactible.actionable = true;
    native_observation();
    expect(!walk::active() && fixture::interaction_calls == 4,
           "Explicit puzzle Autowalk confirms its exact timed target independently of ordinary Auto-interact");
    fixture::interactible.type = 5;
    fixture::auto_interact = false;
}

template<class Expect> void check_interaction_after_last_step(Expect expect)
{
    namespace walk = ffpr::fieldnav::autowalk;
    const auto saved_target = fixture::interactible;
    const auto saved_other = fixture::wrong_interactible;
    fixture::map_id = 257;
    fixture::auto_interact = fixture::confirm_starts_event = fixture::ready = true;
    fixture::interactible = {5, int(field::baked::ObjType::Entity), 2, true, true, false, {3,6,0}};
    fixture::wrong_interactible = {22, int(field::baked::ObjType::NPC), 2, true, true, false, {3,6,0}};
    fixture::interaction_observer.candidate = &fixture::wrong_interactible;
    const auto before = fixture::interaction_calls;
    const field::baked_nav::MapGoal destination{269, {1,5,4}};
    field::PathInfo path;
    path.success = true;
    path.next_map_id = 634;
    path.step_count = 3;
    walk::Phase approach;
    approach.cells = {{2,5,8},{2,4,8},{2,4,7},{2,4,6}};
    approach.manual_after = true;
    approach.action_after = L"Interact: Elevator";
    approach.arrival_direction = 3;
    approach.arrival_interaction = field::route_progress::InteractionTarget{
        {2,3,6}, 5, int(field::baked::ObjType::Entity), true};
    path.walk_phases = {approach};
    fixture::cell = approach.cells.front();
    walk::start(path, &destination, field::TargetKind::Transition);
    const auto pulse = [] {
        walk::d_search_interactions(&fixture::interaction_observer, nullptr);
        fixture::step();
        walk::input_updated();
    };
    for (size_t i = 1; i < approach.cells.size(); ++i) {
        const auto move = walk::d_InputAxis(nullptr, nullptr);
        expect(move.x || move.y, "The multi-step elevator approach still emits native walking");
        if (i + 1 == approach.cells.size()) break;
        fixture::cell = approach.cells[i];
        pulse();
        expect(fixture::interaction_calls == before, "A native NPC prompt along the route does not trigger an action");
    }
    fixture::player.moving = true;
    fixture::controller.enabled = false;
    walk::input_updated();
    expect(walk::active() && !walk::g_transition.waiting() && fixture::interaction_calls == before,
        "The final step toward an elevator does not arm a map transition while input settles");

    fixture::player.moving = false;
    fixture::controller.enabled = true;
    fixture::cell = approach.cells.back();
    // No final native axis getter is needed after the new stance has settled.
    pulse();
    expect(walk::active() && !walk::g_transition.waiting() && fixture::facing == 3,
        "The regular field input update faces the exact elevator at its planned stance");
    pulse();
    expect(fixture::interaction_calls == before,
        "An unrelated native NPC candidate at the destination is rejected");
    fixture::interaction_observer.candidate = &fixture::interactible;
    pulse();
    pulse();
    expect(fixture::interaction_calls == before + 1 && walk::g_transition.waiting() &&
           fixture::dispatched_candidate == &fixture::interactible,
        "Only the exact actionable elevator receives Confirm, then waits for its map");
    walk::cancel();

    // The town chest lands on Upper after its approach. The ordinary route
    // and puzzle guide both use the same native confirmation owner.
    fixture::map_id = 87;
    fixture::ready = true;
    fixture::confirm_starts_event = false;
    const int chest_type = int(field::baked::ObjType::TreasureBox);
    fixture::interactible = {144, chest_type, 2, true, true, false, {12,39,0}};
    field::baked_nav::MapGoal chest{87,{2,12,39}};
    chest.entity_id = 144;
    chest.object_type = chest_type;
    approach.cells = {{2,12,37},{2,12,38}};
    approach.manual_after = false;
    approach.action_after.clear();
    approach.arrival_direction = 2;
    approach.arrival_interaction = field::route_progress::InteractionTarget{{2,12,39},144,chest_type};
    path.walk_phases = {approach};
    path.next_map_id = 0;
    path.step_count = 1;
    for (bool keep_destination : {true, false}) {
        const auto chest_before = fixture::interaction_calls;
        fixture::cell = approach.cells.front();
        walk::start(path, &chest, field::TargetKind::Interact, {}, keep_destination);
        const auto move = walk::d_InputAxis(nullptr, nullptr);
        expect(move.y == -1, "Both ordinary and guided chest approaches take their last step");
        fixture::cell = approach.cells.back();
        pulse();
        pulse();
        pulse();
        expect(fixture::interaction_calls == chest_before + 1 && !walk::active() &&
               fixture::dispatched_candidate == &fixture::interactible,
            "A settled chest stance confirms once and releases ordinary and guided walking");
    }
    fixture::auto_interact = fixture::confirm_starts_event = false;
    fixture::ready = true;
    fixture::interactible = saved_target;
    fixture::wrong_interactible = saved_other;
}

template<class Expect> void check_prerequisite_interaction(Expect expect)
{
    namespace walk = ffpr::fieldnav::autowalk;
    using events::Kind;
    using field::TargetKind;
    fixture::map_id = 263;
    fixture::auto_interact = true;
    fixture::confirm_starts_event = true;
    fixture::ready = fixture::door_changes_state = true;
    fixture::waits.clear();
    fixture::route_results.clear();
    fixture::cell = {2,1,1};
    fixture::interactible.floor = 2;
    const field::baked_nav::MapGoal destination{265, {1,9,9}};
    field::PathInfo path;
    path.success = true;
    path.next_map_id = 636;
    walk::Phase approach;
    approach.cells = {fixture::cell};
    approach.manual_after = true;
    approach.action_after = L"Interact: Elevator";
    approach.arrival_direction = 1;
    approach.arrival_interaction = field::route_progress::InteractionTarget{{2,2,1},19,5,true};
    path.walk_phases = {approach};
    const auto pulse = [] {
        walk::d_search_interactions(&fixture::interaction_observer, nullptr);
        fixture::step();
        walk::input_updated();
    };
    const auto pump = [] {
        auto waits = std::move(fixture::waits);
        fixture::waits.clear();
        for (auto& step : waits) if (step()) fixture::waits.push_back(std::move(step));
    };
    const auto begin = [&] {
        walk::start(path, &destination, TargetKind::Interact);
        walk::d_InputAxis(nullptr, nullptr);
        pulse();
    };
    const auto before = fixture::interaction_calls;
    const auto requests = fixture::requests;
    begin();
    expect(fixture::interaction_calls == before + 1 && walk::g_transition.waiting() && !fixture::ready,
        "The lift receives one native confirm and keeps the onward map leg");
    pulse();
    const auto waiting_axis = walk::d_InputAxis(nullptr, nullptr);
    expect(fixture::interaction_calls == before + 1 && !waiting_axis.x && !waiting_axis.y,
        "No repeated confirm or movement while the elevator script owns input");
    fixture::map_id = 636;
    events::fire(Kind::MapChanged); // Log shows an elevator can change map ID during Event without ChangeMap.
    events::fire(Kind::MapChanged);
    fixture::controller.enabled = false;
    pump();
    expect(fixture::requests == requests, "Arrival waits for the real controller even on the correct floor");
    fixture::ready = fixture::controller.enabled = true;
    pump();
    expect(fixture::requests == requests + 1 && fixture::last_requested.map_id == destination.map_id &&
        fixture::last_requested.cell == destination.cell, "Lift exit replans to the original destination once");
    walk::cancel();

    fixture::map_id = 264;
    path.next_map_id = 637;
    begin();
    events::fire(Kind::MapChanging);
    fixture::map_id = 637;
    fixture::ready = true;
    events::fire(Kind::MapChanged);
    pump();
    expect(fixture::interaction_calls == before + 2 && fixture::requests == requests + 2,
        "Native ChangeMap also retains a confirmed elevator route");
    walk::cancel();

    fixture::map_id = 270;
    path.next_map_id = 0;
    path.walk_phases[0].action_after = L"Operate the switch.";
    begin();
    expect(fixture::interaction_calls == before + 3 && walk::g_field_action_wait && walk::g_field_action_wait->started,
        "A same-floor switch arms its native return before confirming");
    pulse();
    expect(fixture::requests == requests + 2, "A running switch event never requests a route");
    fixture::ready = true;
    walk::field_action_returned(270);
    pulse();
    expect(fixture::requests == requests + 3 && fixture::route_results.size() == 3,
        "The settled switch result requests one updated route");
    fixture::route_results.back()(path);
    walk::d_InputAxis(nullptr, nullptr);
    pulse();
    expect(fixture::interaction_calls == before + 3 && !walk::active() &&
        fixture::spoken.back() == L"Autowalk stopped, Operate the switch.",
        "An unchanged route cannot toggle the same control again");

    fixture::auto_interact = false;
    fixture::confirm_starts_event = false;
    fixture::interactible.floor = 1;
    fixture::route_results.clear();
}

template<class Expect> void check_library_shelf_continuation(Expect expect)
{
    namespace walk = ffpr::fieldnav::autowalk;
    using field::TargetKind;
    fixture::game = game::Id::FF5;
    expect(field::install_field_autowalk_confirm(), "FFV attaches both ends of the native Confirm path");
    fixture::map_id = 281;
    fixture::ready = fixture::door_changes_state = fixture::controller.enabled = true;
    fixture::auto_interact = fixture::transition_blocked = fixture::manual = false;
    fixture::native = {};
    fixture::confirm_starts_event = false; // Confirm queues the native coroutine.
    fixture::map.observer = &fixture::interaction_observer;
    fixture::interaction_observer.player = &fixture::player;
    fixture::interaction_observer.candidate = &fixture::interactible;
    fixture::interaction_observer.observing = true;
    fixture::interactible = {15,5,1,true,true,false,{8,2,0}};
    fixture::same_cell_interaction = &fixture::wrong_interactible;
    fixture::forward_interaction = &fixture::interactible;
    walk::o_run_script = &fixture::run_script;
    const field::baked_nav::MapGoal destination{282, {1,5,8}};
    const int confirms = fixture::interaction_calls;
    int requested = fixture::requests;
    auto accept = [](const wchar_t* name) {
        fixture::ScriptName script{{}, static_cast<int32_t>(std::wcslen(name)), name};
        walk::d_run_script(nullptr, &script, nullptr, nullptr);
    };
    auto native_returns = [&](bool resumes) {
        fixture::transition_blocked = true;
        walk::field_action_returned(281);
        walk::input_updated();
        expect(fixture::requests == requested, "A shelf cannot replan during the native return");
        fixture::ready = true;
        fixture::transition_blocked = false;
        walk::input_updated();
        walk::input_updated();
        if (resumes) ++requested;
        expect(fixture::requests == requested && (!resumes || fixture::last_requested.map_id == destination.map_id),
            "Only the expected shelf script resumes once toward the selected save point");
    };

    field::PathInfo path;
    path.success = true;
    path.step_count = 1;
    walk::Phase approach;
    fixture::cell = {1,3,8};
    approach.cells = {fixture::cell,{1,3,7}};
    approach.manual_after = true;
    approach.action_after = L"Follow the route to move the shelves, then wait.";
    approach.field_action_script = L"sc_e_0223";
    path.walk_phases = {approach};
    walk::start(path, &destination, TargetKind::Spot);
    const auto axis = walk::d_InputAxis(nullptr, nullptr);
    expect(axis.y == 1 && !axis.x, "The step-on shelf receives the last native movement edge");
    fixture::cell = {1,3,7};
    accept(L"sc_e_0223");
    expect(walk::field_action_started(true), "The accepted floor contact retains the walk at Event entry");
    fixture::ready = false;
    walk::input_updated();
    expect(fixture::requests == requested && fixture::interaction_calls == confirms,
        "A floor contact runs without Confirm or route work during the scene");
    native_returns(true);

    fixture::cell = {1,7,2};
    fixture::auto_interact = true;
    approach.cells = {fixture::cell};
    approach.action_after = L"Examine the bookcase to move the shelves.";
    approach.arrival_direction = 1;
    approach.arrival_interaction = field::route_progress::InteractionTarget{{1,8,2},15,5,true};
    approach.field_action_script = L"sc_e_0223_2";
    path.step_count = 0;
    path.walk_phases = {approach};
    walk::start(path, &destination, TargetKind::Spot);
    walk::d_InputAxis(nullptr, nullptr);
    walk::input_updated();
    expect(fixture::interaction_calls == confirms + 1 && fixture::dispatched_candidate == &fixture::interactible,
        "Native Confirm reaches the examined shelf once despite an unrelated native candidate");
    fixture::seconds += 2.; // The live return-side shelf queued its script for two seconds.
    fixture::native = {1,0};
    const auto game_axis = walk::d_InputAxis(nullptr, nullptr);
    fixture::native = {};
    walk::input_updated();
    expect(walk::active() && game_axis.x == 1 && fixture::requests == requested &&
        fixture::interaction_calls == confirms + 1, "A queued shelf keeps the route and lets the game own its axis");
    accept(L"sc_e_0223_2");
    expect(walk::field_action_started(true), "The examined shelf starts its native Event");
    fixture::ready = false;
    native_returns(true);

    fixture::cell = {1,3,8};
    path.walk_phases.front().cells = {fixture::cell,{1,3,7}};
    path.walk_phases.front().arrival_interaction.reset();
    path.walk_phases.front().field_action_script = L"sc_e_0223";
    walk::start(path, &destination, TargetKind::Spot);
    walk::d_InputAxis(nullptr, nullptr);
    expect(walk::field_action_started(true), "An armed contact can wait for the script identity at Event entry");
    accept(L"unrelated_event");
    fixture::ready = false;
    native_returns(false);
    expect(!walk::active(), "An unrelated event cannot resume the planned shelf route");

    walk::cancel();
    fixture::auto_interact = false;
    fixture::route_results.clear();
}

template<class Expect> void check_esper_cave_contact(Expect expect)
{
    namespace walk = ffpr::fieldnav::autowalk;
    fixture::game = game::Id::FF6;
    fixture::map_id = 424;
    fixture::controller.enabled = true;
    walk::o_run_script = &fixture::run_script;
    field::baked_nav::MapGoal chest{423, {1,14,9}};
    chest.entity_id = 8;
    chest.object_type = int(field::baked::ObjType::TreasureBox);
    field::PathInfo path;
    path.success = true;
    path.step_count = 1;
    walk::Phase approach;
    approach.cells = {{1,15,26},{1,15,25}};
    approach.manual_after = true;
    approach.field_action_script = L"sc_e_0542";
    path.walk_phases = {approach};
    for (const bool accepted : {true, false}) {
        fixture::ready = true;
        fixture::cell = approach.cells.front();
        const int requests = fixture::requests;
        walk::start(path, &chest, field::TargetKind::Interact);
        expect(walk::d_InputAxis(nullptr, nullptr).y == 1, "The cave route walks to its exact sighting trigger");
        fixture::cell = approach.cells.back();
        expect(walk::field_action_started(false), "Gimmick entry retains the selected chest before native script acceptance");
        const auto* name = accepted ? L"sc_e_0542" : L"other_event";
        fixture::ScriptName script{{}, static_cast<int32_t>(std::wcslen(name)), name};
        walk::d_run_script(nullptr, &script, nullptr, nullptr);
        fixture::ready = false;
        fixture::transition_blocked = true;
        walk::field_action_returned(424);
        walk::input_updated();
        expect(fixture::requests == requests, "The cave route does no work until native field handback");
        fixture::transition_blocked = false;
        fixture::ready = true;
        walk::input_updated();
        expect(accepted ? fixture::requests == requests + 1 && fixture::last_requested.map_id == chest.map_id &&
                          fixture::last_requested.entity_id == chest.entity_id : fixture::requests == requests && !walk::active(),
               "Only the exact native sighting resumes the selected cave chest route");
        if (accepted) {
            field::PathInfo waiting;
            waiting.success = waiting.npc_approach = true;
            waiting.step_count = 1;
            walk::Phase safe_prefix;
            safe_prefix.cells = {fixture::cell, {1,16,25}};
            safe_prefix.wait_for_npc = true;
            waiting.walk_phases = {safe_prefix};
            fixture::route_results.back()(waiting);
            expect(walk::d_InputAxis(nullptr, nullptr).x == 1,
                   "The cave walk follows the safe prefix after the sighting");
            fixture::cell = safe_prefix.cells.back();
            const auto axis = walk::d_InputAxis(nullptr, nullptr);
            expect(walk::active() && !axis.x && !axis.y && fixture::requests == requests + 1,
                   "At its wait stance the cave walk releases movement and keeps its target");
            fixture::seconds += .6;
            walk::input_updated();
            expect(fixture::requests == requests + 2 && fixture::last_requested.map_id == chest.map_id &&
                   fixture::last_requested.entity_id == chest.entity_id,
                   "The existing obstacle refresh automatically requests the same cave chest");
            auto onward = waiting;
            onward.npc_approach = false;
            onward.walk_phases.front().wait_for_npc = false;
            onward.walk_phases.front().cells = {fixture::cell, {1,16,24}};
            fixture::route_results.back()(onward);
            expect(walk::d_InputAxis(nullptr, nullptr).y == 1,
                   "The cave walk resumes native movement when the wait clears");
        }
        walk::cancel();
        fixture::route_results.clear();
    }
}

template<class Expect> void check_ff5_chest_confirm(Expect expect)
{
    namespace walk = ffpr::fieldnav::autowalk;
    using field::TargetKind;
    const int chest_type = int(field::baked::ObjType::TreasureBox);
    fixture::game = game::Id::FF5;
    fixture::map_id = 101;
    fixture::interactible = {144,chest_type,2,true,true,false,{12,39,0}};
    fixture::wrong_interactible = {22,5,2,true,true,false,{12,38,0}};
    fixture::interaction_observer.candidate = &fixture::wrong_interactible;
    fixture::ready = fixture::auto_interact = true;
    fixture::selected_target = {};
    field::baked_nav::MapGoal goal{fixture::map_id,{2,12,39}};
    goal.entity_id = fixture::interactible.id;
    goal.object_type = chest_type;
    walk::Phase approach;
    approach.cells = {{2,12,37},{2,12,38}};
    approach.arrival_direction = 2;
    approach.arrival_interaction = field::route_progress::InteractionTarget{{2,12,39},goal.entity_id,chest_type};
    field::PathInfo path;
    path.success = true;
    path.step_count = 1;
    path.walk_phases = {approach};
    const auto arrive = [&](bool keep_destination) {
        fixture::cell = approach.cells.front();
        walk::start(path, &goal, TargetKind::Interact, {}, keep_destination);
        const auto axis = walk::d_InputAxis(nullptr, nullptr);
        const auto keys = fixture::confirm_keys;
        walk::d_search_interactions(&fixture::interaction_observer, nullptr);
        walk::input_updated();
        expect(axis.y == -1 && fixture::confirm_keys == keys,
            "Walking through an unrelated prompt leaves the route and native Confirm alone");
        fixture::cell = approach.cells.back();
        fixture::step();
        walk::input_updated();
    };
    const auto calls = fixture::interaction_calls;
    const auto keys = fixture::confirm_keys;
    arrive(true);
    fixture::player.moving_to_destination = true;
    walk::input_updated();
    expect(walk::active() && fixture::confirm_keys == keys, "Native destination movement must settle before Confirm");
    fixture::player.moving_to_destination = false;
    walk::input_updated();
    walk::input_updated();
    expect(fixture::confirm_keys == keys + 1 && fixture::interaction_calls == calls + 1 && !walk::active() &&
        fixture::dispatched_candidate == &fixture::interactible,
        "Native Confirm skips the unrelated same-cell target and opens the selected chest from the front");

    arrive(false);
    walk::input_updated();
    expect(fixture::interaction_calls == calls + 2 && !walk::active(),
        "A timed guide's chest uses the same native Confirm path");

    fixture::native_accepts_confirm = false;
    arrive(true);
    const auto rejected = fixture::confirm_keys;
    walk::input_updated();
    walk::input_updated();
    expect(fixture::confirm_keys == rejected + 1 && fixture::interaction_calls == calls + 2 && !walk::active(),
        "An engine veto after an exact lookup still releases the walk and never retries automatically");
    fixture::native_accepts_confirm = true;
    fixture::forward_interaction = &fixture::wrong_interactible;
    arrive(true);
    walk::input_updated();
    expect(fixture::interaction_calls == calls + 2 && !walk::active(),
        "An unrelated actor cannot receive automatic Confirm when both native searches find it");
    fixture::forward_interaction = &fixture::interactible;
    fixture::interactible.opened = true;
    arrive(true);
    walk::input_updated();
    expect(fixture::interaction_calls == calls + 2 && !walk::active(),
        "FFV never sends another automatic action to an opened chest");
    fixture::interactible.opened = false;

    // Native input outside the single synchronous automatic call is untouched.
    fixture::confirm_key(&fixture::controller, 0, nullptr);
    expect(fixture::interaction_calls == calls + 3 && fixture::dispatched_candidate == &fixture::wrong_interactible,
        "Manual Confirm still uses the game's normal current-cell priority");

    fixture::controller.mode = 1;
    arrive(true);
    fixture::interaction_observer.candidate = &fixture::interactible;
    walk::d_search_interactions(&fixture::interaction_observer, nullptr);
    walk::input_updated();
    expect(fixture::confirm_taps == 1 && fixture::interaction_calls == calls + 4 &&
        fixture::dispatched_candidate == &fixture::interactible && !walk::active(),
        "The exact observed chest follows the native touch route controller's action");
    fixture::controller.mode = 0;
    fixture::auto_interact = false;
}

template<class Expect> void check_ff5_ruins_chain_confirm(Expect expect)
{
    namespace walk = ffpr::fieldnav::autowalk;
    fixture::game = game::Id::FF5;
    fixture::map_id = 529;
    fixture::ready = fixture::controller.enabled = fixture::confirm_starts_event = true;
    fixture::interactible = {21,5,0,true,true,false,{19,4,0}};
    fixture::same_cell_interaction = nullptr;
    fixture::forward_interaction = &fixture::interactible;
    fixture::cell = {0,20,4};
    fixture::waits.clear();
    fixture::route_results.clear();
    const field::baked_nav::MapGoal chest{529,{0,26,3}};
    field::PathInfo path;
    path.success = true;
    path.next_map_id = 529;
    walk::Phase approach;
    approach.cells = {fixture::cell};
    approach.manual_after = true;
    approach.action_after = L"interact to cross";
    approach.arrival_direction = 3;
    approach.arrival_interaction = field::route_progress::InteractionTarget{{0,19,4},21,5,true};
    path.walk_phases = {approach};
    const auto keys = fixture::confirm_keys;
    const auto requests = fixture::requests;
    for (const bool enabled : {false, true}) {
        fixture::auto_interact = enabled;
        walk::start(path, &chest, field::TargetKind::Interact);
        walk::d_InputAxis(nullptr, nullptr);
        fixture::step();
        walk::input_updated();
        expect(fixture::confirm_keys == keys + int(enabled) && walk::active() &&
               fixture::facing == 3, "Ruins chain keeps its destination and only sends Confirm with Auto-interact enabled");
        if (!enabled) {
            fixture::manual = true;
            walk::input_updated();
            fixture::manual = false;
            expect(walk::active() && walk::field_action_started(true),
                "the player's Confirm preserves the chain route and the native event owns the handoff");
            fixture::ready = false;
            events::fire(events::Kind::MapChanging);
            fixture::cell = {0,19,12};
            events::fire(events::Kind::MapChanged);
            for (auto& wait : fixture::waits) wait();
            expect(fixture::requests == requests, "the manual chain waits for native field readiness");
            fixture::ready = true;
            for (auto& wait : fixture::waits) wait();
            expect(fixture::requests == requests + 1 && fixture::last_requested.cell == chest.cell &&
                fixture::confirm_keys == keys, "manual Confirm resumes the original chest route without another command");
            walk::cancel();
            fixture::waits.clear();
            fixture::cell = {0,20,4};
        }
    }
    events::fire(events::Kind::MapChanging);
    fixture::cell = {0,19,12};
    events::fire(events::Kind::MapChanged);
    for (auto& wait : fixture::waits) wait();
    expect(fixture::requests == requests + 1 && fixture::confirm_keys == keys + 1,
           "The same-room chain owns movement until the field controller is ready");
    fixture::ready = true;
    for (auto& wait : fixture::waits) wait();
    expect(fixture::requests == requests + 2 && fixture::last_requested.map_id == 529 &&
           fixture::last_requested.cell == chest.cell && fixture::confirm_keys == keys + 1,
           "Ruins chain keeps the chest selected and resumes once from the chain landing");
    walk::cancel();
    fixture::waits.clear();
    fixture::route_results.clear();
    fixture::auto_interact = fixture::confirm_starts_event = false;
}

template<class Expect> void check_route_refresh(Expect expect)
{
    namespace readout=ffpr::fieldnav::route_readout;
    using events::Kind;
    using field::baked_route::Cell;
    readout::install();
    fixture::waits.clear();
    fixture::ready=fixture::automatic_readout=fixture::pose_ready=true;
    fixture::menu=fixture::transition_blocked=false;
    fixture::map_id=261;
    fixture::cell={1,13,26};
    const auto pump=[] {
        auto steps=std::move(fixture::waits);
        fixture::waits.clear();
        for(auto& step:steps)if(step())fixture::waits.push_back(std::move(step));
    };
    int refreshes=0, chunks=0;
    Cell route_origin;
    const auto refresh=[&] {++refreshes;route_origin=fixture::cell;};
    const auto next_chunk=[&] {++chunks;};
    const auto walking=[] {
        field::PathInfo path;
        path.success=true;
        path.step_count=2;
        field::route_progress::Phase phase;
        phase.cells={{1,13,26},{1,13,25},{1,13,24}};
        path.walk_phases={phase};
        path.readout_cells=phase.cells;
        return path;
    };
    auto path=walking();
    auto token=readout::begin(refresh);
    readout::follow(path,token,next_chunk);
    readout::motion_input();
    const int before_battle=fixture::pose_reads;
    events::fire(Kind::BattleEntering);
    events::fire(Kind::BattleStart);
    fixture::cell={1,13,24};
    pump();
    expect(!readout::current(token)&&chunks==0&&fixture::pose_reads==before_battle,
           "battle entry retires the pre-battle chunk without sampling native movement");
    events::fire(Kind::BattleEnd);
    expect(refreshes==0&&fixture::waits.empty(),"battle result alone cannot queue field route capture");
    fixture::ready=false;
    readout::field_returned(false);
    readout::field_returned(false);
    pump();
    expect(refreshes==0&&fixture::waits.size()==1&&fixture::pose_reads==before_battle,
           "a repeated native field return waits for readiness without reading the player");
    fixture::ready=true;
    fixture::pose_ready=false;
    pump();
    expect(refreshes==0&&fixture::waits.size()==1,"the refresh waits for the placed field player");
    fixture::pose_ready=true;
    fixture::cell={1,13,22};
    pump();readout::field_returned(false);pump();
    expect(refreshes==1&&route_origin==Cell{1,13,22}&&!readout::battle_refresh_pending(),
           "the route refreshes once at the actual post-battle landing");

    readout::begin(refresh); // a new directions request can be interrupted before publication
    events::fire(Kind::BattleEntering);
    events::fire(Kind::BattleStart);
    events::fire(Kind::MapChanging);
    events::fire(Kind::MapChanged);
    expect(readout::battle_refresh_pending(),"battle refresh retains its destination through a scripted map handoff");
    fixture::map_id=270;
    readout::field_returned(false);pump();
    expect(refreshes==2&&!readout::battle_refresh_pending(),"the new map has one battle refresh owner");

    path=walking();
    path.readout_cells.clear();
    path.walk_phases.back().manual_after=true;
    path.walk_phases.back().action_after=L"Operate the switch.";
    token=readout::begin(refresh);
    readout::follow(path,token,next_chunk);
    expect(readout::expects_field_action(),"a fully spoken in-place switch records its interaction stance");
    readout::field_action_started(270,{1,13,25});
    readout::field_returned(true);pump();
    expect(refreshes==2,"an unrelated script elsewhere does not refresh the route");
    readout::field_action_started(270,{1,13,24});
    readout::field_returned(false);pump();
    expect(refreshes==2,"a switch needs its native script return");
    fixture::transition_blocked=true;
    readout::field_returned(true);pump();
    expect(refreshes==2&&fixture::waits.size()==1,"native action return waits for the field to settle");
    fixture::transition_blocked=false;
    fixture::cell={1,12,21};
    pump();readout::field_returned(true);pump();
    expect(refreshes==3&&route_origin==Cell{1,12,21},"a same-floor platform switch refreshes once from its new pose");

    path.readout_limited=true;
    readout::follow(path,readout::begin(refresh),next_chunk);
    expect(!readout::expects_field_action(),"an action beyond the spoken chunk is not armed");
    path.readout_limited=false;
    path.next_map_id=271;
    readout::follow(path,readout::begin(refresh),next_chunk);
    expect(!readout::expects_field_action(),"a map-changing interaction keeps its existing continuation");
    events::fire(Kind::BattleEntering);
    readout::field_returned(false);
    events::fire(Kind::TitleScreen);pump();
    expect(refreshes==3,"the title drops a queued refresh");
    fixture::automatic_readout=false;
    readout::follow(path,readout::begin(refresh),next_chunk);
    events::fire(Kind::BattleEntering);
    readout::field_returned(false);pump();
    expect(refreshes==3,"refresh remains silent with automatic readout off");

    namespace movement=ffpr::audio;
    movement::install();
    movement::o_OnTouchPadCallback=&fixture::touch;
    fixture::automatic_readout=true;
    fixture::vehicle={true,1,1,L""};
    fixture::cell={1,13,26};
    fixture::position={0,0,0};
    const auto motion=[](unity::Vec2 axis) {movement::d_OnTouchPadCallback(&fixture::controller,axis,nullptr);};
    const auto settle=[&] {
        auto checks=std::move(fixture::wall_checks);
        fixture::wall_checks.clear();
        for(auto& check:checks)check();
        pump();
    };
    const auto show_chunk=[&] {
        auto chunk=walking();
        chunk.readout_limited=true;
        chunk.step_count=3;
        chunk.walk_phases.back().cells={{1,13,26},{1,12,26},{1,11,26},{1,11,25}};
        chunk.readout_cells=chunk.walk_phases.back().cells;
        readout::follow(chunk,readout::begin(refresh),next_chunk);
    };
    show_chunk();
    motion({-1,0});
    fixture::cell={1,10,26};
    fixture::position={-48,0,0};
    settle();
    expect(refreshes==3&&chunks==0&&fixture::obstacle_queries==0,
           "overshooting west is silent and retains the destination for recovery");
    fixture::edge_open=false;
    motion({0,1});settle();
    expect(refreshes==3&&fixture::obstacle_queries==0,
           "a newer turn replaces the pending west sample without probing its old tile");
    settle();
    expect(refreshes==4&&route_origin==Cell{1,10,26}&&fixture::obstacle_queries==1&&
           fixture::attempted_destination.x==-48&&fixture::attempted_destination.y==16,
           "a blocked north move refreshes from the actual tile and native attempted direction");
    show_chunk();
    motion({0,1});settle();motion({0,1});settle();
    expect(refreshes==4&&fixture::obstacle_queries==1,"holding against a wall stays quiet after the new readout");
    motion({0,0});motion({0,1});motion({0,0});settle();
    expect(refreshes==5&&fixture::obstacle_queries==2,"a released key can make a distinct obstacle hit, even on a short tap");
    show_chunk();
    fixture::edge_open=true;
    motion({0,-1});settle();
    expect(refreshes==5&&fixture::obstacle_queries==3,"a stationary but natively open edge is not an obstacle");
    motion({1,0});
    events::fire(Kind::BattleEntering);settle();
    expect(refreshes==5&&fixture::obstacle_queries==3,"battle entry retires a queued obstacle observation");

    path=walking();
    path.readout_cells.clear();
    fixture::cell={1,13,25};
    fixture::position={208,-400,0};
    readout::follow(path,readout::begin(refresh),next_chunk);
    motion({0,1});
    fixture::cell={1,13,24};
    fixture::position={208,-384,0};
    settle();
    expect(!readout::obstacle_token(),"arriving at the destination ends obstacle correction for the old route");

    fixture::cell={1,10,26};
    fixture::position={-48,0,0};
    fixture::edge_open=false;
    show_chunk();
    motion({0,1});
    fixture::cell={1,10,25};
    fixture::position={-48,16,0};
    settle();
    expect(refreshes==5&&fixture::obstacle_queries==3,
           "a native step toward the obstacle is quiet during the first sample");
    settle();
    expect(refreshes==6&&route_origin==Cell{1,10,25}&&fixture::obstacle_queries==4&&
           fixture::attempted_destination.y==32,
           "a held direction that moved during sampling still detects the obstacle at its new tile");

    readout::Guide guide;
    path=walking();
    path.readout_cells.clear();
    path.next_map_id=271;
    readout::follow(path,guide.begin(refresh),next_chunk);
    events::fire(Kind::MapChanging);
    fixture::map_id=271;
    events::fire(Kind::MapChanged);
    expect(guide.resuming()&&readout::guide_transition_pending(),
           "a spoken guide exit owns the expected floor arrival");
    const int before_arrival=fixture::pose_reads;
    fixture::ready=false;pump();
    expect(refreshes==6&&fixture::pose_reads==before_arrival,
           "the guide does not sample during the arrival transition");
    fixture::ready=true;fixture::cell={1,5,7};pump();pump();
    expect(refreshes==7&&route_origin==Cell{1,5,7},
           "the guide rereads exactly once from the ready arrival tile");
    path.next_map_id=272;
    readout::follow(path,guide.begin(refresh),next_chunk);
    events::fire(Kind::MapChanging);fixture::map_id=273;events::fire(Kind::MapChanged);pump();
    expect(refreshes==7&&!readout::guide_transition_pending(),"an unrelated exit never replays the guide's route");
    const auto ordinary=readout::begin(refresh);guide.cancel();
    expect(readout::current(ordinary),"stopping a guide preserves a later ordinary directions request");
}

template<class Expect> void check_ff5_vehicle_handoffs(Expect expect)
{
    namespace walk = ffpr::fieldnav::autowalk;
    const walk::Cell park{1,36,38}, flight_tile{1,36,39}, landing{1,36,40}, istory{1,36,41};
    const field::VehicleState foot{true,1,1,L""}, bird{true,5,10,L""};
    fixture::game = game::Id::FF5;
    walk::g_key_bird.hooked = true;
    fixture::cell = park;
    fixture::vehicle = foot;
    const auto axis = [] { return walk::d_InputAxis(nullptr, nullptr); };
    const auto world_action = [] {
        const auto key = field::vehicle_world_key() == field::VehicleWorldKey::Back ? &fixture::cancel_key : nullptr;
        return input::d_listener_down(nullptr, key, 3, false, false, nullptr);
    };
    const auto next_frame = [] { fixture::step(); walk::input_updated(); };
    walk::Phase approach, fly, continue_on_foot;
    approach.cells = {park};
    fly.cells = {park, flight_tile, landing};
    fly.action_before = L"board the Black Chocobo";
    fly.action_cell = park;
    fly.vehicle_before = walk::VehicleAction::ConfirmBoard;
    fly.transportation_id = 5;
    continue_on_foot.cells = {landing, istory};
    continue_on_foot.action_before = L"land";
    continue_on_foot.action_cell = landing;
    continue_on_foot.vehicle_before = walk::VehicleAction::ConfirmLand;
    continue_on_foot.transportation_id = 5;
    field::PathInfo path;
    path.success = path.wraps = true;
    path.map_width = path.map_height = 256;
    path.walk_phases = {approach, fly, continue_on_foot};

    walk::start(path);
    fixture::player.moving = true;
    expect(!world_action() && !axis().y, "Black Chocobo boarding waits while the native player is still moving");
    fixture::player.moving = false;
    next_frame();
    expect(!world_action() && !axis().y && !world_action(), "world action runs before the board stance is armed");
    next_frame();
    expect(world_action(), "action-first world input sees the Black Chocobo boarding edge");
    // A successful WorldActionCommand can skip the axis for the entire frame.
    fixture::transition_blocked = true;
    fixture::ready = fixture::controller.enabled = false;
    next_frame();
    expect(!world_action() && !axis().y && walk::active(), "native boarding owns its transition and keeps the route pending");
    fixture::transition_blocked = false;
    fixture::ready = fixture::controller.enabled = true;
    fixture::controller.mode = 3;
    fixture::vehicle = bird;
    next_frame();
    expect(!world_action() && axis().x != 0.f && walk::active(),
        "the native Black Chocobo mode starts turning toward the flight leg");
    fixture::field_controller.angle = 180;
    next_frame();
    expect(axis().y == 1.f, "the Black Chocobo moves forward when facing the planned southbound leg");
    fixture::cell = flight_tile;
    next_frame();
    expect(!world_action() && axis().y == 1.f, "the flight continues through the planned tile");
    fixture::cell = landing;
    next_frame();
    expect(!world_action() && !axis().y && !world_action(), "Istory grassland is reached before a single complete-frame landing edge");
    next_frame();
    expect(!input::d_GetKeyDown(nullptr, 0, nullptr) && world_action(),
        "the flying Black Chocobo uses the native Back binding instead of the walking Confirm binding");
    next_frame();
    expect(!world_action() && !axis().y, "an outstanding landing never repeats Confirm or moves while still aboard");
    fixture::vehicle = foot;
    fixture::controller.mode = 0;
    next_frame();
    expect(axis().y == -1.f && walk::active(), "the confirmed native walking mode continues toward Istory");
    fixture::cell = istory;
    next_frame();
    axis();
    expect(!walk::active(), "the destination walk completes after boarding, flight and landing");

    field::baked_nav::MapGoal direct_goal{1,park,false,{},5};
    path.walk_phases = {approach, fly};
    path.walk_phases.back().cells = {park};
    fixture::cell = park;
    walk::start(path, &direct_goal);
    next_frame();
    expect(!world_action() && !axis().y && walk::active(), "direct selection already on the mount still arms autowalk");
    next_frame();
    expect(world_action(), "directly selected Black Chocobo receives the native Confirm");
    fixture::controller.mode = 3;
    fixture::vehicle = bird;
    next_frame();
    axis();
    expect(!walk::active() && !world_action(), "direct selection completes only after the native Black Chocobo mode");

    fixture::controller.mode = 0;
    fixture::vehicle = foot;
    walk::start(path, &direct_goal);
    axis();
    fixture::manual = true;
    next_frame();
    fixture::manual = false;
    expect(!walk::active() && !world_action(), "real manual input cancels a queued vehicle key before the world reads it");
    walk::start(path, &direct_goal);
    axis();
    fixture::cell = flight_tile;
    next_frame();
    expect(!world_action(), "moving away from the verified action tile drops the queued vehicle key");
    walk::cancel();

    path.walk_phases = {continue_on_foot};
    fixture::cell = landing;
    fixture::controller.mode = 3;
    fixture::vehicle = bird;
    walk::start(path);
    axis();
    next_frame();
    expect(world_action(), "the declined-landing case dispatches the correct native edge once");
    fixture::vehicle = {true,7,10,L""};
    next_frame();
    expect(!world_action() && !axis().y && walk::active(), "a different riding mode is not a successful dismount");
    fixture::seconds += walk::kVehicleHandoffSeconds;
    next_frame();
    expect(!walk::active() && !world_action() &&
        fixture::spoken.back() == L"Autowalk stopped. The vehicle action did not complete.",
        "a declined landing times out with a specific message and releases input");
    fixture::cell = {1,1,1};
    fixture::game = game::Id::FF1;
    fixture::controller.mode = 0;
    fixture::field_controller.angle = 0;
    fixture::vehicle = foot;
}

template<class Expect> void check_ff5_timed_step(Expect expect)
{
    namespace walk=ffpr::fieldnav::autowalk;
    fixture::game=game::Id::FF5;fixture::map_id=397;fixture::ready=true;
    fixture::cell={2,6,10};fixture::player={};fixture::native={};
    field::PathInfo path;
    path.success=true;path.step_count=1;path.map_width=path.map_height=20;
    path.walk_phases.emplace_back();path.walk_phases.front().cells={{2,6,10},{2,7,10}};
    bool window=false;int sends=0,checks=0;
    const auto start=[&]{return walk::start_timed_step(path,[&](double duration)->std::optional<bool>{
        ++checks;expect(std::abs(duration-.08)<.001,"the timing gate reads the native tile duration");return window;
    },[&]{++sends;});};
    expect(start(),"a timed FFV edge starts using the normal input owner");
    expect(walk::d_InputAxis(nullptr,nullptr).x==0&&sends==0&&checks==1,"a closed window publishes no movement");
    fixture::step();window=true;
    expect(walk::d_InputAxis(nullptr,nullptr).x==1&&sends==1,"the matching window publishes Right once");
    expect(walk::d_InputAxis(nullptr,nullptr).x==1&&sends==1,"native consumers share the same offered input frame");
    fixture::step();
    expect(walk::d_InputAxis(nullptr,nullptr).x==0&&sends==1,"a missed or consumed step cannot be offered late");
    fixture::cell={2,7,10};walk::d_InputAxis(nullptr,nullptr);
    expect(!walk::active(),"the adjacent contact ends the standalone step");
    fixture::cell={2,6,10};expect(start(),"a fresh request can own a new timing window");
    fixture::manual=true;walk::input_updated();fixture::manual=false;
    expect(!walk::active()&&walk::d_InputAxis(nullptr,nullptr).x==0&&sends==1,"manual input cancels an armed step");
    expect(start(),"another timing window can be armed before a native transition");
    fixture::ready=false;
    expect(walk::d_InputAxis(nullptr,nullptr).x==0&&sends==1,"the transition cannot dispatch the waiting timed step");
    walk::cancel();fixture::ready=true;
    path.step_count=2;path.walk_phases.front().cells={{2,6,10},{2,7,10},{2,7,9}};
    for(const auto id:{game::Id::FF5,game::Id::FF6}) {
        fixture::game=id;
        const bool cave=id==game::Id::FF6;
        fixture::sealed_gate_route=cave;
        fixture::sealed_gate_handoff=cave;
        fixture::static_puzzle_walk=cave; // The cave keeps its own native handoff.
        const auto speech_before=fixture::spoken.size();
        const auto arrivals=fixture::module_puzzle_arrivals;
        fixture::cell={2,6,10};
        const double window_seconds=id==game::Id::FF6?.8:.5;
        expect(walk::start_windowed_guide_leg(path,frame::now()+window_seconds),"a certified crossing is offered to the native owner");
        fixture::seconds+=.2;
        expect(walk::d_InputAxis(nullptr,nullptr).x==0&&!walk::active(),"a delayed input cannot start a crossing that no longer fits");
        if(cave)fixture::waits.back()();
        expect(walk::start_windowed_guide_leg(path,frame::now()+1.),"a full safe window arms the exact crossing");
        expect(walk::d_InputAxis(nullptr,nullptr).x==1&&walk::active(),"native duration allows the first edge inside the safe window");
        fixture::cell={2,7,10};fixture::step();
        expect(walk::d_InputAxis(nullptr,nullptr).y==1&&walk::active(),"the approved crossing turns on the exact next edge");
        fixture::cell={2,7,9};fixture::step();walk::d_InputAxis(nullptr,nullptr);
        expect(!walk::active(),"the safe cell ends the timed crossing");
        if(cave) {
            fixture::waits.back()();
            expect(fixture::spoken.size()==speech_before&&fixture::module_puzzle_arrivals==arrivals+2,
                   "FFVI forwards a missed window and an intermediate arrival silently to the cave owner");
            fixture::sealed_gate_handoff=false;
            fixture::cell={2,6,10};fixture::step();
            walk::start(path,nullptr,field::TargetKind::Spot,{},false,false);
            walk::d_InputAxis(nullptr,nullptr);
            fixture::cell={2,7,10};fixture::step();walk::d_InputAxis(nullptr,nullptr);
            fixture::cell={2,7,9};fixture::step();walk::d_InputAxis(nullptr,nullptr);
            fixture::waits.back()();
            expect(fixture::spoken.size()==speech_before+1&&fixture::spoken.back()==L"Arrived"&&
                   fixture::module_puzzle_arrivals==arrivals+3,
                   "the actual cave destination queues an arrival and retires through its owner");
        }
    }
    fixture::sealed_gate_route=fixture::sealed_gate_handoff=fixture::static_puzzle_walk=false;
    fixture::game=game::Id::FF1;fixture::map_id=1;fixture::cell={1,1,1};
}

int main(){
 namespace a=ffpr::fieldnav::autowalk;int failures=0;auto expect=[&](bool b,const char*s){if(!b){++failures;std::printf("FAIL %s\n",s);}};
 a::install();
 fixture::controller.player=&fixture::player;fixture::map.controller=&fixture::field_controller;a::g_hooked=true;a::o_InputAxis=&fixture::native_axis;a::o_airship_update=&fixture::flight;
 input::o_GetKeyDown=input::o_GetKey=input::o_GetKeyUp=&fixture::native_key;input::o_listener_down=&fixture::listener;
 check_ff5_timed_step(expect);
 check_ff5_vehicle_handoffs(expect);
 field::PathInfo p;p.success=true;p.map_width=p.map_height=8;
 a::Phase walk;walk.cells={{1,1,1}};a::Phase fly;fly.cells={{1,2,1},{1,3,1},{1,4,1}};fly.action_before=L"board";fly.vehicle_before=a::VehicleAction::ConfirmBoard;fly.transportation_id=3;fly.vehicle_direction=1;fly.action_cell=a::Cell{1,1,1};
 a::Phase land;land.cells={{1,4,1},{1,4,2}};land.action_before=L"land";land.vehicle_before=a::VehicleAction::ConfirmLand;land.transportation_id=3;land.action_cell=a::Cell{1,4,1};p.walk_phases={walk,fly,land};
 a::start(p);expect(a::active()&&a::travelling(),"a published route owns the field leg");auto axis=a::d_InputAxis(nullptr,nullptr);expect(axis.x==0&&axis.y==0&&!input::d_GetKeyDown(nullptr,0,nullptr),"axis-first producer arms without moving or issuing a partial-frame Confirm");
 fixture::step();a::d_InputAxis(nullptr,nullptr);expect(input::d_GetKeyDown(nullptr,0,nullptr),"axis-first consumer sees Confirm on the next complete frame");
 expect(!input::d_GetKeyDown(nullptr,1,nullptr)&&input::d_listener_down(nullptr,nullptr,3,false,false,nullptr),"one pulse reaches manager and listener only for correct action");
 fixture::step();fixture::ready=false;fixture::controller.enabled=false;a::input_updated();expect(a::active()&&a::d_InputAxis(nullptr,nullptr).x==0,"boarding animation releases movement and preserves route");
 fixture::ready=true;fixture::controller.enabled=true;fixture::vehicle={true,3,3,L""};fixture::cell={1,2,1};fixture::step();axis=a::d_InputAxis(nullptr,nullptr);expect(axis.x==1&&a::active(),"matching boarded owner resumes riding leg");
 fixture::player.moving=true;expect(a::d_InputAxis(nullptr,nullptr).x==0,"native in-progress movement cannot advance route");fixture::player.moving=false;fixture::cell={1,3,1};fixture::step();expect(a::d_InputAxis(nullptr,nullptr).x==1,"next completed tile advances route");
 fixture::cell={1,4,1};fixture::step();a::d_InputAxis(nullptr,nullptr);
 fixture::step();expect(input::d_GetKeyDown(nullptr,0,nullptr),"landing uses native confirm");fixture::vehicle={true,1,1,L""};fixture::step();axis=a::d_InputAxis(nullptr,nullptr);expect(axis.y==-1&&a::active(),"native walking state resumes last leg");
 fixture::cell={1,4,2};fixture::step();a::d_InputAxis(nullptr,nullptr);expect(!a::active()&&!a::virtual_key(0),"arrival releases all synthetic input");
 for(int game_number:{3,6}) {
  fixture::game=static_cast<game::Id>(game_number);fixture::cell={1,1,1};fixture::vehicle={true,1,1,L""};
  a::Phase manual_board=fly;manual_board.vehicle_before=a::VehicleAction::None;p.walk_phases={walk,manual_board};a::start(p);fixture::step();a::d_InputAxis(nullptr,nullptr);
  expect(!a::active()&&!a::virtual_key(0),"manual airship boundary stops the walker without a confirm pulse in FF3/FF6");
 }
 fixture::game=game::Id::FF6;fixture::controller.airship=true;fixture::vehicle={true,3,3,L""};fixture::cell={1,2,1};fixture::field_controller.angle=90;fly.action_before.clear();fly.vehicle_before=a::VehicleAction::None;land.vehicle_before=a::VehicleAction::BackLand;p.walk_phases={fly,land};a::start(p);
 axis=a::d_InputAxis(nullptr,nullptr);expect(std::fabs(axis.x)<.00001&&std::fabs(axis.y+1)<.00001,"FF6 native camera rotation receives inverse-transformed cardinal axis");a::d_airship_update(&fixture::controller,nullptr);expect(fixture::shoulders&&!fixture::controller.up&&!fixture::controller.down,"FF6 holds both native shoulder inputs during flight and restores them afterwards");
 fixture::controller.up=true;a::d_airship_update(&fixture::controller,nullptr);expect(fixture::controller.up&&!fixture::controller.down,"native pre-existing shoulder hold survives synthetic flight");fixture::controller.up=false;
 fixture::cell={1,3,1};fixture::step();a::d_InputAxis(nullptr,nullptr);fixture::cell={1,4,1};fixture::step();a::d_InputAxis(nullptr,nullptr);
 fixture::step();expect(input::d_GetKeyDown(nullptr,1,nullptr)&&!input::d_GetKeyDown(nullptr,0,nullptr),"FF6 lands with Back rather than Confirm");
 a::cancel();fixture::cell={1,2,1};fixture::controller.cached={.75f,.75f};
 a::Phase corner;corner.cells={{1,2,1},{1,3,1},{1,3,2}};p.walk_phases={corner};a::start(p);fixture::step();a::d_airship_update(&fixture::controller,nullptr);
 expect(std::fabs(fixture::moved.x-1)<.00001&&std::fabs(fixture::moved.y)<.00001,"flight movement consumes current route axis rather than prior stored input");
 fixture::cell={1,3,1};fixture::step();a::d_airship_update(&fixture::controller,nullptr);
 expect(std::fabs(fixture::moved.x)<.00001&&std::fabs(fixture::moved.y+1)<.00001,"native stored-axis pipeline turns at the route corner without an extra straight move");
 fixture::cell={1,3,2};fixture::step();a::d_airship_update(&fixture::controller,nullptr);
 expect(!a::active()&&std::fabs(fixture::moved.x)<.00001&&std::fabs(fixture::moved.y)<.00001,"arrival releases cached native flight input before movement");
 fixture::cell={1,2,1};a::start(p);fixture::step();a::d_airship_update(&fixture::controller,nullptr);a::cancel();fixture::step();a::d_airship_update(&fixture::controller,nullptr);
 expect(std::fabs(fixture::moved.x)<.00001&&std::fabs(fixture::moved.y)<.00001,"explicit cancel releases the owned stored axis on the next native observation");
 a::start(p);fixture::native={.5f,0};fixture::step();a::d_airship_update(&fixture::controller,nullptr);expect(!a::active()&&fixture::controller.cached.x==.5f,"native manual axis takes priority and is preserved");fixture::native={};
 fixture::manual=true;a::input_updated();expect(!a::active()&&!a::virtual_key(1),"manual input cancels pending landing and releases pulse");fixture::manual=false;
 a::start(p);a::g_planning=true;a::g_key_action=0;a::g_key_frame=frame::count();
 const int cleaned_before=fixture::cleaned;
 events::fire(events::Kind::BattleEntering);
 expect(!a::active()&&!a::virtual_input_active()&&fixture::cleaned==cleaned_before,
  "battle prefix immediately releases virtual movement/keys/planning without route cleanup");
 events::fire(events::Kind::BattleStart);
 expect(fixture::cleaned==cleaned_before,"a goal-free walk has nothing to retain or retire at battle readiness");
 a::cancel();fixture::controller.airship=false;fixture::controller.mode=0;fixture::cell={1,2,1};
 for(int game=1;game<=6;++game) {
  fixture::game=game::Id(game);
  a::g_key_bird.hooked=a::g_touch_bird.hooked=true; // each game installs its applicable native hooks at boot
  for(int mode:{0,1,2,5,6}) {fixture::controller.mode=mode;expect(a::controller_ok(&fixture::player),"ordinary, touch and special-airship input profiles are supported across all six games");}
  if(game==3||game==5||game==6)for(int mode:{3,4}) {fixture::controller.mode=mode;expect(a::controller_ok(&fixture::player),"key/touch ground-bird controllers have their own native steering profile");}
  fixture::controller.mode=7;expect(!a::controller_ok(&fixture::player),"native up/down choice controller is not mistaken for free spatial movement");
  fixture::controller.mode=0;a::g_airship_hooked=false;
  a::start(p);expect(a::active(),"unavailable flight hook cannot disable ordinary autowalk");a::cancel();a::g_airship_hooked=true;
 }
 fixture::controller.mode=0;fixture::controller.enabled=false;field::baked_nav::MapGoal goal;goal.map_id=1;
 a::start(p,&goal);expect(a::g_planning&&!a::g_active&&!a::travelling()&&!fixture::waits.empty(),"temporary input disable begins bounded readiness wait without movement ownership");
 auto ready_wait=fixture::waits.back();fixture::controller.enabled=true;const int requests=fixture::requests;
 expect(!ready_wait()&&fixture::requests==requests+1&&a::g_planning&&!a::g_active,"input readiness requests a fresh route instead of moving on stale path cells");
 events::fire(events::Kind::BattleEntering);expect(!a::active()&&!ready_wait(),"battle cancels input readiness and cannot resume it later");events::fire(events::Kind::BattleStart);
 fixture::controller.enabled=false;a::start(p,&goal);auto expires=fixture::waits.back();fixture::seconds+=1;
 expect(!expires()&&!a::active(),"input readiness timeout retires the pending request");fixture::controller.enabled=true;
 a::start(p);fixture::manual=true;a::input_updated();expect(!a::active()&&!a::travelling(),"fresh physical movement key releases travel ownership with Autowalk still enabled");fixture::manual=false;
 // Exercise the actual native owner, not just the pure route follower. A failed
 // live edge schedules one worker request outside the input-axis callback.
 field::PathInfo detour=p;detour.step_count=2;detour.walk_phases.front().cells={{1,2,1},{1,2,2},{1,3,2}};
 field::PathInfo waiting=p;waiting.step_count=0;waiting.npc_approach=true;waiting.walk_phases.resize(1);
 waiting.walk_phases.front()={};waiting.walk_phases.front().cells={{1,2,1}};
 waiting.walk_phases.front().wait_for_npc=true;waiting.walk_phases.front().action_after=L"Wait for Black Mage to move.";
 waiting.full_description=waiting.walk_phases.front().action_after;
 for(int number=1;number<=6;++number) {
  fixture::game=game::Id(number);fixture::cell={1,2,1};fixture::edge_open=false;
  a::start(p,&goal);const int before=fixture::requests;
  auto paused=a::d_InputAxis(nullptr,nullptr);
  expect(a::active()&&a::g_replan_needed&&paused.x==0&&paused.y==0&&fixture::requests==before,
   "live NPC collision pauses without declaring blocked or capturing inside the axis hook in all six games");
  a::input_updated();expect(fixture::requests==before+1&&a::g_planning,"owner update admits exactly one fresh detour request");
  a::input_updated();a::d_InputAxis(nullptr,nullptr);
  expect(fixture::requests==before+1&&a::active(),"pending worker cannot accumulate duplicate reroutes or move on the old path");
  fixture::route_results.back()(detour);fixture::edge_open=true;auto rerouted=a::d_InputAxis(nullptr,nullptr);
  expect(rerouted.x==0&&rerouted.y==-1&&a::active(),"fresh detour resumes through native movement without walking into the old obstruction");
  const auto notice_count=[&]{return std::count(fixture::spoken.begin(),fixture::spoken.end(),L"Wait for Black Mage to move.");};
  const auto notices=notice_count();
  fixture::speak_walk_path=true;
  a::cancel();a::start(waiting,&goal);a::d_InputAxis(nullptr,nullptr);a::input_updated();
  fixture::speak_walk_path=false;
  expect(notice_count()==notices,"Autowalk starts a temporary approach silently even with path speech enabled");
  fixture::route_results.back()(waiting);const int first=fixture::requests;
  fixture::seconds+=.25;a::input_updated();expect(fixture::requests==first,"temporary wait retries are rate bounded");
  fixture::seconds+=.3;a::input_updated();expect(fixture::requests==first+1,"temporary wait obtains a new actor snapshot after its retry interval");
  a::input_updated();expect(fixture::requests==first+1&&notice_count()==notices,"one in-flight retry with no wait speech");
  auto stale=fixture::route_results.back();fixture::manual=true;a::input_updated();fixture::manual=false;
  expect(!a::active(),"manual input cancels a doorway retry immediately");
  a::start(detour,&goal);stale(waiting);auto still_current=a::d_InputAxis(nullptr,nullptr);
  expect(still_current.y==-1&&!a::g_replan_needed,"cancelled wait callback cannot replace a newer walk");
  a::cancel();a::start(waiting,&goal);a::d_InputAxis(nullptr,nullptr);a::input_updated();
  fixture::route_results.back()(detour);fixture::edge_open=false;a::d_InputAxis(nullptr,nullptr);
  fixture::seconds+=31;a::input_updated();
  expect(!a::active(),"a fresh-looking route to the same native-vetoed edge cannot extend the bounded wait forever");
  fixture::edge_open=true;
  a::start(detour,&goal);a::d_InputAxis(nullptr,nullptr);fixture::seconds+=2.1;
  a::d_InputAxis(nullptr,nullptr);
  expect(a::active()&&a::g_replan_needed,"native movement stalled after an accepted edge also requests a fresh detour");
  a::cancel();
  a::start(waiting,&goal);a::d_InputAxis(nullptr,nullptr);a::input_updated();auto focus_stale=fixture::route_results.back();
  fixture::focus=false;a::input_updated();fixture::focus=true;focus_stale(detour);
  expect(!a::active(),"focus loss retires a pending obstacle route and its completion");
 }
 {
    fixture::game=game::Id::FF6;
    fixture::map_id=397;
    fixture::controller.mode=0;
    fixture::controller.enabled=fixture::ready=fixture::focus=fixture::edge_open=true;
    const a::Cell duct{0,9,27}, west{0,8,27};
    const field::baked_nav::MapGoal chest{397,{1,5,31},true,{},0,30};
    field::PathInfo displaced=p;
    displaced.walk_phases.front().cells={duct,west,{2,9,27},{0,10,27}};
    fixture::cell=duct;
    a::start(displaced,&chest,field::TargetKind::Interact);
    const auto try_bad_stair=[&] {
        expect(a::d_InputAxis(nullptr,nullptr).x==-1,"the mismodeled route first walks west under the stair");
        fixture::cell=west;
        expect(a::d_InputAxis(nullptr,nullptr).x==1,"it then tries to climb by walking back east");
        fixture::cell=duct; // native settle is Lower, although the route predicted Upper
        const auto held=a::d_InputAxis(nullptr,nullptr);
        expect(!held.x&&!held.y,"native layer mismatch releases the movement axis");
    };
    const auto discarded=fixture::discarded_routes;
    const auto requests=fixture::requests;
    try_bad_stair();
    a::input_updated();
    expect(fixture::discarded_routes==discarded+1&&fixture::requests==requests+1&&
           fixture::last_requested.entity_id==30&&a::active(),
           "the factory mismatch requests one fresh route to the original chest");
    fixture::route_results.back()(displaced);
    try_bad_stair();
    a::input_updated();
    expect(!a::active()&&fixture::requests==requests+1&&fixture::spoken.back()==L"Autowalk blocked",
           "the repeated factory displacement halts the loop and speaks once");
    fixture::map_id=1;
 }
 {
    fixture::game=game::Id::FF5;fixture::map_id=525;fixture::controller.mode=0;
    fixture::controller.enabled=fixture::ready=fixture::focus=fixture::edge_open=true;
    const field::baked_nav::MapGoal greeting{525,{1,53,14},false,{},0,10};
    field::PathInfo original=p;
    original.walk_phases.front().cells={{1,19,24},{1,20,24},{1,21,24},{1,21,23}};
    fixture::cell={1,19,24};fixture::position={19*16.f,-24*16.f,0};
    a::start(original,&greeting,field::TargetKind::Infer);
    expect(a::d_InputAxis(nullptr,nullptr).x==1,"the original desert route starts toward its earliest turn");
    // The recorded native cell can be beyond the turn. The next input must
    // neither double back on the discarded line nor abandon the selected scene.
    fixture::cell={1,24,24};fixture::position={24*16.f+3.f,-24*16.f-4.f,0};
    const int recoveries=fixture::requests;
    const auto speeches=fixture::spoken.size();
    auto held=a::d_InputAxis(nullptr,nullptr);
    expect(!held.x&&!held.y && a::active() && fixture::requests==recoveries,
           "an off-route cell retains its goal and pauses the original axis");
    fixture::player.moving=true;a::input_updated();
    expect(fixture::requests==recoveries,"recovery waits until native movement has settled");
    fixture::player.moving=false;a::input_updated();a::input_updated();
    expect(fixture::requests==recoveries+1 && fixture::last_requested.entity_id==10 &&
        fixture::last_requested.cell==greeting.cell && fixture::spoken.size()==speeches,
        "one owner request retains the first Rift event without a stop announcement");
    field::PathInfo adjusted=p;adjusted.walk_phases.front().cells={{1,24,24},{1,25,24},{1,26,24},{1,26,23}};
    fixture::route_results.back()(adjusted);
    const auto centered=a::d_InputAxis(nullptr,nullptr);
    expect(centered.x==13.f/16 && centered.y==.25f && a::active(),
           "the resumed native key input addresses the next tile center from the displaced pose");
    a::cancel();

    original.next_map_id=526;
    fixture::cell={1,19,24};a::start(original,&greeting,field::TargetKind::Infer);
    events::fire(events::Kind::MapChanging);fixture::map_id=528;fixture::ready=false;
    events::fire(events::Kind::MapChanged);
    const auto arrival=fixture::waits.empty() ? frame::Step{} : fixture::waits.back();
    expect(arrival && arrival() && fixture::requests==recoveries+1,"an alternate map arrival waits for its native controller");
    fixture::ready=true;
    expect(arrival && arrival() && arrival() && fixture::requests==recoveries+2 && fixture::last_requested.entity_id==10,
           "the native alternate map arrival replans for the original event");
    fixture::route_results.back()(original);
    expect(!arrival() && a::travelling(),"the alternate arrival retires its wait after accepting the route");
    a::cancel();

    // The latest log shows a review press during the north approach and
    // another after restarting at the turn. Drive both through input_updated.
    fixture::map_id=525;
    field::PathInfo north_turn=adjusted;
    north_turn.walk_phases.front().cells={{1,28,19},{1,28,18},{1,28,17},{1,28,16},{1,28,15},
                                          {1,28,14},{1,28,13},{1,29,13},{1,30,13}};
    const auto at = [](a::Cell cell) { fixture::cell=cell;fixture::position={16.f*cell.x,-16.f*cell.y,0};fixture::step(); };
    at({1,28,19});a::start(north_turn,&greeting,field::TargetKind::Infer);
    expect(a::d_InputAxis(nullptr,nullptr).y==1.f,"the logged start offers its first north move");
    at({1,28,18});fixture::review_key=true;a::input_updated();
    expect(a::active() && a::d_InputAxis(nullptr,nullptr).y==1.f,"Previous Entity leaves the north leg driving");
    fixture::review_key=false;at({1,28,16});
    fixture::review_stick=1.f;a::input_updated();
    expect(a::active() && a::d_InputAxis(nullptr,nullptr).y==1.f,"controller review also preserves the rejoined leg");
    fixture::review_stick=0.f;at({1,28,13});
    fixture::review_key=true;a::input_updated();
    expect(a::active() && a::d_InputAxis(nullptr,nullptr).x==1.f,"review at the next corner still lets the walker turn east");
    fixture::manual=true;a::input_updated();
    expect(!a::active(),"a real movement key still takes priority over a simultaneous review");
    fixture::manual=fixture::review_key=false;fixture::map_id=1;fixture::position={};
 }
 {
    fixture::game=game::Id::FF5;fixture::map_id=525;fixture::controller.mode=0;
    fixture::controller.enabled=fixture::ready=fixture::focus=fixture::edge_open=true;
    fixture::rift_grid.width=64;fixture::rift_grid.height=34;fixture::rift_grid.currents[1].resize(64*34);
    fixture::rift_grid.currents[1][15*64+27]=1;
    const field::baked_nav::MapGoal greeting{525,{1,53,14},false,{},0,10};
    field::PathInfo before=p;before.map_width=64;before.map_height=34;
    before.walk_phases.front().cells={{1,28,16},{1,27,16},{1,27,15},{1,27,14}};
    const auto at = [](a::Cell cell) { fixture::cell=cell;fixture::position={16.f*cell.x,-16.f*cell.y,0};fixture::step(); };
    const auto offer_sand=[&] {
        at({1,28,16});a::start(before,&greeting,field::TargetKind::Infer);
        expect(a::d_InputAxis(nullptr,nullptr).x==-1.f,"the Rift starts west to bypass the southbound sand");
        at({1,27,16});
        expect(a::d_InputAxis(nullptr,nullptr).y==1.f && a::active(),"Autowalk offers the northbound sand entry once");
    };
    offer_sand();
    const int requests=fixture::requests, reads=fixture::pose_reads;
    fixture::ready=false;fixture::controller.enabled=false;
    at({1,27,15});a::input_updated();const auto during=a::d_InputAxis(nullptr,nullptr);
    expect(a::active()&&!during.x&&!during.y&&fixture::requests==requests&&fixture::pose_reads==reads,
           "native Gimmick ownership suspends synthetic input and position reads");
    at({1,32,11});fixture::ready=true;fixture::controller.enabled=true;fixture::player.moving=true;
    a::input_updated();expect(fixture::requests==requests,"the route waits for the native landing to settle");
    fixture::player.moving=false;a::input_updated();a::input_updated();
    expect(a::active() && fixture::requests==requests+1 && fixture::last_requested.entity_id==10,
           "a multi-turn slide rejoins with one fresh route to the original event");
    field::PathInfo after=before;after.walk_phases.front().cells={{1,32,11},{1,32,10}};
    if (fixture::requests==requests+1) fixture::route_results.back()(after);
    expect(a::d_InputAxis(nullptr,nullptr).y==1.f,"the resting tile resumes the next walking leg");
    a::cancel();

    offer_sand();
    events::fire(events::Kind::BattleEntering);events::fire(events::Kind::BattleStart);
    expect(a::active() && !a::d_InputAxis(nullptr,nullptr).y,"a sand encounter preserves the goal and releases input");
    at({1,28,16});events::fire(events::Kind::BattleEnd);a::input_updated();a::input_updated();
    expect(fixture::requests==requests+2 && fixture::last_requested.entity_id==10,"after battle, route from the actual returning tile");
    if (fixture::requests==requests+2) fixture::route_results.back()(before);
    expect(a::d_InputAxis(nullptr,nullptr).x==-1.f,"returning to the stall resumes the safe westbound step");
    a::cancel();fixture::rift_grid={};fixture::map_id=1;fixture::position={};
 }
 // Actual input producer must retain fractional values, wait for native
 // displacement and honor the same collision/focus ownership on this room.
 fixture::game=game::Id::FF1;fixture::map_id=91;fixture::controller.mode=0;fixture::controller.airship=false;
 fixture::vehicle={true,1,1,L""};fixture::ready=fixture::focus=fixture::edge_open=true;fixture::player.moving=false;
 field::PathInfo precision;precision.success=true;precision.map_width=precision.map_height=64;
 a::Phase gap;gap.cells={{0,18,18},{0,20,17}};gap.precision={{0,36,36},{0,37,36},{0,37,35},{0,38,35},{0,39,35},{0,40,35},{0,40,34}};
 a::Phase finish;finish.cells={{0,20,17},{0,20,16},{0,19,16}};precision.walk_phases={gap,finish};
 fixture::cell={0,18,18};fixture::position={288,-288,0};a::start(precision);
 auto fine_axis=a::d_InputAxis(nullptr,nullptr);
 expect(fine_axis.x==.5f&&fine_axis.y==0&&a::active(),"native producer takes the first cardinal half step east");
 const int query_count=fixture::precision_queries;fixture::player.moving=true;
 expect(a::d_InputAxis(nullptr,nullptr).x==0&&fixture::precision_queries==query_count,"moving precision input neither advances nor repeats collision queries");
 fixture::player.moving=false;
 for(size_t i=1;i+1<gap.precision.size();++i){const auto from=gap.precision[i],to=gap.precision[i+1];fixture::cell={from.layer,(from.x2+1)/2,(from.y2+1)/2};fixture::position={from.x2*8.f,-from.y2*8.f,0};fixture::step();fine_axis=a::d_InputAxis(nullptr,nullptr);
  expect(fine_axis.x==(to.x2-from.x2)*.5f&&fine_axis.y==(from.y2-to.y2)*.5f&&!(fine_axis.x&&fine_axis.y),"each actual native half-step input follows the ordered cardinal corner");}
 fixture::cell={0,20,17};fixture::position={320,-272,0};fixture::step();fine_axis=a::d_InputAxis(nullptr,nullptr);
 expect(fine_axis.x==0&&fine_axis.y==1,"precision completion resumes the ordinary pickup approach");a::cancel();
 fixture::cell={0,18,18};fixture::position={288,-288,0};a::start(precision);fixture::edge_open=false;
 fine_axis=a::d_InputAxis(nullptr,nullptr);expect(!fine_axis.x&&!fine_axis.y,"a native precision collision veto releases movement");a::cancel();
 fixture::edge_open=true;fixture::map_id=1;fixture::position={};
 {
    fixture::game = game::Id::FF5;
    fixture::cell = {1,77,89};
    const field::baked_nav::MapGoal moore{12,{1,23,114},false,{},0,29};
    for (const int map : {12,18,19,29}) {
        fixture::map_id = map;
        const auto pair = field::ff5_submarine_pair(map);
        const bool diving = map == pair.surface;
        fixture::vehicle = {true,diving ? pair.sailing : pair.submerged,6,L""};
        a::Phase action;
        action.cells = {fixture::cell};
        action.manual_after = true;
        action.action_after = diving ? L"dive here" : L"surface here";
        field::PathInfo path;
        path.success = path.wraps = true;
        path.next_map_id = diving ? pair.seabed : pair.surface;
        path.walk_phases = {action};
        a::start(path,&moore,field::TargetKind::Transition);
        const int cleared = fixture::cleaned;
        const auto stopped = a::d_InputAxis(nullptr,nullptr);
        expect(!stopped.x && !stopped.y && !a::active() && !a::virtual_input_active() &&
               fixture::cleaned == cleared && fixture::spoken.back() == L"Autowalk stopped, " + action.action_after,
               "the native depth-change prompt stops movement and preserves the selected route");
        a::start(path,&moore,field::TargetKind::Transition);
        expect(a::stop_requested() && fixture::cleaned == cleared + 1,
               "explicit cancellation still clears the submarine route");
    }
    fixture::map_id = 377;
    fixture::cell = {1,33,32};
    fixture::vehicle = {true,1,1,L""};
    fixture::auto_interact = false;
    const field::baked_nav::MapGoal chest{381,{1,44,30},true,{},0,19};
    a::Phase tree;
    tree.cells = {fixture::cell};
    tree.manual_after = true;
    tree.arrival_direction = 0;
    tree.action_after = L"Interact: Tree";
    tree.native_interaction_prompt = true;
    tree.field_action_script = L"sc_e_0260";
    tree.arrival_interaction = field::route_progress::InteractionTarget{{1,33,31},60,5,true};
    field::PathInfo forest;
    forest.success = true;
    forest.walk_phases = {tree};
    a::start(forest,&chest,field::TargetKind::Interact);
    const int cleared = fixture::cleaned;
    a::d_InputAxis(nullptr,nullptr);
    expect(a::active() && fixture::cleaned == cleared && a::g_field_action_wait && a::g_field_action_wait->manual,
        "the manual tree interaction keeps the chest route armed for the native script");
    a::cancel();
    fixture::map_id = 1;
 }
 {
    fixture::game = game::Id::FF4;
    fixture::cell = {1,79,41};
    fixture::vehicle = {true,7,10,L""};
    const field::baked_nav::MapGoal exit{1,{1,79,40}};
    a::Phase dismount;
    dismount.cells = {{1,79,41},{1,79,40}};
    dismount.action_cell = fixture::cell;
    dismount.vehicle_before = a::VehicleAction::ConfirmLand;
    dismount.transportation_id = 7;
    dismount.action_before = L"dismount";
    field::PathInfo path;
    path.success = path.wraps = true;
    path.step_count = 1;
    path.walk_phases = {dismount};
    a::start(path,&exit,field::TargetKind::Transition);
    const auto stopped = a::d_InputAxis(nullptr,nullptr);
    expect(!stopped.x && !stopped.y && !a::active() && !a::virtual_input_active() &&
           fixture::spoken.back() == L"Autowalk stopped, dismount",
           "the final landing by a world exit releases native movement and leaves dismount and entry to the player");
 }
 {
    fixture::map_id = 160;
    fixture::cell = {0,17,19};
    fixture::vehicle = {true,1,1,L""};
    fixture::selected_target.valid = fixture::selected_target.npc = true;
    fixture::selected_target.native_identity = true;
    fixture::selected_target.entity_id = 14;
    fixture::selected_target.identity = &fixture::field_controller;
    fixture::selected_target.position = {17,18,0};
    field::baked_nav::MapGoal bird{160,{0,19,18},true,{},0,14,L"Black Chocobo"};
    a::Phase approach;
    approach.cells = {{0,17,19},{0,18,19},{0,19,19}};
    field::PathInfo path;
    path.success = true;
    path.step_count = 2;
    path.walk_phases = {approach};
    a::start(path,&bird,field::TargetKind::Interact);
    const auto held = a::d_InputAxis(nullptr,nullptr);
    expect(!held.x && !held.y && a::active() && a::g_replan_needed,
           "a moving selected NPC holds movement and keeps autowalk active");
    const int requests_before = fixture::requests;
    a::input_updated();
    a::input_updated();
    expect(fixture::requests == requests_before + 1 && fixture::last_requested.entity_id == 14 &&
           fixture::last_requested.cell == a::Cell{0,17,18},
           "the existing route worker receives one fresh request for the same NPC");
    approach.cells = {fixture::cell};
    approach.arrival_direction = 0;
    path.step_count = 0;
    path.walk_phases = {approach};
    fixture::route_results.back()(path);
    const auto arrived = a::d_InputAxis(nullptr,nullptr);
    expect(!arrived.x && !arrived.y && !a::active() && fixture::facing == 0 &&
           fixture::spoken.back() == L"Arrived",
           "fresh interaction range ends the walk and faces the NPC without walking onto its tile");
    fixture::selected_target = {};
 }
 std::printf("All-six live obstruction detour/wait/rate/cancellation/timeout checks complete\n");
 {
    fixture::map_id=91;fixture::cell={1,2,1};fixture::controller.mode=0;
    fixture::ready=fixture::focus=fixture::edge_open=true;fixture::player.moving=false;
    field::PathInfo path;
    path.success=true;path.step_count=1;path.walk_phases.resize(1);
    path.walk_phases.front().cells={{1,2,1},{1,3,1}};
    const field::baked_nav::MapGoal target{91,{1,3,1}};
    for(bool is_static:{true,false}) {
        fixture::static_puzzle_walk=is_static;fixture::module_puzzle_walk=!is_static;
        fixture::cell={1,2,1};fixture::step();
        expect(a::start_guide_leg(path,target,field::TargetKind::Spot),"proven guide leg starts the native walker");
        const auto axis=a::d_InputAxis(nullptr,nullptr);
        expect(axis.x==1&&axis.y==0,"puzzle walker consumes its actual cardinal leg");
        auto arrivals=is_static?&fixture::static_puzzle_arrivals:&fixture::module_puzzle_arrivals;
        const int previous=*arrivals;const auto waits_before=fixture::waits.size();
        fixture::cell=target.cell;fixture::step();a::d_InputAxis(nullptr,nullptr);
        expect(!a::active()&&*arrivals==previous&&fixture::waits.size()==waits_before+1,
            "arrival queues one notification off the movement hook");
        auto completed=fixture::waits.back();completed();
        expect(*arrivals==previous+1,"only the owning guide receives the native arrival");
        a::cancel();completed();
        expect(*arrivals==previous+1,"old deferred notification cannot advance a superseded guide");
    }
    fixture::static_puzzle_walk=fixture::module_puzzle_walk=false;
 }
 check_arrival_interaction(expect);
 check_interaction_after_last_step(expect);
 check_prerequisite_interaction(expect);
 {
    const auto previous_game=fixture::game;
    fixture::game=game::Id::FF6;fixture::map_id=3;fixture::auto_interact=false;
    fixture::ready=fixture::focus=fixture::edge_open=true;fixture::player.moving=false;
    fixture::controller.enabled=true;fixture::cell={1,15,58};fixture::step();
    const field::baked_nav::MapGoal mine{320,{1,14,23}};
    field::PathInfo path;
    path.success=true;path.step_count=1;path.walk_phases.resize(1);
    auto& phase=path.walk_phases.front();
    phase.cells={{1,15,58},{1,15,57}};phase.manual_after=true;phase.arrival_direction=0;
    phase.arrival_interaction=field::route_progress::InteractionTarget{{1,15,56},132,5,true};
    phase.native_interaction_prompt=true;
    a::start(path,&mine,field::TargetKind::Spot);
    const auto before=fixture::cleaned;
    const auto before_speech=fixture::spoken.size();
    fixture::cell=phase.cells.back();fixture::step();a::d_InputAxis(nullptr,nullptr);
    expect(a::active()&&fixture::cleaned==before&&
        fixture::spoken.size()==before_speech,
        "the manual Narshe rock keeps the mine destination active while the native marker owns speech");
    a::cancel();
    fixture::game=previous_game;
 }
 check_library_shelf_continuation(expect);
 check_esper_cave_contact(expect);
 {
    const auto previous_game=fixture::game;
    fixture::game=game::Id::FF6;fixture::map_id=396;fixture::cell={2,10,52};
    fixture::ready=fixture::focus=fixture::edge_open=true;fixture::player.moving=false;
    fixture::controller.enabled=true;fixture::step();
    const field::baked_nav::MapGoal chest{396,{1,7,44}};
    field::PathInfo path;
    path.success=true;path.step_count=1;path.next_map_id=396;path.walk_phases.resize(1);
    auto& phase=path.walk_phases.front();
    phase.cells={{2,10,52},{2,10,53}};phase.manual_after=true;phase.arrival_direction=-1;
    phase.arrival_interaction=field::route_progress::InteractionTarget{{2,10,53},39,5,true};
    phase.action_after=L"Interact: Escalator Down";
    phase.native_interaction_prompt=true;
    a::start(path,&chest,field::TargetKind::Interact);
    const auto escalator_cleared=fixture::cleaned;
    const auto escalator_speech=fixture::spoken.size();
    fixture::cell=phase.cells.back();fixture::step();a::d_InputAxis(nullptr,nullptr);
    expect(a::active()&&fixture::cleaned==escalator_cleared&&fixture::spoken.size()==escalator_speech,
        "the escalator keeps the chest route active and leaves the interaction prompt to the game");
    const field::baked_nav::MapGoal research{401,{1,10,19}};
    phase.cells={{1,4,23},{1,4,22}};
    path.step_count=1;
    phase.arrival_interaction.reset(); // the live crane was away from the boarding tile
    phase.arrival_direction=1;
    phase.action_after=L"Face East. Wait for the crane to reach your side, then press Confirm.";
    phase.native_interaction_prompt=false;
    fixture::cell=phase.cells.front();fixture::step();
    a::start(path,&research,field::TargetKind::Interact);
    const auto cleaned=fixture::cleaned;
    fixture::cell=phase.cells.back();fixture::step();a::d_InputAxis(nullptr,nullptr);
    expect(!a::active()&&fixture::cleaned==cleaned&&fixture::facing==1&&
        fixture::spoken.back().find(phase.action_after)!=std::wstring::npos,
        "the crane wait stops at the boarding stance and retains the selected chest");
    fixture::game=previous_game;
 }
 check_ff5_chest_confirm(expect);
 check_ff5_ruins_chain_confirm(expect);
 check_door_continuation(expect);
 check_route_refresh(expect);
 {
    fixture::map_id=91;fixture::cell={1,2,1};fixture::controller.mode=0;
    fixture::ready=fixture::focus=fixture::edge_open=true;fixture::player.moving=false;
    fixture::vehicle={};fixture::auto_walk=true;fixture::step();
    field::PathInfo chosen;
    chosen.success=true;chosen.step_count=1;chosen.guidance_index=1;
    chosen.walk_phases.resize(1);chosen.walk_phases.front().cells={{1,2,1},{1,3,1}};
    const std::vector<field::baked_nav::GuideTarget> candidates{
        {{91,{1,1,1}},field::TargetKind::Spot,L"First action"},
        {{91,{1,3,1}},field::TargetKind::Spot,L"Selected action"}};
    a::request_storyline(candidates);
    auto result=fixture::route_results.back();
    result(chosen);
    const auto axis=a::d_InputAxis(nullptr,nullptr);
    expect(a::active()&&axis.x==1&&axis.y==0,"Storyline Autowalk uses the planner's reachable second candidate");
    fixture::cell={1,3,1};fixture::step();a::d_InputAxis(nullptr,nullptr);
    expect(!a::active()&&fixture::spoken.back()==L"Selected action","arrival speaks the selected native action");
    a::request_storyline(candidates);auto obsolete=fixture::route_results.back();a::cancel();obsolete(chosen);
    expect(!a::active(),"a cancelled Storyline candidate cannot start movement when its result arrives");
 }
 {
    fixture::game=game::Id::FF6;
    fixture::map_id=1;fixture::cell={1,120,188};fixture::controller.mode=0;
    fixture::ready=fixture::focus=fixture::edge_open=true;fixture::player.moving=false;
    fixture::vehicle={};fixture::auto_walk=true;fixture::step();
    fixture::waits.clear();
    static int handoffs=0;
    a::request_storyline({{{143,{1,32,61}},field::TargetKind::Spot,{}}},+[]{
        ++handoffs;
        a::cancel();
        return true;
    });
    field::PathInfo entrance;
    entrance.success=true;entrance.guidance_index=0;entrance.step_count=1;entrance.next_map_id=143;
    entrance.walk_phases.resize(1);entrance.walk_phases.front().cells={{1,120,188},{1,120,187}};
    fixture::route_results.back()(entrance);
    events::fire(events::Kind::MapChanging);
    fixture::map_id=143;fixture::cell={1,32,61};fixture::ready=false;
    events::fire(events::Kind::MapChanged);
    const auto pump=[] {
        auto waits=std::move(fixture::waits);fixture::waits.clear();
        for(auto& step:waits)if(step())fixture::waits.push_back(std::move(step));
    };
    const auto requests=fixture::requests;
    pump();
    expect(handoffs==0 && fixture::requests==requests,"the incoming Storyline walk does no planning while Vector loads");
    fixture::ready=true;fixture::step();pump();pump();
    expect(handoffs==1 && fixture::requests==requests && !a::active(),
           "the ready Vector handoff runs once before a second route can claim movement");

    fixture::map_id=1;fixture::cell={1,120,188};fixture::step();
    field::baked_nav::MapGoal banquet{165,{1,8,18}};
    banquet.entity_id = 27;
    banquet.storyline = true;
    fixture::walk_trace.clear();
    a::request_storyline({{banquet,field::TargetKind::Interact,{}}});
    entrance.next_map_id=149;
    fixture::route_results.back()(entrance);
    a::diagnostics::departing(1, &entrance.walk_phases.front().cells.back());
    events::fire(events::Kind::MapChanging);
    fixture::map_id=149;fixture::cell={1,32,61};fixture::player.moving=true;
    a::diagnostics::landed(149);
    events::fire(events::Kind::MapChanged);
    const auto before_vector=fixture::requests;
    pump();
    expect(a::active() && fixture::requests==before_vector && !a::d_InputAxis(nullptr,nullptr).y,
           "the banquet walk holds native input until Vector's arrival movement settles");
    fixture::player.moving=false;
    pump();pump();
    expect(fixture::requests==before_vector+1 && fixture::last_requested.map_id==165,
           "the settled arrival requests one route to the same palace objective");

    field::PathInfo onward;
    onward.success=true;onward.step_count=1;onward.next_map_id=165;
    onward.walk_phases.resize(1);onward.walk_phases.front().cells={{1,32,61},{1,32,60}};
    fixture::controller.enabled=false;
    fixture::route_results.back()(onward);
    pump();
    expect(a::active() && fixture::requests==before_vector+1 && !a::d_InputAxis(nullptr,nullptr).y,
           "a result arriving during controller replacement cannot take over the landing");
    fixture::controller.enabled=true;
    pump();pump();
    expect(fixture::requests==before_vector+2 && fixture::last_requested.map_id==165,
           "Vector's new ready controller resumes the same objective without a new input");
    fixture::route_request_pending=false;
    pump();pump();
    expect(fixture::requests==before_vector+3,
           "the arrival remains owned when the planner drops a stale result without publishing");
    fixture::route_results.back()(onward);
    pump();
    expect(a::travelling() && a::d_InputAxis(nullptr,nullptr).y==1 && fixture::requests==before_vector+3,
           "the ready Vector walk heads north once the continuation route is accepted");
    ffpr::audio::on_touch_pad_prefix(&fixture::controller, {0,1});
    const auto trace_size = fixture::walk_trace.size();
    for (int i = 0; i < 120; ++i) {
        const auto movement = a::d_InputAxis(nullptr, nullptr);
        ffpr::audio::on_touch_pad_prefix(&fixture::controller, movement);
    }
    expect(fixture::walk_trace.size() == trace_size,
           "repeated native axis polling adds no repeated Storyline trace records");
    // Inject a differing native transfer to prove the trace distinguishes the
    // exit the engine reported from the endpoint the walker had accepted.
    const field::baked_route::Cell south_exit{1,32,63};
    a::diagnostics::departing(149, &south_exit);
    events::fire(events::Kind::MapChanging);
    a::diagnostics::landed(1);
    const auto has_trace = [](std::string_view part) {
        return std::any_of(fixture::walk_trace.begin(), fixture::walk_trace.end(),
            [part](const auto& line) { return line.find(part) != std::string::npos; });
    };
    expect(has_trace("goal-map=165 entity=27") &&
           has_trace("leg=2 accepted map=149 next=165 steps=1 from=(32,61,L1) end=(32,60,L1)"),
           "the trace records the accepted banquet goal and Vector leg separately from planner publication");
    expect(has_trace("landing-plan-rejected") && has_trace("leg=2 first-offer") &&
           has_trace("leg=2 first-input") && has_trace("axis=(0.000,1.000)"),
           "the trace distinguishes a rejected handoff, offered movement and native callback");
    expect(has_trace("leg=2 departure map=149 next=165 following=1 at=(32,63,L1)") &&
           has_trace("leg=2 landing map=1 expected=165 following=1"),
           "the trace records a native exit and landing that differ from an accepted route");
    if (!fixture::walk_trace.empty()) {
        const auto& first = fixture::walk_trace.front();
        const auto request = first.substr(0, first.find(' ', first.find("request=")));
        expect(std::all_of(fixture::walk_trace.begin(), fixture::walk_trace.end(),
                           [&request](const auto& line) { return line.starts_with(request + ' '); }),
               "the continuation retains one trace identity through the differing transfer");
    }
    a::cancel();
    expect(has_trace("stop-source=autowalk_native_check.cpp:"),
           "the Storyline trace identifies the exact cancellation caller");
 }
 {
    fixture::game = game::Id::FF6;
    fixture::map_id = 192;
    fixture::cell = {1,21,8};
    fixture::pose_ready = true;
    fixture::auto_interact = false;
    fixture::player = {};
    fixture::controller = {};
    fixture::controller.player = &fixture::player;
    fixture::player.heading = {1,0};
    fixture::map.observer = &fixture::interaction_observer;
    fixture::interaction_observer.player = &fixture::player;
    fixture::interaction_observer.observing = true;
    fixture::interaction_observer.candidate = &fixture::interactible;
    fixture::interactible = {17,6,0,true,true,false,{22,8,0}};
    expect(field::install_field_autowalk_confirm(), "FFVI installs the native target and event receipt hooks");
    fixture::same_cell_interaction = &fixture::wrong_interactible;
    fixture::forward_interaction = &fixture::interactible;
    const int before = fixture::interaction_calls;
    const int events_before = fixture::fishing_events_queued;
    expect(!field::observed_guide_npc(&fixture::interaction_observer,16) &&
           !field::confirm_guide_npc(&fixture::interaction_observer,16),
           "the guide cannot Confirm the ordinary fish even when the native observer selects it");
    fixture::interactible.id = 16;
    expect(field::observed_guide_npc(&fixture::interaction_observer,16), "native observer notices the fastest fish");
    fixture::interactible.position.x = 23;
    expect(!field::confirm_guide_npc(&fixture::interaction_observer,16),
           "an observed fish that swims away before Confirm is out of reach");
    fixture::interactible.position.x = 22;
    fixture::interactible.actionable = false;
    expect(!field::confirm_guide_npc(&fixture::interaction_observer,16), "native CanAction still controls the catch");
    fixture::interactible.actionable = true;
    expect(!field::confirm_guide_npc(&fixture::wrong_observer,16), "a stale observer cannot Confirm");
    fixture::player.moving_to_destination = true;
    const int confirm_before = fixture::confirm_keys;
    expect(!field::confirm_guide_npc(&fixture::interaction_observer,16) && fixture::confirm_keys == confirm_before,
           "FFVI waits for the native tile move to settle before trying Confirm");
    fixture::player.moving_to_destination = false;
    fixture::forward_interaction = &fixture::wrong_interactible;
    expect(!field::confirm_guide_npc(&fixture::interaction_observer,16) && fixture::fishing_events_queued == events_before,
           "the field Confirm cannot queue the wrong actor when the observed fish moves out of native range");
    fixture::forward_interaction = &fixture::interactible;

    fixture::controller = {};
    fixture::controller.player = &fixture::player;
    fixture::map.entities = &fixture::fishing_entity_count;
    fixture::ready = fixture::focus = fixture::auto_walk = fixture::edge_open = true;
    fixture::transition_blocked = fixture::manual = fixture::menu = false;
    fixture::cell = {1,20,8};
    fixture::interactible.position = {22,8,0};
    auto locate = +[](void* map, field::baked_route::Cell& cell) {return field::guide_npc_cell(map,16,cell);};
    expect(a::set_guide_interaction_observer(+[](void*) {},16,locate),"the fish guide owns the live contact");
    field::baked_nav::MapGoal fish;
    fish.map_id=192;fish.entity_id=16;fish.cell={1,22,8};
    field::PathInfo approach;
    approach.success=true;approach.step_count=1;
    auto& initial=approach.walk_phases.emplace_back();
    initial.cells={{1,20,8},{1,21,8}};
    initial.arrival_interaction=field::route_progress::InteractionTarget{{1,22,8},16,6};
    auto transfer=approach;
    transfer.next_map_id=192;
    transfer.walk_phases.front().arrival_interaction.reset();
    fixture::map_id=190;
    a::start(transfer,&fish,field::TargetKind::Interact,{},false);
    events::fire(events::Kind::MapChanging);
    fixture::map_id=192;fixture::ready=false;
    fixture::fishing_landing=true;
    const int before_landing_requests=fixture::requests;
    events::fire(events::Kind::MapChanged);
    const auto landed=fixture::waits.back();
    expect(landed()&&fixture::fishing_landings==0,"the fishing landing waits for settled native control");
    fixture::ready=true;
    expect(!landed()&&fixture::fishing_landings==1&&fixture::requests==before_landing_requests,
           "the beach hands the walk to the fishing guide before a generic final leg can start");
    fixture::fishing_landing=false;
    expect(a::start_moving_guide_leg(approach,fish),"the fishing guide starts a native walk to the fastest fish");
    fixture::step();
    const int reads=fixture::fishing_entity_reads;
    expect(a::d_InputAxis(nullptr,nullptr).x==1,"the first planned step moves toward the fish");
    a::d_InputAxis(nullptr,nullptr);
    expect(fixture::fishing_entity_reads==reads+1,"repeated input reads share one bounded fish observation per frame");
    fixture::fishing_entity_count=65;fixture::step();
    expect(a::d_InputAxis(nullptr,nullptr).x==1&&fixture::fishing_entity_reads==reads+1&&!a::g_replan_needed,
           "a bounded live lookup that cannot sample the fish still permits the planner's native-checked edge");
    fixture::fishing_entity_count=4;
    fixture::cell={1,21,8};
    fixture::interactible.position={24,8,0};
    fixture::step();
    const int requests=fixture::requests;
    a::d_InputAxis(nullptr,nullptr);
    expect(a::following_guide()&&fixture::requests==requests,
           "the old stance neither stops the guide nor submits route work inside the input hook");
    a::input_updated();a::input_updated();
    expect(fixture::requests==requests+1&&fixture::last_requested.entity_id==16,
           "one owner request follows the same fastest fish when it swims away");
    fixture::route_results.back()({});
    fixture::seconds+=.04;a::input_updated();
    expect(fixture::requests==requests+1,"failed moving-contact snapshots cannot queue a burst of retries");
    fixture::seconds+=.09;a::input_updated();
    expect(fixture::requests==requests+2&&a::following_guide(),"a short retry continues the chase after a transient no-path result");
    auto abandoned=fixture::route_results.back();
    expect(a::refresh_guide_contact(),"Shift+G can interrupt a stalled contact request");
    a::input_updated();
    expect(fixture::requests==requests+3&&a::g_planning,"the refresh submits one new request from the current stance");
    abandoned(approach);
    expect(a::g_planning,"the old request cannot publish into the refreshed chase");
    auto next=approach;
    next.step_count=2;
    next.walk_phases.front().cells={{1,21,8},{1,22,8},{1,23,8}};
    next.walk_phases.front().arrival_interaction->cell={1,24,8};
    fixture::route_results.back()(next);
    fixture::step();
    expect(a::d_InputAxis(nullptr,nullptr).x==1,"the replanned route walks past the stale interaction stance");
    fixture::cell={1,22,8};fixture::interactible.position={22,7,0};fixture::step();
    const auto at_contact=a::d_InputAxis(nullptr,nullptr);
    expect(!at_contact.x&&!at_contact.y&&fixture::player.heading.y==1&&a::following_guide(),
           "the fish entering range from a new direction causes an immediate turn without advancing another tile");
    fixture::native_accepts_confirm = false;
    expect(!field::confirm_guide_npc(&fixture::interaction_observer,16) && a::following_guide_contact(192,16) &&
           fixture::fishing_events_queued == events_before, "a native refusal does not end the active chase");
    fixture::native_accepts_confirm = true;
    expect(field::confirm_guide_npc(&fixture::interaction_observer,16) && fixture::interaction_calls == before &&
           fixture::fishing_events_queued == events_before+1 && fixture::dispatched_candidate == &fixture::interactible,
           "native Confirm queues exactly one catch with Auto-interact off, without relying on player animation");
    a::cancel();
    a::set_guide_interaction_observer(nullptr);
    fixture::map_id = 191;
    fixture::controller.mode = 1;
    fixture::interactible.id = 7;
    const int taps_before = fixture::confirm_taps;
    expect(field::confirm_guide_npc(&fixture::interaction_observer,7) && fixture::confirm_taps == taps_before+1 &&
           fixture::fishing_events_queued == events_before+2 && fixture::dispatched_candidate == &fixture::interactible,
           "FFVI's native touch route queues Cid's exact field event once through its interactive-entity overload");
 }
 std::printf("Autowalk native input, vehicle waits and route refresh: %d failures\n",failures);return failures?1:0;
}
