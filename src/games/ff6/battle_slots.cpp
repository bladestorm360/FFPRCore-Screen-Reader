#include "battle_slots.h"
#include "../../core/audio/sound.h"
#include "../../core/battle/battle.h"
#include "../../core/core.h"
#include "../../core/displayed_ui.h"
#include "../../core/frame.h"
#include "../../core/hooks.h"
#include "../../core/input/input.h"
#include "../../core/modtext.h"
#include "../../core/refs.h"
#include "../../core/say.h"
#include "../../core/settings.h"
#include "../../core/status/status.h"
#include "../../core/text.h"
#include "../../core/ui/mod_ui.h"
#include "../../core/ui_util.h"
#include "../../core/unity.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ffpr::ff6::slots {
namespace {
constexpr auto ff6 = game::kFF6;
ref::Class controller_class{"Last.UI.KeyInput", "BattleSlotController", ff6};
ref::Class reel_class{"Last.UI.KeyInput", "BattleSlotReelController", ff6};
ref::Class content_class{"Last.UI.KeyInput", "BattleSlotReelContentController", ff6};
ref::Class content_view_class{"Last.UI.KeyInput", "BattleSlotReelContentView", ff6};
ref::Class action_class{"System", "Action", ff6};
ref::Method show_method{controller_class, "Show", 2}, close_method{controller_class, "Close", 0};
ref::Method input_method{controller_class, "UpdateReelKeyInput", 0};
ref::Method stop_method{reel_class, "StopReel", 3}, invoke_method{action_class, "Invoke", 0};
ref::Field first_reel{controller_class, "firstReelController"};
ref::Field second_reel{controller_class, "secondReelController"};
ref::Field third_reel{controller_class, "thirdReelController"};
ref::Field* const reels[]{&first_reel, &second_reel, &third_reel};
ref::Field state_field{controller_class, "stateMachine"}, confirm_action{controller_class, "onConfirmAction"};
ref::Field first_result{controller_class, "firstStopDesign"}, second_result{controller_class, "secondStopDesign"};
ref::Field content_list{reel_class, "contentList"}, stop_y{reel_class, "stopContentLocalPositionY"};
ref::Field design_list{reel_class, "designPatternList"};
ref::Field content_view{content_class, "view"}, design{content_class, "designPattern"};
ref::Field rect{content_view_class, "rectTransform"};

void (*original_show)(void*, void*, void*, const void*) = nullptr;
void (*original_close)(void*, const void*) = nullptr;
void (*original_input)(void*, const void*) = nullptr;
int (*original_stop)(void*, bool, int, bool, const void*) = nullptr;
bool attached = false;

struct Outcome {
    Combination symbols;
    const wchar_t* message;
    const wchar_t* label = nullptr;
};
using enum Symbol;
constexpr Outcome outcomes[]{
    {{Bahamut, Bahamut, Bahamut}, L"MSG_MAGIC_NAME_105"},
    {{Diamond, Diamond, Diamond}, L"MSG_MAGIC_NAME_143"},
    {{Airship, Airship, Airship}, L"MSG_MAGIC_NAME_142"},
    {{Chocobo, Chocobo, Chocobo}, L"MSG_MAGIC_NAME_141"},
    {{Bar, Bar, Bar}, nullptr, L"Random esper"},
    {{Seven, Seven, Seven}, L"MSG_MAGIC_NAME_144"},
    {{Diamond, Chocobo, Bar}, L"MSG_MAGIC_NAME_145"}
};

struct Session {
    void* owner = nullptr; // owner-thread identity, compared with the current hook receiver
    uint64_t generation = 0;
    bool offered = false;
    const Outcome* selected = nullptr;
    double deadline = 0;
    int last_reel = -1;
    Symbol last_timing = Unknown;
};
Session session;

// Exists only around the synchronous native confirmation delegate. StopReel
// can then use its native hit branch for this specific reel and symbol.
struct StopRequest {
    void* reel = nullptr;
    Symbol desired = Unknown;
    Symbol result = Unknown;
};
StopRequest* requested_stop = nullptr;

Symbol symbol(int value)
{
    return value >= int(Diamond) && value <= int(Seven) ? static_cast<Symbol>(value) : Unknown;
}

struct Window {
    struct Item { float y; Symbol symbol; };
    std::array<Item, 5> rows{};
    int count = 0;

