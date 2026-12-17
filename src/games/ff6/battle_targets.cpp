// Legacy FFVI ally group reader. The shared command reader supplies the single
// targets and owns enemy groups, including the pool displayed for random
// targeting. Those enemy entry methods have one speech producer.
//
// Folded body: BattleTargetSelectController.ShowWindow shares its RVA with 9 other methods in
// FF6 (x10, as in every game): the detour class-checks self. The core chains its own ShowWindow
// and SelectContent subscribers on the same addresses. Every *AllInit RVA is unique.
#include <cstdint>
#include "../../core/core.h"
#include "../../core/hooks.h"
#include "../../core/il2cpp.h"
#include "../../core/modtext.h"
#include "../../core/refs.h"
#include "../../core/say.h"
#include "../../core/battle/battle_util.h"
#include "../../core/battle/battle.h"

namespace ffpr::ff6 {
namespace {

ref::Class  kTargetSelect{"Last.UI.KeyInput", "BattleTargetSelectController", game::kFF6};
ref::Method mPlayerAllInit{kTargetSelect, "PlayerAllInit", 0};
ref::Method mSideAttackPlayerAllInit{kTargetSelect, "SideAttackPlayerAllInit", 0};
ref::Method mShowWindow{kTargetSelect, "ShowWindow", 1};

enum class Mode { None, SinglePlayer, SingleEnemy, AllPlayers };
Mode g_mode = Mode::None;
int g_index = -1;

/// TargetChanged: true when (mode, index) differs from the last, recording it.
bool target_changed(Mode mode, int index = -1)
{
    if (g_mode == mode && g_index == index) return false;
    g_mode = mode;
    g_index = index;
    return true;
}

void reset_state()
{
    g_mode = Mode::None;
    g_index = -1;
}

void all_players()
{
    hooks::guarded("FF6.BattleTarget.AllPlayers", [] {
        if (target_changed(Mode::AllPlayers)) {
            battle::reset_target_focus();
            ffpr::say(T(L"All allies"), true);
        }
    });
}

using V_t = void (*)(void* self, const void* mi);
using VB_t = void (*)(void* self, bool b, const void* mi);
using Sel_t = void (*)(void* self, void* list, int32_t index, const void* mi);

V_t o_PlayerAllInit;
void d_PlayerAllInit(void* self, const void* mi)
{
    o_PlayerAllInit(self, mi);
    all_players();
}

V_t o_SideAttackPlayerAllInit;
void d_SideAttackPlayerAllInit(void* self, const void* mi)
{
    o_SideAttackPlayerAllInit(self, mi);
    all_players();
}

VB_t o_ShowWindow;
void d_ShowWindow(void* self, bool show, const void* mi)
{
    o_ShowWindow(self, show, mi);
    if (self && kTargetSelect.is(self)) reset_state();   // folded body: 10 methods
}

Sel_t o_SelectPlayer;
void d_SelectPlayer(void* self, void* list, int32_t index, const void* mi)
{
    o_SelectPlayer(self, list, index, mi);
    target_changed(Mode::SinglePlayer, index);   // the core speaks it
}

Sel_t o_SelectEnemy;
void d_SelectEnemy(void* self, void* list, int32_t index, const void* mi)
{
    o_SelectEnemy(self, list, index, mi);
    target_changed(Mode::SingleEnemy, index);   // the core speaks it
}

int install()
{
    int n = 0;
    n += hooks::attach(mPlayerAllInit, &d_PlayerAllInit, &o_PlayerAllInit) ? 1 : 0;
    // The shared battle command reader owns the enemy group entries,
    // including the random-target cursor and side-attack variant.
    n += hooks::attach(mSideAttackPlayerAllInit, &d_SideAttackPlayerAllInit, &o_SideAttackPlayerAllInit) ? 1 : 0;
    n += hooks::attach(mShowWindow, &d_ShowWindow, &o_ShowWindow) ? 1 : 0;
    il2cpp::Class* k = kTargetSelect.get();
    if (il2cpp::Method* m = battle::find_method_param_type(k, "SelectContent", 2, 0, "BattlePlayerData"))
        n += hooks::attach_addr(il2cpp::method_pointer(m), "FF6 BattleTargetSelectController.SelectContent(Player)",
                                reinterpret_cast<void*>(&d_SelectPlayer), reinterpret_cast<void**>(&o_SelectPlayer)) ? 1 : 0;
    if (il2cpp::Method* m = battle::find_method_param_type(k, "SelectContent", 2, 0, "BattleEnemyData"))
        n += hooks::attach_addr(il2cpp::method_pointer(m), "FF6 BattleTargetSelectController.SelectContent(Enemy)",
                                reinterpret_cast<void*>(&d_SelectEnemy), reinterpret_cast<void**>(&o_SelectEnemy)) ? 1 : 0;
    return n;
}

core::Install s_install{"FF6.BattleTargets", &install, 511, game::kFF6};

} // namespace
} // namespace ffpr::ff6
