// check-sources: json.cpp text.cpp
// Run the production detours against native-layout stand-ins and the shipped catalogs.
#include "../src/core/battle/boss_visuals.cpp"
#include "../src/core/json.h"
#include <array>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <string_view>
#include <tuple>

namespace fixture {
game::Id title = game::Id::FF4;
bool main_thread = true;
bool stage_art = true;
bool renderer_visible = true;
bool visual_descriptions = true;
bool finish_mesh = false;
bool aftermath_field = false;
std::wstring aftermath_script = L"sc_b_0555_1";
bool forwarded = true;
int spoken = 0;
std::wstring last;

struct Monster { int id, asset; };
struct Mesh { void* sprite; void* renderer; float x = 0; int direction = 0; };
struct Animator;
struct State { Animator* animator; int standing = 0; };
struct Entity { Mesh* body; State* state; unity::Vec3 requested{}, applied{}; int asset = 0; };
struct NoSelect { Entity* body; int next; };
struct Animator { Entity* entity; void* staged; };
struct Unit { Entity* entity; Monster* master; int slot = 0; int hp = 0; bool withdrawn = false; };
struct Targets { int length; void* unit; void* other = nullptr; std::array<void*, 3> tail{}; };
struct Act { Targets* targets; Targets* abilities = nullptr; };
struct PullProvider { Act* action; };
struct Function { Act* act; int value1, value2, value3; Monster* monster; Targets* before; Targets* after; };
struct StatusInfo { Targets* enemies; };
struct Status { StatusInfo* info; };
struct Manager { Status* status; };
struct FlowerSummon { Monster* monster; int slot; };
struct RiftEffect { bool active; };
struct RiftEffectPlayback { Mesh* attack; RiftEffect* effect = nullptr; };
struct RiftEffectLoader { Monster* asset; };
struct RiftEffectSource { Entity* caster; RiftEffectLoader* loader; RiftEffectPlayback* playback; };
struct FinaleReaction {
    RiftEffect* instance;
    int type;
    ffpr::battle::boss_visuals::FinaleReactionProperty property;
    void* reaction;
    bool playing = false;
};
struct EndingMotion { Entity* entity; };
struct EndingSprite { RiftEffect presentation; bool enabled; void* art; };
struct EndingPortrait { EndingSprite* sprite; };
struct EndingGroup { std::array<EndingSprite*, 4> sprites; };
using EndingView = std::map<std::string_view, std::wstring>;
struct EndingReport { EndingView* view; };
int ending_tint_name;
bool accept_reaction = false;
bool flower_finished = false;
int gilgamesh_result = 0;

int previous_art, next_art, shadow;
Mesh mesh{&previous_art, &mesh};
State state;
Entity entity{&mesh, &state};
Animator animator{&entity, nullptr};
Monster master{188, 202}, open_wings{281, 245};
Unit unit{&entity, &master};
Targets targets{1, &unit};
Act act{&targets};
Function fn{&act, 0, 201, 167, &open_wings, nullptr, nullptr};
Mesh lord_mesh{&next_art, &lord_mesh};
Entity lord_entity{&lord_mesh, nullptr};
Monster lord_master{195, 184};
Unit lord_unit{&lord_entity, &lord_master};
Targets lord_party{1, &lord_unit};
StatusInfo lord_info{&lord_party};
Status lord_status{&lord_info};
Manager lord_manager{&lord_status};
bool lord_drawn = false;
bool outgoing_active = false;
frame::Step lord_step;
int allowed_frames = 0;
const void* method_info = &fn;
const unity::Vec2 face{1, 2}, mouth{3, 4};
bool apply_pull = true;
std::array<Unit, 5> rift_units{};
std::array<Mesh, 5> rift_meshes{};
bool rift_drawn = false;

void shell_animation(void* self, const void* mi)
{
    forwarded &= mi == method_info;
    auto& condition = *static_cast<NoSelect*>(self);
    condition.body->state->standing = condition.next;
    // Unity can still report an undrawn mesh during the first native clock
    // of the appearance animation.
    renderer_visible = false;
}

unity::Vec3 event_offset(void* self, int type, const void*) {
    forwarded &= type == 1;
    return static_cast<Entity*>(self)->requested;
}
void request_pull(void* self, float progress, const void* mi)
{
    forwarded &= mi == method_info;
    auto* cast = static_cast<PullProvider*>(self);
    if (cast->action && cast->action->targets)
        static_cast<Unit*>(cast->action->targets->unit)->entity->requested.x = -progress * 20;
}
void draw_pull(void* self, const void* mi)
{
    forwarded &= mi == method_info;
    auto* body = static_cast<Entity*>(self);
    if (apply_pull) body->applied = body->requested;
    finish_mesh = true;
}

int monster_id(void* self, const void*) { return static_cast<Monster*>(self)->id; }
int monster_asset(void* self, const void*) { return static_cast<Monster*>(self)->asset; }
void* plug_instance(const void*) { return &lord_manager; }
void* current_enemies(void*, const void*) { return &targets; }
int32_t move_neo(void* interpreter, const void* mi)
{
    forwarded &= interpreter == &fn && mi == method_info;
    finish_mesh = true;
    return 3;
}
int32_t change_gilgamesh(void* interpreter, const void* mi)
{
    forwarded &= interpreter == &fn && mi == method_info;
    finish_mesh = gilgamesh_result == 0;
    return gilgamesh_result;
}
void stage(void* self, void* art, void* shadow_sprite, unity::Vec2 first, unity::Vec2 second, const void* mi)
{
    forwarded &= self == &animator && shadow_sprite == &shadow && mi == method_info &&
        first.x == face.x && first.y == face.y && second.x == mouth.x && second.y == mouth.y;
    static_cast<Animator*>(self)->staged = art;
}
void* incoming_art = &next_art;
void create(void* self, const void* mi)
{
    forwarded &= self == &fn && mi == method_info;
    if (stage_art) ffpr::battle::boss_visuals::d_stage_sprite(&animator, incoming_art, &shadow, face, mouth, mi);
}
void commit(void* self, const void* mi)
{
    forwarded &= self == &animator && mi == method_info;
    mesh.sprite = static_cast<Animator*>(self)->staged;
    finish_mesh = true;
}
void complete_swap(void* self, const void* mi)
{
    forwarded &= self == &fn && mi == method_info;
    finish_mesh = true;
}
bool finish_flower(void*, const void* mi)
{
    forwarded &= mi == method_info;
    finish_mesh = true;
    return flower_finished;
}
void start_rift_effect(void* self, bool enemy_side, const void* mi)
{
    forwarded &= enemy_side && mi == method_info;
    auto* source = static_cast<RiftEffectSource*>(self);
    source->playback->attack = source->caster->body;
}
void commit_rift_effect(void* self, void* effect, const void* mi)
{
    forwarded &= mi == method_info;
    static_cast<RiftEffectPlayback*>(self)->effect = static_cast<RiftEffect*>(effect);
    finish_mesh = true;
}
void start_rift_down(void*, const void* mi)
{
    forwarded &= mi == method_info;
    finish_mesh = true;
}
void start_finale_effect(void*, const void* mi) { forwarded &= mi == method_info; }
void advance_finale_reaction(void* self, float clock, const void* mi)
{
    forwarded &= mi == method_info;
    auto* reaction = static_cast<FinaleReaction*>(self);
    reaction->playing = accept_reaction && clock >= reaction->property.delay;
}
bool finale_reaction_playing(void* self, const void*) { return static_cast<FinaleReaction*>(self)->playing; }
bool ending_sprite_enabled(void* self, const void*) { return static_cast<EndingSprite*>(self)->enabled; }
void* ending_sprite_art(void* self, const void*) { return static_cast<EndingSprite*>(self)->art; }
void tick_lord()
{
    if (lord_step && !lord_step()) lord_step = {};
}
}

