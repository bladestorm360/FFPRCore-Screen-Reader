// check-sources: text.cpp
// Runs the native Slots detours using rotating reel, callback and menu fixtures.
#include "../src/games/ff6/battle_slots.cpp"
#include <cstdio>
#include <cstdlib>

namespace fixture {
using namespace ffpr::ff6::slots;
struct View { unity::Vec3* position; };
struct Piece { View* view; int symbol; };
struct List { uint64_t pad[2]{}; void* items; int count; };
struct Designs { uint64_t pad[4]{}; std::array<int, 6> values{0,1,2,3,4,5}; };
struct Reel { List* contents; float line; List* designs; };
struct Controller {
    Reel* reels[3];
    int stage = 1;
    int first = 0, second = 0;
    void* action = nullptr;
};
bool ready = true, visible = true, focused = true, timing_enabled = false, automatic = false, sound_on = true;
double time = 0;
int native_inputs = 0, native_stops = 0, timing_cues = 0, forced_symbol = -1;
std::function<void(int)> choose;
std::vector<std::wstring> options, spoken_lines;

int native_stop(void*, bool hit, int pattern, bool, const void*)
{
    ++native_stops;
    forced_symbol = hit ? pattern : -1;
    return pattern;
}
void native_confirm(void* receiver, const void*)
{
    auto* controller = static_cast<Controller*>(receiver);
    const int index = controller->stage - 1;
    const auto result = stop(controller->reels[index], false, 0, false, nullptr);
    if (index == 0) controller->first = result;
    if (index == 1) controller->second = result;
    ++controller->stage;
}
void native_show(void*, void*, void*, const void*) {}
void native_close(void*, const void*) {}
void native_input(void*, const void*) { ++native_inputs; }
}

namespace core {
Install::Install(const char* n, int (*f)(), int o, uint8_t g) : name(n), fn(f), order(o), games(g) {}
}
namespace ref {
Class::Class(const char* n, const char* k, uint8_t g, const char* a) : ns(n), name(k), games(g), assembly(a) {}
Field::Field(Class& c, const char* n, const char* a) : cls(c), name(n), alt(a) {}
Method::Method(Class& c, const char* n, int a) : cls(c), name(n), argc(a) {}
int32_t Field::get() { return off_; }
il2cpp::Method* Method::get() { return nullptr; }
void* Method::ptr() { return reinterpret_cast<void*>(&fixture::native_confirm); }
void call_failed_note(const char*) { std::abort(); }
}
namespace frame {
bool on_main_thread() { return true; }
double now() { return fixture::time; }
}
namespace hooks {
bool attach_raw(ref::Method&, void*, void**) { return true; }
void note_fault(const char*) { std::abort(); }
}
namespace events { void on(Kind, std::function<void()>) {} }
namespace input {
bool game_window_focused() { return fixture::focused; }
bool suppress_game_input() { return false; }
}
namespace settings {
bool get_bool(const char* key, bool)
{
    return std::string_view(key) == ffpr::ff6::slots::automatic_setting ? fixture::automatic : fixture::timing_enabled;
}
}
namespace displayed { bool container_visible(void*) { return fixture::visible; } }
namespace ffpr::battle { bool battle_presentation_ready() { return fixture::ready; } }
namespace ffpr::status { std::wstring game_message(const std::wstring& key, bool) { return L"Name " + key; } }
namespace modtext { std::wstring T(std::wstring_view key) { return std::wstring(key); } }
namespace ffpr { void say(std::wstring_view text, bool) { fixture::spoken_lines.emplace_back(text); } }
namespace sound {
bool play_timing_cue() { if (fixture::sound_on) ++fixture::timing_cues; return fixture::sound_on; }
}
namespace ui {
bool any_modal_open() { return bool(fixture::choose); }
int state_tag(void* owner, ref::Field&) { return static_cast<fixture::Controller*>(owner)->stage; }
namespace mod_menu {
bool open_choices(std::wstring, std::vector<std::wstring> options, std::function<void(int)> choose)
{
    fixture::options = std::move(options);
    fixture::choose = std::move(choose);
    return true;
}
void dismiss_choices() { fixture::choose = {}; }
}
}
namespace unity {
int list_count(void* list) { return list ? static_cast<fixture::List*>(list)->count : 0; }
void* list_at(void* list, int index) { return static_cast<void**>(static_cast<fixture::List*>(list)->items)[index]; }
int array_length(void*) { return 6; }
Vec3 local_position(void* transform) { return *static_cast<Vec3*>(transform); }
}

