#pragma once
#include "../battle/battle.h"
#include "../core.h"
#include "../displayed_ui.h"
#include "../game.h"
#include "../hooks.h"
#include "../input/input.h"
#include "../modtext.h"
#include "../refs.h"
#include "../say.h"
#include "../text.h"
#include "../unity.h"

namespace ffpr::battle_timer {
inline constexpr uint8_t kGames = game::kFF5 | game::kFF6;
inline ref::Class kBattleTimerManager{"Last.Management", "BattleScreenTimerManager", kGames};
inline ref::Field fBattleTimerController{kBattleTimerManager, "timerController"};
inline ref::Class  kScreenTimer{"Last.UI", "ScreenTimerController", kGames};
inline ref::Field  fScreenTimerView{kScreenTimer, "view"};
inline ref::Class  kScreenTimerView{"Last.UI", "ScreenTimerView", kGames};
inline ref::Field  fPlayTimeMinuteText{kScreenTimerView, "playTimeMinuteText"};
inline ref::Field  fPlayTimeSecondText{kScreenTimerView, "playTimeSecondText"};
inline ref::Field  fCanvasGroup{kScreenTimerView, "canvasGroup"};
inline ref::Class  kCanvasGroup{"UnityEngine", "CanvasGroup", kGames};
inline ref::Method mCanvasGroupAlpha{kCanvasGroup, "get_alpha", 0};

/// int.TryParse (invariant digits, optional sign and surrounding whitespace).
inline bool try_parse_int(const std::wstring& s, int& out)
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

/// FormatTimeString.
inline std::wstring format_time(const std::wstring& minutes, const std::wstring& seconds)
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

inline std::wstring displayed_screen_time(void* timer)
{
    if (!displayed::container_visible(timer)) return {};
    auto* view = ref::rd<void*>(timer, fScreenTimerView);
    if (!displayed::container_visible(view)) return {};
    auto* group = ref::rd<void*>(view, fCanvasGroup);
    if (!unity::alive(group) || !(ref::call<float>(mCanvasGroupAlpha, group) > 0.0f)) return {};

    const auto minutes = displayed::text(ref::rd<void*>(view, fPlayTimeMinuteText));
    const auto seconds = displayed::text(ref::rd<void*>(view, fPlayTimeSecondText));
    int min = 0, sec = 0;
    if (!try_parse_int(minutes, min) || min < 0 || !try_parse_int(seconds, sec) || sec < 0 || sec > 59) return {};
    return format_time(minutes, seconds);
}

inline std::wstring displayed_battle_time()
{
    // The native battle menu owns and updates this one widget.
    auto* singleton = il2cpp::class_parent(kBattleTimerManager.get());
    auto* manager = il2cpp::read_static_ptr(singleton, "instance");
    if (!kBattleTimerManager.is(manager) || !unity::alive(manager)) return {};
    return displayed_screen_time(ref::rd<void*>(manager, fBattleTimerController));
}

inline void install(const char* fault_label, std::wstring (*read_time)() = displayed_battle_time)
{
    actions::define("TimerHelper.AnnounceBattleTimer", [fault_label, read_time] {
        // Battle submenus can own the Information or Status input context while
        // the native timer is still visible. Input drops the chord during loads.
        if (!battle::battle_presentation_ready()) return;
        const auto time = hooks::guarded_r(fault_label, std::wstring{}, read_time);
        ffpr::say(time.empty() ? T(L"No battle timer displayed") : time, true);
    });
    input::add_binding(input::Key::T, input::Mod::Ctrl, input::Context::Global,
                       "TimerHelper.AnnounceBattleTimer", "Read battle timer");
}

} // namespace ffpr::battle_timer
