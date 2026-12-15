// Scripted epilogue battles 434–437. The special script routines and prefab
// components run during the ready battle phase on the native game thread.
ref::Method mEndingAction{kFf5BattleScript, "ActioEndingBattle", 1};
ref::Method mEndingEnemyFade{kFf5BattleScript, "FadeOutEnemyEndingBattle", 1};
ref::Method mEndingTint{kRiftMesh, "SetColor", 2};
ref::Class kEndingPlayerMotion{"Last.Battle", "BattlePlayerAnimatorBase", game::kFF5};
ref::Field fEndingPlayer{kEndingPlayerMotion, "battlePlayerEntity"};
ref::Method mEndingPlayerState{kEndingPlayerMotion, "ChangeState", 1};
ref::Class kEndingPortrait{"Serial.Template.Battle", "EndngBattleEffect", game::kFF5};
ref::Class kEndingPartyPortrait{"Serial.Template.Battle", "EndngBattleEffect4", game::kFF5};
ref::Field fEndingPortrait{kEndingPortrait, "spriteRenderer"};
ref::Field fEndingBartz{kEndingPartyPortrait, "spriteRendererButz"};
ref::Field fEndingLenna{kEndingPartyPortrait, "spriteRendererLenna"};
ref::Field fEndingFaris{kEndingPartyPortrait, "spriteRendererFaris"};
ref::Field fEndingKrile{kEndingPartyPortrait, "spriteRendererKrile"};
ref::Method mEndingPortraitStart{kEndingPortrait, "Start", 0};
ref::Method mEndingPartyStart{kEndingPartyPortrait, "Start", 0};
ref::Class kEndingSpriteRenderer{"UnityEngine", "SpriteRenderer", game::kFF5};
ref::Method mEndingSprite{kEndingSpriteRenderer, "get_sprite", 0};
ref::Class kEndingRenderer{"UnityEngine", "Renderer", game::kFF5};
ref::Method mEndingRendererEnabled{kEndingRenderer, "get_enabled", 0};
ref::Class kEndingWindow{"Serial.FF5.UI", "EndRollStatusWindow", game::kFF5};
ref::Method mEndingWindowHold{kEndingWindow, "SlideWaitInit", 0};
ref::Field fEndingView{kEndingWindow, "view"};

Script o_ending_action, o_ending_enemy_fade;
using EndingState = void (*)(void*, int32_t, const void*);
EndingState o_ending_state;
struct EndingColor { float r, g, b, a; };
// A 16-byte Color value is indirect in the Windows x64 ABI.
using EndingTint = void (*)(void*, void*, const EndingColor*, const void*);
EndingTint o_ending_tint;
Callback o_ending_portrait, o_ending_party, o_ending_report;

int32_t d_ending_action(void* interpreter, const void* method)
{
    if (observe() && ui::prefs::visual_descriptions_enabled() && !ending_action_described)
        ending_action_pending = true;
    return o_ending_action(interpreter, method);
}

const wchar_t* ending_action_key(int state)
{
    switch (state) {
    case 16: return L"BossVisual.EndingCasts";
    case 10: case 17: case 26: return L"BossVisual.EndingSkill";
    // The visible weapon states, across melee, hopping and thrown weapons.
    case 14: case 15: case 37: case 38: case 41: case 42: case 45: case 46:
    case 49: case 50: case 53: case 54: case 57: case 58: return L"BossVisual.EndingStrikes";
    default: return nullptr;
    }
}

void d_ending_state(void* animator, int32_t state, const void* method)
{
    o_ending_state(animator, state, method);
    if (!observe() || !ending_action_pending) return;
    const auto* cue = ending_action_key(state);
    if (!cue) return;
    hooks::guarded("BossVisual.EndingAction", [&] {
        if (!visible_body(ref::rd<void*>(animator, fEndingPlayer))) return;
        ending_action_pending = false;
        ending_action_described = true;
        speak(cue);
    });
}

// Only observe the color write made by the ending's native fade script.
// Its shadow receives a separate write. Match the drawn enemy body below.
thread_local void** ending_tint_receipt = nullptr;
struct EndingFadeScope {
    void** previous;
    explicit EndingFadeScope(void*& mesh) : previous(ending_tint_receipt) { ending_tint_receipt = &mesh; }
    ~EndingFadeScope() { ending_tint_receipt = previous; }
};

void d_ending_tint(void* mesh, void* property, const EndingColor* color, const void* method)
{
    o_ending_tint(mesh, property, color, method);
    if (!ending_tint_receipt || *ending_tint_receipt || !color) return;
    hooks::guarded("BossVisual.EndingTint", [&] {
        if (color->a > 0 && color->a < 1 && ref::str(property) == L"_TintColor")
            *ending_tint_receipt = mesh;
    });
}

