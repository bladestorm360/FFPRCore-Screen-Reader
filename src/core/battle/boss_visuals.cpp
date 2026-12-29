#include "boss_visuals.h"
#include "battle_util.h"
#include "../core.h"
#include "../displayed_ui.h"
#include "../frame.h"
#include "../hooks.h"
#include "../modtext.h"
#include "../say.h"
#include "../ui/preferences.h"
#include "../unity.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace ffpr::battle::boss_visuals {
namespace {
constexpr auto kSpriteGames = game::kFF4 | game::kFF5;
constexpr auto kVisualGames = kSpriteGames | game::kFF6;
constexpr auto kScriptedEffectGames = game::kFF5 | game::kFF6;
ref::Class kScriptedSprite{"Last.Battle.Function", "BattleFunction24", kSpriteGames};
ref::Method mCreateSprite{kScriptedSprite, "Create", 0};
ref::Class kDeformation{"Last.Battle.Function", "DeformationEnemyFunction", game::kFF5};
ref::Method mCreateDeformation{kDeformation, "Create", 0};
ref::Field fDeformedMonster{kDeformation, "monster"};
ref::Class kReplacement{"Last.Battle.Function", "BattleFunction37", kSpriteGames};
ref::Method mStartEnd{kReplacement, "StartEnd", 0};
ref::Field fOldUnits{kReplacement, "beforeUnits"}, fNewUnits{kReplacement, "afterUnits"};
ref::Class kFlowerSummon{"Last.Battle.Function", "BattleFunction20FF5", game::kFF5};
ref::Method mFlowerPlayedEnd{kFlowerSummon, "IsPlayedEnd", 0};
ref::Field fSummonedMonster{kFlowerSummon, "monster"}, fSummonedSlot{kFlowerSummon, "uniqueId"};
ref::Class kFunction{"Last.Battle", "BattleBaseFunction", kSpriteGames};
ref::Field fAct{kFunction, "<battleActData>k__BackingField"};
ref::Field fValue1{kFunction, "<Value1>k__BackingField"}, fValue2{kFunction, "<Value2>k__BackingField"};
ref::Field fValue3{kFunction, "<Value3>k__BackingField"};
ref::Class kAct{"Last.Battle", "BattleActData", kSpriteGames};
ref::Field fTargets{kAct, "<TargetUnitDatas>k__BackingField"};
ref::Class kSummon{"Last.Battle", "SummonActFunction", game::kFF4};
ref::Method mStartSummonEffect{kSummon, "StartEffect", 0}, mFadeBackFromSummon{kSummon, "StartWhiteInEffect", 0};
ref::Class kActFunction{"Last.Battle", "ActFunctionBase", game::kFF4};
ref::Field fSummonAction{kActFunction, "<BattleActData>k__BackingField"};
ref::Field fSummonAbilities{kAct, "abilityList"};
ref::Class kSummonAbility{"Last.Data.Master", "Ability", game::kFF4};
ref::Method mSummonAbilityId{kSummonAbility, "get_Id", 0};
ref::Class kInfo{"Last.Battle", "BattleUnitDataInfo", kVisualGames};
ref::Field fEntity{kInfo, "<BattleSpriteEntity>k__BackingField"};
ref::Class kEnemy{"Last.Battle", "BattleEnemyData", kSpriteGames};
ref::Field fMaster{kEnemy, "<MonsterMaster>k__BackingField"};
ref::Field fEnemySlot{kEnemy, "<UniqueId>k__BackingField"};
ref::Class kMonster{"Last.Data.Master", "Monster", kSpriteGames};
ref::Method mId{kMonster, "get_Id", 0}, mAsset{kMonster, "get_MonsterAssetId", 0};
ref::Class kSprite{"Last.Battle", "BattleSpriteEntity", kVisualGames};
ref::Field fBody{kSprite, "characterSR"}, fAnimState{kSprite, "AnimStateController"};
ref::Class kMesh{"Last.Battle", "EntityMeshRenderer", kVisualGames};
ref::Field fArt{kMesh, "sprite"}, fRenderer{kMesh, "meshRenderer"};
ref::Class kAnimator{"Last.Battle", "BattleEnemyAnimatorBase", kSpriteGames};
ref::Field fAnimatorEntity{kAnimator, "battleEnemyEntity"};
ref::Method mStageSprite{kAnimator, "ChangeSprite", 4};
ref::Method mCommitSprite{kAnimator, "ExecuteChangeSprite", 0}, mExitSprite{kAnimator, "ExitChangeSprite", 0};
ref::Class kAnimState{"Last.Battle", "AnimStateController", kVisualGames};
ref::Field fAnimator{kAnimState, "myBattleAnimatorBase"};
ref::Class kHide{"Last.Battle", "NoSelectConditionFunction", game::kFF6};
ref::Method mHide{kHide, "Start", 0}, mShow{kHide, "Remove", 0};
ref::Class kConditionVisual{"Last.Battle", "BattleConditionFunction", game::kFF6};
ref::Field fConditionBody{kConditionVisual, "<BattleSpriteEntity>k__BackingField"};
ref::Class kEnemyEntity{"Last.Battle", "BattleEnemyEntity", game::kFF6};
ref::Field fInitialAsset{kEnemyEntity, "monsterAssetId"};
ref::Class kFF6AnimState{"Last.Battle", "AnimStateController", game::kFF6};
ref::Field fStanding{kFF6AnimState, "currentStandingState"};
ref::Class kFf6BattleScript{"Last.Interpreter.Instructions.SystemCall", "Current", game::kFF6};
ref::Method mPainting{kFf6BattleScript, "ChadarnookSwich", 1};
ref::Method mStatueMiddle{kFf6BattleScript, "ScrollBackgroundRound2", 1};
ref::Method mStatueUpper{kFf6BattleScript, "ScrollBackgroundRound3", 1};
ref::Class kFf5BattleScript{"Last.Interpreter.Instructions.SystemCall", "Current", game::kFF5};
ref::Method mSandwormMove{kFf5BattleScript, "SandWormMoveEnemy", 1};
ref::Method mSandwormReveal{kFf5BattleScript, "SandWormEffectAfter", 1};
ref::Method mNeoMove{kFf5BattleScript, "NeoExDeathMove", 1};
ref::Method mGilgameshChange{kFf5BattleScript, "GilgameshChange", 1};
ref::Class kAtomosProvider{"Serial.FF5.Calc", "UniqueUpdateParameterProvider", game::kFF5};
ref::Method mAtomosMove{kAtomosProvider, "AtomosMove", 1};
ref::Field fAtomosAct{kAtomosProvider, "battleActData"};
ref::Class kBattleMotion{"Last.Battle", "BattleSpriteEntity", game::kFF5};
ref::Method mUpdateEntity{kBattleMotion, "UpdateEntity", 0}, mGetMovePos{kBattleMotion, "GetMovePos", 1};
ref::Field fAppliedMotion{kBattleMotion, "prevTotalMovePos"};
ref::Class kPullUnit{"Last.Battle", "BattleUnitData", game::kFF5};
ref::Field fPullWithdrawn{kPullUnit, "<IsWithdrawaled>k__BackingField"};
ref::Class kPaintMesh{"Last.Battle", "EntityMeshRenderer", game::kFF6};
ref::Method mSetFloat{kPaintMesh, "SetFloat", 2};
ref::Class kPlugManager{"Last.Battle", "BattlePlugManager", game::kFF5 | game::kFF6};
ref::Method mPlugInstance{kPlugManager, "Instance", 0}, mEnemyUnits{kPlugManager, "GetEnemyUnits", 0};
ref::Class kSwapPlugManager{"Last.Battle", "BattlePlugManager", kSpriteGames};
ref::Field fSwapStatus{kSwapPlugManager, "<BattleStatusControl>k__BackingField"};
ref::Class kSwapStatus{"Last.Battle", "BattleStatusControl", kSpriteGames};
ref::Field fSwapStatusInfo{kSwapStatus, "<BattleStatusControlInfo>k__BackingField"};
ref::Class kSwapStatusInfo{"Last.Battle", "BattleStatusControlInfo", kSpriteGames};
ref::Field fSwapEnemies{kSwapStatusInfo, "battleEnemyDatas"};
ref::Class kRiftMesh{"Last.Battle", "EntityMeshRenderer", game::kFF5};
ref::Field fRiftDirection{kRiftMesh, "direction"};
ref::Method mDownStart{kAnimator, "DownStart", 0};
ref::Class kRiftEffectSource{"Last.Battle", "EffectEntityController", kScriptedEffectGames};
ref::Method mRiftPlayEffect{kRiftEffectSource, "PlayBattleEffect", 1};
ref::Field fRiftCaster{kRiftEffectSource, "attack"}, fRiftEffectLoader{kRiftEffectSource, "effectAssetLoader"};
ref::Field fRiftEffectController{kRiftEffectSource, "<EffectController>k__BackingField"};
ref::Class kRiftEffectLoader{"Last.Data", "EffectAssetLoader", kScriptedEffectGames};
ref::Field fRiftEffectAsset{kRiftEffectLoader, "<battleEffectAsset>k__BackingField"};
ref::Class kRiftEffectAsset{"Last.Data.Master", "BattleEffectAsset", kScriptedEffectGames};
ref::Method mRiftEffectId{kRiftEffectAsset, "get_Id", 0};
ref::Class kRiftEffectPlayback{"Last.Battle.Effect", "EffectController", kScriptedEffectGames};
ref::Field fRiftEffectObject{kRiftEffectPlayback, "effectObj"};
ref::Field fRiftEffectAttackMesh{kRiftEffectPlayback, "attackMesh"};
ref::Method mRiftEffectCreated{kRiftEffectPlayback, "<UpdateEffectAsync>b__29_0", 1};
ref::Method mFF6EffectCreated{kRiftEffectPlayback, "<UpdateEffectAsync>b__30_0", 1};

ref::Method mFinaleFixPlay{kRiftEffectSource, "FixPlay", 0};
ref::Class kFinaleReaction{"Last.Battle.Effect", "EffectReactionInspector", kScriptedEffectGames};
ref::Method mFinaleReactionUpdate{kFinaleReaction, "EffectUpdate", 1};
ref::Method mFinaleReactionPlaying{kFinaleReaction, "IsPlay", 0};
ref::Field fReactionType{kFinaleReaction, "currentType"}, fReactionActive{kFinaleReaction, "currentReaction"};
ref::Field fReactionProperty{kFinaleReaction, "effectProperty"};

// These are identity tokens for native-owned objects. The only dereferences
// happen inside a native callback using its current owner. No worker or frame
// task retains a Unity object.
struct Request { uintptr_t animator = 0; uintptr_t entity = 0; SpriteChange change; };
std::array<Request, 8> requests;
unsigned pending = 0;
bool ready = false;
bool tunnel_armor_described = false;
int painting_asset = 0;
bool sandworm_moved = false;
bool neo_exdeath_described = false;
bool gilgamesh_form_described = false;
int replacement_read_task = 0;
std::array<uintptr_t, 5> presented_flowers;
bool enkidu_presented = false;
struct PullTarget { uintptr_t entity = 0; float requested_x = 0; };
struct AtomosPull {
    uintptr_t action = 0;
    bool spoken = false;
    float progress = 0;
    std::array<PullTarget, 4> pending;
};
AtomosPull atomos_pull;
struct PullDistance { uintptr_t player = 0; uintptr_t entity = 0; float start_x = 0; };
std::array<PullDistance, 4> pull_distances;
constexpr float kWormholeX = -100.0f;
struct NecrophobeScene {
    uintptr_t boss = 0;
    uintptr_t gilgamesh = 0;
    std::array<uintptr_t, 4> barriers{};
    int gilgamesh_direction = 0;
    bool turned = false;
    bool boss_down = false;
    bool gilgamesh_down = false;
    uintptr_t effect_controller = 0;
    uintptr_t effect_attack_mesh = 0;
    const wchar_t* effect_key = nullptr;
};
NecrophobeScene necrophobe;

struct FinaleEffect {
    uintptr_t controller = 0;
    uintptr_t instance = 0;
    int asset = 0;
    unsigned spoken = 0;
};
FinaleEffect finale_effect;
bool ending_action_pending = false;
bool ending_action_described = false;
bool ending_enemy_described = false;
bool ending_report_read = false;
std::array<bool, 2> statue_tiers_revealed{};

void cancel_replacement_read()
{
    if (replacement_read_task) frame::cancel(replacement_read_task);
    replacement_read_task = 0;
}

void close()
{
    ready = false;
    tunnel_armor_described = false;
    pending = 0;
    atomos_pull = {};
    pull_distances = {};
    necrophobe = {};
    finale_effect = {};
    ending_action_pending = ending_action_described = ending_enemy_described = ending_report_read = false;
    statue_tiers_revealed = {};
    cancel_replacement_read();
}

void describe_tunnel_armor();
void begin_necrophobe_scene();

void open()
{
    requests = {};
    painting_asset = 0;
    sandworm_moved = false;
    neo_exdeath_described = false;
    gilgamesh_form_described = false;
    presented_flowers = {};
    enkidu_presented = false;
    atomos_pull = {};
    pull_distances = {};
    ready = true;
    if (game::is(game::Id::FF6) && !tunnel_armor_described &&
        frame::on_main_thread() && ui::prefs::visual_descriptions_enabled())
        hooks::guarded("BossVisual.TunnelArmorOpening", &describe_tunnel_armor);
    if (game::is(game::Id::FF5) && frame::on_main_thread())
        hooks::guarded("BossVisual.NecrophobeOpening", &begin_necrophobe_scene);
}

bool observe() { return frame::on_main_thread() && ready; }
uintptr_t token(void* object) { return reinterpret_cast<uintptr_t>(object); }
void* entity_of(void* unit) { return ref::rd<void*>(unit_info(unit), fEntity); }
void* art_of(void* entity) { return ref::rd<void*>(ref::rd<void*>(entity, fBody), fArt); }
int monster_id(void* unit)
{
    if (!kBattleEnemyData.is(unit)) return 0;
    return ref::call<int32_t>(mId, ref::rd<void*>(unit, fMaster));
}

bool visible_body(void* entity)
{
    auto* mesh = ref::rd<void*>(entity, fBody);
    return ref::rd<void*>(mesh, fArt) && displayed::renderer_visible(ref::rd<void*>(mesh, fRenderer));
}

void speak(const wchar_t* key)
{
    if (key && ui::prefs::visual_descriptions_enabled()) say(T(key), false);
}

using AtomosMove = void (*)(void*, float, const void*);
using UpdateEntity = void (*)(void*, const void*);
AtomosMove o_atomos_move;
UpdateEntity o_update_entity;
constexpr int kEventMoveOffset = 1;

float event_move_x(void* entity)
{
    return ref::call<unity::Vec3>(mGetMovePos, entity, kEventMoveOffset).x;
}

void remember_pull_start(void* player, void* entity)
{
    auto slot = std::find_if(pull_distances.begin(), pull_distances.end(), [player](const auto& pull) {
        return pull.player == token(player);
    });
    if (slot != pull_distances.end() && slot->entity == token(entity)) return;
    if (slot == pull_distances.end())
        slot = std::find_if(pull_distances.begin(), pull_distances.end(), [](const auto& pull) { return !pull.player; });
    if (slot == pull_distances.end()) return;
    auto* transform = unity::transform(ref::rd<void*>(entity, fBody));
    if (!transform) return;
    const float x = unity::local_position(transform).x;
    if (std::isfinite(x) && x > kWormholeX) *slot = {token(player), token(entity), x};
}

void d_atomos_move(void* provider, float progress, const void* mi)
{
    if (!observe()) return o_atomos_move(provider, progress, mi);
    const bool describe = ui::prefs::visual_descriptions_enabled();

    // This provider has already selected the eligible fallen targets. The
    // native call writes their event offsets. BattleSpriteEntity applies the
    // offsets to the transforms later in its update.
    std::array<PullTarget, 4> before{};
    bool has_target = false;
    hooks::guarded("BossVisual.AtomosStage", [&] {
        auto* action = ref::rd<void*>(provider, fAtomosAct);
        const bool new_pull = atomos_pull.action != token(action) || progress < atomos_pull.progress;
        if (new_pull) {
            atomos_pull = {};
            atomos_pull.action = token(action);
        }
        atomos_pull.progress = progress;
        const bool describe_onset = describe && !atomos_pull.spoken;
        if (!action || (!new_pull && !describe_onset)) return;
        auto* targets = ref::rd<void*>(action, fTargets);
        const int count = unity::array_length(targets);
        if (count < 1 || count > static_cast<int>(before.size())) return;
        for (int index = 0; index < count; ++index) {
            auto* player = unity::array_at(targets, index);
            auto* entity = entity_of(player);
            if (!entity) continue;
            if (new_pull && kBattlePlayerData.is(player)) remember_pull_start(player, entity);
            if (!describe_onset) continue;
            before[index] = {token(entity), event_move_x(entity)};
            has_target = true;
        }
    });
    o_atomos_move(provider, progress, mi);
    if (!has_target || !observe()) return;
    hooks::guarded("BossVisual.AtomosOffset", [&] {
        auto* action = ref::rd<void*>(provider, fAtomosAct);
        if (!action || token(action) != atomos_pull.action || atomos_pull.spoken) return;
        auto* targets = ref::rd<void*>(action, fTargets);
        const int count = unity::array_length(targets);
        if (count < 1 || count > static_cast<int>(before.size())) return;
        for (int index = 0; index < count; ++index) {
            auto* entity = entity_of(unity::array_at(targets, index));
            if (!entity || token(entity) != before[index].entity) continue;
            const auto requested = event_move_x(entity);
            if (requested < before[index].requested_x)
                atomos_pull.pending[index] = {token(entity), requested};
        }
    });
}

void d_battle_entity_update(void* entity, const void* mi)
{
    if (necrophobe.gilgamesh && token(entity) == necrophobe.gilgamesh && !necrophobe.turned && observe()) {
        o_update_entity(entity, mi);
        hooks::guarded("BossVisual.GilgameshTurn", [&] {
            const int direction = ref::rd<int>(ref::rd<void*>(entity, fBody), fRiftDirection);
            if (direction == necrophobe.gilgamesh_direction || !visible_body(entity)) return;
            necrophobe.turned = true;
            speak(L"BossVisual.NecrophobeGilgameshTurns");
        });
        return;
    }
    if (!observe() || !atomos_pull.action || atomos_pull.spoken) return o_update_entity(entity, mi);
    auto found = std::find_if(atomos_pull.pending.begin(), atomos_pull.pending.end(), [entity](auto& target) {
        return target.entity && target.entity == token(entity);
    });
    if (found == atomos_pull.pending.end()) return o_update_entity(entity, mi);

    const float prior = ref::rd<unity::Vec3>(entity, fAppliedMotion).x;
    o_update_entity(entity, mi);
    if (!observe()) return;
    hooks::guarded("BossVisual.AtomosDrawn", [&] {
        if (!ui::prefs::visual_descriptions_enabled() || event_move_x(entity) != found->requested_x) {
            *found = {};
            return;
        }
        if (!(ref::rd<unity::Vec3>(entity, fAppliedMotion).x < prior)) return;
        *found = {};
        if (!visible_body(entity)) return;
        atomos_pull.spoken = true;
        atomos_pull.pending = {};
        speak(L"BossVisual.AtomosPull");
    });
}

Request* request_for(uintptr_t animator)
{
    for (auto& request : requests)
        if (request.animator == animator) return &request;
    return nullptr;
}

void forget(Request& request)
{
    request = {};
    --pending;
}

// Match only the native staging call made by this action. Some conditions make
// Create skip the sprite write, leaving the animator's previous request intact.
thread_local Request creating;
struct CreateScope {
    Request previous = creating;
    explicit CreateScope(Request request) { creating = request; }
    ~CreateScope() { creating = previous; }
};

using Callback = void(*)(void*, const void*);
Callback o_create_sprite, o_create_deformation, o_commit_sprite, o_exit_sprite, o_start_end, o_hide, o_show;
Callback o_summon_effect, o_summon_fade_back;
using StageSprite = void(*)(void*, void*, void*, unity::Vec2, unity::Vec2, const void*);
StageSprite o_stage_sprite;

void d_stage_sprite(void* animator, void* sprite, void* shadow, unity::Vec2 face, unity::Vec2 mouth, const void* mi)
{
    o_stage_sprite(animator, sprite, shadow, face, mouth, mi);
    if ((!pending && !creating.animator) || !observe()) return;
    const auto owner = token(animator);
    if (auto* old = request_for(owner)) forget(*old);
    if (creating.animator != owner || !creating.change.key) return;
    creating.change.expected = token(sprite);
    if (!creating.change.changes_art()) return;
    if (auto* slot = request_for(0)) { *slot = creating; ++pending; }
}

void create_sprite(void* self, const void* mi, Callback original, bool changes_monster)
{
    Request request;
    if (observe()) hooks::guarded("BossVisual.SpriteAction", [&] {
        auto* act = ref::rd<void*>(self, fAct);
        auto* targets = ref::rd<void*>(act, fTargets);
        if (unity::array_length(targets) != 1) return;
        auto* unit = unity::array_at(targets, 0);
        auto* entity = entity_of(unit);
        if (!entity) return;
        auto* state = ref::rd<void*>(entity, fAnimState);
        auto* animator = ref::rd<void*>(state, fAnimator);
        if (ref::rd<void*>(animator, fAnimatorEntity) != entity) return;
        if (auto* old = request_for(token(animator))) forget(*old);
        const auto owner = monster_id(unit);
        if (!owner) return;
        const auto title = game::current();
        const auto value1 = ref::rd<int32_t>(self, fValue1);
        const auto value2 = ref::rd<int32_t>(self, fValue2);
        const auto value3 = ref::rd<int32_t>(self, fValue3);
        const wchar_t* key;
        if (changes_monster) {
            auto* monster = ref::rd<void*>(self, fDeformedMonster);
            if (!monster) return;
            key = deformation(title, owner, value1, ref::call<int32_t>(mAsset, monster), value3, value2);
        } else {
            key = scripted_sprite(title, owner, value1, value2, value3);
        }
        if (key) request = {token(animator), token(entity), {token(art_of(entity)), 0, key}};
    });
    CreateScope scope(request);
    original(self, mi);
}

void d_create_sprite(void* self, const void* mi) { create_sprite(self, mi, o_create_sprite, false); }
void d_create_deformation(void* self, const void* mi) { create_sprite(self, mi, o_create_deformation, true); }

// The summon is a different native sequence from the boss's sprite swaps.
// Its attack phase starts after the whiteout, and the next fade brings the
// battle back. Both callbacks own the same action and run once per cast.
void describe_bahamut_summon(void* self, const wchar_t* key)
{
    if (!observe() || !ui::prefs::visual_descriptions_enabled()) return;
    hooks::guarded("BossVisual.BahamutSummon", [&] {
        auto* act = ref::rd<void*>(self, fSummonAction);
        auto* abilities = ref::rd<void*>(act, fSummonAbilities);
        if (unity::list_count(abilities) != 1) return;
        const auto id = ref::call<int32_t>(mSummonAbilityId, unity::list_at(abilities, 0));
        if (id == 75 || id == 459) speak(key);
    });
}

void d_summon_effect(void* self, const void* mi)
{
    o_summon_effect(self, mi);
    describe_bahamut_summon(self, L"BossVisual.BahamutSummon");
}

void d_summon_fade_back(void* self, const void* mi)
{
    o_summon_fade_back(self, mi);
    describe_bahamut_summon(self, L"BossVisual.BahamutSummonEnd");
}

// The animation first draws the previous art. Execute/Exit apply the new body
// texture and rebuild the mesh. Check presentation only after that commit.
void commit_sprite(void* animator, const void* mi, Callback original)
{
    original(animator, mi);
    if (!observe() || !pending) return;
    auto* request = request_for(token(animator));
    if (!request) return;
    hooks::guarded("BossVisual.SpritePresented", [&] {
        auto* entity = ref::rd<void*>(animator, fAnimatorEntity);
        const auto actual = token(art_of(entity));
        if (token(entity) != request->entity || actual != request->change.expected) {
            forget(*request);
            return;
        }
        if (!request->change.presented(actual, visible_body(entity))) return;
        const auto* key = request->change.key;
        forget(*request);
        speak(key);
    });
}

void d_commit_sprite(void* self, const void* mi) { commit_sprite(self, mi, o_commit_sprite); }
void d_exit_sprite(void* self, const void* mi) { commit_sprite(self, mi, o_exit_sprite); }

void* current_enemy_list()
{
    auto* manager = il2cpp::read_static_ptr(kSwapPlugManager.get(), "instance");
    auto* status = ref::rd<void*>(manager, fSwapStatus);
    auto* info = ref::rd<void*>(status, fSwapStatusInfo);
    return ref::rd<void*>(info, fSwapEnemies);
}

void begin_necrophobe_scene()
{
    auto* enemies = current_enemy_list();
    if (unity::list_count(enemies) != 5) return;
    NecrophobeScene opening;
    size_t barrier_count = 0;
    for (int index = 0; index < 5; ++index) {
        auto* unit = unity::list_at(enemies, index);
        const int id = monster_id(unit);
        const auto body = token(entity_of(unit));
        if (!body) return;
        if (id == 369 || id == 488) opening.boss = body;
        else if (id == 386 && barrier_count < opening.barriers.size()) opening.barriers[barrier_count++] = body;
    }
    if (!opening.boss || barrier_count != opening.barriers.size()) return;
    necrophobe = opening;
    if (!ui::prefs::visual_descriptions_enabled()) return;

    constexpr int max_frames = 4;
    replacement_read_task = frame::every_frame([boss = opening.boss, remaining = max_frames]() mutable {
        const bool finished = hooks::guarded_r("BossVisual.BarriersDrawn", true, [&] {
            if (!observe() || necrophobe.boss != boss || !ui::prefs::visual_descriptions_enabled()) return true;
            auto* current = current_enemy_list();
            if (unity::list_count(current) != 5) return true;
            for (int index = 0; index < 5; ++index) {
                auto* entity = entity_of(unity::list_at(current, index));
                const auto body = token(entity);
                if (body != boss && std::find(necrophobe.barriers.begin(), necrophobe.barriers.end(), body) ==
                    necrophobe.barriers.end()) return true;
                if (!visible_body(entity)) return false;
            }
            speak(L"BossVisual.NecrophobeBarriers");
            return true;
        });
        if (!finished && --remaining > 0) return true;
        replacement_read_task = 0;
        return false;
    }, "BossVisual.BarriersDrawn", max_frames);
}

void observe_replacement_reveal(std::array<uintptr_t, 2> expected, const wchar_t* key, bool rift_boss = false)
{
    if (!ui::prefs::visual_descriptions_enabled()) return;
    cancel_replacement_read();
    // StartEnd queues destruction of the old body. Reacquire the replacement
    // from the current status list after the renderer has had a frame to draw.
    // The deferred check owns only an identity token, never a native pointer.
    constexpr int max_frames = 4;
    replacement_read_task = frame::every_frame([expected, key, rift_boss, remaining = max_frames]() mutable {
        const bool finished = hooks::guarded_r("BossVisual.ReplacementVisible", true, [&] {
            if (!observe() || !ui::prefs::visual_descriptions_enabled()) return true;
            auto* enemies = current_enemy_list();
            const int count = expected[1] ? 2 : 1;
            if (unity::list_count(enemies) != count) return true;
            bool drawn = true;
            for (int i = 0; i < count; ++i) {
                auto* unit = unity::list_at(enemies, i);
                if (token(unit) != expected[i]) return true;
                drawn &= visible_body(entity_of(unit));
            }
            if (!drawn) return false;
            if (rift_boss) necrophobe.boss = token(entity_of(unity::list_at(enemies, 0)));
            speak(key);
            return true;
        });
        if (!finished && --remaining > 0) return true;
        replacement_read_task = 0;
        return false;
    }, "BossVisual.ReplacementVisible", max_frames);
}

void d_start_end(void* self, const void* mi)
{
    const wchar_t* key = nullptr;
    std::array<uintptr_t, 2> incoming{};
    bool rift_boss = false;
    if (observe()) hooks::guarded("BossVisual.PartyIdentity", [&] {
        const int party = ref::rd<int32_t>(self, fValue1);
        if (necrophobe.boss && (party == 606 || party == 610)) {
            auto* after = ref::rd<void*>(self, fNewUnits);
            if (unity::array_length(after) != 1) return;
            auto* unit = unity::array_at(after, 0);
            if (monster_id(unit) != (party == 606 ? 477 : 489)) return;
            // The survivor has the same atlas but replaces the native body.
            if (const auto body = token(entity_of(unit))) necrophobe.boss = body;
            key = L"BossVisual.NecrophobeBarriersGone";
            incoming = {token(unit), 0};
            rift_boss = true;
            return;
        }
        if (party != 445 && party != 519 && party != 654 && party != 655 &&
            (party < 540 || party > 542) && (party < 601 || party > 604)) return;
        auto* before = ref::rd<void*>(self, fOldUnits);
        auto* after = ref::rd<void*>(self, fNewUnits);
        if (party == 601 && game::is(game::Id::FF5) && unity::array_length(after) == 2) {
            // The surviving Gargoyle invokes this exact party only after
            // losing its partner. Both restored bodies must actually appear.
            auto* first = unity::array_at(after, 0);
            auto* second = unity::array_at(after, 1);
            if (first != second && monster_id(first) == 345 && monster_id(second) == 345) {
                key = L"BossVisual.GargoylesRise";
                incoming = {token(first), token(second)};
            }
            return;
        }
        if (unity::array_length(before) != 1 || unity::array_length(after) != 1) return;
        auto* old_unit = unity::array_at(before, 0);
        auto* new_unit = unity::array_at(after, 0);
        key = replacement(game::current(), party, monster_id(old_unit), monster_id(new_unit));
        if (key) incoming = {token(new_unit), 0};
    });
    o_start_end(self, mi);
    if (key && observe()) hooks::guarded("BossVisual.PartyShown", [&] {
        observe_replacement_reveal(incoming, key, rift_boss);
    });
}

using PlayedEnd = bool(*)(void*, const void*);
PlayedEnd o_flower_played_end;

bool d_flower_played_end(void* self, const void* mi)
{
    const bool finished = o_flower_played_end(self, mi);
    if (!observe()) return finished;
    hooks::guarded("BossVisual.EnemySummoned", [&] {
        // The native result can be true without creating an enemy. Wait for
        // the assigned slot and its drawn body in the live list.
        const int slot = ref::rd<int32_t>(self, fSummonedSlot);
        if (slot <= 0) return;
        const int id = ref::call<int32_t>(mId, ref::rd<void*>(self, fSummonedMonster));
        const bool gilgamesh = id == 391 && necrophobe.boss && !necrophobe.gilgamesh;
        const bool enkidu = id == 326 && !enkidu_presented;
        const bool flower = finished && id >= 320 && id <= 324;
        if (!gilgamesh && (!(enkidu || flower) || !ui::prefs::visual_descriptions_enabled())) return;
        auto* enemies = current_enemy_list();
        const int count = unity::list_count(enemies);
        if (count < 1 || count > 9) return;
        for (int i = 0; i < count; ++i) {
            auto* unit = unity::list_at(enemies, i);
            if (ref::rd<int32_t>(unit, fEnemySlot) != slot || monster_id(unit) != id) continue;
            auto* entity = entity_of(unit);
            if (!visible_body(entity)) return;
            if (gilgamesh) {
                necrophobe.gilgamesh = token(entity);
                necrophobe.gilgamesh_direction = ref::rd<int>(ref::rd<void*>(entity, fBody), fRiftDirection);
                speak(L"BossVisual.NecrophobeGilgameshArrives");
            } else if (enkidu) {
                enkidu_presented = true;
                speak(L"BossVisual.FleetEnkidu");
            } else if (auto& presented = presented_flowers[id - 320]; presented != token(unit)) {
                presented = token(unit);
                speak(L"BossVisual.DragonFlower");
            }
            return;
        }
    });
    return finished;
}

Callback o_necrophobe_down;
void d_necrophobe_down(void* animator, const void* mi)
{
    const wchar_t* key = nullptr;
    if (necrophobe.boss && observe() && ui::prefs::visual_descriptions_enabled()) {
        hooks::guarded("BossVisual.NecrophobeDown", [&] {
            auto* entity = ref::rd<void*>(animator, fAnimatorEntity);
            if (!entity || !visible_body(entity)) return;
            const auto body = token(entity);
            if (body == necrophobe.boss && !necrophobe.boss_down) {
                necrophobe.boss_down = true;
                key = L"BossVisual.NecrophobeFades";
            } else if (body == necrophobe.gilgamesh && !necrophobe.gilgamesh_down) {
                necrophobe.gilgamesh_down = true;
                key = L"BossVisual.NecrophobeGilgameshFades";
            } else if (auto barrier = std::find(necrophobe.barriers.begin(), necrophobe.barriers.end(), body);
                       barrier != necrophobe.barriers.end()) {
                *barrier = 0;
                key = L"BossVisual.NecrophobeBarrierFades";
            }
        });
    }
    o_necrophobe_down(animator, mi);
    if (key && observe()) speak(key);
}

using RiftPlayEffect = void (*)(void*, bool, const void*);
using RiftEffectCreated = void (*)(void*, void*, const void*);
RiftPlayEffect o_rift_play_effect;
RiftEffectCreated o_rift_effect_created;

#include "ff5_finale_battle_cues.inl"
#include "ff6_thamasa_aftermath.inl"

RiftEffectCreated o_ff6_effect_created;

void d_ff6_effect_created(void* self, void* effect, const void* method)
{
    o_ff6_effect_created(self, effect, method);
    if (finale_effect.controller && token(self) == finale_effect.controller && observe())
        hooks::guarded("BossVisual.FF6EffectVisible", [&] { show_finale_effect(self, effect); });
}

void d_rift_play_effect(void* self, bool enemy_side, const void* mi)
{
    if (necrophobe.gilgamesh && observe()) hooks::guarded("BossVisual.RiftEffectRequested", [&] {
        const auto controller = token(ref::rd<void*>(self, fRiftEffectController));
        if (!controller) return;
        if (controller == necrophobe.effect_controller) necrophobe.effect_controller = 0;
        auto* attack_entity = ref::rd<void*>(self, fRiftCaster);
        const auto caster = token(attack_entity);
        if ((caster != necrophobe.boss && caster != necrophobe.gilgamesh) ||
            !ui::prefs::visual_descriptions_enabled()) return;
        auto* loader = ref::rd<void*>(self, fRiftEffectLoader);
        const int asset = ref::call<int>(mRiftEffectId, ref::rd<void*>(loader, fRiftEffectAsset));
        const wchar_t* key = nullptr;
        if (caster == necrophobe.gilgamesh && asset == 5) {
            key = L"BossVisual.NecrophobeGilgameshHeals";
        } else if (caster == necrophobe.boss && asset == 29) {
            key = L"BossVisual.NecrophobeFlare";
        } else if (caster == necrophobe.gilgamesh && asset == 52) {
            key = L"BossVisual.NecrophobeExplosion";
        }
        const auto mesh = token(ref::rd<void*>(attack_entity, fBody));
        if (!key || !mesh) return;
        necrophobe.effect_controller = controller;
        necrophobe.effect_attack_mesh = mesh;
        necrophobe.effect_key = key;
    });
    o_rift_play_effect(self, enemy_side, mi);
}

void d_rift_effect_created(void* self, void* effect, const void* mi)
{
    o_rift_effect_created(self, effect, mi);
    if (finale_effect.controller && token(self) == finale_effect.controller && observe())
        hooks::guarded("BossVisual.FinaleEffectVisible", [&] { show_finale_effect(self, effect); });
    if (!necrophobe.effect_controller || token(self) != necrophobe.effect_controller || !observe()) return;
    hooks::guarded("BossVisual.RiftEffectVisible", [&] {
        // The asset loader chooses the action's prefab. The async callback
        // commits its active instance to the controller for the same caster.
        if (token(ref::rd<void*>(self, fRiftEffectAttackMesh)) != necrophobe.effect_attack_mesh ||
            ref::rd<void*>(self, fRiftEffectObject) != effect || !unity::active_in_hierarchy(effect)) return;
        necrophobe.effect_controller = 0;
        speak(necrophobe.effect_key);
    });
}

void hide_change(void* self, const void* mi, Callback original, bool withdrawing)
{
    void* state = nullptr;
    void* entity = nullptr;
    int before = -1;
    int asset = 0;
    if (observe()) hooks::guarded("BossVisual.ShellIdentity", [&] {
        entity = ref::rd<void*>(self, fConditionBody);
        if (!kEnemyEntity.is(entity)) return;
        asset = ref::rd<int32_t>(entity, fInitialAsset);
        if (!no_select_actor(asset, withdrawing) || (withdrawing && !visible_body(entity))) return;
        state = ref::rd<void*>(entity, fAnimState);
        if (!state) return;
        before = ref::rd<int32_t>(state, fStanding);
    });
    original(self, mi);
    if (state && observe()) hooks::guarded("BossVisual.NoSelectShown", [&] {
        if (ref::rd<void*>(self, fConditionBody) != entity || ref::rd<void*>(entity, fAnimState) != state) return;
        const auto* key = no_select_pose(asset, before, ref::rd<int32_t>(state, fStanding), withdrawing);
        // The shell head can still be hidden on the clock that commits the
        // emergence animation. Its accepted standing change starts the reveal.
        if (key && (withdrawing || shell(asset, false) || visible_body(entity))) speak(key);
    });
}

void d_hide(void* self, const void* mi) { hide_change(self, mi, o_hide, true); }
void d_show(void* self, const void* mi) { hide_change(self, mi, o_show, false); }

// The FFVI script applies alpha 1 to the newly exposed body, then the shadow.
// Only watch these writes while that exact script is on the native stack.
thread_local void** painting_reveal = nullptr;
struct PaintingScope {
    void** previous = painting_reveal;
    explicit PaintingScope(void*& body) { painting_reveal = &body; }
    ~PaintingScope() { painting_reveal = previous; }
};
using SetFloat = void(*)(void*, void*, float, const void*);
SetFloat o_set_float;
void d_set_float(void* mesh, void* property, float value, const void* mi)
{
    o_set_float(mesh, property, value, mi);
    if (!painting_reveal || *painting_reveal || value != 1.0f) return;
    hooks::guarded("BossVisual.PaintingAlpha", [&] {
        if (ref::str(property) == L"_Alpha") *painting_reveal = mesh;
    });
}

using Script = int32_t(*)(void*, const void*);
Script o_painting;
Script o_sandworm_move, o_sandworm_reveal, o_neo_move, o_gilgamesh_change;
Script o_statue_middle, o_statue_upper;

int32_t describe_statue_tier(int32_t result, size_t tier, const wchar_t* cue)
{
    // These two finale instructions return zero after the native controller
    // sets the last background position. Earlier interpolation clocks return 1.
    if (result == 0 && observe() && !statue_tiers_revealed[tier]) {
        statue_tiers_revealed[tier] = true;
        hooks::guarded("BossVisual.StatueTier", [cue] { speak(cue); });
    }
    return result;
}

int32_t d_statue_middle(void* core, const void* method)
{
    return describe_statue_tier(o_statue_middle(core, method), 0, L"BossVisual.StatueMiddleTier");
}

int32_t d_statue_upper(void* core, const void* method)
{
    return describe_statue_tier(o_statue_upper(core, method), 1, L"BossVisual.StatueUpperTier");
}

void* enemy_units()
{
    auto* manager = ref::call_static<void*>(mPlugInstance);
    return ref::call<void*>(mEnemyUnits, manager);
}

#include "ff5_ending_reports.inl"

void describe_tunnel_armor()
{
    // The cave event starts formation 437 directly. Its digging machine
    // first becomes visible as this native enemy sprite in battle.
    auto* enemies = enemy_units();
    const int count = unity::array_length(enemies);
    if (count < 1 || count > 9) return;
    for (int index = 0; index < count; ++index) {
        auto* entity = entity_of(unity::array_at(enemies, index));
        if (ref::rd<int32_t>(entity, fInitialAsset) != 274 || !visible_body(entity)) continue;
        tunnel_armor_described = true;
        speak(L"Enemy appearance mn_ff6_106_c00");
        return;
    }
}

void* sandworm_body()
{
    auto* enemies = enemy_units();
    const int count = unity::array_length(enemies);
    if (count < 1 || count > 9) return nullptr;
    for (int index = 0; index < count; ++index) {
        auto* unit = unity::array_at(enemies, index);
        if (monster_id(unit) == 294) return entity_of(unit);
    }
    return nullptr;
}

int32_t d_sandworm_move(void* interpreter, const void* mi)
{
    if (!observe() || sandworm_moved) return o_sandworm_move(interpreter, mi);
    void* transform = nullptr;
    unity::Vec3 before{};
    hooks::guarded("BossVisual.SandwormBefore", [&] {
        transform = unity::transform(sandworm_body());
        if (transform) before = unity::local_position(transform);
    });
    const auto result = o_sandworm_move(interpreter, mi);
    if (transform && observe()) hooks::guarded("BossVisual.SandwormMoved", [&] {
        if (unity::transform(sandworm_body()) != transform) return;
        const auto after = unity::local_position(transform);
        sandworm_moved = std::abs(after.x-before.x) > 0.01f || std::abs(after.y-before.y) > 0.01f;
    });
    return result;
}

int32_t d_sandworm_reveal(void* interpreter, const void* mi)
{
    const auto result = o_sandworm_reveal(interpreter, mi);
    if (result == 0 && observe() && sandworm_moved) hooks::guarded("BossVisual.SandwormShown", [&] {
        sandworm_moved = false;
        if (visible_body(sandworm_body())) speak(L"BossVisual.SandwormMoved");
    });
    return result;
}

int32_t d_neo_move(void* interpreter, const void* mi)
{
    const auto result = o_neo_move(interpreter, mi);
    if (!observe() || neo_exdeath_described || !ui::prefs::visual_descriptions_enabled()) return result;
    // The later movement command runs after the native replacement has loaded
    // its assets. Wait for the one visible body in the new party. The other
    // targetable parts have transparent sprites.
    hooks::guarded("BossVisual.NeoExdeathShown", [&] {
        auto* enemies = enemy_units();
        const int count = unity::array_length(enemies);
        if (count < 1 || count > 9) return;
        for (int index = 0; index < count; ++index) {
            auto* unit = unity::array_at(enemies, index);
            if (monster_id(unit) != 388 || !visible_body(entity_of(unit))) continue;
            neo_exdeath_described = true;
            speak(L"BossVisual.NeoExdeath");
            break;
        }
    });
    return result;
}

bool gilgamesh_reveal_pending()
{
    if (!observe() || !ui::prefs::visual_descriptions_enabled()) return false;
    auto* enemies = enemy_units();
    const int count = unity::array_length(enemies);
    if (count < 1 || count > 9) return false;
    for (int index = 0; index < count; ++index) {
        auto* unit = unity::array_at(enemies, index);
        if (monster_id(unit) != 334 || ref::rd<int32_t>(unit, fEnemySlot) != 5 ||
            ref::call<int32_t>(mAsset, ref::rd<void*>(unit, fMaster)) != 267) continue;
        if (!visible_body(entity_of(unit))) return true;
        gilgamesh_form_described = true;
        speak(L"BossVisual.GilgameshArms");
        return false;
    }
    return false;
}

int32_t d_gilgamesh_change(void* interpreter, const void* mi)
{
    const auto result = o_gilgamesh_change(interpreter, mi);
    if (result != 0 || !observe() || gilgamesh_form_described || replacement_read_task) return result;
    // The battle script returns 1 while the native enemy creation is busy.
    // A completed command may leave the new body awaiting its first draw.
    hooks::guarded("BossVisual.GilgameshReady", [] {
        if (!gilgamesh_reveal_pending()) return;
        constexpr int max_frames = 4;
        replacement_read_task = frame::every_frame([remaining = max_frames]() mutable {
            if (hooks::guarded_r("BossVisual.GilgameshDraw", false, &gilgamesh_reveal_pending) &&
                --remaining > 0) return true;
            replacement_read_task = 0;
            return false;
        }, "BossVisual.GilgameshDraw", max_frames);
    });
    return result;
}

int32_t d_painting(void* interpreter, const void* mi)
{
    if (!observe()) return o_painting(interpreter, mi);
    void* body = nullptr;
    const auto result = [&] {
        PaintingScope scope(body);
        return o_painting(interpreter, mi);
    }();
    if (!body || !observe()) return result;
    hooks::guarded("BossVisual.PaintingShown", [&] {
        auto* enemies = enemy_units();
        const int count = unity::array_length(enemies);
        if (count < 1 || count > 9) return;
        for (int index = 0; index < count; ++index) {
            auto* entity = entity_of(unity::array_at(enemies, index));
            if (ref::rd<void*>(entity, fBody) != body) continue;
            const int asset = ref::rd<int32_t>(entity, fInitialAsset);
            if ((asset == 300 || asset == 317) && visible_body(entity)) {
                const auto* key = painting(painting_asset, asset);
                painting_asset = asset;
                speak(key);
            }
            break;
        }
    });
    return result;
}

int install()
{
    if (!game::in(kVisualGames)) return 0;
    events::on(events::Kind::BattleEntering, &close);
    events::on(events::Kind::BattleStart, &open);
    events::on(events::Kind::BattleEnd, &close);
    events::on(events::Kind::TitleScreen, &close);
    if (game::is(game::Id::FF6)) {
        const int hide = hooks::attach(mHide, &d_hide, &o_hide);
        const int show = hooks::attach(mShow, &d_show, &o_show);
        const int painting = hooks::attach(mPainting, &d_painting, &o_painting);
        const int effect_created = hooks::attach(mFF6EffectCreated, &d_ff6_effect_created, &o_ff6_effect_created);
        const int reaction = effect_created &&
            hooks::attach(mFinaleReactionUpdate, &d_finale_reaction, &o_finale_reaction);
        const int effect_request = reaction &&
            hooks::attach(mFinaleFixPlay, &d_finale_fix_play, &o_finale_fix_play);
        return hide + show + painting + hooks::attach(mSetFloat, &d_set_float, &o_set_float) +
            hooks::attach(mStatueMiddle, &d_statue_middle, &o_statue_middle) +
            hooks::attach(mStatueUpper, &d_statue_upper, &o_statue_upper) +
            effect_created + reaction + effect_request + install_thamasa_aftermath();
    }
    const int sprite = hooks::attach(mCreateSprite, &d_create_sprite, &o_create_sprite);
    const int stage = hooks::attach(mStageSprite, &d_stage_sprite, &o_stage_sprite);
    const int commit = hooks::attach(mCommitSprite, &d_commit_sprite, &o_commit_sprite);
    const int party = hooks::attach(mStartEnd, &d_start_end, &o_start_end);
    const int shared = sprite + stage + commit + party;
    // FFIV folds ExecuteChangeSprite and ExitChangeSprite to the same body.
    if (game::is(game::Id::FF4)) {
        const int summon = hooks::attach(mStartSummonEffect, &d_summon_effect, &o_summon_effect);
        return shared + summon + hooks::attach(mFadeBackFromSummon, &d_summon_fade_back, &o_summon_fade_back);
    }
    const int exit = hooks::attach(mExitSprite, &d_exit_sprite, &o_exit_sprite);
    const int deform = hooks::attach(mCreateDeformation, &d_create_deformation, &o_create_deformation);
    const int sandworm = hooks::attach(mSandwormMove, &d_sandworm_move, &o_sandworm_move);
    const int motion = hooks::attach(mUpdateEntity, &d_battle_entity_update, &o_update_entity);
    const int pull = motion && hooks::attach(mAtomosMove, &d_atomos_move, &o_atomos_move);
    const int necrophobe_down = hooks::attach(mDownStart, &d_necrophobe_down, &o_necrophobe_down);
    const int rift_effect_commit = hooks::attach(mRiftEffectCreated, &d_rift_effect_created, &o_rift_effect_created);
    const int rift_effect_request = rift_effect_commit && hooks::attach(mRiftPlayEffect, &d_rift_play_effect, &o_rift_play_effect);
    const int finale_reaction = rift_effect_commit &&
        hooks::attach(mFinaleReactionUpdate, &d_finale_reaction, &o_finale_reaction);
    const int finale_effect_request = finale_reaction &&
        hooks::attach(mFinaleFixPlay, &d_finale_fix_play, &o_finale_fix_play);
    return shared + exit + deform + sandworm + hooks::attach(mSandwormReveal, &d_sandworm_reveal, &o_sandworm_reveal) +
           hooks::attach(mNeoMove, &d_neo_move, &o_neo_move) +
           hooks::attach(mGilgameshChange, &d_gilgamesh_change, &o_gilgamesh_change) +
           hooks::attach(mFlowerPlayedEnd, &d_flower_played_end, &o_flower_played_end) + motion + pull +
           necrophobe_down + rift_effect_commit + rift_effect_request + finale_reaction + finale_effect_request +
           install_ending_reports();
}
core::Install registration{"Battle.BossVisuals", &install, 117};
}

