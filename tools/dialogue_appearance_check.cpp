// check-sources: json.cpp text.cpp
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <string_view>
#include <vector>
#include "../src/core/field/dialogue_appearance.cpp"
#include "../src/core/field/scene_effect_cues.cpp"

namespace {
struct Node {
    std::array<void*, 56> fields{};
    const char* type = "";
    std::wstring value;
    bool visible = true;
    unity::Vec3 position{};
    unity::Vec2 direction{};
    float alpha = 1;
    int fade_status = 0;
};

std::map<std::string_view, size_t> offsets;
Node* manager = nullptr;
Node* player_map = nullptr;
Node* message_client = nullptr;
Node* battle_interpreter = nullptr;
Node* leader_manager = nullptr;
Node* leader_user_data = nullptr;
std::vector<Node*> leader_members;
bool owner_thread = true;
bool dialogue_open = true;
bool visual_descriptions = true;
bool in_battle = false;
bool battle_ready = false;
bool transition = false;
bool fading = false;
int current_map = 3;
int actor_reads = 0;
int south_figaro_clues = 0;
std::map<int, int> resident_slots;
std::vector<void*> staged_slots;
game::Id current_game = game::Id::FF1;
std::wstring spoken;
bool speech_interrupted = false;
json::Value fixture_appearances;
uint64_t event_generation = 0;
int instruction = 0, particle_count = 0, render_budget = 0, original_plays = 0;
bool first_clock = true;
bool advance_tile = true;
bool accept_sprite_change = false;
int tile_frame = 0;
std::wstring_view checked_effect;
double fixture_time = 0;
frame::Step observation;
frame::Task reveal;
double reveal_delay = 0;

void put(Node& object, const char* field, void* value)
{
    auto index = offsets.emplace(field, offsets.size()).first->second;
    if (index >= object.fields.size()) std::abort();
    object.fields[index] = value;
}

void* client(const void*) { return message_client; }
void* sprite(void* object, const void*) { return static_cast<Node*>(object)->fields.back(); }
int native_animation(void*, const void*) { ++original_plays; return 3; }
int native_region_animation(void*, const void*)
{
    if (advance_tile) ++tile_frame;
    ++original_plays;
    return 3;
}
void require(bool result, const char* detail)
{
    if (!result) {
        std::fprintf(stderr, "FAIL %s (%.*ls)\n", detail, static_cast<int>(checked_effect.size()),
                     checked_effect.empty() ? L"" : checked_effect.data());
        std::exit(1);
    }
}
} // namespace

namespace settings {
bool get_bool(const char* key, bool fallback)
{
    return std::string_view(key) == ui::prefs::kVisualDescriptions ? visual_descriptions : fallback;
}
}

namespace ref {
Class::Class(const char* space, const char* type, uint8_t mask, const char* image)
    : ns(space), name(type), games(mask), assembly(image) {}
Field::Field(Class& owner, const char* field, const char* alternative)
    : cls(owner), name(field), alt(alternative) {}
Method::Method(Class& owner, const char* method, int arity) : cls(owner), name(method), argc(arity) {}
il2cpp::Class* Class::get() { return reinterpret_cast<il2cpp::Class*>(this); }
bool Class::is(void* p)
{
    if (!p) return false;
    const std::string_view type = static_cast<Node*>(p)->type;
    const std::string_view expected = name;
    return type == expected || (type == "EventActionScript" && expected == "EventAction") ||
           (type == "FieldNonPlayer" && expected == "FieldSpriteEntity");
}
int32_t Field::get()
{
    if (std::string_view(name) == "directionVector") return offsetof(Node, direction);
    if (std::string_view(name) == "fadeAlpha") return offsetof(Node, alpha);
    if (std::string_view(name) == "currentFadeStatus") return offsetof(Node, fade_status);
    const auto it = offsets.find(name);
    return it != offsets.end() ? static_cast<int32_t>(it->second * sizeof(void*)) : -1;
}
il2cpp::Method* Method::get()
{
    const std::string_view method = name;
    return method == "GetResidentPartyEntityId" || method == "GetPartyPuppetEntity"
        ? reinterpret_cast<il2cpp::Method*>(this) : nullptr;
}
void* Method::ptr()
{
    const std::string_view method = name;
    if (std::string_view(cls.name) == "SaveMapManager" && method == "get_Instance")
        return reinterpret_cast<void*>(+[](const void*) { return leader_manager; });
    if (std::string_view(cls.name) == "UserDataManager" && method == "Instance")
        return reinterpret_cast<void*>(+[](const void*) { return leader_user_data; });
    if (method == "GetMemberData") return reinterpret_cast<void*>(+[](void*, int index, const void*) -> Node* {
        return index >= 0 && static_cast<size_t>(index) < leader_members.size() ? leader_members[index] : nullptr;
    });
    if (std::string_view(cls.name) == "OwnedCharacterData" && method == "get_Name")
        return reinterpret_cast<void*>(+[](void* member, const void*) { return member; });
    if (method == "Instance") return reinterpret_cast<void*>(&client);
    if (method == "get_pc") return reinterpret_cast<void*>(+[](void*, const void*) { return instruction; });
    if (method == "IsFirstClock") return reinterpret_cast<void*>(+[](void*, const void*) { return first_clock; });
    if (method == "get_particleCount") return reinterpret_cast<void*>(+[](void*, const void*) { return particle_count; });
    if (method == "GetElapsedFrame") return reinterpret_cast<void*>(+[](void*, const void*) { return tile_frame; });
    if (method == "GetPartyPuppetEntity") return reinterpret_cast<void*>(+[](void*, int slot, const void*) {
        return staged_slots.at(static_cast<size_t>(slot));
    });
    return reinterpret_cast<void*>(&sprite);
}
void* instance(Class& cls) { return std::string_view(cls.name) == "Integrator" ? battle_interpreter : manager; }
void call_failed_note(const char*) { std::abort(); }
std::wstring str(void* object) { return object ? static_cast<Node*>(object)->value : std::wstring{}; }
std::wstring rd_str_bounded(void* object, Field& field, size_t size)
{
    const auto* text = rd<Node*>(object, field);
    return text && text->value.size() <= size ? text->value : L"";
}
} // namespace ref
namespace il2cpp {
Class* find_nested_prefix(Class*, const char*) { return nullptr; }
int32_t field_offset(Class*, const char*) { return -1; }
Method* find_method(Class*, const char*, int) { return nullptr; }
void* method_pointer(Method*) { return nullptr; }
void* invoke_raw(Method* method, void*, void** args, int argc)
{
    require(method && argc == 1, "one exact boxed party identity lookup");
    const auto slot = resident_slots.find(*static_cast<int*>(args[0]));
    if (slot == resident_slots.end()) return nullptr;
    static struct { std::array<std::byte, kObjectHeaderSize> header; int slot; } boxed;
    boxed.slot = slot->second;
    return &boxed;
}
}

namespace field::r {
ref::Class kFieldMap{"", "FieldMap"}, kFieldController{"Last.Map", "FieldController"};
ref::Class kFieldNonPlayer{"Last.Entity.Field", "FieldNonPlayer"}, kPropertyTalk{"", "PropertyTalk"};
ref::Field fEntityList{kFieldController, "entityList"}, fFieldController{kFieldMap, "fieldController"};
ref::Field fEventScriptId{kPropertyTalk, "scriptId"}, fTalkMessageKey{kPropertyTalk, "messageKey"};
ref::Field fPropEntityId{kPropertyTalk, "entityId"};
}
namespace field {
ref::Field fixture_property{r::kFieldNonPlayer, "Property"};
void* entity_property(void* actor) { return ref::rd<void*>(actor, fixture_property); }
bool live_entity(void* actor) { return unity::alive(actor); }
int current_map_id() { return current_map; }
int current_vehicle_id() { return 0; }
void* map_handle() { return player_map; }
void* player() { return nullptr; }
}
namespace field::cache { void* get(ref::Class&) { return player_map; } }
namespace field::map_state { std::optional<int> local_value(int, int) { return 0; } }
namespace events { void on(Kind, std::function<void()>) {} }
namespace unity {
bool alive(void* p) { return p != nullptr; }
bool active_in_hierarchy(void* p) { return p && static_cast<Node*>(p)->visible; }
void* transform(void* p) { return p; }
Vec3 position(void* p) { return static_cast<Node*>(p)->position; }
std::wstring name(void* p) { return p ? static_cast<Node*>(p)->value : L""; }
int list_count(void* p) { return p ? static_cast<int>(static_cast<std::vector<void*>*>(p)->size()) : 0; }
void* list_at(void* p, int n) { ++actor_reads; return (*static_cast<std::vector<void*>*>(p))[n]; }
void* dict_reference(void* p, int32_t key)
{
    if (!p) return nullptr;
    const auto& rows = *static_cast<const std::map<int, void*>*>(p);
    const auto entry = rows.find(key);
    return entry == rows.end() ? nullptr : entry->second;
}
int array_length(void* p) { return list_count(p); }
void* array_at(void* p, int n) { return (*static_cast<std::vector<void*>*>(p))[n]; }
void* get_component(void* p, ref::Class&) { return p; }
}
namespace displayed {
bool visible(void* p) { return p && static_cast<Node*>(p)->visible; }
bool renderer_visible(void* p) { return visible(p); }
}
namespace field {
std::wstring get_message(const std::wstring& key, bool substitute)
{
    return substitute && key == ffpr::dialogue::kOperaLyricHeadingId ? L"Localized lyric heading." : key;
}
}
namespace frame {
bool on_main_thread() { return owner_thread; }
double now() { return fixture_time; }
void after_seconds(double delay, Task task, const char*)
{
    require(!reveal && !observation, "the authored fade queues one task without frame reads");
    reveal_delay = delay;
    reveal = std::move(task);
}
int every_frame(Step step, const char*, int frames)
{
    require(!observation, "only one pending observation per fixture episode");
    observation = std::move(step);
    render_budget = frames;
    return 1;
}
}
namespace core { Install::Install(const char* n,int(*f)(),int o,uint8_t g):name(n),fn(f),order(o),games(g){} }
namespace hooks {
bool attach_raw(ref::Method&, void*, void**) { return false; }
bool attach_addr(void*, const char*, void*, void**) { return false; }
void note_fault(const char*) { std::abort(); }
}
namespace queries { bool is(const char*) { return transition; } }
namespace actions {
bool run(const char* action) {
    if (std::string_view(action) != "FF6.SouthFigaroCiderClue") std::abort();
    ++south_figaro_clues;
    return true;
}
}
namespace ffpr::fieldnav::map_transition {
bool is_state_changing() {return transition;}
bool is_screen_fading() {return fading;}
}
namespace game { Id current() { return current_game; } }
namespace data { const json::Value& game_json(const char*) { return fixture_appearances; } }
namespace modtext {
bool has(std::wstring_view key)
{
    return fixture_appearances.get(std::wstring(key)) ||
           key == L"Field appearance mo_ff1_n101_c00" || key == L"Field appearance mo_ff1_n038_c00" ||
           key == L"Field appearance mo_ff1_n010_c00" || key == L"Field appearance mo_ff1_n012_c00" ||
           key == L"Field appearance mo_ff1_n017_c00" || key == L"Field appearance mo_ff1_n034_c00" ||
           key == L"Field appearance mo_ff1_n035_c00" ||
           key == L"Field appearance mo_ff2_n005_c00" || key == L"Field appearance mo_ff2_n022_c00" ||
           key == L"Field appearance mo_ff2_p004_c00" || key == L"Field appearance mo_ff4_n003_c02" ||
           key == L"Field appearance mo_ff4_n006_c02" || key == L"Field appearance mo_ff3_n008_c00" ||
           key == L"Field appearance mo_ff5_n012_c00" || key == L"Field appearance mo_ff6_n035_c00" ||
           key == L"Field appearance mo_ff6_p005";
}
std::wstring T(std::wstring_view key) { return std::wstring(key); }
}
namespace ffpr { void say(std::wstring_view text, bool interrupt) { spoken = text; speech_interrupted = interrupt; } }
namespace ffpr::system {
bool is_field_navigation_ready() { return !transition && event_generation == 0; }
uint64_t main_game_generation() { return 1; }
uint64_t field_event_generation() { return transition ? 0 : event_generation; }
uint64_t ff6_gimmick_event_generation() { return 0; }
}
namespace ffpr::dialogue { bool in_dialogue() { return dialogue_open; } }
namespace ffpr::battle {
bool in_battle() { return ::in_battle; }
bool battle_presentation_ready() { return battle_ready; }
}

