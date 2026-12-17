// Ports FF1 Patches/BattleCommandPatches.cs: "X's turn", the command menu, and target selection
// (initial focus on state entry and cursor moves), with the command back-out re-announce.
//
// All classes are Last.UI.KeyInput and exist in all five games with these names.
// Folded body: BattleTargetSelectController.ShowWindow shares its RVA with 9 other methods in every
// game (x10), so the detour class-checks self. Every other hooked RVA is unique.
// SelectContent has two 2-argument overloads (IEnumerable<BattlePlayerData> / <BattleEnemyData>);
// they are told apart by the first parameter's type name, as the C# code did.
//
// FF6: every hooked method has FF6's FF1-FF5 signature (dump.cs). FF6 also enters single-ally
// targeting in side attacks through SideAttackPlayerInit / EnemySideAttackPlayerInit, which, like
// PlayerInit, do not call SelectContent (GameAssembly.dll), so they get PlayerInit's initial read
// (FF6-only refs, unique RVAs). Their enemy-side counterparts call SelectContent(enemy) themselves.
#include <string>
#include <vector>
#include "battle_internal.h"
#include "battle.h"
#include "battle_util.h"
#include "../core.h"
#include "../dedup.h"
#include "../frame.h"
#include "../hooks.h"
#include "../log.h"
#include "../modtext.h"
#include "../say.h"
#include "../settings.h"
#include "../ui/preferences.h"
#include "../text.h"
#include "../ui_util.h"
#include "../unity.h"
#include "../displayed_ui.h"
#include "../field/object_cache.h"