bool revealed_painting_art(int asset)
{
    return observe() && painting_asset != 0 && painting_asset == asset;
}

void* visible_neo_exdeath_sprite()
{
    if (!observe() || !game::is(game::Id::FF5)) return nullptr;
    auto* enemies = current_enemy_list();
    const int count = unity::list_count(enemies);
    if (count < 1 || count > 9) return nullptr;
    for (int i = 0; i < count; ++i) {
        auto* unit = unity::list_at(enemies, i);
        if (monster_id(unit) != 388) continue;
        auto* entity = entity_of(unit);
        return visible_body(entity) ? art_of(entity) : nullptr;
    }
    return nullptr;
}

std::optional<int> atomos_pull_percent(void* player)
{
    if (!game::is(game::Id::FF5) || !observe() || !player) return {};
    const auto slot = std::find_if(pull_distances.begin(), pull_distances.end(), [player](const auto& pull) {
        return pull.player == token(player);
    });
    if (slot == pull_distances.end() || ref::rd<bool>(player, fPullWithdrawn)) return {};
    auto* parameter = unit_parameter(player);
    if (!parameter || param_current_hp(parameter) > 0) return {};
    auto* entity = entity_of(player);
    if (slot->entity != token(entity) || !visible_body(entity)) return {};
    auto* transform = unity::transform(ref::rd<void*>(entity, fBody));
    if (!transform) return {};
    // The Wormhole script compares the drawn body's local X to -100. Its
    // action timeline restarts with every pull and cannot measure distance.
    const float x = unity::local_position(transform).x;
    if (!std::isfinite(x)) return {};
    if (x < kWormholeX) return 100;
    if (x >= slot->start_x) return 0;
    return std::min(99, static_cast<int>(100.f * (slot->start_x - x) / (slot->start_x - kWormholeX)));
}

} // namespace ffpr::battle::boss_visuals