int32_t d_ending_enemy_fade(void* interpreter, const void* method)
{
    if (!observe() || ending_enemy_described || !ui::prefs::visual_descriptions_enabled())
        return o_ending_enemy_fade(interpreter, method);
    void* tinted = nullptr;
    int32_t result = 0;
    {
        EndingFadeScope receipt(tinted);
        result = o_ending_enemy_fade(interpreter, method);
    }
    if (!tinted) return result;
    hooks::guarded("BossVisual.EndingEnemyFade", [&] {
        auto* enemies = enemy_units();
        const int count = unity::array_length(enemies);
        if (count < 1 || count > 9) return;
        for (int index = 0; index < count; ++index) {
            auto* unit = unity::array_at(enemies, index);
            const int id = monster_id(unit);
            if (id < 514 || id > 517) continue;
            auto* entity = entity_of(unit);
            if (ref::rd<void*>(entity, fBody) != tinted || !visible_body(entity)) continue;
            ending_enemy_described = true;
            speak(L"BossVisual.EndingEnemyFades");
            break;
        }
    });
    return result;
}

bool ending_sprite_assigned(void* renderer)
{
    // Start has just assigned the art. The Animator advances it after Start.
    return renderer && unity::active_in_hierarchy(renderer) &&
        ref::call<bool>(mEndingRendererEnabled, renderer) && ref::call<void*>(mEndingSprite, renderer);
}

void d_ending_portrait(void* effect, const void* method)
{
    o_ending_portrait(effect, method);
    if (!observe() || !ui::prefs::visual_descriptions_enabled()) return;
    hooks::guarded("BossVisual.EndingPortrait", [&] {
        if (ending_sprite_assigned(ref::rd<void*>(effect, fEndingPortrait)))
            speak(L"BossVisual.EndingPortrait");
    });
}

void d_ending_party(void* effect, const void* method)
{
    o_ending_party(effect, method);
    if (!observe() || !ui::prefs::visual_descriptions_enabled()) return;
    hooks::guarded("BossVisual.EndingParty", [&] {
        for (auto* field : {&fEndingBartz, &fEndingLenna, &fEndingFaris, &fEndingKrile})
            if (!ending_sprite_assigned(ref::rd<void*>(effect, *field))) return;
        speak(L"BossVisual.EndingParty");
    });
}

void d_ending_report(void* window, const void* method)
{
    o_ending_report(window, method);
    if (!observe() || ending_report_read) return;
    hooks::guarded("Battle.EndingReport", [&] {
        // All three panel entrances have ended on this native state entry.
        // The left sheet and ability total use their displayed labels and values.
        auto* view = ref::rd<void*>(window, fEndingView);
        auto name = displayed::text_field(view, "nameText");
        if (name.empty()) return;
        std::wstring line = std::move(name);
        const auto append = [&line](const std::wstring& value) {
            if (!value.empty()) line += L", " + value;
        };
        append(displayed::text_field(view, "jobNameText"));
        append(displayed::pair(view, "levelFixText", "levelValueText"));
        const auto job_level = displayed::text_field(view, "jobLevelText");
        if (!job_level.empty()) append(TF(L"Job Level: {0}", {job_level}));
        append(displayed::pair(view, "hpFixText", "hpValueText"));
        append(displayed::pair(view, "mpFixText", "mpValueText"));
        append(displayed::pair(view, "expFixText", "expValueText"));
        auto abilities = displayed::pair(view, "abilityCountFixText", "abilityCountValueText");
        const auto slash = displayed::text_field(view, "abilityCountSlashText");
        const auto maximum = displayed::text_field(view, "abilityCountMaxText");
        if (!abilities.empty() && !slash.empty() && !maximum.empty()) abilities += slash + maximum;
        append(abilities);
        ending_report_read = true;
        say(line, false);
    });
}

int install_ending_reports()
{
    const int pose = hooks::attach(mEndingPlayerState, &d_ending_state, &o_ending_state);
    const int action = pose && hooks::attach(mEndingAction, &d_ending_action, &o_ending_action);
    const int tint = hooks::attach(mEndingTint, &d_ending_tint, &o_ending_tint);
    const int fade = tint && hooks::attach(mEndingEnemyFade, &d_ending_enemy_fade, &o_ending_enemy_fade);
    return pose + action + tint + fade +
        hooks::attach(mEndingPortraitStart, &d_ending_portrait, &o_ending_portrait) +
        hooks::attach(mEndingPartyStart, &d_ending_party, &o_ending_party) +
        hooks::attach(mEndingWindowHold, &d_ending_report, &o_ending_report);
}
