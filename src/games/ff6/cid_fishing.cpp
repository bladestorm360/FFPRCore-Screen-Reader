#include "cid_fishing.h"
#include "../../core/core.h"
#include "../../core/field/field_api.h"
#include "../../core/field/map_state.h"
#include "../../core/frame.h"
#include "../../core/hooks.h"
#include "../../core/refs.h"
#include "../../core/settings.h"
#include "../../core/system/system.h"

namespace ff6::cid_fishing {
namespace {
constexpr int kCabin = 191;
constexpr int kIslandStart = 297;
constexpr int kRecovered = 305;
constexpr int kDied = 525;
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
        if (event && settings::get_bool(preference, false) && field::current_map_id() == kCabin &&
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
}
