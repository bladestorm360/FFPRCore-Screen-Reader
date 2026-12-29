ref::Class kAftermathEffect{"Last.Battle", "PlayEffect", game::kFF6};
ref::Method mAftermathEffectStart{kAftermathEffect, "StartPlay", 0};
ref::Method mAftermathEffectId{kAftermathEffect, "get_EffectId", 0};
ref::Class kAftermathScript{"Last.Interpreter", "Integrator", game::kFF6};
ref::Field fAftermathName{kAftermathScript, "<scriptName>k__BackingField"};
ref::Field fAftermathField{kAftermathScript, "isFieldScript"};
ref::Method mAftermathBackdrop{kFf6BattleScript, "ChangeBackroundColor0555", 1};
Callback o_aftermath_effect_start;
using AftermathCommand = int (*)(void*, const void*);
AftermathCommand o_aftermath_backdrop;

const wchar_t* aftermath_effect_cue(int asset)
{
    switch (asset) {
    case 2010: return L"Thamasa aftermath Leo searches cue";
    case 2011: return L"Thamasa aftermath Leo approaches cue";
    case 2012: return L"Thamasa aftermath Leo backs away cue";
    case 2013: return L"Thamasa aftermath Leo whirls cue";
    case 2014: return L"Thamasa aftermath Leo staggers cue";
    case 2015: return L"Thamasa aftermath Leo falls cue";
    case 2016: return L"Thamasa aftermath Gestahl appears cue";
    case 2017: return L"Thamasa aftermath Gestahl vanishes cue";
    case 2018: return L"Thamasa aftermath Kefka appears cue";
    case 2019: return L"Thamasa aftermath Kefka rushes cue";
    case 2903: return L"Thamasa aftermath Leo turns cue";
    case 2916: return L"Thamasa aftermath Leo slumps cue";
    default: return nullptr;
    }
}

bool aftermath_battle_script()
{
    auto* interpreter = ref::instance(kAftermathScript);
    return interpreter && fAftermathField && !ref::rd<bool>(interpreter, fAftermathField) &&
        ref::rd_str_bounded(interpreter, fAftermathName, 32) == L"sc_b_0555_1";
}

void d_aftermath_effect_start(void* effect, const void* method)
{
    if (observe() && ui::prefs::visual_descriptions_enabled()) {
        hooks::guarded("BossVisual.ThamasaEffectStart", [&] {
            // StartPlay is entered once when the asset is ready, immediately
            // before FixPlay. The script can already have advanced past the request.
            const auto* key = aftermath_effect_cue(ref::call<int>(mAftermathEffectId, effect));
            if (key && aftermath_battle_script()) speak(key);
        });
    }
    o_aftermath_effect_start(effect, method);
}

int d_aftermath_backdrop(void* core, const void* method)
{
    const int result = o_aftermath_backdrop(core, method);
    if (result == 0 && observe() && ui::prefs::visual_descriptions_enabled()) {
        hooks::guarded("BossVisual.ThamasaBackdrop", [] {
            if (aftermath_battle_script()) speak(L"Thamasa aftermath battle backdrop cue");
        });
    }
    return result;
}

int install_thamasa_aftermath()
{
    const int effect = hooks::attach(mAftermathEffectStart, &d_aftermath_effect_start, &o_aftermath_effect_start);
    return effect + hooks::attach(mAftermathBackdrop, &d_aftermath_backdrop, &o_aftermath_backdrop);
}
