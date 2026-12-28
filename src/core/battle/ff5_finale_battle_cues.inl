// Only the beginning of the inline EffectProperty is needed.
struct FinaleReactionProperty {
    std::array<uint8_t, 8> flags_and_padding;
    float delay;
};

struct FinaleReactionCue {
    int asset;
    int reaction;
    float delay;
    float first_visible;
    const wchar_t* key;
    bool last = false;
};

constexpr int kCrownMemoryEffect = 2030;

constexpr FinaleReactionCue finale_reactions[]{
    {317, 4, 0.0f, 0.0f, L"BossVisual.FinaleTreeFlash"},
    {317, 24, 1.6f, 1.6f, L"BossVisual.FinaleTreeJolt"},
    {317, 9, 5.0f, 5.0f, L"BossVisual.FinaleTreeRipple"},
    {317, 4, 12.0f, 12.0f, L"BossVisual.FinaleTreeWhiteout", true},
    {318, 4, 0.3f, 0.3f, L"BossVisual.FinaleNeoBackdrop"},
    {318, 40, 0.8f, 0.8f, L"BossVisual.FinaleNeoShudder", true},
    {319, 14, 2.0f, 2.0f, L"BossVisual.FinaleNeoDefeatShake"},
    // The dissolve curve holds full alpha until 12.5% of its 23-second run.
    {319, 36, 3.0f, 5.9f, L"BossVisual.FinaleNeoDissolve", true},
    // The crown memory tint multiplies the backdrop from white to black.
    // Let the native gradient move past white before describing it.
    {kCrownMemoryEffect, 3, 0.0f, 0.25f, L"BossVisual.CrownMemoryDarkens", true},
};

Callback o_finale_fix_play;
using ReactionUpdate = void (*)(void*, float, const void*);
ReactionUpdate o_finale_reaction;

void d_finale_fix_play(void* self, const void* method)
{
    if (observe()) hooks::guarded("BossVisual.FinaleFixedEffect", [&] {
        // PlayEffect waits for its asset loader before calling FixPlay.
        // The same native controller is also reused for other effects.
        const auto controller = token(ref::rd<void*>(self, fRiftEffectController));
        if (controller == finale_effect.controller) finale_effect = {};
        if (!controller || !ui::prefs::visual_descriptions_enabled()) return;
        auto* loader = ref::rd<void*>(self, fRiftEffectLoader);
        const int asset = ref::call<int>(mRiftEffectId, ref::rd<void*>(loader, fRiftEffectAsset));
        const bool has_cue = game::is(game::Id::FF6) ? asset == kCrownMemoryEffect :
            (asset >= 317 && asset <= 319) || asset == 331 || asset == 332;
        if (has_cue) finale_effect = {controller, 0, asset, 0};
    });
    o_finale_fix_play(self, method);
}

void show_finale_effect(void* controller, void* instance)
{
    if (finale_effect.instance || ref::rd<void*>(controller, fRiftEffectObject) != instance ||
        !unity::active_in_hierarchy(instance)) return;
    finale_effect.instance = token(instance);
    if (finale_effect.asset == 319) speak(L"BossVisual.FinaleNeoDefeatFlash");
    if (finale_effect.asset == 331 || finale_effect.asset == 332) {
        const auto* key = finale_effect.asset == 331 ? L"BossVisual.EndingStars" : L"BossVisual.EndingTitle";
        finale_effect = {};
        speak(key);
    }
}

void d_finale_reaction(void* self, float clock, const void* method)
{
    o_finale_reaction(self, clock, method);
    if (!finale_effect.instance || !observe()) return;
    hooks::guarded("BossVisual.FinaleReaction", [&] {
        const auto reaction = ref::rd<int>(self, fReactionType);
        const auto delay = ref::rd<FinaleReactionProperty>(self, fReactionProperty).delay;
        for (unsigned i = 0; i < std::size(finale_reactions); ++i) {
            const auto& cue = finale_reactions[i];
            const unsigned bit = 1U << i;
            if (cue.asset != finale_effect.asset || cue.reaction != reaction || cue.delay != delay ||
                clock < cue.first_visible || (finale_effect.spoken & bit)) continue;
            // These reactions live on the active root committed by the loader.
            // A queued effect and a time value alone cannot produce speech.
            auto* instance = unity::game_object(self);
            if (token(instance) != finale_effect.instance || !unity::active_in_hierarchy(instance) ||
                !ref::rd<void*>(self, fReactionActive) || !ref::call<bool>(mFinaleReactionPlaying, self)) return;
            finale_effect.spoken |= bit;
            if (cue.last) finale_effect = {};
            speak(cue.key);
            return;
        }
    });
}
