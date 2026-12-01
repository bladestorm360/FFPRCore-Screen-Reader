// T reads native displayed countdowns on request, with FFIV and FFV wording.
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

namespace ffpr::ff6 {
namespace {

constexpr uint8_t k6 = game::kFF6;

ref::Class  kScreenTimer{"Last.UI", "ScreenTimerController", k6};
ref::Field  fScreenTimerView{kScreenTimer, "view"};
ref::Class  kScreenTimerView{"Last.UI", "ScreenTimerView", k6};
ref::Field  fPlayTimeMinuteText{kScreenTimerView, "playTimeMinuteText"};
ref::Field  fPlayTimeSecondText{kScreenTimerView, "playTimeSecondText"};
ref::Field  fCanvasGroup{kScreenTimerView, "canvasGroup"};
ref::Class  kCanvasGroup{"UnityEngine", "CanvasGroup", k6};
ref::Method mCanvasGroupAlpha{kCanvasGroup, "get_alpha", 0};

ref::Class  kFieldTimer{"Last.UI.Common.Map", "FieldGrobalTimer", k6};
ref::Field  fFieldTimerKeyText{kFieldTimer, "keyText"};
ref::Field  fFieldTimerTouchText{kFieldTimer, "touchText"};

/// TimerHelper.GetTextSafe: the text, trimmed.
std::wstring text_of(void* text_component)
{
    return text_component ? text::trim(unity::ui_text(text_component)) : std::wstring();
}

/// int.TryParse (invariant digits, optional sign and surrounding whitespace).
bool try_parse_int(const std::wstring& s, int& out)
{
    std::wstring t = text::trim(s);
    if (t.empty()) return false;
    size_t i = 0;
    bool neg = false;
    if (t[0] == L'+' || t[0] == L'-') {
        neg = t[0] == L'-';
        i = 1;
    }
    if (i >= t.size()) return false;
    long long v = 0;
    for (; i < t.size(); ++i) {
        if (t[i] < L'0' || t[i] > L'9') return false;
        v = v * 10 + (t[i] - L'0');
        if (v > 2147483648LL) return false;
    }
    if (neg) v = -v;
    if (v > 2147483647LL || v < -2147483648LL) return false;
    out = static_cast<int>(v);
    return true;
}

/// FormatTimeString (FF4/FF5 wording).
std::wstring format_time(const std::wstring& minutes, const std::wstring& seconds)
{
    std::wstring result;
    int min = 0, sec = 0;
    if (!minutes.empty() && try_parse_int(minutes, min) && min > 0) {
        result += text::num(min);
        result += min == 1 ? L" " + T(L"minute") : L" " + T(L"minutes");
    }
    if (!seconds.empty() && try_parse_int(seconds, sec)) {
        if (!result.empty()) result += L" ";
        result += text::num(sec);
        result += sec == 1 ? L" " + T(L"second") : L" " + T(L"seconds");
    }
    if (result.empty()) {
        if (!minutes.empty()) result += minutes;
        if (!minutes.empty() && !seconds.empty()) result += L":";
        if (!seconds.empty()) result += seconds;
    }
    return result;
}

/// FormatFieldTimerString ("5:30" style).
std::wstring format_field_timer(const std::wstring& s)
{
    size_t colon = s.find(L':');
    if (colon != std::wstring::npos && s.find(L':', colon + 1) == std::wstring::npos)
        return format_time(s.substr(0, colon), s.substr(colon + 1));
    return TF(L"Timer: {0}", {s});
}

/// TimerHelper.AnnounceActiveTimers.
void announce_active_timers()
{
    std::wstring announcement;
    int count = 0;
    for (void* timer : field::cache::get_all(kScreenTimer)) {
        void* view = timer ? ref::rd<void*>(timer, fScreenTimerView) : nullptr;
        if (!view) continue;
        void* group = ref::rd<void*>(view, fCanvasGroup);
        if (!group || !(ref::call<float>(mCanvasGroupAlpha, group) > 0.0f)) continue;
        std::wstring minutes = text_of(ref::rd<void*>(view, fPlayTimeMinuteText));
        std::wstring seconds = text_of(ref::rd<void*>(view, fPlayTimeSecondText));
        if (minutes.empty() && seconds.empty()) continue;
        if (count > 0) announcement += L". ";
        announcement += format_time(minutes, seconds);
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
    return 0;
}

core::Install s_install{"FF6.Timers", &install, 505, game::kFF6};

} // namespace
} // namespace ffpr::ff6
