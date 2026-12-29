// check-sources: input/bindings.cpp text.cpp
// Actual modal producers, front end, worker queue and Prism adapter; fake SDK only.
#include <windows.h>
#include "bindings_keys_fixture.h"
#include <cstdio>
#include <cstring>
#include <thread>
#include <chrono>
#include <cstdarg>
#include <unordered_map>
#include <utility>
#include "../src/core/say.cpp"
#include "../src/core/speech.cpp"
#include "../src/core/ui/text_input.cpp"
#include "../src/core/ui/confirmation_dialog.cpp"
#include "../src/core/ui/initial_speech.h"
#include "../src/core/battle/battle_message_line.h"
#include "../src/core/dialogue/scroll_message.cpp"
namespace unity {
template<> int32_t list_value<int32_t>(void* value, int index) {
    return (*static_cast<std::vector<int32_t>*>(value))[index];
}
}
#define install install_message_fixture
#define s_install message_installation_fixture
#include "../src/core/dialogue/message_window.cpp"
#undef s_install
#undef install
#define install install_popup_fixture
#define s_install popup_installation_fixture
#include "../src/core/dialogue/popup.cpp"
#undef s_install
#undef install
#define install install_choice_fixture
#define s_install choice_installation_fixture
#include "../src/core/dialogue/message_choice.cpp"
#undef s_install
#undef install
namespace fixture {
struct Output { std::string text; bool interrupt; double at; };
std::vector<Output> output;
struct Trace { std::string feature; double request, queue, age, sdk; int result; };
std::vector<Trace> timing;
uint64_t tick = 0;
int pressed = 0, delayed = 0;
bool game_speech = true;
HANDLE entered = nullptr, release = nullptr;
std::atomic<bool> block{false};
using StoryLines = std::vector<std::wstring>;
struct StoryData { StoryLines* messages = nullptr; };
struct StoryWindow { StoryData data; StoryData* execution = &data; int index = 0; };
struct DialogueWindow {
    StoryLines* lines = nullptr;
    void* page_breaks = nullptr;
    std::wstring* speaker = nullptr;
    int page = 0;
};
std::wstring dialogue_cue;
game::Id game_id = game::Id::FF4;
struct ChoiceWindow {int* cursor; std::vector<std::wstring>* rows; bool visible = true;};
struct OperaChoiceManager {void* active = nullptr; void* opera = nullptr; bool open = false;} opera_choice;
void (*native_opera_open)(void*, void*, const void*) = nullptr;
void (*native_multiple_show)(void*, const void*) = nullptr;
StoryLines opera_rows(9); // The shipped prefab has nine row widgets.
std::wstring native_lyric_heading;
void multiple_show(void* self,const void*) {*static_cast<ChoiceWindow*>(self)->cursor = 0;}
void select_show(void* self,int32_t index,const void*) {*static_cast<ChoiceWindow*>(self)->cursor = index;}
void choice_enable(void*,bool,const void*) {}
void choice_close(void*,const void*) {}
void play_opera(void* self, void* rows, const void*) {
    auto& manager = *static_cast<OperaChoiceManager*>(self);
    if (!manager.opera) return;
    auto& widget = *static_cast<ChoiceWindow*>(manager.opera);
    manager.active = &widget;
    manager.open = true;
    const auto& values = *static_cast<const StoryLines*>(rows);
    std::fill(opera_rows.begin(), opera_rows.end(), std::wstring{});
    std::copy(values.begin(), values.end(), opera_rows.begin());
    widget.rows = &opera_rows;
}
struct PopupCommand { std::wstring* text = nullptr; };
struct PopupWindow {
    int* cursor = nullptr;
    std::vector<PopupCommand*>* commands = nullptr;
    std::vector<void*> texts;
    std::wstring* description = nullptr;
};
struct GameOverView { PopupWindow* load = nullptr; };
struct GameOverController { GameOverView* view = nullptr; };
const char* naming_popup = nullptr;
std::vector<PopupCommand*>* command_list = nullptr;
frame::Step popup_ready;
std::string popup_label;
bool popup_active = false;
std::function<void()> clear_story;
void story_set(void* window, void* lines, uint32_t, float, float, float, const void*) {
    auto& owner = *static_cast<StoryWindow*>(window);
    owner.data.messages = static_cast<StoryLines*>(lines);
    owner.index = 0;
}
void story_play(void*, const void*) {}
double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
PrismConfig config() { return {}; }
PrismContext* init(PrismConfig*) { return reinterpret_cast<PrismContext*>(1); }
void shutdown(PrismContext*) {}
PrismBackend* acquire(PrismContext*) { return reinterpret_cast<PrismBackend*>(2); }
PrismError initialize(PrismBackend*) { return PRISM_OK; }
const char* name(PrismBackend*) { return "Fixture"; }
uint64_t features(PrismBackend*) { return PRISM_BACKEND_SUPPORTS_SPEAK | PRISM_BACKEND_SUPPORTS_OUTPUT; }
PrismError speak(PrismBackend*, const char* text, bool interrupt) {
    if (block.exchange(false)) { SetEvent(entered); WaitForSingleObject(release, 2000); }
    output.push_back({text, interrupt, now()}); return PRISM_OK;
}
PrismError braille(PrismBackend*, const char*) { return PRISM_OK; }
PrismError stop(PrismBackend*) { return PRISM_OK; }
void free(PrismBackend*) {}
const char* error(PrismError) { return "fixture"; }
const char* version() { return "0.18.3"; }
speech::prism::Api api() {
    speech::prism::Api result;
    result.config_init=config; result.init=init; result.shutdown=shutdown; result.registry_acquire_best=acquire;
    result.backend_initialize=initialize; result.backend_name=name; result.backend_get_features=features;
    result.backend_output=speak; result.backend_speak=speak; result.backend_braille=braille; result.backend_stop=stop;
    result.backend_free=free; result.error_string=error; result.version_string=version; return result;
}
void consume() {
    g_backend.load(api());
    speech::drain_backend();
    g_backend.close();
}
void drain() { std::thread worker(&consume); worker.join(); }
}
namespace core { Install::Install(const char* n, int (*f)(), int o, uint8_t g) : name(n), fn(f), order(o), games(g) {} }
namespace actions { void define(const char*, Fn) {} bool defined(const char*) { return false; } bool run(const char*) { return false; } }
namespace queries { void define(const char*, std::function<bool()>) {} std::wstring text(const char*) { return {}; } }
namespace ffpr::dialogue {
std::wstring action_cue_at_dialogue() { return fixture::dialogue_cue; }
std::wstring field_leader_speaker_name() { return {}; }
bool opera_lyric_heading(void*) { return false; }
std::wstring opera_lyric_heading_text() { return fixture::native_lyric_heading; }
std::wstring action_cue_at_scroll(int, float, int) { return {}; }
std::wstring action_cue_at_fade(int) { return {}; }
}
namespace log_ {
void write(const char* format, ...) {
    if (std::strncmp(format,"[SpeechTiming]",14)!=0) return;
    va_list args; va_start(args,format);
    fixture::Trace trace; trace.feature=va_arg(args,const char*);
    (void)va_arg(args,unsigned long long);
    trace.request=va_arg(args,double); trace.queue=va_arg(args,double);
    trace.age=va_arg(args,double); trace.sdk=va_arg(args,double); trace.result=va_arg(args,int);
    fixture::timing.push_back(std::move(trace)); va_end(args);
}
void writeW(const wchar_t*, const wchar_t*) {}
}
namespace settings {
int get_int(const char*,int d){return d;}void set_int(const char*,int){}
bool get_bool(const char* key, bool def) { return std::strcmp(key, "SpeechEnabled") == 0 ? fixture::game_speech : def; }
void save_pending() {}
}
namespace frame {
uint64_t count() { return fixture::tick; }
bool on_main_thread() { return true; }
void cancel_label(const char* prefix) {
    if (fixture::popup_label.starts_with(prefix)) fixture::popup_ready = {};
}
int every_frame(Step step, const char* label, int) {
    fixture::popup_label = label;
    fixture::popup_ready = std::move(step);
    return 1;
}
void after_seconds(double, Task, const char*) { ++fixture::delayed; }
void after_frames(int, Task, const char*) { ++fixture::delayed; }
}
namespace game { Id current() { return fixture::game_id; } }
namespace events {
void on(Kind kind, Handler action) { if (kind == Kind::MapChanging) fixture::clear_story = std::move(action); }
void fire(Kind) {}
}
namespace dedup {
std::unordered_map<std::string, long long> game_over_indices;
bool text(const char*, std::wstring_view, Scope) { return true; }
bool index(const char* label, long long index, Scope) {
    if (!std::string_view(label).starts_with("GameOver.")) return true;
    auto [it, added] = game_over_indices.try_emplace(label, index);
    if (added) return true;
    return std::exchange(it->second, index) != index;
}
void reset(const char* label) { game_over_indices.erase(label); }
}
namespace menu_state {
bool is_active(const char* name) { return std::strcmp(name, POPUP) == 0 && fixture::popup_active; }
void set_active(const char*, bool active) { fixture::popup_active = active; }
void reset(const char*) { fixture::popup_active = false; }
}
namespace cursor { const CursorEvent& current() { static CursorEvent event; return event; } void add_suppressor(const char*) {} }
namespace ui { int cursor_index(void* cursor) { return cursor ? *static_cast<int*>(cursor) : -1; }
std::wstring menu_position(const std::wstring& line,int,int) {return line;} }
namespace ffpr::fieldnav::location_message { bool should_announce_fade_message(std::wstring_view) { return true; } }
namespace ref {
Class::Class(const char* n, const char* c, uint8_t g, const char* a) : ns(n), name(c), games(g), assembly(a) {}
bool Class::is(void*) { return std::strcmp(name,"MessageSelectController")==0 || std::strcmp(name,"MessageMultipleController")==0 || std::strcmp(name, fixture::naming_popup ? fixture::naming_popup : "JobChangePopup") == 0; }
Field::Field(Class& c, const char* n, const char* a) : cls(c), name(n), alt(a) {}
Method::Method(Class& c, const char* n, int a) : cls(c), name(n), argc(a) {}
int32_t Field::get() {
    if (std::strcmp(cls.name, "GameOverPopupController") == 0 && std::strcmp(name, "view") == 0)
        return offsetof(fixture::GameOverController, view);
    if (std::strcmp(name, "loadPopup") == 0) return offsetof(fixture::GameOverView, load);
    if (std::strcmp(name, "messageText") == 0) return offsetof(fixture::PopupWindow, description);
    if (std::strcmp(name, "currentController") == 0) return offsetof(fixture::OperaChoiceManager, active);
    if (std::strcmp(name, "operaController") == 0) return offsetof(fixture::OperaChoiceManager, opera);
    if (std::strcmp(name, "isOpen") == 0) return offsetof(fixture::OperaChoiceManager, open);
    if (std::strcmp(name, "messageList") == 0) return offsetof(fixture::DialogueWindow, lines);
    if (std::strcmp(name, "newPageLineList") == 0) return offsetof(fixture::DialogueWindow, page_breaks);
    if (std::strcmp(name, "spekerValue") == 0) return offsetof(fixture::DialogueWindow, speaker);
    if (std::strcmp(name, "currentPageNumber") == 0) return offsetof(fixture::DialogueWindow, page);
    if (std::strcmp(name, "targetIndex") == 0) return offsetof(fixture::StoryWindow, index);
    if (std::strcmp(name, "executionData") == 0) return offsetof(fixture::StoryWindow, execution);
    if (std::strcmp(name, "contentList") == 0) return offsetof(fixture::ChoiceWindow, rows);
    if (std::strcmp(name, "selectCursor") == 0) return offsetof(fixture::PopupWindow, cursor);
    if (std::strcmp(name, "commandList") == 0) return offsetof(fixture::PopupWindow, commands);
    if (std::strcmp(name, "descriptionText") == 0) return offsetof(fixture::PopupWindow, description);
    if (std::strcmp(name, "text") == 0) return offsetof(fixture::PopupCommand, text);
    return offsetof(fixture::StoryData, messages);
}
std::wstring str(void* value) { return value ? *static_cast<std::wstring*>(value) : std::wstring(); }
std::wstring rd_str(void* value, Field& field) { return str(rd<void*>(value, field)); }
}
namespace hooks {
bool attach_raw(ref::Method& method, void* detour, void** original) {
    if (!game::in(method.cls.games)) return false;
    const std::string_view type = method.cls.name;
    const std::string_view name = method.name;
    if (type == "MessageChoiceWindowManager" && std::string_view(method.cls.ns) == "Last.Management" &&
        name == "PlayOpera" && method.argc == 1) {
        fixture::native_opera_open = reinterpret_cast<decltype(fixture::native_opera_open)>(detour);
        *original = reinterpret_cast<void*>(&fixture::play_opera);
    } else if (type == "MessageMultipleController" || type == "MessageSelectController") {
        if (type == "MessageMultipleController" && name == "Show" && method.argc == 0) {
            fixture::native_multiple_show = reinterpret_cast<decltype(fixture::native_multiple_show)>(detour);
            *original = reinterpret_cast<void*>(&fixture::multiple_show);
        } else if (name == "SetForcusIndex" || (type == "MessageSelectController" && name == "Show"))
            *original = reinterpret_cast<void*>(&fixture::select_show);
        else if (name == "Close") *original = reinterpret_cast<void*>(&fixture::choice_close);
        else if (name == "SetEnable") *original = reinterpret_cast<void*>(&fixture::choice_enable);
        else return false;
    } else if (name == "SetData") *original = reinterpret_cast<void*>(&fixture::story_set);
    else if (std::strcmp(method.name, "PlayInit") == 0) *original = reinterpret_cast<void*>(&fixture::story_play);
    else return false;
    return true;
}
void note_fault(const char*) { std::abort(); }
}
namespace unity {
int list_count(void* value) {
    if (!value) return 0;
    if (value == fixture::command_list) return static_cast<int>(fixture::command_list->size());
    return static_cast<int>(static_cast<fixture::StoryLines*>(value)->size());
}
void* list_at(void* value, int index) {
    if (index < 0 || index >= list_count(value)) return nullptr;
    if (value == fixture::command_list) return (*fixture::command_list)[index];
    return &(*static_cast<fixture::StoryLines*>(value))[index];
}
int array_length(void* value) { return list_count(value); }
void* array_at(void* value, int index) { return list_at(value, index); }
bool alive(void* value) { return value != nullptr; }
std::vector<void*> texts(void* value, bool) { return static_cast<fixture::PopupWindow*>(value)->texts; }
std::wstring ui_text(void* value) { return ref::str(value); }
}
namespace displayed {
void* field(void* value, const char* name) {
    if (std::strcmp(name, "view") == 0) return value;
    if (std::strcmp(name, "commandList") == 0) return static_cast<fixture::PopupWindow*>(value)->commands;
    if (std::strcmp(name, "text") == 0) return static_cast<fixture::PopupCommand*>(value)->text;
    return nullptr;
}
bool visible(void* value) { return value != nullptr; }
std::wstring text(void* value) { return ref::str(value); }
std::wstring text_field(void* value, const char*) { return ref::str(value); }
bool container_visible(void* value) { return value && static_cast<fixture::ChoiceWindow*>(value)->visible; }
}
namespace ui::name_input {
std::wstring opening_line(void*, std::wstring description) { return description + L" Terra"; }
void popup_closed(void*) {}
}
namespace ui::modal_keys {
void seed() {} void sample() {} bool pressed(int key) { return key == fixture::pressed; } bool held(int) { return false; }
}
namespace modtext {
std::wstring T(std::wstring_view value) { return std::wstring(value); }
std::wstring TF(std::wstring_view value, std::initializer_list<std::wstring> args) {
    auto result=std::wstring(value); int i=0;
    for (const auto& arg:args) { const auto token=L"{"+std::to_wstring(i++)+L"}"; const auto at=result.find(token); if(at!=result.npos) result.replace(at,token.size(),arg); }
    return result;
}
}
namespace input {
bool game_window_focused(){return true;}
bool key_pressed(Key k){return fixture::key_vk(k)==fixture::pressed;}bool key_held(Key){return false;}bool key_in_use(Key){return false;}
bool shift_held(){return false;}bool ctrl_held(){return false;}bool alt_held(){return false;}
bool gamepad_available(){return false;}bool button_held(int){return false;}bool button_pressed(int){return false;}
float left_trigger(){return 0;}float right_trigger(){return 0;}float left_stick_x(){return 0;}float left_stick_y(){return 0;}float right_stick_x(){return 0;}float right_stick_y(){return 0;}
std::wstring button_label(int n){return L"Button "+std::to_wstring(n);}const char* key_name(Key){return "Key";}
namespace gamepad {
bool lstick_up_pressed(){return false;}bool lstick_down_pressed(){return false;}bool lstick_left_pressed(){return false;}bool lstick_right_pressed(){return false;}
bool rstick_up_pressed(){return false;}bool rstick_down_pressed(){return false;}bool rstick_left_pressed(){return false;}bool rstick_right_pressed(){return false;}
}
}

