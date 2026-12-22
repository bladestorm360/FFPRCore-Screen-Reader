// Native interaction-marker appearances. PlayNear/Front own the range decision.
// LeaveTaret clears the native animation even where it inlines Hide.
// Only copied labels/locale go to the formatting worker. See docs/MAP_LABELS.md.
#include "field_internal.h"
#include "field_api.h"
#include "baked_map.h"
#include "baked_nav.h"
#include "event_labels.h"
#include "entity_translator.h"
#include "interaction_cue.h"
#include "../core.h"
#include "../dialogue/dialogue.h"
#include "../displayed_ui.h"
#include "../hooks.h"
#include "../modtext.h"
#include "../say.h"
#include "../system/system.h"
#include "../ui/preferences.h"
#include "../worker_job.h"
#include <algorithm>
#include <array>

namespace field::interaction_cue {
namespace {
ref::Class kIcon{"Last.Entity.Field", "FieldInteractiveIcon"};
ref::Method mNear{kIcon, "PlayNear", 0};
ref::Method mFront{kIcon, "PlayFront", 0};
ref::Method mHide{kIcon, "Hide", 0};
ref::Method mDraw{kIcon, "SetDrawEnable", 1};
ref::Field fOwner{kIcon, "OwnerInteractiveEntity"};
ref::Field fType{kIcon, "interactiveIconType"};
ref::Field fDraw{kIcon, "rendererEnable"};
ref::Field fAnimation{kIcon, "playingAnimKey"};
ref::Class kSprite{"Last.Entity.Field", "FieldSpriteEntity"};
ref::Field fRenderer{kSprite, "spriteRenderer"};

struct PendingCue {
    void* icon = nullptr;
    worker_job::Owner work;
    uint64_t generation = 0;
};
// Keep only outstanding worker ownership. Once speech is submitted the slot
// is free, even if the icon stays visible. The native field owns the edge.
std::array<PendingCue,64> pending;
struct RoutePrompt {
    route_progress::InteractionTarget target;
    int map;
    uint64_t frame;
};
std::optional<RoutePrompt> route_prompt;
void retire(PendingCue& cue) { cue.work.cancel(); cue.icon = nullptr; }
void hide(void* icon) { for (auto& cue : pending) if (cue.icon == icon) retire(cue); }
void clear() { for (auto& cue : pending) retire(cue); route_prompt.reset(); }
bool animating(void* icon) {
    auto* key = ref::rd<void*>(icon, fAnimation);
    return key && il2cpp::read_field<int32_t>(key, il2cpp::kStringLengthOff) > 0;
}
bool native_appearance(void* icon) {
    return ffpr::system::is_field_navigation_ready() && unity::alive(icon) && animating(icon) &&
        ref::rd<int32_t>(icon, fType) != 0 && ref::rd<bool>(icon, fDraw);
}
bool visible(void* icon) {
    return displayed::renderer_visible(ref::rd<void*>(icon, fRenderer));
}
struct Label {
    std::wstring text;
    bool spoilers = false;
};

Label object_label(void* object) {
    // Resident vehicle sprites also inherit FieldNonPlayer. Resolve their
    // actual Transportation model before the generic NPC branch, as discovery
    // does; the native entity's placeholder name may be just "NPC".
    int type=0,id=0; std::wstring message;
    if(vehicle_type_of(object,type,id,message))return {vehicle_display_name(id,type,message)};
    if(r::kFieldTresureBox.is(object))return {T(L"Treasure Chest")}; // type only, never contents
    auto* property = entity_property(object);
    const auto object_type = static_cast<baked::ObjType>(object_type_of(property));
    const bool event = object_type == baked::ObjType::Event || object_type == baked::ObjType::RandomEvent;
    if (r::kFieldNonPlayer.is(object)) {
        // The tree-house actor's developer name describes a later scene.
        // Use the reviewed visible identity for this one NPC.
        if (game::is(game::Id::FF5) && ref::rd<int>(property, r::fPropEntityId) == 37 &&
            current_map_id_or_user_data() == 136 && r::kPropertyEvent.is(property) &&
            ref::rd<int>(property, r::fEventScriptId) == 379) {
            if (ffpr::dialogue::drawn_field_actor_art(object) == L"mo_ff5_n119_c00")
                return {T(L"Moogle by the tree-house door")};
            return {T(L"NPC")};
        }
        // Match discovery's native actor classification. A script property
        // changes how the contact runs, not who the player is approaching.
        auto name = npc_display_label(npc_navigation_name(object)).base;
        return {name.empty() ? T(L"NPC") : std::move(name)};
    }
    if (object_type == baked::ObjType::Entity || object_type == baked::ObjType::AnimEntity) {
        auto name = reviewed_boss_name(ref::rd_str(property, r::fPropName), current_map_id_or_user_data(),
            ref::rd<int>(property, r::fPropEntityId), int(object_type));
        if (!name.empty()) return {std::move(name)};
    }
    constexpr int run_script = 2;
    const bool scripted = r::kPropertyEvent.is(property) &&
        ref::rd<int>(property, r::fEventActionId) == run_script && ref::rd<int>(property, r::fEventScriptId) > 0;
    if (scripted || event) {
        if (auto name = island_shrine_switch_label(object); !name.empty()) return {std::move(name)};
        if (ui::prefs::storyline_spoilers_enabled()) {
            auto name = npc_display_label(entity_name_from_property(object)).base;
            if (!name.empty()) return {std::move(name), true};
        }
        return {scene_interaction_label(object)};
    }
    return {safe_event_label(object,L"Interactive Object")};
}
bool route_owns_prompt(void* object, uint64_t appearance_frame)
{
    // The native marker can appear one frame after the walk stops, and a
    // newly visible renderer gets one deferred validation. Use the original
    // appearance frame even when the label worker publishes much later.
    if (!route_prompt || appearance_frame > route_prompt->frame + 2) return false;
    const auto& target = route_prompt->target;
    auto* property = entity_property(object);
    if (!property || ref::rd<int>(property, r::fPropEntityId) != target.entity_id ||
        object_type_of(property) != target.object_type || current_map_id_or_user_data() != route_prompt->map ||
        game_object_layer(object) - 9 != target.cell.layer) return false;
    auto* transform = unity::transform(object);
    baked_route::Cell actual;
    return transform && baked_nav::cell_at(field::map_handle(), unity::local_position(transform), actual) &&
        actual.x == target.cell.x && actual.y == target.cell.y;
}
void submit(PendingCue& cue, void* icon, void* object, uint64_t appearance_frame) {
    if (route_owns_prompt(object, appearance_frame)) { retire(cue); return; }
    struct Input { Label label; std::wstring locale; };
    worker_job::start(cue.work,Input{object_label(object),modtext::lang()},[](Input& input) {
        modtext::LocaleScope locale(input.locale);
        return Label{TF(L"Interact: {0}",{input.label.text}), input.label.spoilers};
    },[&cue,icon,object,appearance_frame](Label line) {
        cue.icon = nullptr;
        if ((!line.spoilers || ui::prefs::storyline_spoilers_enabled()) && native_appearance(icon) &&
            ref::rd<void*>(icon, fOwner) == object && visible(icon) &&
            !route_owns_prompt(object, appearance_frame)) ffpr::say(line.text, false);
    });
}
void appeared(void* icon) {
    hide(icon); // an earlier appearance can still be waiting on the worker
    if (!ui::prefs::speech_enabled() || !native_appearance(icon)) return;
    auto* object = ref::rd<void*>(icon, fOwner);
    if (!object) return;
    const auto slot = std::find_if(pending.begin(), pending.end(), [](const auto& cue) {
        return !cue.icon || cue.generation != cue.work.epoch()->load();
    });
    if (slot == pending.end()) return;
    retire(*slot);
    slot->icon = icon;
    slot->generation = slot->work.epoch()->load();
    const auto appearance_frame = frame::count();
    if (visible(icon)) { submit(*slot, icon, object, appearance_frame); return; }
    // Newly enabled renderers can enter the camera's visible set a frame later.
    // A single deferred validation belongs to this appearance and its owner.
    frame::every_frame([slot, icon, object, appearance_frame, generation = slot->generation] {
        if (slot->work.epoch()->load() != generation) return false;
        if (ui::prefs::speech_enabled() && native_appearance(icon) && ref::rd<void*>(icon, fOwner) == object && visible(icon))
            submit(*slot, icon, object, appearance_frame);
        else retire(*slot);
        return false;
    }, "Interaction.Visible", INT_MAX);
}
using Play=void(*)(void*,const void*);
Play o_near,o_front,o_hide;
void play(void* self, const void* mi, Play original) {
    const bool entering = hooks::guarded_r("Interaction.BeforePlay", false, [=] {
        return ffpr::system::is_field_navigation_ready() && kIcon.is(self) && !animating(self);
    });
    original(self, mi);
    if (entering) hooks::guarded("Interaction.Play", [=] { appeared(self); });
}
void d_near(void* self,const void* mi) { play(self, mi, o_near); }
void d_front(void* self,const void* mi) { play(self, mi, o_front); }
void d_hide(void* self,const void* mi) { o_hide(self,mi);hooks::guarded("Interaction.Hide",[=]{hide(self);}); }
using Draw=void(*)(void*,bool,const void*);
Draw o_draw;
void d_draw(void* self,bool enable,const void* mi) {
    const bool restoring = enable && hooks::guarded_r("Interaction.BeforeDraw", false, [=] {
        return ffpr::system::is_field_navigation_ready() && kIcon.is(self) && !ref::rd<bool>(self, fDraw);
    });
    o_draw(self,enable,mi);
    if(!enable)hooks::guarded("Interaction.DrawDisabled",[=]{hide(self);});
    else if (restoring) hooks::guarded("Interaction.DrawEnabled", [=] { appeared(self); });
}
int install() {
    if (fAnimation.get() < 0) return 0;
    events::on(events::Kind::SceneLoaded,[]{if(!ffpr::system::is_field_navigation_ready())clear();});
    const auto interrupt = [] { route_prompt.reset(); for (auto& cue : pending) cue.work.interrupt(); };
    events::on(events::Kind::BattleEntering,interrupt);
    events::on(events::Kind::MapChanging,interrupt);
    events::on(events::Kind::PartyChanging,interrupt);
    events::on(events::Kind::MapChanged,[]{clear();});
    events::on(events::Kind::BattleStart,[]{clear();});
    int n=hooks::attach(mNear,&d_near,&o_near)?1:0;
    n+=hooks::attach(mFront,&d_front,&o_front)?1:0;
    n+=hooks::attach(mHide,&d_hide,&o_hide)?1:0;
    return n+(hooks::attach(mDraw,&d_draw,&o_draw)?1:0);
}
core::Install s_install{"Field.InteractionCue",&install,116};
}

void note_route_prompt(int map_id, const route_progress::InteractionTarget& target)
{
    if (map_id > 0 && target.entity_id >= 0 && target.object_type >= 0)
        route_prompt = RoutePrompt{target, map_id, frame::count()};
}
}