namespace core { Install::Install(const char* n, int (*f)(), int o, uint8_t g) : name(n), fn(f), order(o), games(g) {} }
namespace game { Id current() { return fixture::title; } }
namespace frame {
bool on_main_thread() { return fixture::main_thread; }
int every_frame(Step step, const char*, int max_frames) {
    fixture::allowed_frames = max_frames;
    fixture::lord_step = std::move(step);
    return 1;
}
void cancel(int) { fixture::lord_step = {}; }
}
namespace settings {
bool get_bool(const char* key, bool fallback)
{
    return std::string_view(key) == ui::prefs::kVisualDescriptions ? fixture::visual_descriptions : fallback;
}
}
namespace events { void on(Kind, Handler) {} }
namespace hooks {
bool attach_raw(ref::Method& method, void* detour, void** original)
{
    using namespace ffpr::battle::boss_visuals;
    if (&method != &mGilgameshChange || !method.cls.applies() ||
        detour != reinterpret_cast<void*>(&d_gilgamesh_change)) return false;
    *original = reinterpret_cast<void*>(&fixture::change_gilgamesh);
    return true;
}
void note_fault(const char*) { std::abort(); }
}
namespace ref {
Class::Class(const char* n, const char* c, uint8_t g, const char* a) : ns(n), name(c), games(g), assembly(a) {}
Field::Field(Class& c, const char* n, const char* a) : cls(c), name(n), alt(a) {}
Method::Method(Class& c, const char* n, int a) : cls(c), name(n), argc(a) {}
bool Class::is(void* object) {
    if (this == &ffpr::battle::boss_visuals::kEnemyEntity) return object == &fixture::entity;
    return object == &fixture::unit || object == &fixture::lord_unit ||
        std::any_of(fixture::rift_units.begin(), fixture::rift_units.end(), [object](const auto& unit) { return object == &unit; });
}
il2cpp::Class* Class::get() { return reinterpret_cast<il2cpp::Class*>(this); }
int32_t Field::get() { return off_; }
il2cpp::Method* Method::get() { return nullptr; }
void* Method::ptr() {
    if (this == &ffpr::battle::boss_visuals::mId || this == &ffpr::battle::boss_visuals::mSummonAbilityId ||
        this == &ffpr::battle::boss_visuals::mRiftEffectId ||
        this == &ffpr::battle::boss_visuals::mAftermathEffectId)
        return reinterpret_cast<void*>(&fixture::monster_id);
    if (this == &ffpr::battle::boss_visuals::mAsset) return reinterpret_cast<void*>(&fixture::monster_asset);
    if (this == &ffpr::battle::boss_visuals::mPlugInstance) return reinterpret_cast<void*>(&fixture::plug_instance);
    if (this == &ffpr::battle::boss_visuals::mEnemyUnits) return reinterpret_cast<void*>(&fixture::current_enemies);
    if (this == &ffpr::battle::boss_visuals::mGetMovePos) return reinterpret_cast<void*>(&fixture::event_offset);
    if (this == &ffpr::battle::boss_visuals::mFinaleReactionPlaying)
        return reinterpret_cast<void*>(&fixture::finale_reaction_playing);
    if (this == &ffpr::battle::boss_visuals::mEndingRendererEnabled)
        return reinterpret_cast<void*>(&fixture::ending_sprite_enabled);
    if (this == &ffpr::battle::boss_visuals::mEndingSprite)
        return reinterpret_cast<void*>(&fixture::ending_sprite_art);
    return nullptr;
}
void call_failed_note(const char*) { std::abort(); }
std::wstring str(void* object) { return object == &fixture::ending_tint_name ? L"_TintColor" : L""; }
void* instance(Class&) { return &fixture::aftermath_field; }
std::wstring rd_str_bounded(void*, Field&, size_t) { return fixture::aftermath_script; }
}
namespace il2cpp {
void* read_static_ptr(Class*, const char*) { return &fixture::lord_manager; }
}
namespace unity {
int array_length(void* array) { return array ? static_cast<fixture::Targets*>(array)->length : 0; }
void* array_at(void* array, int index) {
    auto& targets = *static_cast<fixture::Targets*>(array);
    if (index == 0) return targets.unit;
    if (index == 1) return targets.other;
    return targets.tail.at(static_cast<size_t>(index - 2));
}
int list_count(void* list) { return array_length(list); }
void* list_at(void* list, int index) { return array_at(list, index); }
void* transform(void* object) { return object == &fixture::mesh || object == &fixture::lord_mesh ? object : nullptr; }
Vec3 local_position(void* transform) { return {static_cast<fixture::Mesh*>(transform)->x, 0, 0}; }
bool active_in_hierarchy(void* object) { return object && static_cast<fixture::RiftEffect*>(object)->active; }
void* game_object(void* object) { return static_cast<fixture::FinaleReaction*>(object)->instance; }
}
namespace displayed {
std::wstring text_field(void* view, const char* field) {
    if (!view) return {};
    const auto& fields = *static_cast<const fixture::EndingView*>(view);
    const auto found = fields.find(field);
    return found != fields.end() ? found->second : L"";
}
std::wstring pair(void* view, const char* label, const char* value) {
    const auto l = text_field(view, label);
    const auto v = text_field(view, value);
    return v.empty() || l.empty() ? v : l + L" " + v;
}
bool container_visible(void* entity) { return entity == &fixture::entity && fixture::outgoing_active; }
bool renderer_visible(void* renderer) {
    return (renderer == &fixture::mesh && fixture::renderer_visible) ||
           (renderer == &fixture::lord_mesh && fixture::lord_drawn) ||
           (fixture::rift_drawn && std::any_of(fixture::rift_meshes.begin(), fixture::rift_meshes.end(),
                [renderer](const auto& mesh) { return renderer == &mesh; }));
}
}
namespace ffpr::battle {
ref::Class kBattleEnemyData{"Last.Battle", "BattleEnemyData"};
ref::Class kBattlePlayerData{"Last.Battle", "BattlePlayerData"};
void* unit_info(void* unit) { return unit; }
void* unit_parameter(void* unit) { return unit; }
int param_current_hp(void* unit) { return static_cast<fixture::Unit*>(unit)->hp; }
void* function_unit(void*) { return nullptr; }
}
namespace modtext {
std::wstring T(std::wstring_view key) { return std::wstring(key); }
std::wstring TF(std::wstring_view key, std::initializer_list<std::wstring> args) {
    auto text = std::wstring(key);
    if (!args.size()) return text;
    const auto slot = text.find(L"{0}");
    if (slot != std::wstring::npos) text.replace(slot, 3, *args.begin());
    return text;
}
}
namespace ffpr {
void say(std::wstring_view key, bool interrupt) {
    fixture::forwarded &= !interrupt && fixture::finish_mesh;
    ++fixture::spoken;
    fixture::last = key;
}
}