int main()
{
    using namespace fixture;
    using namespace ffpr::ff6::slots;
    first_reel.off_ = offsetof(Controller, reels);
    second_reel.off_ = first_reel.off_ + sizeof(void*);
    third_reel.off_ = second_reel.off_ + sizeof(void*);
    confirm_action.off_ = offsetof(Controller, action);
    first_result.off_ = offsetof(Controller, first);
    second_result.off_ = offsetof(Controller, second);
    content_list.off_ = offsetof(Reel, contents);
    stop_y.off_ = offsetof(Reel, line);
    design_list.off_ = offsetof(Reel, designs);
    content_view.off_ = offsetof(Piece, view);
    design.off_ = offsetof(Piece, symbol);
    rect.off_ = offsetof(View, position);
    original_show = native_show;
    original_close = native_close;
    original_input = native_input;
    original_stop = native_stop;
    attached = true;

    Designs names;
    List patterns{{}, &names, 6};
    unity::Vec3 positions[]{{0, 4, 0}, {0, -1, 0}, {0, 1, 0}, {0, 2, 0}, {0, 3, 0}, {0, 6, 0}};
    View views[]{{positions}, {positions + 1}, {positions + 2}, {positions + 3}, {positions + 4}, {positions + 5}};
    Piece pieces[]{{views, 2}, {views + 1, 4}, {views + 2, 0}, {views + 3, 3}, {views + 4, 1}, {views + 5, 5}};
    void* objects[]{pieces, pieces + 1, pieces + 2, pieces + 3, pieces + 4, pieces + 5};
    List list{{}, objects, 6};
    Reel reel_data[]{{&list, 0, &patterns}, {&list, 0, &patterns}, {&list, 0, &patterns}};
    Controller controller{{&reel_data[0], &reel_data[1], &reel_data[2]}};
    controller.action = &controller;
    int failures = 0;
    const auto require = [&](bool expected, const char* message) {
        if (!expected) { ++failures; std::printf("FAIL %s\n", message); }
    };
    show(&controller, nullptr, nullptr, nullptr);
    update_input(&controller, nullptr);
    require(native_inputs == 1 && !choose && timing_cues == 0, "both assists default to native input");

    timing_enabled = true;
    update_input(&controller, nullptr);
    require(timing_cues == 0, "an eligible symbol behind a different next stop gives no early cue");
    pieces[2].symbol = int(Bahamut);
    update_input(&controller, nullptr);
    update_input(&controller, nullptr);
    require(timing_cues == 1 && native_inputs == 4, "a first-reel opportunity cues once without taking input");
    controller.stage = 2;
    controller.first = int(Diamond);
    update_input(&controller, nullptr);
    require(timing_cues == 1, "the next reel needs to match the actual first stop");
    sound_on = false;
    pieces[2].symbol = int(Diamond);
    update_input(&controller, nullptr);
    require(!spoken_lines.empty() && spoken_lines.back() == L"Go now.", "manual timing has a speech fallback");
    controller.stage = 3;
    controller.second = int(Seven);
    update_input(&controller, nullptr);
    require(spoken_lines.size() == 1, "two incompatible stops offer no matching third stop");
    close(&controller, nullptr);

    automatic = true;
    timing_enabled = false;
    controller.stage = 1;
    show(&controller, nullptr, nullptr, nullptr);
    update_input(&controller, nullptr);
    require(choose && options.size() == 7 && native_stops == 0, "opening Slots offers named outcomes before any stop");
    auto selected = std::move(choose);
    selected(5);
    positions[5].y = -2;
    update_input(&controller, nullptr);
    require(native_stops == 0, "automatic matching keeps the reel moving until the requested symbol can land");
    positions[5].y = 0.5f;
    for (int i = 0; i < 3; ++i) update_input(&controller, nullptr);
    require(native_stops == 3 && forced_symbol == int(Seven) && controller.stage == 4 &&
            controller.first == int(Seven) && controller.second == int(Seven),
            "all three native stops land the selected symbols in order");
    require(!spoken_lines.empty() && spoken_lines.back() == L"Slots matched. Press Confirm.",
            "the native outcome remains ready for Confirm");

    close(&controller, nullptr);
    controller.stage = 1;
    show(&controller, nullptr, nullptr, nullptr);
    update_input(&controller, nullptr);
    selected = std::move(choose);
    selected(6);
    for (int i = 0; i < 3; ++i) update_input(&controller, nullptr);
    require(native_stops == 6 && controller.first == int(Diamond) && controller.second == int(Chocobo) &&
            forced_symbol == int(Bar), "Mysidian Rabbit uses its mixed reel result");

    close(&controller, nullptr);
    controller.stage = 1;
    show(&controller, nullptr, nullptr, nullptr);
    update_input(&controller, nullptr);
    selected = std::move(choose);
    selected(5);
    controller.stage = 2;
    controller.first = int(Diamond);
    update_input(&controller, nullptr);
    require(native_stops == 6 && spoken_lines.back() == L"Automatic matching unavailable.",
            "a conflicting native stop cannot be reported as a successful match");

    close(&controller, nullptr);
    controller.stage = 1;
    show(&controller, nullptr, nullptr, nullptr);
    ready = false;
    update_input(&controller, nullptr);
    require(!choose && native_stops == 6, "battle loading does not open the chooser or stop a reel");
    ready = true;
    update_input(&controller, nullptr);
    selected = std::move(choose);
    close(&controller, nullptr);
    selected(5);
    update_input(&controller, nullptr);
    require(!choose && native_stops == 6, "a retired chooser cannot stop a reel");
    std::printf("FFVI Slots choice, native match and manual timing: %d failures\n", failures);
    return failures ? 1 : 0;
}
