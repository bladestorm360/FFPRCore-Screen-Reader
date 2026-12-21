// T reads native displayed countdowns on request. Ctrl+T reads the battle countdown.
#include <cstdint>
#include <string>
#include "../../core/core.h"
#include "../../core/game.h"
#include "../../core/hooks.h"
#include "../../core/modtext.h"
#include "../../core/refs.h"
#include "../../core/say.h"
#include "../../core/text.h"
#include "../../core/unity.h"
#include "../../core/field/object_cache.h"
#include "../../core/input/input.h"
#include "../../core/ui/battle_timer_reader.h"

namespace ffpr::ff6 {
namespace {

constexpr uint8_t k6 = game::kFF6;

ref::Class  kFieldTimer{"Last.UI.Common.Map", "FieldGrobalTimer", k6};
ref::Field  fFieldTimerKeyText{kFieldTimer, "keyText"};
ref::Field  fFieldTimerTouchText{kFieldTimer, "touchText"};

/// TimerHelper.GetTextSafe: the text, trimmed.
std::wstring text_of(void* text_component)
{
    return text_component ? text::trim(unity::ui_text(text_component)) : std::wstring();
}

/// FormatFieldTimerString ("5:30" style).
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
        bool ok = hooks::guarded_r("FF6.TimerHelper.AnnounceActiveTimers", false, [] {
            announce_active_timers();
            return true;
        });
        if (!ok) ffpr::say(T(L"Error reading timers"), true);
    });
    input::add_binding(input::Key::T, input::Mod::None, input::Context::Global, "TimerHelper.AnnounceActiveTimers",
                       "Announce active timers");
    battle_timer::install("FF6.TimerHelper.AnnounceBattleTimer");
    return 0;
}

core::Install s_install{"FF6.Timers", &install, 505, game::kFF6};

} // namespace
} // namespace ffpr::ff6
