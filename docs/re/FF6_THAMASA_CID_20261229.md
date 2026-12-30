# Game Over, Thamasa aftermath, Blackjack and Cid fishing

This checkpoint covers the shared Game Over modal, the scripted aftermath of
Leo's fight, the Blackjack departure and Floating Continent approach, and
Cid's recovery assist. The existing Solitary Island guide supplies manual
fishing and raft directions. It also covers the Floating Continent destination
list. The timed interval on the Blackjack deck admits normal movement and
navigation.

## Game Over in FF I–VI

The FFVI log records defeat feedback, a return through native field states,
Japanese Yes at 87528.921, then the recent-save question at 87528.953. The
direct load prompt uses a MonoBehaviour with its own cursor. It skips the
general popup opening used by the Load/Title selection. In FFVI,
GameOverPopupController.InitSaveLoadPopup reaches the initial cursor assignment
synchronously. The six Windows metadata snapshots agree on the controller,
view, select and load methods and their signatures.

The reader in src/core/dialogue/popup.cpp retires the presentation at controller
Open and Close. The existing bounded ready reader waits for the rendered
question and focused command. The controller owns a single localized Game Over
heading across the two panels. The load reader localizes the two Japanese
prefab choices if they remain rendered and preserves other rendered labels.
Later native focus uses the existing index guard.

## FFVI animation producers

| Scene | Native producer |
| --- | --- |
| Thamasa battle aftermath | In sc_b_0555_1, Last.Battle.PlayEffect.StartPlay runs after the asset loader completes and calls EffectEntityController.FixPlay on the same clock. Effects 2010–2019 identify the actor poses, lunges and smoke. Common effects 2903 and 2916 are scoped to the exact script. The authored backdrop call starts the darkening. |
| Thamasa square | Map 180 and sc_e_0555_1 select the fade, Kefka's puppet instructions, color fades and camera shake. The kick is at puppet instruction 88 and the first blue pulse is at main instruction 9. |
| Terra senses the island | Map 119 and sc_e_0558 / sc_e_0558_2 select the deck, character turns, steps and expressions. Terra closes her eyes at puppet instruction 88. The outside view is sc_e_0558_3 on World 1. |
| Floating Continent flight | sc_e_BJoutboard shows the selected party. sc_e_0560_1 moves the airship before the exterior shot clears. sc_e_0560_2 shows the playable deck and starts the eight-second native timer that invokes sc_e_1056. |

Battle descriptions use the ready battle owner and exact script. Field
descriptions use map, script, actor and instruction on the field event owner.
Fade cues speak at the reveal. Exact puppet cues queue on the animation clock.
All entries use the existing Visual descriptions control.

## Solitary Island recovery

During the unresolved fishing episode, Mod Menu → Navigation offers
**Save Cid automatically**. It defaults to Off and is stored with the existing
settings. With the setting on, talk to Cid in his house to trigger the normal
recovery scene. Shift+G directs the fishing loop and raft route.
[Fastest-fish pursuit and catch behavior](SOLITARY_ISLAND_GUIDE_20261104.md#fishing-loop).

Map 191 sc_e_0616 runs the Cid timer health check at instruction 3, processes
any held fish, then evaluates the health ladder beginning at instruction 62.
The recovery branch requires health above 255. The assist arms only on the
timer callback in the unresolved scene. The existing native DataStorage.Set
method sets scenario variable 2 to 256 immediately before that first health
comparison. The game owns the following comparison, timer cleanup and recovery
script. This setting cannot revive Cid after the death outcome is recorded.

Gameplay logs and extracted game assets remain outside the repository. The
offline checks use production detours and the existing Solitary Island route
fixture for useful catches, returning to Cid, respawning fish and both raft
routes.

## Offline verification

The shared modal replay passed direct resume, select-to-resume, new defeats,
localized focus and close cancellation for each of the six titles. The scene
replay passed all 22 new field cues and the Cid decision checks. The battle
visual fixture passed the exact scripted effect and backdrop checks. The
Solitary Island fixture passed all 35 route assertions with the existing
embedded map. The build verified all 79 embedded resources. The localized
keys are complete in all 12 supported languages. In-game speech timing and
the recovery interaction await natural-play confirmation.

## Floating Continent destinations

On the main Floating Continent map, the installed log listed the Blackjack
Lounge sailor and the Boarding Room merchant and healer as remote NPCs.
The connected-floor inventory followed the native return-choice event into
the Blackjack. The bake records that event as warp 155 from map 431 or 631,
via the shared Map_30600 layout, to deck 119 point 1. The route is a scripted
choice between separate locations.

The cross-floor inventory stops at that exact transition. It still projects
the connected save room and includes the return choice as a destination on
the continent. The route planner retains the real transition. The fixture
checks the production inventory rule on the baked return and save-room edges,
then exercises the real route planner on the normal and escape routes. All
eight journeys and their 66 steps passed.

[Verified FFVI installation](../SECURITY_AND_DISTRIBUTION.md#december-29-game-over-ffvi-scenes-fishing-and-floating-continent).
