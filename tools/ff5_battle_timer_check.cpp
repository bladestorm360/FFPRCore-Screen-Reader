// check-sources: text.cpp
// Runs the actual field and battle timer actions against native-shaped objects.
#include <cstddef>
#include <cstdio>
#include <map>
#include "../src/games/ff5/timers.cpp"
#include "../src/games/ff4/timers.cpp"
#include "../src/games/ff6/timers.cpp"

namespace fixture {
struct Widget {
    Widget* controller{};
    Widget* view{};
    Widget* minutes{};
    Widget* seconds{};
    Widget* group{};
    bool alive = true;
    bool shown = true;
    float alpha = 1.f;
    const wchar_t* value = L"";
};
struct Chord { input::Key key; input::Mod mod; };
struct GlobalTimer { bool shown = true; };
struct TimerManager { GlobalTimer* global{}; };
Widget manager, timer, view, minutes, seconds, group, field_timer, field_digits;
Widget field_manager, field_screen, field_view, field_minutes, field_seconds, field_group;
GlobalTimer global_clock;
TimerManager clock_manager{&global_clock};
Widget* instance = &manager;
bool ready = false, in_battle = false, menu_open = false, field_timer_visible = false;
int singleton_reads = 0, field_scans = 0, speech_count = 0;
std::wstring spoken;
std::map<std::string, actions::Fn> handlers;
std::map<std::string, Chord> chords;
float alpha(void* self, const void*) { return static_cast<Widget*>(self)->alpha; }
}

namespace ref {
Class::Class(const char* n, const char* type, uint8_t g, const char* lib)
    : ns(n), name(type), games(g), assembly(lib) {}
il2cpp::Class* Class::get() { return reinterpret_cast<il2cpp::Class*>(this); }
bool Class::is(void* ptr)
{
    const std::string_view type(name);
    if (type == "ScreenTimerManager") return ptr == &fixture::field_manager;
    if (type == "TimerInstanceManager") return ptr == &fixture::clock_manager;
    if (type == "GrobalTimer") return ptr == &fixture::global_clock;
    return ptr == &fixture::manager;
}
Field::Field(Class& c, const char* n, const char* a) : cls(c), name(n), alt(a) {}
int32_t Field::get()
{
    using fixture::Widget;
    const std::string_view n(name);
    if (n == "timerController") return offsetof(Widget, controller);
    if (n == "view") return offsetof(Widget, view);
    if (n == "canvasGroup") return offsetof(Widget, group);
    if (n == "playTimeMinuteText") return offsetof(Widget, minutes);
    if (n == "playTimeSecondText") return offsetof(Widget, seconds);
    if (n == "keyText") return offsetof(Widget, minutes);
    if (n == "touchText") return offsetof(Widget, seconds);
    if (n == "<GrobalTimer>k__BackingField") return offsetof(fixture::TimerManager, global);
    if (n == "<IsDisplayUI>k__BackingField") return offsetof(fixture::GlobalTimer, shown);
    return -1;
}
Method::Method(Class& c, const char* n, int args) : cls(c), name(n), argc(args) {}
il2cpp::Method* Method::get() { return nullptr; }
void* Method::ptr() { return std::string_view(name) == "get_alpha" ? reinterpret_cast<void*>(&fixture::alpha) : nullptr; }
void call_failed_note(const char*) {}
}
namespace il2cpp {
int parent_slot, field_parent_slot;
Class* class_parent(Class* cls)
{
    if (cls == ffpr::ff6::kFieldScreenTimerManager.get()) return reinterpret_cast<Class*>(&field_parent_slot);
    return cls == ffpr::battle_timer::kBattleTimerManager.get() ? reinterpret_cast<Class*>(&parent_slot) : nullptr;
}
void* read_static_ptr(Class* cls, const char* name)
{
    ++fixture::singleton_reads;
    if (std::string_view(name) != "instance") return nullptr;
    if (cls == ffpr::ff6::kTimerManager.get()) return &fixture::clock_manager;
    if (cls == reinterpret_cast<Class*>(&field_parent_slot)) return &fixture::field_manager;
    return cls == reinterpret_cast<Class*>(&parent_slot) ? fixture::instance : nullptr;
}
}
namespace unity {
bool alive(void* widget) { return widget && static_cast<fixture::Widget*>(widget)->alive; }
bool active_in_hierarchy(void* widget) { return alive(widget) && static_cast<fixture::Widget*>(widget)->shown; }
std::wstring ui_text(void* widget) { return active_in_hierarchy(widget) ? static_cast<fixture::Widget*>(widget)->value : L""; }
}
namespace displayed {
bool container_visible(void* widget) { return unity::active_in_hierarchy(widget); }
std::wstring text(void* widget) { return container_visible(widget) ? static_cast<fixture::Widget*>(widget)->value : L""; }
}
namespace ffpr {
void say(std::wstring_view value, bool) { ++fixture::speech_count; fixture::spoken = value; }
}
namespace ffpr::ff5 { std::wstring text_of(void* widget) { return unity::ui_text(widget); } }
namespace field::cache {
std::vector<void*> get_all(ref::Class& type) {
    ++fixture::field_scans;
    if(fixture::field_timer_visible && std::string_view(type.name)=="FieldGrobalTimer")
        return {&fixture::field_timer};
    return {};
}
}
namespace field::map_state { std::optional<int> scenario_flag(int) { return {}; } }
namespace field { int current_map_id() { return 0; } }
namespace ffpr::battle {
bool battle_presentation_ready() { return fixture::ready; }
bool in_battle() { return fixture::in_battle; }
}
namespace ui::mod_menu { bool is_open() { return fixture::menu_open; } }
namespace core { Install::Install(const char* n, int (*f)(), int o, uint8_t g) : name(n), fn(f), order(o), games(g) {} }
namespace actions { void define(const char* name, Fn fn) { fixture::handlers.emplace(name, std::move(fn)); } }
namespace queries {
void define(const char*, std::function<bool()>) {}
bool is(const char*) { return false; }
}
namespace input {
void add_binding(Key key, Mod mod, Context, const char* action, const char*)
{
    fixture::chords.emplace(action, fixture::Chord{key, mod});
}
}
namespace hooks {
int native_timer_dispatches=0, received_state=-1;
struct TrapCycle {
    int expires_in=4, triggered=0, cleaned_up=0;
    bool pending=false, callback_queued=false, arm=true;