    void add(float y, Symbol value)
    {
        auto last = rows.begin() + count;
        auto at = std::upper_bound(rows.begin(), last, y, [](float v, const auto& row) { return v < row.y; });
        if (at == rows.end()) return;
        if (last == rows.end()) --last;
        else ++count;
        std::move_backward(at, last, last + 1);
        *at = {y, value};
    }
    bool contains(Symbol value) const
    {
        return std::any_of(rows.begin(), rows.begin() + count, [&](const auto& row) { return row.symbol == value; });
    }
};

Window stop_window(void* reel)
{
    if (!reel) return {};
    const float line = ref::rd<float>(reel, stop_y);
    auto* contents = ref::rd<void*>(reel, content_list);
    const int count = unity::list_count(contents);
    Window window;
    if (count < 1 || count > 32 || !std::isfinite(line)) return {};
    // The native stop picks the first piece above this line. Its assist
    // branch can select the requested symbol from the first five pieces.
    for (int i = 0; i < count; ++i) {
        auto* piece = unity::list_at(contents, i);
        auto* transform = ref::rd<void*>(ref::rd<void*>(piece, content_view), rect);
        if (!transform) return {};
        const float y = unity::local_position(transform).y;
        if (!std::isfinite(y)) return {};
        if (y > line) window.add(y, symbol(ref::rd<int>(piece, design)));
    }
    return window;
}

std::array<unsigned, 3> available_symbols(void* owner)
{
    std::array<unsigned, 3> result{};
    for (int i = 0; i < 3; ++i) {
        auto* designs = ref::rd<void*>(ref::rd<void*>(owner, *reels[i]), design_list);
        const int count = unity::list_count(designs);
        if (count < 1 || count > 32) return {};
        for (int j = 0; j < count; ++j) {
            const auto value = symbol(unity::list_value<int>(designs, j));
            if (value != Unknown) result[i] |= 1u << int(value);
        }
    }
    return result;
}

void offer_outcomes(void* owner)
{
    if (ui::any_modal_open()) return;
    session.offered = true;
    const auto available = available_symbols(owner);
    std::vector<std::wstring> labels;
    std::vector<const Outcome*> options;
    for (const auto& row : outcomes) {
        if (!(available[0] & (1u << int(row.symbols[0]))) ||
            !(available[1] & (1u << int(row.symbols[1]))) ||
            !(available[2] & (1u << int(row.symbols[2])))) continue;
        auto label = row.label ? T(row.label) : text::strip_markup(status::game_message(row.message));
        if (label.empty() || label == (row.message ? row.message : L"")) continue;
        labels.push_back(std::move(label));
        options.push_back(&row);
    }
    if (labels.empty()) return;
    const auto generation = session.generation;
    ui::mod_menu::open_choices(T(L"Choose Slots outcome"), std::move(labels),
        [generation, options = std::move(options)](int index) {
            if (generation != session.generation || index < 0 || index >= static_cast<int>(options.size())) return;
            session.selected = options[index];
            session.deadline = frame::now() + 8;
        });
}

void retire()
{
    if (session.offered) ui::mod_menu::dismiss_choices();
    const auto generation = session.generation + 1;
    session = {};
    session.generation = generation;
}

void show(void* owner, void* selected, void* cancel, const void* method)
{
    original_show(owner, selected, cancel, method);
    if (frame::on_main_thread()) hooks::guarded("FF6.Slots.Show", [&] {
        retire();
        session.owner = owner;
    });
}

void close(void* owner, const void* method)
{
    if (frame::on_main_thread() && owner == session.owner)
        hooks::guarded("FF6.Slots.Close", &retire);
    original_close(owner, method);
}

int stop(void* reel, bool hit, int pattern, bool eye_catching, const void* method)
{
    auto* request = frame::on_main_thread() ? requested_stop : nullptr;
    if (!request || request->reel != reel)
        return original_stop(reel, hit, pattern, eye_catching, method);
    const auto result = original_stop(reel, true, int(request->desired), eye_catching, method);
    request->result = symbol(result);
    return result;
}

bool observe_input(void* owner)
{
    if (!attached || owner != session.owner || !battle::battle_presentation_ready() ||
        !input::game_window_focused() || ui::any_modal_open() || input::suppress_game_input())
        return false;
    const bool automatic = settings::get_bool(automatic_setting, false);
    const bool timing = settings::get_bool(timing_setting, false);
    if (!automatic && !timing) return false;
    const int index = ui::state_tag(owner, state_field) - 1;
    if (index < 0 || index > 2 || !displayed::container_visible(owner)) return false;
    if (index == 0 && automatic && !session.offered) {
        offer_outcomes(owner);
        if (ui::any_modal_open()) return true;
    }
    if (!timing && (!automatic || !session.selected)) return false;

    // The original update has already rotated the reel this frame. Observe
    // the same positions the native input is about to use.
    auto* reel = ref::rd<void*>(owner, *reels[index]);
    const auto window = stop_window(reel);
    const Combination stopped{
        index > 0 ? symbol(ref::rd<int>(owner, first_result)) : Unknown,
        index > 1 ? symbol(ref::rd<int>(owner, second_result)) : Unknown, Unknown
    };
    if (automatic && session.selected) {
        // A native stop from another input source can advance the reel while
        // the assist is waiting. Verify the stopped prefix before proceeding.
        if (frame::now() >= session.deadline ||
            !std::equal(stopped.begin(), stopped.begin() + index, session.selected->symbols.begin())) {
            session.selected = nullptr;
            say(T(L"Automatic matching unavailable."), false);
            return false;
        }
        const auto desired = session.selected->symbols[index];
        if (!window.contains(desired)) return true;
        auto* action = ref::rd<void*>(owner, confirm_action);
        if (!action) return true;
        StopRequest request{reel, desired};
        requested_stop = &request;
        ref::call<void>(invoke_method, action);
        requested_stop = nullptr;
        if (request.result != desired) {
            session.selected = nullptr;
            say(T(L"Automatic matching unavailable."), false);
        } else if (index == 2) {
            session.selected = nullptr;
            say(T(L"Slots matched. Press Confirm."), false);
        } else {
            session.deadline = frame::now() + 8;
        }
        return true;
    }

    const auto current = window.count ? window.rows[0].symbol : Unknown;
    const auto target = timing && timing_match(index, current, stopped) ? current : Unknown;
    if (target != Unknown && (index != session.last_reel || target != session.last_timing) &&
        !sound::play_timing_cue()) say(T(L"Go now."), false);
    session.last_reel = index;
    session.last_timing = target;
    return false;
}

void update_input(void* owner, const void* method)
{
    const bool handled = frame::on_main_thread() &&
        hooks::guarded_r("FF6.Slots.Input", false, [&] { return observe_input(owner); });
    if (!handled) original_input(owner, method);
}

int install()
{
    if (!invoke_method.ptr()) return 0;
    int count = hooks::attach(show_method, &show, &original_show) ? 1 : 0;
    if (hooks::attach(close_method, &close, &original_close)) ++count;
    if (hooks::attach(stop_method, &stop, &original_stop)) ++count;
    if (hooks::attach(input_method, &update_input, &original_input)) ++count;
    attached = count == 4;
    events::on(events::Kind::BattleEnd, &retire);
    return count;
}
core::Install slot_assist{"FF6.Slots", &install, 511, ff6};
}
}