namespace {
using namespace ffpr::battle::boss_visuals;
using game::Id;
int failures = 0;

void expect(bool passed, const char* why)
{
    if (passed) return;
    ++failures;
    std::printf("FAIL %s\n",why);
}

json::Value catalog(int title)
{
    std::ifstream input("data/ff"+std::to_string(title)+"/mod_text.json",std::ios::binary);
    const std::string bytes(std::istreambuf_iterator<char>(input),{});
    json::Value result;
    expect(json::parse(bytes,result),"Game mod text parses");
    return result;
}

void check_key(const json::Value& catalog, const wchar_t* key)
{
    const auto* entry = key ? catalog.get(key) : nullptr;
    expect(entry != nullptr,"Audited visual has a localized cue");
    if (!entry) return;
    constexpr std::array locales{L"en",L"ja",L"fr",L"it",L"de",L"es",L"ko",L"zht",L"zhc",L"ru",L"th",L"pt"};
    for (auto* language : locales) {
        const auto* text=entry->get(language);
        expect(text&&text->is_string()&&!text->s.empty(),"Cue is present in each game language");
    }
}

void check_detours()
{
    using namespace fixture;
    fAct.off_ = offsetof(Function, act);
    fTargets.off_ = offsetof(Act, targets);
    fEntity.off_ = offsetof(Unit, entity);
    fMaster.off_ = offsetof(Unit, master);
    fValue1.off_ = offsetof(Function, value1);
    fValue2.off_ = offsetof(Function, value2);
    fValue3.off_ = offsetof(Function, value3);
    fDeformedMonster.off_ = offsetof(Function, monster);
    fAnimState.off_ = offsetof(Entity, state);
    fAnimator.off_ = offsetof(State, animator);
    fAnimatorEntity.off_ = offsetof(Animator, entity);
    fBody.off_ = offsetof(Entity, body);
    fArt.off_ = offsetof(Mesh, sprite);
    fRenderer.off_ = offsetof(Mesh, renderer);
    state.animator = &animator;
    o_create_sprite = o_create_deformation = &create;
    o_stage_sprite = &stage;
    o_commit_sprite = o_exit_sprite = &commit;

    d_create_sprite(&fn, method_info);
    d_commit_sprite(&animator, method_info);
    expect(spoken == 0, "Battle entrance cannot queue a form cue");
    open();
    mesh.sprite = &previous_art;
    finish_mesh = false;
    d_create_sprite(&fn, method_info);
    expect(spoken == 0 && pending == 1, "FFIV type 45 stages the cloak opening without early speech");
    // Native ChangeSprite displays the previous art before ExecuteChangeSprite.
    mesh.sprite = &previous_art;
    d_commit_sprite(&animator, method_info);
    d_commit_sprite(&animator, method_info);
    expect(spoken == 1 && last == L"BossVisual.CloakOpen", "A completed cloak opening is spoken once");

    fn.value2 = 202;
    incoming_art = &previous_art;
    finish_mesh = false;
    d_create_sprite(&fn, method_info);
    d_commit_sprite(&animator, method_info);
    expect(spoken == 2 && last == L"BossVisual.CloakClosed", "A completed cloak closure is spoken");
    fn.value3 = 0;
    d_create_sprite(&fn, method_info);
    d_commit_sprite(&animator, method_info);
    expect(spoken == 2, "A mode reset that keeps the closed cloak stays quiet");

    fn.value2 = 201;
    fn.value3 = 167;
    incoming_art = &next_art;
    stage_art = false;
    d_create_sprite(&fn, method_info);
    d_commit_sprite(&animator, method_info);
    expect(spoken == 2 && pending == 0, "A condition can make the game skip staging");
    stage_art = true;
    d_create_sprite(&fn, method_info);
    d_stage_sprite(&animator, &previous_art, &shadow, face, mouth, method_info);
    d_commit_sprite(&animator, method_info);
    expect(spoken == 2 && pending == 0, "An unrelated restage cancels the old request");

    master.id = 226;
    d_create_sprite(&fn, method_info);
    d_commit_sprite(&animator, method_info);
    expect(spoken == 2, "The scripted encounter keeps its native Rubicante dialogue");

    fixture::title = Id::FF5;
    master.id = 281;
    fn.value1 = 2;
    fn.value2 = 246;
    fn.value3 = 0;
    incoming_art = &previous_art;
    finish_mesh = false;
    fixture::renderer_visible = false;
    d_create_sprite(&fn, method_info);
    d_exit_sprite(&animator, method_info);
    expect(spoken == 2, "Hidden art stays quiet");
    fixture::renderer_visible = true;
    d_commit_sprite(&animator, method_info);
    expect(spoken == 3 && last == L"BossVisual.WingsClosed", "FFV commits a staged type-45 wing fold");

    fn.value1 = 281;
    fn.value2 = 101;
    fn.value3 = 3;
    incoming_art = &next_art;
    finish_mesh = false;
    d_create_deformation(&fn, method_info);
    d_exit_sprite(&animator, method_info);
    expect(spoken == 4 && last == L"BossVisual.WingsOpen", "FFV type 73 can reopen the wings in mode 3");

    fn.value1 = 2;
    fn.value2 = 246;
    fn.value3 = 0;
    incoming_art = &previous_art;
    d_create_sprite(&fn, method_info);
    close();
    d_commit_sprite(&animator, method_info);
    expect(spoken == 4 && pending == 0, "Battle teardown cancels pending form speech");
    expect(forwarded, "Native action arguments and original-before-speech ordering are preserved");

    fixture::title = Id::FF6;
    open();
    expect(!revealed_painting_art(300) && !revealed_painting_art(317), "A new encounter has no remembered reveal");
    painting_asset = 300;
    expect(revealed_painting_art(300) && !revealed_painting_art(317), "Only the currently revealed painting qualifies");
    close();
    expect(!revealed_painting_art(300), "Battle teardown retires the last observed painting");
}

void check_asura_faces(const json::Value& catalog)
{
    using namespace fixture;
    constexpr struct Face { int asset, mode, reset_mode; const wchar_t* key; } faces[] = {
        {213, 0, 1, L"BossVisual.AsuraAngry"},
        {214, 2, 0, L"BossVisual.AsuraGrinning"},
        {212, 1, 2, L"BossVisual.AsuraCalm"},
    };
    for (const auto& form : faces) check_key(catalog, form.key);

    title = Id::FF4;
    master.id = 193;
    int sprites[3]{};
    mesh.sprite = &sprites[2]; // Asura starts with the calm face.
    open();
    for (const int effect : {0, 167}) {
        for (size_t index = 0; index < std::size(faces); ++index) {
            const auto& form = faces[index];
            const int begin = spoken;
            fn.value1 = form.mode;
            fn.value2 = form.asset;
            fn.value3 = effect;
            incoming_art = &sprites[index];
            finish_mesh = false;
            d_create_sprite(&fn, method_info);
            expect(spoken == begin, "Asura's face is silent until the new sprite is committed");
            d_commit_sprite(&animator, method_info);
            expect(spoken == begin + 1 && last == form.key, "Asura announces the actual incoming face");

            fn.value1 = form.reset_mode;
            fn.value3 = 0;
            d_create_sprite(&fn, method_info);
            d_commit_sprite(&animator, method_info);
            expect(spoken == begin + 1, "Changing Asura's mode without changing her face is silent");
        }
    }
    close();
    mesh.sprite = &previous_art;
    incoming_art = &next_art;
    expect(forwarded, "Asura's face cues queue after native sprite completion");
}

void check_leviathan_forms(const json::Value& catalog)
{
    using namespace fixture;
    check_key(catalog, scripted_sprite(Id::FF4, 190, 0, 206, 168));
    check_key(catalog, scripted_sprite(Id::FF4, 190, 0, 208, 168));
    expect(!scripted_sprite(Id::FF4, 190, 0, 206, 167) &&
           !scripted_sprite(Id::FF4, 191, 0, 206, 168),
           "Only Leviathan's authored shake actions can cue these forms");

    title = Id::FF4;
    master.id = 190;
    mesh.sprite = incoming_art = &previous_art;
    fn.value1 = 0;
    fn.value2 = 208;
    fn.value3 = 168;
    open();
    const int begin = spoken;
    d_create_sprite(&fn, method_info);
    d_commit_sprite(&animator, method_info);
    expect(spoken == begin, "Reapplying Leviathan's current upright pose stays quiet");

    fn.value2 = 206;
    incoming_art = &next_art;
    finish_mesh = false;
    d_create_sprite(&fn, method_info);
    expect(spoken == begin, "The windup waits for the lowered head to become visible");
    d_commit_sprite(&animator, method_info);
    d_exit_sprite(&animator, method_info);
    expect(spoken == begin + 1 && last == L"BossVisual.LeviathanWindup", "The visible windup queues once");

    fn.value2 = 208;
    incoming_art = &previous_art;
    d_create_sprite(&fn, method_info);
    d_commit_sprite(&animator, method_info);
    expect(spoken == begin + 2 && last == L"BossVisual.LeviathanUpright", "The return names the upright pose");
    expect(forwarded, "Leviathan's form cues queue after native sprite completion");
    close();
    incoming_art = &next_art;
}

void check_bahamut_forms(const json::Value& catalog)
{
    using namespace fixture;
    check_key(catalog, scripted_sprite(Id::FF4, 191, 0, 162, 168));
    check_key(catalog, scripted_sprite(Id::FF4, 191, 0, 160, 168));
    expect(!scripted_sprite(Id::FF4, 153, 0, 162, 168),
           "Dark Bahamut does not use the Bahamut pose commands");
    title = Id::FF4;
    master.id = 191;
    fn.value1 = 0;
    fn.value3 = 168;
    mesh.sprite = &previous_art;
    incoming_art = &next_art;
    open();
    const int begin = spoken;
    fn.value2 = 162;
    d_create_sprite(&fn, method_info);
    expect(spoken == begin, "Bahamut's windup waits for the drawn sprite");
    d_commit_sprite(&animator, method_info);
    expect(spoken == begin + 1 && last == L"BossVisual.BahamutWindup", "Bahamut opens his wings");
    incoming_art = &previous_art;
    fn.value2 = 160;
    d_create_sprite(&fn, method_info);
    d_exit_sprite(&animator, method_info);
    expect(spoken == begin + 2 && last == L"BossVisual.BahamutRecovery", "Bahamut returns to his folded-wing pose");
    close();
    incoming_art = &next_art;
}

void check_bahamut_summon(const json::Value& catalog)
{
    using namespace fixture;
    check_key(catalog, L"BossVisual.BahamutSummon");
    check_key(catalog, L"BossVisual.BahamutSummonEnd");
    fSummonAction.off_ = offsetof(Function, act);
    fSummonAbilities.off_ = offsetof(Act, abilities);
    o_summon_effect = o_summon_fade_back = &complete_swap;
    Monster ability{75, 91};
    Targets abilities{1, &ability};
    act.abilities = &abilities;
    open();
    const int begin = spoken;
    finish_mesh = false;
    d_summon_effect(&fn, method_info);
    expect(spoken == begin + 1 && last == L"BossVisual.BahamutSummon", "Mega Flare's summon attack phase is described");
    finish_mesh = false;
    d_summon_fade_back(&fn, method_info);
    expect(spoken == begin + 2 && last == L"BossVisual.BahamutSummonEnd", "The return fade describes Bahamut's departure");
    ability.id = 149;
    d_summon_effect(&fn, method_info);
    expect(spoken == begin + 2, "Enemy Mega Flare cannot claim the summon cue");
    ability.id = 459;
    d_summon_effect(&fn, method_info);
    expect(spoken == begin + 3, "The second native summon ability plays the same visual");
    close();
    d_summon_fade_back(&fn, method_info);
    expect(spoken == begin + 3 && forwarded, "Native battle closure and original-first execution are preserved");
    act.abilities = nullptr;
}

void check_lord_swaps()
{
    using namespace fixture;
    fixture::title = Id::FF4;
    fOldUnits.off_ = offsetof(Function, before);
    fNewUnits.off_ = offsetof(Function, after);
    fSwapStatus.off_ = offsetof(Manager, status);
    fSwapStatusInfo.off_ = offsetof(Status, info);
    fSwapEnemies.off_ = offsetof(StatusInfo, enemies);
    o_start_end = &complete_swap;
    fn.before = &targets;
    fn.after = &lord_party;
    open();

    constexpr struct Swap { int party, outgoing, incoming; const wchar_t* cue; } swaps[] = {
        {541, 194, 195, L"BossVisual.LordWater"},
        {542, 195, 228, L"BossVisual.LordWind"},
        {540, 228, 227, L"BossVisual.LordFire"},
    };
    for (const auto& swap : swaps) {
        fn.value1 = swap.party;
        master.id = swap.outgoing;
        lord_master.id = swap.incoming;
        const int begin = spoken;
        outgoing_active = true;
        lord_drawn = false;
        finish_mesh = false;
        d_start_end(&fn, method_info);
        expect(finish_mesh && spoken == begin && lord_step && allowed_frames == 4,
               "Native swap completion can precede outgoing destruction and incoming draw");
        tick_lord();
        expect(spoken == begin && lord_step, "An undrawn incoming body cannot speak");
        outgoing_active = false;
        lord_drawn = true;
        tick_lord();
        tick_lord();
        expect(spoken == begin + 1 && last == swap.cue && !lord_step,
               "Each replacement speaks once after its exact body is drawn");
    }

    const int begin = spoken;
    d_start_end(&fn, method_info);
    lord_info.enemies = &targets;
    tick_lord();
    expect(spoken == begin && !lord_step, "A new roster cannot publish the retired form");
    lord_info.enemies = &lord_party;

    lord_drawn = false;
    d_start_end(&fn, method_info);
    for (int frames = 0; frames < allowed_frames; ++frames) tick_lord();
    expect(spoken == begin && !lord_step && !replacement_read_task, "A hidden replacement has a finite read budget");

    lord_drawn = true;
    d_start_end(&fn, method_info);
    visual_descriptions = false;
    tick_lord();
    d_start_end(&fn, method_info);
    expect(spoken == begin && !lord_step, "Turning descriptions off retires a queued and a new reveal");
    visual_descriptions = true;
    d_start_end(&fn, method_info);
    close();
    tick_lord();
    expect(spoken == begin && !lord_step, "Battle teardown cancels the deferred reveal");
    expect(forwarded, "Replacement speech stays queued after native swap completion");
}

void check_liquid_flame()
{
    using namespace fixture;
    title = Id::FF5;
    constexpr struct Form { int party, monster, asset; const wchar_t* cue; } forms[] = {
        {445, 290, 253, L"BossVisual.FlamePerson"},
        {654, 291, 254, L"BossVisual.FlameHand"},
        {655, 292, 255, L"BossVisual.FlameVortex"},
    };
    open();
    for (const auto& before : forms) for (const auto& after : forms) {
        master = {before.monster, before.asset};
        lord_master = {after.monster, after.asset};
        fn.value1 = after.party;
        fn.value2 = 1;
        fn.value3 = 0;
        const int begin = spoken;
        // The native flashing phase can still own the old body when StartEnd
        // begins. Even the next field observation can precede the camera draw.
        outgoing_active = true;
        lord_drawn = false;
        finish_mesh = false;
        d_start_end(&fn, method_info);
        expect(finish_mesh && spoken == begin, "Liquid Flame stays silent through the native finish callback");
        if (before.monster == after.monster) {
            expect(!lord_step, "Reapplying the same Liquid Flame form cannot queue a cue");
            continue;
        }
        expect(lord_step && allowed_frames == 4, "Every real Liquid Flame swap arms the bounded ready-body check");
        tick_lord();
        expect(spoken == begin && lord_step, "An undrawn Liquid Flame form cannot speak");
        outgoing_active = false;
        lord_drawn = true;
        tick_lord();
        tick_lord();
        expect(spoken == begin + 1 && last == after.cue && !lord_step,
               "Every ordered change speaks exactly one description of the revealed form");
    }

    const int begin = spoken;
    master = {290, 253};
    lord_master = {291, 254};
    fn.value1 = 654;
    d_start_end(&fn, method_info);
    lord_info.enemies = &targets;
    tick_lord();
    expect(spoken == begin && !lord_step, "A different live unit cannot publish the Liquid Flame cue");
    lord_info.enemies = &lord_party;
    visual_descriptions = false;
    d_start_end(&fn, method_info);
    expect(spoken == begin && !lord_step, "Visual descriptions off prevents Liquid Flame speech");
    visual_descriptions = true;
    d_start_end(&fn, method_info);
    close();
    tick_lord();
    expect(spoken == begin && !lord_step && forwarded, "Battle teardown cancels Liquid Flame speech");
}

void check_ff5_audit_forms(const json::Value& catalog)
{
    using namespace fixture;
    title = Id::FF5;
    open();
    constexpr struct Change { int before, before_art, monster, art, mode, effect; const wchar_t* cue; } changes[] = {
        {286, 298, 285, 250, 0, 101, L"BossVisual.SirenRestored"},
        {362, 65, 361, 227, 1, 103, L"BossVisual.IronClawForm"},
    };
    for (const auto& change : changes) {
        check_key(catalog, change.cue);
        for (int owner : {change.before, change.monster}) {
            master = {owner, change.before_art};
            open_wings = {change.monster, change.art};
            fn.value1 = change.monster;
            fn.value2 = change.effect;
            fn.value3 = change.mode;
            incoming_art = &next_art;
            mesh.sprite = &previous_art;
            const int begin = spoken;
            finish_mesh = false;
            fixture::renderer_visible = false;
            d_create_deformation(&fn, method_info);
            d_exit_sprite(&animator, method_info);
            expect(spoken == begin, "An audited FFV form cannot speak before the body is drawn");
            fixture::renderer_visible = true;
            d_commit_sprite(&animator, method_info);
            d_exit_sprite(&animator, method_info);
            expect(spoken == begin + 1 && last == change.cue,
                   "An audited FFV form speaks once with either native master update order");
        }
    }
    expect(!deformation(Id::FF5,285,286,298,1,101), "Siren's undead change keeps its native form message");
    expect(!deformation(Id::FF5,362,361,227,1,101)&&!deformation(Id::FF5,444,361,227,1,103),
           "Only the exact Iron Claw transformation qualifies");

    check_key(catalog, L"BossVisual.JuraAevisForm");
    master = {377, 131};
    lord_master = {355, 263};
    fn.value1 = 519;
    fn.value2 = fn.value3 = 0;
    const int begin = spoken;
    lord_drawn = false;
    finish_mesh = false;
    d_start_end(&fn, method_info);
    tick_lord();
    expect(finish_mesh && spoken == begin && lord_step, "Alte Roite's replacement waits for the dragon to draw");
    lord_drawn = true;
    tick_lord();
    tick_lord();
    expect(spoken == begin + 1 && last == L"BossVisual.JuraAevisForm" && !lord_step && forwarded,
           "Alte Roite's visible Jura Aevis form queues one description after native completion");
    close();
}

void check_gilgamesh_reveal(const json::Value& catalog)
{
    using namespace fixture;
    title = Id::FF5;
    expect(install() == 1 && o_gilgamesh_change, "the FFV battle registers the dedicated Gilgamesh producer");
    check_key(catalog, L"BossVisual.GilgameshArms");
    fEnemySlot.off_ = offsetof(Unit, slot);
    const auto previous_targets = targets;
    master = {373, 266};
    lord_master = {334, 267};
    lord_unit.slot = 5;
    targets = {2, &unit, &lord_unit};
    open();
    const int begin = spoken;
    lord_drawn = true;
    gilgamesh_result = 1;
    expect(d_gilgamesh_change(&fn, method_info) == 1 && spoken == begin && !lord_step,
           "native loading clocks preserve the return code and schedule no reads");
    gilgamesh_result = 0;
    lord_master.asset = 266;
    d_gilgamesh_change(&fn, method_info);
    expect(spoken == begin && !lord_step, "the starting art cannot satisfy the transformation");
    lord_master.asset = 267;
    lord_drawn = false;
    expect(d_gilgamesh_change(&fn, method_info) == 0 && lord_step, "the completed request observes the first drawn frame");
    tick_lord();
    expect(spoken == begin && lord_step, "the new body must actually be visible");
    lord_drawn = true;
    tick_lord();
    d_gilgamesh_change(&fn, method_info);
    expect(spoken == begin + 1 && last == L"BossVisual.GilgameshArms" && forwarded,
           "the drawn many-armed body speaks once, even while the old body is still listed");
    close();
    open();
    lord_drawn = false;
    d_gilgamesh_change(&fn, method_info);
    expect(bool(lord_step), "the new battle can stage its own reveal");
    close();
    lord_drawn = true;
    tick_lord();
    expect(spoken == begin + 1 && !lord_step, "battle exit cancels the pending reveal");
    targets = previous_targets;
}

void check_archeoaevis_shifts(const json::Value& catalog)
{
    using namespace fixture;
    title = Id::FF5;
    check_key(catalog, L"BossVisual.ArcheoaevisShift");
    open();
    for (int party = 602; party <= 604; ++party) {
        master = {party - 301, 262};
        lord_master = {party - 300, 262};
        fn.value1 = party;
        fn.value2 = fn.value3 = 0;
        const int begin = spoken;
        lord_drawn = false;
        finish_mesh = false;
        d_start_end(&fn, method_info);
        tick_lord();
        expect(finish_mesh && spoken == begin && lord_step,
               "Archeoaevis waits for the incoming same-art body to draw");
        lord_drawn = true;
        tick_lord();
        tick_lord();
        expect(spoken == begin + 1 && last == L"BossVisual.ArcheoaevisShift" && !lord_step && forwarded,
               "Each committed Archeoaevis phase shift queues one announcement");
    }
    close();
}

void check_ff5_returning_enemies(const json::Value& catalog)
{
    using namespace fixture;
    title = Id::FF5;
    check_key(catalog, L"BossVisual.GargoylesRise");
    check_key(catalog, L"BossVisual.DragonFlower");
    check_key(catalog, L"BossVisual.FleetEnkidu");
    Targets pair{2, &unit, &lord_unit};
    lord_info.enemies = &pair;
    fn.after = &pair;
    master = lord_master = {345, 244};
    open();
    const int begin = spoken;
    fn.value1 = 601;
    fixture::renderer_visible = true;
    lord_drawn = false;
    d_start_end(&fn, method_info);
    tick_lord();
    expect(spoken == begin && lord_step, "The restored Gargoyle pair waits for both bodies");
    lord_drawn = true;
    tick_lord();
    tick_lord();
    expect(spoken == begin + 1 && last == L"BossVisual.GargoylesRise",
           "The two rendered Gargoyles produce one revival description");

    fSummonedMonster.off_ = offsetof(FlowerSummon, monster);
    fSummonedSlot.off_ = offsetof(FlowerSummon, slot);
    fEnemySlot.off_ = offsetof(Unit, slot);
    o_flower_played_end = &finish_flower;
    master = {319, 270};
    lord_master = {320, 271};
    lord_unit.slot = 2;
    FlowerSummon flower{&lord_master, 2};
    flower_finished = false;
    expect(!d_flower_played_end(&flower, method_info) && spoken == begin + 1,
           "A native Flower animation in progress cannot speak");
    flower_finished = true;
    flower.slot = 0;
    expect(d_flower_played_end(&flower, method_info) && spoken == begin + 1,
           "A completed native no-slot result is not a visible summon");
    flower.slot = 3;
    d_flower_played_end(&flower, method_info);
    expect(spoken == begin + 1, "Only the exact Flower slot can speak");
    flower.slot = 2;
    lord_drawn = false;
    d_flower_played_end(&flower, method_info);
    expect(spoken == begin + 1, "An undrawn Flower cannot speak");
    lord_drawn = true;
    d_flower_played_end(&flower, method_info);
    d_flower_played_end(&flower, method_info);
    expect(spoken == begin + 2 && last == L"BossVisual.DragonFlower" && forwarded,
           "The Flower speaks once after visible native completion and preserves its result");

    master = {325, 266};
    lord_master = {326, 265};
    flower_finished = false;
    lord_drawn = false;
    d_flower_played_end(&flower, method_info);
    lord_drawn = true;
    flower.slot = 3;
    d_flower_played_end(&flower, method_info);
    expect(spoken == begin + 2, "The fleet summon waits for the drawn Enkidu in the selected slot");
    flower.slot = 2;
    expect(!d_flower_played_end(&flower, method_info) && spoken == begin + 3 &&
           last == L"BossVisual.FleetEnkidu", "Enkidu speaks on first drawn entrance before native completion");
    flower_finished = true;
    d_flower_played_end(&flower, method_info);
    expect(spoken == begin + 3 && forwarded, "The finished summon does not repeat the entrance");
    close();
    lord_info.enemies = &lord_party;
    fn.after = &lord_party;
}

void check_neo_reveal()
{
    using namespace fixture;
    title = Id::FF5;
    const auto saved_enemies = lord_info.enemies;
    lord_info.enemies = &targets;
    o_neo_move = &move_neo;
    const int begin = spoken;
    close();
    master.id = 388;
    expect(d_neo_move(&fn, method_info) == 3 && spoken == begin, "The native result passes through while loading");
    expect(!visible_neo_exdeath_sprite(), "the shared body is unavailable during battle entry");
    open();
    master.id = 389;
    d_neo_move(&fn, method_info);
    expect(spoken == begin, "An invisible Neo Exdeath part cannot represent the visible boss");
    expect(!visible_neo_exdeath_sprite(), "a transparent region cannot supply the shared body");
    master.id = 388;
    fixture::renderer_visible = false;
    d_neo_move(&fn, method_info);
    expect(spoken == begin, "The actual boss must be drawn");
    expect(!visible_neo_exdeath_sprite(), "the selected region requires a currently drawn composite");
    fixture::renderer_visible = true;
    expect(visible_neo_exdeath_sprite() == mesh.sprite, "the shared body is available before automatic narration");
    visual_descriptions = false;
    d_neo_move(&fn, method_info);
    expect(spoken == begin, "The appearance switch silences the reveal");
    visual_descriptions = true;
    d_neo_move(&fn, method_info);
    d_neo_move(&fn, method_info);
    expect(spoken == begin + 1 && last == L"BossVisual.NeoExdeath" && forwarded,
           "The visible new form queues once after the original movement");
    close();
    lord_info.enemies = saved_enemies;
}

void check_atomos_pull(const json::Value& catalog)
{
    using namespace fixture;
    check_key(catalog, L"BossVisual.AtomosPull");
    check_key(catalog, L"BossVisual.AtomosPullPercent");
    title = Id::FF5;
    fAtomosAct.off_ = offsetof(PullProvider, action);
    fAppliedMotion.off_ = offsetof(Entity, applied);
    fPullWithdrawn.off_ = offsetof(Unit, withdrawn);
    o_atomos_move = &request_pull;
    o_update_entity = &draw_pull;
    PullProvider pull{&act};
    const int begin = spoken;
    open();
    entity.requested = entity.applied = {};
    d_atomos_move(&pull, 0.f, method_info);
    d_battle_entity_update(&entity, method_info);
    expect(spoken == begin, "A zero-progress command does not describe motion");
    fixture::renderer_visible = false;
    d_atomos_move(&pull, .1f, method_info);
    d_battle_entity_update(&entity, method_info);
    expect(spoken == begin, "An applied but hidden movement is silent");
    fixture::renderer_visible = true;
    d_atomos_move(&pull, .2f, method_info);
    apply_pull = false;
    d_battle_entity_update(&entity, method_info);
    expect(spoken == begin, "A staged offset with no native sprite commit is silent");
    apply_pull = true;
    d_battle_entity_update(&entity, method_info);
    expect(spoken == begin + 1 && last == L"BossVisual.AtomosPull", "First visible movement speaks after the original");
    d_atomos_move(&pull, .3f, method_info);
    d_battle_entity_update(&entity, method_info);
    expect(spoken == begin + 1, "Further frames in the same pull are quiet");
    Act next = act;
    pull.action = &next;
    d_atomos_move(&pull, .4f, method_info);
    d_battle_entity_update(&entity, method_info);
    expect(spoken == begin + 2 && forwarded, "A separate native pull can speak again");
    pull.action = &act;
    d_atomos_move(&pull, .5f, method_info);
    close();
    d_battle_entity_update(&entity, method_info);
    expect(spoken == begin + 2, "Teardown drops a staged pull");

    visual_descriptions = false;
    mesh.x = 100.f;
    open();
    expect(!atomos_pull_percent(&unit), "ordinary battle status has no Atomos progress");
    d_atomos_move(&pull, 0.f, method_info);
    expect(atomos_pull_percent(&unit) == 0 && !atomos_pull_percent(&lord_unit),
           "only the selected character gains progress, independently of scene narration");
    d_atomos_move(&pull, .8f, method_info);
    expect(atomos_pull_percent(&unit) == 0, "the action clock and requested motion do not advance the percentage");
    mesh.x = 0.f;
    expect(atomos_pull_percent(&unit) == 50, "the committed native body position gives the halfway readout");
    mesh.x = -100.f;
    expect(atomos_pull_percent(&unit) == 99, "the native comparison is strict at the Wormhole boundary");
    mesh.x = -100.1f;
    expect(atomos_pull_percent(&unit) == 100, "crossing the native Wormhole boundary reads one hundred percent");
    unit.withdrawn = true;
    expect(!atomos_pull_percent(&unit), "Wormhole removes the withdrawn member's progress");
    unit.withdrawn = false;
    unit.hp = 1;
    expect(!atomos_pull_percent(&unit), "revival removes drag progress");
    unit.hp = 0;
    fixture::renderer_visible = false;
    expect(!atomos_pull_percent(&unit), "a hidden body cannot supply visible progress");
    fixture::renderer_visible = true;
    close();
    expect(!atomos_pull_percent(&unit), "battle teardown cancels Atomos status");
    visual_descriptions = true;
}
}

