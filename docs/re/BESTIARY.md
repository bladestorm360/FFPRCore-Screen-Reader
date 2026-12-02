# Bestiary rendered-data capture, October 22

Implementation complete; offline lifecycle checks pass for both Config and title
Extras paths in all six adapters. Final combined build and gameplay confirmation
are recorded in [the fix register](../FIXES_2026_10_22.md). No game was launched.

## Report and root cause

FF2 Config named Leg Eater but read serialized zero/dash fields and Japanese prefab
headings. The user reports the old individual mods worked. Original supplied output:

> Name: Leg Eater
> -: 000
> -: 000
> -: 000
> -: 000
> -: 000
> -: 000
> -: 00000
> -: 00000
> -: 00000
> 獲得アイテム:
> 種族: -, -, -, -
> 弱点: -, -, -, -, -
> 耐性: -, -, -, -, -, -, -, -, -, -, -, -, -, -, -, -, -, -, -, -
> 吸収: -, -, -, -, -, -, -, -
> 出現場所: -, -, -, -, -, -, -, -, -, -

Native FF2 LibraryInfoController.SetData (RVA96EBE0) selects targetData and key
help; it does not populate the detail text. UpdateView (9701C0) later calls the
KeyInput window (9715F0), which fills the header and invokes Common.LibraryInfoContent
.UpdateView (53EB90). A fixed two-frame delay could therefore read the prefab.

## Ownership and flow

`bestiary_patches.cpp` selects the controller/data generation before native SetData,
so synchronous nested population also works. The actual LibraryInfoContent.UpdateView
postfix marks only the content owned by that controller and selected MonsterData ready.
Native LibraryInfoController.UpdateController then waits for visible content and a
nonempty rendered name. There is no scene search, arbitrary readiness timer or
master-data replacement for UI fields. Config and Extras both use this producer.

A native-owner StatCapture cursor reads five tables in UI order: monster parameters,
status, options/rewards, item drops and properties/habitat. `bestiary_reader.cpp`
copies a scalar row or one list leaf per step. CaptureBudget limits each slice to
0.5 ms between steps; one native accessor can exceed that allowance. Counts above
64 rows/table or64 list leaves/row are rejected. Retained text is limited to4096
UTF-16 units/field and65536 total (including the header). Oversized data can be
truncated/omitted instead of accumulating unbounded work. Native string decoding
retains the existing shared maximum; this is not a measured game-frame guarantee.

Only active displayed text is copied. Native unrevealed-item placeholders remain
intact. A change of selected data/controller, close or hidden/destroyed content
cancels unfinished capture. `bestiary_navigation.cpp` receives the owned entries by
move, joins list text and builds NavigationBuffer on the compute worker. Native
pointers stay in owner callbacks. Stale generations cannot publish. Initial Name
speech queues; arrows, group/top/bottom and current-stat controls retain existing
intentional review interruption. See [input bindings](../INPUT_BINDINGS.md).

## Native locations and validation

| Game | Common LibraryInfoContent.UpdateView RVA |
|---|---|
| I | 4EE7C0 |
| II | 53EB90 |
| III | 657F00 |
| IV | 4A7E40 |
| V | 58FF80 |
| VI | 4670A0 |

Names/signatures are checked against every installed dump. Exact FF2 native
analysis and all-six call metadata stay outside Git in
`C:/Games/Dev/Unity/FFPR/tools/issuefix_20261022/`; read-only Ghidra changes were
discarded. No game source/snippets were added to documentation.

`tools/bestiary_check.cpp` exercises the actual detours/reader with delayed native
population,48 updates without readiness, hidden header, both entry paths, repeated
updates, close cancellation, synchronous nested population and malformed/text bounds.
The fixture proves producer/lifecycle behavior, not the actual user's Leg Eater
values. Remaining simple player checks are in [TESTING](../TESTING.md#october-22-fixes-test-these-first).
Extend the reader through the native completed producer and bounded cursor; never
restore a time-based placeholder read or bypass native discovery/reveal gates.


## October24 drops, controls and resistance wording

Implemented/offline verified and deployed all six; gameplay pending. Item leaves
are LibraryInfoParamText with both iconView and detailText. Gil renders in the
latter; item names render in iconView.nameText. capture_stat_step now copies both
active renderers under the existing field/total bounds. It does not consult
hidden master drops or deduplicate repeated native rows. All-six declarations
have these fields. bestiary_check exercises real Gil/icon-name capture and hidden
name exclusion for every adapter.

Shift+I now uses the detail screen's serialized keyHelpController, excluding the
unrelated top monster-page bar that spoke only2,3. Bounded native capture and
F9 recovery are documented in [input interception](INPUT_INTERCEPTION.md).

Psychic and Spectral are the game's actual FFII English resistance labels:
MSG_SYSTEM_272/275 (Japanese 神経/精神). The reader copies the rendered native
property labels and their lists; no mod element-enum substitution creates those
words. Names are retained, without inventing interpretations of their mechanics.
The lower panel can be scrolled with native controls while interception is Off.


October24 final build/all required checks and47-export smoke pass. Item capture,
owned controls, F9 and real map/review fixtures pass in all applicable adapters.
Recovery/resource/deployment receipts: build_check/mysidia_objects_20261024/.
[Shared delivery and remaining gameplay checks](../TESTING.md#october24-map-bestiary-targeting-and-navigation-follow-up).

## December 2 Bestiary sprite descriptions

Ctrl+I on a Bestiary detail page reads the shared battle appearance for the
currently shown monster sprite in all six games. It works from title Extras and
the in-game Config menu, and follows the Visual descriptions setting. A press
with a hidden sprite, unreleased entry or missing description stays silent.

`Bestiary.ReadMonsterAppearance` checks the current KeyInput detail controller,
its selected `targetData` and its visible `LibraryInfoView.monsterImage`. The
native `LibraryResourceLoader.CreateMonsterAssetName` formats the current entry's
full asset name. All six `ImageSetupTask` implementations use that same name to
load the image. Comparing it to the rendered sprite's name keeps a page turn from
reading the previous monster while the new image loads. The action uses the
existing detail input context, reads on the owner thread and queues only owned
description text. It adds no hook, background task or per-frame image query.

`bestiary_check` covers both entry paths in each game, explicit repeat requests,
release and visibility gates, the visual setting, transitions, same-group palette
changes, missing descriptions and detail close. The FFV Fairy Orc screenshot
matches the shipped `mn_ff5_067_c00` battle appearance. Native detail and image
task inspection notes are in the workspace `tools/bestiary_appearance_20261202/`.

The four focused checks passed and the build verified all 79 embedded resources.
The smoke host resolved all 47 exports, and Microsoft Defender recorded zero
detections across the 22 exact payload files. The verified DLL is
`321d5f2673339268657e578b28da53ab65b8ef6520adff7cc1e9c1162432f981`.
The first local install verified FF I–IV and VI and all 138 protected states.
FFV received the same Bestiary behavior in the later
[Underground Waterway delivery](VISUAL_DESCRIPTIONS_20261119.md#december-2-ffv-underground-waterway-rescue).
Package and first install records are in `build_check/ffpr-bestiary-appearance-20261202/`.
Gameplay confirmation remains pending. From Config or title Extras, open a
discovered monster such as Fairy Orc in FFV, then press Ctrl+I. Change pages and
press it again once the next monster is visible. Each press should read the
current sprite, with no old description during the turn. Toggle Visual
descriptions off to confirm Ctrl+I stays silent on the same page.
