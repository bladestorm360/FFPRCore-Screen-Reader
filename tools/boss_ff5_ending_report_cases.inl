namespace {
void check_ending_reports(const json::Value& catalog)
{
    using namespace fixture;
    constexpr auto fades = L"BossVisual.EndingEnemyFades";
    constexpr auto portrait = L"BossVisual.EndingPortrait";
    constexpr auto group = L"BossVisual.EndingParty";
    constexpr auto stars = L"BossVisual.EndingStars";
    constexpr auto title_card = L"BossVisual.EndingTitle";
    for (auto* key : {fades, portrait, group, stars, title_card, ending_action_key(10),
                     ending_action_key(14), ending_action_key(16)}) check_key(catalog, key);

    title = Id::FF5;
    fEndingPlayer.off_ = offsetof(EndingMotion, entity);
    fEndingPortrait.off_ = offsetof(EndingPortrait, sprite);
    fEndingBartz.off_ = offsetof(EndingGroup, sprites);
    fEndingLenna.off_ = fEndingBartz.off_ + sizeof(EndingSprite*);
    fEndingFaris.off_ = fEndingLenna.off_ + sizeof(EndingSprite*);
    fEndingKrile.off_ = fEndingFaris.off_ + sizeof(EndingSprite*);
    fEndingView.off_ = offsetof(EndingReport, view);
    o_ending_action = [](void*, const void* method) -> int32_t {
        forwarded &= method == method_info;
        return 3;
    };
    o_ending_state = [](void*, int32_t, const void* method) {
        forwarded &= method == method_info;
        finish_mesh = true;
    };
    o_ending_tint = [](void*, void*, const EndingColor*, const void* method) {
        forwarded &= method == method_info;
        finish_mesh = true;
    };
    struct NativeFade { Mesh* mesh; EndingColor color; bool tint; };
    o_ending_enemy_fade = [](void* owner, const void* method) -> int32_t {
        auto& fade = *static_cast<NativeFade*>(owner);
        d_ending_tint(fade.mesh, fade.tint ? &ending_tint_name : nullptr, &fade.color, method);
        return 2;
    };
    o_ending_portrait = o_ending_party = o_ending_report = [](void*, const void* method) {
        forwarded &= method == method_info;
        finish_mesh = true;
    };

    NativeFade fade{&mesh, {1, 1, 1, 1}, true};
    EndingMotion motion{&entity};
    EndingSprite sprite{{true}, true, nullptr};
    EndingPortrait big{&sprite};
    EndingGroup four{{&sprite, &sprite, &sprite, &sprite}};
    EndingView view;
    EndingReport report{&view};
    const int start = spoken;
    close();
    expect(d_ending_action(&fn, method_info) == 3, "ending action preserves native result");
    expect(d_ending_enemy_fade(&fade, method_info) == 2, "closing battle does not alter the native fade");
    d_ending_state(&motion, 14, method_info);
    d_ending_report(&report, method_info);
    expect(spoken == start && !ending_action_pending, "no epilogue reads before battle presentation");

    const int original_monster = master.id;
    for (const auto [monster, pose] : std::array<std::pair<int, int>, 4>{
             {{514, 14}, {515, 16}, {516, 17}, {517, 57}}}) {
        close();
        open();
        master.id = monster;
        const int first = spoken;
        renderer_visible = true;
        d_ending_state(&motion, pose, method_info);
        expect(spoken == first, "ordinary pose without the ending script is silent");
        d_ending_action(&fn, method_info);
        d_ending_state(&motion, 1, method_info);
        renderer_visible = false;
        d_ending_state(&motion, pose, method_info);
        expect(spoken == first, "a neutral state and hidden action sprite stay silent");
        renderer_visible = true;
        d_ending_state(&motion, pose, method_info);
        d_ending_action(&fn, method_info);
        d_ending_state(&motion, pose, method_info);
        expect(spoken == first + 1 && last == ending_action_key(pose),
               "each of four report battles reads the visible technique onset once");

        fade = {&mesh, {1, 1, 1, 1}, true};
        d_ending_enemy_fade(&fade, method_info);
        fade.color.a = 0.5f;
        fade.tint = false;
        d_ending_enemy_fade(&fade, method_info);
        fade.tint = true;
        fade.mesh = &lord_mesh;
        d_ending_enemy_fade(&fade, method_info);
        expect(spoken == first + 1, "opaque, other-property and other-body writes stay silent");
        fade.mesh = &mesh;
        d_ending_enemy_fade(&fade, method_info);
        d_ending_enemy_fade(&fade, method_info);
        expect(spoken == first + 2 && last == fades && !ending_tint_receipt,
               "exact report enemy fade speaks once and releases its native stack scope");

        view = {{"jobNameText", L"stale"}};
        d_ending_report(&report, method_info);
        expect(spoken == first + 2, "undrawn report owner stays silent");
        view = {{"nameText", L"Chosen Name"}, {"jobNameText", L"Monk"}, {"levelFixText", L"Lv."},
            {"levelValueText", L"43"}, {"jobLevelText", L"5"}, {"hpFixText", L"HP"},
            {"hpValueText", L"765"}, {"mpFixText", L"MP"}, {"expFixText", L"EXP"},
            {"expValueText", L"313"}, {"abilityCountFixText", L"Abilities"},
            {"abilityCountValueText", L"20"}, {"abilityCountSlashText", L"/"}, {"abilityCountMaxText", L"61"}};
        d_ending_report(&report, method_info);
        d_ending_report(&report, method_info);
        expect(spoken == first + 3 &&
               last == L"Chosen Name, Monk, Lv. 43, Job Level: 5, HP 765, EXP 313, Abilities 20/61",
               "visible panel reads its current name and values once and omits hidden MP");
    }
    master.id = original_monster;
    const int first_art = spoken;
    d_ending_portrait(&big, method_info);
    expect(spoken == first_art, "effect Start with an unassigned portrait stays silent");
    sprite.art = &next_art;
    d_ending_portrait(&big, method_info);
    expect(spoken == first_art + 1 && last == portrait, "published hero sprite is described at animation start");
    EndingSprite inactive{{false}, true, &next_art};
    four.sprites[3] = &inactive;
    d_ending_party(&four, method_info);
    expect(spoken == first_art + 1, "partly assigned group does not announce four visible heroes");
    four.sprites[3] = &sprite;
    d_ending_party(&four, method_info);
    expect(spoken == first_art + 2 && last == group, "committed group sprite scene describes all four");

    Monster asset{331, 0};
    RiftEffect rendered{true}, invisible{false};
    RiftEffectPlayback playback{}, stranger{};
    RiftEffectLoader loader{&asset};
    RiftEffectSource source{nullptr, &loader, &playback};
    for (const auto [id, key] : std::array<std::pair<int, const wchar_t*>, 2>{{{331, stars}, {332, title_card}}}) {
        asset.id = id;
        const int first = spoken;
        d_finale_fix_play(&source, method_info);
        d_rift_effect_created(&stranger, &rendered, method_info);
        d_rift_effect_created(&playback, &invisible, method_info);
        expect(spoken == first, "wrong controller and inactive ending graphics stay silent");
        d_rift_effect_created(&playback, &rendered, method_info);
        d_rift_effect_created(&playback, &rendered, method_info);
        expect(spoken == first + 1 && last == key && !finale_effect.controller,
               "the actual star field and closing title each speak on native commit");
    }
    close();
    d_ending_party(&four, method_info);
    expect(spoken == first_art + 4 && forwarded, "battle exit cancels description and retains all original calls");
    std::printf("FFV ending reports: four battle variants, four effects and displayed result fields\n");
}
}
