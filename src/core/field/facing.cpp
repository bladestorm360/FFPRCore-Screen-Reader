#include "field_api.h"
#include "field_internal.h"
#include "baked_nav.h"
#include "../hooks.h"
#include "../refs.h"
#include <cmath>

namespace field {
namespace {
ref::Class kFacingPlayer{"Last.Entity.Field", "FieldPlayer"};
ref::Class kFacingEntity{"Last.Entity.Field", "FieldEntity"};
ref::Class kFacingSprite{"Last.Entity.Field", "FieldSpriteEntity"};
ref::Method mFacingLookAt{kFacingSprite, "LookAt", 2};
ref::Method mFacingIsMoving{kFacingEntity, "get_IsMoving", 0};
ref::Field fFacingVector{kFacingEntity, "directionVector"};
ref::Class kTargetObserver{"Last.Map", "InteractiveTargetObserver"};
ref::Field fTargetObserver{r::kFieldController, "interactiveTargetObserver"};
ref::Field fObserverPlayer{kTargetObserver, "fieldPlayerEntity"};
ref::Field fNativeTarget{kTargetObserver, "interactiveTargetEntity"};
ref::Field fObserving{kTargetObserver, "isObserving"};
ref::Method mCanAct{r::kIInteractiveEntity, "get_CanAction", 0};
ref::Method mTakeAction{kFacingPlayer, "TakeAction", 1};
ref::Method mGuideFieldEntity{r::kFieldController, "GetFieldEntity", 1};
constexpr auto kNativeConfirmGames = game::kFF5 | game::kFF6;
ref::Class kConfirmController{"Last.Map", "FieldPlayerController", kNativeConfirmGames};
ref::Class kKeyConfirm{"Last.Map", "FieldPlayerKeyController", kNativeConfirmGames};
ref::Class kTouchConfirm{"Last.Map", "FieldPlayerTouchRouteMoveController", kNativeConfirmGames};
ref::Method mFindConfirmTarget{kConfirmController, "IsExistInteractiveIconByPosition", 3};
ref::Method mKeyDown{kKeyConfirm, "OnKeyDown", 1};
ref::Class kConfirmEntity{"Last.Entity.Field", "FieldEntity", kNativeConfirmGames};
ref::Method mMovingToDestination{kConfirmEntity, "get_IsMovingDestPosition", 0};
ref::Class kEventProcedure{"Last.Map", "EventProcedure", kNativeConfirmGames};
ref::Method mRequestEntityAction{kEventProcedure, "RequestEntityAction", 1};
using FindTarget = bool (*)(void*, unity::Vec2, void**, void*, const void*);
using TakeAction = void (*)(void*, void*, const void*);
using RequestEntityAction = void* (*)(void*, void*, const void*);
FindTarget o_find_target = nullptr;
RequestEntityAction o_request_action = nullptr;
il2cpp::Method* g_touch_action = nullptr;
bool g_key_confirm = false;
constexpr unity::Vec2 headings[] = {{0,1}, {1,0}, {0,-1}, {-1,0}};

bool faces(void* player, int direction)
{
    if (direction < 0 || direction > 3 || fFacingVector.get() < 0) return false;
    const auto actual = ref::rd<unity::Vec2>(player, fFacingVector);
    return std::fabs(actual.x - headings[direction].x) < .01f &&
           std::fabs(actual.y - headings[direction].y) < .01f;
}

bool matches_interaction(void* map, void* candidate, const route_progress::InteractionTarget& expected,
                         const void* identity)
{
    if (!candidate || (identity && candidate != identity) || expected.entity_id < 0 ||
        r::fPropEntityId.get() < 0 || !entity_is_active(candidate) ||
        !implements(candidate, r::kIInteractiveEntity)) return false;
    if (r::kFieldTresureBox.is(candidate) && (r::fTresureIsOpen.get() < 0 ||
        ref::rd<bool>(candidate, r::fTresureIsOpen))) return false;
    auto* property = entity_property(candidate);
    if (!property || ref::rd<int>(property, r::fPropEntityId) != expected.entity_id ||
        (expected.object_type >= 0 && object_type_of(property) != expected.object_type)) return false;
    auto* transform = unity::transform(candidate);
    baked_route::Cell cell;
    return transform && baked_nav::cell_at(map, unity::local_position(transform), cell) &&
        cell.x == expected.cell.x && cell.y == expected.cell.y &&
        game_object_layer(candidate) - 9 == expected.cell.layer && call_virtual_bool(mCanAct, candidate);
}

void* guide_npc(void* observer, int id)
{
    if (!observer || !ref::rd<bool>(observer, fObserving)) return nullptr;
    auto* candidate = ref::rd<void*>(observer, fNativeTarget);
    auto* property = candidate ? entity_property(candidate) : nullptr;
    return property && r::fPropEntityId.get() >= 0 && ref::rd<int>(property, r::fPropEntityId) == id &&
        object_type_of(property) == int(baked::ObjType::NPC) ? candidate : nullptr;
}

// The field input owner lends the native candidate lookup this constraint
// for one synchronous Confirm call. No live pointers survive the call.
struct ConfirmScope;
thread_local ConfirmScope* g_confirm = nullptr;
struct ConfirmScope {
    void* key_controller;
    void* map;
    const route_progress::InteractionTarget& target;
    const void* identity;
    void* candidate;
    bool dispatched = false;
    ConfirmScope(void* controller, void* map, const route_progress::InteractionTarget& target,
                 const void* identity, void* candidate)
        : key_controller(controller), map(map), target(target), identity(identity), candidate(candidate)
    { g_confirm = this; }
    ~ConfirmScope() { g_confirm = nullptr; }
};

bool d_find_confirm_target(void* controller, unity::Vec2 position, void** target, void* condition, const void* mi)
{
    const bool found = o_find_target(controller, position, target, condition, mi);
    auto* confirm = g_confirm;
    if (!confirm || !confirm->key_controller || confirm->key_controller != controller || !target) return found;
    if (found && hooks::guarded_r("Field.AutoInteractTarget", false, [&] {
        return matches_interaction(confirm->map, *target, confirm->target, confirm->identity);
    })) {
        confirm->candidate = *target;
        return true;
    }
    // The same-cell branch in OnKeyDown reads the out pointer, while the
    // forward search branches on the Boolean. Clear both on rejection.
    *target = nullptr;
    confirm->candidate = nullptr;
    return false;
}

void* d_request_action(void* event, void* target, const void* mi)
{
    auto* action = o_request_action(event, target, mi);
    auto* confirm = g_confirm;
    // A nonnull native action means its task was queued for the selected
    // FieldEntity. The later player animation cannot establish acceptance.
    if (confirm && !confirm->dispatched && action && target == confirm->candidate) {
        confirm->dispatched = true;
        LOGF("[Autowalk] native Confirm queued an action for actor %d", confirm->target.entity_id);
    }
    return action;
}

bool confirm_key_contact(void* controller, void* map, const route_progress::InteractionTarget& expected,
                         const void* identity)
{
    if (g_confirm || !g_key_confirm || !kKeyConfirm.is(controller)) return false;
    ConfirmScope confirm{controller, map, expected, identity, nullptr};
    // FieldInputKey.Action is field Confirm. The native controller owns
    // range lookup, event acceptance, and the target notification.
    ref::call<void>(mKeyDown, controller, int32_t{0});
    return confirm.dispatched;
}

bool confirm_touch_contact(void* controller, void* map, const route_progress::InteractionTarget& expected,
                           const void* identity, void* candidate)
{
    if (g_confirm || !candidate || !g_touch_action || !kTouchConfirm.is(controller)) return false;
    auto* action = il2cpp::method_pointer(g_touch_action);
    if (!action) return false;
    ConfirmScope confirm{nullptr, map, expected, identity, candidate};
    timing::Scope measured("Field.AutoInteractTap", timing::Kind::Native);
    try { reinterpret_cast<TakeAction>(action)(controller, candidate, g_touch_action); }
    catch (...) { ref::call_failed_note("Field.AutoInteractTap"); }
    return confirm.dispatched;
}
}

bool face_player(void* player, int direction)
{
    if (direction < 0 || direction > 3 || !unity::alive(player) || !kFacingPlayer.is(player)
        || field::player() != player || !mFacingLookAt.ptr() || !mFacingIsMoving.ptr()
        || fFacingVector.get() < 0) return false;
    try {
        using Moving = bool (*)(void*, const void*);
        if (reinterpret_cast<Moving>(mFacingIsMoving.ptr())(player, mFacingIsMoving.get())) return false;
        // FieldSpriteEntity.LookAt is the player's inherited override. It updates the
        // direction vector and native idle sprite; it never asks the player to move.
        using Look = void (*)(void*, unity::Vec2, bool, const void*);
        reinterpret_cast<Look>(mFacingLookAt.ptr())(player, headings[direction], true, mFacingLookAt.get());
        return faces(player, direction);
    } catch (...) { ref::call_failed_note("Field.FacePlayer"); return false; }
}

void* autowalk_interaction_candidate(void* map, void* player, const void* observed_by, int direction,
    const route_progress::InteractionTarget& expected, const void* identity)
{
    if (!player || !observed_by || !r::kFieldController.is(map) || !faces(player, direction) ||
        !mTakeAction.ptr()) return nullptr;
    auto* observer = ref::rd<void*>(map, fTargetObserver);
    if (observer != observed_by || ref::rd<void*>(observer, fObserverPlayer) != player ||
        !ref::rd<bool>(observer, fObserving)) return nullptr;
    auto* candidate = ref::rd<void*>(observer, fNativeTarget);
    return matches_interaction(map, candidate, expected, identity) ? candidate : nullptr;
}

bool observed_guide_npc(void* observer, int id)
{
    return guide_npc(observer, id) != nullptr;
}

bool guide_npc_cell(void* map, int id, baked_route::Cell& cell)
{
    if (!r::kFieldController.is(map) || !mGuideFieldEntity || r::fEntityList.get() < 0 ||
        r::fPropEntityId.get() < 0)
        return false;
    const int count = unity::list_count(ref::rd<void*>(map, r::fEntityList));
    // The native lookup scans the ready controller's registry. Bound this
    // read before using it on a moving guide contact.
    if (count < 1 || count > 64) return false;
    auto* actor = ref::call<void*>(mGuideFieldEntity, map, id);
    if (!entity_is_active(actor)) return false;
    auto* property = entity_property(actor);
    if (!property || ref::rd<int>(property, r::fPropEntityId) != id ||
        object_type_of(property) != int(baked::ObjType::NPC)) return false;
    auto* transform = unity::transform(actor);
    return transform && baked_nav::cell_at(map, unity::local_position(transform), cell);
}

bool confirm_guide_npc(const void* observed_by, int id)
{
    if (!game::in(game::kFF6)) return false;
    auto* map = map_handle();
    auto* player = field::player();
    auto* controller = field::player_controller();
    const bool key = g_key_confirm && kKeyConfirm.is(controller);
    if (!r::kFieldController.is(map) || !unity::alive(player) || !mFacingIsMoving ||
        ref::call<bool>(mFacingIsMoving, player)) return false;
    if (key ? !autowalk_key_confirm_ready(player) : !(g_touch_action && kTouchConfirm.is(controller))) return false;
    auto* observer = ref::rd<void*>(map, fTargetObserver);
    if (!observer || observer != observed_by || ref::rd<void*>(observer, fObserverPlayer) != player)
        return false;
    auto* candidate = guide_npc(observer, id);
    if (!candidate || !entity_is_active(candidate) || !implements(candidate, r::kIInteractiveEntity) ||
        !call_virtual_bool(mCanAct, candidate)) return false;
    int direction = 0;
    while (direction < 4 && !faces(player, direction)) ++direction;
    if (direction == 4) return false;
    auto* transform = unity::transform(candidate);
    baked_route::Cell stance, contact;
    if (!transform || !baked_nav::player_cell(map, player, stance) ||
        !baked_nav::cell_at(map, unity::local_position(transform), contact)) return false;
    const int dx = contact.x - stance.x, dy = contact.y - stance.y;
    if ((dx || dy) && (dx != int(headings[direction].x) || dy != -int(headings[direction].y))) return false;
    // The fish can move between the native search and this owner frame.
    // Its current tile must still be under the player or in front of them.
    contact.layer = game_object_layer(candidate) - 9;
    const route_progress::InteractionTarget expected{contact, id, int(baked::ObjType::NPC)};
    return key ? confirm_key_contact(controller, map, expected, candidate) :
        confirm_touch_contact(controller, map, expected, candidate, candidate);
}

bool install_field_autowalk_confirm()
{
    if (!game::in(kNativeConfirmGames)) return false;
    const auto key = mKeyDown.ptr() && mMovingToDestination.ptr() &&
        hooks::attach(mFindConfirmTarget, &d_find_confirm_target, &o_find_target);
    auto* touch = il2cpp::find_method_overload(kTouchConfirm.get(), "TakeAction", 1, r::kIInteractiveEntity.get());
    if (!(key || touch) || !hooks::attach(mRequestEntityAction, &d_request_action, &o_request_action)) return false;
    g_key_confirm = key;
    g_touch_action = touch;
    return true;
}

bool autowalk_uses_key_confirm(void* controller)
{
    return game::in(game::kFF5) && g_key_confirm && kKeyConfirm.is(controller);
}

bool autowalk_key_confirm_ready(void* player)
{
    return !ref::call<bool>(mMovingToDestination, player);
}

bool confirm_autowalk_interaction(void* map, void* controller, void* player, int direction,
    const route_progress::InteractionTarget& expected, const void* identity, void* candidate)
{
    if (!player || !faces(player, direction) || g_confirm) return false;
    if (game::in(game::kFF5)) {
        return autowalk_uses_key_confirm(controller) ? confirm_key_contact(controller, map, expected, identity) :
            confirm_touch_contact(controller, map, expected, identity, candidate);
    }
    const auto action = mTakeAction.ptr();
    if (!candidate || !action) return false;
    try {
        reinterpret_cast<TakeAction>(action)(player, candidate, mTakeAction.get());
        return true;
    } catch (...) { ref::call_failed_note("Field.ConfirmAutowalkInteraction"); return false; }
}
}
