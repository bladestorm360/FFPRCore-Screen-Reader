# Enemy defeat and visible status announcements

## December 11 confirmed applications of visible statuses

The owner reported missed FFV Stop speech and authorized the established
native Add callback for statuses with proven visible animations in all six
games. FFV Stop uses the existing body with a color override (effect 95)
and sets the target's animation state to stopped. Sleep uses particles in
all six. The exact application inventory in `tools/enemy_status_audit.py`
also covers reviewed particles and tints for Blind, Silence, Confusion,
Poison, Venom, Paralysis, Haste, Slow, Protect, Shell and Reflect where
verified for the title. FFV and FFVI Reflect use the separately reviewed
application tints.

The Add hook checks the reviewed native ID and looks for a new matching
function in the enemy's ready native function list after the call. A
refused application, repeated Add while already active, and a battle
loading phase do not announce the status. A later application after
removal can announce it again. The confirmed callback takes cue ownership
from any waiting renderer observation of that application. Other visible
effects retain their renderer and sprite paths. The existing Enemy status
announcements setting applies to both producers.

The all-six battle feedback check covers every approved ID, resisted
applications, repeated Add and reapplication after removal. The native
cue check covers a pending duplicate Sleep cue in all six and late Stop
color playback in FFIV, FFV and FFVI. The combined update is installed in
FFV and FFVI. Gameplay acceptance is still pending.
[Installation record](../SECURITY_AND_DISTRIBUTION.md#december-11-confirmed-enemy-status-and-rift-labels)

## Queued December 7 enemy Sleep announcements

The owner reported that FFV leaves enemy Sleep unannounced. The installed
Sleep effect (condition type 7, asset 42) contains two Z-shaped particle
emitters. The installed bundle hash matches the reviewed FFV effect
inventory in `tools/visual_audit_20261119/ff5-condition-art.json`. The five
other Pixel Remasters have the same Z-shaped Sleep cue in their audited
effects. FFV's current policy already maps asset 42 uniquely to Sleep.

In the FFV log (session `369710640`, part 0), the Sleep lines at
370068.984 and 370172.031 name Galuf. A successful visible application to
an enemy and the point where the announcement was lost remain unverified
from the log. Replay actual enemy Sleep in all six titles with the
existing Enemy Status Announcements setting enabled. Verify that the
announcement names the affected enemy when the visible cue begins.
Cover a resisted application, a successful application followed by an
immediate wake-up, and a later reapplication to the same enemy.

## December 4 visible enemy status work

The owner reopened enemy status announcements for all visibly communicated
enemy conditions. The scope includes visible color changes, particles,
poses, icons and replacement sprites. Native status calculation, damage and
ordinary battle messages keep their existing owners. Use an exact name
when the presentation identifies the condition. A shared visual can
announce its visible effect without assigning a hidden identity.

FFV Reflect is the first acceptance case. The live battle log records
Dragon Defense against a Level Tricker. In the installed binary, the
FFV Reflect condition starts a separate color reaction on the target's
body using asset 351. Asset 64 has the ring and particles for a spell
bounce. FFVI also has a dedicated application effect, asset 1162, from
its own Reflect loader. FFIII and FFIV use the native master effects for
Reflect. The installed FFI and FFII master tables contain no Reflect
condition. Each title uses the same visible-evidence policy.

The installed body effects include tints for conditions such as Protect,
Shell, Haste, Slow and Stop, and distinct particle presentations for
conditions such as Confusion, Sleep and Poison. Native direct character
effects also supply the red Berserk tint, the violet Poison and olive
Zombie palettes in FFVI, Blink copies, Doom digits, Float displacement,
Freeze and transparent or hollow bodies. Automatic speech requires active visible rendering for the
enemy, or a live body reaction that targets the exact drawn mesh.

| Work and acceptance | State |
| --- | --- |
| Confirm effect creation, native identity, renderer and reaction ownership across the six adapters. Announce the exact visible Reflect application and replay shared particle effects, reused effects and hidden owners. | Offline checks passed |
| Verify direct material, pose and other visible condition cues that use their own renderer or material. Keep the existing form and defeat feedback paths. | Offline checks passed |
| Pass normal battle entry, application, stale-callback and settings regressions, check bounded work, then build, smoke-test and verify the local payload. | Offline checks passed. FFV and FFVI installed and hash verified. |

Use the existing enemy status setting and preserve saved choices.
Keep worker input to owned text and logical identities. Delay or cancel
observations with the native battle gates. This task does not resume the
held Storyline or field-description work.

The [FFV installation](../SECURITY_AND_DISTRIBUTION.md#december-4-ffv-barrier-tower-and-battle-feedback)
and [FFVI installation](../SECURITY_AND_DISTRIBUTION.md#december-4-ffvi-enemy-status-update)
each use the locally installed revision as their delivery baseline. The
all-six fixtures check renderer ownership and bounded dispatch. Gameplay
visibility, audible delivery and native frame timing remain unmeasured.

November 6 KO correction. The FFIV game log at 66897.437 shows Gatlinger's
final damage, then battle results at 66899.109 without an enemy KO line.
Porom's KO in the same battle was spoken. The November 3 raw-status filter
also excluded enemy KO from the existing condition Add path.

KO is ordinary battle feedback in all six games. The combined correction
admits the audited UnableFight IDs independently of the visual enemy status
setting and verifies the resolved condition type before speaking. Consecutive
applied KOs can have identical text. No last-announcement or time check is
used. Other raw enemy conditions, including Critical, are excluded before
condition reads. The former hidden Critical opt-in is superseded. Party
Critical and rendered critical-hit text retain their producers.

The targeted fixture uses all ten KO master rows, both Critical preferences,
and the FFV Add signature. It replays two different enemies with the same
name and tests the second callback with only a master identity. Twenty cases
failed before the change and all pass after it. The combined fixture also
passes the existing hidden Regen and party-status cases. Evidence is under
`build_check/enemy_ko_20261106/`.

## November 6 renderer recheck

The installed all-six GameAssembly binaries match the retained native
hashes. The recheck covered all 525 condition master rows and inspected
85 installed effect bundles. There are 252 rows with a dedicated effect
asset and 273 without one. The asset counts describe native visuals. The
owner limited status speech to confirmed enemy replacement sprites and KO.
Particle effects and material tints remain game visuals.

| Game | Poison or Venom particle asset | Sleep asset | Paralysis asset | Dedicated enemy replacement art |
| --- | --- | --- | --- | --- |
| I | 87 | 86 | 84 | None of the requested forms |
| II | 51 and 378 | 50 | 48 | Toad 129 |
| III | 40 | 39 | 37 | No Mini or Toad replacement found |
| IV | 51 | 50 | 48 | Mini 26, Toad 131, Pig 237 |
| V | 43 | 42 | 297 | Mini 296, Toad 297 |
| VI | 69 | 236 | No type 8 master row | Imp 352 |

The last column lists monster asset IDs rather than battle effect IDs.
The condition-specific native loader has one direct caller in each binary.
That caller selects a form from the current condition list. The loader
uses the native type-to-art dictionary, a game constant and the installed
monster asset. Generic enemy sprite loads, including ordinary boss phase
changes, do not establish a condition rendering event. FFII's Mini and
FFIII's Toad handlers have explicit enemy branches that request KO
(FFII RVA 9DD670 and FFIII RVA 9B0A90). Enemy immunities and actual
rendering still apply. A native class name or shared effect alone cannot
qualify a specific status label.

FFIV logs at 67559.093 and 67562.562 record paired Gatlinger Attack up and
Attack down immediately before Needle. The speech came from comparison of
temporary combat fields. Native parameter refresh at 5B7C00 and the typed
write at 5BB800 update combat values. Those producers supply no visible
Attack up/down cue. The combined change limits modifier capture, direct
parameter comparisons and action-completion comparison to party units.
Native writes still run. The optional enemy transformation path and
rendered damage/recovery numbers remain separate.

The staged combined fixture reproduced 42 hidden-Critical or enemy-stat
failures before the visibility correction and passed afterward. It
checks raw Add, removal, native status refresh, paired Attack writes,
action completion and party preservation in all six adapters. The
existing native renderer fixture also passes. Evidence is under
`build_check/enemy_ko_20261106/` and the matching native analysis is outside
Git under `../tools/enemy_visual_review_20261106_extended/`. This is
offline evidence. It does not confirm every effect in gameplay.

November3 [Regen/raw-producer correction](ENEMY_REGEN_VISIBILITY_20261103.md):
actual FF1 Vampire Lord/Troll logs exposed a separate raw Add/removal bypass.
The November 6 combined correction permits ordinary KO feedback through
that shared path. The sprite observer owns confirmed transformations.
Native recovery-number popups remain readable from actual displayed digits.

The battle build passed the full offline checks, isolated smoke test and
exact 22-file Defender scan. The installed files in I, II, III, IV and VI
matched the scanned hashes. FFV installation is on hold by owner request.
The deployment receipt is `build_check/enemy_ko_20261106/deploy_after.json`.

October26 [all-six danger animation audit](ALLY_STATUS_20261026.md): generic enemy
animators inherit empty Dying/UpdateDying methods in all six builds; players have
their own dying pose. No generic enemy low-health pose is available as a visible
Critical witness. Unique scripted boss changes remain separate. The prior
hidden EnemyCriticalStatus preference is retired by the November 6 correction.

## Setting and lifecycle

**Enemy status announcements** remains in Speech and defaults on when
unset. Explicit saved choices take precedence. KO has its own ordinary
battle producer.
The hidden Critical menu option was removed. Its legacy saved value has
no effect on speech. The revised setting help covers all 12 languages.

The observer uses the actual BattleEnemyData owner and records condition
labels only for the seven verified game-and-form pairs. In each binary,
InitEnemyEntityFromCondition selects the asset and synchronously calls
InitEnemyEntity. The latter calls BattleSpriteEntity.SetSprite before it
returns. Speech eligibility requires that exact nested call, matching
enemy and verified asset ID, a changed assigned sprite, and visibility of
the actual body mesh. Bare SetSprite calls, different art, ordinary
asset loads and boss phases cannot establish a condition. Native
restoration or a new load retires a queued old transformation. The
localized native status name is preferred, with the existing localized
form label as fallback.

The effect observer uses the native condition effect creation call for
matching battle owners. FFIII takes three native arguments and the
other titles take four. A native flag in that call changes meaning by
title, so the owner comes from the actual enemy unit and its controller.
The effect inventory in `ffN_condition_visual_audit.json` and
`condition_visuals.json` establishes when a visible effect has a unique
condition name. Shared visuals get a localized description where one is
available. Reveals and enemy transformations keep their own producers.
Damage and recovery speech continue to read the visible digits.

The observer retains 64 enemy bindings, with up to three sprite form
labels and 48 condition observations per binding. It copies up to 256
characters per name or label and admits at most 64 pending cues. The
native battle gates stop observations before transitions and retire
pending results with the encounter generation. A second revision guard
handles native object reuse. The owner inspects already attached effects
and functions in bounded batches after battle opens, with 64 observation
units across pending cues per frame. Workers join only copied text.

The isolated production fixture tests all seven confirmed forms and all
six adapters. Hidden, unchanged, mismatched and out-of-scope sprites,
ordinary enemy loads, disabled speech and stale worker results stay
silent. Enemy KO, party feedback and the hidden enemy modifier regression
use the separate battle feedback fixture. The offline checks do not
measure native rendering, audible delivery or gameplay timing.

[All-six native presentation locators](enemy_presentation_native.json)
and the November 6 receipts link the exact binary revisions and
condition-to-art chain. The raw native analysis is outside Git. Exact
sprite and stat fixture output is under
`build_check/enemy_ko_20261106/visual_stage/`.
