// Ports FF1 Patches/TitleMenuPatches.cs (initial focus of the title menus, the title command
// count for "(n of N)") and Patches/TitleScreenPatches.cs (the "Press any button" prompt and the
// menu-state clear when the title main menu enables).
#include <string>
#include "core.h"
#include "game.h"
#include "hooks.h"
#include "log.h"
#include "modtext.h"
#include "refs.h"
#include "say.h"
#include "text.h"
#include "ui_util.h"
#include "unity.h"
#include "displayed_ui.h"
#include "dialogue/dialogue.h"
#include "field/scene_events.h"
#include "field/object_cache.h"
#include "system/system.h"

namespace ffpr::dialogue {
namespace {

ref::Class kTitleWindow{"Last.UI.KeyInput", "TitleWindowController"};
ref::Class kTitleWindowView{"Last.UI.KeyInput", "TitleWindowView"};
ref::Class kTitleCommand{"Last.UI.KeyInput", "TitleMenuCommandController"};
ref::Class kTouchTitleCommand{"Last.UI.Touch", "TitleMenuCommandController"};
ref::Class kCinematicTitleWindow{"Last.UI.KeyInput", "TitleWindowController", game::kFF5 | game::kFF6};
ref::Class kTitleMenuView{"Last.UI.KeyInput", "TitleMenuCommandView", game::kFF5 | game::kFF6};
ref::Class kTitleRow{"Last.UI.KeyInput", "TitleCommandContentView", game::kFF5 | game::kFF6};
ref::Class kTitleFade{"System.Fade", "FadeManager", game::kFF5 | game::kFF6};
ref::Class kSplashStep{"Last.UI", "SplashController.<PlaySplash>d__31", game::kFF5 | game::kFF6};
ref::Class kSplashLogo{"Last.UI", "SplashLogoView", game::kFF5 | game::kFF6};

ref::Field fTitleCommandController{kTitleWindow, "commandController"};
ref::Field fTitleView{kTitleWindow, "view"};
ref::Field fTitleStartText{kTitleWindowView, "startText"};
ref::Field fTitleCopyright{kTitleWindowView, "copyrightText"};
ref::Field fTitleLogo{kTitleWindowView, "logoImage"};
ref::Field fTitleMenu{kTitleWindowView, "menuParent"};
ref::Field fTitleKeyReleased{kCinematicTitleWindow, "keyReleased"};
ref::Field fTitleCommandView{kTitleCommand, "view"};
ref::Field fTitleMainMenu{kTitleMenuView, "mainMenuParent"};
ref::Field fTitleRowText{kTitleRow, "nameText"};
ref::Field fTitleCursor{kTitleCommand, "selectCursor"};
ref::Field fTitleActiveContents{kTitleCommand, "activeContents"};
ref::Field fSplashState{kSplashStep, "<>1__state"};
ref::Field fSplashPresentation{kSplashStep, "splashLogoView"};
ref::Field fSplashText{kSplashLogo, "splashText"};
ref::Field fSplashImage{kSplashLogo, "image"};

ref::Method mInitSelect{kTitleWindow, "InitSelect", 0};
ref::Method mUpdateSelect{kCinematicTitleWindow, "UpdateSelect", 0};
ref::Method mTitleFadeFinished{kTitleFade, "IsFadeFinish", 0};
ref::Method mSplashStep{kSplashStep, "MoveNext", 0};
ref::Method mInitializeOption{kTitleWindow, "InitializeOption", 0};
ref::Method mInitializeExtra{kTitleWindow, "InitializeExtra", 0};
ref::Method mSetEnableMainMenu{kTitleCommand, "SetEnableMainMenu", 1};
ref::Method mTouchSetEnableMainMenu{kTouchTitleCommand, "SetEnableMainMenu", 1};
ref::Method mInitNone{kTitleWindow, "InitNone", 0};
ref::Method mInitShortcut{kTitleWindow, "InitShortcutCommand", 0};
ref::Method mUpdateNone{kTitleWindow, "UpdateNone", 0};
ref::Method mUpdateShortcut{kTitleWindow, "UpdateShortcutCommand", 0};

void dismiss_press_prompt();
void* g_pending_main_focus = nullptr; // Compared and read only on native title callbacks.
void* g_pending_main_command = nullptr; // Identity only. Never dereferenced.
bool g_title_brand_pending = false;
bool g_title_credit_pending = false;

void cancel_main_focus()
{
    g_pending_main_focus = nullptr;
    g_pending_main_command = nullptr;
}

std::wstring take_title_brand(void* view)
{
    if (!g_title_brand_pending) return {};
    void* sprite = displayed::image_sprite(ref::rd<void*>(view, fTitleLogo));
    if (!sprite) return {};
    const auto name = unity::name(sprite);
    if (name != L"TitleLogoImage" && name != L"TitleLogoImage_EN" && name != L"TitleLogoImage_ZH-CH") return {};
    g_title_brand_pending = false;
    return game::is(game::Id::FF5) ? L"Final Fantasy V" : L"Final Fantasy VI";
}

std::wstring take_title_credit(void* view)
{
    if (!g_title_credit_pending) return {};
    auto credit = displayed::text(ref::rd<void*>(view, fTitleCopyright));
    if (text::is_blank(credit)) return {};
    g_title_credit_pending = false;
    return credit;
}

void append_title_part(std::wstring& line, const std::wstring& part)
{
    if (part.empty()) return;
    if (!line.empty()) {
        if (line.back() != L'.' && line.back() != L'!' && line.back() != L'?' &&
            line.back() != L'。' && line.back() != L'！' && line.back() != L'？') line += L'.';
        line += L' ';
    }
    line += part;
}

// --- TitleMenuReader ------------------------------------------------------------------------

// AnnounceFocus: the initially-focused item of the title menus. Both menus are drawn by the same
// TitleMenuCommandController; the initial cursor placement never fires Cursor.NextIndex, so the
// per-state Init callbacks reuse the generic cursor reader.
//   InitSelect       -> the main menu (first entry AND back-out)
//   InitializeOption -> the Options list
//   InitializeExtra  -> the Extras list
void announce_focus(void* inst, const char* source)
{
    if (!unity::alive(inst) || !unity::active_in_hierarchy(inst)) return;
    void* cmd = ref::rd<void*>(inst, fTitleCommandController);
    if (!cmd) return;
    field::cache::register_object(kTitleWindow, inst);
    field::cache::register_object(kTitleCommand, cmd);
    void* cur = ref::rd<void*>(cmd, fTitleCursor);
    if (!cur) return;
    LOGF("[Title] Announcing initial title-menu focus via %s", source);
    system::wait_and_read_cursor(cur);
}

using Void_t = void (*)(void* self, const void* mi);
Void_t o_InitSelect;
Void_t o_UpdateSelect;
Void_t o_InitializeOption;
Void_t o_InitializeExtra;

void d_InitSelect(void* self, const void* mi)
{
    timing::mark("Title select begin");
    { timing::Scope native("Title InitSelect",timing::Kind::Original);
      o_InitSelect(self, mi); }
    hooks::guarded("Title.InitSelect", [&] {
        if (!kTitleWindow.is(self)) return;
        dismiss_press_prompt();
        if (game::flags().title_idle_cinematic) {
            g_pending_main_focus = self;
            g_pending_main_command = ref::rd<void*>(self, fTitleCommandController);
        } else {
            announce_focus(self, "InitSelect");
        }
    });
    timing::mark("Title select ready");
}

void d_UpdateSelect(void* self, const void* mi)
{
    { timing::Scope native("Title UpdateSelect", timing::Kind::Original);
      o_UpdateSelect(self, mi); }
    if (!self || g_pending_main_focus != self) return;
    hooks::guarded("Title.UpdateSelect", [=] {
        // The skip input is owned by the cinematic/press screen. Native title input
        // waits for release and its command handler independently waits for this fade.
        if (!ref::rd<bool>(self, fTitleKeyReleased) || !unity::active_in_hierarchy(self)) return;
        void* view = ref::rd<void*>(self, fTitleView);
        if (!unity::active_in_hierarchy(ref::rd<void*>(view, fTitleMenu))) return;
        void* cmd = ref::rd<void*>(self, fTitleCommandController);
        void* command_view = ref::rd<void*>(cmd, fTitleCommandView);
        if (!unity::active_in_hierarchy(ref::rd<void*>(command_view, fTitleMainMenu))) return;
        void* fade = ref::instance(kTitleFade);
        if (!fade || !ref::call<bool>(mTitleFadeFinished, fade)) return;

        void* cursor = ref::rd<void*>(cmd, fTitleCursor);
        if (!cursor) return;
        void* list = ref::rd<void*>(cmd, fTitleActiveContents);
        const int count = unity::list_count(list);
        const int index = ui::cursor_index(cursor);
        if (index < 0 || index >= count) return;
        void* row = unity::list_at(list, index);
        auto line = displayed::text(ref::rd<void*>(row, fTitleRowText));
        if (text::is_blank(line)) return;
        cancel_main_focus();
        field::cache::register_object(kTitleWindow, self);
        field::cache::register_object(kTitleCommand, cmd);
        auto focus = take_title_brand(view);
        append_title_part(focus, ui::menu_position(line, index, count));
        LOGF("[Title] Announcing initial title-menu focus after native input readiness");
        ffpr::say(focus, true);
    });
}

void d_InitializeOption(void* self, const void* mi)
{
    if (g_pending_main_focus == self) cancel_main_focus();
    o_InitializeOption(self, mi);
    hooks::guarded("Title.InitializeOption", [&] { announce_focus(self, "InitializeOption"); });
}

void d_InitializeExtra(void* self, const void* mi)
{
    if (g_pending_main_focus == self) cancel_main_focus();
    o_InitializeExtra(self, mi);
    hooks::guarded("Title.InitializeExtra", [&] { announce_focus(self, "InitializeExtra"); });
}

// --- TitleScreenPatches -------------------------------------------------------------------------
//
// All six UpdateNone bodies inline SetEnableStartObject after fade/preload
// readiness. Observe that native producer AFTER it activates view.startParent;
// Indicator.Hide is too early and needlessly requires a later frame/scene cache.
// Only the native press phase owns the intro screen's prompt, artwork and credit.
// Native phase updates also own delayed renderer readiness, without a frame deadline.
// FF5/FF6 own cinematic timing; no mod timer predicts when their prompt appears.
bool g_press_prompt_armed = false;
bool g_title_main_menu_shown = false;
void* g_prompt_controller = nullptr; // native owner only; checked before reading

void dismiss_press_prompt()
{
    g_title_main_menu_shown = true;
    g_press_prompt_armed = false;
    g_prompt_controller = nullptr;
}

bool title_screen_pending()
{
    return g_press_prompt_armed || ((g_title_brand_pending || g_title_credit_pending) && !g_title_main_menu_shown);
}

// Read the live title presentation after the game has put up its press prompt.
// Late artwork or legal text can follow as a continuation of that presentation.
void speak_press_prompt_if_shown(void* ctrl)
{
    if (!title_screen_pending() || g_title_main_menu_shown || !ctrl ||
        ctrl != g_prompt_controller || !unity::alive(ctrl)) return;
    void* view = ref::rd<void*>(ctrl, fTitleView);
    const bool first = g_press_prompt_armed;
    std::wstring prompt;
    if (first) {
        prompt = displayed::text(ref::rd<void*>(view, fTitleStartText));
        if (text::is_blank(prompt)) return;
        g_press_prompt_armed = false;
        LOGW(L"[Title] press prompt shown, text=", prompt.c_str());
    }
    auto line = take_title_brand(view);
    append_title_part(line, prompt);
    append_title_part(line, take_title_credit(view));
    if (!line.empty()) ffpr::say(line, first);
}

void arm_for_controller(void* ctrl)
{
    cancel_main_focus();
    if (ctrl && kTitleWindow.is(ctrl)) {
        field::cache::register_object(kTitleWindow, ctrl);
        if (void* cmd = ref::rd<void*>(ctrl, fTitleCommandController)) field::cache::register_object(kTitleCommand, cmd);
    }
    g_press_prompt_armed = true;
    g_title_main_menu_shown = false;
    g_prompt_controller = ctrl;
}

Void_t o_InitNone, o_InitShortcut, o_UpdateNone, o_UpdateShortcut;
void d_InitNone(void* self, const void* mi)
{
    o_InitNone(self, mi);
    hooks::guarded("Title.InitNone", [=] {
        if (kTitleWindow.is(self)) arm_for_controller(self);
    });
}

void d_InitShortcut(void* self, const void* mi)
{
    o_InitShortcut(self, mi);
    hooks::guarded("Title.InitShortcut", [=] {
        if (kTitleWindow.is(self)) {
            arm_for_controller(self);
            speak_press_prompt_if_shown(self);
        }
    });
}

void d_UpdateNone(void* self, const void* mi)
{
    { timing::Scope native("Title UpdateNone",timing::Kind::Original);
      o_UpdateNone(self, mi); }
    if (!title_screen_pending() || (g_prompt_controller && self != g_prompt_controller)) return;
    hooks::guarded("Title.UpdateNone", [=] {
        if (!kTitleWindow.is(self)) return;
        if (!g_prompt_controller) arm_for_controller(self);
        speak_press_prompt_if_shown(self);
    });
}

void d_UpdateShortcut(void* self, const void* mi)
{
    o_UpdateShortcut(self, mi);
    if (!title_screen_pending() || (g_prompt_controller && self != g_prompt_controller)) return;
    hooks::guarded("Title.UpdateShortcut", [=] {
        if (!kTitleWindow.is(self)) return;
        if (!g_prompt_controller) arm_for_controller(self);
        speak_press_prompt_if_shown(self);
    });
}

// TitleMenuCommandController.SetEnableMainMenu postfix (KeyInput and Touch).
void set_enable_main_menu_postfix(bool is_enable)
{
    if (!is_enable) return;
    dismiss_press_prompt();
    menu_state::reset_all();
    actions::run("BattleResultPatches.ClearAllBattleMenuFlags");
}

using SetEnable_t = void (*)(void* self, bool is_enable, const void* mi);
SetEnable_t o_SetEnableMainMenu;
SetEnable_t o_TouchSetEnableMainMenu;

void d_SetEnableMainMenu(void* self, bool is_enable, const void* mi)
{
    o_SetEnableMainMenu(self, is_enable, mi);
    hooks::guarded("Title.SetEnableMainMenu", [&] {
        if (!is_enable && self && self == g_pending_main_command) cancel_main_focus();
        set_enable_main_menu_postfix(is_enable);
    });
}

void d_TouchSetEnableMainMenu(void* self, bool is_enable, const void* mi)
{
    o_TouchSetEnableMainMenu(self, is_enable, mi);
    hooks::guarded("Title.TouchSetEnableMainMenu", [&] { set_enable_main_menu_postfix(is_enable); });
}

using SplashStep_t = bool (*)(void* self, const void* mi);
SplashStep_t o_SplashStep;
void* g_pending_splash = nullptr; // The active native presentation iterator, identity only.
bool g_splash_text_read = false;
bool g_splash_image_read = false;

std::wstring splash_image_label(void* sprite)
{
    const auto name = unity::name(sprite);
    if (name == L"UI_Common_TitleLogoImage01") return L"Square Enix";
    if (name == L"UI_Common_TitleLogoImage03") return L"CRIWARE";
    if (name == L"UI_Common_TitleLogoImage04" || name == L"UI_Common_TitleLogoImage05")
        return L"Final Fantasy Pixel Remaster";
    if (name == L"UI_Common_TitleLogoImage02")
        return T(L"Notice for minors. Obtain permission from a parent or guardian before playing, and agree with them on how long to play.");
    if (name == L"HomeConsole3840_2160white")
        return T(L"Copyright notice. Unauthorized online distribution may lead to civil or criminal penalties. Knowingly downloading an illegal copy is also prohibited.");
    return {};
}

bool d_SplashStep(void* self, const void* mi)
{
    if (self && fSplashState.get() >= 0 && ref::rd<int>(self, fSplashState) == 0) {
        g_pending_splash = self;
        g_splash_text_read = g_splash_image_read = false;
    }
    const bool playing = o_SplashStep(self, mi);
    if (!self || self != g_pending_splash) return playing;
    if (!playing) {
        g_pending_splash = nullptr;
        return false;
    }
    hooks::guarded("Title.SplashStep", [=] {
        // SplashController calls this iterator for one presentation at a time.
        // Its first step can yield before alpha becomes positive.
        void* presentation = ref::rd<void*>(self, fSplashPresentation);
        std::wstring line;
        if (!g_splash_image_read) {
            void* image = ref::rd<void*>(presentation, fSplashImage);
            if (void* sprite = displayed::image_sprite(image)) {
                line = splash_image_label(sprite);
                g_splash_image_read = true;
            } else if (!image) {
                g_splash_image_read = true;
            }
        }
        if (!g_splash_text_read) {
            void* label = ref::rd<void*>(presentation, fSplashText);
            auto notice = displayed::text(label);
            if (!text::is_blank(notice)) {
                append_title_part(line, notice);
                g_splash_text_read = true;
            } else if (!label) {
                g_splash_text_read = true;
            }
        }
        if (g_splash_image_read && g_splash_text_read) g_pending_splash = nullptr;
        if (!line.empty()) ffpr::say(line, false);
    });
    return playing;
}

int install()
{
    int n = 0;
    if (hooks::attach(mInitSelect, &d_InitSelect, &o_InitSelect)) ++n;
    if (game::flags().title_idle_cinematic) {
        if (hooks::attach(mUpdateSelect, &d_UpdateSelect, &o_UpdateSelect)) ++n;
        if (hooks::attach(mSplashStep, &d_SplashStep, &o_SplashStep)) ++n;
    }
    if (hooks::attach(mInitializeOption, &d_InitializeOption, &o_InitializeOption)) ++n;
    if (hooks::attach(mInitializeExtra, &d_InitializeExtra, &o_InitializeExtra)) ++n;
    if (hooks::attach(mSetEnableMainMenu, &d_SetEnableMainMenu, &o_SetEnableMainMenu)) ++n;
    if (hooks::attach(mTouchSetEnableMainMenu, &d_TouchSetEnableMainMenu, &o_TouchSetEnableMainMenu)) ++n;
    if (hooks::attach(mInitNone, &d_InitNone, &o_InitNone)) ++n;
    if (hooks::attach(mInitShortcut, &d_InitShortcut, &o_InitShortcut)) ++n;
    if (hooks::attach(mUpdateNone, &d_UpdateNone, &o_UpdateNone)) ++n;
    if (hooks::attach(mUpdateShortcut, &d_UpdateShortcut, &o_UpdateShortcut)) ++n;

    actions::define("TitleScreenPatches.ArmPressPrompt", [] { arm_press_prompt(); });
    // FF1 FFI_ScreenReaderMod.OnSceneLoaded arms the prompt when the "Title" Unity scene loads
    // (at the START of every title load: boot and return to title).
    events::on(events::Kind::SceneLoaded, [] {
        if (field::scene_name() == L"Title" || field::scene_name() == L"TitleScreen") arm_press_prompt();
        // Additive UI/preload scenes do not end the title's native phase.
        // InitSelect/main-menu enable retire it; every read validates its owner.
    });
    return n;
}

core::Install s_install{"TitleScreen", &install, 100};

} // namespace

// TitleScreenPatches.ArmPressPrompt: arm this visit; native title updates own readiness.
void arm_press_prompt()
{
    // One scene-entry recovery lookup; the native activation event owns readiness.
    g_title_brand_pending = game::flags().title_idle_cinematic;
    g_title_credit_pending = g_title_brand_pending;
    arm_for_controller(field::cache::get(kTitleWindow));
}

// TitleMenuReader.TryGetActiveCommandCount: visible title commands (activeContents, so disabled
// ones such as Continue with no save are excluded), or -1 when `cursor` is not the title cursor.
int title_active_command_count(void* cursor)
{
    return hooks::guarded_r("Title.CommandCount", -1, [&]() -> int {
        if (!cursor) return -1;
        void* cmd = field::cache::get(kTitleCommand);
        if (!cmd || !unity::active_in_hierarchy(cmd)) return -1;
        void* title_cursor = ref::rd<void*>(cmd, fTitleCursor);
        if (!title_cursor || title_cursor != cursor) return -1;
        void* list = ref::rd<void*>(cmd, fTitleActiveContents);
        if (!list) return -1;
        return unity::list_count(list);
    });
}

} // namespace ffpr::dialogue
