# FFVI optional character scenes in Storyline

Use the usual destination keys in Storyline to browse optional character scenes alongside the main campaign. A scene becomes selectable when its native progress and active-party requirements are met. With spoilers off, the list uses numbered **Side story** labels. The **Storyline spoilers** setting reveals the character and place in each title. The game owns scene choices, party changes, payments and dialogue. A native completion receipt removes the scene from the selectable destinations in the current save. [Shared destination labels](STORYLINE_AUDIT_20261203.md#december-17-spoiler-free-destination-labels).

| Destination | Native entry and completion |
| --- | --- |
| Edgar and Sabin at Figaro Castle | After Narshe's defense, the north passage in Figaro 1F runs the visit when both brothers are active. A temporary party change and receipt 140 enable the alternate bedroom rest prompt with Edgar active. The end of the flashback sets 141. Both castle layouts use the same sequence. |
| Sabin visits Duncan's wife | The active-Sabin conversation at South Figaro map 63, actor 1, records 100. |
| Locke's memories in Kohlingen | Active Locke opens the scene at Rachel's house, map 100, actor 4, and the conversation in the herbalist's basement, map 102, actor 6. The scenes use separate receipts 144 and 145. The later Rachel route remains part of the Phoenix Cave reunion. |
| Rest at an inn with Shadow | A paid rest at Kohlingen's inn when Shadow is active can play the next dream. The inn selects the four dreams in order through receipts 465–468, with a random check before each one. A rest can end without a dream. |
| Recruit Shadow during Sabin's scenario | The cabin's actor 20 on map 73 offers to travel together. Receipt 71 completes this branch. The actor is removed once the Phantom Train has been left. |
| Hire Shadow in Kohlingen | The inn's actor 2 on map 98 offers to join for 3,000 gil when the active party has an open slot. Receipt 147 records payment and recruitment. The opportunity closes when receipt 158 is set. |
| Train with Duncan as Sabin | The cabin approach reaches map 272, actor 18, when Sabin is active. Receipt 464 records the completed training. |
| Gau and Sabin visit the cottage | Both active characters allow the complete native cottage and shopping sequence. Map 314, actor 3, starts it, and the return cell in the sequence records 470. |
| Strago talks with Gungho | The World of Balance conversation at map 180, actor 47, follows native receipt 282 and requires active Strago. The conversation records 283. |
| Strago and Relm visit Thamasa | Their visit begins at either of the two native town triggers on map 305 and sets 457. The next route leads to Ebot's Rock and uses the existing coral and Hidon guide. The conclusion sets 461. |
| Rest with Cyan at Doma Castle | Bring Cyan in a full active party after his reunion. The route reaches the floor tile south of the dream bed. Once the dream starts, this branch hands off to the existing dream guides. Receipt 455 marks the end of the character episode. |
| Cyan's family memories | The two optional outdoor scenes on Dreamscape map 534 have their own native contacts and receipts 452 and 453. Each remains an independent choice within the Doma episode. |
| Terra reads the diary in the Ancient Castle | Inside the castle, Terra's version of the diary interaction starts at map 518, actor 6. Receipt 430 is the native record that the diary was read. |

World of Ruin recruitment and mandatory scenes such as Setzer's memory of Darill continue to use their existing Storyline entries. The copied party data comes from the existing bounded active-corps reader. Kohlingen's two map initializers now accept the already-observed Locke role when projecting their native actor groups. Unknown membership does not authorize a scene. No scene flag is written by the mod.

## Opera House

Navigation, interaction speech and guide directions identify actor 21 on map
112 as the Impresario. Fourteen descriptions follow the native puppet tracks
in his conversation. They use the existing visibility and scene checks.

Before the first stage approach, guided Autowalk stops facing the score on
map 113. Press Confirm to read it, or start Autowalk again to proceed. The stop
is recorded when reached during the current game session. Reading the score
does not set a native progression flag.

The December 21 playthrough logged a standalone lyric heading at `173236.750`.
The native Opera coroutine references the heading twice. It uses it for a
one-frame window activation during setup, then closes that window on the next
coroutine step. It uses the same text again as the visible upper-left heading
for the first question, with the text alpha set to 1. The two later questions
use the same choice client and manager with no heading. The surrounding panel
and caption text have separate controls.

The dialogue reader leaves that exact heading to the choice reader. The native
question supplies the heading ID, and the Opera choice opening supplies the
actual controller for that occurrence. Once both options are readable, the
choice reader resolves the original game heading in the active language and
speaks it with the focused option. A question with no heading, a closed choice,
or a native scene change releases the pending heading.

The DLL used for the run at `180619.109` registered the question factory and
seven shared choice hooks. The compiled choice object and linked DLL lacked
the Opera choice opening hook. The focused fixture had called the detour
directly, so it could pass despite the missing registration. The regression
exercises the production registrar in FFIV and FFVI and dispatches the opening
and show through its registered callbacks. Focused delivery checks the linked
payload for both Opera producers and the heading's speech event.

At `185627.812` the initial option spoke alone with both hooks installed. The
original keyboard and touch Opera prefabs each serialize nine choice widgets.
Native `SetContentValues` activates the two rows with option text while
retaining the widget pool. The prior exact count of two looked at that pool
and rejected the heading. The focused fixture reproduced the failure with
nine widgets and two options. The reader now waits for the two populated
rows of the verified first question. The prefab reader and hash results
remain in the local evidence workspace.

The dialogue appearance, pagination, modal speech, battle focus and native
Opera checks passed. The nine-widget replay covers an initially hidden menu,
a later-drawn second row, an incomplete menu, and the subsequent unheaded
question. The focused build verified 79 embedded resources and the linked
choice reader. Isolated startup smoke passed. Defender reported no detections
on the 22-file payload. The scanner's exclusion query was unverified.
Installation matched all staged hashes and preserved 28 protected file states.
Receipts are in `build_check/ff6-opera-nine-row-20261221`. The owner's
subsequent run spoke the first lyric heading with the choice at 187239.937.

### Performance, aftermath and landing descriptions

The OperaController plays its cinematic roots on map 576. The main field
script observer could only see the theatre and post-show scenes. The mod
now reads the opening, stage, aria and waltz playback on their respective
coroutine callbacks. The staged sequences use the native director clock.
The aria verses, Draco's dance and the balcony use the active Animator
clip and normalized time. A cue needs the selected root, an active camera
and a clear screen. Timed input prompts take priority, and stale motion
cues expire after a clock jump. The callback does not write game state.

The field cues follow the dressing room, backstage, the rafters and retry
branch, the fall onto the stage, Ultros's retreat, Setzer's entrance,
the curtain, the airship cabin, the coin toss and the deck. The scene
`sc_e_0347_2` starts a 41-second automatic Blackjack flight on map 575.
Its own movement coroutine drives the three music-only cues. The landing
description waits for the world-map reveal in `sc_e_0347_3`. This flight
is distinct from Terra's earlier transformation.

Source locators and extraction receipts are in
`../tools/ff6-opera-descriptions-20261221` outside the repository.
The evidence includes the Opera animation curve and sprite tracks,
the compiled camera and Animator bindings, and the field and flight
commands. The cue strings are available in all 12 supported languages.

### Blackjack and Falcon navigation

The latest log reached a false remote Event at map 121, cell 8,11, then
crossed back through the same doorway. Entity 9 belongs to the exit into
map 122. Native script 1061 goes there on both branches and can play an
arrival scene on the early visit. The live scan and cross-floor list now
use a Map Exit at that threshold. The visible interaction label is Door.

On world map 1, entity 216 is the actionable Blackjack boarding contact.
It is listed as Blackjack in Vehicles and uses the normal Confirm
approach. The adjacent parked model, entity 219, is scenery. Its world
placement and later relocations are still owned by the game's map script.

The decks expose Helm under Objects when the native control is present.
The Blackjack's deck script enables group `ev_e_0421` after receipt 194
and withholds it during the first Imperial landing and later disabled
phases. The Falcon's helm is an ordinary deck object. Its cabin contacts
all connect through native GotoMap doors. [Room labels](../MAP_LABELS.md#ffvi-airship-rooms)

### Battle timer

FFVI's earlier timer installation registered plain T only. Ctrl+T now
reuses the FFV reader for `BattleScreenTimerManager`. It reads the native
visible minute and second labels in battle, independent of field timers.
Hidden, faded or incomplete widgets are rejected.

### December 21 offline replay

The six focused checks passed. The playback fixture exercised all 40
opening, stage, aria and waltz cues through the observed native clock
interfaces. The field fixture replayed the 22 added field placements and
the three flight cues. The 40 timer assertions cover the new FFVI binding
and the existing FFV and FFIV timer behavior. The scanner and production
router replays checked the Blackjack boarding and helm interactions, the
engine-room exit, and approaches to the Falcon helm from both native deck
arrivals. The build verified 79 embedded resources and passed startup smoke.
Defender reported zero detections on the 22-file payload. The exclusion
query was unverified and no local signing certificate was available. All
installed hashes matched the scanned files, and all 28 protected file
states were preserved. Local evidence is in
`build_check/ff6-opera-airships-20261221`. Timing and speech delivery in a
new gameplay run remain unverified.

## Figaro routes and Kohlingen names

The owner's return through Figaro B1 waited 2,360 ms for the route. Its calculation took 43 ms. The route had spent 2,290 ms behind the inventory's remote exit scan. A later request without that scan ahead of it took 84 ms total. The inventory now runs on a separate below-normal-priority worker, leaving the interactive navigation queue available for route starts and continuations. The worker test holds an inventory scan open and checks that the route's queue can still complete work.

The original world bake omitted the castle's relocated doors. The World of Balance initializer relocates native doors 209 and 210, and the World of Ruin initializer relocates doors 154 and 155. The bake retains the native eastern and western positions. The resolver uses the known castle surface and relocation flags before accepting a doorway. The decoded comparison preserves terrain, transport and masters across all 638 maps. Only the four door placements change between the two world maps.

Kohlingen map 101 contains the Green Beret and the stair to the room where the herbalist keeps Rachel. It is the Herbalist's House. Its lower floor and the two World of Ruin copies share the corresponding house and basement names. Rachel's house is a separate building.

## Zozo clock guide

The owner's request started beside the clue clock in the weapon shop, map 387. The guide took the exit to the street toward the inn, map 386. It recalculated the inn route after the intervening battle, before a movement command cancelled the walk. The first step now explains that the clock in the weapon shop gives a clue and that the clock players can set is in the inn. The existing native exit, choice and chest sequence remains the same.

## Offline verification

The first Figaro replay found that the World of Ruin map initializer can stop at native Deathgaze placement before reaching the later castle branch. The doorway now reads the exact surface and relocation receipts directly. The rerun passed 441 Storyline assertions over 535 production route legs with zero worker-native calls. A seven-contact supplement reached the World of Ruin innkeeper, Gungho, the diary and all four native pads for Cyan's two additional memories. The 638-map bake matched the extracted collision grids. Gameplay confirmation and post-install timing remain open.

The Zozo replay passed 13 route cases, including the actual clue-clock approach, and four floor continuations. The guide model checked 715 physical identities and the guide controller passed. The inventory barrier test, all-six browse and geometry checks, and DLL startup smoke also passed. The startup host resolved all 47 exports and loaded the same DLL as the installed copy. Defender reported no detections across the 22 exact payload files. The scanner could not verify exclusion status. No local signing certificate was available. FFVI's installed payload matched all 22 scanned hashes, and 28 protected file states matched the preflight. The candidate and receipts are under `build_check/ff6-field-followup-20261216`.
