#include "field_internal.h"
#include "field_api.h"
#include "object_cache.h"
#include "../battle/battle.h"
#include "../core.h"
#include "../dialogue/dialogue.h"
#include "../displayed_ui.h"
#include "../fieldnav/map_transition.h"
#include "../frame.h"
#include "../modtext.h"
#include "../say.h"
#include "../ui/preferences.h"
#include <algorithm>
#include <array>
#include <limits>
#include <span>
#include "../text.h"

namespace ffpr::dialogue {
namespace {
namespace r = ::field::r;

ref::Class kManager{"Last.Message", "MessageWindowManager"};
ref::Field fFieldWindow{kManager, "fieldWindowController"};
ref::Field fBattleWindow{kManager, "battleWindowController"};
ref::Field fOperaWindow{kManager, "operaWindowController"};
ref::Field fCurrentWindow{kManager, "currentWindowController"};
ref::Class kWindow{"Last.Message", "MessageWindowController"};
ref::Field fView{kWindow, "view"};
ref::Class kView{"Last.Message", "MessageWindowView"};
ref::Field fMessageText{kView, "messageText"};
ref::Class kClient{"Last.Management", "MessageWindowClient"};
ref::Method mClient{kClient, "Instance", 0};
ref::Field fMessageId{kClient, "<CurrentMessageId>k__BackingField"};
ref::Class kInterpreter{"Last.Interpreter", "Integrator"};
ref::Field fActiveScript{kInterpreter, "<scriptName>k__BackingField"};
ref::Field fRunningFieldScript{kInterpreter, "isFieldScript"};
ref::Field fScriptWorking{kInterpreter, "working"};
ref::Class kFadeMessageClient{"Last.Management", "FadeMessageClient", game::kFF3};
ref::Method mFadeMessageClient{kFadeMessageClient, "Instance", 0};
ref::Field fFadeMessageId{kFadeMessageClient, "<CurrentMessageId>k__BackingField"};

ref::Field fEventOwner{r::kFieldController, "eventHandle"};
ref::Class kEventProcedure{"Last.Map", "EventProcedure"};
ref::Field fRunAction{kEventProcedure, "runAction"};
ref::Class kEventAction{"Last.Map", "EventAction"};
ref::Class kScriptAction{"Last.Map", "EventActionScript"};
ref::Field fScriptName{kScriptAction, "scriptName"};
ref::Field fObserver{r::kFieldController, "interactiveTargetObserver"};
ref::Class kObserver{"Last.Map", "InteractiveTargetObserver"};
ref::Field fTarget{kObserver, "interactiveTargetEntity"};
ref::Field fDialoguePlayer{r::kFieldController, "player"};
ref::Field fPartyPuppets{r::kFieldController, "residentPartyEntityList"};
ref::Field fCharacterPuppets{r::kFieldController, "residentCharaEntityList"};
ref::Class kCompanionController{"Last.Map", "FieldController", game::kFF3};
ref::Field fDialogueCompanion{kCompanionController, "companionEntity"};
ref::Field fCompanionPuppet{kCompanionController, "companionPuppetEntity"};
ref::Class kSharedArtController{"Last.Map", "FieldController", game::kFF6};
ref::Method mResidentSlot{kSharedArtController, "GetResidentPartyEntityId", 1};
ref::Method mPartyPuppet{kSharedArtController, "GetPartyPuppetEntity", 1};
ref::Class kLeaderSaveManager{"Last.Map", "SaveMapManager", game::kFF6};
ref::Method mLeaderSaveManager{kLeaderSaveManager, "get_Instance", 0};
ref::Field fLeaderSaveData{kLeaderSaveManager, "<SaveData>k__BackingField"};
ref::Class kLeaderSaveData{"Last.Map", "SaveMapData", game::kFF6};
ref::Field fPlayableCorps{kLeaderSaveData, "playableCharacterCorpsId"};
ref::Class kLeaderUserData{"Last.Management", "UserDataManager", game::kFF6};
ref::Method mLeaderUserData{kLeaderUserData, "Instance", 0};
ref::Method mLeaderMember{kLeaderUserData, "GetMemberData", 1};
ref::Class kLeaderCharacter{"Last.Data.User", "OwnedCharacterData", game::kFF6};
ref::Method mLeaderName{kLeaderCharacter, "get_Name", 0};

ref::Class kSpriteEntity{"Last.Entity.Field", "FieldSpriteEntity"};
ref::Field fRenderer{kSpriteEntity, "spriteRenderer"};
ref::Class kRenderer{"UnityEngine", "SpriteRenderer"};
ref::Method mSprite{kRenderer, "get_sprite", 0};
ref::Class kSprite{"UnityEngine", "Sprite"};
ref::Method mTexture{kSprite, "get_texture", 0};

std::wstring field_message_key(bool battle_windows = false)
{
    auto* manager = ref::instance(kManager);
    auto* window = ref::rd<void*>(manager, fCurrentWindow);
    if (!window || (window != ref::rd<void*>(manager, fFieldWindow) &&
        (!battle_windows || window != ref::rd<void*>(manager, fBattleWindow))) ||
        !displayed::visible(ref::rd<void*>(ref::rd<void*>(window, fView), fMessageText))) return {};
    // The six installed SetContent implementations have one native caller.
    // MessageWindowClient.Play records the corresponding ID before setting content.
    auto* client = ref::call_static<void*>(mClient);
    return ref::rd_str_bounded(client, fMessageId, 96);
}

std::wstring active_field_script()
{
    auto* interpreter = ref::instance(kInterpreter);
    return ref::rd<bool>(interpreter, fScriptWorking) && ref::rd<bool>(interpreter, fRunningFieldScript)
        ? ref::rd_str_bounded(interpreter, fActiveScript, 48) : std::wstring{};
}

bool is_verified_leader_page(std::wstring_view message)
{
    // These unnamed pages take the leader's branch in Zozo. The second
    // has a separate, already named Gau line in the original script.
    return game::is(game::Id::FF6) && ::field::current_map_id() == 395 &&
           (message == L"E0302_00_395_a_13" || message == L"E0302_00_395_a_17") &&
           active_field_script() == L"sc_e_0302";
}

bool matches_direct_talk(void* actor, const std::wstring& message)
{
    if (!r::kFieldNonPlayer.is(actor) || !::field::live_entity(actor)) return false;
    auto* property = ::field::entity_property(actor);
    return r::kPropertyTalk.is(property) && r::fEventScriptId &&
           ref::rd<int>(property, r::fEventScriptId) == 0 &&
           ref::rd_str_bounded(property, r::fTalkMessageKey, 96) == message &&
           displayed::renderer_visible(ref::rd<void*>(actor, fRenderer));
}

void* unique_actor(void* controller, const auto& matches, int max_actors = 64)
{
    auto* actors = ref::rd<void*>(controller, r::fEntityList);
    const int count = unity::list_count(actors);
    if (count < 1 || count > max_actors) return nullptr;
    void* result = nullptr;
    for (int i = 0; i < count; ++i) {
        auto* actor = unity::list_at(actors, i);
        if (!matches(actor)) continue;
        if (result && result != actor) return nullptr;
        result = actor;
    }
    return result;
}

void* placed_actor(void* controller, int entity, int max_actors = 64)
{
    return unique_actor(controller, [&](void* candidate) {
        return kSpriteEntity.is(candidate) &&
               ref::rd<int>(::field::entity_property(candidate), r::fPropEntityId) == entity &&
               ::field::live_entity(candidate) &&
               displayed::renderer_visible(ref::rd<void*>(candidate, fRenderer));
    }, max_actors);
}

void* direct_talk_actor(void* controller, const std::wstring& message)
{
    auto* target = ref::rd<void*>(ref::rd<void*>(controller, fObserver), fTarget);
    if (matches_direct_talk(target, message)) return target;
    // When the indicator clears, require a unique visible actor with this key.
    return unique_actor(controller, [&](void* actor) { return matches_direct_talk(actor, message); });
}

std::wstring visible_art(void* actor);

int speaker_entity(const json::Value& id)
{
    if (id.type != json::Value::Type::Number ||
        !(id.n >= 1 && id.n <= (std::numeric_limits<int>::max)())) return 0;
    const int entity = static_cast<int>(id.n);
    return entity == id.n ? entity : 0;
}

void* script_owned_speaker(void* controller, const json::Value& row, int script)
{
    const auto* art = row.get(L"art");
    if (!art || !art->is_string() || art->s.empty()) return nullptr;
    // Some NPCs have no positive entity ID, but their actual native Talk
    // property names the script that owns the verified pages.
    const auto matches = [&](void* actor) {
        if (!r::kFieldNonPlayer.is(actor) || !::field::live_entity(actor)) return false;
        auto* property = ::field::entity_property(actor);
        return r::kPropertyTalk.is(property) && ref::rd<int>(property, r::fEventScriptId) == script &&
            displayed::renderer_visible(ref::rd<void*>(actor, fRenderer)) && visible_art(actor) == art->s;
    };
    auto* target = ref::rd<void*>(ref::rd<void*>(controller, fObserver), fTarget);
    return matches(target) ? target : unique_actor(controller, matches);
}

constexpr size_t cast_limit = 11;

void* fully_drawn_cast(void* controller, std::span<const int> entities, const auto& expected_art)
{
    auto* list = ref::rd<void*>(controller, r::fEntityList);
    const int count = unity::list_count(list);
    if (count < 1 || count > (game::is(game::Id::FF6) ? 512 : 64)) return nullptr;
    std::array<void*, cast_limit> drawn{};
    for (int index = 0; index < count; ++index) {
        auto* actor = unity::list_at(list, index);
        if (!kSpriteEntity.is(actor)) continue;
        const int entity = ref::rd<int>(::field::entity_property(actor), r::fPropEntityId);
        if (entity <= 0) continue;
        const auto match = std::ranges::find(entities, entity);
        if (match == entities.end() || !::field::live_entity(actor)) continue;
        const size_t slot = static_cast<size_t>(match - entities.begin());
        if (drawn[slot] || !displayed::renderer_visible(ref::rd<void*>(actor, fRenderer)) ||
            visible_art(actor) != expected_art(slot)) return nullptr;
        drawn[slot] = actor;
    }
    const std::span required(drawn.data(), entities.size());
    return std::ranges::all_of(required, [](void* actor) { return actor != nullptr; }) ? drawn[0] : nullptr;
}

void* matching_cast_actor(void* controller, const json::Value& entry)
{
    // Exact rows fix the atlas as well as the actor. Generic lines can
    // list several speakers who must all be drawn in that same atlas.
    const auto* ids = entry.get(L"actors");
    const auto* art = entry.get(L"art");
    const auto* alternate = entry.get(L"alternate");
    if (!ids || ids->type != json::Value::Type::Array || ids->arr.empty() ||
        ids->arr.size() > cast_limit ||
        !art || !art->is_string() || art->s.empty()) return nullptr;

    std::array<int, cast_limit> entities{};
    for (size_t index = 0; index < ids->arr.size(); ++index) {
        const int entity = speaker_entity(ids->arr[index]);
        if (entity <= 0 || std::ranges::find(entities, entity) != entities.end()) return nullptr;
        entities[index] = entity;
    }

    const int max_actors = game::is(game::Id::FF6) ? 512 : 64;
    if (ids->arr.size() == 1) {
        auto* actor = placed_actor(controller, entities[0], max_actors);
        return actor && visible_art(actor) == art->s ? actor : nullptr;
    }

    if (alternate && alternate->b) {
        // One native conversation can belong to different placements as the
        // story changes. The exact interaction target wins if still drawn.
        const auto matches = [&](void* actor) {
            if (!kSpriteEntity.is(actor)) return false;
            const int entity = ref::rd<int>(::field::entity_property(actor), r::fPropEntityId);
            return entity > 0 && std::ranges::find(entities, entity) != entities.end() &&
                ::field::live_entity(actor) && displayed::renderer_visible(ref::rd<void*>(actor, fRenderer)) &&
                visible_art(actor) == art->s;
        };
        auto* target = ref::rd<void*>(ref::rd<void*>(controller, fObserver), fTarget);
        if (matches(target)) return target;
        return unique_actor(controller, matches, max_actors);
    }

    return fully_drawn_cast(controller, std::span(entities).first(ids->arr.size()),
                           [art](size_t) -> const std::wstring& { return art->s; });
}

const json::Value* speaker_page(int map, const std::wstring& script, const std::wstring& message)
{
    const auto* tables = data::game_json("appearances").get(L"field_dialogue");
    const auto* pages = tables ? tables->get(std::to_wstring(map)) : nullptr;
    const auto* binding = pages ? pages->get(script) : nullptr;
    return binding ? binding->get(message) : nullptr;
}

std::wstring mixed_speaker_description(void* controller, const json::Value& row)
{
    // A joint caption names several drawn characters with distinct art.
    // Attribute the whole caption only after every exact placement matches.
    const auto* cast = row.get(L"group");
    constexpr size_t mixed_limit = 6;
    if (!cast || cast->type != json::Value::Type::Array || cast->arr.size() < 2 ||
        cast->arr.size() > mixed_limit) return {};
    std::array<int, mixed_limit> identities{};
    std::array<const json::Value*, mixed_limit> costumes{};
    for (size_t index = 0; index < cast->arr.size(); ++index) {
        const auto& member = cast->arr[index];
        const auto* id = member.get(L"actor");
        const auto* art = member.get(L"art");
        const int entity = id ? speaker_entity(*id) : 0;
        if (entity <= 0 || !art || !art->is_string() || art->s.empty() ||
            std::ranges::find(identities, entity) != identities.end()) return {};
        identities[index] = entity;
        costumes[index] = art;
    }
    if (!fully_drawn_cast(controller, std::span(identities).first(cast->arr.size()),
                         [&costumes](size_t i) -> const std::wstring& { return costumes[i]->s; })) return {};
    std::wstring text;
    for (size_t index = 0; index < cast->arr.size(); ++index) {
        const auto key = L"Field appearance " + costumes[index]->s;
        if (!modtext::has(key)) return {};
        if (!text.empty()) text += L' ';
        text += T(key);
    }
    return text;
}

void* scripted_talk_actor(void* controller, void* action, const std::wstring& message, std::wstring active = {})
{
    struct Speaker { int map; std::wstring_view script, message; int entity; };
    static constexpr Speaker cornelians[] = {
        {72, L"sc_e_0003", L"MSG_HELPSERA_01", 32},
        {72, L"sc_e_0003", L"MSG_HELPSERA_02", 32},
        {3, L"sc_e_0002", L"MSG_MAP0A01_10", 14},
        {3, L"sc_e_0002_1", L"MSG_EKKEN_02", 12},
        {3, L"sc_e_0004_1", L"MSG_LUTE_02", 7},
        {3, L"sc_e_0004_2", L"MSG_LUTE_01", 7},
        {3, L"sc_e_0004_2", L"MSG_LUTE_02", 7},
        {13, L"sc_e_0009", L"MSG_SHIP_01", 38},
        {13, L"sc_e_0009", L"MSG_PBK_05", 38},
        {13, L"sc_e_0009_2", L"MSG_SHIP_03", 38},
        {33, L"sc_e_0011", L"MSG_ASTOS_01", 105},
        {33, L"sc_e_0011", L"MSG_ASTOS_02", 106},
        {33, L"sc_e_0011", L"MSG_ASTOS_03", 106},
    };
    static constexpr Speaker altair[] = {
        {6, L"sc_e_0001_5", L"E0001_04_006_a_07", 49},
        {6, L"sc_e_0001_5", L"E0001_04_006_e_09", 49},
        {7, L"sc_e_0001_3", L"E0001_03_007_a_01", 14},
        {7, L"sc_e_0001_3", L"E0001_03_007_a_02", 15},
        {7, L"sc_e_0001_3", L"E0001_03_007_a_03", 14},
        {7, L"sc_e_0001_3", L"E0001_03_007_a_04", 15},
        {7, L"sc_e_0001_3", L"E0001_03_007_a_05", 14},
        {13, L"sc_e_0016", L"E0016_00_013_a_01", 9},
        {13, L"sc_e_0016", L"E0016_00_013_a_02", 9},
        {13, L"sc_e_0016", L"E0016_00_013_d_03", 9},
        {13, L"sc_e_0016", L"E0016_00_013_f_04", 9},
        {13, L"sc_e_0016", L"E0016_00_013_f_05", 9},
        {13, L"sc_e_0016", L"E0016_00_013_f_06", 6},
        {13, L"sc_e_0016", L"N022_C00_013_02_01", 6},
        {104, L"sc_e_0016_1", L"N022_C00_013_02_01", 8},
    };
    static constexpr Speaker baron[] = {
        {8, L"sc_e_0001_11", L"E0001_11_008_a_01", 19},
        {8, L"sc_e_0001_11", L"E0001_11_008_a_02", 18},
        {8, L"sc_e_0001_11", L"E0001_11_008_a_03", 19},
        {8, L"sc_e_0001_11", L"E0001_11_008_a_04", 19},
        {8, L"sc_e_0001_11", L"E0001_11_008_a_05", 18},
        {8, L"sc_e_0001_11", L"E0001_11_008_a_08", 19},
        {8, L"sc_e_0001_11", L"E0001_11_008_a_09", 18},
        {8, L"sc_e_0001_11", L"E0001_11_008_a_11", 18},
        {8, L"sc_e_0001_11", L"E0001_11_008_a_12", 19},
    };
    static constexpr Speaker ur[] = {
        {12, L"sc_e_0010", L"E0010_00_020_a_03", 6},
        {12, L"sc_e_0010", L"E0010_00_020_a_04", 6},
        {12, L"sc_e_0010", L"E0010_00_020_a_05", 6},
    };
    static constexpr Speaker tycoon[] = {
        {71, L"sc_e_0001", L"E0001_00_071_a_03", 32},
        {71, L"sc_e_0001", L"E0001_00_071_a_05", 32},
        {71, L"sc_e_0001", L"E0001_00_071_a_07", 32},
    };
    static constexpr Speaker narshe[] = {
        {17, L"sc_e_0093", L"E0093_00_017_a_01", 14},
        {17, L"sc_e_0093", L"E0093_00_017_a_03", 14},
        {17, L"sc_e_0093", L"E0093_00_017_a_05", 14},
        {17, L"sc_e_0093", L"E0093_00_017_a_07", 14},
    };
    std::span<const Speaker> speakers;
    switch (game::current()) {
        case game::Id::FF1: speakers = cornelians; break;
        case game::Id::FF2: speakers = altair; break;
        case game::Id::FF3: speakers = ur; break;
        case game::Id::FF4: speakers = baron; break;
        case game::Id::FF5: speakers = tycoon; break;
        case game::Id::FF6: speakers = narshe; break;
        default: return nullptr;
    }
    // Authored action cues and fixed opening scenes belong to the exact
    // native event action. Catalogue continuations use the interpreter below.
    const auto script = kScriptAction.is(action)
        ? ref::rd_str_bounded(action, fScriptName, 48) : active;
    const auto map = ::field::current_map_id();
    const auto speaker = std::find_if(speakers.begin(), speakers.end(), [&](const Speaker& row) {
        return row.map == map && row.script == script && row.message == message;
    });
    if (speaker != speakers.end()) return placed_actor(controller, speaker->entity);

    // A continuation takes precedence over the initiating EventActionScript.
    // When the interpreter is inactive, that action can still own a visible
    // page. Both identities must match the exact map, page and drawn actor.
    if (active.empty()) active = active_field_script();
    if (active.empty()) active = script;
    if (active.empty()) return nullptr;
    const auto* row = speaker_page(map, active, message);
    if (!row) return nullptr;
    if (row->is_object()) {
        if (const auto* slot = row->get(L"partySlot"); slot && game::is(game::Id::FF6)) {
            // A few unnamed pages belong to the puppet staged in a native
            // party slot. The current field leader can be a different actor.
            auto* party = ref::rd<void*>(controller, fPartyPuppets);
            const int count = unity::list_count(party);
            if (slot->type != json::Value::Type::Number || count < 1 || count > 5 ||
                !(slot->n >= 0 && slot->n < count)) return nullptr;
            const int index = static_cast<int>(slot->n);
            if (index != slot->n) return nullptr;
            auto* actor = ref::call<void*>(mPartyPuppet, controller, index);
            return kSpriteEntity.is(actor) && ::field::live_entity(actor) &&
                   displayed::renderer_visible(ref::rd<void*>(actor, fRenderer)) ? actor : nullptr;
        }
        if (const auto* owner = row->get(L"npcScript")) {
            const int script_id = speaker_entity(*owner);
            return script_id > 0 ? script_owned_speaker(controller, *row, script_id) : nullptr;
        }
        return matching_cast_actor(controller, *row);
    }
    const int entity = speaker_entity(*row);
    // FFVI's camp and exterior train have over 64 shipped placements. The
    // exact sprite query from I can examine that bounded native list by ID.
    // Only matching IDs reach the more expensive visibility and art checks.
    const int max_actors = game::is(game::Id::FF6) ? 512 : 64;
    return entity > 0 ? placed_actor(controller, entity, max_actors) : nullptr;
}

void* actor_sprite(void* actor)
{
    return actor ? ref::call<void*>(mSprite, ref::rd<void*>(actor, fRenderer)) : nullptr;
}

std::wstring atlas_art(void* sprite)
{
    if (!unity::alive(sprite)) return {};
    // All six packed field atlases place the authored costume key immediately
    // before the texture's final hash. Pose sprite names are shared by outfits.
    const auto texture = unity::name(ref::call<void*>(mTexture, sprite));
    if (texture.size() > 128 || !texture.starts_with(L"sactx-")) return {};
    const auto start = texture.find(L"-MO_FF");
    if (start == std::wstring::npos) return {};
    const auto end = texture.find(L'-', start + 1);
    if (end == std::wstring::npos || end - start > 49) return {};
    auto art = texture.substr(start + 1, end - start - 1);
    for (wchar_t& c : art) {
        if (c >= L'A' && c <= L'Z') c += L'a' - L'A';
        if (!((c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9') || c == L'_')) return {};
    }
    return art;
}

std::wstring visible_art(void* actor) { return atlas_art(actor_sprite(actor)); }

std::wstring party_speaker_art(void* controller, const std::wstring& message)
{
    // The native page key identifies the speaker through custom names and
    // locales. The field renderer supplies the actual visual variant.
    const auto& catalog = data::game_json("appearances");
    const auto* pages = catalog.get(L"field_party_dialogue");
    const auto* row = pages ? pages->get(message) : nullptr;
    if (!row || row->type != json::Value::Type::Number || !(row->n >= 1 && row->n <= 64)) return {};
    const int character = static_cast<int>(row->n);
    if (row->n != character) return {};
    const auto* speakers = catalog.get(L"field_party_actors");
    const auto* speaker = speakers ? speakers->get(std::to_wstring(character)) : nullptr;
    const auto* costumes = speaker ? speaker->get(L"art") : nullptr;
    if (!costumes || costumes->type != json::Value::Type::Array || costumes->arr.empty() ||
        costumes->arr.size() > 4) return {};
    const auto drawn = [costumes](void* actor) -> std::wstring {
        if (!kSpriteEntity.is(actor) || !::field::live_entity(actor) ||
            !displayed::renderer_visible(ref::rd<void*>(actor, fRenderer))) return {};
        auto art = visible_art(actor);
        return std::any_of(costumes->arr.begin(), costumes->arr.end(), [&](const json::Value& costume) {
            return costume.is_string() && costume.s == art;
        }) ? art : std::wstring{};
    };
    if (game::is(game::Id::FF3)) {
        auto art = drawn(ref::rd<void*>(controller, fCompanionPuppet));
        return art.empty() ? drawn(ref::rd<void*>(controller, fDialogueCompanion)) : art;
    }

    // Negative script actor IDs use the resident party slots or the
    // character-keyed pool. Shared art (such as the moogles) requires an
    // exact native identity even when another wearer of the costume is drawn.
    const auto* shared = speaker->get(L"shared");
    const bool require_identity = shared && shared->b;
    auto* party = ref::rd<void*>(controller, fPartyPuppets);
    const int count = unity::list_count(party);
    const bool bounded_party = count >= 1 && count <= 5;
    const auto* identities = speaker->get(L"ids");
    if (!identities || identities->type != json::Value::Type::Array ||
        identities->arr.empty() || identities->arr.size() > 4) return {};
    std::wstring result;
    const auto observe = [&](void* actor) {
        auto art = drawn(actor);
        if (art.empty()) return true;
        if (!result.empty()) return result == art;
        result = std::move(art);
        return true;
    };
    auto* residents = ref::rd<void*>(controller, fCharacterPuppets);
    for (const auto& identity : identities->arr) {
        if (identity.type != json::Value::Type::Number || !(identity.n >= 1 && identity.n <= 64)) continue;
        int id = static_cast<int>(identity.n);
        if (id != identity.n) continue;
        if (!observe(unity::dict_reference(residents, id))) return {};
        if (bounded_party && game::is(game::Id::FF6) && mResidentSlot && mPartyPuppet) {
            // A failed native lookup has no boxed result. It must never
            // accidentally select valid slot zero.
            void* args[]{&id};
            if (void* value = il2cpp::invoke_raw(mResidentSlot.get(), controller, args, 1)) {
                const int slot = il2cpp::read_field<int>(value, il2cpp::kObjectHeaderSize);
                if (slot >= 0 && slot < count && !observe(ref::call<void*>(mPartyPuppet, controller, slot))) return {};
            }
        }
    }
    // With two rendered costumes of the same character and no resolved
    // identity, neither art can be attributed to the page with certainty.
    if (!result.empty() || require_identity) return result;
    if (!observe(ref::rd<void*>(controller, fDialoguePlayer))) return {};
    if (bounded_party && (result.empty() || costumes->arr.size() > 1)) {
        for (int i = 0; i < count; ++i) {
            if (!observe(unity::list_at(party, i))) return {};
            if (!result.empty() && costumes->arr.size() == 1) break;
        }
    }
    return result;
}

bool matches_pose(void* sprite, std::wstring_view expected)
{
    if (expected.empty()) return true;
    auto pose = unity::name(sprite);
    for (auto& ch : pose) if (ch >= L'A' && ch <= L'Z') ch += L'a' - L'A';
    if (pose.ends_with(L"(clone)")) pose.resize(pose.size() - 7);
    return pose == expected;
}

struct StagedCue {
    game::Id title;
    int map;
    std::wstring_view script, message, text;
    int actor = 0;
    std::wstring_view art{};
    std::wstring_view pose{};
    bool continuation = false;
};

// The first page follows the verified visible action on these exact event
// paths. Some use the native player or mounted party, which has no NPC slot.
constexpr StagedCue staged_cues[] = {
    {game::Id::FF1, 3, L"sc_e_0002", L"MSG_EKKEN_03", L"Cornelia crystal shards cue", 0, {}, {}, true},
    {game::Id::FF1, 3, L"sc_e_0002_1", L"MSG_EKKEN_03", L"Cornelia crystal shards cue", 0, {}, {}, true},
    {game::Id::FF1, 72, L"sc_e_0003_2", L"MSG_HELPSERA_03", L"Sarah rescue pose cue", 0, {}, {}, true},
    {game::Id::FF1, 32, L"sc_e_0013", L"MSG_AWAKEELF_02", L"Elf Prince wakes cue"},
    {game::Id::FF1, 120, L"sc_e_0044", L"MSG_LAST_07", L"Garland reveals Chaos cue"},
    {game::Id::FF2, 228, L"sc_e_0070_1", L"E0070_00_228_a_01", L"Leviathan shipwreck cue", 0, {}, {}, true},
    {game::Id::FF3, 153, L"sc_e_0001_1", L"E0001_01_153_a_01", L"Altar Cave opening cue"},
    {game::Id::FF3, 184, L"sc_e_0045", L"E0045_00_184_a_09", L"Desch jumps into the reactor cue", 0, {}, {}, true},
    {game::Id::FF3, 211, L"sc_e_0067", L"E0067_00_211_a_04", L"Aria intercepts the arrow cue", 0, {}, {}, true},
    {game::Id::FF4, 342, L"sc_e_0001_1", L"E0001_01_342_a_03", L"Red Wings deck cue", 5, L"mo_ff4_n101_c02"},
    {game::Id::FF4, 325, L"sc_e_0054_1", L"E0055_01_004_a_01", L"Enterprise workshop cue", 3, L"mo_ff4_n005_c01"},
    // FuSoYa's effect and puppet reveal finish just before Cecil speaks.
    {game::Id::FF4, 153, L"sc_e_0069", L"E0069_00_153_a_02", L"Crystal Palace reveal cue"},
    // These pages follow the CPU battle or a scripted map transfer. The
    // event action can still name the parent script while the continuation runs.
    {game::Id::FF4, 249, L"sc_e_0072_1", L"E0072_01_249_a_01", L"Giant CPU flash cue", 0, {}, {}, true},
    {game::Id::FF4, 249, L"sc_e_0072_1", L"E0072_01_249_a_04", L"Giant Golbez arrival cue", 0, {}, {}, true},
    {game::Id::FF4, 249, L"sc_e_0072_1", L"E0072_01_249_a_06", L"Giant FuSoYa approach cue", 0, {}, {}, true},
    {game::Id::FF4, 249, L"sc_e_0072_1", L"E0072_01_249_a_10", L"Giant FuSoYa spell cue", 0, {}, {}, true},
    {game::Id::FF4, 249, L"sc_e_0072_1", L"E0072_01_249_a_18", L"Giant party gathers cue", 0, {}, {}, true},
    {game::Id::FF4, 249, L"sc_e_0072_1", L"E0072_01_249_a_28", L"Giant Golbez departure cue", 0, {}, {}, true},
    {game::Id::FF4, 249, L"sc_e_0072_1", L"E0072_01_249_a_35", L"Giant chamber shaking cue", 0, {}, {}, true},
    {game::Id::FF4, 249, L"sc_e_0072_1", L"E0072_01_249_a_42", L"Giant Kain arrival cue", 0, {}, {}, true},
    {game::Id::FF4, 249, L"sc_e_0072_1", L"E0072_01_249_a_45", L"Giant chamber jolts cue", 0, {}, {}, true},
    {game::Id::FF4, 161, L"sc_e_0072_3", L"E0072_03_161_a_1", L"Giant Lunar Whale regroup cue", 0, {}, {}, true},
    {game::Id::FF4, 161, L"sc_e_0072_3", L"E0072_03_161_a_3", L"Giant Kain lowers head cue", 0, {}, {}, true},
    {game::Id::FF5, 198, L"sc_e_0001_1", L"E0001_01_198_a_01", L"Pirate ship opening cue", 44, L"mo_ff5_n111_c00"},
    {game::Id::FF5, 190, L"sc_e_0001_2", L"E0001_02_190_a_01", L"Galuf crystal chamber cue", 9, L"mo_ff5_p003_c00"},
    {game::Id::FF5, 209, L"sc_e_0001_4", L"E0001_04_209_a_01", L"Wind Shrine opening cue", 30, L"mo_ff5_b002_c00"},
    {game::Id::FF5, 243, L"sc_e_0039_1", L"E0039_00_234_a_04", L"Water Crystal shatters cue", 0, {}, {}, true},
    {game::Id::FF5, 384, L"sc_e_0121_4", L"E0121_03_384_a_01", L"Galuf fallen cue", 0, {}, {}, true},
    {game::Id::FF6, 3, L"sc_e_0001_5", L"E0001_04_003_a_01", L"Narshe armored entry cue"},
    // Each page follows the completed actor tracks for that beat of the
    // audience. The same scene has a separate, dialogue-free repeat branch.
    {game::Id::FF6, 21, L"sc_e_0032", L"E0032_00_021_a_01", L"Figaro Kefka audience positions cue", 279, L"mo_ff6_p018", {}, true},
    {game::Id::FF6, 21, L"sc_e_0032", L"E0032_00_021_a_03", L"Figaro Kefka audience approach cue", 279, L"mo_ff6_p018", {}, true},
    {game::Id::FF6, 21, L"sc_e_0032", L"E0032_00_021_a_05", L"Figaro Kefka audience look cue", 279, L"mo_ff6_p018", {}, true},
    {game::Id::FF6, 21, L"sc_e_0032", L"E0032_00_021_a_06", L"Figaro Kefka audience retreat cue", 279, L"mo_ff6_p018", {}, true},
    {game::Id::FF6, 21, L"sc_e_0032", L"E0032_00_021_a_08", L"Figaro Kefka audience turn cue", 279, L"mo_ff6_p018", {}, true},
    {game::Id::FF6, 27, L"sc_e_0035_1", L"E0035_01_027_a_01", L"Figaro fire Edgar wakes cue", 19, L"mo_ff6_p005", {}, true},
    {game::Id::FF6, 21, L"sc_e_0035_2", L"E0035_02_021_a_03", L"Figaro fire Kefka approach cue", 272, L"mo_ff6_p018", {}, true},
    {game::Id::FF6, 21, L"sc_e_0036", L"E0036_00_021_a_05", L"Figaro fire Edgar leaps cue", 272, L"mo_ff6_p018", {}, true},
    {game::Id::FF6, 587, L"sc_e_0036_1", L"E0036_00_021_a_10", L"Figaro fire mechanisms cue", 0, {}, {}, true},
    {game::Id::FF6, 372, L"sc_e_0214_4", L"E0214_03_372_a_05", L"Phantom Train family boards cue", 0, {}, {}, true},
    {game::Id::FF6, 192, L"sc_e_0628_1", L"E0628_00_192_a_01", L"Celes cliff and shore cue", 0, {}, {}, true},
    {game::Id::FF6, 268, L"sc_e_0703_9", L"E0703_05_268_a_04", L"Falcon emerges cue", 0, {}, {}, true},
    {game::Id::FF6, 122, L"sc_e_1033_1", L"E1033_00_122_a_03", L"Setzer engine cue", 6, L"mo_ff6_p010"},
    {game::Id::FF2, 31, L"sc_e_0057", L"E0057_00_031_a_01", L"Leila raised arm cue", 98, L"mo_ff2_p006_c00", L"righthandup_00"},
    {game::Id::FF3, 106, L"sc_e_0076_2", L"E0076_02_106_a_06", L"Saronia king down cue", 33, L"mo_ff3_n009_c01", L"down_00"},
    {game::Id::FF5, 93, L"sc_e_0052_1", L"E0052_00_093_a_08", L"Mid raised hand cue", 17, L"mo_ff5_n017_c00", L"righthandup_00"},
    {game::Id::FF5, 136, L"sc_e_0096_7", L"E0096_05_136_a_01", L"Moogle raised paw cue", 17, L"mo_ff5_n119_c00", L"righthandup_00"},
    {game::Id::FF5, 643, L"sc_e_0096_5", L"E0096_04_582_a_02", L"Krile flight moogle points cue", 11, L"mo_ff5_n119_c00", {}, true},
    {game::Id::FF5, 136, L"sc_e_0096_7", L"E0096_05_136_a_03", L"Krile flight reunion cue", 41, L"mo_ff5_p005_c00", {}, true},
    {game::Id::FF5, 298, L"sc_e_0066", L"E0066_00_298_a_05", L"Cid celebrates cue", 5, L"mo_ff5_n016_c00", L"handsup_00"},
    {game::Id::FF5, 306, L"sc_e_0075_2", L"E0075_00_306_a_08", L"Krile reunion cue", 21, L"mo_ff5_p005_c00", L"handsup_00"},
    {game::Id::FF5, 582, L"sc_e_0100_2", L"E0100_02_580_a_01", L"Exdeath fallen armor cue", 28, L"mo_ff5_n001_c00", L"down_00"},
    // Each meal page follows a completed track in the same native inn event.
    {game::Id::FF5, 164, L"sc_e_0236", L"E0236_00_164_a_01", L"Quelb meal served cue", 10, L"mo_ff5_n024_c00"},
    {game::Id::FF5, 164, L"sc_e_0236", L"E0236_00_164_a_02", L"Quelb meal eaten cue"},
    {game::Id::FF5, 164, L"sc_e_0236", L"E0236_00_164_a_03", L"Quelb meal recovery cue"},
    {game::Id::FF5, 164, L"sc_e_0236", L"E0236_00_164_a_04", L"Quelb meal dessert cue"},
    {game::Id::FF6, 378, L"sc_e_0246", L"E0246_00_378_a_01", L"Gau bends forward cue", 15, L"mo_ff6_p012", L"dying_00"},
    {game::Id::FF6, 343, L"sc_e_0055", L"E0055_00_343_a_01", L"Kolts Vargas confronts party cue", 2, L"mo_ff6_n044_c00", {}, true},
    {game::Id::FF6, 425, L"sc_e_0546", L"E0546_00_425_a_03", L"Locke statue cue", 205, L"mo_ff6_p002", L"dying_00"},
    {game::Id::FF6, 545, L"sc_e_1023", L"E1023_00_542_a_01", L"Strago stoops cue", 16, L"mo_ff6_p008", L"dying_00"},
    {game::Id::FF6, 555, L"sc_e_1020", L"E1020_00_542_a_04", L"Celes bandana cue", 30, L"mo_ff6_p007", L"dying_00"},
    {game::Id::FF6, 560, L"sc_e_1016", L"E1016_00_542_a_01", L"Gogo button cue", 41, L"mo_ff6_p013", L"dyingr_00"},
    {game::Id::FF6, 585, L"sc_e_0461_b", L"E0461_02_582_a_16", L"Locke fallen cue", 2, L"mo_ff6_p002", L"down_00"},
    {game::Id::FF6, 596, L"sc_e_1020", L"E1020_00_542_a_04", L"Celes bandana cue", 30, L"mo_ff6_p007", L"dying_00"},
};

std::wstring staged_cue(void* controller, const StagedCue& cue)
{
    if (cue.continuation) {
        if (active_field_script() != cue.script) return {};
    } else {
        auto* owner = ref::rd<void*>(controller, fEventOwner);
        auto* action = kEventProcedure.is(owner) ? ref::rd<void*>(owner, fRunAction) : nullptr;
        if (!kScriptAction.is(action) || ref::rd_str_bounded(action, fScriptName, 48) != cue.script) return {};
    }
    if (cue.actor) {
        auto* actor = placed_actor(controller, cue.actor);
        if (!actor) return {};
        auto* sprite = actor_sprite(actor);
        if (atlas_art(sprite) != cue.art || !matches_pose(sprite, cue.pose)) return {};
    }
    return T(cue.text);
}

std::wstring ready_battle_cue()
{
    const auto title = game::current();
    if (!game::in(game::kFF4 | game::kFF6) || !battle::battle_presentation_ready()) return {};
    // Exact dialogue pages follow each scripted battle effect. Both the
    // field-style dialogue and battle popup have visible native text.
    const auto message = field_message_key(true);
    struct Cue { std::wstring_view message, script, text; game::Id title = game::Id::FF6; };
    static constexpr Cue cues[] = {
        // The actor is added before its three attacks and this visible page.
        {L"E0047_02_339_b_06", L"sc_b_0047_2", L"Golbez Shadow Dragon and fallen allies cue", game::Id::FF4},
        // The preceding SyncBattleEffect waits for Edgar's 2043 animation.
        {L"E0036_01_021_b_01", L"sc_b_0036", L"Figaro battle Edgar jumps cue"},
        // Each page follows a native SyncBattleEffect in Vargas's encounter.
        {L"E0055_02_343_b_02", L"sc_b_0055", L"Kolts battle Sabin enters cue"},
        {L"E0055_02_343_b_03", L"sc_b_0055", L"Kolts battle party turns cue"},
        {L"E0055_02_343_b_10", L"sc_b_0055", L"Kolts battle wind clears party cue"},
        // Ultros's retreat and the on-raft aftermath have native effect
        // synchronization immediately before these message pages.
        {L"E0065_01_347_b_15", L"sc_b_0065", L"Lethe Ultros dives cue"},
        {L"E0065_01_347_b_17", L"sc_b_0065", L"Lethe party checks river cue"},
        {L"E0065_01_347_b_19", L"sc_b_0065", L"Lethe Terra struggles cue"},
        {L"E0065_01_347_b_21", L"sc_b_0065", L"Lethe Edgar pulls Terra back cue"},
        {L"E0065_01_347_b_25", L"sc_b_0065", L"Lethe Sabin dives cue"},
        {L"E0065_01_347_b_30", L"sc_b_0065", L"Lethe river splash cue"},
        {L"E0460_01_606_b_04", L"sc_b_0460_1", L"Kefka wags finger cue"},
        // The first two Esper effects run before Kefka reacts. The third
        // passes before the script synchronizes Terra's appearance.
        {L"E0460_03_606_b_04", L"sc_b_0460_1", L"Sealed Gate first Esper passes cue"},
        {L"E0460_03_606_b_05", L"sc_b_0460_1", L"Sealed Gate second Esper passes cue"},
        {L"E0460_03_606_b_06", L"sc_b_0460_1", L"Sealed Gate third Esper and Terra cue"},
        {L"E0547_01_425_b_10", L"sc_b_0547", L"Relm joins Ultros scene cue"},
        {L"E0555_05_180_b_03", L"sc_b_0555_2", L"Kefka turns forward cue"},
        {L"E1004_00_571_b_01", L"sc_b_2022", L"Kefka winged descent cue"},
    };
    for (const auto& cue : cues) {
        if (title != cue.title || message != cue.message) continue;
        auto* interpreter = ref::instance(kInterpreter);
        if (!interpreter || !fRunningFieldScript || ref::rd<bool>(interpreter, fRunningFieldScript) ||
            ref::rd_str_bounded(interpreter, fActiveScript, 48) != cue.script) return {};
        return T(cue.text);
    }
    return {};
}
} // namespace

std::wstring field_leader_speaker_name()
{
    if (!game::is(game::Id::FF6) || !frame::on_main_thread() || battle::in_battle() ||
        queries::is("GameStatePatches.IsInputTransitionBlocked") || ::field::current_map_id() != 395 ||
        !is_verified_leader_page(field_message_key())) return {};
    // BranchByLeader obtains the current playable corps index from SaveMap
    // and resolves it with UserDataManager.GetMemberData. The owned name
    // includes any custom rename and follows changes to the active leader.
    auto* save = ref::rd<void*>(ref::call_static<void*>(mLeaderSaveManager), fLeaderSaveData);
    if (!kLeaderSaveData.is(save) || !fPlayableCorps) return {};
    const int index = ref::rd<int>(save, fPlayableCorps);
    if (index < 0 || index >= 64) return {};
    auto* user = ref::call_static<void*>(mLeaderUserData);
    auto* member = user ? ref::call<void*>(mLeaderMember, user, index) : nullptr;
    return kLeaderCharacter.is(member) ? ref::call_str(mLeaderName, member) : std::wstring{};
}

bool opera_lyric_heading(void* manager)
{
    if (!game::is(game::Id::FF6)) return false;
    auto* window = ref::rd<void*>(manager, fCurrentWindow);
    if (!window || window != ref::rd<void*>(manager, fOperaWindow)) return false;
    // OperaMessageWindowClient uses the shared message ID with window type Opera.
    // The coroutine can stage the same caption without showing any choices.
    auto* client = ref::call_static<void*>(mClient);
    return ref::rd_str_bounded(client, fMessageId, 96) == kOperaLyricHeadingId;
}

std::wstring opera_lyric_heading_text()
{
    const auto message = ::field::get_message(std::wstring{kOperaLyricHeadingId}, true);
    return message == kOperaLyricHeadingId ? std::wstring{} : ::text::clean(message);
}

bool read_dialogue_appearance()
{
    if (!frame::on_main_thread() || !in_dialogue() || !ui::prefs::visual_descriptions_enabled() ||
        battle::in_battle() || queries::is("GameStatePatches.IsInputTransitionBlocked")) return false;
    const auto message = field_message_key();
    if (message.empty()) return false;
    auto* map = ::field::cache::get(r::kFieldMap);
    auto* controller = ref::rd<void*>(map, r::fFieldController);
    if (!r::kFieldController.is(controller)) return false;
    auto* event_owner = ref::rd<void*>(controller, fEventOwner);
    const bool owned_event = kEventProcedure.is(event_owner);
    auto* action = owned_event ? ref::rd<void*>(event_owner, fRunAction) : nullptr;
    if (!kScriptAction) return false;
    // The direct Talk task finishes after starting the separate message
    // coroutine. Its action slot can clear while that page is still visible.
    // A running script still owns its pages and cannot borrow a direct speaker.
    auto active = active_field_script();
    const bool interpreter_owns_page = !active.empty();
    const bool script_action = kScriptAction.is(action);
    if (active.empty() && script_action) active = ref::rd_str_bounded(action, fScriptName, 48);
    const bool scripted = script_action || !active.empty();
    if (!scripted && (!owned_event || (action && !kEventAction.is(action)))) return false;
    auto art = visible_art(scripted ? scripted_talk_actor(controller, action, message, active)
                                    : direct_talk_actor(controller, message));
    if (art.empty() && !active.empty()) {
        if (const auto* row = speaker_page(::field::current_map_id(), active, message); row && row->is_object()) {
            if (const auto group = mixed_speaker_description(controller, *row); !group.empty()) {
                say(group, true);
                return true;
            }
        }
        if (interpreter_owns_page) art = party_speaker_art(controller, message);
    }
    if (art.empty()) return false;
    const auto key = L"Field appearance " + art;
    if (!modtext::has(key)) return false;
    say(T(key), true);
    return true;
}

std::wstring action_cue_at_dialogue()
{
    const auto game_id = game::current();
    const bool visuals = ui::prefs::visual_descriptions_enabled();
    if ((!visuals && game_id != game::Id::FF6) || !frame::on_main_thread() || !in_dialogue() ||
        queries::is("GameStatePatches.IsInputTransitionBlocked")) return {};
    if (battle::in_battle()) return visuals ? ready_battle_cue() : std::wstring{};
    const int map_id = ::field::current_map_id();
    if (game_id == game::Id::FF6 && map_id == 61) {
        // This pre-cider conversation commits no game flag. Both disguise
        // variants are visible clues from the same verified NPC script.
        const auto message = field_message_key();
        if ((message == L"E0075_00_061_a_01" || message == L"E0075_00_061_a_02") &&
            active_field_script() == L"sc_npc_20071_23_2") actions::run("FF6.SouthFigaroCiderClue");
    }
    if (!visuals) return {};
    const bool construction = game_id == game::Id::FF1 && map_id == 121;
    const bool audience = game_id == game::Id::FF2 && map_id == 6;
    const bool surrender = game_id == game::Id::FF1 && map_id == 13;
    const bool reveal = game_id == game::Id::FF1 && map_id == 33;
    const auto belongs_here = [&](const StagedCue& cue) { return cue.title == game_id && cue.map == map_id; };
    if (!construction && !audience && !surrender && !reveal &&
        std::none_of(std::begin(staged_cues), std::end(staged_cues), belongs_here)) return {};
    const auto message = field_message_key();
    if (construction && message != L"MSG_BRIDGE_01") return {};
    if (audience && message != L"E0001_04_003_a_05") return {};
    if (surrender && message != L"MSG_SHIP_03") return {};
    if (reveal && message != L"MSG_ASTOS_02") return {};
    auto* map = ::field::cache::get(r::kFieldMap);
    auto* controller = ref::rd<void*>(map, r::fFieldController);
    if (!r::kFieldController.is(controller)) return {};
    for (const auto& cue : staged_cues) {
        if (!belongs_here(cue) || message != cue.message) continue;
        // Alternate native scripts can reuse the same dialogue page.
        auto text = staged_cue(controller, cue);
        if (!text.empty()) return text;
    }
    if (!construction && !audience && !surrender && !reveal) return {};
    if (surrender || reveal) {
        // These scenes finish the animated change before the next page.
        // Require that page's exact script, speaker and currently visible art.
        auto* owner = ref::rd<void*>(controller, fEventOwner);
        auto* action = kEventProcedure.is(owner) ? ref::rd<void*>(owner, fRunAction) : nullptr;
        if (!kScriptAction.is(action)) return {};
        const auto art = visible_art(scripted_talk_actor(controller, action, message));
        if (surrender && art == L"mo_ff1_n017_c00") return T(L"Pravoka pirate defeat cue");
        if (reveal && art == L"mo_ff1_n035_c00") return T(L"Western Keep transformation cue");
        return {};
    }
    if (audience) {
        // The audience's first page follows the completed head-lowering pose.
        // The later repetition accompanies a different message in this script.
        auto* owner = ref::rd<void*>(controller, fEventOwner);
        auto* action = kEventProcedure.is(owner) ? ref::rd<void*>(owner, fRunAction) : nullptr;
        if (!kScriptAction.is(action) || ref::rd_str_bounded(action, fScriptName, 48) != L"sc_e_0001_5") return {};
        auto* hilda = unique_actor(controller, [](void* actor) {
            return kSpriteEntity.is(actor) && ::field::live_entity(actor) &&
                   ref::rd<int>(::field::entity_property(actor), r::fPropEntityId) == 49;
        });
        if (hilda && displayed::renderer_visible(ref::rd<void*>(hilda, fRenderer)) &&
            visible_art(hilda) == L"mo_ff2_n005_c00") return T(L"Altair audience bow cue");
        return {};
    }
    // Both bridge branches show the first construction pan before this
    // dialogue. The later work montage has no speech producer.
    auto* actors = ref::rd<void*>(controller, r::fEntityList);
    const int count = unity::list_count(actors);
    if (count < 1 || count > 64) return {};
    for (int i = 0; i < count; ++i) {
        auto* actor = unity::list_at(actors, i);
        if (!kSpriteEntity.is(actor) || !::field::live_entity(actor)) continue;
        const int id = ref::rd<int>(::field::entity_property(actor), r::fPropEntityId);
        if (id < 1 || id > 10 || !displayed::renderer_visible(ref::rd<void*>(actor, fRenderer))) continue;
        if (visible_art(actor) == L"mo_ff1_n101_c00") return T(L"Cornelia bridge construction cue");
    }
    return {};
}

std::wstring drawn_field_actor_art(void* actor, std::wstring_view required_pose)
{
    if (!kSpriteEntity.is(actor) || !displayed::renderer_visible(ref::rd<void*>(actor, fRenderer))) return {};
    auto* sprite = actor_sprite(actor);
    return unity::alive(sprite) && matches_pose(sprite, required_pose) ? atlas_art(sprite) : std::wstring{};
}

std::wstring action_cue_at_scroll(int type, float duration, int font_size)
{
    // The FF1 bridge prologue's first native scroll follows the complete
    // bird track. This scroll producer has a unique type, duration and size
    // in that script. Its sibling credits use a different event owner.
    if (!game::is(game::Id::FF1) || type != 0 || duration != 90 || font_size != 52 ||
        !frame::on_main_thread() || !ui::prefs::visual_descriptions_enabled() || fieldnav::map_transition::is_state_changing() ||
        ::field::current_map_id() != 124) return {};
    auto* map = ::field::cache::get(r::kFieldMap);
    auto* controller = ref::rd<void*>(map, r::fFieldController);
    if (!r::kFieldController.is(controller)) return {};
    auto* owner = ref::rd<void*>(controller, fEventOwner);
    auto* action = kEventProcedure.is(owner) ? ref::rd<void*>(owner, fRunAction) : nullptr;
    if (!kScriptAction.is(action) || ref::rd_str_bounded(action, fScriptName, 48) != L"sc_e_0006_1" ||
        fieldnav::map_transition::is_screen_fading()) return {};
    return T(L"Cornelia prologue birds cue");
}

std::wstring action_cue_at_fade(int font_size)
{
    if (font_size != 52 || !game::is(game::Id::FF3) || !frame::on_main_thread() ||
        !ui::prefs::visual_descriptions_enabled() || battle::in_battle() ||
        fieldnav::map_transition::is_state_changing()) return {};
    // Each native prologue caption follows the fade and the opening placement.
    // The Client records the caption ID before calling the existing producer.
    struct Shot {
        int map;
        std::wstring_view script, message, text;
        std::wstring_view actor_art{};
    };
    static constexpr Shot shots[] = {
        {76, L"sc_e_0001_3", L"E0001_00_999_a_01", L"Gulgan prologue cue", L"mo_ff3_n023_c00"},
        {340, L"sc_e_0001", L"E0001_00_999_a_05", L"Crystal prologue cue", L"mo_ff3_b002_c00"},
        {1, L"sc_e_0001_4", L"E0001_00_999_a_06", L"Coast prologue cue"},
        {158, L"sc_e_0001_5", L"E0001_00_999_a_08", L"Cavern prologue cue"},
    };
    const int map_id = ::field::current_map_id();
    for (const auto& shot : shots) {
        if (shot.map != map_id) continue;
        auto* client = ref::call_static<void*>(mFadeMessageClient);
        if (ref::rd_str_bounded(client, fFadeMessageId, 32) != shot.message) return {};
        auto* engine = ref::instance(kInterpreter);
        if (!ref::rd<bool>(engine, fRunningFieldScript) ||
            ref::rd_str_bounded(engine, fActiveScript, 48) != shot.script ||
            fieldnav::map_transition::is_screen_fading()) return {};
        if (!shot.actor_art.empty()) {
            auto* map = ::field::cache::get(r::kFieldMap);
            auto* controller = ref::rd<void*>(map, r::fFieldController);
            auto* actor = r::kFieldController.is(controller) ? placed_actor(controller, 3) : nullptr;
            if (visible_art(actor) != shot.actor_art) return {};
        }
        return T(shot.text);
    }
    return {};
}
} // namespace ffpr::dialogue
