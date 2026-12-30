// check-sources:
// Actual scene detours with instrumented particle, position and event owners.
#include "../src/core/field/scene_effect_cues.cpp"
#include "../src/games/ff6/cid_fishing.cpp"
#include <cstdio>
#include <fstream>
#include <tuple>
#include <vector>

namespace fixture {
struct Array { void* item; };
struct Effect {
    bool playing = false;
    Array* particles;
    unity::Vec3 position{};
    int tile_frame = 0;
    unity::Vec2 direction{};
    float alpha = 1;
    int fade_status = 0;
};
struct Puppet { int core = 1, id = 21, pc = 110; Effect* effect; };
struct Interpreter { bool field = true, working = true, pause = false; Array* cores; };
int particle;
Array particles{&particle};
Effect effect{false, &particles};
Puppet puppet{1, 21, 110, &effect};
Array cores{&puppet};
Interpreter interpreter{true, true, false, &cores};
int controller;
struct Map { void* controller; } map{&controller};
int placed_actor = 0;
uint64_t generation = 1;
uint64_t session = 1;
game::Id title = game::Id::FF5;
std::optional<int> attract = 0;
bool fade_covers = false, drawn = false, enabled = true, first = true, advance_tile = true;
bool accepted = true, actor_active = true;
bool show_sprite = false, hide_with_fade = false;
bool gimmick = false, ready_field = false;
int vehicle_id = 0;
std::wstring displayed_pose, displayed_art;
int map_id = 271;
double clock_seconds = 0;
std::wstring scene = L"sc_e_0046";
int cid_health = 0;
int cid_writes = 0;
bool cid_eligible = true, cid_auto = false;
bool fastest_spawned = false, fastest_caught = false, fish_ready = false;
bool fishing_blocked = false, fishing_walk = false;
bool fishing_accepts_confirm = true;
int catch_calls = 0;
void (*fish_observer)(void*) = nullptr;
void set_cid_health(void* storage, int category, int index, int value, const void*) {
    if (storage != &cid_health || category != 8 || index != 2) std::abort();
    cid_health = value;
    ++cid_writes;
}
int forwarded = 0;
std::vector<std::wstring> spoken_cues;
std::vector<frame::Step> observations;
std::vector<std::pair<double, frame::Task>> delayed;
std::vector<const ref::Method*> attached_commands;

void tick()
{
    for (auto& observe : observations) if (observe && !observe()) observe = {};
    for (auto& [time, task] : delayed)
        if (task && clock_seconds >= time) { auto speak = std::move(task); speak(); }
}
int show(void*, const void*) {
    ++forwarded;
    effect.playing = true;
    if (show_sprite) {
        effect.alpha = 1;
        actor_active = true;
    }
    return 2;
}
int turn(void*, const void*) { ++forwarded; ++effect.direction.x; return 0; }
int hide(void*, const void*) {
    ++forwarded;
    if (hide_with_fade) {
        effect.fade_status = 2;
    } else {
        effect.alpha = 0;
        actor_active = false;
    }
    return 0;
}
int play(void*, const void*) {
    ++forwarded;
    // Native can finish its first clock before returning to the detour.
    first = false;
    effect.playing = accepted;
    return 2;
}
int position(void*, const void*) { ++forwarded; effect.position.x = 5; return 3; }
int move(void*, const void*) { ++forwarded; return 4; }
int cue_anim(void*, const void*) { ++forwarded; if (advance_tile) ++effect.tile_frame; return 5; }
int shake(void*, const void*) { ++forwarded; first = false; return 6; }
int tile_frame(void*, const void*) { return effect.tile_frame; }
int pc(void*, const void*) { return puppet.pc; }
bool first_clock(void*, const void*) { return first; }
int count(void*, const void*) { return 1; }
void* get_field_actor(void*, int id, const void*) { return id == placed_actor ? &effect : nullptr; }
}

namespace core { Install::Install(const char* n, int (*f)(), int o, uint8_t g) : name(n), fn(f), order(o), games(g) {} }
namespace game { Id current() { return fixture::title; } }
namespace field {
int current_map_id() { return fixture::map_id; }
int current_vehicle_id() { return fixture::vehicle_id; }
void* player() { return &fixture::effect; }
void* map_handle() { return &fixture::map; }
}
namespace field::r {
ref::Class kFieldController{"Last.Map", "FieldController"};
ref::Field fFieldController{kFieldController, "fieldController"};
}
namespace field::map_state {
std::optional<int> local_value(int, int index) { return index == 7 ? fixture::attract : std::nullopt; }
std::optional<int> scenario_flag(int index) {
    return (index == 297 && fixture::cid_eligible) || (index == 549 && fixture::fastest_spawned) ||
        (index == 301 && fixture::fastest_caught) ? 1 : 0;
}
std::optional<int> ready_scenario_flag(int index) { return scenario_flag(index); }
}
namespace events { void on(Kind, std::function<void()>) {} }
namespace ffpr::system {
uint64_t field_event_generation() { return fixture::gimmick || fixture::ready_field ? 0 : fixture::generation; }
uint64_t ff6_gimmick_event_generation() { return fixture::gimmick ? fixture::generation : 0; }
uint64_t main_game_generation() { return fixture::session; }
bool is_field_navigation_ready() { return fixture::ready_field; }
bool input_transition_blocked() { return fixture::fishing_blocked; }
}
namespace input { bool game_window_focused() { return true; } }
namespace menu_state { bool any_active() { return false; } }
namespace log_ { void write(const char*, ...) {} }
namespace fixture { bool cid_dialogue = false; int fishing_target = 16; }
namespace queries { bool is(const char* key) {
    return fixture::cid_dialogue && std::string_view(key) == "MessageWindowPatches.IsInDialogue";
} }
namespace ffpr::fieldnav::autowalk {
bool set_guide_interaction_observer(void (*callback)(void*), int id, GuideContactPosition locate) {
    if (callback && (id != fixture::fishing_target || !locate)) std::abort();
    fixture::fish_observer = callback;
    return true;
}
bool following_guide_contact(int map, int actor) {
    return fixture::fishing_walk && map == fixture::map_id && actor == fixture::fishing_target;
}
void cancel(bool, std::source_location) { fixture::fishing_walk = false; }
}
namespace field {
bool guide_npc_cell(void*, int, baked_route::Cell&) { return false; }
bool observed_guide_npc(void* observer, int id) {
    return observer == &fixture::effect && id == fixture::fishing_target && fixture::fish_ready;
}
bool confirm_guide_npc(const void* observer, int id) {
    if (!fixture::fishing_walk) std::abort();
    if (!fixture::fishing_accepts_confirm || !observed_guide_npc(const_cast<void*>(observer),id)) return false;
    ++fixture::catch_calls;
    if (id == 7) fixture::cid_dialogue = true;
    return true;
}
}
namespace ffpr::fieldnav::map_transition { bool is_screen_fading() { return fixture::fade_covers; } }
namespace ffpr::dialogue {
std::wstring drawn_field_actor_art(void*, std::wstring_view pose) {
    if (!fixture::displayed_art.empty())
        return fixture::drawn && (pose.empty() || pose == fixture::displayed_pose) ? fixture::displayed_art : L"";
    if (fixture::scene == L"sc_e_0057_1")
        return fixture::drawn && (pose.empty() || pose == fixture::displayed_pose) ? L"mo_ff5_n106_c02" : L"";
    return fixture::drawn && pose == L"lookdown_00" ? L"mo_ff5_n024_c00" : L"";
}
}
namespace displayed { bool renderer_visible(void*) { return fixture::drawn; } }
namespace settings {
bool get_bool(const char* key, bool) {
    return std::string_view(key) == ff6::cid_fishing::preference ? fixture::cid_auto : fixture::enabled;
}
}
namespace hooks {
bool attach_raw(ref::Method& method, void*, void**)
{
    if (!method.cls.applies()) return false;
    fixture::attached_commands.push_back(&method);
    return true;
}
void note_fault(const char*) { std::abort(); }
bool attach_addr(void*, const char*, void*, void**) { return false; }
}
namespace il2cpp {
Class* find_nested_prefix(Class*, const char*) { return nullptr; }
int32_t field_offset(Class*, const char*) { return -1; }
Method* find_method(Class*, const char*, int) { return nullptr; }
void* method_pointer(Method*) { return nullptr; }
void* read_static_ptr(Class*, const char*) { return &fixture::cid_health; }
}
namespace modtext { std::wstring T(std::wstring_view key) { return std::wstring(key); } }
namespace ffpr { void say(std::wstring_view key, bool) { fixture::spoken_cues.emplace_back(key); } }
namespace frame {
bool on_main_thread() { return true; }
double now() { return fixture::clock_seconds; }
int every_frame(Step step, const char*, int cap) {
    if (cap != 16 && cap != 90 && cap != 240 && cap != 320 && cap != 480) std::abort();
    fixture::observations.push_back([step = std::move(step), remaining = cap]() mutable {
        return step() && --remaining > 0;
    });
    return 1;
}
void after_seconds(double delay, Task task, const char*) {
    fixture::delayed.emplace_back(fixture::clock_seconds + delay, std::move(task));
}
void next_frame(Task task, const char*) { fixture::delayed.emplace_back(fixture::clock_seconds, std::move(task)); }
}
namespace unity {
bool alive(void* object) { return object != nullptr; }
bool active_in_hierarchy(void* object) { return object && fixture::actor_active; }
int array_length(void* array) { return array == &fixture::cores ? 2 : array ? 1 : 0; }
void* array_at(void* array, int) { return static_cast<fixture::Array*>(array)->item; }
void* get_component(void* object, ref::Class&) { return object; }
void* transform(void* object) { return object; }
Vec3 position(void* object) { return static_cast<fixture::Effect*>(object)->position; }
}
namespace ref {
Class::Class(const char* n, const char* c, uint8_t g, const char* a) : ns(n), name(c), games(g), assembly(a) {}
Field::Field(Class& c, const char* n, const char* a) : cls(c), name(n), alt(a) {}
Method::Method(Class& c, const char* n, int a) : cls(c), name(n), argc(a) {}
bool Class::is(void* object) { return object == &fixture::puppet || object == &fixture::effect || object == &fixture::controller; }
il2cpp::Class* Class::get() { return nullptr; }
int32_t Field::get() { return off_; }
il2cpp::Method* Method::get() { return nullptr; }
void* Method::ptr() {
    using namespace ffpr::dialogue;
    if (this == &mFirstClock) return reinterpret_cast<void*>(&fixture::first_clock);
    if (this == &mProgramCounter) return reinterpret_cast<void*>(&fixture::pc);
    if (this == &mParticleCount) return reinterpret_cast<void*>(&fixture::count);
    if (this == &mTileAnimFrame) return reinterpret_cast<void*>(&fixture::tile_frame);
    if (this == &mRouteFieldEntity) return reinterpret_cast<void*>(&fixture::get_field_actor);
    if (this == &ff6::cid_fishing::mPC) return reinterpret_cast<void*>(&fixture::pc);
    if (this == &ff6::cid_fishing::mSet) return reinterpret_cast<void*>(&fixture::set_cid_health);
    return nullptr;
}
void* instance(Class&) { return &fixture::interpreter; }
std::wstring rd_str_bounded(void*, Field&, size_t) { return fixture::scene; }
void call_failed_note(const char*) { std::abort(); }
}