#include "boss_necrophobe_cases.inl"
#include "boss_ff5_finale_cases.inl"
#include "boss_ff5_ending_report_cases.inl"

int main()
{
    fixture::visual_descriptions = false;
    ffpr::battle::boss_visuals::speak(L"BossVisual.CloakOpen");
    expect(fixture::spoken == 0, "descriptions Off suppresses an automatic boss appearance cue");
    fixture::visual_descriptions = true;
    const auto iv=catalog(4), v=catalog(5), vi=catalog(6);
    {
        using namespace fixture;
        title = game::Id::FF6;
        fAftermathField.off_ = 0;
        int native_starts = 0;
        int before = spoken;
        Monster effect{2018, 0};
        o_aftermath_effect_start = +[](void* arg, const void*) {
            ++static_cast<Monster*>(arg)->asset;
        };
        close();
        d_aftermath_effect_start(&effect, nullptr);
        expect(spoken == before, "Thamasa effect start ignores battle loading and teardown");
        finish_mesh = true; // StartPlay is reached with its existing sprite and loaded effect.
        open();
        for (int asset : {2010, 2011, 2012, 2013, 2014, 2015, 2016, 2017, 2018, 2019, 2903, 2916}) {
            check_key(vi, aftermath_effect_cue(asset));
            effect.id = asset;
            d_aftermath_effect_start(&effect, nullptr);
            ++native_starts;
            expect(spoken == before + native_starts && last == aftermath_effect_cue(asset),
                   "the ready battle effect speaks on its native start call");
        }
        before = spoken;
        aftermath_script = L"sc_b_unrelated";
        d_aftermath_effect_start(&effect, nullptr);
        expect(spoken == before && effect.asset == native_starts + 2,
               "the shared animation asset stays quiet outside the exact battle script");
        aftermath_script = L"sc_b_0555_1";
        check_key(vi, L"Thamasa aftermath battle backdrop cue");
        o_aftermath_backdrop = +[](void*, const void*) { return 0; };
        expect(d_aftermath_backdrop(nullptr, nullptr) == 0 && spoken == before + 1,
               "the same native clock describes the backdrop change");
        close();
        spoken = 0;
        finish_mesh = false;
        title = game::Id::FF4;
    }
    for (const auto& cue : {
         scripted_sprite(Id::FF4,178,1,191,167),scripted_sprite(Id::FF4,178,2,190,167),
         scripted_sprite(Id::FF4,165,1,176,167),scripted_sprite(Id::FF4,163,4,168,167),
         scripted_sprite(Id::FF4,171,3,182,167),scripted_sprite(Id::FF4,188,0,201,167),
         scripted_sprite(Id::FF4,188,0,202,167),scripted_sprite(Id::FF4,189,0,204,0),
         scripted_sprite(Id::FF4,189,0,203,0),
         replacement(Id::FF4,540,228,227),replacement(Id::FF4,541,194,195),
         replacement(Id::FF4,542,195,228)}) check_key(iv,cue);
    for (const auto& cue : {
         deformation(Id::FF5,281,282,246,1,101),deformation(Id::FF5,282,281,245,0,101),
         scripted_sprite(Id::FF5,281,2,246,0),
         replacement(Id::FF5,445,291,290),replacement(Id::FF5,654,290,291),
         replacement(Id::FF5,655,291,292),L"BossVisual.SandwormMoved",L"BossVisual.NeoExdeath"}) check_key(v,cue);
    for (const auto& cue : {
         no_select_pose(271,0,4,true),no_select_pose(271,0,7,false),
         no_select_pose(272,0,12,true),no_select_pose(272,0,11,false),
         no_select_pose(278,0,7,false),no_select_pose(279,0,7,false),
         no_select_pose(311,0,18,true),no_select_pose(311,0,19,false),
         painting(317,300),painting(300,317),L"Enemy appearance mn_ff6_127_c00",
         L"Enemy appearance mn_ff6_144_c00"}) check_key(vi,cue);

    expect(!scripted_sprite(Id::FF4,162,1,166,167)&&!scripted_sprite(Id::FF4,162,2,165,167),
           "Mist Dragon uses native text in both directions");
    expect(!scripted_sprite(Id::FF4,171,0,182,167)&&!scripted_sprite(Id::FF4,171,2,184,167),
           "Cagnazzo retains the native lightning and buildup messages");
    expect(!scripted_sprite(Id::FF4,163,14,173,167)&&!scripted_sprite(Id::FF4,226,0,201,167),
           "The scripted Octomammoth and Rubicante text takes priority");
    expect(!replacement(Id::FF5,602,301,303)&&!replacement(Id::FF5,605,304,305)&&
           !replacement(Id::FF4,602,301,302)&&!replacement(Id::FF5,654,291,291),
           "Other same-art replacements and the native revival cannot queue the phase cue");
    expect(!scripted_sprite(Id::FF6,178,1,191,167)&&!shell(269,true),
           "The shell itself and the wrong title cannot produce a form cue");
    expect(!scripted_sprite(Id::FF4,163,5,168,0)&&!scripted_sprite(Id::FF4,193,1,213,0)&&
           !deformation(Id::FF5,281,282,246,2,0),
           "Mode updates carrying the existing image do not qualify");
    expect(no_select_pose(271,0,12,true)&&no_select_pose(271,0,4,true)&&
           no_select_pose(272,0,11,false)&&no_select_pose(272,0,7,false),
           "Shell cues accept both verified hide and emergence animations");
    expect(!no_select_pose(271,12,12,true)&&!no_select_pose(272,12,6,false)&&
           !no_select_pose(311,0,7,false)&&!no_select_pose(280,0,7,false),
           "Repeated and unrelated standing states are silent");
    expect(!painting(0,317)&&!painting(317,317)&&painting(317,300)&&painting(300,317),
           "Opening dialogue and recurring painting forms are distinguished");
    const SpriteChange wind{1,2,scripted_sprite(Id::FF4,178,1,191,167)};
    expect(wind.presented(2,true)&&!wind.presented(1,true)&&!wind.presented(2,false),
           "The expected sprite must actually become visible");
    expect(!SpriteChange{2,2,wind.key}.presented(2,true)&&!SpriteChange{}.presented(2,true),
           "A repeated sprite or missing request cannot produce another cue");
    check_detours();
    check_asura_faces(iv);
    check_leviathan_forms(iv);
    check_bahamut_forms(iv);
    check_bahamut_summon(iv);
    check_lord_swaps();
    check_liquid_flame();
    check_ff5_audit_forms(v);
    check_gilgamesh_reveal(v);
    check_necrophobe(v);
    check_finale_reactions(v, vi);
    check_ending_reports(v);
    check_archeoaevis_shifts(v);
    check_ff5_returning_enemies(v);
    check_neo_reveal();
    check_atomos_pull(v);
    using namespace fixture;
    title = Id::FF6;
    {
        entity.asset = 0;
        int result = 1;
        o_statue_middle = o_statue_upper = +[](void* core, const void*) { return *static_cast<int*>(core); };
        const int before = spoken;
        close();
        result = 0;
        expect(d_statue_middle(&result, method_info) == 0 && spoken == before,
               "a closed battle cannot read a tier even if the native call returns zero");
        open();
        result = 1;
        expect(d_statue_middle(&result, method_info) == 1 && spoken == before,
               "native scroll clocks before the final position stay quiet");
        result = 0;
        expect(d_statue_middle(&result, method_info) == 0 && spoken == before + 1 &&
               last == L"BossVisual.StatueMiddleTier", "the first completed scroll describes the middle tier");
        d_statue_middle(&result, method_info);
        expect(spoken == before + 1, "the same completed scroll cannot repeat the description");
        d_statue_upper(&result, method_info);
        expect(spoken == before + 2 && last == L"BossVisual.StatueUpperTier",
               "the next scroll independently describes the upper tier");
        close();
        open();
        visual_descriptions = false;
        d_statue_middle(&result, method_info);
        expect(spoken == before + 2, "finished tier scrolls honor Visual Descriptions Off");
        visual_descriptions = true;
        close();
        open();
        d_statue_middle(&result, method_info);
        expect(spoken == before + 3, "a separate finale can describe the same tier again");
        close();
        check_key(vi, L"BossVisual.StatueMiddleTier");
        check_key(vi, L"BossVisual.StatueUpperTier");
    }
    fConditionBody.off_ = offsetof(NoSelect, body);
    fInitialAsset.off_ = offsetof(Entity, asset);
    fStanding.off_ = offsetof(State, standing);
    o_hide = o_show = shell_animation;
    open();
    for (const int asset : {271, 272}) {
        const wchar_t* in = shell(asset, true);
        const wchar_t* out = shell(asset, false);
        entity.asset = asset;
        entity.state = &state;
        state.standing = 0;
        renderer_visible = true;
        const int before = spoken;
        NoSelect condition{&entity, 12};
        d_hide(&condition, method_info);
        expect(spoken == before + 1 && last == in, "a drawn shell head withdrawing speaks at the native pose change");
        condition.next = 11;
        d_show(&condition, method_info);
        expect(spoken == before + 2 && last == out, "emergence speaks on commit even before the head is drawn");
        d_show(&condition, method_info);
        expect(spoken == before + 2 && forwarded, "the same standing pose does not repeat and native forwards correctly");
    }
    close();
    {
        const int before = spoken;
        entity.asset = 275;
        renderer_visible = true;
        open();
        expect(spoken == before, "the second palette stays distinct from the cave machine's reveal");
        close();
        entity.asset = 274;
        renderer_visible = false;
        open();
        expect(spoken == before, "an undrawn machine remains silent");
        close();
        renderer_visible = true;
        visual_descriptions = false;
        open();
        expect(spoken == before, "Visual Descriptions can be turned off for the machine reveal");
        close();
        visual_descriptions = true;
        open();
        expect(spoken == before + 1 && last == L"Enemy appearance mn_ff6_106_c00",
               "the visible machine uses its descriptive asset text at ready battle entry");
        open();
        expect(spoken == before + 1, "the same opening never repeats the machine description");
        close();
        open();
        expect(spoken == before + 2, "a separate encounter announces the machine again");
        close();
    }
    std::printf("Boss visual form, native text and locale checks: %d failures\n",failures);
    return failures?1:0;
}
