#include "cid_fishing.h"
#include "../../core/core.h"
#include "../../core/field/field_api.h"
#include "../../core/field/map_state.h"
#include "../../core/fieldnav/autowalk.h"
#include "../../core/frame.h"
#include "../../core/hooks.h"
#include "../../core/input/input.h"
#include "../../core/log.h"
#include "../../core/refs.h"
#include "../../core/settings.h"
#include "../../core/system/system.h"

namespace ff6::cid_fishing {
namespace {
namespace autowalk = ffpr::fieldnav::autowalk;
constexpr int kIslandStart = 297;
constexpr int kRecovered = 305;
constexpr int kDied = 525;
constexpr int kFastFishCaught = 301;
constexpr int kFastFishSpawned = 549;
constexpr int kScenarioVariable = 8;
constexpr int kHealth = 2;
// The native health ladder selects recovery above 255. Its final comparison
// comes after the timer charge and all carried fish have been processed.
constexpr int kRecoveryHealth = 256;
constexpr int kFirstHealthBranch = 62;

ref::Class kScript{"Last.Interpreter.Instructions.SystemCall", "Current", game::kFF6};
ref::Method mCheckHealth{kScript, "CheckHpAtCidTimer", 1};
ref::Class kBranch{"Last.Interpreter.Instructions", "Internal.Main", game::kFF6};
ref::Method mCompare{kBranch, "ComparisonOperation", 1};
ref::Class kCore{"Last.Interpreter", "Core", game::kFF6};
ref::Method mPC{kCore, "get_pc", 0};
ref::Class kInterpreter{"Last.Interpreter", "Integrator", game::kFF6};
ref::Field fScript{kInterpreter, "<scriptName>k__BackingField"};
ref::Field fFieldScript{kInterpreter, "isFieldScript"};
ref::Class kStorage{"Last.Interpreter", "DataStorage", game::kFF6};
ref::Method mSet{kStorage, "Set", 3};
using Command = int (*)(void*, const void*);
Command native_check_health, native_compare;
uint64_t attempt = 0;
uint64_t contact_generation = 0;
int contact_map = 0, contact_actor = -1;
bool contact_posted = false;
constexpr double kContactRetrySeconds = .06;
double contact_retry_at = 0;
bool contact_rejection_logged = false;

bool contact_context_ready(int map)
{
    return ffpr::system::is_field_navigation_ready() && !ffpr::system::input_transition_blocked() &&
        input::game_window_focused() && !menu_state::any_active() && !queries::is("ModMenu.IsOpen") &&
        !queries::is("MessageWindowPatches.IsInDialogue") && !queries::is("MessageChoice.IsOpen") &&
        field::current_map_id() == map;
}

bool contact_available(int actor)
{
    using field::map_state::ready_scenario_flag;
    if (ready_scenario_flag(kIslandStart) != 1 || ready_scenario_flag(kRecovered) != 0 ||
        ready_scenario_flag(kDied) != 0) return false;
    const auto held = ready_scenario_flag(kFastFishCaught);
    const auto spawned = ready_scenario_flag(kFastFishSpawned);
    return actor == fastest_fish ? held == 0 && spawned == 1 :
        actor == cid && (held == 1 || (held == 0 && spawned == 0));
}

void observe_contact(void* observer)
{
    if (contact_posted || !autowalk::following_guide_contact(contact_map, contact_actor) ||
        !ffpr::system::is_field_navigation_ready() || frame::now() < contact_retry_at) return;
    hooks::guarded("CidFishing.ObserveContact", [&] {
        if (!field::observed_guide_npc(observer, contact_actor)) return;
        contact_posted = true;
        const auto generation = contact_generation;
        const auto identity = reinterpret_cast<uintptr_t>(observer);
        frame::next_frame([generation, identity] {
            if (!contact_armed() || generation != contact_generation) return;
            const int map = contact_map, actor = contact_actor;
            if (!autowalk::following_guide_contact(map, actor) || !contact_context_ready(map) || !contact_available(actor)) {
                contact_posted = false;
                return;
            }
            // Confirm in the field controller and keep chasing if the game
            // declines. A queued event does not press Confirm in dialogue.
            const bool accepted = field::confirm_guide_npc(reinterpret_cast<const void*>(identity), actor);
            if (generation != contact_generation) return;
            if (accepted) {
                LOGF("[CidFishing] accepted field contact map %d actor %d", map, actor);
                if (autowalk::following_guide_contact(map, actor)) autowalk::cancel();
                cancel_contact();
            } else {
                if (!contact_rejection_logged) {
                    LOGF("[CidFishing] field contact map %d actor %d not accepted; continuing", map, actor);
                    contact_rejection_logged = true;
                }
                contact_retry_at = frame::now() + kContactRetrySeconds;
                contact_posted = false;
            }
        }, "FF6.CidFishing.Confirm");
    });
}

bool unresolved()
{
    return field::map_state::scenario_flag(kIslandStart) == 1 &&
        field::map_state::scenario_flag(kRecovered) == 0 &&
        field::map_state::scenario_flag(kDied) == 0;
}

bool cid_script()
{
    auto* interpreter = ref::instance(kInterpreter);
    return interpreter && ref::rd<bool>(interpreter, fFieldScript) &&
        ref::rd_str_bounded(interpreter, fScript, 24) == L"sc_e_0616";
}

int check_health(void* core, const void* method)
{
    const int result = native_check_health(core, method);
    if (frame::on_main_thread()) hooks::guarded("CidFishing.NativeHealthCheck", [&] {
        const auto event = ffpr::system::field_event_generation();
        if (event && settings::get_bool(preference, false) && field::current_map_id() == cabin &&
            cid_script() && unresolved()) attempt = event;
    });
    return result;
}

int compare_health(void* core, const void* method)
{
    if (frame::on_main_thread() && attempt) hooks::guarded("CidFishing.Resolve", [&] {
        if (ffpr::system::field_event_generation() != attempt) {
            attempt = 0;
            return;
        }
        if (ref::call<int>(mPC, core) != kFirstHealthBranch || !cid_script()) return;
        attempt = 0;
        if (!unresolved()) return;
        auto* storage = il2cpp::read_static_ptr(kStorage.get(), "instance");
        if (storage) ref::call_void(mSet, storage, kScenarioVariable, kHealth, kRecoveryHealth);
    });
    return native_compare(core, method);
}

int install()
{
    if (!game::is(game::Id::FF6) || !mSet || !mPC ||
        !hooks::attach(mCompare, &compare_health, &native_compare)) return 0;
    return 1 + hooks::attach(mCheckHealth, &check_health, &native_check_health);
}
core::Install registration{"FF6.CidFishing", &install, 110};
}

bool can_offer_auto_success()
{
    if (!native_check_health || !frame::on_main_thread() || !ffpr::system::is_field_navigation_ready()) return false;
    const auto map = field::current_map_id();
    if (map < 190 || map > 192) return false;
    return field::map_state::ready_scenario_flag(kIslandStart) == 1 &&
        field::map_state::ready_scenario_flag(kRecovered) == 0 &&
        field::map_state::ready_scenario_flag(kDied) == 0;
}

bool arm_contact(int map, int actor)
{
    if (!is_contact(map, actor) || !frame::on_main_thread() || !contact_context_ready(map) ||
        !contact_available(actor)) return false;
    if (contact_map == map && contact_actor == actor) return true;
    cancel_contact();
    if (!autowalk::set_guide_interaction_observer(&observe_contact, actor,
        [](void* map, field::baked_route::Cell& cell) {
            return field::current_map_id() == contact_map && field::guide_npc_cell(map, contact_actor, cell);
        })) return false;
    contact_map = map;
    contact_actor = actor;
    LOGF("[CidFishing] armed field contact map %d actor %d", map, actor);
    return true;
}

bool contact_armed() { return contact_actor >= 0; }

void cancel_contact()
{
    if (!contact_armed()) return;
    ++contact_generation;
    contact_map = 0;
    contact_actor = -1;
    contact_posted = false;
    contact_retry_at = 0;
    contact_rejection_logged = false;
    autowalk::set_guide_interaction_observer(nullptr);
}
}
