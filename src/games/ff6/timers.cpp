// T reads the current screen's native countdown. Ctrl+T targets battle.
#include "../../core/ui/battle_timer_reader.h"
#include "../../core/log.h"

namespace ffpr::ff6 {
namespace {

constexpr auto k6 = game::kFF6;
ref::Class kTimerManager{"Last.Management", "TimerInstanceManager", k6};
ref::Class kGlobalTimer{"Last.Timer", "GrobalTimer", k6};
ref::Field fGlobalTimer{kTimerManager, "<GrobalTimer>k__BackingField"};
ref::Field fDisplayTimer{kGlobalTimer, "<IsDisplayUI>k__BackingField"};
ref::Class kFieldScreenTimerManager{"Last.Management", "ScreenTimerManager", k6};
ref::Field fFieldTimerController{kFieldScreenTimerManager, "timerController"};

bool global_timer_wants_display()
{
    // Both native screen managers require a global timer with IsDisplayUI.
    // A widget can retain its last digits when FinishTimer removes that owner.
    auto* manager = il2cpp::read_static_ptr(kTimerManager.get(), "instance");
    if (!kTimerManager.is(manager)) return false;
    auto* timer = ref::rd<void*>(manager, fGlobalTimer);
    return kGlobalTimer.is(timer) && ref::rd<bool>(timer, fDisplayTimer);
}

std::wstring displayed_field_time()
{
    auto* singleton = il2cpp::class_parent(kFieldScreenTimerManager.get());
    auto* manager = il2cpp::read_static_ptr(singleton, "instance");
    if (!kFieldScreenTimerManager.is(manager) || !unity::alive(manager)) return {};
    return battle_timer::displayed_screen_time(ref::rd<void*>(manager, fFieldTimerController));
}

std::wstring read_screen_countdown(bool in_battle)
{
    const bool requested = global_timer_wants_display();
    auto time = requested ? (in_battle ? battle_timer::displayed_battle_time() : displayed_field_time()) : std::wstring{};
    LOGF("[FF6Timer] context=%s native_display=%d visible_digits=%d",
         in_battle ? "battle" : "field", requested, !time.empty());
    return time;
}

int install()
{
    actions::define("TimerHelper.AnnounceActiveTimers", [] {
        const bool battle_ready = battle::battle_presentation_ready();
        if (!battle_ready && battle::in_battle()) return;
        const auto time = hooks::guarded_r("FF6.TimerHelper.AnnounceActiveTimers", std::wstring{},
            [battle_ready] { return read_screen_countdown(battle_ready); });
        say(time.empty() ? T(L"No active timers") : time, true);
    });
    input::add_binding(input::Key::T, input::Mod::None, input::Context::Global, "TimerHelper.AnnounceActiveTimers",
                       "Announce active timers");
    battle_timer::install("FF6.TimerHelper.AnnounceBattleTimer", [] { return read_screen_countdown(true); });
    return 0;
}

core::Install s_install{"FF6.Timers", &install, 505, k6};

} // namespace
} // namespace ffpr::ff6
