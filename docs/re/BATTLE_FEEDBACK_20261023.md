# Battle damage resources, Swap and condition feedback

## December 28 FFVI Tool announcements

The player's Sealed Gate log records the Auto Crossbow selection at
407381.609 and a later Tools action with no ability in its action list.
Action 9 produced three damage popups at 407426.171 without announcing
the Tool. The December 17 rule had muted every item-only Tools action,
including ones that resolve their own effects.

The eight Tools item rows (30–37) use battle function groups 22–29.
Only Chainsaw, item 33, invokes function 46 with random ability group 10.
In the installed FFVI module, `BattleFunction46.CreateAbility` at RVA
`6ED8E0` retains the item list and constructs a second action with
`CurrentActType` set to `NotDelete` (5). Its two unnamed abilities are
205 and 206. The action-name presenter at RVA `3731C0` can show the item
name again from that retained list.

The original item action owns the localized Tool name through the ordinary
actor and action speech path. Only the two verified Chainsaw continuation
actions are excluded from name speech. The game's message UI and the
damage, miss and confirmed-condition producers still run normally. The
change checks the existing native action fields at the existing hooks.

The offline replay passed Auto Crossbow damage, Noiseblaster's confirmed
condition, both Chainsaw outcomes in successive uses, and ordinary Item
speech. The battle-context and Scan checks also passed. Gameplay listening
confirmation remains open. [Build and installation record](../SECURITY_AND_DISTRIBUTION.md#december-28-ffvi-tool-speech).

## December 22 FFVI Slots assists

The off-by-default Battle settings independently enable automatic matching
and the manual timing cue. Automatic matching opens an accessible list at
the first reel. It includes the six matching combinations and the healing
Mysidian Rabbit outcome. Back dismisses the list and continues manual
Slots. The three reels then settle on the selected symbols, and the
player confirms the visible result using the game's normal control.

The Windows battle panel uses `Last.UI.KeyInput.BattleSlotController`.
Its reel update rotates the visible contents immediately before
`UpdateReelKeyInput`. The mod reads the active reel's short, bounded
window at the same stop line used by the game. Manual timing marks Bahamut
or Seven on the first reel, then a match to the already stopped reels.
It announces one cue per opportunity, uses the spatial audio mixer and
speaks “Go now” when sound is unavailable. Chance still affects the
game's manual stop.

The chooser is temporary and uses the same keyboard, controller and
exclusive-input handling as the settings menu. After the player chooses
an outcome, the mod invokes the active reel's native confirmation
callback when the requested symbol is within its five-piece assist
window. It passes the desired symbol to that exact synchronous stop.
The native controller records the three symbols, animates the reels and
resolves the battle ability. The chooser callback carries local outcome
rows and a menu generation. Closing the panel retires both assists.

The native mapping was checked from the installed module's slot controller
and `Serial.FF6.Management.SlotInfomationData`. The offline replay drives
the production input and stop hooks. It covers a waiting reel, three
native stops, a retired chooser, a change of timing opportunity, and the
speech fallback. Raw native evidence stays in
`../tools/ff6-slots-20261222`. Build and installation receipts are under
`build_check/ffvi-slots-narshe-20261222`. The owner gameplay log later confirmed
that the first reported attempt ran with the default Off settings. After the
owner enabled automatic matching, the chooser opened, the three reels
matched, and the game offered Confirm. Manual timing still awaits gameplay
confirmation. The relevant lines are in `build_check/narshe-exits-20261222`.

## December 17 FFVI Fang and Tools

Fang is ability 124 and uses FFVI's RandomEnemy range 13. The native
`GetDefaultState` and `SetDefaultTarget` route both AllEnemy (4) and
RandomEnemy (13) to the same enemy group state. The group and side-group
initializers use the same enemy cursor and list highlight calls for both
ranges. Their range checks for single targets, party targets and side-only
groups yield the same results for 4 and 13. The owner asked the mod to mirror
the displayed highlight, so both now speak All enemies. Fang's battle
execution still selects one enemy at random. The shared reader owns the
announcement once per group entry.

The owner's Dadaluma log records two native Chainsaw actions. Action 64 has
no ability and initiates the Tools item. Action 65 carries ability 205, which
produces the actual execution and its result. The native Tools command is
command 14 and uses `MSG_CMD_NAME_10`. The shared battle reader uses that
command identity and the absence of an ability to retire the setup's name
from both announcement paths in the December 17 build. The
[December 28 fix](#december-28-ffvi-tool-announcements) replaces that rule
so the original item action speaks for every Tool.

## December 16 FFVI target speech during close

The owner reported the enemy name repeating while Attack's target overlay and command menu closed. Earlier logs include Leaf Bunny at 162770.343 and 162770.593, both submitted by the mod. FFVI's `EnemysUpdate` can invoke a confirm or cancel callback and then tail-call `SelectContent` in that same update. The shared reader used to treat every such callback as a live selection. After teardown cleared its saved focus, the final callback could reopen the mod's target state and read the just-selected enemy again.

The shared battle reader now retires FFVI target focus at native target exit and accepted command entry. Only a fresh target input or initialization opens the next selection. The native selection callback still runs during teardown, and the mod ignores its stale speech update. Normal movement between targets and re-entry on the same enemy still speak. The native parent input hooks at RVAs `420EF0` and `420DD0` also cover side-attack targeting, whose enemy initializers publish through their own native calls. The exact native evidence remains outside Git in `../tools/ff6-clock-target-20261216`.

The battle focus replay passed target exit followed by the native cursor refresh, accepted Attack followed by window teardown, same-target re-entry, and side-enemy entry through the parent input state. The command-commit fixture now links the enemy-part description provider it inherited from the shared focus fixture. All six titles passed its commit, cancel and next-actor checks. The exact tested build is installed in FFVI, and listening confirmation remains open. [Local delivery and receipts](ZOZO_CLOCK_REWARD_20261103.md#december-16-clock-missing-from-objects).

## December 14 battle target menu re-entry

The FFVI Guard Leader log shows an Attack target entry without speech,
followed by speech when the target changes. In FFVI the native target
controller can retain the same unit, cursor index and window through a
cancel and return. A repeated per-frame focus refresh and a new target
menu entry therefore need different handling.

The existing single-target initialization hooks now reset the focus at
each native entry, before the game can publish the initial cursor.
The unchanged-focus guard still absorbs FFVI's continuous refreshes
within that entry. The ready callback uses the same target list and
bounded retry, and the original command still runs once.

The battle focus fixture passed for all six games. It exercises repeated
FFVI entry with the same enemy or ally, both native focus producers,
and 120 unchanged refreshes per entry. Existing Items, Magic, Tools,
equipment and target movement checks passed. Gameplay retest is pending.

## Queued December 8 FFV Catch outcomes

The player reports that a successful Beastmaster Catch gives no audible
result. Whether failed attempts have a result announcement is unconfirmed.
The installed FFV log records “Faris: Catch” at 440626.531, which announces
the action. Check both outcomes against the native result presentation.

Speak any native result text the game displays. If the outcome is visible
only through animation or a sprite change, announce a short localized
success or failure at that cue. Verify successful and failed attempts
through the normal battle speech path, with one result per attempt.

November3 [enemy Regen visibility correction](ENEMY_REGEN_VISIBILITY_20261103.md):
raw condition Add/removal feedback is now party-only, except the independently
approved enemy Critical opt-in. Actual visible enemy effects retain their own
observer; native recovery-number popups retain their displayed-digit reader.

October25 [undead Cure/HP polarity correction](FF3_FEEDBACK_20261025.md):
nominal Recovery HitType must not override the actual renderer recovery flag.
All-six actual-source ABI tests retain displayed digits, MP/Miss and KO order.

October24 [Imbibe follow-up](IMBIBE_20261024.md): FFII's confirmed condition50/
type203 has no native name key. Its scoped fallback now describes Attack up,
Evasion down at the existing Add producer, preserving removal tracking and the
other games. Native mechanics, locale coverage and delivery status are separate
from gameplay listening confirmation in that record.

October23 status: **complete; offline verified and deployed to all six**.
Combined with [world exits, Ship and navigation response](WORLD_EXIT_FOLLOWUP_20261023.md).
Deployment is authorized; no game launch, gameplay control or runtime probe was used.

October24 correction: the earlier MP fixture did not cover FFII's actual sibling
class. [Current equipment/MP follow-up](BATTLE_ITEM_EQUIPMENT_20261024.md) records
the native provider, distinct layouts and expanded regression checks. The older
October23 delivery below remains historical evidence, not gameplay confirmation.

The subsequent sibling correction still failed gameplay confirmation because
the native ViewEntity loops bypass its wrappers. [Three-part direct rendering](PARASITE_THREE_PARTS_20261024.md)
records the current typed-producer binding and direct/delayed regression paths.

## Reports and established producers

### December 15 FFVI Flurry and Sap

The original report recorded four Cyan Flurry banners followed by
204, 210, 198 and 187 damage. The first change handled native
OnTheWay and Last markers from the generic continuous attack builder.
The owner's later replay at 102099.609–102150.937 showed all four
Flurry actions with that marker at zero. The four visible results
were 272, 275, 275 and 274 damage.

Bushido's `SpecialSwordActFunction.SetContiniusSwordData` queues
its own child actions. The native name-skip rule identifies entries
after the first in the same two ability arrays. Flurry uses activation
127 and children 1383–1385. Tempest uses activation 130 and children
1386–1388. The action-name and name-box speech now use those child
IDs in addition to the generic chain marker. Each native name-box call
and displayed damage result still runs. A new activation speaks even
if its name matches the previous activation.

The owner log records one Rising Phoenix activation against four
Angel Whispers. Three groups of four one-point results precede four
spell damage numbers, 648, 570, 646 and 618. Angel Whisper's initial
condition group 915 contains Sap. FFVI's native Sap function calculates
each tick, creates an ordinary damage-number view, then subtracts the
same amount from HP. These are separate from Rising Phoenix's single
damage result per target. Damage speech still requires the game's
visible damage digits. Sap origin is recorded in the diagnostic log.

The production feedback replays verify the four Flurry strikes, a
second activation and separate native result text. The displayed damage
replay verifies that a hidden 1-point popup remains silent, including
when it retires without drawing. The 79-resource candidate passed its
47-export smoke test and the exact 22-file Defender scan. FFVI was
open during installation. Receipts are preserved under
`build_check/ffpr-battle-and-magitek-20261215`.

### December 15 FFV and FFVI Reverse Polarity

The FFVI log records Hell's Rider using Reverse Polarity at 102206.656
and 102209.906. The action banner spoke. Its effect changes the
affected characters' battle rows.

FFV's ability 482 reaches `UniqueUpdateParameterProvider.UpdateParameter`
with the `POSITION_CHANGE` key. The native function switches the
successful callback target's row. FFVI abilities 338 and 1442
reach `BattleFunction17.UpdateParameter`. It commits the affected
targets' rows, which `ViewEntity` uses to move their sprites.
The two observers read each affected character's resulting row after
the native write. The new row speaks only when the before and after
values differ. Each line names the character and the resulting front
or back row, in all twelve languages.

The prior production replay reproduced the extra Bushido speech with
all four phase flags at zero. The corrected replay verified both actual
ability sets, consecutive same-name activations, and all four visible
damage outcomes. The row fixture passed both FFV rows after the native
callback, FFVI's group and single-target forms, and unchanged rows.
Magnet, battle results and Scan regressions passed. The isolated host
resolved all 47 exports. Defender reported no threats in the 22 exact
files. The DLL is unsigned and exclusion verification was unavailable.
The guarded installers verified 22 files and 27 protected states in
each title. Installed SHA-256
`cce8ffc6ac6cc9dcc66c60b7e562a073e00524afe4f5cb8b11635eba2459cf3f`.
Receipts are in `build_check/ffpr-flurry-and-polarity-20261215`.
Gameplay audio confirmation is pending.

The retained FFII log records Parasite, Guy:19 damage, Guy:1 damage, and
Parasite:Recovered1 MP. It also records Brain:Swap IV without a result and
Brain:Fog VI followed by misses for Firion, Guy and Leila, with no Maria condition.
The user confirms Maria received Amnesia. These are separate native result events;
no text-content deduplication or damage-total inference is appropriate.

FFII's condition master gives Amnesia id14, ConditionType.Forget205, icon12,
effect316 and MesIdName None. The shared battle fallback and a duplicate menu
fallback omitted205. Battle's by-ID resolver also returned empty immediately
for a missing message key. Consequently both Add feedback and the native icon
capture could discard the same real condition. condition_labels.h now supplies
one fallback table for battle_util::condition_name and menus::condition_name;
condition_name_by_id uses the same resolver. Native localized MesIdName remains
first choice. Ordinary harmful conditions including Mini, Toad, Pig, Imp and
Frozen are covered. Internal AI/equipment/target flags get no invented labels.
FFII's Double enum alias407 is not confused with other games' Slip/Sap.

condition_added still runs after the game's actual Add and resolves its confirmed
condition. It does not announce a requested spell/item's possible effects before
they apply. The existing removal tracking and cleanup rules remain. Player target
speech still reads the actual rendered party row, its condition text and captured
matching visible icons. Native GetIcon/UpdateView own those captures; hidden or
reused sprites never disclose a stale condition. No hidden enemy-status inventory
or new enemy-stat access is introduced. Every actual icon-bearing master condition
without a message key in all six games now has a shared fallback.

The generic damage renderer has glyphs and recovery/miss booleans, without a
resource name. The existing typed BasicFunction scope remains authoritative for
ordinary results. Absorption has additional resource owners: FunctionBase.Value1
uses2 for MP on AbsorptionFunction/MagicAbsorptionFunction; percentage/wear
BattleFunction13 (including its FFII Serial subtype) and the separate
BattleFunction13FF2/FF3 siblings own absorptionType0 HP/1 MP. Each class resolves
its own field; sibling FF2 is not assignable to the base BattleFunction13 class.
The native target result can retain an ordinary Hit/Zero type while its attacker
result is MPRecovery. The shared special_feedback producer scopes now retain that
resource across native target/attacker view calls. Physical primary hits cannot
inherit a mixed secondary absorption function's resource. Ambiguous HP/MP groups
retain their native type, misses remain misses, and scopes restore at return.
FFVI's explicit MpAbs9 is also classified as MP. The amount continues to come
only from actual rendered digit sprites; internal damage arguments and parameter
changes never supply spoken numeric damage.

## Swap mechanics and phase contract

Matching FFII Ability.process_prog WM_CHANGE uses BattleFunction23/UniqueFunction.
Serial.FF2.Calc.UniqueUpdateParameterProvider's four-argument parameter overload
exchanges caster/target current HP, caps each at its own maximum, then exchanges
current MP with the same cap. It does not exchange HP with MP. Its CreateViewEntity
emits a system message for Dispel only; WM_CHANGE has no native explanatory result.
The mod adds a brief target-and-caster line: HP and MP exchanged with the caster.

special_feedback observes the exact parameter overload performing WM_CHANGE inside
BasicFunction.UpdateParameter. Its bounded current function-target dictionary matches parameter
identity to a real unit; names are copied on that owner. A record is created only
after the actual native exchange returns. BattleFunction23.CreateViewEntity
consumes the matching operation record once, then queues its owned names/locale
for formatting and speech. A view with no actual operation cannot claim success.
Equal resource values are still a valid exchange. Other unique keys cannot create
Swap feedback. This is operation identity, without comparing speech text.

## Sources, ownership and extension

Production: battle/special_feedback.cpp and .h, battle/battle_message.cpp,
battle/battle_util.cpp, menus/magic_menu_state.cpp, core/condition_labels.h,
displayed_conditions.cpp, battle/battle_party.cpp and battle/battle_command.cpp.
Original extraction script: tools/re/battle_feedback_native.py. Matching game
bodies, hashes and locators remain outside Git in
C:/Games/Dev/Unity/FFPR/tools/battle_feedback_20261023/ff1..ff6/.
FFII's known-target direct damage-call xrefs are also retained there.

| FFII native producer | RVA | Established fact |
|---|---:|---|
| BattleBasicFunction.CreateDamageView | 63D5C0 | Typed hit kind into generic visible renderer |
| BattleBasicFunction.CreateAfterViewEntity | 63D3A0 | Separate secondary target result |
| AbsorptionFunction.Calc / UpdateParameter | 638900 / 638C30 | Value1=2 selects MP |
| BattleFunction13.PrevCalc / HitCalc | 645BC0 / 644EB0 | Outer HP/MP absorption mode and result groups |
| BattleFunction13Serial.GetAbsorptionValues | 844D90 | FFII wear absorption provider |
| UniqueFunction.UpdateParameter | 8CCAA0 | Actual unique parameter operation |
| UniqueUpdateParameterProvider.UpdateParameter(parameters) | 41C1D0 | WM_CHANGE exchange and caps |
| UniqueUpdateParameterProvider.CreateViewEntity | 41B010 | Dispel-only native explanatory text |
| BattleConditionController.Add | 6B6230 | Applied condition followed by parameter refresh |
| ConditionIconController.GetIcon | 535250 | Actual native sprite producer |

The native observation caps are64 target dictionary slots,16 functions per target
and64 Swap records. FF1/FF2 alone have the additional AfterView methods; FFIII–VI
use their actual two main view methods. By-name masks and the matching dumps own
these distinctions. No main-thread wait, whole-scene search, file/network I/O or
parameter mutation is added. Only current rooted data is read; retained pointers
are comparison identities and never dereferenced later. Install reserves Swap
record capacity. Battle end clears unmatched records. Workers receive copied
strings only. Queue rejection remains a bounded omission, never an owner wait.
Extending this code requires matching a real native resource/operation producer,
not recognizing localized monster or spell names.

## Verification and remaining player checks

Canonical build includes battle_feedback_check: actual damage/Add/special hooks,
all-six resource scopes, the ordinary-HP-plus-secondary-MP case, outer percentage
absorption without a FunctionBase list, misses, scope restoration, confirmed Fog
Amnesia and native Swap operation/view identity. battle_results_check exercises
the actual native icon producer/reader with visible, hidden and replaced Amnesia
sprites. battle_focus_check preserves supplied rendered condition names through
all-six target announcements. Existing real digit-sprite checks remain required.
The new label audit checks every icon-bearing condition and all12 catalog locales.

Offline observation timings use fake native reads and exclude real Unity/native
cost, queues, frame tails, data age and audible output. They cannot certify runtime
responsiveness. The user should next confirm Parasite's extra amount says MP damage,
Fog announces Maria:Amnesia and an affected item target includes Amnesia. A successful
Swap should briefly identify the target and caster; an unapplied attempt should not
claim an exchange. No replay is required solely for testing.

Luna/gpt-6-luna supplied seven bounded catalog keys in12 locales. Sol reviewed all
values, corrected Japanese Amnesia to the game's wording and replaced French Sap's
incorrect tree-sap translation plus three related loss-wording choices. Sol owns
implementation, native investigation and validation. No Astra was used.

## Final verification and deployment

Canonical build and all offline checks pass:7,301 native name checks/zero missing,
125 used/333 defined actions/zero undefined and47-export isolated smoke.
All six installed DLLs match:10687488 bytes, SHA256
7dc3d8623711796ea965b219ae278392f517dfe32336042f38a7f6cd52ca8e70.
All144 protected settings/waypoint/dependency files are unchanged. Every one of
43 embedded data resources matches its source. Recovery copies, complete
reports and delivery/deployment receipts are retained in ignored
build_check/world_exit_labels_20261023/. No game was launched or probed.
Gameplay confirmation remains pending. Published V0.9.5 source/tag/ZIP were not
modified; its retained public ZIP still matches the verified original hash.

The maximum MP-observation fixture (64 target slots/16 functions) measured median
2.100 microseconds, p99 3.800 and maximum32.200 over2,000 samples. This is fake-native
observation cost only, without real Unity, queue or audible response measurements.
Battle-end epochs cancel queued obsolete Swap feedback.

## December 30 FFVI Snort target

The latest player log records the Dragon's Snort and the next action
with no intervening target result. Ability 340 and its variants 1322
and 1429 all use the game's localized Snort name and effect. Their
content rows have no battle result text. The applied Escape condition
has no name, description or icon text, and its native start stops the
unit's animation and actions. The fallback line keeps the battle format
and identifies the affected unit, for example **Terra: removed from battle**.

In the installed FFVI GameAssembly, function type 16 reaches
`BattleFucntion16FF6.ExecuteEscape`. It applies condition type Escape through
the interrupt path, which bypasses the normal Add hook. Successful
application starts `EscapeConditionFunction.Start`, whose `BattleUnitData`
field names the unit that actually left the fight. The FFVI-only postfix
observes that start on the ready battle owner. It uses the existing
action sequence, so ordinary Flee and callbacks outside that action
do not produce the fallback line. There is no party scan or polling.

The focused battle feedback check exercises the three Snort variants,
native action speech, an action with no removal callback, a late callback,
an unready battle and Flee. Native dispatch and condition evidence is in
the local `ff6-snort-native-20261230` archive outside Git.