void check_effect_cues()
{
    using namespace ffpr::dialogue;
    Node interpreter, core, effect, particle, script, card, card_renderer, card_sprite, card_texture, tile_region, camera;
    core.type = "PuppetCore";
    effect.type = "FieldEffectParticleEntity";
    card.type = "FieldSpriteEntity";
    tile_region.type = "FieldTileAnimRegionEntity";
    camera.type = "FieldScrollDummyEntity";
    card_renderer.fields.back() = &card_sprite;
    card_sprite.fields.back() = &card_texture;
    put(card, "spriteRenderer", &card_renderer);
    const auto set_card_atlas = [&](std::wstring_view name) {
        std::wstring art(name);
        for (auto& ch : art) if (ch >= L'a' && ch <= L'z') ch -= L'a' - L'A';
        card_texture.value = L"sactx-64x64-Uncompressed-" + art + L"-12345678";
    };
    std::vector<void*> particles{&particle};
    std::vector<void*> cores{nullptr, &core};
    put(interpreter, "isFieldScript", reinterpret_cast<void*>(1));
    put(interpreter, "working", reinterpret_cast<void*>(1));
    put(interpreter, "<scriptName>k__BackingField", &script);
    put(interpreter, "cores", &cores);
    put(core, "<coreID>k__BackingField", reinterpret_cast<void*>(1));
    put(core, "<entity>k__BackingField", &effect);
    put(effect, "isPlaying", reinterpret_cast<void*>(1));
    put(effect, "particleArray", &particles);
    battle_interpreter = &interpreter;
    native_play = native_show = native_move_bird_view = native_color_fade = native_animation;
    native_move = native_set_pos = native_shake = native_fade_in = native_flash = native_animation;
    native_screen_effect = native_animation;
    native_lerp = native_move_to = native_route = native_animation;
    int expected_native_plays = original_plays;
    for (const auto& cue : cues) {
        // The scene-timing fixture owns the commands that hand off to
        // separate flight, autonomous movement or group puppet tracks.
        if (cue.trigger == CueTrigger::StartFlight || cue.trigger == CueTrigger::AssignMoveRoute ||
            cue.trigger == CueTrigger::ExecPuppet) continue;
        checked_effect = cue.text;
        current_game = cue.title;
        current_map = cue.map;
        script.value = cue.script;
        instruction = cue.instruction;
        const bool is_player = cue.evidence == CueEvidence::PlayerDraw;
        const bool is_sprite = is_player || !cue.art.empty();
        const bool is_color = cue.trigger == CueTrigger::ColorFade;
        const bool is_shake = cue.trigger == CueTrigger::Shake;
        const bool is_flash = cue.trigger == CueTrigger::Flash;
        const bool is_screen_effect = cue.trigger == CueTrigger::ScreenEffect;
        const bool is_fade_in = cue.trigger == CueTrigger::FadeIn;
        const bool terminal_fade = cue.evidence == CueEvidence::FadeFinish;
        const bool camera_move = cue.evidence == CueEvidence::CameraMove;
        const bool sprite_show = cue.evidence == CueEvidence::SpriteShow;
        const bool sprite_change_cue = sprite_show || cue.trigger == CueTrigger::LookAt || cue.trigger == CueTrigger::Hide;
        const bool tile_animation = cue.evidence == CueEvidence::TileFrame;
        const bool native_start = cue.evidence == CueEvidence::NativeStart;
        const bool immediate = is_color || is_shake || is_flash || is_screen_effect || tile_animation;
        expected_native_plays += terminal_fade ? 9 : native_start || is_fade_in || camera_move ? 6 : immediate ? 7 : 8;
        native_fade_in = native_animation;
        native_show = sprite_show ? +[](void* core, const void*) {
            if (accept_sprite_change) ref::rd<Node*>(core, fActor)->alpha = 1;
            return native_animation(core, nullptr);
        } : native_animation;
        native_look_at = +[](void* core, const void*) {
            if (accept_sprite_change) ref::rd<Node*>(core, fActor)->direction.x += 1;
            return native_animation(core, nullptr);
        };
        native_hide = +[](void* core, const void*) {
            if (accept_sprite_change) {
                auto* actor = ref::rd<Node*>(core, fActor);
                if (checked_effect == L"Finale confrontation Tycoon drake shadow")
                    actor->fade_status = 2;
                else
                    actor->alpha = 0;
            }
            return native_animation(core, nullptr);
        };
        native_play = tile_animation && cue.trigger == CueTrigger::PlayAnim
            ? native_region_animation : native_animation;
        auto dispatch = play_anim;
        if (cue.trigger == CueTrigger::Show) dispatch = show;
        if (cue.trigger == CueTrigger::MoveBirdView) dispatch = move_bird_view;
        if (cue.trigger == CueTrigger::Move) dispatch = motion<CueTrigger::Move,native_move>;
        if (cue.trigger == CueTrigger::Lerp) dispatch = motion<CueTrigger::Lerp,native_lerp>;
        if (cue.trigger == CueTrigger::MoveTo) dispatch = motion<CueTrigger::MoveTo,native_move_to>;
        if (cue.trigger == CueTrigger::Route) dispatch = motion<CueTrigger::Route,native_route>;
        if (cue.trigger == CueTrigger::SetPos) dispatch = motion<CueTrigger::SetPos,native_set_pos>;
        if (cue.trigger == CueTrigger::CueAnim) {
            dispatch = cue_anim;
            native_cue_anim = tile_animation ? native_region_animation : native_animation;
        }
        if (is_color) dispatch = color_fade;
        if (is_shake) dispatch = shake;
        if (is_flash) dispatch = flash;
        if (is_screen_effect) dispatch = screen_effect;
        if (is_fade_in) dispatch = fade_in;
        if (cue.trigger == CueTrigger::LookAt) dispatch = sprite_change<CueTrigger::LookAt, native_look_at>;
        if (cue.trigger == CueTrigger::Hide) dispatch = sprite_change<CueTrigger::Hide, native_hide>;
        put(core, "<coreID>k__BackingField",
            reinterpret_cast<void*>((is_color || is_shake || is_flash || is_fade_in || is_screen_effect) ? uintptr_t{0} : uintptr_t{1}));
        put(core, "<entity>k__BackingField", tile_animation ? &tile_region : camera_move ? &camera :
                                           (is_sprite || sprite_change_cue) ? &card : &effect);
        put(core, "<entityID>k__BackingField", reinterpret_cast<void*>(static_cast<uintptr_t>(cue.actor)));
        ++event_generation;
        spoken.clear();
        visual_descriptions = false;
        require(dispatch(&core, nullptr) == 3 && !observation && !reveal && spoken.empty(),
                "descriptions Off keeps the native instruction and schedules no cue");
        visual_descriptions = true;
        transition = true;
        require(dispatch(&core, nullptr) == 3 && !observation && spoken.empty(),
                "transition preserves the native instruction without a cue");
        transition = false;
        first_clock = false;
        dispatch(&core, nullptr);
        require(!observation && spoken.empty(), "an ordinary repeat clock cannot claim a cue");
        first_clock = true;
        // A continuous sequence may describe consecutive instructions for the same actor.
        do {
            ++instruction;
        } while (std::any_of(std::begin(cues), std::end(cues), [&](const auto& other) {
            return other.title == cue.title && other.map == cue.map && other.actor == cue.actor &&
                other.script == cue.script && other.trigger == cue.trigger && other.instruction == instruction;
        }));
        dispatch(&core, nullptr);
        require(!observation && spoken.empty(), "an unbound instruction on the same actor is silent");
        instruction = cue.instruction;
        if (camera_move) {
            dispatch(&core, nullptr);
            require(observation && observation() && spoken.empty(), "a camera cue waits for actual movement");
            ++camera.position.y;
            require(!observation() && spoken == cue.text, "the camera motion speaks without requiring a sprite");
            observation = {};
            spoken.clear();
            dispatch(&core, nullptr);
            require(!observation && spoken.empty(), "the camera announces a move once");
            continue;
        }
        if (sprite_change_cue) {
            card.alpha = sprite_show ? 0.0f : 1.0f;
            card.fade_status = 0;
            set_card_atlas(cue.art.empty() ? L"mo_ff5_p001_c00" : cue.art);
            fading = true;
            dispatch(&core, nullptr);
            require(!observation && spoken.empty(), "a covered sprite change is silent");
            fading = false;
            dispatch(&core, nullptr);
            require(!observation && spoken.empty(), "an unchanged actor is silent");
            accept_sprite_change = true;
            dispatch(&core, nullptr);
            require(!observation && spoken == cue.text && !speech_interrupted,
                    "a verified sprite change is described inside the native instruction");
            spoken.clear();
            dispatch(&core, nullptr);
            require(spoken.empty(), "the same sprite change speaks once");
            accept_sprite_change = false;
            continue;
        }
        if (terminal_fade) {
            const auto waiting = +[](void*, const void*) { ++original_plays; return 1; };
            const auto finished = +[](void*, const void*) { ++original_plays; return 0; };
            fading = true;
            native_fade_in = waiting;
            require(dispatch(&core, nullptr) == 1 && !observation && spoken.empty(),
                    "the terminal fade is quiet and registers no frame callback while waiting");
            native_fade_in = finished;
            first_clock = fading = false;
            require(dispatch(&core, nullptr) == 0 && spoken == cue.text && !speech_interrupted,
                    "the terminal fade speaks inside the completing native clock");
            spoken.clear();
            dispatch(&core, nullptr);
            require(spoken.empty(), "a finished fade releases its cue once");
            ++event_generation;
            first_clock = fading = true;
            native_fade_in = waiting;
            dispatch(&core, nullptr);
            ++event_generation;
            first_clock = fading = false;
            native_fade_in = finished;
            dispatch(&core, nullptr);
            require(spoken.empty(), "a cancelled event drops an unfinished terminal fade");
            first_clock = true;
            continue;
        }
        if (is_fade_in) {
            fading = true;
            dispatch(&core, nullptr);
            require(observation && render_budget == (cue.observe_seconds > 3.0 ? 480 : 240) &&
                        observation() && spoken.empty(),
                    "a scene reveal waits while the native fade covers the shot");
            fading = false;
            require(!observation() && spoken == cue.text && !speech_interrupted,
                    "the revealed shot queues one exact description");
            observation = {};
            spoken.clear();
            dispatch(&core, nullptr);
            require(!observation && spoken.empty(), "repeated fade clocks cannot claim the same cue");
            continue;
        }
        if (native_start) {
            dispatch(&core, nullptr);
            require(!observation, "A verified native start has no per-frame renderer scan");
            if (cue.settle_seconds > 0) {
                require(reveal && reveal_delay == cue.settle_seconds && spoken.empty(),
                    "Native playback waits for the authored frame or emitter");
                auto due = std::move(reveal);
                if (due) due();
            }
            require(spoken == cue.text && !speech_interrupted, "The exact native visual onset queues once");
            spoken.clear();
            dispatch(&core, nullptr);
            require(!observation && !reveal && spoken.empty(), "Repeating the same native onset is silent");
            continue;
        }
        if (immediate) {
            if (tile_animation) {
                advance_tile = false;
                dispatch(&core, nullptr);
                require(spoken.empty(), "an unchanged tile frame remains silent");
                advance_tile = true;
                ++expected_native_plays;
            }
            fading = true;
            dispatch(&core, nullptr);
            require(spoken.empty(), "a loading fade can obscure a native screen change");
            fading = false;
            if (tile_animation && cue.observe_seconds > 0) {
                require(observation && !observation(), "the animated region retains its pending cue through the fade");
                observation = {};
                --expected_native_plays;
            } else {
                dispatch(&core, nullptr);
            }
            require(!observation && !reveal && spoken == cue.text && !speech_interrupted,
                    "the committed screen change queues speech immediately");
            spoken.clear();
            dispatch(&core, nullptr);
            require(spoken.empty(), "the same instruction cannot claim the cue twice in one event");
            continue;
        }
        dispatch(&core, nullptr);
        dispatch(&core, nullptr);
        if (cue.settle_seconds > 0) {
            require(reveal && reveal_delay == cue.settle_seconds && !observation && spoken.empty(),
                    "the pre-fade effect waits for its authored delay");
            auto due = std::move(reveal);
            due();
        }
        require(observation && render_budget == (cue.observe_seconds > 0 ? 320 : 16),
                "the exact binding arms one finite owner observation");
        fading = true;
        require(observation() && spoken.empty(), "faded footage is silent");
        fading = false;
        if (is_sprite) {
            if (requires_displacement(cue)) {
                require(observation() && spoken.empty(), "a drawn sprite waits for native displacement");
                card.position.x += 1;
            }
            card_texture.value = is_player ? L"Unrecognized atlas" : L"sactx-64x64-Uncompressed-MO_FF1_E000_C00-12345678";
            require(observation() && spoken.empty(), "unqualified sprite artwork is silent");
            set_card_atlas(is_player ? L"mo_ff5_p001_c00" : cue.art);
            card_renderer.visible = false;
            require(observation() && spoken.empty(), "the exact card waits until actually visible");
            card_renderer.visible = true;
            card_sprite.value = L"Default_00";
            if (!cue.pose.empty()) {
                if (cue.pose == L"default_00") card_sprite.value = L"Unmatched_00";
                require(observation() && spoken.empty(), "the same atlas in a different pose cannot claim a cue");
                card_sprite.value = std::wstring(cue.pose) + L"(Clone)";
            }
            require(!observation() && spoken == cue.text && !speech_interrupted,
                    "the exact visible sprite queues one description without interrupting");
            card_renderer.visible = true;
        } else {
            if (requires_displacement(cue)) {
                particle_count = 3;
                require(observation() && spoken.empty(), "the animation waits for actual actor displacement");
                effect.position.x += 1;
            }
            particle_count = 0;
            require(observation() && spoken.empty(), "a playing system without particles is silent");
            particle_count = 3;
            particles.resize(scene_emitter_limit + 1, &particle);
            require(observation() && spoken.empty(), "an unexpectedly large emitter list cannot claim a cue");
            particles.resize(1);
            particle.visible = false;
            require(observation() && spoken.empty(), "hidden particles cannot claim the cue");
            Node drawn_emitter;
            particles.assign(66, &particle);
            particles.back() = &drawn_emitter;
            for (int slice = 0; slice < 8; ++slice)
                require(observation() && spoken.empty(), "a larger effect yields after each slice of eight emitters");
            require(!observation() && spoken == cue.text && !speech_interrupted,
                    "a later visible emitter queues the exact description without interrupting");
            particle.visible = true;
            particles.assign(1, &particle);
        }
        observation = {};
        ++event_generation;
        dispatch(&core, nullptr);
        ++event_generation;
        spoken.clear();
        if (reveal) {
            auto due = std::move(reveal);
            due();
            require(!observation && spoken.empty(), "changing events prevents the delayed render observation");
        } else {
            require(observation && !observation() && spoken.empty(), "new event generation cancels an old observation");
        }
        observation = {};
        ++event_generation;
        dispatch(&core, nullptr);
        visual_descriptions = false;
        if (reveal) {
            auto due = std::move(reveal);
            due();
            require(!observation && spoken.empty(), "descriptions Off cancels the delayed observation");
        } else {
            require(observation && !observation() && spoken.empty(), "descriptions Off cancels the pending cue");
        }
        visual_descriptions = true;
        observation = {};
        if (cue.observe_seconds > 0) {
            ++event_generation;
            dispatch(&core, nullptr);
            ++expected_native_plays;
            spoken.clear();
            fixture_time += cue.observe_seconds + 0.01;
            require(observation && !observation() && spoken.empty(), "the native animation watch expires at its authored deadline");
            observation = {};
        }
    }
    require(original_plays == expected_native_plays, "every captured call keeps the native return path");
    checked_effect = {};
    battle_interpreter = nullptr;
}