    void update(int state) {
        if (state==12&&arm) { pending=true;arm=false; }
        if (state==3&&pending&&--expires_in==0) {
            pending=false;
            callback_queued=true;
            ++triggered;
        }
        if (state==12&&callback_queued) { callback_queued=false;++cleaned_up; }
    }
};
TrapCycle* trap_cycle=nullptr;
void timer_original(void*,int32_t state,const void*) {
    ++native_timer_dispatches;
    received_state=state;
    if (trap_cycle)trap_cycle->update(state);
}
bool attach_raw(ref::Method& method, void*, void** original) {
    if (std::string_view(method.name)!="UpdateTimer") std::abort();
    *original=reinterpret_cast<void*>(&timer_original);
    return true;
}
void note_fault(const char*) {}
}
namespace modtext {
std::wstring T(std::wstring_view key) { return std::wstring(key); }
std::wstring TF(std::wstring_view key, std::initializer_list<std::wstring>) { return std::wstring(key); }
}
namespace log_ { void write(const char*, ...) {} }

int main()
{
    using namespace fixture;
    int checks = 0, failures = 0;
    const auto check = [&](bool ok, const char* description) {
        ++checks;
        if (!ok) { ++failures; std::printf("FAIL: %s\n", description); }
    };
    const auto check_field_reader=[&](int (*install)(),int expected_hooks,bool has_battle_timer) {
        handlers.clear();
        chords.clear();
        check(install()==expected_hooks,"timer readout installs with the expected native owner");
        const auto& field_chord=chords.at("TimerHelper.AnnounceActiveTimers");
        check(field_chord.key==input::Key::T&&field_chord.mod==input::Mod::None,"plain T reads active timers");
        check(chords.size()==size_t(1+has_battle_timer)&&handlers.size()==chords.size(),
              "the timer owner only registers timer readout actions");
        field_timer.minutes=&field_digits;
        field_digits.value=L"01:23";
        field_timer_visible=true;
        handlers.at("TimerHelper.AnnounceActiveTimers")();
        check(spoken==L"1 minute 23 seconds","T reads the visible countdown in minutes and seconds");
        field_timer_visible=false;
        field_scans=0;
    };
    check_field_reader(ffpr::ff4::install,0,false);
    field_manager.controller = &field_screen;
    field_screen.view = &field_view;
    field_view.minutes = &field_minutes;
    field_view.seconds = &field_seconds;
    field_view.group = &field_group;
    field_minutes.value = L"01";
    field_seconds.value = L"23";
    check_field_reader(ffpr::ff6::install,0,true);
    const auto ff6_t = handlers.at("TimerHelper.AnnounceActiveTimers");
    const auto ff6_battle_timer = handlers.at("TimerHelper.AnnounceBattleTimer");
    clock_manager.global = nullptr;
    ff6_t();
    check(spoken == L"No active timers", "removed native timer silences retained field digits");
    clock_manager.global = &global_clock;
    global_clock.shown = false;
    ff6_t();
    check(spoken == L"No active timers", "the native timer can be active without displaying a countdown");
    global_clock.shown = true;
    singleton_reads = 0;
    check(chords.at("TimerHelper.AnnounceBattleTimer").mod == input::Mod::Ctrl, "FFVI binds Ctrl+T in battle");
    check_field_reader(ffpr::ff5::install,1,true);
    const auto& chord = chords.at("TimerHelper.AnnounceBattleTimer");
    check(chord.key == input::Key::T && chord.mod == input::Mod::Ctrl, "battle timer uses Ctrl+T");
    const auto native_state=[&](int state,int expected,const char* description) {
        const auto before=hooks::native_timer_dispatches;
        ffpr::ff5::d_update_timers(nullptr,state,nullptr);
        check(hooks::received_state==expected&&hooks::native_timer_dispatches==before+1,description);
    };
    native_state(3,3,"normal play forwards the unchanged state to the timer owner once");
    menu_open=true;
    for(const int state:{3,4,13})native_state(state,5,"the mod menu uses the game's timer pause state");
    for(const int state:{0,1,2,5,9,12})
        native_state(state,state,"native startup, transition and script retain their timer state");
    menu_open=false;
    native_state(3,3,"closing the mod menu resumes the original timer state");

    // One-shot callback fixture, using a gameplay-only timer followed by
    // native Event cleanup. Include the existing mod menu's pause behavior.
    for(const bool open_menu:{false,true}) {
        hooks::TrapCycle trap;
        hooks::trap_cycle=&trap;
        menu_open=open_menu;
        const auto advance=[](int state){ffpr::ff5::d_update_timers(nullptr,state,nullptr);};
        advance(12);
        if(open_menu) {
            for(int i=0;i<8;++i)advance(3);
            check(trap.expires_in==4&&trap.pending,"scripted setup runs and its field clock stays paused");
            menu_open=false;
        }
        for(int i=0;i<4;++i)advance(3);
        menu_open=open_menu;
        advance(12);
        menu_open=false;
        for(int i=0;i<10;++i)advance(3);
        advance(12);
        check(trap.triggered==1&&trap.cleaned_up==1&&!trap.pending&&!trap.callback_queued,
              "one-shot trap and its cleanup each run once across normal play and a mod menu visit");
        hooks::trap_cycle=nullptr;
    }

    auto read_timer = handlers.at("TimerHelper.AnnounceBattleTimer");
    const int speech_before_battle=speech_count;
    read_timer();
    check(singleton_reads == 0 && speech_count == speech_before_battle, "no native read or speech before battle is ready");
    ready = true;
    const std::wstring hidden = L"No battle timer displayed";
    instance = nullptr;
    read_timer();
    check(spoken == hidden, "missing native owner stays absent");
    instance = &manager;
    manager.controller = &timer;
    timer.view = &view;
    view.minutes = &minutes;
    view.seconds = &seconds;
    view.group = &group;
    minutes.value = L"01";
    seconds.value = L"47";
    read_timer();
    check(spoken == L"1 minute 47 seconds" && field_scans == 0, "read only the visible battle digits");
    seconds.value = L"46";
    read_timer();
    check(spoken == L"1 minute 46 seconds", "each request reads the current display");
    ff6_battle_timer();
    check(spoken == L"1 minute 46 seconds" && field_scans == 0, "FFVI Ctrl+T reads the displayed battle timer");
    in_battle = true;
    ff6_t();
    check(spoken == L"1 minute 46 seconds", "FFVI reads only the battle screen while the field retains different digits");
    clock_manager.global = nullptr;
    ff6_battle_timer();
    check(spoken == hidden, "a removed native timer silences retained battle digits");
    clock_manager.global = &global_clock;
    ready = false;
    const int before_unready = speech_count;
    ff6_t();
    check(speech_count == before_unready, "battle startup cannot expose stale digits from the previous field");
    ready = true;
    in_battle = false;
    timer.shown = false;
    read_timer();
    check(spoken == hidden, "hidden timer controller suppresses its old text");
    ff6_battle_timer();
    check(spoken == hidden, "FFVI Ctrl+T suppresses hidden countdowns");
    timer.shown = true;
    group.alpha = 0.f;
    read_timer();
    check(spoken == hidden, "faded canvas suppresses its old text");
    group.alpha = 1.f;
    seconds.shown = false;
    read_timer();
    check(spoken == hidden, "partial display is not read");
    seconds.shown = true;
    seconds.value = L"60";
    read_timer();
    check(spoken == hidden, "malformed seconds are not read");
    seconds.value = L"00";
    minutes.value = L"00";
    read_timer();
    check(spoken == L"0 seconds", "visible zero is read");
    manager.alive = false;
    read_timer();
    check(spoken == hidden && field_scans == 0, "destroyed owner cannot fall back to a field timer");
    std::printf("FFV battle timer: %d checks, %d failures.\n", checks, failures);
    return failures ? 1 : 0;
}