int main() {
    ui::text_input::install();ui::confirmation::install();
    int failures=0;
    auto expect=[&](bool ok,const char* reason) { if(!ok) { ++failures; std::printf("FAIL %s\n",reason); } };
    speech::init();
    {
        using namespace ffpr::dialogue;
        expect(install_choice_fixture() == 7 && !fixture::native_opera_open,
               "other games install only the shared choice hooks");
        int index = 0;
        fixture::StoryLines fork{L"Straight", L"Left", L"Right"};
        fixture::ChoiceWindow native{&index,&fork};
        auto speak_due = [&] {
            auto read = std::move(fixture::popup_ready);
            fixture::popup_ready = {};
            if (read && read()) fixture::popup_ready = std::move(read);
            fixture::drain();
        };
        d_multiple_show(&native,nullptr);speak_due();
        expect(g_owner == &native && fixture::output.size() == 1 && fixture::output.back().text == "Straight" && !fixture::output.back().interrupt,
               "native scripted choice opens with its first option after the question");
        d_multiple_focus(&native,1,nullptr);speak_due();
        expect(fixture::output.size() == 2 && fixture::output.back().text == "Left", "native arrow focus owns one updated line");
        d_multiple_close(&native,nullptr);d_multiple_show(&native,nullptr);speak_due();
        expect(fixture::output.size() == 3 && fixture::output.back().text == "Straight", "re-entering announces the same first option");
        d_multiple_enable(&native,false,nullptr);
        expect(g_owner == nullptr, "disabling the native popup releases guide ownership");
        fixture::StoryLines yes_no{L"Yes",L"No"};native.rows=&yes_no;
        d_select_show(&native,1,nullptr);speak_due();
        expect(fixture::output.size() == 4 && fixture::output.back().text == "No", "ordinary confirmation uses its actual native default selection");
        native.visible=false;d_select_show(&native,0,nullptr);speak_due();
        expect(fixture::output.size() == 4 && fixture::popup_ready, "hidden choice waits for ready rendering");
        auto stale=fixture::popup_ready;d_select_close(&native,nullptr);native.visible=true;
        expect(stale && !stale() && g_owner == nullptr, "closing the popup invalidates pending speech and guide ownership");
        fixture::output.clear();fixture::timing.clear();

        fixture::game_id = game::Id::FF6;
        expect(install_choice_fixture() == 8 && fixture::native_opera_open && fixture::native_multiple_show,
               "FFVI installs the native Opera manager opening and shared widget show hooks");
        if (!fixture::native_opera_open || !fixture::native_multiple_show) return 1;
        native.visible=false;
        d_select_show(&native,1,nullptr);speak_due();
        expect(fixture::output.empty(), "FFVI confirmation stays silent until the choice is visible");
        native.visible=true;speak_due();
        expect(fixture::output.size()==1&&fixture::output.back().text=="No",
               "FFVI confirmation announces only the default native focus");
        d_select_focus(&native,0,nullptr);speak_due();
        expect(fixture::output.size()==2&&fixture::output.back().text=="Yes",
               "browsing the other FFVI option announces its label without advice");
        d_select_close(&native,nullptr);
        fixture::output.clear();fixture::timing.clear();

        fixture::StoryLines lyrics{L"First lyric", L"Second lyric"};
        native.rows = &lyrics;
        fixture::native_lyric_heading = L"Lyric choice heading.";
        fixture::opera_choice = {nullptr, &native, false};
        native.visible = false;
        begin_opera_lyric_choice(true);
        fixture::native_opera_open(&fixture::opera_choice,&lyrics,nullptr);
        fixture::native_multiple_show(&native,nullptr);speak_due();
        expect(fixture::output.empty(), "a staged Opera heading stays silent before the choice becomes visible");
        native.visible = true;
        speak_due();
        expect(fixture::output.size() == 1 && fixture::output.back().text == "Lyric choice heading. First lyric",
               "the heading accompanies the first choice with nine pooled widgets and two visible options");
        d_multiple_focus(&native,1,nullptr);speak_due();
        expect(fixture::output.size() == 2 && fixture::output.back().text == "Second lyric", "focus reads just the new option");
        begin_opera_lyric_choice(true);
        fixture::native_opera_open(&fixture::opera_choice,&lyrics,nullptr);
        fixture::opera_rows[1].clear();
        d_multiple_show(&native,nullptr);speak_due();
        expect(fixture::output.size() == 2, "the native heading waits for a later-drawn second option");
        fixture::opera_rows[1] = lyrics[1];
        speak_due();
        expect(fixture::output.size() == 3 && fixture::output.back().text == "Lyric choice heading. First lyric",
               "the heading plays as soon as the second option is readable");
        begin_opera_lyric_choice(true);
        fixture::native_opera_open(&fixture::opera_choice,&lyrics,nullptr);
        fixture::opera_rows[1].clear();
        d_multiple_show(&native,nullptr);speak_due();
        speak_due();speak_due();
        expect(fixture::output.back().text == "First lyric", "a missing second option cannot release the heading");
        begin_opera_lyric_choice(true);
        fixture::opera_choice = {nullptr, nullptr, false};
        fixture::native_opera_open(&fixture::opera_choice,&lyrics,nullptr);
        d_multiple_show(&native,nullptr);speak_due();
        expect(fixture::output.back().text == "First lyric", "a closed Opera controller cannot release the heading");
        fixture::opera_choice = {&native, nullptr, true};
        begin_opera_lyric_choice(true);
        d_multiple_show(&native,nullptr);speak_due();
        expect(fixture::output.back().text == "First lyric", "an ordinary two-option choice cannot borrow the heading");
        fixture::opera_choice = {&native, &native, true};
        begin_opera_lyric_choice(false);
        fixture::native_opera_open(&fixture::opera_choice,&lyrics,nullptr);
        d_multiple_show(&native,nullptr);speak_due();
        expect(fixture::output.back().text == "First lyric", "a native question without a heading speaks its initial option alone");
        d_multiple_close(&native,nullptr);
        fixture::output.clear();fixture::timing.clear();
    }
    fixture::game_id = game::Id::FF6;
    expect(ffpr::dialogue::clean_message(L"Select the technique, then press \u2190, \u2192, \u2190 and Confirm!") ==
           L"Select the technique, then press Left, Right, Left and Confirm!", "visible tutorial arrows speak their directions");
    expect(ffpr::dialogue::clean_message(L"3. On the command entry screen, input \u2190, \u2192, then \u2190 again.") ==
           L"3. On the command entry screen, input Left, Right, then Left again.", "numbered tutorial line keeps its wording and speaks each arrow");
    fixture::game_id = game::Id::FF4;
    double start=fixture::now();
    ui::confirmation::open(L"First question?", [] {
        ui::confirmation::open(L"Second question?", [] {});
    });
    fixture::drain();
    const double cold_ms=(fixture::output[0].at-start)*1000;
    expect(fixture::output.size()==2 && fixture::output[0].text=="First question?" && fixture::output[0].interrupt &&
        fixture::output[1].text=="Yes or No" && !fixture::output[1].interrupt,
        "ready prompt and initial answer choices traverse actual worker/adapter in order");
    fixture::output.clear(); fixture::pressed='Y'; ++fixture::tick; ui::confirmation::handle_input(); fixture::drain();
    expect(fixture::output.size()==3 && fixture::output[0].text=="Yes" && fixture::output[0].interrupt &&
        fixture::output[1].text=="Second question?" && !fixture::output[1].interrupt && !fixture::output[2].interrupt && ui::confirmation::is_open(),
        "chained question cannot interrupt the selected answer");
    fixture::pressed=0; ui::confirmation::close(); fixture::output.clear();
    ui::text_input::open(L"Enter waypoint name", L"Chest", [](const std::wstring&) { ffpr::say(L"Waypoint renamed"); });
    fixture::drain();
    expect(fixture::output.size()==2 && fixture::output[0].text=="Enter waypoint name" && fixture::output[1].text=="Chest" &&
        fixture::output[0].interrupt && !fixture::output[1].interrupt,
        "text-entry prompt precedes the initial text with no settling timer");
    fixture::output.clear(); fixture::pressed=VK_RETURN; ++fixture::tick; ui::text_input::handle_input(); fixture::drain();
    expect(fixture::output.size()==2 && fixture::output[0].text=="Confirmed: Chest" && fixture::output[0].interrupt &&
        fixture::output[1].text=="Waypoint renamed" && !fixture::output[1].interrupt && !ui::text_input::is_open(),
        "completion callback output queues behind confirmation and closes input immediately");
    expect(fixture::delayed==0, "ready modal speech and completion contain no deferred stale announcements");
    expect(ffpr::last_spoken()==L"Waypoint renamed", "repeat state retains callback output");
    fixture::output.clear();
    ui::InitialSpeech entry;
    entry.begin();
    expect(entry.capture(L"Firion") && entry.capture(L"Firion"), "nested native entry keeps every ready focus event without text deduplication");
    entry.ready(L"Select name for character"); fixture::drain();
    expect(fixture::output.size()==3 && fixture::output[0].text=="Select name for character" && fixture::output[0].interrupt &&
        fixture::output[1].text=="Firion" && !fixture::output[1].interrupt && fixture::output[2].text=="Firion" && !fixture::output[2].interrupt,
        "native focus observed during initialization queues after its parent's ready heading");
    expect(!entry.capture(L"Maria"), "later navigation is not captured by an ended native-entry event");
    fixture::pressed=0; fixture::output.clear();
    double worst_warm=0;
    for(int i=0;i<50;++i) {
        start=fixture::now();
        ffpr::say_sequence({L"Category: NPCs",L"Soldier1"},true,{speech::Feature::EntityCategory,start,start}); fixture::drain();
        worst_warm=std::max(worst_warm,(fixture::output[fixture::output.size()-2].at-start)*1000);
    }
    expect(cold_ms<100 && worst_warm<100, "cold/warm request through enqueue, worker and fake SDK stays millisecond-scale");
    expect(fixture::timing.size()==50 && fixture::timing.back().feature=="category" && fixture::timing.back().request>=0 &&
        fixture::timing.back().queue>=0 && fixture::timing.back().result==PRISM_OK,
        "production dispatcher records first SDK submission/queue/return per ordered event");
    fixture::output.clear();
    fixture::timing.clear();
    fixture::entered=CreateEventW(nullptr,TRUE,FALSE,nullptr); fixture::release=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    start=fixture::now();
    ffpr::say_sequence({L"Old category",L"Old destination"},true,{speech::Feature::EntityCategory,start,start}); fixture::block=true;
    std::thread blocked(&fixture::consume);
    expect(WaitForSingleObject(fixture::entered,2000)==WAIT_OBJECT_0,"fake SDK really holds the speech owner");
    const double requested=fixture::now();
    for(int i=0;i<2000;++i) ffpr::say_sequence({L"New category",L"New destination"},true,
        {speech::Feature::EntityCategory,requested,requested-0.010});
    const double publish_ms=(fixture::now()-requested)*1000;
    expect(publish_ms<100,"rapid owner requests do not wait for the blocked backend or full queue");
    SetEvent(fixture::release); blocked.join();
    expect(fixture::output.size()==3 && fixture::output[1].text=="New category" && fixture::output[1].interrupt &&
        fixture::output[2].text=="New destination" && !fixture::output[2].interrupt,
        "busy SDK/rapid category changes discard obsolete tails and retain latest headline/focus");
    const double busy_ms=(fixture::output[1].at-requested)*1000;
    expect(fixture::timing.size()==2 && fixture::timing.back().age>=10 && fixture::timing.back().queue>=0,
        "pressure recovery retains owned snapshot age and excludes obsolete/tail first-output reports");
    fixture::output.clear();
    fixture::game_speech=false;
    const std::wstring last_before_mute=ffpr::last_spoken();
    ffpr::say(L"Muted game line",true);
    ffpr::say_parts({L"Muted game parts"},true);
    ffpr::say_sequence({L"Muted game sequence"},true);
    expect(ffpr::last_spoken()==last_before_mute && fixture::output.empty(),
        "muted say, parts and sequence leave repeat state untouched and publish nothing");
    fixture::drain();
    expect(fixture::output.empty(), "muted gameplay messages do not reach the backend");

    ffpr::say_menu(L"Game speech: Off",true); fixture::drain();
    ffpr::say_menu_sequence({L"Mod menu",L"Game speech: Off"},true); fixture::drain();
    ffpr::say_menu(L"Mod menu closed",true); fixture::drain();
    expect(fixture::output.size()==4 && fixture::output[0].text=="Game speech: Off" &&
        fixture::output[1].text=="Mod menu" && fixture::output[1].interrupt &&
        fixture::output[2].text=="Game speech: Off" && !fixture::output[2].interrupt &&
        fixture::output[3].text=="Mod menu closed" && ffpr::last_spoken()==L"Mod menu closed",
        "explicit menu row, ordered sequence and close remain spoken with gameplay speech off");
    ffpr::say(L"Muted after menu",true);
    ffpr::say_sequence({L"Muted sequence after menu"},true);
    expect(ffpr::last_spoken()==L"Mod menu closed", "menu exemption does not leak to later ordinary speech");
    fixture::drain();
    expect(fixture::output.size()==4, "ordinary speech immediately after menu remains muted");

    fixture::output.clear();
    fixture::game_speech=true;
    ffpr::say_sequence({L"Queued gameplay heading",L"Obsolete gameplay tail"},true);
    fixture::game_speech=false;
    ffpr::say_menu(L"Game speech: Off",true);
    fixture::drain();
    expect(fixture::output.size()==1 && fixture::output[0].text=="Game speech: Off" && fixture::output[0].interrupt,
        "turning the master off with menu confirmation cancels queued gameplay speech");

    fixture::game_speech=true;
    fixture::output.clear();
    ffpr::say(L"Repeated line",true);
    ffpr::say(L"Repeated line",false);
    fixture::drain();
    expect(fixture::output.size()==2 && fixture::output[0].text=="Repeated line" &&
        fixture::output[1].text=="Repeated line" && fixture::output[0].interrupt && !fixture::output[1].interrupt,
        "re-enabling restores gameplay speech and identical queued lines remain distinct");
    fixture::output.clear();
    {ffpr::battle::message_line::OpeningPresentation opening;
     ffpr::battle::message_line::game_message(L"Ambushed!",false);}
    ffpr::say_parts({L"Enemy formation",L"3 Goblin",L"2 Hornet"},false);
    ffpr::say(L"Firion's turn",false);ffpr::say(L"Attack",false);fixture::drain();
    expect(fixture::output.size()==4&&fixture::output[0].text=="Ambushed!"&&
        fixture::output[1].text=="Enemy formation. 3 Goblin. 2 Hornet"&&
        fixture::output[2].text=="Firion's turn"&&fixture::output[3].text=="Attack"&&
        std::none_of(fixture::output.begin(),fixture::output.end(),[](const auto& out){return out.interrupt;}),
        "opening condition, roster, turn and command traverse real front end/worker/SDK in order without interruption");
    fixture::output.clear();
    {ffpr::battle::message_line::OpeningPresentation opening;
     ffpr::battle::message_line::game_message(L"Pre-emptive strike!",false);}
    ffpr::say_parts({L"Enemy formation",L"3 Goblin"},false);ffpr::silence();fixture::drain();
    expect(fixture::output.empty(),"explicit Control/silence still cancels pending opening condition and formation");
    fixture::game_speech=false;
    {ffpr::battle::message_line::OpeningPresentation opening;
     ffpr::battle::message_line::game_message(L"Ambushed!",false);}
    ffpr::say_parts({L"Enemy formation",L"3 Goblin"},false);fixture::drain();
    expect(fixture::output.empty(),"opening source classification obeys the central gameplay speech master");
    fixture::game_speech=true;
    expect(fixture::delayed==0,"opening condition speech adds no timer or action-pair delay");
    {
        using namespace ffpr::dialogue;
        fixture::StoryLines pages{L"We have to hurry."};
        std::wstring actor = L"Bartz";
        fixture::DialogueWindow window{&pages, nullptr, &actor};
        o_SetContent = +[](void*, void*, const void*) {};
        o_Close = +[](void*, const void*) {};
        for (bool description_already_submitted : {false, true}) {
            fixture::output.clear();
            d_Close(&window, nullptr);
            // Standalone visual cues publish through this same queue on the
            // first visible frame. The real page producer follows immediately.
            ffpr::say_queued(L"The Wind Crystal shatters.");
            if (description_already_submitted) fixture::drain();
            d_SetContent(&window, &pages, nullptr);
            playing_init_postfix(&window);
            fixture::drain();
            expect(fixture::output.size() == 2 && fixture::output[0].text == "The Wind Crystal shatters." &&
                   fixture::output[1].text == "Bartz: We have to hurry." &&
                   !fixture::output[0].interrupt && !fixture::output[1].interrupt,
                   "native dialogue queues behind both pending and already submitted scene speech");
        }
        fixture::output.clear();
        d_Close(&window, nullptr);
        fixture::dialogue_cue = L"Cid puts down the hammer.";
        d_SetContent(&window, &pages, nullptr);
        playing_init_postfix(&window);
        fixture::dialogue_cue.clear();
        std::wstring caption = L"Later that day.";
        fade_play_postfix(&caption, 52);
        fixture::drain();
        expect(fixture::output.size() == 2 && fixture::output[0].text == "Cid puts down the hammer. Bartz: We have to hurry." &&
               fixture::output[1].text == "Later that day." && !fixture::output[0].interrupt && !fixture::output[1].interrupt,
               "an in-page description leads its dialogue, and the next native caption queues behind both");
        fixture::output.clear();
        d_Close(&window, nullptr);
    }
    {
        using namespace ffpr::dialogue;
        expect(install() == 2, "FFIV registers SetData and the per-line presentation hook");
        fixture::StoryWindow owner, unrelated;
        fixture::StoryLines lines{L"First visible line\ncontinued on this page", L"", L"Repeated line", L"Repeated line"};
        const auto set = [&](fixture::StoryLines& pages) { d_LineFadeSetData(&owner, &pages, 0, 3.5f, 0.7f, 5.0f, nullptr); };
        set(lines); fixture::drain();
        expect(fixture::output.empty(), "FFIV legend SetData never speaks the future lines together");
        d_LineFadePlayInit(&unrelated, nullptr);
        d_LineFadePlayInit(&owner, nullptr);
        d_LineFadePlayInit(&owner, nullptr);
        fixture::drain();
        expect(fixture::output.size() == 1 && fixture::output[0].text == "First visible line continued on this page" &&
            ffpr::last_spoken() == lines[0] && !fixture::output[0].interrupt,
            "first native fade queues one page and preserves its line break for repeat");
        for (int index : {1, 2, 3}) {
            owner.index = index;
            d_LineFadePlayInit(&owner, nullptr);
            fixture::drain();
        }
        expect(fixture::output.size() == 3 && fixture::output[1].text == "Repeated line" &&
            fixture::output[2].text == "Repeated line", "blank fade is quiet and equal text at distinct native indices speaks twice");
        fixture::output.clear();
        set(lines); fixture::clear_story(); d_LineFadePlayInit(&owner, nullptr); fixture::drain();
        expect(fixture::output.empty(), "a scene departure retires lines that never entered the renderer");
        set(lines); d_LineFadePlayInit(&owner, nullptr); fixture::drain();
        expect(fixture::output.size() == 1, "replaying the same presentation begins a new sequence");
        fixture::output.clear();
        fixture::StoryLines defeat{L"You were defeated."};
        set(defeat); d_LineFadePlayInit(&owner, nullptr); fixture::drain();
        expect(fixture::output.size() == 1 && fixture::output[0].text == "You were defeated." &&
            fixture::output[0].interrupt, "ordinary single-line defeat feedback retains its timing");
        expect(fixture::delayed == 0, "legend pacing adds no timers or polling");
    }
    {
        using namespace ffpr::dialogue;
        fixture::output.clear();
        std::wstring job = L"Monk", question = L"Are you sure you want to change jobs?", yes = L"Yes", no = L"No";
        fixture::PopupCommand yes_command{&yes}, no_command{&no};
        std::vector<fixture::PopupCommand*> commands{&yes_command, &no_command};
        fixture::command_list = &commands;
        int index = 1;
        fixture::PopupWindow popup{&index, &commands, {&job, &question, &yes, &no}};
        popup_open(&popup);
        expect(fixture::popup_ready() && fixture::output.empty(), "the native popup waits for its rendered body and initial cursor");
        expect(!fixture::popup_ready(), "ready job popup queues its initial announcement exactly once");
        fixture::drain();
        expect(fixture::output.size() == 1 && fixture::output[0].text == "Monk. Are you sure you want to change jobs? No",
            "job confirmation reads its body and focused No in that order");
        fixture::output.clear();
        index = 0;
        read_current_button(&index); fixture::drain();
        expect(fixture::output.size() == 1 && fixture::output[0].text == "Yes", "later native movement still speaks only the new option");
        fixture::output.clear();
        popup_open(&popup);
        fixture::popup_ready(); fixture::popup_ready(); fixture::drain();
        expect(fixture::output.size() == 1 && fixture::output[0].text == "Monk. Are you sure you want to change jobs? Yes",
            "reopening uses the actual cursor instead of a fixed No default");
        popup_close();
        fixture::command_list = nullptr;
    }
    {
        using namespace ffpr::dialogue;
        const auto no_op = +[](void*, const void*) {};
        o_GameOverOpen = o_GameOverClose = o_GameOverLoadSetCursor = o_GameOverSetCursor = no_op;
        o_PopupOpen = o_PopupClose = no_op;
        o_InitSaveLoadPopup = +[](void* controller, const void*) {
            auto* popup = static_cast<fixture::GameOverController*>(controller)->view->load;
            d_GameOverLoadSetCursor(popup, nullptr);
        };
        int index = 0;
        std::wstring yes = L"\u306f\u3044", no = L"\u3044\u3044\u3048", question = L"Start from recent save data?";
        std::wstring load = L"Load", title = L"Title Screen";
        fixture::PopupCommand yes_command{&yes}, no_command{&no}, load_command{&load}, title_command{&title};
        std::vector<fixture::PopupCommand*> commands{&yes_command, &no_command};
        std::vector<fixture::PopupCommand*> choices{&load_command, &title_command};
        fixture::PopupWindow resume{&index, &commands};
        fixture::PopupWindow select{&index, &choices};
        fixture::GameOverView view{&resume};
        fixture::GameOverController controller{&view};
        const auto saved_game = fixture::game_id;
        for (auto title_id : {game::Id::FF1, game::Id::FF2, game::Id::FF3, game::Id::FF4, game::Id::FF5, game::Id::FF6}) {
            fixture::game_id = title_id;
            fixture::output.clear();
            fixture::naming_popup = "GameOverLoadPopup";
            fixture::command_list = &commands;
            index = 0;
            resume.description = nullptr;
            d_GameOverOpen(&controller, nullptr);
            d_InitSaveLoadPopup(&controller, nullptr);
            expect(fixture::popup_ready() && fixture::popup_ready(), "Game Over waits for the rendered prompt");
            fixture::drain();
            expect(fixture::output.empty(), "opening cursor assignment never speaks the Japanese placeholder");
            resume.description = &question;
            expect(!fixture::popup_ready(), "the recent-save opening produces one announcement");
            fixture::drain();
            expect(fixture::output.size() == 1 &&
                fixture::output[0].text == "Game Over. Start from recent save data? Yes",
                "direct resume announces Game Over, the question, then the actual choice");
            fixture::output.clear();
            d_GameOverLoadSetCursor(&resume, nullptr);
            index = 1;
            d_GameOverLoadSetCursor(&resume, nullptr);
            fixture::drain();
            expect(fixture::output.size() == 1 && fixture::output[0].text == "No",
                "only the new localized choice is spoken when focus changes");
            d_GameOverClose(&controller, nullptr);
            fixture::output.clear();

            d_GameOverOpen(&controller, nullptr);
            fixture::naming_popup = "GameOverSelectPopup";
            fixture::command_list = &choices;
            index = 1;
            d_PopupOpen(&select, nullptr);
            d_GameOverSetCursor(&select, nullptr);
            expect(fixture::popup_ready() && !fixture::popup_ready(), "the selection popup has one ready read");
            fixture::drain();
            expect(fixture::output.size() == 1 && fixture::output[0].text == "Game Over Title Screen",
                "another defeat announces the title and the rendered selection");
            fixture::output.clear();
            d_PopupClose(&select, nullptr);
            fixture::naming_popup = "GameOverLoadPopup";
            fixture::command_list = &commands;
            d_InitSaveLoadPopup(&controller, nullptr);
            expect(fixture::popup_ready() && !fixture::popup_ready(), "select-to-resume has one ready read");
            fixture::drain();
            expect(fixture::output.size() == 1 && fixture::output[0].text == "Start from recent save data? No",
                "switching panels keeps the existing Game Over presentation");
            d_GameOverClose(&controller, nullptr);
            fixture::output.clear();
            d_GameOverOpen(&controller, nullptr);
            d_InitSaveLoadPopup(&controller, nullptr);
            d_GameOverClose(&controller, nullptr);
            expect(!fixture::popup_ready, "closing Game Over cancels a pending opening read");
        }
        fixture::game_id = saved_game;
        fixture::naming_popup = nullptr;
        fixture::command_list = nullptr;
    }
    {
        using namespace ffpr::dialogue;
        fixture::PopupWindow popup;
        std::wstring prompt = L"Enter a name.";
        popup.description = &prompt;
        for (const auto* kind : {"InputPopup","ChangeNamePopup"}) {
            fixture::naming_popup = kind;
            for (int opening = 0; opening < 2; ++opening) {
                fixture::output.clear();
                popup_open(&popup);
                expect(fixture::popup_ready() && fixture::output.empty(), "name entry waits for the rendered popup");
                expect(!fixture::popup_ready(), "the popup produces one opening announcement");
                fixture::drain();
                expect(fixture::output.size()==1 && fixture::output[0].text=="Enter a name. Terra",
                       "the native popup sends the prompt and field name as a single reentry announcement");
                popup_close();
            }
        }
        fixture::naming_popup = nullptr;
    }
    std::printf("Speech request to fake SDK: cold %.3f ms, worst warm %.3f ms; 2,000 blocked-SDK publications %.3f ms, latest output %.3f ms; %d failures\n",
        cold_ms,worst_warm,publish_ms,busy_ms,failures);
    CloseHandle(fixture::entered); CloseHandle(fixture::release);
    return failures?1:0;
}
