// Native choice menus set focus directly on Show, without a Cursor.NextIndex event.
#include <utility>
#include "dialogue.h"
#include "../core.h"
#include "../displayed_ui.h"
#include "../frame.h"
#include "../hooks.h"
#include "../modtext.h"
#include "../system/cursor_event.h"
#include "../ui_util.h"
#include "../unity.h"
#include "../say.h"

namespace ffpr::dialogue {
namespace {
struct ChoiceView {
    ref::Class type;
    ref::Field cursor{type, "selectCursor"}, contents{type, "contentList"};
    ref::Method show, close{type, "Close", 0}, focus{type, "SetForcusIndex", 1};
    bool installed = false;

    ChoiceView(const char* name, int show_parameters)
        : type("Last.UI.KeyInput", name), show(type, "Show", show_parameters) {}
};
ChoiceView g_select("MessageSelectController", 1), g_multiple("MessageMultipleController", 0);
ref::Method mMultipleEnable{g_multiple.type, "SetEnable", 1};
ref::Class kChoiceManager{"Last.Management", "MessageChoiceWindowManager", game::kFF6};
ref::Field fCurrentChoice{kChoiceManager, "currentController"};
ref::Field fOperaChoice{kChoiceManager, "operaController"};
ref::Field fChoiceOpen{kChoiceManager, "isOpen"};
ref::Method mPlayOpera{kChoiceManager, "PlayOpera", 1};
ChoiceView* g_view = nullptr;
void* g_owner = nullptr;
void* g_cursor = nullptr;
unsigned g_generation = 0;
int g_index = -1;
bool g_pending_opera_lyric_heading = false;
void* g_opera_lyric_choice = nullptr; // identity only, from the native Opera opening
bool g_pending_vector_choice = false;
bool g_vector_choice = false;
const char* const kChoiceRead = "MessageChoice.Read";
constexpr int kChoiceReadyFrames = 3;
constexpr int kLyricOptions = 2;

void retire()
{
    g_view = nullptr;
    g_owner = g_cursor = nullptr;
    g_index = -1;
    g_vector_choice = false;
    ++g_generation;
    frame::cancel_label(kChoiceRead);
}

std::wstring choice_text(void* rows, int index)
{
    return displayed::text_field(displayed::field(unity::list_at(rows, index), "view"), "text");
}

void queue_read(ChoiceView& view, void* self, bool entering)
{
    const auto generation = ++g_generation;
    frame::cancel_label(kChoiceRead);
    // Native Show/SetForcusIndex may run just before Unity populates its text.
    // Bound the read to this occurrence and leave the native choice controls alone.
    auto read = [&view, self, generation, entering, remaining = kChoiceReadyFrames]() mutable {
        if (generation != g_generation || self != g_owner) return false;
        --remaining;
        if (!displayed::container_visible(self)) return true;
        void* rows = ref::rd<void*>(self, view.contents);
        const int count = unity::list_count(rows);
        if (g_index < 0) g_index = ui::cursor_index(g_cursor);
        if (g_index < 0 || g_index >= count) return true;
        const auto value = choice_text(rows, g_index);
        if (value.empty()) return true;
        if (entering && g_vector_choice && count >= 2) {
            // This exact Select's affirmative response is row zero. Wait for
            // both native rows; a pending or closed popup owns no speech.
            const auto yes = choice_text(rows, 0);
            const auto no = choice_text(rows, 1);
            if (yes.empty() || no.empty()) {
                if (remaining > 0) return true;
            } else {
                ffpr::say(TF(L"Choose {0}.", {yes}), false);
                return false;
            }
        }
        auto option = ui::menu_position(value, g_index, count);
        if (self == g_opera_lyric_choice && &view == &g_multiple &&
            count >= kLyricOptions && g_index < kLyricOptions) {
            // The native question supplies two choices to a pool of nine widgets.
            // Readiness comes from those two rows, even if they draw on different frames.
            const bool both_visible = !choice_text(rows, 1 - g_index).empty();
            if (!both_visible && remaining > 0) return true;
            g_opera_lyric_choice = nullptr;
            if (both_visible) {
                auto heading = opera_lyric_heading_text();
                if (!heading.empty()) {
                    option = std::move(heading) + L" " + option;
                    LOGF("[Opera] lyric heading queued with choice (%d pooled widgets)", count);
                } else {
                    LOGF("[Opera] localized lyric heading unavailable");
                }
            }
        }
        ffpr::say(option, !entering);
        return false;
    };
    frame::every_frame(std::move(read), kChoiceRead, kChoiceReadyFrames);
}

void opened(ChoiceView& view, void* self)
{
    if (!view.installed || !frame::on_main_thread() || !view.type.is(self)) return;
    hooks::guarded("MessageChoice.Show", [&] {
        g_view = &view;
        g_owner = self;
        g_cursor = ref::rd<void*>(self, view.cursor);
        g_index = ui::cursor_index(g_cursor);
        g_vector_choice = std::exchange(g_pending_vector_choice, false);
        queue_read(view, self, true);
    });
}

using Index = void (*)(void*, int32_t, const void*);
using Simple = void (*)(void*, const void*);
using Enable = void (*)(void*, bool, const void*);
using PlayOpera = void (*)(void*, void*, const void*);
Index o_select_show, o_select_focus, o_multiple_focus;
Simple o_select_close, o_multiple_show, o_multiple_close;
Enable o_multiple_enable;
PlayOpera o_play_opera;

void d_play_opera(void* manager, void* values, const void* mi)
{
    const bool has_heading = frame::on_main_thread() && std::exchange(g_pending_opera_lyric_heading, false);
    o_play_opera(manager, values, mi);
    if (!has_heading) return;
    hooks::guarded("MessageChoice.PlayOpera", [&] {
        // PlayOpera selects the dedicated controller and requests the Select
        // state. Show runs afterward, when that controller is populated.
        auto* opera = ref::rd<void*>(manager, fOperaChoice);
        if (opera && opera == ref::rd<void*>(manager, fCurrentChoice) && ref::rd<bool>(manager, fChoiceOpen))
            g_opera_lyric_choice = opera;
    });
}

void d_select_show(void* self, int32_t index, const void* mi)
{
    if (self == g_owner) retire();
    o_select_show(self, index, mi);
    opened(g_select, self);
}
void d_multiple_show(void* self, const void* mi)
{
    if (self == g_owner) retire();
    o_multiple_show(self, mi);
    opened(g_multiple, self);
}
void d_select_close(void* self, const void* mi)
{
    if (self == g_owner) retire();
    o_select_close(self, mi);
}
void d_multiple_close(void* self, const void* mi)
{
    if (self == g_opera_lyric_choice) g_opera_lyric_choice = nullptr;
    if (self == g_owner) retire();
    o_multiple_close(self, mi);
}
void d_multiple_enable(void* self, bool enable, const void* mi)
{
    if (!enable && self == g_opera_lyric_choice) g_opera_lyric_choice = nullptr;
    if (!enable && self == g_owner) retire();
    o_multiple_enable(self, enable, mi);
}

void focus_changed(ChoiceView& view, void* self, int32_t index, const void* mi, Index original)
{
    original(self, index, mi);
    if (self != g_owner || !frame::on_main_thread()) return;
    hooks::guarded("MessageChoice.Focus", [&] {
        const int selected = ui::cursor_index(g_cursor);
        if (selected < 0 || selected == g_index) return;
        g_index = selected;
        queue_read(view, self, false);
    });
}
void d_select_focus(void* self, int32_t index, const void* mi) {focus_changed(g_select, self, index, mi, o_select_focus);}
void d_multiple_focus(void* self, int32_t index, const void* mi) {focus_changed(g_multiple, self, index, mi, o_multiple_focus);}

int install()
{
    queries::define("MessageChoice.IsOpen", [] {return g_owner != nullptr;});
    queries::define("MessageChoice.HasThreeOptions", [] {
        return g_view && unity::list_count(ref::rd<void*>(g_owner, g_view->contents)) == 3;
    });
    queries::define("MessageChoice.OwnsCursor", [] {return g_cursor && g_cursor == cursor::current().cursor;});
    cursor::add_suppressor("MessageChoice.OwnsCursor");
    for (auto event : {events::Kind::MapChanging, events::Kind::BattleEntering, events::Kind::TitleScreen})
        events::on(event, [] { begin_opera_lyric_choice(false); begin_vector_choice(false); retire(); });
    const bool a = hooks::attach(g_select.show, &d_select_show, &o_select_show);
    const bool b = hooks::attach(g_select.close, &d_select_close, &o_select_close);
    const bool c = hooks::attach(g_select.focus, &d_select_focus, &o_select_focus);
    const bool d = hooks::attach(g_multiple.show, &d_multiple_show, &o_multiple_show);
    const bool e = hooks::attach(g_multiple.close, &d_multiple_close, &o_multiple_close);
    const bool f = hooks::attach(g_multiple.focus, &d_multiple_focus, &o_multiple_focus);
    const bool g = hooks::attach(mMultipleEnable, &d_multiple_enable, &o_multiple_enable);
    const bool opera = hooks::attach(mPlayOpera, &d_play_opera, &o_play_opera);
    if (game::is(game::Id::FF6) && !opera) LOGF("[Opera] lyric choice opening hook unavailable");
    g_select.installed = a && b && c;
    g_multiple.installed = d && e && f && g;
    return int(a) + int(b) + int(c) + int(d) + int(e) + int(f) + int(g) + int(opera);
}
core::Install s_install{"MessageChoice", &install, 101};
}

void begin_opera_lyric_choice(bool has_heading)
{
    g_pending_opera_lyric_heading = has_heading;
    g_opera_lyric_choice = nullptr;
}

void begin_vector_choice(bool guided)
{
    g_pending_vector_choice = guided;
}

std::wstring visible_choice_label(int index)
{
    if (!frame::on_main_thread() || !g_view || index < 0 || !displayed::container_visible(g_owner)) return {};
    void* rows = ref::rd<void*>(g_owner, g_view->contents);
    return index < unity::list_count(rows) ? choice_text(rows, index) : std::wstring{};
}
}