namespace ffpr::battle {
namespace {

ref::Class kCmdSelect{"Last.UI.KeyInput", "BattleCommandSelectController"};
ref::Method mSetCommandData{kCmdSelect, "SetCommandData", 3};
ref::Method mSetCursor{kCmdSelect, "SetCursor", 1};
// ATB data preparation precedes the actual command-input state. This unique
// native entry enables the command controls; its rooted child owns the actor.
// Current IV/V/VI bodies/field layout are hash-qualified in the ATB topic.
ref::Class kReadyInfo{"Last.UI.KeyInput","BattleInfomationController",game::kFF4|game::kFF5|game::kFF6};
ref::Method mCommandSelectInit{kReadyInfo,"CommandSelectInit",0};
ref::Field fReadyCommand{kReadyInfo,"commandSelectController"}, fCommandActor{kCmdSelect,"targetData"},
           fCommandCursor{kCmdSelect,"selectCursor"};
// FFVI can close its target information and return to EnemysUpdate,
// which still calls SelectContent before handing the frame back to the game.
ref::Class kTargetInputFF6{"Last.UI.KeyInput","BattleInfomationController",game::kFF6};
ref::Method mTargetInputInit{kTargetInputFF6,"TargetSelectInit",0},
            mTargetInputExit{kTargetInputFF6,"TargetSelectExit",0};
// Exact accepted-command callback, before the original forwards the action list
// and tears down its menu. Non-targeting abilities reach this callback directly;
// OnCommandSelect inlines CommandDone, so hooking that helper would miss them.
// All six bodies are unique; generated suffixes differ in IV, V and VI.
ref::Class kCommit123{"Last.UI.KeyInput","BattleMenuController",game::kFF1|game::kFF2|game::kFF3};
ref::Class kCommit4{"Last.UI.KeyInput","BattleMenuController",game::kFF4};
ref::Class kCommit5{"Last.UI.KeyInput","BattleMenuController",game::kFF5};
ref::Class kCommit6{"Last.UI.KeyInput","BattleMenuController",game::kFF6};
ref::Method mCommit123{kCommit123,"<CommandSelectingInit>b__71_0",1};
ref::Method mCommit4{kCommit4,"<CommandSelectingInit>b__73_0",1};
ref::Method mCommit5{kCommit5,"<CommandSelectingInit>b__72_0",1};
ref::Method mCommit6{kCommit6,"<CommandSelectingInit>b__77_0",1};
ref::Field fContentList{kCmdSelect, "contentList"};
ref::Class kCmdContent{"Last.UI.KeyInput", "BattleCommandSelectContentController"};
ref::Field fTargetCommand{kCmdContent, "<TargetCommand>k__BackingField"};

ref::Class kTargetSelect{"Last.UI.KeyInput", "BattleTargetSelectController"};
ref::Method mShowWindow{kTargetSelect, "ShowWindow", 1};
ref::Method mEnemysInit{kTargetSelect, "EnemysInit", 0};
ref::Method mPlayerInit{kTargetSelect, "PlayerInit", 0};
// These native group-target entry phases exist in every game, including ATB games.
ref::Method mPlayerAll{kTargetSelect, "PlayerAllInit", 0}, mEnemyAll{kTargetSelect, "EnemyAllInit", 0};
ref::Method mAll{kTargetSelect, "AllInit", 0};
ref::Field fSelectCursor{kTargetSelect, "selectCursor"};
ref::Field fEnemyDataList{kTargetSelect, "enemyDataList"};
ref::Field fTargetPlayerList{kTargetSelect, "<TargetPlayerList>k__BackingField"};
ref::Field fTargetEnamyList{kTargetSelect, "<TargetEnamyList>k__BackingField"};
ref::Class kTargetSelectATB{"Last.UI.KeyInput", "BattleTargetSelectController", game::kFF4 | game::kFF5 | game::kFF6};
ref::Field fSelectedEnemyId{kTargetSelectATB, "selectEnemyUniqueId"};
ref::Field fEnemyUniqueId{kBattleEnemyData, "<UniqueId>k__BackingField"};
ref::Class kTargetSelectFF6{"Last.UI.KeyInput", "BattleTargetSelectController", game::kFF6};
ref::Method mSideAttackPlayerInit{kTargetSelectFF6, "SideAttackPlayerInit", 0};
ref::Method mEnemySideAttackPlayerInit{kTargetSelectFF6, "EnemySideAttackPlayerInit", 0};
ref::Method mSidePlayerAll{kTargetSelectFF6, "SideAttackPlayerAllInit", 0},
            mSideEnemyAll{kTargetSelectFF6, "EnemySideAttackEnemyAllInit", 0};
ref::Field fRangeType{kTargetSelectFF6, "rangeType"};
constexpr int kRandomEnemy = 13; // FFVI AbilityRangeType::RandomEnemy.
ref::Class kTargetUtility{"Last.Systems", "BattleTargetSelectUtility", game::kFF6};
ref::Method mPlayerSideOnly{kTargetUtility, "IsPlayerSingleSideAll", 1},
            mEnemySideOnly{kTargetUtility, "IsEnemySingleSideAll", 1};

ref::Class kTransform{"UnityEngine", "Transform"};

// lastCharacterId (character identity) and lastAnnouncedCmdMesId (command identity: the menu has
// two pages and left/right switches page while the index stays, so the index cannot be used).
constexpr const char* kTurnCtx = "BattleCommand.Turn";
constexpr const char* kCommandCtx = "BattleCommand.Command";

// Command-announce window: opened by native input entry in ATB, SetCommandData
// elsewhere ("X's turn"); closed by the
// SetCommandData prefix and by ShowWindow(false) (the actor's commit/teardown, where the spurious
// "Attack" bursts fire). SetCursor only announces while it is open.
// The accepted-action callback also closes it before a command without targeting
// resets the cursor; Unity remains active until the later native actor handoff.
bool g_command_turn_ready = false;

// Cached target controller (identity only; re-checked with unity::alive before use).
void* g_cached_target_controller = nullptr;

// Command back-out re-announce one-shot. Armed when the player leaves the command menu for a
// sub-context (targeting, the magic/item list). When set, SetCursor does not announce inline: a
// commit's teardown burst is identical to a cancel return at that instant, so the split is made
// one frame later from observed state.
bool g_command_reannounce_pending = false;
// Bumped on every SetCursor: a later cursor event supersedes a pending deferred re-announce.
int g_reannounce_gen = 0;
// Bumped in the SetCommandData prefix: new data retires an older cancel callback.
int g_set_command_data_seq = 0;

// Initial-target read generation: bumped by each target state entry and by ShowWindow(false).
int g_target_read_gen = 0;
bool g_target_closing = false; // FFVI's final SelectContent cannot reopen target input
// Bumped each time the enemy SelectContent hook observes a ready focus. In FF2-FF5, EnemysInit calls the enemy
// SelectContent itself (KeyInput EnemysInit +0x139 / +0x148 in each GameAssembly.dll; FF1's does
// not), so the entry target was spoken by that hook and again by the initial read. EnemysInit
// compares this around its original: the initial read runs only when the game's own call spoke
// nothing (one event, one line; an identity check, not a text comparison).
int g_enemy_spoken_seq = 0;
int g_player_spoken_seq = 0;
// FF6's existing (side, index) focus guard belongs at the single-target producer too:
// EnemysUpdate tail-calls SelectContent every frame, without a new focus event.
int g_target_focus_side = -1, g_target_focus_index = -1;
void* g_target_focus_unit = nullptr;
bool same_target_focus(bool enemy, int index, void* unit)
{
    return game::is(game::Id::FF6) && (enemy ? 1 : 0) == g_target_focus_side &&
        index == g_target_focus_index && unit == g_target_focus_unit;
}
bool changed_target_focus(bool enemy, int index, void* unit)
{
    // Every title supplies the current target to the on-demand reader.
    // Only FFVI's per-frame refresh uses the existing speech guard.
    if (same_target_focus(enemy, index, unit)) return false;
    const int side = enemy ? 1 : 0;
    g_target_focus_side = side; g_target_focus_index = index; g_target_focus_unit = unit;
    return true;
}
// Frames a pending initial-target read may wait for the cursor and list.
constexpr int kTargetReadMaxFrames = 10;

void* content_list(void* controller) { return controller ? ref::rd<void*>(controller, fContentList) : nullptr; }

/// Announces the command at contentList[index] (name + "(X of Y)" over the active slots), deduped
/// by command id.
void announce_command_at(void* list, int index)
{
    // Active Unity objects outlive native battle ownership while returning to
    // title. Teardown cursor resets are not selectable command events.
    if (!in_battle()) return;
    int count = unity::list_count(list);
    if (count <= 0 || count > 64) return;
    if (index < 0 || index >= count) return;
    void* cc = unity::list_at(list, index);
    // Ready entry may precede a later cursor reset. An inactive old-page slot
    // is not the current rendered command even if its data object remains.
    if (!cc || !unity::active_in_hierarchy(cc)) return;
    void* command = ref::rd<void*>(cc, fTargetCommand);
    if (!command) return;
    std::wstring mes_id = command_mes_id(command);
    if (blank(mes_id)) return;

    std::wstring name = message(mes_id);
    if (blank(name)) return;
    name = strip_icon(name);

    // Count populated AND active slots on the current page (contentList is a fixed slot list; a
    // stale Extra-page leftover must not inflate it).
    int visible = 0;
    for (int i = 0; i < count; ++i) {
        void* c = unity::list_at(list, i);
        if (!c) continue;
        if (ref::rd<void*>(c, fTargetCommand) && unity::active_in_hierarchy(c)) ++visible;
    }
    if (visible <= 0) visible = count;

    name = ui::menu_position(name, index, visible);
    if (!dedup::text(kCommandCtx, mes_id, dedup::Scope::Session)) return;
    // Command selection doesn't interrupt: it queues after the turn announcement.
    ffpr::say(name, false);
}

/// CheckAndUpdateTargetSelectionActive: verifies the target flag against the controller's view.
bool check_and_update_target_selection_active()
{
    // Fast path: the flag is set by the SelectContent hooks, so a false flag is trusted.
    if (!state_active(menu_state::BATTLE_TARGET)) return false;

    if (!g_cached_target_controller || !unity::alive(g_cached_target_controller))
        g_cached_target_controller = field::cache::get(kTargetSelect);
    if (!g_cached_target_controller) {
        set_target_selection_active(false);
        return false;
    }

    // Active children (the view is shown)?
    const bool actually_active = displayed::visible(displayed::field(g_cached_target_controller, "view"));
    if (!actually_active) set_target_selection_active(false);
    return state_active(menu_state::BATTLE_TARGET);
}

bool announce_player_target(void* list, int index)
{
    if (!in_battle()) return false;
    std::vector<void*> targets;
    if (!unity::enumerate_bounded(list, targets, 64)) return false;
    int count = static_cast<int>(targets.size());
    if (count == 0) return false;
    if (index < 0 || index >= count) return false;
    void* player = targets[static_cast<size_t>(index)];
    if (!player) return false;
    if (same_target_focus(false, index, player)) return true;

    std::wstring announcement = displayed_player(player);
    if (announcement.empty()) return false;
    if (!changed_target_focus(false, index, player)) return true;
    announcement = ui::menu_position(announcement, index, count);

    // Entering targeting = left the command menu: arm the back-out re-announce. Safe on commit:
    // SetCursor's target-active check returns before consuming it while the target view is shown.
    g_command_reannounce_pending = true;
    ffpr::say(announcement, true);
    return true;
}

/// True once a ready focus was observed, including a repeated FF6 refresh.
bool announce_enemy_target(void* list, int index)
{
    if (!in_battle()) return false;
    std::vector<void*> targets;
    if (!unity::enumerate_bounded(list, targets, 64)) return false;
    int count = static_cast<int>(targets.size());
    if (count == 0) return false;
    if (index < 0 || index >= count) return false;
    void* enemy = targets[static_cast<size_t>(index)];
    if (!enemy) return false;
    if (same_target_focus(true, index, enemy)) return true;

    std::wstring name = T(L"Unknown");
    std::wstring localized = enemy_name(enemy);
    if (!localized.empty()) name = localized;

    // Several enemies with the same name: append A, B, C... by position in the group.
    std::wstring announcement = name;
    int same_name_count = 0;
    int position_in_group = 0;
    for (int i = 0; i < count; ++i) {
        void* other = targets[static_cast<size_t>(i)];
        if (!other) continue;
        std::wstring other_name = enemy_name(other);
        if (!other_name.empty() && other_name == name) {
            ++same_name_count;
            if (i < index) ++position_in_group;
        }
    }
    if (same_name_count > 1) {
        announcement += L" ";
        announcement.push_back(static_cast<wchar_t>(L'A' + position_in_group));
    }

    // The optional HP modes are a scoped user-approved disclosure. Parameter conditions
    // remain excluded; displayed Libra/Scan text follows the native message reader.
    announcement += optional_enemy_hp(enemy);
    announcement = ui::menu_position(announcement, index, count);

    if (!changed_target_focus(true, index, enemy)) return true;
    g_command_reannounce_pending = true;
    ffpr::say(announcement, true);
    return true;
}

/// Announces the focused target if the cursor and target list are ready. True once it spoke (or
/// can never speak for this instance), false to retry.
bool try_read_initial_target(void* instance, bool is_enemy)
{
    if (!in_battle()) return true; // ownership ended: finish the bounded retry
    void* controller = instance;
    if (!controller || !unity::alive(controller)) return true;
    observe_target_party(displayed::field(controller, "playerInfomationController"));

    // Attack can keep this controller inactive while its independently rooted
    // party rows/cursor remain displayed. The producer's exact owner is still
    // authoritative; an active spell/item instance may describe another target.

    void* cursor = ref::rd<void*>(controller, fSelectCursor);
    if (!cursor) return false;
    int index = ui::cursor_index(cursor);
    if (index < 0) return false;

    if (is_enemy) {
        void* list = ref::rd<void*>(controller, fEnemyDataList);
        std::vector<void*> targets;
        if (!unity::enumerate_bounded(list, targets, 64) || targets.empty()) list = ref::rd<void*>(controller, fTargetEnamyList);
        if (!unity::enumerate_bounded(list, targets, 64) || index >= static_cast<int>(targets.size())) return false;
        return announce_enemy_target(list, index);
    } else {
        // Native PlayerInit filters this command's TargetPlayerList and places
        // its cursor from that list. playerDataList is a prior SelectContent/
        // click cache and can still contain the last self-targeting item. An
        // unready current list must use the existing bounded retry, never that
        // stale cache. Cursor movement retains its actual native supplied list.
        return announce_player_target(ref::rd<void*>(controller, fTargetPlayerList), index);
    }
    return true;
}

/// The single-target state's Init sets the cursor index, so this normally speaks at once; when the
/// cursor/list are not ready yet a bounded retry (started from this event) waits for them.
void begin_initial_target_read(void* instance, bool is_enemy)
{
    if (!in_battle() || g_target_closing) { ++g_target_read_gen; return; }
    if (kTargetSelect.is(instance)) {
        g_cached_target_controller = instance;
        field::cache::register_object(kTargetSelect, instance);
    }
    int gen = ++g_target_read_gen;
    if (try_read_initial_target(instance, is_enemy)) return;
    frame::every_frame(
        [instance, is_enemy, gen] {
            if (gen != g_target_read_gen) return false;   // superseded, or the window closed
            return !try_read_initial_target(instance, is_enemy);
        },
        "BattleTarget.InitialRead", kTargetReadMaxFrames);
}

void begin_target_entry()
{
    // ATB can leave and re-enter a target state while its window and cursor
    // objects stay alive. Start a new focus episode at native state entry,
    // before Init can call SelectContent with the same unit and index.
    ++g_target_read_gen;
    g_target_closing = false;
    reset_target_focus();
}

void end_target_input()
{
    g_target_closing = game::is(game::Id::FF6);
    ++g_target_read_gen;
    g_cached_target_controller = nullptr;
    reset_target_focus();
    set_target_selection_active(false);
}

using TargetInput_t = void (*)(void*, const void*);
TargetInput_t o_TargetInputInit, o_TargetInputExit;
void d_TargetInputInit(void* self, const void* mi)
{
    // The parent state opens input for all target modes, including FFVI's
    // two side-enemy initializers which call SelectContent themselves.
    g_target_closing = false;
    o_TargetInputInit(self,mi);
}
void d_TargetInputExit(void* self, const void* mi)
{
    hooks::guarded("Battle.TargetInputExit", [] { end_target_input(); });
    o_TargetInputExit(self,mi);
}

// --- SetCommandData (prefix + postfix) ----------------------------------------------------------
using SetCommandData_t = void (*)(void* self, void* data, void* targets, void* items, const void* mi);
SetCommandData_t o_SetCommandData;
using CommandCommit_t=void(*)(void* self,void* actions,const void* mi);
CommandCommit_t o_CommandCommit=nullptr;
void d_CommandCommit(void* self,void* actions,const void* mi) {
    hooks::guarded("Battle.CommandCommitted",[] {
        g_command_turn_ready=false;
        g_command_reannounce_pending=false;
        ++g_reannounce_gen; // retire an already-queued cancel-return read
        if (game::is(game::Id::FF6)) end_target_input();
        // Native acceptance ends this character's command episode. The same
        // character can become ready next (common with ATB or one survivor).
        dedup::reset(kTurnCtx);
        state_set(menu_state::BATTLE_COMMAND,false);
    });
    // Original may synchronously begin the next actor. A postfix must not close
    // that new actor's legitimate window or suppress its initial command.
    o_CommandCommit(self,actions,mi);
}

bool admit_command_turn(void* data)
{
    if(!in_battle()||!data)return false;
    g_command_turn_ready=true;
    set_current_actor(data);
    // Ownership is a native phase fact, independent from the local repeat
    // guard. A cancel/re-entry still owns input even without another turn read.
    state_set(menu_state::BATTLE_COMMAND,true);
    set_last_selected_command_index(-1);
    state_set(menu_state::BATTLE_MAGIC,false);
    state_set(menu_state::BATTLE_ITEM,false);
    const int character=character_id(data);
    const auto name=character_name(data);
    if(name.empty()||!dedup::index(kTurnCtx,character,dedup::Scope::Session))return true;
    dedup::reset(kCommandCtx); // initial command belongs to this newly admitted turn
    const bool opening_turn=formation_first_turn();
    ffpr::say(TF(L"{0}'s turn",{name}),ui::prefs::interrupt_character_turn_enabled()&&!opening_turn);
    return true;
}

void d_SetCommandData(void* self, void* data, void* targets, void* items, const void* mi)
{
    hooks::guarded("BattleCommandSelectController.SetCommandData.prefix", [] {
        // Close the command-announce window before the body runs: the cursor resets it fires during
        // the actor handoff are suppressed.
        g_command_turn_ready = false;
        dedup::reset(kCommandCtx);
        g_command_reannounce_pending = false;   // never carry a back-out arm across the handoff
        ++g_set_command_data_seq;               // a new native data admission
    });
    o_SetCommandData(self, data, targets, items, mi);
    hooks::guarded("BattleCommandSelectController.SetCommandData", [&] {
        if (!in_battle()) return;
        if (kCmdSelect.is(self)) field::cache::register_object(kCmdSelect, self);
        if(!game::in(game::kFF4|game::kFF5|game::kFF6))admit_command_turn(data);
    });
}

using CommandSelectInit_t=void(*)(void*,const void*);
CommandSelectInit_t o_CommandSelectInit=nullptr;
void d_CommandSelectInit(void* self,const void* mi)
{
    o_CommandSelectInit(self,mi);
    hooks::guarded("Battle.CommandInputReady",[&] {
        if(!in_battle()||!self)return;
        void* command=ref::rd<void*>(self,fReadyCommand);
        if(!unity::alive(command)||!kCmdSelect.is(command))return;
        field::cache::register_object(kCmdSelect,command);
        // Native initialization can set its cursor before this postfix opens
        // speech. Read the ready focus now, after the character; the existing
        // command-event guard absorbs a later unchanged SetCursor callback.
        if(admit_command_turn(ref::rd<void*>(command,fCommandActor)))
            announce_command_at(content_list(command),ui::cursor_index(ref::rd<void*>(command,fCommandCursor)));
    });
}

// --- SetCursor (postfix) ------------------------------------------------------------------------
using SetCursor_t = void (*)(void* self, int32_t index, const void* mi);
SetCursor_t o_SetCursor;

void d_SetCursor(void* self, int32_t index, const void* mi)
{
    o_SetCursor(self, index, mi);
    hooks::guarded("BattleCommandSelectController.SetCursor", [&] {
        if (!self) return;
        int my_gen = ++g_reannounce_gen;
        if (!in_battle()) return;

        // The cursor resets to Attack one frame before the menu goes inactive at end of turn.
        if (!unity::active_in_hierarchy(self)) return;
        // Turn-window gate: only between "X's turn" and the next SetCommandData prefix.
        if (!g_command_turn_ready) return;

        state_set(menu_state::BATTLE_COMMAND, true);
        set_last_selected_command_index(index);
        state_set(menu_state::BATTLE_MAGIC, false);
        state_set(menu_state::BATTLE_ITEM, false);

        // Targeting active: do not announce commands.
        if (check_and_update_target_selection_active()) return;

        // Back-out re-announce: defer one frame and announce only if no commit signal appeared.
        if (g_command_reannounce_pending) {
            g_command_reannounce_pending = false;
            void* controller = self;
            int idx = index;
            int seq = g_set_command_data_seq;
            frame::next_frame(
                [controller, idx, my_gen, seq] {
                    if (!in_battle()) return;                       // native field/title return
                    if (my_gen != g_reannounce_gen) return;         // a newer cursor event superseded it
                    if (!g_command_turn_ready) return;              // a commit's ShowWindow(false)
                    if (seq != g_set_command_data_seq) return;      // a turn handoff: a commit
                    if (!unity::alive(controller) || !unity::active_in_hierarchy(controller)) return;
                    // A genuine cancel-return: clear the dedup once so the focused command speaks.
                    dedup::reset(kCommandCtx);
                    announce_command_at(content_list(controller), idx);
                },
                "BattleCommand.Reannounce");
            return;
        }

        announce_command_at(content_list(self), index);
    });
}

// --- SelectContent (postfix), player and enemy overloads ----------------------------------------
using SelectContent_t = void (*)(void* self, void* list, int32_t index, const void* mi);
SelectContent_t o_SelectPlayer;
SelectContent_t o_SelectEnemy;

void d_SelectPlayer(void* self, void* list, int32_t index, const void* mi)
{
    const int generation = g_target_read_gen;
    o_SelectPlayer(self, list, index, mi);
    hooks::guarded("BattleTargetSelectController.SelectContent(Player)", [&] {
        if (g_target_closing || !in_battle() || (generation != g_target_read_gen && game::is(game::Id::FF6))) return;
        observe_target_party(displayed::field(self, "playerInfomationController"));
        if (kTargetSelect.is(self)) { g_cached_target_controller = self; field::cache::register_object(kTargetSelect, self); }
        set_target_selection_active(true);
        if (announce_player_target(list, index)) ++g_player_spoken_seq;
    });
}

void d_SelectEnemy(void* self, void* list, int32_t index, const void* mi)
{
    const int generation = g_target_read_gen;
    o_SelectEnemy(self, list, index, mi);
    hooks::guarded("BattleTargetSelectController.SelectContent(Enemy)", [&] {
        if (g_target_closing || !in_battle() || (generation != g_target_read_gen && game::is(game::Id::FF6))) return;
        if (kTargetSelect.is(self)) { g_cached_target_controller = self; field::cache::register_object(kTargetSelect, self); }
        set_target_selection_active(true);
        if (announce_enemy_target(list, index)) ++g_enemy_spoken_seq;
    });
}

// --- ShowWindow (prefix; folded body, class-checked) --------------------------------------------
using ShowWindow_t = void (*)(void* self, bool is_show, const void* mi);
ShowWindow_t o_ShowWindow;

void d_ShowWindow(void* self, bool is_show, const void* mi)
{
    hooks::guarded("BattleTargetSelectController.ShowWindow", [&] {
        if (!kTargetSelect.is(self)) return;
        const bool selected = is_show && in_battle();
        if (selected) {
            g_target_closing = false;
            reset_target_focus();
            g_cached_target_controller = self;
            field::cache::register_object(kTargetSelect, self);
            set_target_selection_active(true);
        } else {
            // Hide = the actor committed / target torn down: close the command-announce window and
            // drop any pending initial-target read.
            g_command_turn_ready = false;
            end_target_input();
        }
    });
    o_ShowWindow(self, is_show, mi);
}

// --- EnemysInit / PlayerInit (postfix): single-target state entry -------------------------------
using Init_t = void (*)(void* self, const void* mi);
Init_t o_EnemysInit;
Init_t o_PlayerInit;
Init_t o_PlayerAll, o_EnemyAll;
Init_t o_All, o_SidePlayerAll, o_SideEnemyAll;
void announce_group(void* self, std::wstring label) {
    if (!in_battle()) return;
    if (!kTargetSelect.is(self)) return;
    g_cached_target_controller = self; field::cache::register_object(kTargetSelect, self);
    g_command_reannounce_pending = true;
    ++g_target_read_gen; reset_target_focus(); set_target_selection_active(true);
    ffpr::say(label, true);
}
void d_PlayerAll(void* self, const void* mi)
{
    o_PlayerAll(self, mi);
    hooks::guarded("BattleTarget.PlayerAll", [self] {
        announce_group(self, T(L"All allies"));
    });
}
void d_EnemyAll(void* self, const void* mi)
{
    o_EnemyAll(self, mi);
    hooks::guarded("BattleTarget.EnemyAll", [self] {
        if (!in_battle()) return;
        // FFVI uses the group cursor to confirm random targeting. The cursor
        // set is the pool of possible targets, not the set the skill will hit.
        const bool random_enemy = kTargetSelectFF6.is(self) && ref::rd<int32_t>(self, fRangeType) == kRandomEnemy;
        announce_group(self, T(random_enemy ? L"One random enemy" : L"All enemies"));
    });
}
void d_All(void* self, const void* mi) {
    o_All(self, mi);
    hooks::guarded("BattleTarget.All", [self] { announce_group(self, T(L"All allies and enemies")); });
}
void d_SidePlayerAll(void* self, const void* mi) {
    o_SidePlayerAll(self, mi);
    hooks::guarded("BattleTarget.SidePlayerAll", [self] {
        if (!in_battle() || !kTargetSelectFF6.is(self)) return;
        const bool side_only = ref::call_static<bool>(mPlayerSideOnly, ref::rd<int32_t>(self, fRangeType));
        announce_group(self, T(side_only ? L"All allies on this side" : L"All allies"));
    });
}
void d_SideEnemyAll(void* self, const void* mi) {
    o_SideEnemyAll(self, mi);
    hooks::guarded("BattleTarget.SideEnemyAll", [self] {
        if (!in_battle() || !kTargetSelectFF6.is(self)) return;
        const int range = ref::rd<int32_t>(self, fRangeType);
        if (range == kRandomEnemy) {
            announce_group(self, T(L"One random enemy"));
            return;
        }
        const bool side_only = ref::call_static<bool>(mEnemySideOnly, range);
        announce_group(self, T(side_only ? L"All enemies on this side" : L"All enemies"));
    });
}

void d_EnemysInit(void* self, const void* mi)
{
    begin_target_entry();
    const int spoken_before = g_enemy_spoken_seq;
    o_EnemysInit(self, mi);
    hooks::guarded("BattleTargetSelectController.EnemysInit", [&] {
        if (g_enemy_spoken_seq != spoken_before) {
            ++g_target_read_gen;   // the game's own SelectContent spoke the entry target
            return;
        }
        begin_initial_target_read(self, true);
    });
}

void d_PlayerInit(void* self, const void* mi)
{
    begin_target_entry();
    const int before = g_player_spoken_seq;
    o_PlayerInit(self, mi);
    hooks::guarded("BattleTargetSelectController.PlayerInit", [&] {
        if (before != g_player_spoken_seq) { ++g_target_read_gen; return; }
        begin_initial_target_read(self, false);
    });
}

// FF6 side attacks: the same single-ally state entry as PlayerInit.
Init_t o_SideAttackPlayerInit;
Init_t o_EnemySideAttackPlayerInit;

void d_SideAttackPlayerInit(void* self, const void* mi)
{
    begin_target_entry();
    o_SideAttackPlayerInit(self, mi);
    hooks::guarded("BattleTargetSelectController.SideAttackPlayerInit", [&] { begin_initial_target_read(self, false); });
}

void d_EnemySideAttackPlayerInit(void* self, const void* mi)
{
    begin_target_entry();
    o_EnemySideAttackPlayerInit(self, mi);
    hooks::guarded("BattleTargetSelectController.EnemySideAttackPlayerInit",
                   [&] { begin_initial_target_read(self, false); });
}

int install()
{
    actions::define("BattleCommandPatches.ClearCachedTargetController", [] { clear_cached_target_controller(); });
    // Game modules with their own battle submenus (FF3's spell list) call this on open.
    actions::define("BattleCommandPatches.NotifyCommandSubmenuActive", [] { notify_command_submenu_active(); });

    int n = 0;
    n += hooks::attach(mSetCommandData, &d_SetCommandData, &o_SetCommandData) ? 1 : 0;
    n += hooks::attach(mCommandSelectInit,&d_CommandSelectInit,&o_CommandSelectInit)?1:0;
    n += hooks::attach(mTargetInputInit,&d_TargetInputInit,&o_TargetInputInit)?1:0;
    n += hooks::attach(mTargetInputExit,&d_TargetInputExit,&o_TargetInputExit)?1:0;
    n += hooks::attach(mSetCursor, &d_SetCursor, &o_SetCursor) ? 1 : 0;
    auto& committed=game::in(game::kFF1|game::kFF2|game::kFF3)?mCommit123:
        game::is(game::Id::FF4)?mCommit4:game::is(game::Id::FF5)?mCommit5:mCommit6;
    n += hooks::attach(committed,&d_CommandCommit,&o_CommandCommit)?1:0;

    il2cpp::Class* k = kTargetSelect.get();
    il2cpp::Method* player = find_method_param_type(k, "SelectContent", 2, 0, "BattlePlayerData");
    il2cpp::Method* enemy = find_method_param_type(k, "SelectContent", 2, 0, "BattleEnemyData");
    if (!player && !enemy)
        LOGF("battle: no SelectContent overloads found - cursor-move target announcements unavailable");
    if (player)
        n += hooks::attach_addr(il2cpp::method_pointer(player), "BattleTargetSelectController.SelectContent(Player)",
                                reinterpret_cast<void*>(&d_SelectPlayer), reinterpret_cast<void**>(&o_SelectPlayer)) ? 1 : 0;
    if (enemy)
        n += hooks::attach_addr(il2cpp::method_pointer(enemy), "BattleTargetSelectController.SelectContent(Enemy)",
                                reinterpret_cast<void*>(&d_SelectEnemy), reinterpret_cast<void**>(&o_SelectEnemy)) ? 1 : 0;

    n += hooks::attach(mShowWindow, &d_ShowWindow, &o_ShowWindow) ? 1 : 0;
    n += hooks::attach(mEnemysInit, &d_EnemysInit, &o_EnemysInit) ? 1 : 0;
    n += hooks::attach(mPlayerInit, &d_PlayerInit, &o_PlayerInit) ? 1 : 0;
    n += hooks::attach(mPlayerAll, &d_PlayerAll, &o_PlayerAll) ? 1 : 0;
    n += hooks::attach(mEnemyAll, &d_EnemyAll, &o_EnemyAll) ? 1 : 0;
    n += hooks::attach(mAll, &d_All, &o_All) ? 1 : 0;
    // The other two FF6 group-side entries tail-jump to ordinary PlayerAll/EnemyAll;
    // those are already covered. Only these independently implemented phases need hooks.
    n += hooks::attach(mSidePlayerAll, &d_SidePlayerAll, &o_SidePlayerAll) ? 1 : 0;
    n += hooks::attach(mSideEnemyAll, &d_SideEnemyAll, &o_SideEnemyAll) ? 1 : 0;
    // FF6 only (the class ref's mask; silent elsewhere).
    n += hooks::attach(mSideAttackPlayerInit, &d_SideAttackPlayerInit, &o_SideAttackPlayerInit) ? 1 : 0;
    n += hooks::attach(mEnemySideAttackPlayerInit, &d_EnemySideAttackPlayerInit, &o_EnemySideAttackPlayerInit) ? 1 : 0;
    return n;
}
core::Install s_install{"Battle.Command", &install, 110};

} // namespace

void notify_command_submenu_active()
{
    if (!in_battle()) return;
    // The magic/item list gained focus: re-open the command-announce window (a target cancel's
    // ShowWindow(false) closed it) and arm the command back-out re-announce.
    g_command_turn_ready = true;
    g_command_reannounce_pending = true;
}

void command_reset_state()
{
    reset_target_focus();
    dedup::reset(kTurnCtx);
    g_command_turn_ready = false;
    dedup::reset(kCommandCtx);
    g_command_reannounce_pending = false;
    ++g_reannounce_gen;   // retire a queued cancel-return across battle lifetimes
    ++g_target_read_gen;   // drop any pending initial-target read
    // Selection reset also runs when entering child menus. The battle lifecycle owns
    // clearing the actor; H must retain its owner while Magic/Items has focus.
}

void clear_cached_target_controller() { g_cached_target_controller = nullptr; }

void* focused_enemy_unit()
{
    if (!state_active(menu_state::BATTLE_TARGET) || g_target_focus_side != 1 ||
        !g_target_focus_unit || !unity::alive(g_cached_target_controller)) return nullptr;

    auto* controller = g_cached_target_controller;
    auto* cursor = ref::rd<void*>(controller, fSelectCursor);
    if (!displayed::visible(cursor) || ui::cursor_index(cursor) != g_target_focus_index)
        return nullptr;

    // The saved focus is an identity only. Match it against the entry the
    // current native controller owns before giving callers a live unit.
    if (game::in(game::kFF4 | game::kFF5 | game::kFF6) &&
        fSelectedEnemyId.get() >= 0 && fEnemyUniqueId.get() >= 0) {
        // The ATB selector indexes a temporary filtered list. Its native
        // selected ID ties that cursor to the unit in the rooted source list.
        const int selected_id = ref::rd<int>(controller, fSelectedEnemyId);
        std::vector<void*> targets;
        for (auto* field : {&fTargetEnamyList, &fEnemyDataList}) {
            if (!unity::enumerate_bounded(ref::rd<void*>(controller, *field), targets, 64)) continue;
            for (auto* unit : targets) {
                if (unit == g_target_focus_unit && kBattleEnemyData.is(unit) &&
                    ref::rd<int>(unit, fEnemyUniqueId) == selected_id) return unit;
            }
        }
        return nullptr;
    }
    auto* list = ref::rd<void*>(controller, fEnemyDataList);
    std::vector<void*> targets;
    if (!unity::enumerate_bounded(list, targets, 64) || targets.empty()) {
        list = ref::rd<void*>(controller, fTargetEnamyList);
        if (!unity::enumerate_bounded(list, targets, 64)) return nullptr;
    }
    const int index = g_target_focus_index;
    if (index < 0 || index >= static_cast<int>(targets.size())) return nullptr;
    auto* unit = targets[static_cast<size_t>(index)];
    return unit == g_target_focus_unit ? unit : nullptr;
}

void reset_target_focus()
{
    g_target_focus_side = g_target_focus_index = -1;
    g_target_focus_unit = nullptr;
}

} // namespace ffpr::battle
