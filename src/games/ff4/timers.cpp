// T reads the native displayed countdowns on request.
#include <string>
#include "ff4.h"
#include "../../core/core.h"
#include "../../core/hooks.h"
#include "../../core/modtext.h"
#include "../../core/say.h"
#include "../../core/text.h"
#include "../../core/unity.h"
#include "../../core/field/object_cache.h"
#include "../../core/input/input.h"

namespace ffpr::ff4 {
namespace {

ref::Class  kScreenTimer{"Last.UI", "ScreenTimerController", game::kFF4};
ref::Field  fScreenTimerView{kScreenTimer, "view"};
ref::Class  kScreenTimerView{"Last.UI", "ScreenTimerView", game::kFF4};
ref::Field  fMinuteText{kScreenTimerView, "playTimeMinuteText"};
ref::Field  fSecondText{kScreenTimerView, "playTimeSecondText"};
ref::Field  fCanvasGroup{kScreenTimerView, "canvasGroup"};
ref::Class  kCanvasGroup{"UnityEngine", "CanvasGroup", game::kFF4};
ref::Method mGetAlpha{kCanvasGroup, "get_alpha", 0};

ref::Class  kFieldTimer{"Last.UI.Common.Map", "FieldGrobalTimer", game::kFF4};
ref::Field  fKeyText{kFieldTimer, "keyText"};
ref::Field  fTouchText{kFieldTimer, "touchText"};

std::wstring text_of(void* text_component)
{
    return text_component ? text::trim(unity::ui_text(text_component)) : std::wstring();
}

bool parse_int(const std::wstring& s, int& out)
{
    if (s.empty()) return false;
    try {
        size_t used = 0;
        out = std::stoi(s, &used);
        return used == s.size();
    } catch (...) {
        return false;
    }
}

/// TimerHelper.FormatTimeString
std::wstring format_time(const std::wstring& minutes, const std::wstring& seconds)
{
    std::wstring result;
    int min = 0;
    if (parse_int(minutes, min) && min > 0)
        result = text::num(min) + L" " + (min == 1 ? T(L"minute") : T(L"minutes"));
    int sec = 0;
    if (parse_int(seconds, sec)) {
        if (!result.empty()) result += L" ";
        result += text::num(sec) + L" " + (sec == 1 ? T(L"second") : T(L"seconds"));
    }
    if (result.empty()) {
        result = minutes;
        if (!minutes.empty() && !seconds.empty()) result += L":";
        result += seconds;
    }
    return result;
}

/// TimerHelper.FormatFieldTimerString ("5:30" style).
std::wstring format_field_timer(const std::wstring& timer_text)
{
    size_t colon = timer_text.find(L':');
    if (colon != std::wstring::npos && timer_text.find(L':', colon + 1) == std::wstring::npos)
        return format_time(timer_text.substr(0, colon), timer_text.substr(colon + 1));
    return TF(L"Timer: {0}", {timer_text});
}

/// TimerHelper.AnnounceActiveTimers
void announce_active_timers()
{
    std::wstring announcement;
    int count = 0;

    for (void* timer : field::cache::get_all(kScreenTimer)) {
        void* view = ref::rd<void*>(timer, fScreenTimerView);
        if (!view) continue;
        void* group = ref::rd<void*>(view, fCanvasGroup);
        if (!group || !(ref::call<float>(mGetAlpha, group) > 0.0f)) continue;
        std::wstring minutes = text_of(ref::rd<void*>(view, fMinuteText));
        std::wstring seconds = text_of(ref::rd<void*>(view, fSecondText));
        if (minutes.empty() && seconds.empty()) continue;
        if (count > 0) announcement += L". ";
        announcement += format_time(minutes, seconds);
        ++count;
    }

    for (void* timer : field::cache::get_all(kFieldTimer)) {
        if (!timer || !unity::active_in_hierarchy(timer)) continue;
        std::wstring t = text_of(ref::rd<void*>(timer, fKeyText));
        if (t.empty()) t = text_of(ref::rd<void*>(timer, fTouchText));
        if (t.empty()) continue;
        if (count > 0) announcement += L". ";
        announcement += format_field_timer(t);
        ++count;
    }

    ffpr::say(count > 0 ? announcement : T(L"No active timers"), true);
}

int install()
{
    actions::define("TimerHelper.AnnounceActiveTimers", [] {
        hooks::guarded("TimerHelper.AnnounceActiveTimers", [] { announce_active_timers(); });
    });
    input::add_binding(input::Key::T, input::Mod::None, input::Context::Global, "TimerHelper.AnnounceActiveTimers",
                       "Announce active timers");
    return 0;
}

core::Install s_install{"FF4.Timers", &install, 530, game::kFF4};

} // namespace
} // namespace ffpr::ff4
