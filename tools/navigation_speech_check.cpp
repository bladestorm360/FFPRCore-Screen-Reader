// check-sources: field/field_refs.cpp field/storyline.cpp fieldnav/route_readout.cpp text.cpp
// Actual category/browse/route producers with manually delayed readiness; no game.
#include <cstdio>
#include <cstring>
#include <map>
#include "../src/core/field/entity_nav.cpp"
namespace fixture {
game::Id game_id=game::Id::FF6;
struct Controller { void* player = reinterpret_cast<void*>(1); } controller;
struct Output { std::vector<std::wstring> parts; bool interrupt; };
std::vector<Output> output;
std::vector<std::function<void()>> pending;
std::function<void(field::PathInfo)> route;
field::baked_nav::MapGoal requested_goal, browse_goal;
field::TargetKind requested_kind = field::TargetKind::Infer;
bool has_pending=false;
std::wstring requested_name;
std::function<void(field::baked_nav::BrowseRoute)> browse;
bool delay_browse = false;
field::baked_nav::BrowseRoute browse_path;
field::EntityPtr entity = std::make_shared<field::Entity>();
field::EntityPtr next_selection;
field::Category category = field::Category::All;
int next = 0, previous = 0, cancelled = 0;
bool selectable = true, transition = false, field_ready = true, battle = false;
unity::Vec3 player_position;
field::baked::Submap world{};
field::VehicleState vehicle;
std::vector<int> completed_story_flags;
field::map_state::Ff6ReunionState reunion_state;
std::optional<int> save_slot;
uint64_t game_session = 1;
frame::Step storyline_review;
std::map<std::string, int> selected_by_save;
std::optional<int> escort_local;
int escort_local_reads = 0;
bool soundscape=true,beacons=false,combined=false;int beacon_requests=0;
bool autowalk=false;
bool walk_active=false;
int walk_stops=0;
int puzzle_requests=0, walk_requests=0;
int exdeath_direction_requests=0;
bool ff6_guide_available=false;
bool timed_chest=false;
bool cave_route_active=false;
int timed_chest_requests=0;
int timed_exit_requests=0;
std::optional<int> escape_started, passage_open;
std::vector<std::pair<int,bool>> continent_requests;
bool (*storyline_arrival)()=nullptr;
std::string guide_request;
field::baked_route::Cell player_cell{1,0,0};
std::optional<field::baked_route::Cell> target_cell;
int scans = 0, cache_reads = 0;
int refreshes=0,scan_cancels=0,invalidations=0,view_invalidations=0,map_id=1;
actions::Fn main_menu_opening;
std::map<events::Kind,std::vector<events::Handler>> handlers;
int index = 0, total = 1;
void finish() { auto callbacks = std::move(pending); pending.clear(); for (auto& callback : callbacks) callback(); }
}
namespace game { Id current() { return fixture::game_id; } }
namespace core { Install::Install(const char* n, int (*f)(), int o, uint8_t g) : name(n), fn(f), order(o), games(g) {} }
namespace ref {
Class::Class(const char* n, const char* c, uint8_t g, const char* a) : ns(n), name(c), games(g), assembly(a) {}
Field::Field(Class& c, const char* n, const char* a) : cls(c), name(n), alt(a) {}
Method::Method(Class& c, const char* n, int a) : cls(c), name(n), argc(a) {}
il2cpp::Class* Class::get() { return nullptr; }
bool Class::is(void*) { return false; }
int32_t Field::get() { return std::strcmp(name, "fieldPlayer") == 0 ? 0 : -1; }
il2cpp::Method* Method::get() { return nullptr; }
void* Method::ptr() { return nullptr; }
std::wstring str(void*) { return {}; }
std::wstring rd_str(void*, Field&) { return {}; }
void* instance(Class&) { return nullptr; }
void* new_str(const std::wstring&) { return nullptr; }
void call_failed_note(const char*) {}
}
namespace il2cpp {
Class* object_class(void*) { return nullptr; }
Method* find_method_overload_param(Class*, const char*, int, Class*, int) { return nullptr; }
void* method_pointer(Method*) { return nullptr; }
Method* virtual_method(void*, Method*) { return nullptr; }
}
namespace unity {
bool alive(void* p) { return p != nullptr; }
void* game_object(void* p) { return p; }
void* transform(void* p) { return p; }
bool active_in_hierarchy(void* p) { return p != nullptr; }
}
namespace hooks { bool attach_raw(ref::Method&, void*, void**) { return false; } void note_fault(const char*) { std::abort(); } }
namespace log_ { void write(const char*, ...) {} }
namespace ffpr {
void say(std::wstring_view text, bool interrupt) { fixture::output.push_back({{std::wstring(text)}, interrupt}); }
void say_sequence(std::vector<std::wstring> parts, bool interrupt) { fixture::output.push_back({std::move(parts), interrupt}); }
void say(std::wstring_view text, bool interrupt, speech::Timing) { say(text, interrupt); }
void say_sequence(std::vector<std::wstring> parts, bool interrupt, speech::Timing) { say_sequence(std::move(parts), interrupt); }
}
namespace modtext {
std::wstring T(std::wstring_view value) { return std::wstring(value); }
std::wstring TF(std::wstring_view value, std::initializer_list<std::wstring> args) {
    auto result = std::wstring(value); int i = 0;
    for (const auto& arg : args) { const auto token = L"{" + std::to_wstring(i++) + L"}"; const auto at = result.find(token); if (at != result.npos) result.replace(at, token.size(), arg); }
    return result;
}
}
namespace actions {
bool defined(const char* name) { return fixture::ff6_guide_available && std::string_view(name) == "GameModule.PuzzleGuide"; }
bool run(const char* name) {
    if (std::strcmp(name,"Mod.RestartEntityBeacon")==0) ++fixture::beacon_requests;
    if (std::strcmp(name,"GameModule.PuzzleGuide")==0) ++fixture::puzzle_requests;
    if (std::strcmp(name,"GameModule.ExdeathChestDirections")==0) ++fixture::exdeath_direction_requests;
    if (fixture::ff6_guide_available && std::string_view(name).starts_with("GameModule.Storyline"))
        fixture::guide_request=name;
    return true;
}
void define(const char* name, Fn fn) {if(std::strcmp(name,"EntityScanner.MainMenuOpening")==0)fixture::main_menu_opening=std::move(fn);}
}
namespace queries {
bool is(const char* name) {
    if (std::strcmp(name, "GameStatePatches.IsInputTransitionBlocked") == 0) return fixture::transition;
    if (std::strcmp(name, "GameStatePatches.IsFieldNavigationReady") == 0) return fixture::field_ready;
    if (std::strcmp(name, "BattleStateHelper.IsInBattle") == 0) return fixture::battle;
    if (std::strcmp(name, "FF6.SealedGate.RouteActive") == 0) return fixture::cave_route_active;
    if (std::strcmp(name, "FF6.FloatingContinent.ChestRouteActive") == 0) return false;
    return true;
}
void define_text(const char*, std::function<std::wstring()>) {}
}
namespace menu_state { bool any_active() { return false; } }
namespace events { void on(Kind kind, Handler handler) {fixture::handlers[kind].push_back(std::move(handler));} void fire(Kind kind) {for(auto& handler:fixture::handlers[kind])handler();} }
namespace frame {
double now() { return GetTickCount64()/1000.0; }
void after_seconds(double, Task, const char*) {}
void cancel_label(const char*) {}
int every_frame(Step task, const char* label, int) {
    if (std::string_view(label) == "Storyline.FieldReturn") fixture::storyline_review = std::move(task);
    return 0;
}
}
namespace fixture { bool warnings = true, storyline_spoilers = false; }
namespace settings { bool get_bool(const char* key, bool def) {
    if(std::strcmp(key,"ModWarnings")==0)return fixture::warnings;
    if(std::strcmp(key,ui::prefs::kStorylineSpoilers)==0)return fixture::storyline_spoilers;
    if(std::strcmp(key,"Soundscape")==0)return fixture::soundscape;
    if(std::strcmp(key,"AudioBeacons")==0)return fixture::beacons;
    if(std::strcmp(key,"BeaconWithDirections")==0)return fixture::combined;
    if(std::strcmp(key,ui::prefs::kAutowalk)==0)return fixture::autowalk;
    return def;
}
int get_int(const char* key, int fallback) {
    const auto found = fixture::selected_by_save.find(key);
    return found == fixture::selected_by_save.end() ? fallback : found->second;
}
void set_int(const char* key, int value) { fixture::selected_by_save[key] = value; }
}
namespace ffpr::fieldnav::autowalk {
bool active() { return fixture::walk_active; }
bool stop_requested() { return false; }
void cancel(bool, std::source_location) { if (fixture::walk_active) ++fixture::walk_stops; fixture::walk_active=false; }
void request(field::baked_nav::MapGoal, field::TargetKind, std::wstring, bool, bool) { ++fixture::walk_requests; }
void request_storyline(std::vector<field::baked_nav::GuideTarget>, bool (*on_arrival)()) {
    ++fixture::walk_requests;
    fixture::storyline_arrival=on_arrival;
    fixture::walk_active=true;
}
}
namespace ffpr::fieldnav::audio_loops { void restart_beacon() { ++fixture::beacon_requests; } }
namespace ffpr::system {
bool is_field_navigation_ready() { return fixture::field_ready && !fixture::battle; }
bool input_transition_blocked() { return fixture::transition; }
std::optional<int> current_storyline_save_slot() { return fixture::save_slot; }
uint64_t main_game_generation() { return fixture::game_session; }
}
namespace field::cache {
void* get_or_refresh(ref::Class& type) { ++fixture::cache_reads; return std::strcmp(type.name, "FieldPlayerController") == 0 ? &fixture::controller : reinterpret_cast<void*>(1); }
void* refresh(ref::Class& type) { return get_or_refresh(type); }
void clear(ref::Class&) {}
}
namespace field {
int current_map_id() { return fixture::map_id; }
VehicleState current_vehicle() { return fixture::vehicle; }
std::vector<field::SavedWorldVehicle> saved_world_vehicles() { return {}; }
void* map_handle() {return reinterpret_cast<void*>(1);}
void* player() { return fixture::controller.player; }
int object_type_of(void*) { return int(baked::ObjType::TreasureBox); }
std::wstring current_map_name() { return L"Map"; }
bool Entity::is_alive() const { return true; }
bool Entity::is_opened() const { return opened; }
bool Entity::hovercraft_is_carried() const { return false; }
Category Entity::category() const { return Category::Chests; }
unity::Vec3 Entity::position() const { return pos; }
std::wstring Entity::display_name() const { return L"Chest"; }
std::wstring Entity::format_description(unity::Vec3, bool direct, const std::wstring& note) const {
    if (kind == Kind::Landmark || kind == Kind::MapExit) return name + (note.empty() ? L"" : L" (" + note + L")");
    if (remote()) return L"Chest (Deist Cavern B5)"+(note.empty()?std::wstring():L" ("+note+L")");
    return direct ? L"Chest, north" : L"Chest (" + note + L")";
}
FilterContext::FilterContext() {
    field_player = map_handle = reinterpret_cast<void*>(1);
    player_position = fixture::player_position;
}
std::wstring format_steps(float distance) { return text::num(int(distance / 16)) + L" steps"; }
std::wstring direction_name(unity::Vec3, unity::Vec3 delta) { return delta.x > 0 ? L"East" : L"West"; }
}
namespace field::baked {
const Submap vector_room{.first_map_id=143};
const Submap palace{.first_map_id=165};
const Submap* submap_by_map_id(int id) {
    if (fixture::ff6_guide_available && id==143) return &vector_room;
    if (fixture::game_id == game::Id::FF6 && id == 165) return &palace;
    return id == fixture::map_id ? &fixture::world : nullptr;
}
const Grids& grids(const Submap& map) {
    static const Grids empty;
    static const Grids vector=[] {
        Grids room;
        room.objects.push_back(Object{.type=ObjType::NPC,.layer=1,.tx=45,.ty=39,.tw=1,.th=1,.c=61});
        return room;
    }();
    static const Grids palace_entry = [] {
        Grids room;
        room.objects.push_back(Object{.type=ObjType::Event,.layer=2,.tx=8,.ty=18,.tw=1,.th=1,.c=27});
        return room;
    }();
    if (&map == &palace) return palace_entry;
    return &map==&vector_room ? vector : empty;
}
std::wstring object_identifier(const Object&) { return {}; }
std::wstring str(uint32_t) { return {}; }
}
namespace field::map_state {
std::optional<int> area_value(int, int) { return {}; }
std::optional<int> ready_scenario_flag(int flag) {
    return flag==ffpr::ff6::floating_continent::escape_started ? fixture::escape_started : std::nullopt;
}
std::optional<int> area_value_on_loaded_map(int map,int area,int index) {
    return map==fixture::map_id && area==ffpr::ff6::floating_continent::area && index==5 ?
        fixture::passage_open : std::nullopt;
}
std::optional<int> local_value(int map, int key) {
    if (map != 67 || key != 1) return {};
    ++fixture::escort_local_reads;
    return fixture::escort_local;
}
std::optional<bool> entity_hidden(int, int, const std::wstring&) { return {}; }
void read_scenario_flags(std::span<std::optional<int>> flags) {
    const auto& completed = fixture::completed_story_flags;
    std::fill(flags.begin(), flags.end(), completed.empty() ? std::nullopt : std::optional{0});
    for (const int receipt : completed) flags[receipt] = 1;
}
void read_keyword_flags(int, std::span<std::optional<bool>> flags) { std::fill(flags.begin(),flags.end(),std::nullopt); }
std::optional<bool> has_dried_meat() { return {}; }
Ff6ReunionState ff6_reunion_state(int, bool, bool) { return fixture::reunion_state; }
}
namespace field::scanner {
void remember_selection() {} void clear_selection() {}
bool remembered_chest(baked_nav::MapGoal&, std::wstring&) { return false; }
void interrupt_navigation_work() { ++fixture::scan_cancels; }
void when_filter_ready(std::function<void()> ready, bool) {
    if (fixture::category == Category::UniqueLocations) ready();
    else fixture::pending.push_back(std::move(ready));
}
void scan_entities() { ++fixture::scans; } void force_rescan() { ++fixture::scans; } void invalidate_map() {++fixture::view_invalidations;} void schedule_scan() {} void cancel_scan() {} void cancel_navigation_work() {++fixture::scan_cancels;}
void reapply_filter() {} void set_filter_to_layer(bool) {}
void refresh_state() {++fixture::refreshes;}
void next_entity() { ++fixture::next; if (fixture::next_selection) fixture::entity=fixture::next_selection; } void previous_entity() { ++fixture::previous; }
bool no_reachable_entities() { return false; } bool select_first_reachable() { return fixture::selectable; }
void set_category(Category c) { fixture::category = c; } Category category() { return fixture::category; }
EntityPtr current_entity() { return fixture::entity; } int current_index() { return fixture::index; } int count() { return fixture::total; }
double captured_at() { return frame::now(); }
}
namespace field::baked_nav {
void interrupt_requests() { ++fixture::invalidations; }
void clear_pending(bool) {fixture::has_pending=false;}
bool pending_goal(MapGoal& goal,TargetKind& kind,std::wstring& name) {if(!fixture::has_pending)return false;goal=fixture::requested_goal;kind=TargetKind::Interact;name=L"Retained chest";return true;} void continue_pending(std::function<void(PathInfo)>) {} void invalidate() {++fixture::invalidations;}
bool prepared() { return true; }
void request_storyline_guidance(std::vector<GuideTarget>, std::function<void(PathInfo)> publish, bool) { fixture::route = std::move(publish); }
void cancel_requests() { ++fixture::cancelled; }
void cancel_browse_route() { fixture::browse = {}; }
std::wstring map_name_of(int id) { return id == 186 ? L"Deist Cavern B2" : L""; }
void request_browse_route(MapGoal goal, TargetKind, std::function<void(BrowseRoute)> publish) {
    fixture::browse_goal=std::move(goal);
    if (fixture::delay_browse) fixture::browse = std::move(publish);
    else publish(fixture::browse_path);
}
bool cell_at(void*, unity::Vec3, baked_route::Cell& at) { if(fixture::target_cell)at=*fixture::target_cell;return true; }
bool player_cell(void*, void*, baked_route::Cell& at) { at = fixture::player_cell; return true; }
unity::Vec3 world_of(void*, const baked_route::Cell& at) { return {16.f*at.x,-16.f*at.y,0}; }
void request_route(MapGoal goal, TargetKind kind, std::wstring name, std::function<void(PathInfo)> publish, bool) { fixture::requested_goal=goal;fixture::requested_kind=kind;fixture::requested_name=std::move(name);fixture::route = std::move(publish); }
}
namespace ffpr::ff6::story {
bool request_floating_continent_chest(const field::baked_nav::MapGoal& goal,bool walking) {
    const int chest = floating_continent::selected_chest(goal);
    if (!chest) return false;
    fixture::continent_requests.emplace_back(chest,walking);
    return true;
}
bool request_sealed_gate_chest(const field::baked_nav::MapGoal& goal,bool walking) {
    if (!fixture::timed_chest || sealed_gate::bridge_chest(goal)!=sealed_gate::west_chest || walking) return false;
    ++fixture::timed_chest_requests;
    return true;
}
bool request_sealed_gate_exit(const field::baked_nav::MapGoal& goal,bool walking) {
    if(walking||sealed_gate::bridge_exit(goal)!=2)return false;
    ++fixture::timed_exit_requests;
    return true;
}
}
int main() {
    field::install();
    fixture::browse_path.direct = true;
    int failures = 0;
    auto expect = [&](bool ok, const char* reason) { if (!ok) { ++failures; std::printf("FAIL %s\n", reason); } };
    for (int condition = 0; condition < 3; ++condition) {
        fixture::transition = condition == 0;
        fixture::field_ready = condition != 1;
        fixture::battle = condition == 2;
        field::cycle(true); field::cycle(false); field::category_next(); field::category_previous();
        field::category_reset_to_all(); field::announce_current_entity(); field::navigate_to_entity();
        field::announce_entity_only(); field::force_entity_rescan();
        expect(fixture::scans == 0 && fixture::cache_reads == 0 && fixture::pending.empty() && fixture::output.empty(),
            "every navigation entry rejects fades/loading/battle before cache reads, scans, speech or queued work");
    }
    fixture::transition = fixture::battle = false; fixture::field_ready = true;
    fixture::entity->kind = field::Kind::TreasureChest;
    fixture::entity->entity_id = 0;
    field::cycle(true); // old category input, still waiting for readiness
    field::category_next();
    auto callbacks = std::move(fixture::pending); fixture::pending.clear();
    callbacks[1](); callbacks[0](); // new category is ready before the old browse callback
    expect(fixture::next == 0 && fixture::output.size() == 1,
        "new category retires an older delayed entity-cycle announcement");
    expect(fixture::cancelled >= 2, "new browse/category input cancels obsolete route computation without waiting");
    expect(fixture::output.back().parts == std::vector<std::wstring>{L"Category: Treasure Chests", L"Chest, north (1 of 1)"},
        "category and initially focused destination are one correctly ordered speech event");
    fixture::output.clear();
    field::cycle(true); field::cycle(true); fixture::finish();
    expect(fixture::next == 2 && fixture::output.size() == 2,
        "distinct queued browse inputs in the same category both execute");
    fixture::output.clear();
    field::category_next(); // old callback for NPCs
    for (int i = 0; i < field::kCategoryCount; ++i) field::category_next(); // return to NPCs with new event identity
    fixture::finish();
    expect(fixture::output.size() == 3 && fixture::output.front().parts.front() == L"Category: Unique Locations" &&
           fixture::output[1].parts.front() == L"Category: Storyline" &&
           fixture::output.back().parts.front() == L"Category: NPCs",
        "only immediate category readouts and the current NPC callback speak after a full cycle");
    fixture::output.clear(); fixture::selectable = false;
    field::category_next(); fixture::finish();
    expect(fixture::output.size() == 1 && fixture::output.back().parts.size() == 1,
        "empty category announces only its current category headline");
    fixture::output.clear(); fixture::selectable = true;
    field::announce_current_entity();
    expect(!fixture::route,"directions wait for current grouped-exit representative before planning");
    fixture::finish();
    expect(static_cast<bool>(fixture::route), "actual route producer waits for asynchronous plan");
    expect(fixture::requested_goal.entity_id==0&&fixture::requested_name==L"Chest (Map)","directions retain native event identity and destination floor in the continuation name");
    expect(fixture::requested_goal.moving_flight_directions,"spoken directions opt into the scoped moving airship response");
    field::category_next(); fixture::finish();
    auto before = fixture::output.size(); field::PathInfo path; path.success = true; path.description = L"1 north";
    fixture::route(path);
    expect(fixture::output.size() == before, "old asynchronous route cannot interrupt a newer category even if entity handle matches");
    fixture::route={};
    field::g_current_category = fixture::category = field::Category::MapExits;
    field::announce_current_entity();field::category_next();fixture::finish();
    expect(!fixture::route,"new category retires directions still waiting for nearest-exit readiness");
    field::g_current_category = fixture::category = field::Category::Events;
    fixture::output.clear(); fixture::route = {};
    {
        const auto original = fixture::entity;
        fixture::walk_active = fixture::has_pending = true;
        field::cycle(false);fixture::finish();
        expect(fixture::walk_active && fixture::has_pending && fixture::walk_stops == 0 && !fixture::output.empty(),
               "review wrapping to the same event speaks it and preserves active movement and route history");
        fixture::next_selection = std::make_shared<field::Entity>(*original);
        fixture::next_selection->entity_id = 10;
        field::cycle(true);fixture::finish();
        expect(!fixture::walk_active && !fixture::has_pending && fixture::walk_stops == 1,
               "selecting a different event still stops the old walk");
        fixture::next_selection.reset();fixture::entity=original;fixture::output.clear();
    }
    field::announce_current_entity(); fixture::transition = true; fixture::finish(); fixture::transition = false;
    expect(!fixture::route && fixture::output.empty(), "directions waiting for entities cannot start a route during a fade");
    field::announce_current_entity(); fixture::finish();
    fixture::transition = true; fixture::route(path); fixture::transition = false;
    expect(fixture::output.empty(), "a completed route cannot speak during a transition");
    path.warning=L"Trap required";
    field::announce_current_entity(); fixture::finish(); fixture::route(path);
    expect(fixture::output.size()==1 && fixture::output.back().parts==std::vector<std::wstring>{path.warning,path.description},
        "enabled warnings precede directions in one correctly ordered speech event");
    fixture::output.clear(); fixture::warnings=false;
    field::announce_current_entity(); fixture::finish(); fixture::route(path);
    expect(fixture::output.size()==1 && fixture::output.back().parts==std::vector<std::wstring>{path.description},
        "disabling mod warnings preserves route directions");
    fixture::output.clear();fixture::route={};
    field::navigate_to_entity();fixture::finish();
    expect(bool(fixture::route),"soundscape leaves turn-by-turn route producer available");
    fixture::route(path);expect(!fixture::output.empty(),"soundscape leaves actual directions audible");
    fixture::beacons=true;fixture::route={};fixture::output.clear();
    field::navigate_to_entity();fixture::finish();
    expect(fixture::beacon_requests==1&&!fixture::route,"soundscape leaves beacon-only navigation available");
    fixture::combined=true;field::navigate_to_entity();fixture::finish();
    expect(fixture::beacon_requests==2&&bool(fixture::route),"soundscape permits simultaneous beacon and directions");
    fixture::route(path);expect(!fixture::output.empty()&&fixture::soundscape,"combined navigation never changes soundscape preference");
    fixture::output.clear(); fixture::beacons=false; fixture::combined=false;
    {
        const auto original=fixture::entity;
        const int map=fixture::map_id;
        fixture::map_id=407;
        fixture::entity=std::make_shared<field::Entity>();
        fixture::entity->kind=field::Kind::TreasureChest;
        fixture::entity->remote_map_id=407;
        fixture::entity->cell_layer=1;
        fixture::entity->cell_x=8;fixture::entity->cell_y=10;
        fixture::entity->entity_id=7;
        fixture::timed_chest=true;fixture::route={};fixture::beacons=true;
        field::navigate_to_entity();fixture::finish();
        expect(fixture::timed_chest_requests==1&&!fixture::route,
               "Backslash dispatches the timed chest even in ordinary beacon-only mode");
        fixture::beacons=false;
        fixture::cave_route_active=true;fixture::has_pending=true;
        const int cancelled=fixture::cancelled;
        field::cycle(true);fixture::finish();
        expect(fixture::has_pending&&fixture::cancelled==cancelled,
               "reviewing the same chest preserves the timed route and its selected destination");
        fixture::cave_route_active=false;fixture::has_pending=false;
        fixture::timed_chest=false;
        field::navigate_to_entity();fixture::finish();
        expect(fixture::timed_chest_requests==1&&fixture::route&&fixture::requested_goal.entity_id==7,
               "Backslash keeps ordinary pathfinding when a timed leg is not needed");
        fixture::entity->kind=field::Kind::MapExit;
        fixture::entity->remote_map_id=0;
        fixture::entity->entity_id=2;
        fixture::target_cell=field::baked_route::Cell{1,6,1};
        fixture::route={};fixture::beacons=true;
        field::navigate_to_entity();fixture::finish();
        expect(fixture::timed_exit_requests==1&&!fixture::route,
               "Backslash routes the local B1 stair through the bridge owner even in beacon-only mode");
        fixture::target_cell.reset();fixture::beacons=false;
        fixture::entity=original;fixture::map_id=map;fixture::route={};fixture::output.clear();
    }
    fixture::browse_path.direct=false;fixture::browse_path.via_map_id=186;
    field::announce_entity_only();
    expect(fixture::output.size()==1 && fixture::output.back().parts.front()==L"Chest (Requires travelling through Deist Cavern B2 first) (1 of 1)",
        "same-floor cross-floor browse names first required floor without steps/bearing");
    {
        fixture::output.clear();fixture::browse_path={};
        field::announce_entity_only();
        expect(fixture::output.size()==1 && fixture::output.back().parts.front()==L"Chest (Not directly reachable) (1 of 1)",
            "indirect or unknown browsing evidence never publishes direct distance");
        const auto position=fixture::entity->pos;
        const auto player=fixture::player_position;
        fixture::entity->pos={32,0,0};
        fixture::player_position={};
        fixture::browse_path.same_floor_detour=true;
        field::announce_entity_only();
        expect(fixture::output.back().parts.front()==L"Chest (2 steps East in a straight line) (1 of 1)",
               "a proved same-floor detour publishes only a straight-line bearing");
        fixture::entity->pos=position;
        fixture::player_position=player;
        fixture::browse_path={};
    }
    fixture::delay_browse=true; fixture::output.clear();
    field::announce_entity_only();fixture::index=2;fixture::total=5;
    auto current_browse=fixture::browse;field::baked_nav::BrowseRoute direct;direct.direct=true;current_browse(direct);
    expect(fixture::output.back().parts.front()==L"Chest, north (3 of 5)","async browse keeps current numbering after an owner-side list refresh");
    fixture::game_id=game::Id::FF5;fixture::map_id=183;fixture::entity->kind=field::Kind::NPC;
    fixture::entity->entity_id=19;fixture::entity->pos={128,144,0};
    fixture::output.clear();field::announce_entity_only();
    fixture::entity->pos.x=144;fixture::browse(direct);
    expect(!fixture::output.empty() && fixture::output.back().parts.front()==L"Chest, north (3 of 5)",
        "the accessory shop keeps its proved counter route while the shopkeeper steps");
    fixture::output.clear();field::announce_entity_only();fixture::browse({false,0,L"Story gated"});
    expect(!fixture::output.empty() && fixture::output.back().parts.front().find(L"Story gated")!=std::wstring::npos,
        "the accessory shop still reports the unopened box gate");
    fixture::game_id=game::Id::FF6;fixture::map_id=1;fixture::entity->kind=field::Kind::TreasureChest;
    fixture::entity->entity_id=0;fixture::entity->pos={};
    fixture::index=0;fixture::total=1;fixture::output.clear();
    field::announce_entity_only();const auto old_browse=fixture::browse;
    field::category_next();fixture::finish();
    const auto before_browse=fixture::output.size();old_browse(fixture::browse_path);
    expect(fixture::output.size()==before_browse,"obsolete browse result cannot speak after category changes");
    field::announce_current_entity();expect(!fixture::browse,"directions cancel pending browse speech without waiting");
    fixture::entity->remote_map_id=187;fixture::output.clear();
    field::announce_entity_only();
    expect(bool(fixture::browse)&&fixture::output.empty()&&fixture::browse_goal.map_id==187,
        "other-floor browsing requests live-state routing for its actual destination floor");
    field::baked_nav::BrowseRoute gated;gated.reason=L"Story gated";fixture::browse(gated);
    expect(fixture::output.back().parts.front()==L"Chest (Deist Cavern B5) (Story gated) (1 of 1)",
        "other-floor browsing preserves floor and story-gate evidence without false reachability");
    fixture::output.clear();field::announce_entity_only();
    fixture::browse({false,187,{}});
    expect(fixture::output.back().parts.front()==L"Chest (Deist Cavern B5) (1 of 1)",
        "a directly connected other-floor destination says its floor once");
    fixture::entity->remote_map_id=0;
    fixture::world.world=true;fixture::world.width=256;fixture::world.height=256;
    fixture::player_position={255*16.f,0,0};fixture::entity->pos={16,0,0};
    fixture::output.clear();fixture::browse_path=gated;fixture::delay_browse=false;
    field::cycle(true);fixture::finish();
    expect(fixture::output.size()==1 &&
           fixture::output.back().parts.front()==L"Chest (Story gated. 2 steps East in a straight line) (1 of 1)",
           "highlighting a gated destination speaks its approximate bearing across the world seam");
    fixture::output.clear();field::announce_entity_only();
    expect(fixture::output.size()==1 && fixture::output.back().parts.front().find(L"2 steps East in a straight line")!=std::wstring::npos,
           "both keyboard layouts' current-entity action repeat the gate and bearing");
    fixture::output.clear();field::announce_current_entity();fixture::finish();
    field::PathInfo blocked;blocked.reason=L"Story gated";fixture::route(blocked);
    expect(fixture::output.size()==1 && fixture::output.back().parts.front()==L"Story gated. 2 steps East in a straight line",
           "an explicit gated route reports its bearing without issuing movement");
    fixture::game_id=game::Id::FF5;
    fixture::entity->kind=field::Kind::MapExit;
    fixture::entity->name=L"Exit to Istory";
    fixture::delay_browse=true;
    for (const auto& vehicle : {field::VehicleState{true,5,10,{}}, field::VehicleState{true,6,8,{}},
                               field::VehicleState{true,7,3,{}}}) {
        fixture::vehicle=vehicle;
        field::g_current_category=fixture::category=field::Category::NPCs;
        fixture::output.clear();
        field::category_next();fixture::finish();
        expect(!fixture::browse && fixture::output.size()==1 && fixture::output.back().parts.size()==2 &&
               fixture::output.back().parts.front()==L"Category: Map Exits" &&
               fixture::output.back().parts.back()==L"Exit to Istory (2 steps East in a straight line) (1 of 1)",
               "FFV flying category speaks the exit and current wrapped bearing without queuing a route");
        fixture::output.clear();
        field::cycle(true);fixture::finish();
        expect(!fixture::browse && fixture::output.size()==1 && fixture::output.back().parts.front().find(L"2 steps East")!=std::wstring::npos,
               "airborne browse items on FFV use the same bearing without waiting for landing search");
        fixture::route={};
        field::announce_current_entity();fixture::finish();
        expect(fixture::route && fixture::requested_goal.moving_flight_directions,
               "explicit airborne directions still request the owned flight and landing planner");
    }
    fixture::vehicle={true,4,7,{}}; // a grounded chocobo never gets flight bearings
    fixture::output.clear();field::announce_entity_only();
    expect(fixture::browse && fixture::output.empty(),"ground vehicle keeps verified browse route details");
    field::baked_nav::cancel_browse_route();
    fixture::vehicle={};fixture::game_id=game::Id::FF6;
    fixture::entity->kind=field::Kind::TreasureChest;
    field::g_current_category=fixture::category=field::Category::Chests;
    fixture::delay_browse=false;
    fixture::world={};fixture::player_position={};fixture::entity->pos={};
    for(const auto transition:{events::Kind::BattleEntering,events::Kind::BattleStart,events::Kind::MapChanging}) {
        fixture::route={};field::announce_current_entity();
        const auto before=fixture::output.size(),generation=field::g_category_generation;
        const int cancelled=fixture::scan_cancels,invalidated=fixture::invalidations;
        events::fire(transition);fixture::finish();
        expect(fixture::scan_cancels==cancelled+1&&fixture::invalidations==invalidated+1&&
            field::g_category_generation!=generation&&!fixture::route&&fixture::output.size()==before,
            "actual battle/map entry subscribers cancel every navigation owner and retire pending speech before loading");
    }
    fixture::output.clear();fixture::route={};fixture::finish();
    const auto selected=fixture::entity;fixture::entity.reset();fixture::has_pending=true;
    fixture::requested_goal.map_id=187;fixture::requested_goal.entity_id=101;fixture::requested_goal.cell={0,6,8};
    field::announce_current_entity();fixture::finish();
    expect(bool(fixture::route)&&fixture::requested_goal.map_id==187&&fixture::requested_name==L"Retained chest"&&fixture::output.empty(),
        "a temporarily missing remote row routes to the stable pending chest instead of No entity selected");
    fixture::route(path);
    expect(fixture::output.size()==1&&fixture::output.back().parts.back()==path.description,"pending destination directions remain audible while the list rebuilds");
    fixture::route={};fixture::output.clear();fixture::has_pending=false;
    field::announce_current_entity();fixture::finish();
    expect(!fixture::route&&fixture::output.size()==1&&fixture::output.back().parts.front()==L"No entity selected","an intentionally cleared destination never revives an old pending chest");
    fixture::entity=selected;
    const int refreshed=fixture::refreshes;events::fire(events::Kind::BattleEnd);
    expect(fixture::refreshes==refreshed+1,"same-map battle return requests one new state revalidation without waiting on work");
    const int before_rescan=fixture::invalidations;field::request_rescan();
    expect(fixture::invalidations==before_rescan+1&&fixture::refreshes==refreshed+2,
        "native script return retires old captured routes before revalidating reusable and consumed actions");
    // Exercise the actual shared keyboard/controller category producers, not a
    // parallel category table. Numeric view identities remain unchanged.
    fixture::delay_browse=false;fixture::browse_path={};fixture::browse_path.direct=true;
    struct CategoryCase { int title, map; bool unique_locations; };
    constexpr CategoryCase cases[]={{1,1,false},{2,1,false},{3,1,false},{4,1,false},
        {5,1,true},{5,12,false},{5,130,false},{6,1,true},{6,2,true},{6,3,false}};
    for(const auto& test:cases) {
        fixture::game_id=static_cast<game::Id>(test.title);
        fixture::map_id=test.map;
        std::vector<field::Category> cycle={field::Category::Chests,field::Category::NPCs,field::Category::MapExits};
        if(test.unique_locations)cycle.push_back(field::Category::UniqueLocations);
        cycle.push_back(field::Category::Events);
        cycle.push_back(field::Category::Vehicles);
        if(test.title>=4)cycle.push_back(field::Category::SavePoints);
        cycle.push_back(field::Category::Objects);
        cycle.push_back(field::Category::Storyline);
        cycle.push_back(field::Category::All);
        field::g_current_category=field::Category::All;
        for(const auto expected:cycle) {
            fixture::output.clear();field::category_next();fixture::finish();
            expect(field::g_current_category==expected&&fixture::category==expected&&fixture::output.size()==1&&
                fixture::output.back().parts.front()==L"Category: "+field::category_name(expected),
                "forward cycling announces each category allowed on the current map");
        }
        cycle.pop_back();std::reverse(cycle.begin(),cycle.end());cycle.push_back(field::Category::All);
        field::g_current_category=field::Category::All;
        for(const auto expected:cycle) {
            fixture::output.clear();field::category_previous();fixture::finish();
            expect(field::g_current_category==expected&&fixture::category==expected&&fixture::output.size()==1&&
                fixture::output.back().parts.front()==L"Category: "+field::category_name(expected),
                "reverse cycling respects each title's map-specific categories and wraparound");
        }
    }
    fixture::game_id = game::Id::FF5;
    fixture::map_id = 1;
    fixture::world.world = true;
    fixture::world.width = fixture::world.height = 256;
    fixture::player_position = {2040.f, 0.f, 0.f};
    fixture::entity = std::make_shared<field::Entity>();
    fixture::entity->kind = field::Kind::Landmark;
    fixture::entity->local_baked_map_id = 1;
    fixture::entity->name = L"Prototype Island 1";
    fixture::entity->pos = {-2040.f, 0.f, 0.f};
    fixture::delay_browse = true;
    fixture::output.clear();
    field::g_current_category = fixture::category = field::Category::MapExits;
    field::category_next();
    expect(!fixture::browse && fixture::output.size() == 1 && fixture::output.back().parts ==
        std::vector<std::wstring>{L"Category: Unique Locations", L"Prototype Island 1 (1 steps East in a straight line) (1 of 1)"},
        "selecting Unique Locations speaks the category and wrapped bearing without a browse route job");
    fixture::output.clear();
    field::cycle(true);
    expect(!fixture::browse && fixture::output.size() == 1 && fixture::output.back().parts.front().starts_with(L"Prototype Island 1"),
        "cycling a fixed landmark speaks before a later input can cancel a browse search");
    field::announce_current_entity();
    expect(static_cast<bool>(fixture::route) && fixture::requested_kind == field::TargetKind::GroundSpot,
        "explicit landmark directions still request the native ground route");
    fixture::route = {};
    expect(static_cast<bool>(fixture::main_menu_opening),"field owner registers actual menu-entry invalidation");
    if(fixture::main_menu_opening) {
        const int routes=fixture::invalidations,views=fixture::view_invalidations,scans=fixture::scans;
        fixture::game_id=game::Id::FF3;fixture::map_id=1;fixture::main_menu_opening();
        expect(fixture::invalidations==routes+1&&fixture::view_invalidations==views+1&&fixture::scans==scans,
            "Menu5 retires world1 routes and reusable views without scanning inside the menu");
        fixture::map_id=4;fixture::main_menu_opening();
        fixture::map_id=1;
        for(int n:{1,2,4,5,6}) {fixture::game_id=static_cast<game::Id>(n);fixture::main_menu_opening();}
        expect(fixture::invalidations==routes+1&&fixture::view_invalidations==views+1&&fixture::scans==scans,
            "menu action leaves the other worlds and five games unchanged");
    }
    fixture::game_id=game::Id::FF5;
    fixture::map_id=397;
    fixture::beacons=false;
    fixture::route={};
    field::g_current_category=fixture::category=field::Category::Chests;
    fixture::entity=std::make_shared<field::Entity>();
    fixture::entity->kind=field::Kind::TreasureChest;
    fixture::entity->entity_id=9;
    fixture::entity->remote_map_id=397;
    fixture::entity->cell_layer=2;
    fixture::entity->cell_x=3;
    fixture::entity->cell_y=5;
    fixture::player_cell={2,5,10};
    const auto puzzle_requests=fixture::puzzle_requests;
    const auto walk_requests=fixture::walk_requests;
    const auto timed_directions=fixture::exdeath_direction_requests;
    field::navigate_to_entity();fixture::finish();
    expect(!fixture::route&&fixture::exdeath_direction_requests==timed_directions+1&&
           fixture::puzzle_requests==puzzle_requests&&fixture::walk_requests==walk_requests,
           "manual chest directions request the timing-aware approach to the moving center");
    fixture::route={};
    fixture::player_cell={2,6,10};
    field::navigate_to_entity();fixture::finish();
    expect(!fixture::route&&fixture::exdeath_direction_requests==timed_directions+2&&fixture::puzzle_requests==puzzle_requests,
           "manual chest directions request the timing-aware crossing from the center");
    fixture::autowalk=true;
    fixture::player_cell={2,6,14};
    field::navigate_to_entity();fixture::finish();
    expect(fixture::walk_requests==walk_requests&&fixture::puzzle_requests==puzzle_requests+1&&
           fixture::exdeath_direction_requests==timed_directions+2,
           "Autowalk gives a chest's approach and timed step to the walking guide");
    fixture::entity->opened=true;
    field::navigate_to_entity();fixture::finish();
    expect(fixture::walk_requests==walk_requests+1&&fixture::puzzle_requests==puzzle_requests+1,
           "an opened chest uses ordinary Autowalk");
    fixture::game_id = game::Id::FF6;
    fixture::map_id = 67;
    fixture::completed_story_flags = {0,14,15,16,17,18,19,20,21,22,23,24,26,40,41,101};
    fixture::escort_local = 0;
    const auto closed_escort = field::storyline_view().stage.objective;
    expect(closed_escort && closed_escort->map == 67 && closed_escort->contacts[0] == 27 && fixture::escort_local_reads == 1,
           "Storyline uses the reset Returners room state to offer the guard again");
    fixture::escort_local = 1;
    const auto completed_escort = field::storyline_view().stage.objective;
    expect(completed_escort && completed_escort->map == 71 && completed_escort->contacts[0] == 8 && fixture::escort_local_reads == 2,
           "the local escort completion sends Storyline to Banon");
    fixture::map_id = 71;
    const auto outside_escort_room = field::storyline_view().stage.objective;
    expect(outside_escort_room && outside_escort_room->map == 71 && fixture::escort_local_reads == 2,
           "Storyline reads the escort local only while its owning room is active");
    fixture::map_id = 584;
    fixture::completed_story_flags = {0,50};
    field::g_storyline_branch = {};
    const auto scenario_first = field::storyline_view();
    expect(field::storyline_label(scenario_first) == L"Choose Locke's scenario (1 of 3)",
           "the native scenario room speaks the first named choice with spoilers off");
    const auto scenario_second = field::storyline_view(1);
    expect(field::storyline_label(scenario_second) == L"Choose Banon and Terra's scenario (2 of 3)",
           "browsing retains a distinct destination and public name for Banon and Terra");
    const auto scenario_third = field::storyline_view(1);
    expect(field::storyline_label(scenario_third) == L"Choose Sabin's scenario (3 of 3)",
           "browsing reaches the third scenario as its own destination");
    fixture::storyline_spoilers = true;
    expect(field::storyline_label(scenario_third) == L"Choose Sabin's scenario (3 of 3)",
           "public scenario labels are independent of spoiler settings");
    fixture::storyline_spoilers = false;
    fixture::completed_story_flags.push_back(135);
    const auto remaining = field::storyline_view();
    expect(remaining.total == 2 && remaining.notice == L"Storyline destination complete",
           "completing the selected scenario removes only that choice");
    field::g_storyline_branch = {};
    field::g_storyline_save_slot.reset();
    fixture::map_id = 22;
    fixture::completed_story_flags = {0, 41, 138};
    fixture::reunion_state.edgar_active = true;
    fixture::reunion_state.sabin_active = true;
    field::g_current_category = fixture::category = field::Category::Storyline;
    field::announce_entity_only();
    expect(fixture::output.back().parts == std::vector<std::wstring>{L"Main storyline (1 of 3)"},
           "the campaign is the default alongside the available character scenes");
    field::cycle(true);
    expect(field::g_storyline_branch.id == field::storyline::BranchId::FigaroBrothers &&
           fixture::output.back().parts == std::vector<std::wstring>{L"Side story 1 (2 of 3)"},
           "the Figaro scene has a generic side-story label with spoilers off");
    fixture::storyline_spoilers = true;
    field::announce_entity_only();
    expect(fixture::output.back().parts == std::vector<std::wstring>{L"Edgar and Sabin at Figaro Castle (2 of 3)"},
           "enabling spoilers reveals the title of the same selected Figaro scene");
    fixture::storyline_spoilers = false;
    field::cycle(true);
    expect(field::g_storyline_branch.id == field::storyline::BranchId::DuncansWife &&
           fixture::output.back().parts == std::vector<std::wstring>{L"Side story 2 (3 of 3)"},
           "the second available character scene also hides its title");
    fixture::storyline_spoilers = true;
    field::announce_entity_only();
    expect(fixture::output.back().parts == std::vector<std::wstring>{L"Sabin visits Duncan's wife (3 of 3)"},
           "the explicit spoiler setting reveals the second selected title");
    fixture::storyline_spoilers = false;
    field::announce_entity_only();
    expect(fixture::output.back().parts == std::vector<std::wstring>{L"Side story 2 (3 of 3)"},
           "turning spoilers off hides the title again without changing the selection");
    fixture::completed_story_flags.push_back(141);
    field::announce_entity_only();
    expect(field::g_storyline_branch.id == field::storyline::BranchId::DuncansWife &&
           fixture::output.back().parts == std::vector<std::wstring>{L"Side story 1 (2 of 2)"},
           "finishing another scene renumbers the list but keeps the selected side story");
    fixture::completed_story_flags.push_back(100);
    field::announce_entity_only();
    expect(fixture::output.back().parts == std::vector<std::wstring>{L"Storyline destination complete", L"Main storyline"},
           "the single remaining campaign destination still uses the main-storyline label");
    fixture::reunion_state = {};
    field::g_storyline_branch = {};
    field::g_storyline_save_slot.reset();
    fixture::map_id = 1;
    fixture::completed_story_flags = {0,50,136,137,138,140,141,142,143,144,145,
        148,149,150,151,152,153,155,156,157,158,159,160,161,162,163,165,166,167,168,174,177,178};
    fixture::ff6_guide_available = true;
    fixture::autowalk = true;
    field::route_to_storyline(true, frame::now());
    const auto handoff = fixture::storyline_arrival;
    expect(handoff && field::g_storyline_route && field::g_storyline_route->contact_map==143,
           "the Storyline command keeps the Vector entrance and its walking continuation");
    fixture::map_id=125;
    expect(handoff && !handoff() && fixture::guide_request.empty(),"the intermediate Albrook arrival leaves the walk in charge");
    fixture::map_id=143;
    fixture::field_ready=false;
    expect(handoff && !handoff() && fixture::walk_active,"Vector cannot hand off during loading");
    fixture::field_ready=true;
    const auto stops=fixture::walk_stops;
    expect(handoff && handoff() && fixture::walk_stops==stops+1 &&
           fixture::guide_request=="GameModule.StorylineWalk",
           "the ready Vector arrival releases the incoming walk and asks the guide to walk");
    expect(handoff && !handoff(),"a duplicate arrival cannot start the same guide twice");
    field::route_to_storyline(false, frame::now());
    expect(fixture::guide_request=="GameModule.StorylineRoute",
           "a manual directions request stays manual while Autowalk is enabled");
    fixture::ff6_guide_available=false;
    field::retire_storyline_route();

    // The verified native autosave slot is published while the same FFVI
    // main game transfers from the world to aftermath Vector.
    fixture::map_id = 1;
    fixture::save_slot = 2;
    fixture::completed_story_flags.clear();
    for (int receipt = 0; receipt <= 226; ++receipt)
        if (receipt != 100 && receipt != 141) fixture::completed_story_flags.push_back(receipt);
    fixture::reunion_state.sabin_active = true;
    fixture::reunion_state.edgar_active = true;
    fixture::selected_by_save["StorylineDestinationSlot21"] =
        static_cast<int>(field::storyline::BranchId::DuncansWife);
    field::route_to_storyline(true, frame::now());
    expect(fixture::walk_active && field::g_storyline_route &&
           field::g_storyline_route->contact_map == 165 && field::g_storyline_save_slot == 2,
           "the regular FFVI request follows the banquet from a manually loaded save");
    const auto vector_stops = fixture::walk_stops;
    const auto vector_requests = fixture::walk_requests;
    fixture::map_id = 149;
    fixture::save_slot = 21;
    fixture::field_ready = false;
    field::review_storyline_on_field_return();
    expect(fixture::storyline_review && fixture::storyline_review() && fixture::walk_active,
           "the Storyline return waits while Vector is loading");
    fixture::field_ready = true;
    expect(fixture::storyline_review && !fixture::storyline_review() && fixture::walk_active &&
           fixture::walk_stops == vector_stops && fixture::walk_requests == vector_requests &&
           field::g_storyline_save_slot == 2 && field::g_storyline_route &&
           field::g_storyline_route->branch == field::storyline::BranchId::Campaign,
           "Vector autosave cannot cancel the banquet walk or replace its branch selection");

    // A real new native main-game lifetime still retires an old Storyline
    // request and restores the newly loaded slot's branch preference.
    fixture::save_slot = 3;
    fixture::selected_by_save["StorylineDestinationSlot3"] =
        static_cast<int>(field::storyline::BranchId::FigaroBrothers);
    const auto before_new_game = fixture::walk_stops;
    ++fixture::game_session;
    field::review_storyline_on_field_return();
    expect(fixture::storyline_review && !fixture::storyline_review() && !fixture::walk_active &&
           fixture::walk_stops == before_new_game + 1 && !field::g_storyline_route &&
           field::g_storyline_save_slot == 3 &&
           field::g_storyline_branch.id == field::storyline::BranchId::FigaroBrothers,
           "a real native game initialization retires the route and restores the loaded slot preference");
    fixture::save_slot.reset();
    field::g_storyline_save_slot.reset();
    field::g_storyline_branch = {};
    fixture::game_id = game::Id::FF5;
    fixture::map_id = 19;
    fixture::save_slot = 1;
    fixture::completed_story_flags.clear();
    for (const int receipt : {0,83,125,127,129,130,131,132,133,134,136,137,138,139})
        fixture::completed_story_flags.push_back(receipt);
    field::g_current_category = fixture::category = field::Category::Storyline;
    field::announce_entity_only();
    expect(fixture::output.back().parts == std::vector<std::wstring>{L"Main storyline (1 of 6)"},
           "branching starts on the current campaign and hides future names by default");
    field::cycle(false);
    expect(field::g_storyline_branch.id == field::storyline::BranchId::IstoryFalls &&
           fixture::output.back().parts == std::vector<std::wstring>{L"Side story 5 (6 of 6)"},
           "the actual previous-destination command wraps to the final branch and speaks its position");
    fixture::save_slot = 2;
    fixture::selected_by_save["StorylineDestinationSlot2"] = static_cast<int>(field::storyline::BranchId::Rift);
    expect(field::storyline_view().branch == field::storyline::BranchId::Campaign,
           "loading a slot with the former Rift selection restores the main story");
    fixture::save_slot = 1;
    expect(field::storyline_view().branch == field::storyline::BranchId::IstoryFalls,
           "loading the same slot restores its still-playable branch");
    field::cycle(false);
    expect(field::g_storyline_branch.id == field::storyline::BranchId::GreatSeaTrench,
           "moving backward keeps distinct branches with a shared prerequisite");
    field::cycle(false);
    expect(field::g_storyline_branch.id == field::storyline::BranchId::RescueCid &&
           fixture::output.back().parts == std::vector<std::wstring>{L"Side story 3 (4 of 6)"},
           "Cid's separate destination stays generic with spoilers off");
    fixture::storyline_spoilers = true;
    field::announce_entity_only();
    expect(fixture::output.back().parts == std::vector<std::wstring>{L"Rescue Cid and upgrade the airship (4 of 6)"},
           "spoilers reveal Cid's destination even while it follows a prerequisite");
    fixture::storyline_spoilers = false;
    field::cycle(true);
    field::cycle(true);
    fixture::completed_story_flags.push_back(150);
    field::announce_entity_only();
    expect(fixture::output.back().parts == std::vector<std::wstring>{L"Storyline destination complete", L"Main storyline (1 of 5)"},
           "a native receipt announces the selected branch's completion and the refreshed default");
    {
        using namespace ffpr::ff6::floating_continent;
        fixture::game_id=game::Id::FF6;
        fixture::map_id=first_map;
        fixture::escape_started=0;
        fixture::passage_open=0;
        fixture::delay_browse=false;
        fixture::beacons=true;
        fixture::combined=false;
        fixture::autowalk=false;
        fixture::walk_active=false;
        fixture::route={};
        field::g_current_category=fixture::category=field::Category::Chests;
        fixture::entity=std::make_shared<field::Entity>();
        fixture::entity->kind=field::Kind::TreasureChest;
        fixture::entity->entity_id=switch_chest;
        // The game log records the live target one row north of its baked anchor.
        fixture::target_cell=field::baked_route::Cell{1,98,39};
        std::wstring label;
        field::format_current_entity([&](std::wstring text){label=std::move(text);});
        expect(label.find(switch_route)!=label.npos && label.find(L"Story gated")==label.npos,
               "the selected third chest describes the passage switches");
        fixture::passage_open.reset();
        fixture::browse_path.direct=false;
        fixture::browse_path.reason=L"Story gated";
        field::format_current_entity([&](std::wstring text){label=std::move(text);});
        expect(label.find(switch_route)!=label.npos && label.find(L"Story gated")==label.npos,
               "an unclassified physical barrier cannot relabel the third chest as story gated");
        const int beacons=fixture::beacon_requests;
        field::navigate_to_entity(); fixture::finish();
        expect(fixture::continent_requests==std::vector{std::pair{switch_chest,false}} &&
               !fixture::route && fixture::beacon_requests==beacons,
               "the default navigation action requests the third chest's directions even with beacon-only feedback");
        fixture::autowalk=true;
        field::navigate_to_entity(); fixture::finish();
        expect(fixture::continent_requests.size()==2 && fixture::continent_requests.back()==std::pair{switch_chest,true},
               "Autowalk requests the same highlighted chest's prerequisite route");
        fixture::entity->entity_id=escape_chest;
        fixture::target_cell=field::baked_route::Cell{1,103,20};
        fixture::browse_path.reason.clear();
        field::format_current_entity([&](std::wstring text){label=std::move(text);});
        expect(label.find(L"(Story gated)")!=label.npos,"the fourth live chest uses the standard story-gate label");
        fixture::entity->remote_map_id=escape_map;
        fixture::entity->cell_layer=2;
        fixture::entity->cell_x=103;
        fixture::entity->cell_y=21;
        field::format_current_entity([&](std::wstring text){label=std::move(text);});
        expect(label.find(L"(Story gated)")!=label.npos,"the baked chest on the other map alias reports the same story gate");
    }
    std::printf("Navigation speech: category/focus, route-aware floors, beacon, Storyline, and selected chest routes: %d failures\n", failures);
    return failures ? 1 : 0;
}