int main()
{
    using namespace fixture;
    using namespace ffpr::dialogue;
    fCoreId.off_ = offsetof(Puppet, core);
    fActorId.off_ = offsetof(Puppet, id);
    fActor.off_ = offsetof(Puppet, effect);
    fCores.off_ = offsetof(Interpreter, cores);
    fField.off_ = offsetof(Interpreter, field);
    fWorking.off_ = offsetof(Interpreter, working);
    fPause.off_ = offsetof(Interpreter, pause);
    fPlaying.off_ = offsetof(Effect, playing);
    fParticles.off_ = offsetof(Effect, particles);
    fSceneDirection.off_ = offsetof(Effect, direction);
    fSceneAlpha.off_ = offsetof(Effect, alpha);
    fSceneFadeStatus.off_ = offsetof(Effect, fade_status);
    field::r::fFieldController.off_ = offsetof(Map, controller);
    native_show = fixture::show;
    native_set_pos = fixture::position;
    native_move_bird_view = fixture::move;
    native_move = fixture::move;
    native_lerp = fixture::move;
    native_move_to = fixture::move;
    native_route = fixture::move;
    native_play = fixture::play;
    native_cue_anim = fixture::cue_anim;
    native_shake = fixture::shake;
    native_exec_puppet = fixture::shake;
    native_fade_in = fixture::shake;
    native_flash = fixture::shake;
    native_screen_effect = fixture::shake;
    native_look_at = fixture::turn;
    native_hide = fixture::hide;
    native_start_flight = fixture::move;
    native_assign_move_route = fixture::move;
    // ColorFade forwards to the filter entity and leaves the main clock alone.
    native_color_fade = fixture::move;
    int failures = 0;
    auto expect = [&](bool passed, const char* why) {
        if (!passed) { ++failures; std::printf("FAIL %s\n", why); }
    };
    expect(ffpr::dialogue::show(&puppet, nullptr) == 2, "The original Show result is preserved");
    tick();
    expect(spoken_cues.empty(), "A show request alone cannot announce black mist");
    drawn = true;
    tick();
    expect(spoken_cues == std::vector<std::wstring>{L"Queen Karnak mist cue"},
           "The visible mist speaks after particles become drawable");
    ffpr::dialogue::show(&puppet, nullptr);
    tick();
    expect(spoken_cues.size() == 1, "Repeated script clocks cannot replay the same cue");
    puppet.id = 8;
    puppet.pc = 117;
    expect(motion<CueTrigger::SetPos, native_set_pos>(&puppet, nullptr) == 3, "SetPos forwards native result");
    tick();
    expect(spoken_cues.size() == 2 && spoken_cues.back() == L"Queen Karnak flames appear cue",
           "The first visible relocated fire speaks after placement");
    puppet.pc = 197;
    expect(motion<CueTrigger::Move, native_move>(&puppet, nullptr) == 4, "Move forwards native result");
    tick();
    expect(spoken_cues.size() == 2, "An already drawn fire with no movement stays quiet");
    effect.position.y = 2;
    tick();
    expect(spoken_cues.size() == 3 && spoken_cues.back() == L"Queen Karnak flames sweep cue",
           "Visible displacement speaks as soon as it commits");
    ++generation;
    motion<CueTrigger::Move, native_move>(&puppet, nullptr);
    generation = 0;
    effect.position.y = 4;
    tick();
    expect(spoken_cues.size() == 3 && forwarded == 5, "Battle transition cancels stale pending movement");
    generation = 3;
    puppet.id = 42;
    puppet.pc = 172;
    scene = L"sc_e_0046_1";
    drawn = false;
    play_anim(&puppet, nullptr);
    clock_seconds = .39;
    tick();
    expect(spoken_cues.size() == 3, "The engine cue waits for the asset's explosion burst");
    puppet.id = 99; // the native track can exit before a late emitter plays
    clock_seconds = .40;
    tick();
    expect(spoken_cues.size() == 4 && spoken_cues.back() == L"Fire-Powered Ship engine blasts cue",
           "The committed effect survives puppet reuse and needs no renderer sample");
    ++generation;
    first = true;
    puppet.id = 42;
    play_anim(&puppet, nullptr);
    fade_covers = true;
    clock_seconds = .88; // fade still covers the exact onset
    tick();
    expect(spoken_cues.size() == 4, "An opaque loading fade still blocks presentation");
    fade_covers = false;
    clock_seconds = 1;
    tick();
    expect(spoken_cues.size() == 4, "An observation cannot linger beyond its verified time window");

    ++generation;
    first = true;
    map_id = 104;
    scene = L"sc_e_0047";
    puppet.id = 204;
    puppet.pc = 517;
    advance_tile = false;
    expect(ffpr::dialogue::cue_anim(&puppet, nullptr) == 5 && spoken_cues.size() == 4, "A requested tile frame alone is silent");
    advance_tile = true;
    ffpr::dialogue::cue_anim(&puppet, nullptr);
    expect(spoken_cues.size() == 5 && spoken_cues.back() == L"Fire Crystal right duct cue", "An applied tile frame has a cue");
    puppet.id = 75;
    puppet.pc = 877;
    accepted = false;
    play_anim(&puppet, nullptr);
    expect(delayed.size() == 2, "A native effect that fails to start does not schedule narration");
    accepted = first = true;
    play_anim(&puppet, nullptr);
    clock_seconds = 1.93;
    tick();
    expect(spoken_cues.size() == 5, "The crystal stays quiet until the shatter effect's first flash");
    clock_seconds = 1.95;
    tick();
    expect(spoken_cues.size() == 6 && spoken_cues.back() == L"Fire Crystal shatters cue",
           "The crystal narrates the verified late flash");

    first = true;
    puppet.id = 100;
    puppet.pc = 888;
    drawn = false;
    play_anim(&puppet, nullptr);
    clock_seconds += .19;
    tick();
    expect(spoken_cues.size() == 6, "The werewolf's initial opaque frame stays quiet");
    clock_seconds += .02;
    tick();
    expect(spoken_cues.size() == 7 && spoken_cues.back() == L"Fire Crystal werewolf flickers cue",
           "The authored alpha drop speaks after the verified frame interval");
    ++generation;
    first = true;
    map_id = 1;
    scene = L"sc_e_0048_2";
    puppet.id = 320;
    puppet.pc = 43;
    play_anim(&puppet, nullptr);
    clock_seconds += .41;
    tick();
    expect(spoken_cues.size() == 8 && spoken_cues.back() == L"Karnak Castle blasts cue",
           "The exterior destruction scene speaks once at the authored explosion onset");
    ++generation;
    first = true;
    play_anim(&puppet, nullptr);
    map_id = 581;
    clock_seconds += .41;
    tick();
    expect(spoken_cues.size() == 8, "A map transition discards the prior scene's scheduled cue");

    ++generation;
    map_id = 123;
    scene = L"sc_e_0055";
    puppet.core = 0;
    puppet.pc = 12;
    first = true;
    expect(ffpr::dialogue::shake(&puppet, nullptr) == 6 && spoken_cues.size() == 8,
           "The quake's stop command still runs and stays silent");
    puppet.pc = 10;
    first = true;
    expect(ffpr::dialogue::shake(&puppet, nullptr) == 6 && spoken_cues.size() == 9 &&
           spoken_cues.back() == L"Crescent waterfront quake cue",
           "The committed waterfront shake speaks even after the first clock ends");
    first = true;
    ffpr::dialogue::shake(&puppet, nullptr);
    expect(spoken_cues.size() == 9, "One native quake generation speaks once");
    ++generation;
    first = true;
    enabled = false;
    ffpr::dialogue::shake(&puppet, nullptr);
    expect(spoken_cues.size() == 9, "The Visual descriptions setting still suppresses quake speech");

    ++generation;
    map_id = 1;
    scene = L"sc_e_0363_1";
    puppet.core = 1;
    puppet.id = 458;
    puppet.pc = 55;
    first = enabled = accepted = drawn = fade_covers = true;
    play_anim(&puppet, nullptr);
    tick();
    expect(spoken_cues.size() == 9, "The whirlpool is silent behind the transition fade");
    fade_covers = false;
    drawn = false;
    tick();
    expect(spoken_cues.size() == 9, "The newly uncovered screen still needs visible spray");
    drawn = true;
    tick();
    expect(spoken_cues.size() == 10 && spoken_cues.back() == L"Crescent whirlpool cue",
           "The world continuation describes the visible water effect");

    ++generation;
    map_id = 130;
    scene = L"sc_e_0057_1";
    puppet.id = 22;
    puppet.pc = 74;
    first = true;
    drawn = false;
    ffpr::dialogue::show(&puppet, nullptr);
    tick();
    expect(spoken_cues.size() == 10, "Lix does not speak while child Bartz is hidden");
    drawn = true;
    tick();
    expect(spoken_cues.size() == 11 && spoken_cues.back() == L"Lix childhood run cue",
           "The visible child introduces the flashback after native dialogue");
    puppet.pc = 80;
    motion<CueTrigger::Move, native_move>(&puppet, nullptr);
    tick();
    expect(spoken_cues.size() == 11, "The jump cue waits for native displacement");
    effect.position.y += 1;
    tick();
    expect(spoken_cues.size() == 12 && spoken_cues.back() == L"Lix childhood roof cue",
           "The moving child triggers the rooftop cue");
    puppet.pc = 106;
    ffpr::dialogue::cue_anim(&puppet, nullptr);
    tick();
    expect(spoken_cues.size() == 12, "A different pose cannot trigger the fear cue");
    displayed_pose = L"handsupb_00";
    tick();
    expect(spoken_cues.size() == 13 && spoken_cues.back() == L"Lix childhood rooftop fear cue",
           "The raised-hands frame triggers the final cue");
    ffpr::dialogue::cue_anim(&puppet, nullptr);
    tick();
    expect(spoken_cues.size() == 13, "Lix visual cues play once per native event occurrence");

    ++generation;
    map_id = 287;
    scene = L"sc_e_0365";
    puppet.id = 4;
    puppet.pc = 93;
    displayed_art = L"mo_ff5_n012_c00";
    drawn = true;
    effect.position.x = 5;
    motion<CueTrigger::SetPos, native_set_pos>(&puppet, nullptr);
    tick();
    expect(spoken_cues.size() == 13, "an unchanged old man sprite does not announce a new sighting");
    effect.position.y += 1;
    drawn = false;
    tick();
    expect(spoken_cues.size() == 13, "the relocated sprite must also be visible");
    drawn = true;
    tick();
    expect(spoken_cues.size() == 14 && spoken_cues.back() == L"Gohn older man appears cue",
           "the first real sighting introduces the older man visually");
    ++generation;
    scene = L"sc_e_0366";
    puppet.pc = 36;
    ffpr::dialogue::show(&puppet, nullptr);
    tick();
    expect(spoken_cues.size() == 15 && spoken_cues.back() == L"Gohn older man reappears cue",
           "the east branch describes the separate visible sighting");
    for (const auto& [branch, pc] : {std::pair{L"sc_e_0367",11},std::pair{L"sc_e_0368",34}}) {
        ++generation;
        scene = branch;
        puppet.pc = pc;
        effect.position.x = 0;
        motion<CueTrigger::SetPos, native_set_pos>(&puppet, nullptr);
        tick();
        expect(spoken_cues.back() == L"Gohn older man reappears cue", "each alternate sighting uses the same visible description");
    }
    expect(spoken_cues.size() == 17, "both alternate native scenes speak once");

    ++generation;
    map_id = 293;
    scene = L"sc_e_0224";
    puppet.id = -1;
    puppet.pc = 23;
    displayed_art = L"mo_ff5_p001_c00";
    displayed_pose = L"walkb_00";
    ffpr::dialogue::cue_anim(&puppet, nullptr);
    tick();
    expect(spoken_cues.size() == 17, "an ordinary standing pose does not narrate a switch push");
    displayed_pose = L"handsupb_00";
    tick();
    expect(spoken_cues.size() == 18 && spoken_cues.back() == L"Catapult push switch cue",
           "the push cue waits for Bartz's actual hands-up pose");
    ++generation;
    scene = L"sc_e_0224_3";
    puppet.id = 42;
    puppet.pc = 34;
    displayed_art = L"mo_ff5_n120_c03";
    first = true;
    play_anim(&puppet, nullptr);
    tick();
    expect(spoken_cues.size() == 19 && spoken_cues.back() == L"Catapult urn frog cue",
           "the frog is described at the beginning of its visible jump");
    puppet.id = 40;
    puppet.pc = 75;
    displayed_art = L"mo_ff5_b014_c00";
    first = true;
    effect.position.x = 0;
    motion<CueTrigger::SetPos, native_set_pos>(&puppet, nullptr);
    tick();
    expect(spoken_cues.size() == 20 && spoken_cues.back() == L"Catapult fallen book cue",
           "the separate cue describes the open book once it is placed and visible");
    ++generation;
    scene = L"sc_e_0224_5";
    puppet.id = 45;
    puppet.pc = 38;
    advance_tile = false;
    ffpr::dialogue::cue_anim(&puppet, nullptr);
    expect(spoken_cues.size() == 20, "a switch with no applied tile change stays silent");
    advance_tile = true;
    ffpr::dialogue::cue_anim(&puppet, nullptr);
    expect(spoken_cues.size() == 21 && spoken_cues.back() == L"Catapult pull switch cue",
           "the pull cue speaks at the actual passage tile change");

    ++generation;
    map_id = 298;
    scene = L"sc_e_0071_1";
    puppet.id = 10;
    puppet.pc = 49;
    displayed_art = L"mo_ff5_n016_c00";
    motion<CueTrigger::Move, native_move>(&puppet, nullptr);
    effect.position.x += 1;
    tick();
    expect(spoken_cues.size() == 21, "Cid's setup steps stay quiet before the paired movement");
    puppet.pc = 72;
    fade_covers = true;
    motion<CueTrigger::Move, native_move>(&puppet, nullptr);
    effect.position.x += 1;
    tick();
    expect(spoken_cues.size() == 21, "the upgrade stays quiet while the opening fade covers it");
    fade_covers = false;
    tick();
    expect(spoken_cues.size() == 22 && spoken_cues.back() == L"Catapult adamantite montage cue",
           "the upgrade cue describes the visible work before the sleeping-quarters dialogue");
    puppet.pc = 97;
    motion<CueTrigger::Move, native_move>(&puppet, nullptr);
    tick();
    expect(spoken_cues.size() == 22, "later repetitions of the work stay quiet");

    for (const auto& [map, script, pc, text] : {
        std::tuple{591,L"sc_e_0067_1",5,L"Gohn hillside quake cue"},
        std::tuple{601,L"sc_e_0514_1",6,L"Gohn airship quake cue"}}) {
        ++generation;
        const auto before = spoken_cues.size();
        map_id = map;
        scene = script;
        puppet.core = 0;
        puppet.pc = pc;
        first = fade_covers = true;
        ffpr::dialogue::shake(&puppet, nullptr);
        expect(spoken_cues.size() == before, "the destruction scene is silent under an opaque fade");
        fade_covers = false;
        first = true;
        ffpr::dialogue::shake(&puppet, nullptr);
        first = true;
        ffpr::dialogue::shake(&puppet, nullptr);
        expect(spoken_cues.size() == before + 1 && spoken_cues.back() == text,
               "each Gohn destruction shot narrates its own visible setting once");
    }
    const auto before_ronka = spoken_cues.size();
    ++generation;
    map_id = 601;
    scene = L"sc_e_0485_1";
    puppet.core = 0;
    puppet.pc = 8;
    ffpr::dialogue::shake(&puppet, nullptr);
    expect(spoken_cues.size() == before_ronka, "Ronka's pause after Lenna does not announce the deck shake");
    puppet.pc = 9;
    first = true;
    ffpr::dialogue::shake(&puppet, nullptr);
    first = true;
    ffpr::dialogue::shake(&puppet, nullptr);
    expect(spoken_cues.size() == before_ronka + 1 && spoken_cues.back() == L"Ronka defense deck shake cue",
           "Ronka's airship deck shake speaks once at its native onset");
    ++generation;
    map_id = 299;
    scene = L"sc_e_0485_2";
    puppet.core = 1;
    puppet.id = 3;
    puppet.pc = 62;
    first = true;
    displayed_art = L"mo_ff5_b026_c00";
    drawn = false;
    play_anim(&puppet, nullptr);
    tick();
    expect(spoken_cues.size() == before_ronka + 1, "the cannon's staging does not announce the reveal");
    puppet.pc = 63;
    first = true;
    play_anim(&puppet, nullptr);
    tick();
    expect(spoken_cues.size() == before_ronka + 1, "the cannon reveal needs a visible sprite");
    drawn = true;
    tick();
    first = true;
    play_anim(&puppet, nullptr);
    tick();
    expect(spoken_cues.size() == before_ronka + 2 && spoken_cues.back() == L"Ronka giant cannon rises cue",
           "the actual visible cannon rise speaks once");
    ++generation;
    scene = L"sc_e_0485_4";
    first = true;
    play_anim(&puppet, nullptr);
    tick();
    expect(spoken_cues.size() == before_ronka + 2, "the return to the fortress does not replay the reveal");

    scene = L"sc_e_0074_1";
    puppet.id = 1;
    displayed_art = L"mo_ff5_n012_c00";
    for (const int floor : {305, 647}) {
        const auto before = spoken_cues.size();
        ++generation;
        map_id = floor;
        puppet.pc = 64;
        first = true;
        motion<CueTrigger::Move, native_move>(&puppet, nullptr);
        tick();
        expect(spoken_cues.size() == before, "Tycoon's first step leaves the longer walk cue pending");
        puppet.pc = 65;
        first = true;
        drawn = false;
        motion<CueTrigger::Move, native_move>(&puppet, nullptr);
        tick();
        expect(spoken_cues.size() == before, "the king must actually move before his walk cue");
        effect.position.y += 1;
        tick();
        expect(spoken_cues.size() == before, "an undrawn Tycoon sprite cannot trigger the cue");
        drawn = true;
        tick();
        first = true;
        motion<CueTrigger::Move, native_move>(&puppet, nullptr);
        tick();
        expect(spoken_cues.size() == before + 1 && spoken_cues.back() == L"Ronka King Tycoon walks away cue",
               "both Ronka layouts narrate the visible walk once after the taunt");
    }

    const auto before_threat = spoken_cues.size();
    ++generation;
    scene = L"sc_e_0075";
    map_id = 306;
    puppet.core = 0;
    puppet.pc = 40;
    first = true;
    ffpr::dialogue::shake(&puppet, nullptr);
    expect(spoken_cues.size() == before_threat, "the Ronka quake follows the threat and sound staging");
    puppet.pc = 41;
    first = true;
    ffpr::dialogue::shake(&puppet, nullptr);
    expect(spoken_cues.size() == before_threat + 1 && spoken_cues.back() == L"Ronka crystal chamber shake cue",
           "the chamber shake uses the native onset");

    ++generation;
    scene = L"sc_e_0075_1";
    map_id = 596;
    puppet.core = 1;
    puppet.id = 2;
    puppet.pc = 21;
    first = accepted = fade_covers = drawn = true;
    const double meteor_start = clock_seconds;
    play_anim(&puppet, nullptr);
    clock_seconds = meteor_start + .5;
    tick();
    expect(spoken_cues.size() == before_threat + 1, "the meteor waits for the start of the cutaway");
    clock_seconds = meteor_start + .75;
    tick();
    tick();
    expect(spoken_cues.size() == before_threat + 1, "an opaque meteor cutaway remains silent");
    fade_covers = false;
    tick();
    expect(spoken_cues.size() == before_threat + 2 && spoken_cues.back() == L"Opening meteor cue",
           "the same visible meteor effect speaks after the cutaway fades in");

    ++generation;
    scene = L"sc_e_0075_2";
    map_id = 306;
    puppet.id = -1;
    puppet.pc = 190;
    first = true;
    displayed_art = L"mo_ff5_p001_c00";
    motion<CueTrigger::Move, native_move>(&puppet, nullptr);
    tick();
    expect(spoken_cues.size() == before_threat + 2, "the party must move on the return shot");
    effect.position.y += 1;
    tick();
    expect(spoken_cues.size() == before_threat + 3 && spoken_cues.back() == L"Ronka crystal chamber party scatters cue",
           "the backward jump marks the party scattering");
    puppet.id = 65;
    puppet.pc = 291;
    first = true;
    drawn = false;
    play_anim(&puppet, nullptr);
    tick();
    expect(spoken_cues.size() == before_threat + 3, "the girl's casting effect must be drawn");
    drawn = true;
    tick();
    expect(spoken_cues.size() == before_threat + 4 && spoken_cues.back() == L"Ronka young caster cue",
           "the casting effect introduces the girl before her first line");

    puppet.id = 1;
    puppet.pc = 317;
    first = true;
    displayed_art = L"mo_ff5_n012_c00";
    displayed_pose = L"lookdown_02";
    motion<CueTrigger::Move, native_move>(&puppet, nullptr);
    effect.position.x += 1;
    tick();
    expect(spoken_cues.size() == before_threat + 4, "a standing king cannot trigger the knockdown cue");
    displayed_pose = L"down_00";
    tick();
    tick();
    expect(spoken_cues.size() == before_threat + 5 && spoken_cues.back() == L"Ronka King Tycoon struck cue",
           "the new fallen pose narrates the lightning and its result once");

    const auto acts = [](const Cue& cue) {
        if (cue.trigger == CueTrigger::Move) motion<CueTrigger::Move, native_move>(&puppet, nullptr);
        else if (cue.trigger == CueTrigger::SetPos) motion<CueTrigger::SetPos, native_set_pos>(&puppet, nullptr);
        else if (cue.trigger == CueTrigger::Show) ffpr::dialogue::show(&puppet, nullptr);
        else if (cue.trigger == CueTrigger::CueAnim) ffpr::dialogue::cue_anim(&puppet, nullptr);
        else if (cue.trigger == CueTrigger::ColorFade) color_fade(&puppet, nullptr);
        else if (cue.trigger == CueTrigger::FadeIn) fade_in(&puppet, nullptr);
        else if (cue.trigger == CueTrigger::Shake) ffpr::dialogue::shake(&puppet, nullptr);
        else play_anim(&puppet, nullptr);
    };
    int chamber_actions = 0;
    for (const auto& cue : cues) {
        if (!cue.script.starts_with(L"sc_e_0075") || !cue.text.starts_with(L"Ronka ") ||
            cue.text == L"Ronka ruins explosions cue" || cue.text == L"Ronka crystal chamber shake cue" ||
            cue.text == L"Ronka crystal chamber party scatters cue" || cue.text == L"Ronka young caster cue" ||
            cue.text == L"Ronka King Tycoon struck cue") continue;
        ++chamber_actions;
        const auto before = spoken_cues.size();
        ++generation;
        scene = cue.script;
        map_id = cue.map;
        puppet.core = cue.trigger == CueTrigger::ColorFade ? 0 : 1;
        puppet.id = cue.actor;
        puppet.pc = cue.instruction - 1;
        const bool ronka_king = cue.map == 306 && puppet.id == 1;
        const bool ronka_exdeath = cue.map == 306 && puppet.id == 20;
        displayed_art = ronka_king ? L"mo_ff5_n012_c00" : ronka_exdeath ? L"mo_ff5_n001_c00" : cue.art;
        displayed_pose = cue.pose;
        effect.position = {};
        first = accepted = drawn = true;
        acts(cue);
        tick();
        expect(spoken_cues.size() == before, "the neighbouring command does not play the chamber description");

        puppet.pc = cue.instruction;
        effect.position = {};
        first = true;
        drawn = false;
        fade_covers = true;
        acts(cue);
        effect.position.y += 1;
        tick();
        expect(spoken_cues.size() == before, "a covered chamber shot does not speak");

        fade_covers = false;
        drawn = true;
        if (ronka_king || ronka_exdeath) {
            const auto placed_art = displayed_art;
            displayed_art = ronka_king ? L"mo_ff5_v004_c01" : L"mo_ff5_v003_c00";
            tick();
            expect(spoken_cues.size() == before, "a ship sprite cannot satisfy a character cue");
            displayed_art = placed_art;
        }
        if (cue.trigger == CueTrigger::ColorFade) { first = true; acts(cue); }
        tick();
        expect(spoken_cues.size() == before + 1 && spoken_cues.back() == cue.text,
               "the exact visible Ronka animation publishes the expected description");
        first = true;
        acts(cue);
        tick();
        expect(spoken_cues.size() == before + 1, "clock repetition does not replay the chamber description");
    }
    expect(chamber_actions == 23, "the chamber, escape and departure expose all 23 new descriptions");

    int ff5_sequence_actions = 0;
    for (const auto& cue : cues) {
        if (cue.title != game::Id::FF5) continue;
        if (!cue.script.starts_with(L"sc_e_0084_") && !cue.script.starts_with(L"sc_e_0372_") &&
            !cue.script.starts_with(L"sc_e_0089") && !cue.script.starts_with(L"sc_e_0090") &&
            cue.script != L"sc_e_0091" && !cue.script.starts_with(L"sc_e_0093_") &&
            cue.script != L"sc_e_0094" && cue.script != L"sc_e_0095" && cue.script != L"sc_e_0096" &&
            !cue.script.starts_with(L"sc_e_0096_") && cue.script != L"sc_e_0098" && cue.script != L"sc_e_0098_4" &&
            cue.script != L"sc_e_0100" && !cue.script.starts_with(L"sc_e_0100_") &&
            cue.script != L"sc_e_0101" && cue.script != L"sc_e_0101_1") continue;
        ++ff5_sequence_actions;
        const auto before = spoken_cues.size();
        ++generation;
        scene = cue.script;
        map_id = cue.map;
        const bool main_command = cue.trigger == CueTrigger::FadeIn || cue.trigger == CueTrigger::Shake ||
            cue.trigger == CueTrigger::ColorFade;
        puppet.core = main_command ? 0 : 1;
        puppet.id = cue.actor;
        puppet.pc = cue.instruction + 1;
        displayed_art = cue.art;
        displayed_pose = cue.pose;
        first = accepted = drawn = true;
        acts(cue);
        tick();
        expect(spoken_cues.size() == before, "the following instruction cannot start the scene cue");

        puppet.pc = cue.instruction;
        effect.position = {};
        first = fade_covers = true;
        drawn = false;
        acts(cue);
        tick();
        expect(spoken_cues.size() == before, "the fade covers the current shot before narration");
        fade_covers = false;
        drawn = true;
        effect.position.y += 1;
        if (cue.trigger == CueTrigger::Shake || cue.trigger == CueTrigger::ColorFade) { first = true; acts(cue); }
        tick();
        expect(spoken_cues.size() == before + 1 && spoken_cues.back() == cue.text,
               "the exact visible scene cue speaks at its authored action");
        first = true;
        acts(cue);
        tick();
        expect(spoken_cues.size() == before + 1, "repeated clocks do not repeat the scene cue");
    }
    expect(ff5_sequence_actions == 106,
           "the warp through the Dragon Grass scene has its reviewed cues, including both sides of the battle");

    int switch_cues = 0;
    for (const auto& cue : cues) {
        if (cue.title != game::Id::FF5 || !cue.script.starts_with(L"sc_e_0251_")) continue;
        ++switch_cues;
        const auto before = spoken_cues.size();
        ++generation;
        map_id = cue.map;
        scene = cue.script;
        puppet.id = cue.actor;
        puppet.core = cue.trigger == CueTrigger::CueAnim ? 1 : 0;
        puppet.pc = cue.instruction + 1;
        first = true;
        acts(cue);
        tick();
        expect(spoken_cues.size() == before, "a neighbouring switch instruction stays quiet");

        puppet.pc = cue.instruction;
        first = fade_covers = true;
        advance_tile = false;
        acts(cue);
        tick();
        expect(spoken_cues.size() == before, "a covered switch shot or an unapplied cliff tile change stays quiet");
        fade_covers = false;
        if (cue.trigger != CueTrigger::FadeIn) {
            first = advance_tile = true;
            acts(cue);
        }
        tick();
        expect(spoken_cues.size() == before + 1 && spoken_cues.back() == cue.text,
               "the exact revealed switch scene speaks its shake, cliff, passage or return cue");
        first = true;
        acts(cue);
        tick();
        expect(spoken_cues.size() == before + 1, "the same switch instruction speaks once per scene");
    }
    expect(switch_cues == 4, "the Drakenvale switch covers the cave shake, cliff reveal, passage opening and return");

    const auto before_moat = spoken_cues.size();
    ++generation;
    scene = L"sc_e_0515";
    map_id = 167;
    puppet.core = 0;
    puppet.id = 0;
    puppet.pc = 2;
    first = true;
    ffpr::dialogue::shake(&puppet, nullptr);
    expect(spoken_cues.size() == before_moat + 1 && spoken_cues.back() == L"Bal moat shakes cue",
           "the dialogue-free moat shake speaks on the native command");
    puppet.core = 1;
    puppet.id = -1001;
    for (const auto [pc, key, art] : {std::tuple{26, L"Bal moat enters passage cue", L"mo_ff5_p001_c00"},
                                     std::tuple{44, L"Bal moat emerges cue", L"mo_ff5_p003_c01"}}) {
        const auto before = spoken_cues.size();
        puppet.pc = pc;
        displayed_art = art;
        first = true;
        drawn = false;
        ffpr::dialogue::play_anim(&puppet, nullptr);
        tick();
        expect(spoken_cues.size() == before, "invisible moat spin does not speak early");
        drawn = true;
        tick();
        expect(spoken_cues.size() == before + 1 && spoken_cues.back() == key,
               "the first drawn spin speaks independently of the player's costume");
        tick();
        expect(spoken_cues.size() == before + 1, "the moat spin speaks once");
    }
    displayed_art.clear();

    int wind_drake_cues = 0;
    for (const auto& cue : cues) {
        if (cue.script != L"sc_e_0104_1" && !cue.script.starts_with(L"sc_e_0105_")) continue;
        ++wind_drake_cues;
        ++generation;
        map_id = cue.map;
        scene = cue.script;
        puppet.id = cue.actor;
        puppet.core = cue.trigger == CueTrigger::Flash || cue.trigger == CueTrigger::Shake ||
                      cue.trigger == CueTrigger::FadeIn ? 0 : 1;
        displayed_art = cue.art;
        displayed_pose = cue.pose;
        const auto invoke = [&] {
            first = true;
            switch (cue.trigger) {
            case CueTrigger::Flash: return flash(&puppet, nullptr);
            case CueTrigger::Shake: return ffpr::dialogue::shake(&puppet, nullptr);
            case CueTrigger::FadeIn: return fade_in(&puppet, nullptr);
            case CueTrigger::Move: return motion<CueTrigger::Move, native_move>(&puppet, nullptr);
            case CueTrigger::CueAnim: return ffpr::dialogue::cue_anim(&puppet, nullptr);
            default: return play_anim(&puppet, nullptr);
            }
        };
        const auto before = spoken_cues.size();
        puppet.pc = cue.instruction + 1000;
        invoke();
        tick();
        expect(spoken_cues.size() == before, "an unrelated instruction does not speak a wind drake or Ghido cue");
        puppet.pc = cue.instruction;
        drawn = true;
        effect.position = {};
        if (cue.trigger == CueTrigger::Flash) {
            fade_covers = true;
            expect(invoke() == 6 && spoken_cues.size() == before, "a covered flash stays quiet and forwards native execution");
            fade_covers = false;
        }
        invoke();
        if (cue.trigger == CueTrigger::Move) effect.position.x = 1;
        tick();
        expect(spoken_cues.size() == before + 1 && spoken_cues.back() == cue.text,
               "an exact wind drake or Ghido scene command speaks at its visual onset without a dialogue page");
        invoke();
        tick();
        expect(spoken_cues.size() == before + 1, "a repeated animation clock speaks the scene cue once");
    }
    expect(wind_drake_cues == 26, "feeding and the island sequence include all reviewed animation starts");
    displayed_art.clear();
    displayed_pose.clear();

    const auto before_aborted = spoken_cues.size();
    ++generation;
    scene = L"sc_e_0084_4";
    map_id = 612;
    puppet.core = 0;
    puppet.pc = 4;
    first = fade_covers = true;
    expect(fade_in(&puppet, nullptr) == 6, "the scene detour preserves the native fade result");
    tick();
    ++generation;
    fade_covers = false;
    tick();
    expect(spoken_cues.size() == before_aborted, "a map transition discards a pending scene reveal");

    title = game::Id::FF6;
    const auto cue_for = [](std::wstring_view text) -> const Cue& {
        const auto found = std::find_if(cues.begin(), cues.end(), [&](const auto& cue) { return cue.text == text; });
        if (found == cues.end()) std::abort();
        return *found;
    };
    const auto select = [&](const Cue& cue) {
        observations.clear();
        delayed.clear();
        ++generation;
        title = cue.title;
        map_id = cue.map;
        scene = cue.script;
        puppet.id = cue.actor;
        const bool main_command = cue.trigger == CueTrigger::Flash || cue.trigger == CueTrigger::Shake ||
            cue.trigger == CueTrigger::FadeIn || cue.trigger == CueTrigger::ColorFade || cue.trigger == CueTrigger::ScreenEffect ||
            cue.trigger == CueTrigger::StartFlight || cue.trigger == CueTrigger::AssignMoveRoute ||
            cue.trigger == CueTrigger::ExecPuppet;
        puppet.core = main_command ? 0 : 1;
        puppet.pc = cue.instruction;
        displayed_art = cue.art.empty() ? L"fixture actor" : cue.art;
        displayed_pose = cue.pose;
        effect.position = {};
        show_sprite = cue.evidence == CueEvidence::SpriteShow;
        hide_with_fade = cue.text == L"Finale confrontation Tycoon drake shadow";
        actor_active = !show_sprite;
        effect.fade_status = 0;
        effect.alpha = actor_active ? 1.0f : 0.0f;
        fade_covers = cue.trigger == CueTrigger::FadeIn || cue.trigger == CueTrigger::ColorFade ||
            cue.trigger == CueTrigger::ScreenEffect || cue.evidence == CueEvidence::SpriteShow ||
            (cue.trigger == CueTrigger::StartFlight && cue.observe_seconds >= 1.0);
        gimmick = cue.trigger == CueTrigger::StartFlight || cue.trigger == CueTrigger::AssignMoveRoute;
        vehicle_id = cue.trigger == CueTrigger::StartFlight ? 7 : 0;
        placed_actor = cue.route_actor;
        ready_field = false;
        interpreter.working = true;
        drawn = false;
        advance_tile = cue.evidence != CueEvidence::TileFrame;
    };
    const auto invoke = [](const Cue& cue) {
        first = true;
        switch (cue.trigger) {
        case CueTrigger::FadeIn: return fade_in(&puppet, nullptr);
        case CueTrigger::Shake: return ffpr::dialogue::shake(&puppet, nullptr);
        case CueTrigger::ExecPuppet: return exec_puppet(&puppet, nullptr);
        case CueTrigger::Flash: return flash(&puppet, nullptr);
        case CueTrigger::ColorFade: return color_fade(&puppet, nullptr);
        case CueTrigger::ScreenEffect: return screen_effect(&puppet, nullptr);
        case CueTrigger::Show: return ffpr::dialogue::show(&puppet, nullptr);
        case CueTrigger::MoveBirdView: return move_bird_view(&puppet, nullptr);
        case CueTrigger::SetPos: return motion<CueTrigger::SetPos, native_set_pos>(&puppet, nullptr);
        case CueTrigger::Move: return motion<CueTrigger::Move, native_move>(&puppet, nullptr);
        case CueTrigger::MoveTo: return motion<CueTrigger::MoveTo, native_move_to>(&puppet, nullptr);
        case CueTrigger::Route: return motion<CueTrigger::Route, native_route>(&puppet, nullptr);
        case CueTrigger::Lerp: return motion<CueTrigger::Lerp, native_lerp>(&puppet, nullptr);
        case CueTrigger::CueAnim: return ffpr::dialogue::cue_anim(&puppet, nullptr);
        case CueTrigger::LookAt: return sprite_change<CueTrigger::LookAt, native_look_at>(&puppet, nullptr);
        case CueTrigger::Hide: return sprite_change<CueTrigger::Hide, native_hide>(&puppet, nullptr);
        case CueTrigger::StartFlight: return start_flight(&puppet, nullptr);
        case CueTrigger::AssignMoveRoute: return assign_move_route(&puppet, nullptr);
        default: return play_anim(&puppet, nullptr);
        }
    };
    {
        const auto& magicite = cue_for(L"Factory esper magicite cue");
        const auto& departure = cue_for(L"Factory Celes flash cue");
        const auto before = spoken_cues.size();
        select(magicite);
        puppet.pc = 23;
        expect(flash(&puppet, nullptr) == 6 && spoken_cues.size() == before,
               "the later Factory flash does not announce the esper transformation");
        puppet.pc = 8;
        first = true;
        expect(flash(&puppet, nullptr) == 6 && spoken_cues.size() == before + 1 &&
                   spoken_cues.back() == magicite.text,
               "the first Factory flash announces magicite without waiting for dialogue");
        first = true;
        flash(&puppet, nullptr);
        expect(spoken_cues.size() == before + 1, "the same Factory flash speaks once");

        select(departure);
        puppet.id = 9;
        invoke(departure);
        drawn = true;
        effect.position.x = 1;
        tick();
        expect(spoken_cues.size() == before + 1, "another puppet cannot start Celes's cue");
        puppet.id = -7;
        expect(invoke(departure) == 4, "the departure preserves the native movement result");
        tick();
        expect(spoken_cues.size() == before + 1, "the scheduled movement waits for displacement");
        drawn = false;
        effect.position.x = 2;
        tick();
        expect(spoken_cues.size() == before + 1, "hidden movement does not speak");
        drawn = true;
        tick();
        expect(spoken_cues.size() == before + 2 && spoken_cues.back() == departure.text,
               "Celes's cue speaks on the first drawn movement, before the next page");
        invoke(departure);
        tick();
        expect(spoken_cues.size() == before + 2, "the same departure speaks once");

        select(departure);
        invoke(departure);
        ++generation;
        drawn = true;
        effect.position.x = 1;
        tick();
        expect(spoken_cues.size() == before + 2, "leaving the event cancels the pending departure cue");
    }
    const auto& landscape = cue_for(L"Narshe prologue landscape cue");
    const auto& townspeople = cue_for(L"Narshe prologue townspeople cue");
    const auto& march = cue_for(L"Narshe prologue march cue");
    for (const auto mode : {std::optional<int>{1},std::optional<int>{}}) {
        attract = mode;
        const auto before = spoken_cues.size();
        for (const auto* cue : {&landscape,&townspeople,&march}) {
            select(*cue);
            invoke(*cue);
            drawn = true;
            effect.position.x = 1;
            fade_covers = false;
            tick();
        }
        expect(spoken_cues.size() == before, "attract mode and unknown opening state stay silent");
    }
    attract = 0;
    {
        struct FlightClock { float required = 41.f, elapsed = 0.f; } clock;
        blackjack_required_offset = offsetof(FlightClock, required);
        blackjack_elapsed_offset = offsetof(FlightClock, elapsed);
        native_blackjack_move = +[](void*, const void*) { ++forwarded; return true; };
        const auto& flight = cue_for(L"Opera description Blackjack flies over the green land");
        select(flight);
        const auto before = spoken_cues.size();
        invoke(flight);
        expect(blackjack_flight_generation == 0, "another vehicle cannot arm the Blackjack's flight");
        vehicle_id = 4;
        invoke(flight);
        expect(blackjack_flight_generation == generation, "the native automation command arms the Blackjack flight");
        clock.elapsed = 1.99f;
        blackjack_move(&clock, nullptr);
        expect(spoken_cues.size() == before, "flight cue waits for the native movement clock");
        for (const auto seconds : {2.04f,18.04f,34.04f}) {
            clock.elapsed = seconds;
            blackjack_move(&clock, nullptr);
            blackjack_move(&clock, nullptr);
        }
        expect(spoken_cues.size() == before + 3 && spoken_cues.back() == L"Opera description Blackjack continues toward the coast",
               "all three music-only cues fire once from their native flight positions");
        select(flight);
        vehicle_id = 4;
        invoke(flight);
        ++generation;
        clock.elapsed = 2.04f;
        blackjack_move(&clock, nullptr);
        expect(spoken_cues.size() == before + 3 && blackjack_flight_generation == 0,
               "an interrupted scene cannot play the flight cues");
    }
    std::ifstream catalog("data/ff6/mod_text.json", std::ios::binary);
    const std::string catalog_text{std::istreambuf_iterator<char>(catalog), {}};
    std::ifstream ff5_catalog("data/ff5/mod_text.json", std::ios::binary);
    const std::string ff5_catalog_text{std::istreambuf_iterator<char>(ff5_catalog), {}};
    std::ifstream common_catalog("data/common/mod_text.json", std::ios::binary);
    const std::string common_catalog_text{std::istreambuf_iterator<char>(common_catalog), {}};
    int opening_cues = 0;
    int opera_cues = 0;
    int sealed_gate_cues = 0;
    int palace_cues = 0;
    int albrook_cues = 0;
    int thamasa_inn_cues = 0;
    int thamasa_fire_cues = 0;
    int thamasa_rescue_cues = 0;
    int audited_scene_cues = 0;
    int opera_field_cues = 0;
    int camp_cues = 0;
    int train_cues = 0;
    int veldt_cues = 0;
    int reunion_cues = 0;
    int victory_cues = 0;
    constexpr std::wstring_view shards_key = L"Exdeath castle shards cue";
    constexpr std::wstring_view sphere_key = L"Rift final dark sphere cue";
    constexpr std::wstring_view trance_reveal_key = L"Terra esper form appears cue";
    struct ReplayGroup {
        std::wstring_view prefix;
        const char* scene;
        int expected;
        std::wstring_view script_prefix{};
        std::wstring_view extra_key{};
        int replayed = 0;
    };
    ReplayGroup ff5_groups[] = {
        {L"Ghido cave ", "Ghido pool, shore and audience", 23},
        {L"Moore fire ", "Moore fire", 15},
        {L"Guardian Tree ", "Guardian Tree", 60},
        {L"Castle Krile ", "Krile and the werewolves", 22},
        {L"Castle Gilgamesh ", "Gilgamesh field", 9},
        {L"Castle victory ", "Castle Exdeath victory", 29, {}, shards_key},
        {L"Tycoon ", "Tycoon banquet and departure", 44, L"sc_e_012"},
        {L"Boko reunion ", "Boko reunion", 22},
        {L"Death Valley ", "Death Valley", 57},
        {L"Merged Ghido ", "Ghido in the merged world", 65},
        {L"Merged Guardian Tree ", "merged-world Guardian Tree", 9},
        {L"Shifting Sands ", "Shifting Sands", 8},
        {L"Pyramid opening ", "Pyramid guardians and entrance", 14},
        {L"Pyramid tablet ", "Pyramid tablet aftermath", 29},
        {L"Lenna rescue ", "Lenna's rescue at the Guardian Tree", 42},
        {L"Airship recovery ", "airship recovery and Void cutaways", 47},
        {L"Gargoyle entrance ", "Gargoyle entrance encounters", 18},
        {L"Tome entrance ", "Tome and entrance seals", 29},
        {L"Istory Leviathan ", "Istory Falls tablet and Leviathan", 15},
        {L"Phoenix Tower ", "Phoenix Tower and flashbacks", 35},
        {L"Syldra farewell ", "Syldra at the Pirates' Hideout", 15},
        {L"Bahamut summit ", "Bahamut at North Mountain", 11},
        {L"Fork Tower ", "Fork Tower placement and first team", 29},
        {L"Catapult upgrade ", "Catapult rescue, upgrade and departure", 43},
        {L"Rift desert ", "Rift desert greeting", 9},
        {L"Rift roots ", "Rift Forest roots", 5},
        {L"Rift dungeon ", "Catastrophe in the dungeon", 8},
        {L"Rift Necrophobe ", "Necrophobe before battle and at the save point", 11},
        {L"Finale confrontation ", "Exdeath confrontation and battle approach", 103, {}, sphere_key},
        {L"Finale restoration ", "the restored world and all wind drake outcomes", 258, L"sc_e_0162"},
        {L"Epilogue memories ", "the later letter visits and first memories", 460, L"sc_e_0162"},
        {L"Epilogue recollections ", "the remaining memories and the return to Cid and Mid", 440, L"sc_e_0162"},
        {L"Epilogue reunion ", "the Guardian Tree reunion and the final memories", 285, L"sc_e_0162"},
        {L"Epilogue credits ", "the credit animations and closing screen", 9, L"sc_e_0162"},
        {L"Fleet deck ", "Xezat's fleet and the entrance to Barrier Tower", 51, {}},
        {L"Barrier Tower ", "the Barrier Tower antenna, escape and submarine", 65, {}},
        {L"Epilogue ", "the beginning of the letter and its first visits", 463, L"sc_e_0162"},
    };
    int esper_cues = 0, thamasa_peace_cues = 0, aftermath_cues = 0, departure_cues = 0, continent_flight_cues = 0;
    int continent_scene_cues = 0, solitary_departure_cues = 0;
    for (const auto& cue : cues) {
        const bool audited_scene_cue = cue.text == L"Lute slab disappears cue" ||
            cue.text == L"Deist mirror wyvern crosses landscape cue" || cue.text == L"Fire-Powered Ship door opens cue";
        const bool shared_departure_text = cue.text.starts_with(L"World of Ruin ") ||
            cue.text == L"Warring Triad flashes cue";
        const bool continent_scene = shared_departure_text ||
            (cue.text.starts_with(L"Floating Continent ") && !cue.text.starts_with(L"Floating Continent flight "));
        if (audited_scene_cue) {
            ++audited_scene_cues;
        } else if (cue.title == game::Id::FF5) {
            const auto group = std::find_if(std::begin(ff5_groups), std::end(ff5_groups), [&](const ReplayGroup& row) {
                return (cue.text.starts_with(row.prefix) || cue.text == row.extra_key) &&
                    cue.script.starts_with(row.script_prefix);
            });
            if (group == std::end(ff5_groups)) continue;
            ++group->replayed;
        } else if (cue.title == game::Id::FF6) {
            if (cue.text.starts_with(L"Sealed Gate ") || cue.text.starts_with(L"Blackjack after gate ")) ++sealed_gate_cues;
            else if (cue.text.starts_with(L"Palace ")) ++palace_cues;
            else if (cue.text.starts_with(L"Albrook ")) ++albrook_cues;
            else if (cue.text.starts_with(L"Thamasa inn ")) ++thamasa_inn_cues;
            else if (cue.text.starts_with(L"Thamasa fire ")) ++thamasa_fire_cues;
            else if (cue.text.starts_with(L"Thamasa rescue ")) ++thamasa_rescue_cues;
            else if (cue.text.starts_with(L"Esper Cave ")) ++esper_cues;
            else if (cue.text.starts_with(L"Thamasa peace ")) ++thamasa_peace_cues;
            else if (cue.text.starts_with(L"Thamasa aftermath ")) ++aftermath_cues;
            else if (cue.text.starts_with(L"Thamasa departure ")) ++departure_cues;
            else if (cue.text.starts_with(L"Floating Continent flight ")) ++continent_flight_cues;
            else if (continent_scene) ++continent_scene_cues;
            else if (cue.text.starts_with(L"Solitary Island ")) ++solitary_departure_cues;
            else if (cue.script == L"sc_e_0315" && cue.map == 112) ++opera_cues;
            else if (cue.text.starts_with(L"Opera description ") && cue.trigger != CueTrigger::StartFlight) ++opera_field_cues;
            else if (cue.text.starts_with(L"Phantom Train ")) ++train_cues;
            else if (cue.text.starts_with(L"Baren ") || cue.text.starts_with(L"Gau ") ||
                     cue.text.starts_with(L"Crescent ")) ++veldt_cues;
            else if (cue.text.starts_with(L"Narshe reunion ") ||
                     cue.text.starts_with(L"Narshe attack ")) ++reunion_cues;
            else if (cue.text.starts_with(L"Narshe victory ") ||
                     cue.text == trance_reveal_key) ++victory_cues;
            else if (cue.text.starts_with(L"Narshe ") || cue.text.starts_with(L"Figaro first audience ") ||
                     cue.text.starts_with(L"Figaro brothers ") || cue.text.starts_with(L"Figaro brother ") ||
                     cue.text.starts_with(L"Figaro Edgar ") || cue.text.starts_with(L"Figaro Kefka ") ||
                     cue.text.starts_with(L"Figaro fire ") || cue.text.starts_with(L"Kolts ") ||
                     cue.text.starts_with(L"Returners ") || cue.text.starts_with(L"Lethe ") ||
                     cue.text.starts_with(L"South Figaro ") || cue.text.starts_with(L"Imperial Camp ") ||
                     cue.text == L"Figaro priestess memory return cue") ++opening_cues;
            else continue;
            if (cue.text.starts_with(L"Imperial Camp ")) ++camp_cues;
        } else {
            continue;
        }
        const auto before = spoken_cues.size();
        select(cue);
        puppet.pc += 1000;
        invoke(cue);
        tick();
        expect(spoken_cues.size() == before, "an unrelated script instruction stays quiet");
        // The detour still calls native movement for an unrelated instruction.
        // Restore the starting pose so SetPos can produce a real displacement.
        effect.position = {};
        puppet.pc = cue.instruction;
        invoke(cue);
        const bool native_onset = cue.evidence == CueEvidence::NativeStart && cue.settle_seconds == 0 &&
            (cue.text.starts_with(L"Thamasa aftermath ") || cue.text.starts_with(L"Thamasa departure ") ||
             cue.text.starts_with(L"Solitary Island ") ||
             continent_scene);
        if (native_onset)
            expect(spoken_cues.size() == before + 1, "the visual cue speaks on the native clock");
        tick();
        if (!native_onset && cue.trigger != CueTrigger::Shake &&
            cue.trigger != CueTrigger::Flash && cue.trigger != CueTrigger::ExecPuppet)
            expect(spoken_cues.size() == before, "a covered, undrawn or unmoved visual stays quiet");
        if (!native_onset && requires_displacement(cue) && cue.trigger != CueTrigger::SetPos) {
            drawn = true;
            tick();
            expect(spoken_cues.size() == before, "actual movement is required for an on-screen motion cue");
            effect.position.x = 1;
        }
        if (cue.evidence == CueEvidence::TileFrame) ++effect.tile_frame;
        if (cue.evidence == CueEvidence::NativeStart) clock_seconds += cue.settle_seconds;
        drawn = true;
        fade_covers = false;
        if (cue.trigger == CueTrigger::Hide) {
            effect.alpha = 1;
            actor_active = true;
            effect.fade_status = 0;
        }
        if (cue.trigger == CueTrigger::ColorFade || cue.trigger == CueTrigger::ScreenEffect ||
            cue.trigger == CueTrigger::LookAt || cue.trigger == CueTrigger::Hide ||
            cue.evidence == CueEvidence::SpriteShow) invoke(cue);
        if (hide_with_fade)
            expect(effect.fade_status == 2 && actor_active && effect.alpha == 1,
                   "a fade begins while the fading sprite remains fully visible");
        if (cue.evidence == CueEvidence::FadeFinish) {
            const auto original = native_fade_in;
            native_fade_in = +[](void*, const void*) { ++forwarded; return 0; };
            first = false;
            expect(fade_in(&puppet, nullptr) == 0 && spoken_cues.size() == before + 1,
                   "the terminal fade speaks before its script can exit to player control");
            native_fade_in = original;
        }
        tick();
        const auto key = std::string(cue.text.begin(), cue.text.end());
        if (spoken_cues.size() != before + 1 || spoken_cues.back() != cue.text) {
            ++failures;
            std::printf("FAIL visible cue did not speak once: %s\n", key.c_str());
        }
        const auto after_first_cue = spoken_cues.size();
        invoke(cue);
        tick();
        if (spoken_cues.size() != after_first_cue) {
            ++failures;
            std::printf("FAIL another clock for %s spoke again\n", key.c_str());
        }

        const auto& text = audited_scene_cue || shared_departure_text ||
            cue.text == shards_key || cue.text == sphere_key || cue.text == trance_reveal_key ? common_catalog_text :
            (cue.title == game::Id::FF5 ? ff5_catalog_text : catalog_text);
        const size_t start = text.find("\"" + key + "\": {");
        const size_t end = text.find("\n  }",start);
        const auto row = start == std::string::npos ? std::string{} : text.substr(start,end-start);
        for (const auto* locale : {"en","ja","fr","it","de","es","ko","zht","zhc","ru","th","pt"}) {
            const std::string member = std::string("\"") + locale + "\": \"";
            const auto value = row.find(member);
            if (value != std::string::npos && row[value + member.size()] != '"') continue;
            ++failures;
            std::printf("FAIL scene cue %s has a missing or empty %s line\n", key.c_str(), locale);
        }
    }
    expect(opening_cues - camp_cues == 177, "the scene replay retains the earlier FFVI scenes");
    expect(camp_cues == 95, "the camp replay includes the Magitek theft and both Shadow variants");
    for (const auto& group : ff5_groups) {
        if (group.replayed == group.expected) continue;
        ++failures;
        std::printf("FAIL the %s scene has %d cues, expected %d\n", group.scene, group.replayed, group.expected);
    }
    expect(train_cues == 68, "the train scene replay covers the escape, detachment, Siegfried and post-battle farewell");
    expect(opera_cues == 14, "all Impresario scene actions use exact commands and visible motion or pose evidence");
    expect(sealed_gate_cues == 17, "the gate and Blackjack replay includes the chamber, flight, and crash aftermath");
    expect(palace_cues == 44, "Palace descriptions cover the audience, both dinner paths, sparring and the messenger");
    expect(albrook_cues == 48, "Albrook descriptions cover the overnight scene, departure, night on deck and disembarkation");
    expect(thamasa_inn_cues == 11, "Thamasa inn descriptions cover Strago's visit and the return to town");
    expect(thamasa_fire_cues == 12, "Thamasa fire descriptions cover the exterior through the party's entry");
    expect(thamasa_rescue_cues == 24, "Thamasa rescue descriptions cover the burning room and the recovery through handback");
    expect(esper_cues == 35, "Esper Cave replay covers the sightings, crossings, statue scene, battle and Esper meeting");
    expect(thamasa_peace_cues == 23, "Thamasa continuation replay covers Kefka's entrance, the magicite and the order to burn the town");
    expect(aftermath_cues == 10 && departure_cues == 9 && continent_flight_cues == 3,
           "the field replays cover the Thamasa square, Blackjack deck, island shot and approach flight");
    expect(continent_scene_cues == 83,
           "the summit, escape, airship, and island transition use native animation cues");
    expect(solitary_departure_cues == 20,
           "both raft departures and the shared crossing use native visual cues");
    {
        namespace fishing = ff6::cid_fishing;
        fishing::fFieldScript.off_ = offsetof(Interpreter, field);
        fishing::native_check_health = +[](void*, const void*) { return 0; };
        fishing::native_compare = +[](void*, const void*) { return cid_health > 255 ? 71 : 94; };
        title = game::Id::FF6;
        map_id = 191;
        scene = L"sc_e_0616";
        interpreter.field = true;
        ready_field = true;
        expect(fishing::can_offer_auto_success(), "Cid's unresolved island context offers the toggle");
        map_id = 180;
        expect(!fishing::can_offer_auto_success(), "other maps do not offer the toggle");
        map_id = 191;
        ready_field = false;
        gimmick = false;
        puppet.pc = 62;
        cid_health = 29;
        fishing::check_health(&puppet, nullptr);
        expect(fishing::compare_health(&puppet, nullptr) == 94 && cid_writes == 0,
               "auto-success off preserves the original health and outcome");
        cid_auto = true;
        fishing::check_health(&puppet, nullptr);
        puppet.pc = 60;
        expect(fishing::compare_health(&puppet, nullptr) == 94 && cid_writes == 0,
               "a preceding instruction cannot change Cid's health");
        puppet.pc = 62;
        expect(fishing::compare_health(&puppet, nullptr) == 71 && cid_health == 256 && cid_writes == 1,
               "the real health decision sees the recovery value after the native feeding bookkeeping");
        fishing::compare_health(&puppet, nullptr);
        expect(cid_writes == 1, "the write is consumed once");
        fishing::check_health(&puppet, nullptr);
        ++generation;
        cid_health = 29;
        expect(fishing::compare_health(&puppet, nullptr) == 94 && cid_writes == 1,
               "a different event cannot inherit a pending write");
        cid_eligible = false;
        fishing::check_health(&puppet, nullptr);
        fishing::compare_health(&puppet, nullptr);
        expect(cid_writes == 1, "a resolved fishing episode cannot be modified");
        cid_eligible = true;
        ready_field = true;
        map_id = 192;
        expect(!fishing::arm_contact(192,16), "no fast spawn cannot arm an automatic catch");
        fastest_spawned = true;
        expect(fishing::arm_contact(192,16) && fish_observer, "the active guide listens for the native catch window");
        fish_ready = true;
        fish_observer(&effect);
        tick();
        expect(catch_calls == 0, "a fish within range cannot act before the specific Autowalk leg begins");
        fish_ready = false;
        fishing_walk = true;
        fish_observer(&effect);
        tick();
        expect(catch_calls == 0 && fishing::contact_armed(), "the catch stays armed while the moving fish is out of reach");
        fish_ready = true;
        fish_observer(&effect);
        fish_ready = false;
        tick();
        expect(catch_calls == 0 && fishing::contact_armed(), "a fish that moves before Confirm is not caught from a stale observation");
        clock_seconds += .08;
        fish_ready = true;
        fish_observer(&effect);
        fishing_blocked = true;
        tick();
        expect(catch_calls == 0 && fishing::contact_armed(), "native event ownership delays the catch");
        fishing_blocked = false;
        fishing_accepts_confirm = false;
        fish_observer(&effect);
        tick();
        expect(catch_calls == 0 && fishing::contact_armed() && fishing_walk, "a native refusal keeps the fish walk armed");
        fishing_accepts_confirm = true;
        fish_observer(&effect);
        tick();
        expect(catch_calls == 0 && fishing_walk, "retry waits for the next bounded native Confirm opportunity");
        clock_seconds += .08;
        fish_observer(&effect);
        fish_observer(&effect);
        tick();
        expect(catch_calls == 1 && !fish_observer && !fishing_walk, "one accepted native Confirm catches once and ends the guide walk");
        fastest_caught = true;
        expect(!fishing::arm_contact(192,16), "a caught fish cannot be confirmed again");
        fastest_caught = false;
        expect(fishing::arm_contact(192,16), "a newly available fast fish can be caught later");
        fishing_walk = true;
        fish_observer(&effect);
        fishing::cancel_contact();
        tick();
        expect(catch_calls == 1 && !fish_observer, "closing the guide cancels a queued catch");
        fishing_walk = false;
        map_id = 191;
        fishing_target = 7;
        expect(!fishing::arm_contact(191,7), "Cid is only armed when feeding or rerolling is the actual fishing step");
        fastest_caught = true;
        expect(fishing::arm_contact(191,7) && fish_observer, "the ready cabin arms the exact living Cid contact");
        fish_observer(&effect);
        tick();
        expect(catch_calls == 1, "reaching Cid manually never opens his conversation");
        fishing_walk = true;
        auto queued = fish_observer;
        fish_observer(&effect);
        tick();
        expect(catch_calls == 2 && cid_dialogue && !fish_observer && !fishing_walk,
               "the Cid contact opens dialogue once and releases Autowalk");
        queued(&effect);
        tick();
        expect(!fishing::arm_contact(191,7) && catch_calls == 2,
               "a later observation or another guide request cannot advance Cid's dialogue");
        cid_dialogue = false;
        fastest_caught = false;
        fastest_spawned = false;
        expect(fishing::arm_contact(191,7), "a later no-spawn step can ask Cid to reroll");
        fishing::cancel_contact();
    }
    expect(audited_scene_cues == 3, "the replay includes the Lute slab, Deist flight, and Fire-Powered Ship door");
    expect(opera_field_cues == 22, "all new Opera field cues use native commands through the world-map arrival");
    expect(veldt_cues == 76, "the Veldt replay covers Baren Falls, Gau's introduction and recruitment, and the cave scenes");
    expect(reunion_cues == 38, "the Narshe replay covers the reunion, Imperial orders, climb, and attack");
    expect(victory_cues == 50, "the victory replay covers the cliffs, esper, Trance flight and Jun's House");

    {
        const auto& arrival = cue_for(L"Thamasa peace Kefka bounds in cue");
        select(arrival);
        const auto before = spoken_cues.size();
        fade_covers = true;
        expect(invoke(arrival) == 6 && spoken_cues.size() == before,
               "A covered track dispatch runs without announcing its animation");
        fade_covers = false;
        expect(invoke(arrival) == 6 && spoken_cues.size() == before + 1 && spoken_cues.back() == arrival.text,
               "The first uncovered track dispatch speaks immediately without a dialogue page or frame wait");
        invoke(arrival);
        expect(spoken_cues.size() == before + 1, "Waiting clocks cannot repeat an animation cue");
    }

    {
        const auto& sighting = cue_for(L"Esper Cave girl runs past cue");
        const auto before = spoken_cues.size();
        select(sighting);
        placed_actor = 20;
        expect(invoke(sighting) == 4, "the Relm route producer preserves the native result for another actor");
        tick();
        expect(spoken_cues.size() == before, "an unrelated field placement does not announce the sighting");
        placed_actor = sighting.route_actor;
        invoke(sighting);
        gimmick = false;
        ready_field = true;
        interpreter.working = false;
        effect.position.x = 1;
        drawn = true;
        fade_covers = true;
        tick();
        expect(spoken_cues.size() == before, "Relm's assigned route stays quiet behind a fade");
        fade_covers = false;
        tick();
        expect(spoken_cues.size() == before + 1 && spoken_cues.back() == sighting.text,
               "visible motion can outlive the short interpreter script on the same ready floor");

        select(sighting);
        invoke(sighting);
        ++session;
        effect.position.x = 1;
        drawn = true;
        tick();
        expect(spoken_cues.size() == before + 1, "a new game session cancels a pending sighting");
    }

    const auto& ascent = cue_for(L"Narshe victory Terra circles");
    select(ascent);
    const auto before_ascent = spoken_cues.size();
    drawn = true;
    vehicle_id = 4;
    expect(invoke(ascent) == 4, "the flight hook preserves the native command result");
    fade_covers = false;
    tick();
    expect(spoken_cues.size() == before_ascent, "the same flight instruction cannot narrate the Blackjack");
    select(ascent);
    invoke(ascent);
    ++generation;
    drawn = true;
    fade_covers = false;
    tick();
    expect(spoken_cues.size() == before_ascent, "leaving the Trance event cancels its covered reveal");
    select(ascent);
    gimmick = false;
    invoke(ascent);
    gimmick = true;
    drawn = true;
    fade_covers = false;
    tick();
    expect(spoken_cues.size() == before_ascent + 1 && spoken_cues.back() == ascent.text,
           "the visible first flight can begin in Event and finish its fade in Gimmick");

    int shared_rooms = 0;
    for (const auto& cue : cues) {
        if (cue.alternate_map <= 0) continue;
        ++shared_rooms;
        const auto before = spoken_cues.size();
        select(cue);
        map_id = 99;
        drawn = true;
        invoke(cue);
        effect.position.x = 1;
        tick();
        expect(spoken_cues.size() == before, "the same instruction and actor in an unrelated map stay quiet");

        select(cue);
        map_id = cue.alternate_map;
        drawn = true;
        invoke(cue);
        effect.position.x = 1;
        tick();
        expect(spoken_cues.size() == before + 1 && spoken_cues.back() == cue.text,
               "the verified shared room can speak at the same native instruction");
    }
    expect(shared_rooms == 12, "Narshe, South Figaro and Moore actions exercise their alternate native map IDs");

    const auto& esper_light = cue_for(L"Narshe light joins Terra and esper cue");
    const auto before_light = spoken_cues.size();
    select(esper_light);
    invoke(esper_light);
    for (int frame_number = 0; frame_number < 30; ++frame_number) {
        clock_seconds += 1.0 / 120;
        tick();
    }
    expect(spoken_cues.size() == before_light, "the first quarter second of the prefab contains no visible light");
    drawn = true;
    tick();
    expect(spoken_cues.size() == before_light + 1 && spoken_cues.back() == esper_light.text,
           "the first visible Esper particles speak after the old 16 frame window");

    const auto before_skip = spoken_cues.size();
    select(march);
    invoke(march);
    clock_seconds += 3.5;
    tick();
    expect(spoken_cues.size() == before_skip, "the Magitek march stays silent while its long fade is still covering it");
    ++generation;
    fade_covers = false;
    tick();
    expect(spoken_cues.size() == before_skip, "skipping the intro cancels a pending reveal");

    const auto& cliff = cue_for(L"Castle victory cliffside");
    const auto before_cliff = spoken_cues.size();
    select(cliff);
    invoke(cliff);
    for (int i = 0; i < 360; ++i) {
        clock_seconds += 1.0 / 60;
        tick();
    }
    expect(spoken_cues.size() == before_cliff, "the six-second castle fade keeps the ledge quiet while covered");
    fade_covers = false;
    tick();
    expect(spoken_cues.size() == before_cliff + 1 && spoken_cues.back() == cliff.text,
           "the ledge scene speaks after the native-length fade clears");

    const std::pair<CueTrigger, const ref::Method*> producers[] = {
        {CueTrigger::PlayAnim, &mPlayAnim}, {CueTrigger::Show, &mShow},
        {CueTrigger::MoveBirdView, &mMoveBirdView}, {CueTrigger::ColorFade, &mColorFade},
        {CueTrigger::SetPos, &mSetPos}, {CueTrigger::Move, &mMove},
        {CueTrigger::Lerp, &mLerp}, {CueTrigger::MoveTo, &mMoveTo}, {CueTrigger::Route, &mRoute},
        {CueTrigger::CueAnim, &mCueAnim}, {CueTrigger::Shake, &mShake},
        {CueTrigger::FadeIn, &mFadeIn}, {CueTrigger::Flash, &mFlash},
        {CueTrigger::ScreenEffect, &mScreenEffect},
        {CueTrigger::LookAt, &mLookAt}, {CueTrigger::Hide, &mHide},
        {CueTrigger::StartFlight, &mStartFlight},
        {CueTrigger::AssignMoveRoute, &mAssignMoveRoute},
        {CueTrigger::ExecPuppet, &mExecPuppet},
    };
    for (auto game_title : {game::Id::FF1, game::Id::FF2, game::Id::FF3, game::Id::FF4, game::Id::FF5, game::Id::FF6}) {
        title = game_title;
        attached_commands.clear();
        install_effect_cues();
        for (const auto& cue : cues) {
            if (cue.title != title) continue;
            const auto row = std::find_if(std::begin(producers), std::end(producers),
                [&](const auto& entry) { return entry.first == cue.trigger; });
            if (row != std::end(producers) &&
                std::find(attached_commands.begin(), attached_commands.end(), row->second) != attached_commands.end()) continue;
            ++failures;
            const auto key = std::string(cue.text.begin(), cue.text.end());
            std::printf("FAIL missing production hook for FF%d cue %s\n", static_cast<int>(title), key.c_str());
        }
    }

    std::printf("Scene phases: %d FFVI opening cues, %d Opera cues, %d train cues, %d Veldt cues, %d Narshe reunion cues, %d Narshe victory cues, %d Esper Cave cues, %d Thamasa confrontation cues",
                opening_cues, opera_cues, train_cues, veldt_cues, reunion_cues, victory_cues, esper_cues, thamasa_peace_cues);
    for (const auto& group : ff5_groups) std::printf(", %d %s cues", group.replayed, group.scene);
    std::printf(", %d failures\n", failures);
    return failures ? 1 : 0;
}
