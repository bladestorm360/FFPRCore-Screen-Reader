namespace {
void check_necrophobe(const json::Value& catalog)
{
    using namespace fixture;
    constexpr auto barriers = L"BossVisual.NecrophobeBarriers";
    constexpr auto barrier_down = L"BossVisual.NecrophobeBarrierFades";
    constexpr auto exposed = L"BossVisual.NecrophobeBarriersGone";
    constexpr auto arrived = L"BossVisual.NecrophobeGilgameshArrives";
    constexpr auto turned = L"BossVisual.NecrophobeGilgameshTurns";
    constexpr auto heals = L"BossVisual.NecrophobeGilgameshHeals";
    constexpr auto flare = L"BossVisual.NecrophobeFlare";
    constexpr auto explosion = L"BossVisual.NecrophobeExplosion";
    constexpr auto boss_down = L"BossVisual.NecrophobeFades";
    constexpr auto gilgamesh_down = L"BossVisual.NecrophobeGilgameshFades";
    for (const auto* key : {barriers, barrier_down, exposed, arrived, turned, heals, flare, explosion, boss_down, gilgamesh_down})
        check_key(catalog, key);

    title = Id::FF5;
    visual_descriptions = true;
    fRiftDirection.off_ = offsetof(Mesh, direction);
    fSummonedMonster.off_ = offsetof(FlowerSummon, monster);
    fSummonedSlot.off_ = offsetof(FlowerSummon, slot);
    fEnemySlot.off_ = offsetof(Unit, slot);
    fRiftCaster.off_ = offsetof(RiftEffectSource, caster);
    fRiftEffectLoader.off_ = offsetof(RiftEffectSource, loader);
    fRiftEffectController.off_ = offsetof(RiftEffectSource, playback);
    fRiftEffectAsset.off_ = offsetof(RiftEffectLoader, asset);
    fRiftEffectObject.off_ = offsetof(RiftEffectPlayback, effect);
    fRiftEffectAttackMesh.off_ = offsetof(RiftEffectPlayback, attack);
    o_necrophobe_down = &start_rift_down;
    o_rift_play_effect = &start_rift_effect;
    o_rift_effect_created = &commit_rift_effect;
    o_update_entity = &draw_pull;
    o_start_end = &complete_swap;

    Monster barrier{386, 294}, boss{369, 293};
    std::array<Entity, 5> bodies{};
    for (size_t i = 0; i < rift_units.size(); ++i) {
        rift_meshes[i] = {&next_art, &rift_meshes[i]};
        bodies[i].body = &rift_meshes[i];
        rift_units[i] = {&bodies[i], i == 4 ? &boss : &barrier};
    }
    Targets formation{5, &rift_units[0], &rift_units[1], {&rift_units[2], &rift_units[3], &rift_units[4]}};
    Targets survivor{1, &rift_units[4]};
    Targets with_gilgamesh{2, &rift_units[4], &lord_unit};
    const auto saved_info = lord_info.enemies;
    const auto saved_after = fn.after;
    const auto saved_master = lord_master;
    const auto saved_slot = lord_unit.slot;
    lord_master = {391, 236};
    lord_unit.slot = 2;
    FlowerSummon summon{&lord_master, 2};

    for (const bool rescue : {false, true}) {
        close();
        const int start = spoken;
        boss.id = rescue ? 369 : 488;
        lord_info.enemies = &formation;
        rift_drawn = false;
        open();
        tick_lord();
        expect(spoken == start && lord_step && allowed_frames == 4, "the four-barrier scene waits for drawn bodies");
        finish_mesh = rift_drawn = true;
        tick_lord();
        tick_lord();
        expect(spoken == start + 1 && last == barriers, "each native Necrophobe formation describes its visible barrier arrangement once");

        Animator falling{&bodies[0], nullptr};
        d_necrophobe_down(&falling, method_info);
        d_necrophobe_down(&falling, method_info);
        expect(spoken == start + 2 && last == barrier_down, "a drawn barrier dissolves once on its native down state");
        boss.id = rescue ? 477 : 489;
        fn.value1 = rescue ? 606 : 610;
        fn.after = &survivor;
        lord_info.enemies = &survivor;
        d_start_end(&fn, method_info);
        tick_lord();
        expect(spoken == start + 3 && last == exposed, "each replacement requires the barrier-free survivor");

        if (rescue) {
            lord_info.enemies = &with_gilgamesh;
            o_flower_played_end = +[](void*, const void* mi) {
                forwarded &= mi == method_info;
                finish_mesh = true;
                return false;
            };
            lord_drawn = false;
            d_flower_played_end(&summon, method_info);
            expect(spoken == start + 3, "summoning alone does not describe an undrawn Gilgamesh");
            // The arrival can draw before its native animation says it is done.
            lord_drawn = true;
            expect(!d_flower_played_end(&summon, method_info), "the visible arrival preserves the native waiting result");
            d_flower_played_end(&summon, method_info);
            expect(spoken == start + 4 && last == arrived, "the exact visible summon speaks once");
            lord_mesh.direction += 1;
            d_battle_entity_update(&lord_entity, method_info);
            d_battle_entity_update(&lord_entity, method_info);
            expect(spoken == start + 5 && last == turned, "only the changed direction of that visible Gilgamesh speaks");

            RiftEffectPlayback cast{};
            Monster asset{5, 0};
            RiftEffectLoader loader{&asset};
            RiftEffectSource source{&lord_entity, &loader, &cast};
            RiftEffect effect{false};
            d_rift_play_effect(&source, true, method_info);
            d_rift_effect_created(&cast, &effect, method_info);
            expect(spoken == start + 5, "a requested effect and an inactive instance are silent");
            effect.active = true;
            for (auto [id, caster, key] : {std::tuple{5, &lord_entity, heals},
                    std::tuple{29, &bodies[4], flare}, std::tuple{52, &lord_entity, explosion}}) {
                const int before = spoken;
                asset.id = id;
                source.caster = &entity;
                d_rift_play_effect(&source, true, method_info);
                d_rift_effect_created(&cast, &effect, method_info);
                expect(spoken == before, "the same effect from an unrelated caster stays quiet");
                source.caster = caster;
                d_rift_play_effect(&source, true, method_info);
                d_rift_effect_created(&cast, &effect, method_info);
                d_rift_effect_created(&cast, &effect, method_info);
                expect(spoken == before + 1 && last == key, "the committed visual effect is described once per action");
            }
            Animator departing{&lord_entity, nullptr};
            d_necrophobe_down(&departing, method_info);
            expect(spoken == start + 9 && last == gilgamesh_down, "Gilgamesh's down animation is described once");
        }
        Animator defeat{&bodies[4], nullptr};
        const int end = spoken;
        d_necrophobe_down(&defeat, method_info);
        close();
        d_necrophobe_down(&defeat, method_info);
        expect(spoken == end + 1 && last == boss_down && forwarded, "the boss fades on either route and battle exit silences stale callbacks");
    }
    lord_info.enemies = saved_info;
    fn.after = saved_after;
    lord_master = saved_master;
    lord_unit.slot = saved_slot;
    o_flower_played_end = &finish_flower;
    rift_units = {};
}
}