int main()
{
    Node game_map, controller, observer, procedure, action, actor, actor2, property;
    Node window_manager, window, view, message, client, id, renderer, body, texture;
    controller.type = "FieldController";
    procedure.type = "EventProcedure";
    action.type = "EventAction";
    actor.type = actor2.type = "FieldNonPlayer";
    property.type = "PropertyTalk";
    manager = &window_manager;
    player_map = &game_map;
    message_client = &client;
    id.value = L"MSG_FIELD_DIALOGUE";
    texture.value = L"sactx-128x64-Uncompressed-MO_FF1_N101_C00-cd76ed62";
    renderer.fields.back() = &body;
    body.fields.back() = &texture;
    std::vector<void*> actors{&actor};
    put(game_map, "fieldController", &controller);
    put(controller, "entityList", &actors);
    put(controller, "interactiveTargetObserver", &observer);
    put(controller, "eventHandle", &procedure);
    put(procedure, "runAction", &action);
    put(observer, "interactiveTargetEntity", &actor);
    put(window_manager, "currentWindowController", &window);
    put(window_manager, "fieldWindowController", &window);
    put(window, "view", &view);
    put(view, "messageText", &message);
    put(client, "<CurrentMessageId>k__BackingField", &id);
    {
        Node opera_window;
        current_game = game::Id::FF6;
        id.value = ffpr::dialogue::kOperaLyricHeadingId;
        put(window_manager, "operaWindowController", &opera_window);
        put(opera_window, "view", &view);
        require(!ffpr::dialogue::opera_lyric_heading(&window_manager), "the field window does not own the Opera heading");
        put(window_manager, "currentWindowController", &opera_window);
        message.visible = false;
        require(ffpr::dialogue::opera_lyric_heading(&window_manager), "an undrawn Opera heading is suppressed on the caption path");
        require(ffpr::dialogue::opera_lyric_heading_text() == L"Localized lyric heading.",
            "the question reader resolves the exact game message in the active locale");
        message.visible = true;
        id.value = L"MSG_OTHER_OPERA_TEXT";
        require(!ffpr::dialogue::opera_lyric_heading(&window_manager), "other Opera captions keep their ordinary producer");
        put(window_manager, "currentWindowController", &window);
        put(window_manager, "operaWindowController", nullptr);
        id.value = L"MSG_FIELD_DIALOGUE";
        current_game = game::Id::FF1;
    }
    put(property, "messageKey", &id);
    put(property, "scriptId", nullptr);
    for (auto* candidate : {&actor, &actor2}) {
        put(*candidate, "Property", &property);
        put(*candidate, "spriteRenderer", &renderer);
    }

    const auto read = &ffpr::dialogue::read_dialogue_appearance;
    require(read() && spoken == L"Field appearance mo_ff1_n101_c00" && actor_reads == 0, "native target and current atlas");
    spoken.clear();
    visual_descriptions = false;
    require(!read() && spoken.empty(), "descriptions Off suppresses the native speaker's appearance");
    visual_descriptions = true;
    renderer.visible = false;
    require(!read(), "hidden actor");
    renderer.visible = true;
    message.visible = false;
    require(!read(), "hidden message");
    message.visible = true;
    put(window_manager, "currentWindowController", &actor);
    require(!read(), "other current window");
    put(window_manager, "currentWindowController", &window);
    action.type = "EventActionScript";
    require(!read(), "script action does not borrow direct speaker");
    action.type = "EventAction";
    Node other_id;
    other_id.value = L"MSG_OTHER";
    put(client, "<CurrentMessageId>k__BackingField", &other_id);
    require(!read(), "different message key");
    put(client, "<CurrentMessageId>k__BackingField", &id);
    put(observer, "interactiveTargetEntity", nullptr);
    require(read(), "unique active key after native indicator is cleared");
    actors.push_back(&actor2);
    require(!read(), "ambiguous direct key with no target");
    actors.resize(65, &actor);
    actor_reads = 0;
    require(!read() && actor_reads == 0, "bounded fallback");
    put(observer, "interactiveTargetEntity", &actor);
    transition = true;
    require(!read(), "transition");
    transition = false;
    owner_thread = false;
    require(!read(), "thread ownership");
    owner_thread = true;
    dialogue_open = false;
    require(!read(), "closed dialogue");
    dialogue_open = true;
    texture.value = L"sactx-128x64-Uncompressed-MO_FF1_N101_C01-12345678";
    require(!read(), "variant without wording");
    texture.value = L"non-atlas-MO_FF1_N101_C00";
    require(!read(), "unrelated texture with similar name");

    Node script;
    script.value = L"sc_e_0003";
    put(action, "scriptName", &script);
    put(property, "entityId", reinterpret_cast<void*>(32));
    action.type = "EventActionScript";
    current_map = 72;
    actors.assign(1, &actor);
    id.value = L"MSG_HELPSERA_02";
    texture.value = L"sactx-32x32-Uncompressed-MO_FF1_N038_C00-12345678";
    require(read() && spoken == L"Field appearance mo_ff1_n038_c00", "scripted speaker and live costume");
    current_map = 3;
    require(!read(), "same message key after a map change");
    current_map = 72;
    script.value = L"sc_e_0003_3";
    require(!read(), "same message key in another script");

    current_map = 3;
    script.value = L"sc_e_0002_1";
    id.value = L"MSG_EKKEN_02";
    put(property, "entityId", reinterpret_cast<void*>(12));
    texture.value = L"sactx-64x64-Uncompressed-MO_FF1_N010_C00-12345678";
    require(read() && spoken == L"Field appearance mo_ff1_n010_c00", "king owns the audience in its active stage");
    script.value = L"sc_e_0004_1";
    id.value = L"MSG_LUTE_02";
    put(property, "entityId", reinterpret_cast<void*>(7));
    texture.value = L"sactx-64x64-Uncompressed-MO_FF1_N012_C00-12345678";
    require(read() && spoken == L"Field appearance mo_ff1_n012_c00", "Sarah owns the direct Lute scene");
    script.value = L"sc_e_0004_2";
    require(read(), "Sarah also owns the alternate Lute scene");

    current_map = 13;
    script.value = L"sc_e_0009";
    id.value = L"MSG_SHIP_01";
    put(property, "entityId", reinterpret_cast<void*>(38));
    texture.value = L"sactx-64x64-Uncompressed-MO_FF1_N017_C00-12345678";
    require(read() && spoken == L"Field appearance mo_ff1_n017_c00", "Bikke owns the challenge before the pirate battle");
    id.value = L"MSG_SHIP_02";
    require(!read(), "the pirate crew page does not borrow Bikke's appearance");
    script.value = L"sc_e_0009_2";
    id.value = L"MSG_SHIP_03";
    require(read(), "Bikke also owns the post-battle exchange");
    const auto cue = &ffpr::dialogue::action_cue_at_dialogue;
    Node interpreter, battle_script;
    battle_interpreter = &interpreter;
    put(interpreter, "<scriptName>k__BackingField", &battle_script);
    put(interpreter, "working", reinterpret_cast<void*>(1));
    put(interpreter, "isFieldScript", nullptr);
    current_game = game::Id::FF6;
    const int previous_map = current_map;
    current_map = 61;
    in_battle = false;
    visual_descriptions = false;
    put(interpreter, "isFieldScript", reinterpret_cast<void*>(1));
    battle_script.value = L"sc_npc_20071_23_2";
    id.value = L"N004_C00_061_01_01";
    require(cue().empty() && south_figaro_clues == 0, "the undisguised greeting does not supply the cider clue");
    for (const auto* page : {L"E0075_00_061_a_01",L"E0075_00_061_a_02"}) {
        id.value = page;
        message.visible = false;
        const int before = south_figaro_clues;
        require(cue().empty() && south_figaro_clues == before, "an invisible clue cannot advance Storyline");
        message.visible = true;
        require(cue().empty() && south_figaro_clues == before+1, "the visible clue advances Storyline with visuals Off");
    }
    battle_script.value = L"sc_e_0075";
    require(cue().empty() && south_figaro_clues == 2, "the old man's other script cannot advance the first conversation");
    visual_descriptions = true;
    current_map = 403;
    const auto previous_script = script.value;
    script.value = battle_script.value = L"sc_e_0402";
    for (const auto* page : {L"E0402_00_403_a_03", L"E0402_00_403_a_23"}) {
        id.value = page;
        require(cue().empty(), "Factory dialogue leaves both animation descriptions to the scene producer");
    }
    script.value = previous_script;
    put(interpreter, "isFieldScript", nullptr);
    current_map = previous_map;
    in_battle = true;
    id.value = L"E0460_01_606_b_04";
    battle_script.value = L"sc_b_0460_1";
    require(cue().empty(), "battle loading gate");
    battle_ready = true;
    require(cue() == L"Kefka wags finger cue", "reached Kefka's exact staged page");
    battle_script.value = L"sc_b_0047_2";
    id.value = L"E0047_02_339_b_06";
    require(cue().empty(), "a different title cannot use the Shadow Dragon page");
    current_game = game::Id::FF4;
    require(cue() == L"Golbez Shadow Dragon and fallen allies cue", "the visible page follows the Shadow Dragon's attacks");
    id.value = L"E0047_02_339_b_05";
    require(cue().empty(), "the earlier summons does not announce the scene before the dragon appears");
    current_game = game::Id::FF6;
    battle_script.value = L"sc_b_0460_1";
    for (const auto [page, line] : {std::pair{L"E0460_03_606_b_04", L"Sealed Gate first Esper passes cue"},
                                   std::pair{L"E0460_03_606_b_05", L"Sealed Gate second Esper passes cue"},
                                   std::pair{L"E0460_03_606_b_06", L"Sealed Gate third Esper and Terra cue"}}) {
        id.value = page;
        require(cue() == line, "description follows the exact gate battle effect");
        visual_descriptions = false;
        require(cue().empty(), "the gate battle description honors Visual Descriptions Off");
        visual_descriptions = true;
    }
    battle_script.value = L"sc_b_0460_2";
    require(cue().empty(), "the alternate gate script cannot borrow the active cutaway cue");
    battle_script.value = L"sc_b_0460_1";
    id.value = L"E0460_03_606_b_07";
    require(cue().empty(), "the following pause does not repeat Terra's appearance");
    id.value = L"E0036_01_021_b_01";
    require(cue().empty(), "Edgar's jump page cannot attach to another battle script");
    battle_script.value = L"sc_b_0036";
    require(cue() == L"Figaro battle Edgar jumps cue", "Locke's first page follows the completed jump");
    id.value = L"E0036_01_021_b_02";
    require(cue().empty(), "Edgar's jump does not repeat on the next battle caption");
    battle_script.value = L"sc_b_0055";
    for (const auto [page, line] : {std::pair{L"E0055_02_343_b_02", L"Kolts battle Sabin enters cue"},
                                   std::pair{L"E0055_02_343_b_03", L"Kolts battle party turns cue"},
                                   std::pair{L"E0055_02_343_b_10", L"Kolts battle wind clears party cue"}}) {
        id.value = page;
        require(cue() == line, "Vargas's exact rendered battle page describes the preceding completed effect");
    }
    battle_script.value = L"sc_b_0065";
    for (const auto [page, line] : {std::pair{L"E0065_01_347_b_15", L"Lethe Ultros dives cue"},
                                   std::pair{L"E0065_01_347_b_17", L"Lethe party checks river cue"},
                                   std::pair{L"E0065_01_347_b_19", L"Lethe Terra struggles cue"},
                                   std::pair{L"E0065_01_347_b_21", L"Lethe Edgar pulls Terra back cue"},
                                   std::pair{L"E0065_01_347_b_25", L"Lethe Sabin dives cue"},
                                   std::pair{L"E0065_01_347_b_30", L"Lethe river splash cue"}}) {
        id.value = page;
        require(cue() == line, "river battle page describes its exact synchronized action");
    }
    id.value = L"E0065_01_347_b_16";
    require(cue().empty(), "Ultros's second splash line does not repeat the dive");
    battle_script.value = L"sc_b_0067";
    id.value = L"E0067_01_062_b_01";
    require(cue().empty(), "The clothes theft line does not reveal the upcoming disguise");
    id.value = L"E0067_01_062_b_03";
    require(cue().empty(), "The merchant comment stays native after the separate battle motion cue");
    battle_script.value = L"sc_b_0071";
    require(cue().empty(), "The merchant caption cannot describe the soldier disguise");
    id.value = L"E0071_01_062_b_03";
    require(cue().empty(), "The soldier comment stays native after the separate battle motion cue");
    battle_script.value = L"sc_b_0460_1";
    id.value = L"E0460_01_606_b_05";
    require(cue().empty(), "the next page stays native");
    id.value = L"E1004_00_571_b_01";
    require(cue().empty(), "same kind of window with a different battle script");
    battle_script.value = L"sc_b_2022";
    require(cue() == L"Kefka winged descent cue", "descent page after the final tier");
    id.value = L"E0547_01_425_b_10";
    battle_script.value = L"sc_b_0547";
    require(cue() == L"Relm joins Ultros scene cue", "Relm's first line after entering");
    id.value = L"E0555_05_180_b_03";
    battle_script.value = L"sc_b_0555_2";
    require(cue() == L"Kefka turns forward cue", "page following the walk and turn");
    message.visible = false;
    require(cue().empty(), "battle cue requires a visible page");
    message.visible = true;
    put(interpreter, "isFieldScript", reinterpret_cast<void*>(1));
    require(cue().empty(), "field interpreter cannot supply a battle cue");
    in_battle = battle_ready = false;
    current_game = game::Id::FF1;
    id.value = L"MSG_SHIP_03";
    require(cue() == L"Pravoka pirate defeat cue", "the surrender page follows both crew animations");
    visual_descriptions = false;
    require(cue().empty(), "descriptions Off omits the cue prefix from an otherwise valid page");
    visual_descriptions = true;
    script.value = L"sc_e_0009";
    require(cue().empty(), "the fight opener cannot narrate the surrender");

    current_map = 33;
    script.value = L"sc_e_0011";
    id.value = L"MSG_ASTOS_01";
    put(property, "entityId", reinterpret_cast<void*>(105));
    texture.value = L"sactx-64x64-Uncompressed-MO_FF1_N034_C00-12345678";
    require(read() && cue().empty() && spoken == L"Field appearance mo_ff1_n034_c00",
            "the first page describes only the currently visible crowned figure");
    id.value = L"MSG_ASTOS_02";
    put(property, "entityId", reinterpret_cast<void*>(106));
    require(cue().empty(), "the reveal requires the transformed sprite");
    texture.value = L"sactx-64x64-Uncompressed-MO_FF1_N035_C00-12345678";
    require(read() && spoken == L"Field appearance mo_ff1_n035_c00" &&
            cue() == L"Western Keep transformation cue", "the next page follows the actual form change");
    id.value = L"MSG_ASTOS_03";
    require(read() && cue().empty(), "the transformed appearance remains available after the one cue");

    current_game = game::Id::FF2;
    require(!read(), "an FF1 speaker row cannot match a different game");
    current_map = 7;
    script.value = L"sc_e_0001_3";
    id.value = L"E0001_03_007_a_04";
    put(property, "entityId", reinterpret_cast<void*>(15));
    texture.value = L"sactx-64x64-Uncompressed-MO_FF2_P004_C00-12345678";
    require(read() && spoken == L"Field appearance mo_ff2_p004_c00", "Minwu owns the healing dialogue");
    id.value = L"E0001_03_007_a_05";
    require(!read(), "the next healing scene line belongs to Hilda");
    put(property, "entityId", reinterpret_cast<void*>(14));
    texture.value = L"sactx-64x64-Uncompressed-MO_FF2_N005_C00-12345678";
    require(read() && spoken == L"Field appearance mo_ff2_n005_c00", "Hilda owns the next visible page");
    current_map = 13;
    script.value = L"sc_e_0016";
    id.value = L"E0016_00_013_a_01";
    put(property, "entityId", reinterpret_cast<void*>(9));
    texture.value = L"sactx-64x64-Uncompressed-MO_FF2_N022_C00-12345678";
    require(read() && spoken == L"Field appearance mo_ff2_n022_c00", "Tobul's initial stage placement");
    id.value = L"E0016_00_013_f_06";
    require(!read(), "initial placement is rejected after the forging scene");
    put(property, "entityId", reinterpret_cast<void*>(6));
    require(read(), "Tobul's post-forging stage placement");
    current_map = 104;
    script.value = L"sc_e_0016_1";
    id.value = L"N022_C00_013_02_01";
    put(property, "entityId", reinterpret_cast<void*>(8));
    require(read(), "Tobul's second smithy");

    current_map = 6;
    script.value = L"sc_e_0001_5";
    id.value = L"E0001_04_003_a_05";
    put(property, "entityId", reinterpret_cast<void*>(49));
    texture.value = L"sactx-64x64-Uncompressed-MO_FF2_N005_C00-12345678";
    require(cue() == L"Altair audience bow cue", "the first audience page follows the visible bow");
    script.value = L"sc_e_0016_1";
    require(cue().empty(), "same audience key under another script");
    script.value = L"sc_e_0001_5";
    id.value = L"E0001_04_006_e_09";
    require(cue().empty(), "second bow has no repeated cue");
    id.value = L"E0001_04_003_a_05";
    renderer.visible = false;
    require(cue().empty(), "hidden audience actor");
    renderer.visible = true;

    current_game = game::Id::FF4;
    current_map = 8;
    script.value = L"sc_e_0001_11";
    id.value = L"E0001_11_008_a_01";
    put(property, "entityId", reinterpret_cast<void*>(19));
    texture.value = L"sactx-64x64-Uncompressed-MO_FF4_N003_C02-12345678";
    require(read() && spoken == L"Field appearance mo_ff4_n003_c02", "Baron audience uses Baigan's field costume");
    id.value = L"E0001_11_008_a_02";
    require(!read(), "the next Baron page belongs to the king");
    put(property, "entityId", reinterpret_cast<void*>(18));
    texture.value = L"sactx-64x64-Uncompressed-MO_FF4_N006_C02-12345678";
    require(read() && spoken == L"Field appearance mo_ff4_n006_c02", "Baron audience uses the king's red outfit");

    struct OpeningSpeaker {
        game::Id game;
        int map, entity;
        const wchar_t* script;
        const wchar_t* message;
        const wchar_t* texture;
        const wchar_t* key;
    };
    const OpeningSpeaker openings[] = {
        {game::Id::FF3, 12, 6, L"sc_e_0010", L"E0010_00_020_a_03",
         L"sactx-64x64-Uncompressed-MO_FF3_N008_C00-12345678", L"Field appearance mo_ff3_n008_c00"},
        {game::Id::FF5, 71, 32, L"sc_e_0001", L"E0001_00_071_a_03",
         L"sactx-64x64-Uncompressed-MO_FF5_N012_C00-12345678", L"Field appearance mo_ff5_n012_c00"},
        {game::Id::FF6, 17, 14, L"sc_e_0093", L"E0093_00_017_a_01",
         L"sactx-64x64-Uncompressed-MO_FF6_N035_C00-12345678", L"Field appearance mo_ff6_n035_c00"},
    };
    for (const auto& stage : openings) {
        current_game = stage.game;
        current_map = stage.map;
        script.value = stage.script;
        id.value = stage.message;
        texture.value = stage.texture;
        put(property, "entityId", reinterpret_cast<void*>(static_cast<intptr_t>(stage.entity)));
        require(read() && spoken == stage.key, "opening dialogue resolves its exact field costume");
        script.value = L"sc_e_0001_99";
        require(!read(), "the same title, map and actor in another scene do not match");
    }

    current_game = game::Id::FF1;
    id.value = L"MSG_BRIDGE_01";
    put(property, "entityId", reinterpret_cast<void*>(1));
    texture.value = L"sactx-128x64-Uncompressed-MO_FF1_N101_C00-cd76ed62";
    require(cue().empty(), "bridge message outside the construction map");
    current_map = 121;
    require(cue() == L"Cornelia bridge construction cue", "first construction dialogue and visible soldier");
    id.value = L"MSG_BRIDGE_02";
    require(cue().empty(), "later construction dialogue does not repeat the cue");
    id.value = L"MSG_BRIDGE_01";
    renderer.visible = false;
    require(cue().empty(), "construction sprite is hidden");
    renderer.visible = true;
    transition = true;
    require(cue().empty(), "construction cue during a native transition");

    for (const auto& stage : ffpr::dialogue::staged_cues) {
        current_game = stage.title;
        current_map = stage.map;
        auto& owning_script = stage.continuation ? battle_script : script;
        owning_script.value = stage.script;
        if (stage.continuation) {
            script.value = L"sc_e_0072";
            put(interpreter, "isFieldScript", reinterpret_cast<void*>(1));
        }
        id.value = stage.message;
        put(property, "entityId", reinterpret_cast<void*>(static_cast<intptr_t>(stage.actor)));
        std::wstring atlas(stage.art);
        for (auto& ch : atlas) if (ch >= L'a' && ch <= L'z') ch -= L'a' - L'A';
        texture.value = L"sactx-64x64-Uncompressed-" + atlas + L"-12345678";
        body.value = stage.pose;
        require(cue().empty(), "staged cue remains closed during transition");
        transition = false;
        require(cue() == stage.text, "the ready stage adds its cue to the exact first page");
        if (!stage.pose.empty()) {
            body.value = std::wstring(stage.pose) + L"(Clone)";
            require(cue() == stage.text, "an atlas clone retains the same exact pose identity");
        }
        owning_script.value = L"sc_e_9999";
        require(cue().empty(), "the same message in an unrelated scene never triggers a cue");
        owning_script.value = stage.script;
        if (stage.continuation) {
            put(interpreter, "isFieldScript", nullptr);
            require(cue().empty(), "a continuation cue needs the active field interpreter");
            put(interpreter, "isFieldScript", reinterpret_cast<void*>(1));
            visual_descriptions = false;
            require(cue().empty(), "descriptions Off omits the continuation cue");
            visual_descriptions = true;
            id.value = L"E0072_01_249_a_02";
            require(cue().empty(), "an unannotated page in the CPU aftermath stays native");
        }
        if (stage.actor) {
            renderer.visible = false;
            require(cue().empty(), "a hidden stage actor vetoes narration");
            renderer.visible = true;
            if (!stage.pose.empty()) {
                body.value = L"Default_00";
                require(cue().empty(), "the same costume in an ordinary pose remains silent");
            }
            texture.value = L"sactx-64x64-Uncompressed-MO_FF1_N101_C00-12345678";
            require(cue().empty(), "a replaced actor costume vetoes narration");
        }
        transition = true;
    }
    current_game = game::Id::FF4;
    current_map = 153;
    script.value = L"sc_e_0069";
    transition = false;
    id.value = L"E0069_00_153_a_01";
    require(cue().empty(), "Crystal Palace welcome precedes the reveal");
    id.value = L"E0069_00_153_a_02";
    require(cue() == L"Crystal Palace reveal cue", "Cecil's question follows the reveal");
    visual_descriptions = false;
    require(cue().empty(), "descriptions Off leaves Cecil's native line alone");
    visual_descriptions = true;
    id.value = L"E0069_00_153_a_03";
    require(cue().empty(), "FuSoYa's introduction does not repeat the reveal cue");

    const auto scroll_cue = &ffpr::dialogue::action_cue_at_scroll;
    current_game = game::Id::FF1;
    current_map = 124;
    script.value = L"sc_e_0006_1";
    transition = true;
    require(scroll_cue(0, 90, 52).empty(), "native map change vetoes the bridge scroll cue");
    transition = false;
    dialogue_open = false;
    require(scroll_cue(0, 90, 52) == L"Cornelia prologue birds cue", "the bridge scroll recaps the completed bird shot");
    visual_descriptions = false;
    require(scroll_cue(0, 90, 52).empty(), "descriptions Off leaves the bridge scroll's native text alone");
    visual_descriptions = true;
    require(scroll_cue(0, 90, 40).empty(), "another scroll in the same event cannot claim the bird shot");
    fading = true;
    require(scroll_cue(0, 90, 52).empty(), "a native fade keeps scroll cues out of loading");
    fading = false;
    script.value = L"sc_e_0044_3";
    require(scroll_cue(0, 90, 52).empty(), "credits do not repeat the bridge prologue cue");
    const auto fade_cue = &ffpr::dialogue::action_cue_at_fade;
    current_game = game::Id::FF3;
    put(interpreter, "isFieldScript", reinterpret_cast<void*>(1));
    current_map = 76;
    battle_script.value = L"sc_e_0001_3";
    id.value = L"E0001_00_999_a_01";
    put(property, "entityId", reinterpret_cast<void*>(3));
    texture.value = L"sactx-64x64-Uncompressed-MO_FF3_N023_C00-12345678";
    require(fade_cue(52) == L"Gulgan prologue cue", "first Gulgan narration follows the visible prologue costume");
    visual_descriptions = false;
    require(fade_cue(52).empty(), "descriptions Off leaves the prologue caption's native text alone");
    visual_descriptions = true;
    require(fade_cue(40).empty(), "another native caption style cannot claim the scene");
    id.value = L"E0001_00_999_a_02";
    require(fade_cue(52).empty(), "different prologue line keeps native narration");
    current_map = 340;
    battle_script.value = L"sc_e_0001";
    id.value = L"E0001_00_999_a_05";
    texture.value = L"sactx-64x64-Uncompressed-MO_FF3_B002_C00-12345678";
    require(fade_cue(52) == L"Crystal prologue cue", "the crystal stage checks the currently drawn atlas");
    renderer.visible = false;
    require(fade_cue(52).empty(), "hidden crystal abstains");
    renderer.visible = true;
    current_map = 1;
    battle_script.value = L"sc_e_0001_4";
    id.value = L"E0001_00_999_a_06";
    require(fade_cue(52) == L"Coast prologue cue", "world prologue describes the shoreline");
    current_map = 158;
    battle_script.value = L"sc_e_0001_5";
    id.value = L"E0001_00_999_a_08";
    require(fade_cue(52) == L"Cavern prologue cue", "cavern prologue describes the separated adventurers");
    transition = true;
    require(fade_cue(52).empty(), "no prologue cue during native loading");
    transition = false;
    fading = true;
    require(fade_cue(52).empty(), "no prologue cue behind the map fade");
    fading = false;
    dialogue_open = true;
    current_game = game::Id::FF6;
    current_map = 21;
    id.value = L"E0036_00_021_a_01";
    script.value = L"sc_e_0035";
    battle_script.value = L"sc_e_0036";
    put(property, "entityId", reinterpret_cast<void*>(553));
    texture.value = L"sactx-64x64-Uncompressed-MO_FF6_P005-12345678";
    require(json::parse(R"({"field_dialogue":{"21":{"sc_e_0036":{"E0036_00_021_a_01":553}}}})",
                        fixture_appearances), "load the actual Figaro speaker binding");
    require(read() && spoken == L"Field appearance mo_ff6_p005", "a continuation describes the current script's named actor");
    renderer.visible = false;
    require(!read(), "the named speaker is still required to be visible");
    renderer.visible = true;
    battle_script.value = L"sc_e_0035";
    require(!read(), "a stale caption key cannot claim a different active script");
    battle_script.value = L"sc_e_0036";
    put(interpreter, "isFieldScript", nullptr);
    require(!read(), "battle interpreter cannot satisfy a field description");

    put(interpreter, "isFieldScript", reinterpret_cast<void*>(1));
    require(json::parse(R"({"field_dialogue":{"21":{"sc_e_0036":{"E0036_00_021_a_01":{"actors":[553],"art":"mo_ff6_p005"}}}}})",
                        fixture_appearances), "load a costume-qualified speaker");
    require(read() && spoken == L"Field appearance mo_ff6_p005",
            "the exact actor and drawn costume describe the scripted speaker");
    texture.value = L"sactx-64x64-Uncompressed-MO_FF6_P021-12345678";
    require(!read(), "a different costume occupying the same placement cannot describe this page");
    texture.value = L"sactx-64x64-Uncompressed-MO_FF6_P005-12345678";
    renderer.visible = false;
    require(!read(), "the exact costume cannot describe a hidden actor");
    renderer.visible = true;

    {
        std::ifstream catalog("data/ff6/appearances.json", std::ios::binary);
        require(json::parse(std::string(std::istreambuf_iterator<char>(catalog), {}), fixture_appearances),
                "load the shipped Zozo dialogue sprites");
        current_map = 395;
        battle_script.value = L"sc_e_0302";
        id.value = L"E0302_00_395_a_01";
        put(property, "entityId", reinterpret_cast<void*>(1));
        texture.value = L"sactx-64x64-Uncompressed-MO_FF6_P015-12345678";
        require(read() && spoken == L"Field appearance mo_ff6_p015", "Zozo opening describes the scene's drawn Terra");
        renderer.visible = false;
        require(!read(), "Zozo opening honors Terra renderer visibility");
        renderer.visible = true;
        id.value = L"E0302_00_395_a_03";
        put(property, "entityId", reinterpret_cast<void*>(2));
        texture.value = L"sactx-64x64-Uncompressed-MO_FF6_N051_C00-12345678";
        require(read() && spoken == L"Field appearance mo_ff6_n051_c00", "Ramuh's first page describes him when visible");
        renderer.visible = false;
        require(!read(), "Ramuh's first page stays silent when his sprite is hidden");
        renderer.visible = true;

        Node save_manager, save, user, cyan, edgar;
        save.type = "SaveMapData";
        cyan.type = edgar.type = "OwnedCharacterData";
        cyan.value = L"Cyan"; edgar.value = L"A custom name";
        put(save_manager, "<SaveData>k__BackingField", &save);
        put(save, "playableCharacterCorpsId", nullptr);
        leader_manager = &save_manager; leader_user_data = &user; leader_members = {&cyan, &edgar};
        id.value = L"E0302_00_395_a_17";
        require(ffpr::dialogue::field_leader_speaker_name() == L"Cyan", "the unlabelled Zozo page uses the active leader");
        put(save, "playableCharacterCorpsId", reinterpret_cast<void*>(1));
        require(ffpr::dialogue::field_leader_speaker_name() == L"A custom name", "leader attribution follows the selected corps and custom name");
        id.value = L"E0302_00_395_a_04";
        require(ffpr::dialogue::field_leader_speaker_name().empty(), "an unverified blank caption is left alone");
        leader_manager = leader_user_data = nullptr; leader_members.clear();
        put(property, "entityId", reinterpret_cast<void*>(553));
    }

    // Direct Talk's immediate task retires before the independent native
    // message coroutine. Exercise that lifetime in each game's shared reader.
    put(procedure, "runAction", nullptr);
    put(observer, "interactiveTargetEntity", nullptr);
    put(interpreter, "isFieldScript", reinterpret_cast<void*>(1));
    put(interpreter, "working", nullptr);
    current_map = 3;
    id.value = L"MSG_DIRECT_TALK";
    texture.value = L"sactx-128x64-Uncompressed-MO_FF1_N101_C00-cd76ed62";
    for (int number = 1; number <= 6; ++number) {
        current_game = static_cast<game::Id>(number);
        require(read() && spoken == L"Field appearance mo_ff1_n101_c00",
                "the exact visible direct speaker survives action retirement across all six titles");
    }
    put(interpreter, "working", reinterpret_cast<void*>(1));
    require(!read(), "a running field script cannot borrow a direct speaker after action retirement");

    std::ifstream appearances("data/ff4/appearances.json", std::ios::binary);
    const std::string bytes{std::istreambuf_iterator<char>(appearances), {}};
    require(json::parse(bytes, fixture_appearances), "load the shipped FFIV speaker and costume catalog");
    current_game = game::Id::FF4;
    current_map = 117;
    put(interpreter, "working", nullptr);
    id.value = L"N122_C02_117_01_01";
    texture.value = L"sactx-128x64-Uncompressed-MO_FF4_N122_C02-7b58a04e";
    require(read() && spoken == L"Field appearance mo_ff4_n122_c02", "the logged direct Mini Red page has its red costume");

    put(interpreter, "working", reinterpret_cast<void*>(1));
    battle_script.value = L"sc_e_0105";
    put(property, "entityId", reinterpret_cast<void*>(3));
    texture.value = L"sactx-128x64-Uncompressed-MO_FF4_N122_C01-7f64a408";
    for (const auto* page : {L"E0105_00_117_a_01", L"E0105_00_117_a_02", L"N122_C01_117_02_01"}) {
        id.value = page;
        require(read() && spoken == L"Field appearance mo_ff4_n122_c01", "Mini Blue owns each verified spoken exchange");
    }
    id.value = L"E0105_00_117_a_03";
    require(!read(), "the item award is not an NPC speech page");

    current_map = 21;
    battle_script.value = L"sc_e_0108";
    put(property, "entityId", reinterpret_cast<void*>(6));
    texture.value = L"sactx-128x64-Uncompressed-MO_FF4_N006_C02-12345678";
    id.value = L"E0108_00_021_a_01";
    renderer.visible = false;
    require(!read(), "the king's voice cannot describe him before he appears");
    renderer.visible = true;
    id.value = L"E0108_00_021_a_02";
    require(!read(), "Cecil's response cannot borrow the king's costume");
    id.value = L"E0108_00_021_a_03";
    require(read() && spoken == L"Field appearance mo_ff4_n006_c02", "the revealed king has an on-demand description");
    current_map = 100;
    battle_script.value = L"sc_e_0038";
    id.value = L"E0038_00_100_a_01";
    put(property, "entityId", reinterpret_cast<void*>(18));
    texture.value = L"sactx-64x64-Uncompressed-MO_FF4_P007_C00-12345678";
    require(read() && spoken == L"Field appearance mo_ff4_p007_c00",
            "the shipped stationary speaker binding describes Edward during dialogue");
    renderer.visible = false;
    require(!read(), "a named but hidden stationary speaker stays silent");

    std::ifstream ff5_appearances("data/ff5/appearances.json", std::ios::binary);
    const std::string ff5_bytes{std::istreambuf_iterator<char>(ff5_appearances), {}};
    require(json::parse(ff5_bytes, fixture_appearances), "load the shipped FFV party speaker bindings");
    current_game = game::Id::FF5;
    current_map = 320;
    battle_script.value = L"sc_e_0372_6";
    id.value = L"E0372_05_320_a_03";
    put(property, "entityId", reinterpret_cast<void*>(58));
    texture.value = L"sactx-64x64-Uncompressed-MO_FF5_N101_C01-12345678";
    renderer.visible = true;
    require(read() && spoken == L"Field appearance mo_ff5_n101_c01",
            "the wind drake release page describes the drawn front soldier's red armor");
    put(property, "entityId", reinterpret_cast<void*>(57));
    require(!read(), "a soldier in the rear rank does not replace the foreground speaker");
    current_map = 167;
    battle_script.value = L"sc_e_0096_2";
    id.value = L"E0096_02_167_a_01";
    put(property, "entityId", reinterpret_cast<void*>(43));
    require(read() && spoken == L"Field appearance mo_ff5_n101_c01",
            "the reported Castle Bal soldier page points to its red-armored speaker");

    current_map = 136;
    battle_script.value = L"sc_e_0096";
    id.value = L"E0096_00_136_a_01";
    put(property, "entityId", reinterpret_cast<void*>(37));
    texture.value = L"sactx-64x64-Uncompressed-MO_FF5_N119_C00-12345678";
    require(read() && spoken == L"Field appearance mo_ff5_n119_c00",
            "the exact tree-house dialogue page describes its visible moogle");

    current_map = 582;
    battle_script.value = L"sc_e_0100_2";
    id.value = L"E0100_02_580_a_07";
    put(property, "entityId", reinterpret_cast<void*>(2));
    texture.value = L"sactx-64x64-Uncompressed-MO_FF5_N022_C00-12345678";
    require(read() && spoken == L"Field appearance mo_ff5_n022_c00",
            "Kelger's warning reads the visible flashback sprite despite the alternate native spelling");
    put(property, "entityId", reinterpret_cast<void*>(4));
    require(!read(), "the other Dawn Warrior does not inherit Kelger's page");
    put(property, "entityId", reinterpret_cast<void*>(2));
    renderer.visible = false;
    require(!read(), "Kelger must be on screen for his sprite description");
    renderer.visible = false;
    current_map = 251;
    battle_script.value = L"sc_e_0053_1";
    id.value = L"E0053_01_251_a_02";
    Node player_actor, player_renderer, player_sprite, player_texture;
    Node puppet, puppet_renderer, puppet_sprite, puppet_texture;
    player_actor.type = "FieldSpriteEntity";
    puppet.type = "FieldNonPlayer";
    put(player_actor, "spriteRenderer", &player_renderer);
    put(puppet, "spriteRenderer", &puppet_renderer);
    player_renderer.fields.back() = &player_sprite;
    puppet_renderer.fields.back() = &puppet_sprite;
    player_sprite.fields.back() = &player_texture;
    puppet_sprite.fields.back() = &puppet_texture;
    player_texture.value = L"sactx-64x64-Uncompressed-MO_FF5_P001_C00-12345678";
    puppet_texture.value = L"sactx-64x64-Uncompressed-MO_FF5_P002_C00-12345678";
    std::vector<void*> party{&puppet};
    std::map<int, void*> residents;
    put(controller, "player", &player_actor);
    put(controller, "residentPartyEntityList", &party);
    put(controller, "residentCharaEntityList", &residents);
    actor_reads = 0;
    require(read() && spoken == L"Field appearance mo_ff5_p002_c00" && actor_reads == 1,
            "the screenshot's Lenna page selects her drawn party puppet instead of the player");
    puppet_renderer.visible = false;
    require(!read(), "the other visible party member cannot substitute for hidden Lenna");
    puppet_renderer.visible = true;
    party.assign(6, &puppet);
    actor_reads = 0;
    require(!read() && !actor_reads, "an oversized party pool never fans out into a sprite scan");
    residents[2] = &puppet;
    require(read() && spoken == L"Field appearance mo_ff5_p002_c00",
            "a drawn named character in the resident cutscene pool qualifies");
    puppet_texture.value = L"sactx-64x64-Uncompressed-MO_FF5_P004_C00-12345678";
    require(!read(), "a character-keyed slot still needs the speaker's actual rendered costume");

    current_map = 93;
    battle_script.value = L"sc_e_0052_1";
    id.value = L"E0052_00_093_a_16";
    require(read() && spoken == L"Field appearance mo_ff5_p001_c00",
            "the logged Bartz dialogue describes the drawn player using the native tag");
    residents.clear();
    residents[6] = &player_actor;
    put(controller, "player", nullptr);
    require(read(), "Bartz's alternate native actor identity has the same exact field art");
    put(interpreter, "isFieldScript", nullptr);
    require(!read(), "party dialogue rejects a visible page without an active field script");
    put(interpreter, "isFieldScript", reinterpret_cast<void*>(1));
    transition = true;
    require(!read(), "party dialogue stays quiet during a native transition");
    transition = false;
    id.value = L"E0052_00_093_a_15";
    put(property, "entityId", reinterpret_cast<void*>(3));
    renderer.visible = true;
    texture.value = L"sactx-64x64-Uncompressed-MO_FF5_N016_C00-12345678";
    require(read() && spoken == L"Field appearance mo_ff5_n016_c00",
            "the adjacent Cid page keeps its exact existing NPC description");

    const auto load_party_page = [&](game::Id title, int map, const wchar_t* script_name, const wchar_t* page) {
        current_game = title;
        current_map = map;
        battle_script.value = script_name;
        id.value = page;
        std::ifstream file("data/ff" + std::to_string(static_cast<int>(title)) + "/appearances.json", std::ios::binary);
        require(json::parse(std::string(std::istreambuf_iterator<char>(file), {}), fixture_appearances),
                "load the shipped speaker catalog for this title");
    };
    {
        Node other_property, other_renderer, other_sprite, other_texture;
        other_property.type = "PropertyTalk";
        put(actor2, "Property", &other_property);
        put(actor2, "spriteRenderer", &other_renderer);
        other_renderer.fields.back() = &other_sprite;
        other_sprite.fields.back() = &other_texture;
        load_party_page(game::Id::FF2, 328, L"sc_e_0040_1", L"E0040_00_328_a_09");
        put(property, "entityId", reinterpret_cast<void*>(8));
        put(other_property, "entityId", reinterpret_cast<void*>(9));
        renderer.visible = true;
        texture.value = L"sactx-64x64-Uncompressed-MO_FF2_N010_C00-12345678";
        other_texture.value = texture.value;
        actors = {&actor, &actor2};
        require(read() && spoken == L"Field appearance mo_ff2_n010_c00",
                "visible identical Fynn soldiers share their exact generic line's sprite description");
        other_renderer.visible = false;
        require(!read(), "a partly hidden generic cast cannot identify the speaker's visible art");
        other_renderer.visible = true;
        other_texture.value = L"sactx-64x64-Uncompressed-MO_FF2_N016_C00-12345678";
        require(!read(), "a changed costume cannot claim the original shared uniform");
        other_texture.value = texture.value;
        put(other_property, "entityId", reinterpret_cast<void*>(8));
        require(!read(), "a duplicate actor ID cannot stand in for the other candidate");

        load_party_page(game::Id::FF1, 3, L"sc_npc_20011_12", L"MSG_KON_CAS_17");
        put(observer, "interactiveTargetEntity", nullptr);
        put(property, "entityId", reinterpret_cast<void*>(9));
        put(other_property, "entityId", reinterpret_cast<void*>(12));
        texture.value = L"sactx-64x64-Uncompressed-MO_FF1_N010_C00-12345678";
        other_texture.value = texture.value;
        other_renderer.visible = false;
        require(read() && spoken == L"Field appearance mo_ff1_n010_c00",
                "the Cornelia audience describes the sole drawn placement for the king");
        renderer.visible = false;
        other_renderer.visible = true;
        require(read(), "the king's other story placement owns the same native dialogue");
        renderer.visible = true;
        require(!read(), "two matching placements without a known interaction target are ambiguous");
        put(observer, "interactiveTargetEntity", &actor2);
        actor_reads = 0;
        require(read() && actor_reads == 0, "the drawn interaction target directly resolves a shared conversation");

        load_party_page(game::Id::FF6, 32, L"sc_npc_20051_11_1", L"E1058_00_032_a_01");
        put(observer, "interactiveTargetEntity", nullptr);
        put(property, "entityId", nullptr);
        put(property, "scriptId", reinterpret_cast<void*>(6019));
        put(other_property, "entityId", nullptr);
        put(other_property, "scriptId", reinterpret_cast<void*>(6020));
        texture.value = L"sactx-64x64-Uncompressed-MO_FF6_N014_C00-12345678";
        other_texture.value = texture.value;
        require(read() && spoken == L"Field appearance mo_ff6_n014_c00",
                "the Figaro shopkeeper with entity ID zero can be described by its native talk script");
        renderer.visible = false;
        require(!read(), "the other visible merchant in the same costume cannot claim the hidden shopkeeper's page");
        renderer.visible = true;
        put(property, "scriptId", nullptr);

        load_party_page(game::Id::FF4, 7, L"sc_e_0034_2", L"E0034_02_007_a_14");
        put(property, "entityId", reinterpret_cast<void*>(23));
        put(other_property, "entityId", reinterpret_cast<void*>(24));
        texture.value = L"sactx-64x64-Uncompressed-MO_FF4_P009_C00-12345678";
        other_texture.value = L"sactx-64x64-Uncompressed-MO_FF4_P010_C00-12345678";
        actor_reads = 0;
        require(read() && actor_reads == 2 &&
                    spoken == L"Field appearance mo_ff4_p009_c00 Field appearance mo_ff4_p010_c00",
                "the twins' joint spell page describes both visible costumes in one request");
        other_renderer.visible = false;
        require(!read(), "the joint caption cannot be attributed to one drawn twin alone");

        load_party_page(game::Id::FF6, 21, L"sc_npc_20050_2", L"N001_C00_021_02_01");
        put(property, "entityId", reinterpret_cast<void*>(297));
        put(other_property, "entityId", reinterpret_cast<void*>(549));
        texture.value = L"sactx-64x64-Uncompressed-MO_FF6_N001_C00-12345678";
        other_texture.value = texture.value;
        require(read() && spoken == L"Field appearance mo_ff6_n001_c00",
                "the unnamed Figaro soldier's native talk page describes the active costume");
        put(property, "entityId", reinterpret_cast<void*>(300));
        require(!read(), "a different guard in the same uniform cannot claim the unnamed speaker page");
        put(actor2, "Property", nullptr);
        put(actor2, "spriteRenderer", nullptr);
    }
    {
        load_party_page(game::Id::FF6, 75, L"sc_e_0110_1", L"E0110_00_075_a_02");
        constexpr std::array troop_ids{37, 38, 39, 40, 41, 42, 43, 44, 66, 67, 68};
        std::array<Node, troop_ids.size()> troop, properties;
        texture.value = L"sactx-64x64-Uncompressed-MO_FF6_P021-12345678";
        renderer.visible = true;
        actors.assign(66, nullptr);
        for (size_t i = 0; i < troop.size(); ++i) {
            troop[i].type = "FieldNonPlayer";
            properties[i].type = "PropertyTalk";
            put(properties[i], "entityId", reinterpret_cast<void*>(static_cast<uintptr_t>(troop_ids[i])));
            put(troop[i], "Property", &properties[i]);
            put(troop[i], "spriteRenderer", &renderer);
            actors.push_back(&troop[i]);
        }
        require(read() && spoken == L"Field appearance mo_ff6_p021",
                "the FFVI retreat describes the drawn Imperial uniform across its entire staged troop");
        actors.pop_back();
        require(!read(), "a partially drawn troop cannot claim the shared speaker line");
        actors.push_back(&troop.back());
        actors.resize(513, nullptr);
        actor_reads = 0;
        require(!read() && actor_reads == 0, "an oversized actor list is rejected before inspecting it");
    }
    actors.clear();
    residents.clear();
    party = {&puppet};
    put(controller, "player", &player_actor);
    load_party_page(game::Id::FF6, 160, L"sc_e_0407", L"E0407_00_160_a_01");
    player_texture.value = L"sactx-64x64-Uncompressed-MO_FF6_N050_C00-12345678";
    require(read() && spoken == L"Field appearance mo_ff6_n050_c00",
            "Maduin's flashback dialogue describes the puppet drawn as the player");
    player_renderer.visible = false;
    require(!read(), "the flashback player sprite must actually be visible");
    player_renderer.visible = true;
    load_party_page(game::Id::FF2, 43, L"sc_e_0089_2", L"E0089_02_043_a_17");
    player_texture.value = L"sactx-64x64-Uncompressed-MO_FF2_P001_C00-12345678";
    require(read() && spoken == L"Field appearance mo_ff2_p001_c00", "FFII logged Firion line describes the visible party speaker");

    load_party_page(game::Id::FF3, 27, L"sc_e_0017", L"E0017_00_027_a_02");
    put(controller, "companionPuppetEntity", &puppet);
    puppet_texture.value = L"sactx-64x64-Uncompressed-MO_FF3_N001_C00-12345678";
    require(read() && spoken == L"Field appearance mo_ff3_n001_c00", "FFIII Sara can speak from the native companion puppet");
    put(controller, "companionPuppetEntity", nullptr);
    put(controller, "companionEntity", &puppet);
    require(read(), "FFIII Sara can also speak while the ordinary companion is drawn");
    puppet_renderer.visible = false;
    require(!read(), "FFIII companion still requires a printed sprite");
    puppet_renderer.visible = true;

    load_party_page(game::Id::FF4, 329, L"sc_e_0074_19", L"E0074_19_329_a_14");
    player_texture.value = L"sactx-64x64-Uncompressed-MO_FF4_P013_C00-12345678";
    require(read() && spoken == L"Field appearance mo_ff4_p013_c00", "FFIV logged ending Cecil line chooses his drawn paladin art");
    puppet_texture.value = L"sactx-64x64-Uncompressed-MO_FF4_P001_C00-12345678";
    require(!read(), "two conflicting FFIV costumes without identity ownership cannot be assigned by proximity");
    residents[13] = &player_actor;
    require(read() && spoken == L"Field appearance mo_ff4_p013_c00", "a keyed FFIV actor takes precedence over a different costume");
    residents.clear();
    current_map = 342;
    battle_script.value = L"sc_e_0001_1";
    id.value = L"E0001_01_342_a_02";
    player_renderer.visible = false;
    require(read() && spoken == L"Field appearance mo_ff4_p001_c00", "FFIV opening Cecil line reads the drawn dark knight art");
    player_renderer.visible = true;

    load_party_page(game::Id::FF6, 318, L"sc_e_0018_2", L"E0018_02_318_a_02");
    player_texture.value = L"sactx-64x64-Uncompressed-MO_FF6_P005-12345678";
    puppet_texture.value = L"sactx-64x64-Uncompressed-MO_FF6_P002-12345678";
    require(read() && spoken == L"Field appearance mo_ff6_p002", "FFVI logged Locke line selects his staged puppet");

    struct CampSpeaker {
        int map;
        const wchar_t* script;
        const wchar_t* page;
        int entity;
        const wchar_t* atlas;
        const wchar_t* description;
    };
    constexpr CampSpeaker camp_speakers[] = {
        {350, L"sc_e_0099", L"E0099_00_350_a_10", 18, L"MO_FF6_P018", L"mo_ff6_p018"},
        {350, L"sc_e_0114", L"E0114_00_350_a_01", 27, L"MO_FF6_P021", L"mo_ff6_p021"},
        {350, L"sc_e_0114", L"E0114_00_350_a_10", 28, L"MO_FF6_P021", L"mo_ff6_p021"},
        {350, L"sc_e_0115", L"E0115_00_350_a_07", 30, L"MO_FF6_P018", L"mo_ff6_p018"},
        {350, L"sc_e_0115", L"E0115_00_350_a_08", 32, L"MO_FF6_P021", L"mo_ff6_p021"},
        {350, L"sc_e_0117_1", L"E0117_01_350_a_01", 30, L"MO_FF6_P018", L"mo_ff6_p018"},
        {350, L"sc_e_0118_1", L"E0118_00_350_a_02", 30, L"MO_FF6_P018", L"mo_ff6_p018"},
        {180, L"sc_e_0551_1", L"E0551_01_180_a_16", 84, L"MO_FF6_P018", L"mo_ff6_p018"},
        {403, L"sc_e_0402", L"E0402_00_403_a_11", 8, L"MO_FF6_P018", L"mo_ff6_p018"},
        {431, L"sc_e_0594", L"E0594_00_431_a_08", 56, L"MO_FF6_P018", L"mo_ff6_p018"},
        {75, L"sc_e_0118_2", L"E0118_01_075_a_04", 71, L"MO_FF6_N078_C01", L"mo_ff6_n078_c01"},
        {76, L"sc_e_0099_2", L"E0099_02_076_a_01", 28, L"MO_FF6_N078_C01", L"mo_ff6_n078_c01"},
        {76, L"sc_e_0099_2", L"E0099_02_076_a_02", 27, L"MO_FF6_N078_C01", L"mo_ff6_n078_c01"},
        {83, L"sc_e_0119_1", L"E0119_01_083_a_12", 2, L"MO_FF6_P023", L"mo_ff6_p023"},
        {83, L"sc_e_0119_1", L"E0118_01_075_a_04", 3, L"MO_FF6_N078_C01", L"mo_ff6_n078_c01"},
        {14, L"sc_e_0249_1", L"E0249_01_014_a_01", 19, L"MO_FF6_N004_C02", L"mo_ff6_n004_c02"},
        {14, L"sc_e_0249_1", L"E0249_01_014_a_02", 20, L"MO_FF6_N035_C00", L"mo_ff6_n035_c00"},
        {14, L"sc_e_0249_1", L"E0249_01_014_a_07", 14, L"MO_FF6_P017", L"mo_ff6_p017"},
        {14, L"sc_e_0249_1", L"E0249_01_014_a_38", 26, L"MO_FF6_N043_C00", L"mo_ff6_n043_c00"},
        {588, L"sc_e_0249_2", L"E0249_02_588_a_05", 1, L"MO_FF6_P018", L"mo_ff6_p018"},
        {19, L"sc_e_0256_2", L"E0256_02_019_a_01", 23, L"MO_FF6_P017", L"mo_ff6_p017"},
        {19, L"sc_e_0256_2", L"E0256_02_019_a_03", 10, L"MO_FF6_P018", L"mo_ff6_p018"},
        {3, L"sc_e_0249_4", L"E0249_04_003_a_03", 196, L"MO_FF6_P007", L"mo_ff6_p007"},
    };
    actors = {&actor};
    for (const auto& speaker : camp_speakers) {
        current_map = speaker.map;
        battle_script.value = speaker.script;
        id.value = speaker.page;
        put(property, "entityId", reinterpret_cast<void*>(static_cast<intptr_t>(speaker.entity)));
        texture.value = std::wstring(L"sactx-64x64-Uncompressed-") + speaker.atlas + L"-12345678";
        renderer.visible = true;
        require(read() && spoken == std::wstring(L"Field appearance ") + speaker.description,
                "FFVI camp, Doma and Narshe pages describe their drawn speaker");
        renderer.visible = false;
        require(!read(), "a hidden camp, Doma or Narshe speaker stays silent");
    }
    renderer.visible = true;
    current_map = 83;
    id.value = L"E0118_01_075_a_04";
    put(property, "entityId", reinterpret_cast<void*>(3));
    texture.value = L"sactx-64x64-Uncompressed-MO_FF6_N078_C01-12345678";
    battle_script.value = L"sc_e_0118_2";
    require(!read(), "the shared sentry line needs the active script's exact binding");
    current_map = 350;
    battle_script.value = L"sc_e_0115";
    script.value = battle_script.value;
    id.value = L"E0115_00_350_a_01";
    put(property, "entityId", reinterpret_cast<void*>(30));
    texture.value = L"sactx-512x256-Uncompressed-MO_FF6_P018-c98fb917";
    put(interpreter, "working", nullptr);
    require(read() && spoken == L"Field appearance mo_ff6_p018",
            "the visible field page remains bound when the native script action still owns it");
    put(interpreter, "working", reinterpret_cast<void*>(1));
    script.value = L"sc_e_0114";
    action.type = "EventAction";
    require(read() && spoken == L"Field appearance mo_ff6_p018",
            "the active interpreter owns Kefka's page through an action handoff");
    put(controller, "eventHandle", nullptr);
    require(read(), "an exact interpreter, page, map and live speaker survive release of the event action");
    battle_script.value = L"sc_e_0114";
    require(!read(), "a visible Kefka sprite alone cannot claim a page owned by another script");
    put(controller, "eventHandle", &procedure);
    action.type = "EventActionScript";
    actors.clear();

    {
        current_map = 588;
        battle_script.value = L"sc_e_0249_2";
        constexpr std::array soldier_ids{2, 4, 5, 6};
        std::array<Node,4> soldiers, properties, renderers, sprites, textures;
        for (size_t n = 0; n < soldier_ids.size(); ++n) {
            soldiers[n].type = actor.type;
            properties[n].type = property.type;
            put(soldiers[n], "Property", &properties[n]);
            put(soldiers[n], "spriteRenderer", &renderers[n]);
            put(properties[n], "entityId", reinterpret_cast<void*>(static_cast<intptr_t>(soldier_ids[n])));
            renderers[n].fields.back() = &sprites[n];
            sprites[n].fields.back() = &textures[n];
            textures[n].value = L"sactx-64x64-Uncompressed-MO_FF6_P021-12345678";
            actors.push_back(&soldiers[n]);
        }
        for (const auto* page : {L"E0249_02_588_a_02", L"E0249_02_588_a_04"}) {
            id.value = page;
            require(read() && spoken == L"Field appearance mo_ff6_p021",
                    "the visible uniformed soldiers can describe their shared dialogue costume");
        }
        renderers[0].visible = false;
        require(!read(), "a hidden soldier cannot stand in for the active page's possible speaker");
        actors.clear();
    }

    constexpr CampSpeaker train_and_camp_actors[] = {
        {350, L"sc_e_0124", L"E0124_00_350_a_01", 95, L"MO_FF6_P003", L"mo_ff6_p003"},
        {350, L"sc_e_0126", L"E0124_00_350_a_01", 302, L"MO_FF6_P003", L"mo_ff6_p003"},
        {350, L"sc_e_0128_1", L"E0128_01_350_a_02", 298, L"MO_FF6_P006", L"mo_ff6_p006"},
        {350, L"sc_e_0128_1", L"E0128_01_350_a_03", 299, L"MO_FF6_P003", L"mo_ff6_p003"},
        {624, L"sc_e_0187", L"E0187_00_356_a_02", 81, L"MO_FF6_P006", L"mo_ff6_p006"},
        {365, L"sc_e_0202", L"E0202_00_365_a_02", 1, L"MO_FF6_N032_C00", L"mo_ff6_n032_c00"},
        {365, L"sc_e_0202_1", L"E0202_02_365_a_03", 1, L"MO_FF6_N032_C00", L"mo_ff6_n032_c00"},
        {372, L"sc_e_0214_4", L"E0214_03_372_a_07", 122, L"MO_FF6_P003", L"mo_ff6_p003"},
        {372, L"sc_e_0214_4", L"E0214_03_372_a_09", 13, L"MO_FF6_N003_C05", L"mo_ff6_n003_c05"},
        {372, L"sc_e_0214_4", L"E0214_03_372_a_10", 14, L"MO_FF6_N006_C00", L"mo_ff6_n006_c00"},
        {372, L"sc_e_0215", L"E0215_00_372_a_01", 1, L"MO_FF6_P003", L"mo_ff6_p003"},
        {574, L"sc_e_0239_b", L"E0239_00_001_b_28", 3, L"MO_FF6_P006", L"mo_ff6_p006"},
        {574, L"sc_e_0239_b", L"E0239_00_001_b_29", 2, L"MO_FF6_P012", L"mo_ff6_p012"},
        {378, L"sc_e_0246", L"E0246_00_378_a_04", 16, L"MO_FF6_P006", L"mo_ff6_p006"},
        {323, L"sc_e_0011", L"E0011_00_323_a_01", 12, L"MO_FF6_N043_C00", L"mo_ff6_n043_c00"},
        {431, L"sc_e_0594", L"E0594_00_431_a_01", 55, L"MO_FF6_N025_C00", L"mo_ff6_n025_c00"},
        {431, L"sc_e_0594", L"E0594_00_431_a_08", 56, L"MO_FF6_P018", L"mo_ff6_p018"},
        {431, L"sc_e_0594_1", L"E0594_02_431_a_01", 55, L"MO_FF6_N025_C00", L"mo_ff6_n025_c00"},
        {641, L"sc_e_0594_b", L"E0594_01_431_b_07", 2, L"MO_FF6_N025_C00", L"mo_ff6_n025_c00"},
    };
    Node unrelated;
    for (const auto& speaker : train_and_camp_actors) {
        current_map = speaker.map;
        battle_script.value = speaker.script;
        id.value = speaker.page;
        actors.assign(speaker.map == 350 ? 276 : speaker.map == 624 ? 96 : 2, &unrelated);
        actors.push_back(&actor);
        put(property, "entityId", reinterpret_cast<void*>(static_cast<intptr_t>(speaker.entity)));
        texture.value = std::wstring(L"sactx-64x64-Uncompressed-") + speaker.atlas + L"-12345678";
        renderer.visible = true;
        require(read() && spoken == std::wstring(L"Field appearance ") + speaker.description,
                "placed actor bindings find their drawn costumes on the native map ID");
        renderer.visible = false;
        require(!read(), "undrawn scripted speakers give no description");
    }
    current_map = 365;
    battle_script.value = L"sc_e_0202";
    id.value = L"E0202_00_365_a_01";
    renderer.visible = true;
    put(property, "entityId", reinterpret_cast<void*>(1));
    require(!read(), "Siegfried's initial offscreen voice does not claim an appearance");
    actors.clear();

    current_map = 370;
    battle_script.value = L"sc_e_0214_3";
    id.value = L"E0214_02_999_a_01";
    player_texture.value = L"sactx-64x64-Uncompressed-MO_FF6_P006-12345678";
    puppet_texture.value = L"sactx-64x64-Uncompressed-MO_FF6_P003-12345678";
    party = {&player_actor};
    staged_slots = {&puppet};
    resident_slots[3] = 0;
    require(read() && spoken == L"Field appearance mo_ff6_p003",
            "the native FFVI mapped party slot supplies the visible Cyan puppet");
    puppet_renderer.visible = false;
    require(!read(), "a visible Sabin does not replace Cyan while Cyan's puppet is hidden");
    puppet_renderer.visible = true;
    resident_slots.clear();
    party = {&puppet};

    current_map = 20;
    battle_script.value = L"sc_e_0438_2";
    id.value = L"E0438_02_020_a_01";
    player_texture.value = puppet_texture.value = L"sactx-64x64-Uncompressed-MO_FF6_P011-12345678";
    staged_slots = party;
    require(!read(), "a failed FFVI identity lookup cannot substitute another actor with Mog's art");
    resident_slots[11] = 0;
    require(read() && spoken == L"Field appearance mo_ff6_p011", "a verified FFVI party slot may describe shared art");
    puppet_renderer.visible = false;
    require(!read(), "FFVI stays quiet when the exact Mog is hidden beside an identical visible sprite");

    current_map = 631;
    battle_script.value = L"sc_e_0594_2";
    id.value = L"E0594_02_431_a_09";
    player_texture.value = L"sactx-64x64-Uncompressed-MO_FF6_P007-12345678";
    puppet_texture.value = L"sactx-64x64-Uncompressed-MO_FF6_P006-12345678";
    party = {&player_actor};
    staged_slots = {&puppet};
    puppet_renderer.visible = true;
    require(read() && spoken == L"Field appearance mo_ff6_p006",
            "the unnamed escape speaker uses the exact staged party slot");
    puppet_renderer.visible = false;
    require(!read(), "a different visible party actor cannot stand in for the hidden speaker");

    check_effect_cues();
    std::puts("Dialogue appearance checks passed");
}
