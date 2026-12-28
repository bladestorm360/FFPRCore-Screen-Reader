namespace {
void check_finale_reactions(const json::Value& ff5, const json::Value& ff6)
{
    using namespace fixture;
    constexpr auto defeat_flash = L"BossVisual.FinaleNeoDefeatFlash";
    check_key(ff5, defeat_flash);
    for (const auto& cue : finale_reactions)
        check_key(cue.asset == kCrownMemoryEffect ? ff6 : ff5, cue.key);

    title = Id::FF5;
    fRiftEffectLoader.off_ = offsetof(RiftEffectSource, loader);
    fRiftEffectController.off_ = offsetof(RiftEffectSource, playback);
    fRiftEffectAsset.off_ = offsetof(RiftEffectLoader, asset);
    fRiftEffectObject.off_ = offsetof(RiftEffectPlayback, effect);
    fReactionType.off_ = offsetof(FinaleReaction, type);
    fReactionActive.off_ = offsetof(FinaleReaction, reaction);
    fReactionProperty.off_ = offsetof(FinaleReaction, property);
    o_rift_effect_created = &commit_rift_effect;
    o_finale_fix_play = &start_finale_effect;
    o_finale_reaction = &advance_finale_reaction;

    Monster asset{317, 0};
    RiftEffect visible{true}, hidden{false}, unrelated{true};
    RiftEffectPlayback controller{}, other_controller{};
    RiftEffectLoader loader{&asset};
    RiftEffectSource source{nullptr, &loader, &controller};
    close();
    const int start = spoken;
    d_finale_fix_play(&source, method_info);
    expect(!finale_effect.controller, "the finale does no effect inspection before battle readiness");
    open();
    main_thread = false;
    d_finale_fix_play(&source, method_info);
    expect(!finale_effect.controller, "the finale keeps ownership on the game thread");
    main_thread = true;
    visual_descriptions = false;
    d_finale_fix_play(&source, method_info);
    expect(!finale_effect.controller, "descriptions Off avoids setting up a finale observer");
    visual_descriptions = true;

    for (const int expected_asset : {317, 318, 319}) {
        asset.id = expected_asset;
        const auto before = spoken;
        d_finale_fix_play(&source, method_info);
        const auto first = std::find_if(std::begin(finale_reactions), std::end(finale_reactions),
                                        [&](const auto& cue) { return cue.asset == expected_asset; });
        FinaleReaction reaction{&visible, first->reaction, {{}, first->delay}, &source};
        accept_reaction = true;
        d_finale_reaction(&reaction, first->first_visible, method_info);
        d_rift_effect_created(&other_controller, &unrelated, method_info);
        d_rift_effect_created(&controller, &hidden, method_info);
        expect(spoken == before && !finale_effect.instance,
               "queued, unrelated and hidden effect roots stay silent");
        d_rift_effect_created(&controller, &visible, method_info);
        if (expected_asset == 319)
            expect(spoken == before + 1 && last == defeat_flash, "the visible defeat flash speaks on commit");
        for (const auto& cue : finale_reactions) {
            if (cue.asset != expected_asset) continue;
            const int cue_start = spoken;
            reaction = {&unrelated, cue.reaction, {{}, cue.delay}, &source};
            d_finale_reaction(&reaction, cue.first_visible, method_info);
            reaction.instance = &visible;
            d_finale_reaction(&reaction, cue.first_visible - 0.01f, method_info);
            accept_reaction = false;
            d_finale_reaction(&reaction, cue.first_visible, method_info);
            expect(spoken == cue_start, "a different root, early clock or skipped reaction stays silent");
            accept_reaction = true;
            d_finale_reaction(&reaction, cue.first_visible, method_info);
            d_finale_reaction(&reaction, cue.first_visible + 0.01f, method_info);
            expect(spoken == cue_start + 1 && last == cue.key,
                   "each applied finale reaction is announced at its onset once");
        }
        expect(!finale_effect.controller, "the last reaction releases the observer");
    }
    expect(spoken == start + 9, "the two transformation assets and defeat cover nine verified changes");
    asset.id = 317;
    d_finale_fix_play(&source, method_info);
    asset.id = 5;
    d_finale_fix_play(&source, method_info);
    d_rift_effect_created(&controller, &visible, method_info);
    expect(!finale_effect.instance, "an unrelated fixed effect clears the reused controller");
    asset.id = 319;
    d_finale_fix_play(&source, method_info);
    close();
    d_rift_effect_created(&controller, &visible, method_info);
    expect(spoken == start + 9 && forwarded, "battle exit cancels a pending effect and preserves the original calls");

    constexpr auto crown_fade = L"BossVisual.CrownMemoryDarkens";
    const auto before_crown = spoken;
    o_ff6_effect_created = &commit_rift_effect;
    asset.id = kCrownMemoryEffect;
    open();
    d_finale_fix_play(&source, method_info);
    expect(!finale_effect.controller, "FFV cannot arm FFVI's crown memory");
    close();
    title = Id::FF6;
    open();
    d_finale_fix_play(&source, method_info);
    accept_reaction = true;
    FinaleReaction tint{&visible, 3, {{}, 0.0f}, &source};
    d_finale_reaction(&tint, 0.25f, method_info);
    d_ff6_effect_created(&other_controller, &unrelated, method_info);
    d_ff6_effect_created(&controller, &hidden, method_info);
    expect(spoken == before_crown && !finale_effect.instance,
           "a pending or hidden crown effect cannot describe the backdrop");
    d_ff6_effect_created(&controller, &visible, method_info);
    FinaleReaction laugh{&visible, 16, {{}, 0.0f}, &source};
    d_finale_reaction(&laugh, 0.25f, method_info);
    d_finale_reaction(&tint, 0.1f, method_info);
    expect(spoken == before_crown, "the laugh pose and the beginning of the tint stay silent");
    d_finale_reaction(&tint, 0.25f, method_info);
    d_finale_reaction(&tint, 0.5f, method_info);
    expect(spoken == before_crown + 1 && last == crown_fade && !finale_effect.controller,
           "the active FFVI backdrop tint speaks once");
    close();
    accept_reaction = false;
}
}
