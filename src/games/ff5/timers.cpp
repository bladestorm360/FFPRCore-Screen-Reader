// T reads native displayed countdowns. Ctrl+T reads the current battle timer.
// The mod menu uses native menu-state admission. Timer updates, scripted
// callbacks and cleanup stay with the game.
#include <cstdint>
#include <cmath>
#include <string>
#include "ff5_internal.h"
#include "karnak_escape.h"
#include "../../core/core.h"
#include "../../core/game.h"
#include "../../core/hooks.h"
#include "../../core/modtext.h"
#include "../../core/refs.h"
#include "../../core/say.h"
#include "../../core/text.h"
#include "../../core/unity.h"
#include "../../core/battle/battle.h"
#include "../../core/field/object_cache.h"
#include "../../core/field/field_api.h"
#include "../../core/field/map_state.h"
#include "../../core/input/input.h"
#include "../../core/ui/battle_timer_reader.h"
#include "../../core/ui/mod_ui.h"

namespace ffpr::ff5 {
namespace {

constexpr uint8_t k5 = game::kFF5;

ref::Class  kTimer{"Last.Timer", "Timer", k5};
ref::Field fRequired{kTimer, "requiredSec"}, fElapsed{kTimer, "elapsedSec"};
ref::Class kTimerManager{"Last.Management", "TimerInstanceManager", k5};
ref::Method mUpdateTimers{kTimerManager, "UpdateTimer", 1};
ref::Field fGlobalTimer{kTimerManager, "<GrobalTimer>k__BackingField"};
ref::Class kTimerStructure{"Last.Timer", "TimerStructure", k5};
ref::Field fTimer{kTimerStructure, "<Timer>k__BackingField"};

ref::Class  kFieldTimer{"Last.UI.Common.Map", "FieldGrobalTimer", k5};
ref::Field  fFieldTimerKeyText{kFieldTimer, "keyText"};
ref::Field  fFieldTimerTouchText{kFieldTimer, "touchText"};

using UpdateTimers = void (*)(void*, int32_t, const void*);
UpdateTimers o_update_timers = nullptr;
void d_update_timers(void* self, int32_t state, const void* mi)
{
    // Keep the timer manager's cleanup and per-timer state filtering native.
    // Pass the native menu state only on branches that tick gameplay clocks.
    o_update_timers(self, timer_update_state(state, ui::mod_menu::is_open()), mi);
}

/// FormatFieldTimerString.
std::wstring format_field_timer(const std::wstring& s)
{
    size_t colon = s.find(L':');
    if (colon != std::wstring::npos && s.find(L':', colon + 1) == std::wstring::npos)
        return battle_timer::format_time(s.substr(0, colon), s.substr(colon + 1));
    return TF(L"Timer: {0}", {s});
}

/// TimerHelper.AnnounceActiveTimers.
void announce_active_timers()
{
    std::wstring announcement;
    int count = 0;
    for (void* timer : field::cache::get_all(battle_timer::kScreenTimer)) {
        void* view = timer ? ref::rd<void*>(timer, battle_timer::fScreenTimerView) : nullptr;
        if (!view) continue;
        void* group = ref::rd<void*>(view, battle_timer::fCanvasGroup);
        if (!group || !(ref::call<float>(battle_timer::mCanvasGroupAlpha, group) > 0.0f)) continue;
        std::wstring minutes = text_of(ref::rd<void*>(view, battle_timer::fPlayTimeMinuteText));
        std::wstring seconds = text_of(ref::rd<void*>(view, battle_timer::fPlayTimeSecondText));
        if (minutes.empty() && seconds.empty()) continue;
        if (count > 0) announcement += L". ";
        announcement += battle_timer::format_time(minutes, seconds);
        ++count;
    }
    for (void* timer : field::cache::get_all(kFieldTimer)) {
        if (!timer || !unity::active_in_hierarchy(timer)) continue;
        std::wstring s = text_of(ref::rd<void*>(timer, fFieldTimerKeyText));
        if (s.empty()) s = text_of(ref::rd<void*>(timer, fFieldTimerTouchText));
        if (s.empty()) continue;
        if (count > 0) announcement += L". ";
        announcement += format_field_timer(s);
        ++count;
    }
    ffpr::say(count > 0 ? announcement : T(L"No active timers"), true);
}

int install()
{
    actions::define("TimerHelper.AnnounceActiveTimers", [] {
        bool ok = hooks::guarded_r("FF5.TimerHelper.AnnounceActiveTimers", false, [] {
            announce_active_timers();
            return true;
        });
        if (!ok) ffpr::say(T(L"Error reading timers"), true);
    });
    queries::define("FF5.KarnakEscape.Active", [] {
        if ((!queries::is("GameStatePatches.IsFieldNavigationReady") && !battle::battle_presentation_ready()) ||
            !::ff5::karnak::is_castle(field::current_map_id())) return false;
        return field::map_state::scenario_flag(46) == 1 &&
               field::map_state::scenario_flag(47) == 0 && karnak_seconds_remaining().value_or(0) > 0;
    });
    input::add_binding(input::Key::T, input::Mod::None, input::Context::Global, "TimerHelper.AnnounceActiveTimers",
                       "Announce active timers");
    battle_timer::install("FF5.TimerHelper.AnnounceBattleTimer");
    return hooks::attach(mUpdateTimers, &d_update_timers, &o_update_timers) ? 1 : 0;
}

core::Install s_install{"FF5.Timers", &install, 505, game::kFF5};

} // namespace

std::optional<int> karnak_seconds_remaining()
{
    return hooks::guarded_r("FF5.Timers.Karnak", std::optional<int>{}, []() -> std::optional<int> {
        if (fGlobalTimer.get() < 0 || fTimer.get() < 0 || fRequired.get() < 0 || fElapsed.get() < 0) return {};
        auto* manager = il2cpp::read_static_ptr(kTimerManager.get(), "instance");
        auto* global = ref::rd<void*>(manager, fGlobalTimer);
        auto* timer = ref::rd<void*>(global, fTimer);
        if (!timer || ref::rd<float>(timer, fRequired) != 600.f) return {};
        const auto elapsed = ref::rd<float>(timer, fElapsed);
        if (!std::isfinite(elapsed) || elapsed < 0.f || elapsed > 600.f) return {};
        return static_cast<int>(std::ceil(600.f - elapsed));
    });
}
} // namespace ffpr::ff5
