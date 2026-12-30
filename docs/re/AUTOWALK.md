# Shared autowalk and simultaneous navigation, 2026-10-11

## December 30 guidance handoffs

A route can reach a prerequisite that needs the player's Confirm. The walking
axis releases and the selected goal stays active. The native event starts the
handoff. A same-floor return replans from the settled position, and a map
transfer uses the observed arrival. Manual movement, opening a menu, and the
stop command release Autowalk. Native interaction prompts supply the action at
a contact such as Ultima Weapon.

Directions, puzzle steps, Storyline, and Autowalk all defer ordinary
interaction labels to the native proximity reader. A route phase can
still own a manual interaction handoff with zero guidance text. The
route waits for the event and replans from its verified return. Authored
recipe keys for ordinary contact are classified before localization.
Facing, puzzle mechanics, choices and timed actions can still be spoken
by their own guidance producers.
The intermediate contact's facing stays attached to its route phase.
For a same-room passage, Pathfinder can list the bearing to a local
destination. A destination beyond that room can show **Passage required**
when a passage in the current room is the next leg. The return from
Ghido's Cave lists **Stone must be moved** while the stone blocks the
submarine route. Explicit directions give the step to move it.

## December 11 FFV Rift sand currents

Map 525 has 52 permanent ground-layer sliding-floor areas covering 169
cells. The deployed collision grid accounted for the walls but omitted
the direction and movement imposed by the sand. A south step from
`(16,23)` onto actor 111 at `(16,24)` sends the party north to the same
starting tile. The earlier eastward detour avoided that contact. A north
step from `(28,16)` onto actor 125 at `(28,15)` sends the party south
again. The adjacent sand at `(27,15)` carries the party north. It links
to the east, south and east sections that land at `(32,11)`. The native
greeting remains at `(53,14)`.

The raw evidence is `Map_30550` in the local `ff5_objects.jsonl` and
`ff5_grids.json` under `../tools/mapdump/`. The native area handler is
`FieldSlidingFloorGimmickAreaEntity.UpdateGimmick` at RVA `0xEBFC80`.
It uses native Gimmick movement and submits the next cardinal move.
The directions and movement ownership match the [verified sand rooms](FF5_DESERT_20261105.md).
The offline replay can reproduce both short loops directly from the
area and collision data without operating the game. Its longest valid
automatic carry was 15 tiles.

The [bake tool](../../tools/desert_currents.py) adds those exact areas as
private current metadata. The FFV bake comparison preserves every
collision grid, native object and table in all 655 rooms. The existing
router can now enforce the sand's outgoing directions. This replaces
the earlier tile-specific detour. Autowalk offers the entry step and
lets the game execute the slide. It waits for ordinary field controls
and a settled tile outside the sand, then requests the next leg to the
same destination. A battle discards the interrupted handoff and replans
after the field returns. Both paths use the established owner and worker.

The [route replay](../../tools/browse_route_check.cpp) follows player
steps and native slide chains separately to the scene trigger from the
logged starting positions and the landing tiles. The
[input replay](../../tools/autowalk_native_check.cpp) checks the first
westbound step, one entry input, silence during the native ride, and
resumption after a turn or battle. Both passed. The FFV Storyline replay
also passed 257 legs from Bal through Galuf's world and 222 merged-world
legs, with zero unresolved contacts and zero owner-only worker calls.

FFV was updated at 10:54 Pacific. The isolated smoke host resolved all
47 exports. Defender reported zero detections in the 22-file payload.
Windows denied the exclusion query, and no local signing certificate was
available. All installed payload files matched the scan manifest. The
27 protected file states and seven saves matched their previous hashes.
The installed DLL SHA-256 is
`c34cbe815b1efc40168c0bbc7d5945216244f84ddf0552a81960c06eba81112e`.
The build, preservation, native route and installation receipts are in
`build_check/ff5-rift-sand-20261211/`.

The owner confirmed Autowalk reached the greeting in gameplay. FFV log
session `76093156`, part 0, starts the walk at `76131.546`, resumes
after an encounter from `(36,11)` at `76155.046`, and plans the final
step from `(52,14)` at `76156.375`. The game enters the scene at
`76156.484` and restores field control at `76194.281`. The missing
animation descriptions are [queued](VISUAL_DESCRIPTIONS_20261119.md#queued-december-11-ffv-rift-desert-greeting).

## December 11 FFV reviewing the selected Rift event during Autowalk

The next gameplay log shows successful plans from `(28,19)` and
`(28,16)` to the same desert scene. Autowalk began at `65991.953` and
`65993.875`. Both attempts stopped less than half a second later, in the
same update as Previous Entity at `65992.421` and `65994.328`. The first
walk moved three tiles north. After the second stop, the scanner still
reported `(28,16)` and the same event, the only row in Events.

Autowalk used to classify the physical browse key as manual input before
the browse handler ran. The handler then wrapped to the same event and
cleared the saved route. Effective Previous Entity, Next Entity and
Announce Entity bindings now reach their readout handlers while Autowalk
is active. A cycle back to the same entity preserves the walk and its
transition history. Choosing a different entity stops the old walk.
Real movement and the directions/stop command still take priority.

The regression spans [effective input registration](../../tools/transition_input_check.cpp),
[the Autowalk owner at the logged approach and turn](../../tools/autowalk_native_check.cpp),
and [selection and speech](../../tools/navigation_speech_check.cpp).
The [Rift route replay](../../tools/browse_route_check.cpp) includes both
start positions from the latest log and follows the actual path to the
scene trigger.

The focused build passed all four checks. The smoke host resolved all 47
exports. Defender reported no detections in the exact 22-file payload.
Windows denied the exclusion query, and no local signing certificate
was available. FFV was updated at 08:57 Pacific. Every installed payload
hash, 27 protected file states, and seven saves passed verification.
The installed DLL SHA-256 is
`cfbaba2f1ed4792a5f3a199b22182d39616938e9b6fd1ba5c51228e559066334`.
Receipts are in `build_check/ff5-rift-review-20261211/`. Live gameplay
confirmation is pending. The user's Autowalk toggle was off at install.

The owner clarified that the stops were deliberate checks after a walk
failed to advance. In the second attempt the settled cell read by the
next browse request was the same as the route's starting cell, despite
four movement callbacks. Those callbacks announce input processing and
do not certify displacement. An earlier attempt also returned to the
same cell after an encounter. The review change addresses cancellation
only. The remaining failure is between route publication and arrival at
the next route cell.

The installed FFV assembly's ground callback computes the destination
from the supplied axis. `FieldPlayer.MoveTo` at RVA `0xF01260` calls
`FieldSpriteEntity.MoveTo` at `0xEC0880`, which delegates to
`FieldEntity.MoveTo` at `0xEF7060`. The controller callback log alone
cannot see the latter's accepted `DestPosition`, movement duration or
settled tile. To reproduce this with targeted live evidence, correlate
that native destination and the next settled cell with the planned edge
on the existing FFV ground movement hooks. Scope the trace to map 525,
actor 10 and the active walk. A new runtime trace requires the owner's
explicit approval.

## December 11 FFV Rift greeting and route recovery

The owner log records the walk from `(16,23)` to the desert greeting
at `60156.406`. The next off-route observation was `(24,24)` at
`60157.031`. The route follower required the exact next cell and cleared
the destination when it saw that settled position. Later attempts
resumed after encounters at `(28,16)`, where the greeting was announced
as `25.1 steps East`. The straight-line distance omits the turns. The
production route from that position takes 29 steps to actor 10 at
`(53,14)`.

Autowalk can skip up to four observed cells along a straight section of
the active phase. It cannot skip a turn or a vehicle handoff. If the
settled cell is outside that section, the shared owner releases movement
and requests a fresh route from the current position to the same target.
There is one outstanding request per walk. The owner waits for the
matching native controller to settle and keeps its existing retry limit.
A planned transition with a different arrival map can replan from the
actual map when the route owns a persistent destination. Scripted guide
steps still require their own verified arrivals.

FFV's ground input path forwards the movement axis to
`FieldPlayerKeyController.OnTouchPadCallback` at RVA `0x7C6530`. It
adds 16 times the axis to the current local position and rounds the
requested endpoint. The installed `GameAssembly.dll` matches the FFV
binary hash in the Library section below and contains that multiplier.
A full tile displacement carries any offset into
the next tile. For the Rift greeting only, Autowalk derives the input
from the position and the next cardinal tile center. It asks the game's
existing movement check about that same endpoint. The game remains
responsible for collision, stepping and starting the event.

The [browse replay](../../tools/browse_route_check.cpp) uses the
deployment map data, native scene contact and production route worker.
It feeds the recovered ground input calculation back into Autowalk at
every step from five desert starts, including `(24,24)` and `(28,16)`.
The [owner replay](../../tools/autowalk_native_check.cpp) covers an
off-route landing, waiting for movement to settle, a replacement route
to the same event and continuation after an unexpected map arrival.

All five desert walks reached the trigger. The native and route follower
checks, the FFV guide owner check, and the browse regression passed. The
FFV Storyline replay covered 257 legs from Bal through Galuf's world and
222 in the merged world with zero unresolved contacts or owner-only
worker calls. These are offline results. The scene has yet to be
confirmed in live play with this build.

FFV was updated at 07:29 Pacific. The smoke host resolved all 47 exports.
Defender reported zero detections in the exact 22-file payload. Windows
did not allow the exclusion query, and a local signing certificate was
unavailable. Every installed file matched the scan manifest. The 27
protected file states and seven saves matched their pre-install hashes.
The installed DLL SHA-256 is
`335a427fec2c6075201ddab058c6ccb78eaae9170280d9f7553dd0647abfe566`.
The receipts are in `build_check/ff5-autowalk-route-recovery-20261211/`.

## December 10 vehicle readiness during Autowalk

The vehicle readiness reader observes the native landing guide in all
six games. While Autowalk drives the current leg, it records availability
changes silently, including landing, diving, surfacing and the FFIV
hovercraft actions. A new availability change during manual travel is
spoken even with Autowalk enabled. The native action choices and the
selected route's directions keep their regular speech.

## December 10 FFV long airship trips

The merged-world log records a 199-step route from Tule's vicinity
toward Crescent that repeatedly replans from (130,88). A 172-step
route to Jachol reaches its landing point in the same session. The
route follower has no total-distance cap.

The Crescent route's first southbound tile is Tule's ground entrance.
The single-edge Autowalk check treated its next tile as a ground-entry
goal and rejected flying over it. The planner had already accepted that
flight edge. The movement check now uses the planner's airborne goal
policy until landing. The native position veto, movement input and
landing checks are preserved. The merged-world replay follows the
full Crescent and Jachol flights.

The next owner log contains an 84-step retry loop to Carwen, which
also rules out a 125-step cutoff. The Phoenix Tower request in the
same session has a separate limitation. Its desert does not have an
airship landing connected to the tower entrance. The Black Chocobo
can land in the eastern forest and the party can continue on foot.
[Pixel Remaster route](https://www.youtube.com/watch?v=1RJ3TmSEYD4)

## December 22 FFVI Blackjack flight out of Narshe

The owner took the wheel on the flight deck and started Storyline Autowalk at
Overworld (84,34). The log records 22 calculations of the same route over the
next 13 seconds without moving. The production fixture found the flight. The first
northbound edge into (84,33) failed the Autowalk movement check because that tile
also holds Narshe's ground entrance. Starting one tile east let the old route
advance, a useful comparison for the location-dependent failure.

The per-edge check now applies FFVI's flight policy to the live airborne
vehicle. Passing across a ground entrance stays in flight. The native collision
query still vetoes movement, and the route still uses the native Back landing
action and the normal walk into the destination. The fixture follows the
production route through every edge from both starts, verifies the landing and
entry, and explicitly checks a native movement veto.

The owner log and offline results are in
`build_check/blackjack-storyline-flight-20261222`.
The FFVI Storyline, Imperial route and shared native Autowalk checks passed.
The verified build is installed in FFVI. Gameplay confirmation remains open.

## December 10 FFV Pirates' Hideout airship approach

The owner's Black Chocobo route from (173,232) in the merged world
returned “No safe route found” at `625829.578`. The same log records the
airship route from (175,232) at `625852.000`, the walk from its landing
at (166,107) at `625863.906`, and the actual arrivals in Cave 3F and the
Pirates' Hideout. The upper cave entrance is map 19 actor 87 at
(166,106). Its connected landing tiles are plains. The surrounding
Black Chocobo forest landings have no walk into that approach.
[The airship approach in Pixel Remaster](https://vorxu.com/final-fantasy-5-pixel-remaster/walkthrough/airship-exploration#pirates-hideout).

For that exact entrance, the existing craft-change planner can now use
an observed parked merged-world airship. It lands the Black Chocobo
near the parked airship, walks to the boarding contact, boards and flies.
The normal final walking leg takes the cave entrance. The transfer
retains observed vehicle occupancy when choosing where the bird can land.
Without a feasible transfer, the route says “Requires Airship.”

The [production replay](../../tools/ff5_pirates_route_check.cpp) starts
in both logged poses. It checks the landing, dismount and boarding
phases, then follows the real cave arrival and walks to the Hideout
entrance. The baseline reproduced the Black Chocobo failure while the
direct airship approach passed. The corrected focused replay found
both routes and reported zero worker-native calls. The combined build
also verified both merged-world airship models and the missing-airship
message. The browse and FFV story-contact regressions passed on the
vehicle-transfer build. [Kuza's altar-room exit](FF5_REWARDS_AND_LAP_20261105.md#sealed-room-return-exit)
is verified in the combined update.

## December 10 FFV Phoenix Tower vehicle transfer

The later owner log selects Phoenix Tower at (186,88) from (205,200)
and returns “No safe route found.” The previous flight replay started
on the Black Chocobo. It did not cover the player's current airship
approach and the required change of vehicle.

The normal planner now uses an observed parked Black Chocobo when it
can reach a legal transfer from the current craft. Before the bird is
released, the route takes a live Phantom Village entrance and retains
Phoenix Tower across the town's doorways. It leads to the actual
Black Chocobo interaction on the west side. Actor 80 runs
`Map_20200/sc_e_0277`, which returns to the merged world and mounts
transportation 5. The existing flight and landing planner then finds
the connected forest and the walk to the tower. The model's native
step checks also recognize flight over ground entrances.
[Village route](https://vorxu.com/final-fantasy-5-pixel-remaster/walkthrough/phantom-village).
[Tower route](https://vorxu.com/final-fantasy-5-pixel-remaster/walkthrough/odin-bahamut-and-phoenix-tower).

The production replay starts at the logged airship position and the
actual relocated village entrance. It follows the six intervening
doorways to the west enclosure, verifies actor 80's native interaction,
and follows every Autowalk flight edge after the boarding scene. It
then lands in the forest connected to the tower entrance and walks
to the selected tile. The alternative uses an observed parked bird
with a legal airship landing and boards it directly. The focused
browse, village, exit, narration and native Autowalk checks passed.

The smoke host loaded the 79-resource DLL and resolved all 47 exports.
Defender reported no detections for the exact 22-file payload. Windows
denied the exclusion query, and there was no local signing certificate.
The combined update was installed and verified in FFV at 09:20 Pacific.
The verified DLL SHA-256 is
`dc29c87efa2e32ee6581d4a2b5d9b785442e998ab865bf20035a7db81f15a975`.
The payload manifest and scan receipt are in
`build_check/ffv-phoenix-transfer-20261210/`.

## December 11 FFV Rift flight and desert approach

The owner log records an upgraded Airship on the merged world map and
the selected Rift contact at `(182,135)` failing at `57377.500`. The
request had the generic Events approach. Manual flight started the
native scene at `57390.593` and reached the ready Rift field at
`57399.718`. The sixteen adjacent contacts use the same native script
and first scene arrival.

The route worker identifies the selected Events row by its baked
map, actor, and contact. It uses the existing aircraft and progression
rules for the Rift. Each active copy of the contact can finish the
flight on entry. Autowalk's move validation admits the native contact
on the final flight edge and still asks the game's collision query.

Inside the Rift, the selected desert scene is map 525, actor 10 at
`(53,14)`. The owner could reach the desert from the entrance. The
route then reappeared from `(16,23)` after repeated encounters at
`57585.984`, `57604.718`, `57620.015`, and `57646.953`. The old
route turns south there and then east. The scene route now uses the
parallel eastward approach, turning south farther along the same
passage. Both paths have the same length from the reported position.
The gameplay cause of the repeated native return to that tile is
unconfirmed. This route change applies to the greeting from both the
Events list and Storyline.

The offline browse and Autowalk replay passed for every Rift contact,
both aircraft variants, and the three desert starting positions. The
desert replay used the observed scene trigger and followed every
movement edge to `(53,14)`. The merged-world Storyline replay passed
222 route legs, including the native landing in the desert. The Istory
Falls lookalike entrance and its other routes passed 305 legs.

The broad `storyline_check` passed its FFV cases. Its legacy FFIII loop
still advances saves by subtracting an objective-ID base instead of
applying the native prerequisite receipts, and stops at 90 objectives.
The maintained FFIII replay passed 391 legs with actual arrivals and
receipt changes.

## November 30 FFV field Confirm

The owner's FFV log records the return from the Library's one-way shelf
detour. Autowalk kept the world-map exit through two step-on bookshelf events.
It attempted the examined B1 shelf, actor 21 on map 275 at 683684.359.
The ordinary interaction cue followed. The log confirms Auto-interact was
enabled. That build logged its call to the player helper before any native
event receipt, so the cue and subsequent event do not establish how it started.
The retained Karnak log does not contain a current unopened-chest attempt.

FFV's keyboard and gamepad field Confirm run through
`FieldPlayerKeyController.OnKeyDown` (RVA `0x7C5EE0`). It searches the
current cell and forward positions through `IsExistInteractiveIconByPosition`
(`0x7C4B00`). It checks player operation and requests the actual action
through `EventProcedure.RequestEntityAction` (`0x8E3590`). That method
creates and enqueues the field task, either directly or through
`RequestActionTask` (`0x8E3360`). FFV's interactive actor getter
`IntaractiveFieldEntity` (`0x34D680`) returns the same live object.
The later `FieldPlayer.TakeAction`
(`0xF017E0`) call is conditional on the action type. Calling that helper
directly missed the normal task request for examined controls and treasure.
The route-touch controller uses its exact `IInteractiveEntity` overload at
`0x7CDA70`, which sends the same event request. All addresses are for the
FFV binary SHA-256 recorded in the Library section below. The local extractor
and trace are in `../tools/ff5_autointeract_20261129/confirm_dispatch_trace.py`
and `.txt` outside Git.

A settled keyboard/controller arrival now issues one normal Confirm. The
native lookup is constrained to the planned actor's live identity where
available, ID, type, tile, and layer. It also checks that the actor can
act and any chest is still closed. A different current-cell result is
cleared so FFV can look forward for the actual target. The visual marker
for a zone passed on the way cannot veto or authorize this Confirm.
Manual Confirm keeps the game's target priority. The route-touch path
uses the fresh native observer's exact candidate. FFV logs the request
and, separately, a returned native event action for the exact actor.

The normal field input owner runs the check after checking manual input,
field readiness, pose, and facing. The extra target filter exists only
for the synchronous call and stores no game references after it. Outside
the call both detours pass through. A rejected request retires the attempt
without automatic repeats. Planned shelf continuation is armed first and
still waits for the expected script to return. The native-input fixture
covers an unrelated interaction seen while walking and at the stance,
selected and guided unopened chests, native rejection, manual priority,
the touch route, and continuation through an examined shelf that queues
its action without a separate player-helper call. Gameplay and actual
game-thread timing await user confirmation.

The focused production build passed `autowalk_native_check`,
`autowalk_check`, and all 18 Library route witnesses. It verified 73
embedded resources. The smoke host loaded the exact DLL and resolved all
47 exports. Defender reported no threats in the 22-file payload. Windows
denied its exclusion query and no code-signing certificate was available.
The installed Steam FFV payload matched all 22 scanned files and preserved
23 protected file states. The installed DLL SHA-256 is
`9f9dde8c88ea74b9ed5fa17b1b802ab2ad96a69e8e02866a544dd1bb2fc076e8`.
The previous verified install is reproducible from commit
`e098493b6a2faad46b689ffd039ce32e83d8d5c8` using its focused build
and deployment procedure below. Receipts are under
`build_check/ff5-confirm-20261130/`.

## November 30 Library bookshelf continuation

The owner's FFV log records the B3 floor shelf entering Event at
681505.765. The walk dropped its onward leg before the field returned.
Auto-interact confirmed the examined shelf at 681514.484. A later
confirmation at 681671.625 hit the one-second route wait limit at
681672.640, before the native Event started at 681673.625.

Library route phases carry the exact native asset name from the reviewed
control and the normal collision approach. For a step-on shelf, only the
final verified movement arms the continuation. For an examined shelf,
one native Confirm follows the existing identity, facing and stance
checks. The queued Library action has three seconds to start, covering
the observed two-second wait. A matching accepted native script can
resume once from the next ready field snapshot. Manual input keeps its
existing cancellation path on the input owner. The game owns the axis
during the shelf handoff and no route capture or plan runs during it.

The exact FFV script master resolves actors 13, 15 and 16 to their three
B3 assets. The same existing script hook observes acceptance for other
reviewed Library prerequisites. It checks the bounded native name only
when a planned contact or a confirmed interaction is pending. FFV's
`EventActionScript.RunScript` calls `EventProcedure.EventRunScript`
before requesting its native state. The exact-build static comparison
uses the existing FFV DLL SHA-256 `355bb0eccd3cf6a2cb70d48f2329379eb98d4b5085971d46985154a882dcfb17`.
The source-bearing output and its extractor are outside Git in
`../tools/ff5_library_20261101/autowalk_entry_trace.txt` and `.py`.

The native-shaped checks cover a step-on shelf with Auto-interact off,
one examined-shelf Confirm followed by a two-second queued start,
native axis ownership during the wait, and an unrelated script that
cannot resume the walk. They require one fresh route to the original
save point after native readiness. The shared six-game Autowalk checks
pass. In-game confirmation of the installed fix remains pending.

The focused build verified 73 embedded resources. The smoke host loaded
the DLL and resolved all 47 exports. Defender reported no threats for
the 22 scanned payload files. Windows denied the exclusion query and
the local signing store had no code-signing certificate. The Steam FFV
installation matched all scanned files and preserved 23 protected file
states. The installed DLL SHA-256 is
`0b596eb35fc1135bb33330c015849274fcb3bd9b3bfb0146d808afcd19ff122f`.
The receipts are under `build_check/library-autowalk-20261130/`.

## November 29 confirmed interaction stance after walking

The owner's FFV log shows Auto-interact enabled at 573595.781 and a
three-step elevator approach on maps 257 and 635. The game announced the
native interaction cue at 573636.718 and 573750.703. The next recorded stop
was the player's cancellation. The ordinary visual interaction cue can
appear while the walk is still waiting. It does not establish that Confirm ran.

The shared follower now treats the last step to an examined control as an
interaction stance. Only a walk-on transition can use that walking edge to
arm a map wait. A temporary input handoff on the last elevator step can
otherwise enter the map wait before Confirm has been sent. The regular input
update services the exact settled stance even if the final movement getter
does not run. This check is scoped to one planned endpoint and does no native
work while the field is unready. Manual input and cancellation still win.

After the turn, the existing native observer confirms the actionable actor
against the plan's identity, tile, layer, type and heading. No candidate is
acted on while walking past a prompt. Confirm at a required control keeps
the route and arms the expected native continuation before dispatch.
Confirm at the selected final actor ends the walk. The regression fixture
exercises a three-step lift approach on map 257, a disabled controller during
the last step, a settled stance without a final axis callback, and an
unrelated NPC reported both along the route and at the stance. The runtime
logs record the exact route actor only when Confirm is about to dispatch.

Gameplay confirmation remains open. The affected scope is the interaction
arrival and input handoff. The preceding map and route audit remains closed.

The subsequent chest report was also from the public V1.1 build. The log
shows an encounter chest in the castle at 574581.718 and the town chest at
575240.546. The selected town chest's route settles beside actor 144 on
layer 2. The native regression replays that stance for an ordinary selected
chest and a guided chest, with no final axis callback in either case. It
requires one Confirm against the unopened native chest and one end to the
walk. Native item and chest encounter results keep their existing owners.

The focused build ran `autowalk_native_check`, `autowalk_check`, and
`ff5_fire_ship_route_check` with zero failures. The ship replay covered
1,491 assertions, 2,959 route legs, 64 playable arrivals, and 71 objectives.
The exact local candidate verified 73 embedded resources and all 47 proxy
exports in the isolated smoke host. Defender reported no threats and zero
matching detections for the 22 local payload files. The exclusion query
was protected. The candidate hash, resource and scan receipts are in
`build_check/ff5-elevator-autointeract-20261129`.

## November 28 automatic interaction and continuation

Auto-interact uses the native Confirm action at the selected endpoint and
at required interactible route stops. The planned actor includes its native
type, ID, tile and layer. An ordinary destination can be inferred from its
physical route and still receive Confirm. The game must select the same
actor from the player's verified facing. The final action retires the walk.

The FFV log showed stops on lift maps 263 and 264, even after the player
enabled Auto-interact. The lift leg supplied a manual prompt but no native
actor. The planner now joins a deterministic examined transition to its
physical actor. It excludes timed choices, recurring NPC crossings and
random outcomes from automatic route continuation. Authored switch and
lock prerequisites supply the same native identity. The owner pauses
movement before Confirm and waits for actual field control before one
new plan. A repeated request for the same control and heading immediately
after its script falls back to a prompt.

An elevator can pass through native ChangeMap or switch to the destination
map within its Event script. In both paths Autowalk owns the expected map
before Confirm, so the initial Event cannot discard the onward destination.
Same-floor controls use the native Event or Gimmick return and fresh field
geometry. Walk-on doors keep their existing continuation path.

The native fixture verifies one Confirm, direct Event-to-map and ordinary
map-change continuation, waiting for the native controller, a same-floor
switch replan and the duplicate-action fallback. The ship replay passed
1,491 assertions and 2,959 route legs, covering both directions of all
five lifts and selecting each lift itself. Gameplay confirmation is pending.

## November 27 battle return and chest selection

Battle entry retires synthetic input and pending route work in the native
prefix. A walk with an owned destination keeps its goal through the battle.
Native battle results alone do not start movement. Once the field owner,
controller and player placement are ready, Autowalk requests one new route
from the actual landed floor. Native battle input remains usable throughout.
Title entry, explicit stop and party changes retire the held destination.

The selected chest keeps its map, ID, tile and identifying name if the next
floor's filtered view temporarily omits it. A manual navigation request still
uses that chest during the gap. Auto-interact requires the matching native
unopened chest to be actionable at the planned stance. The Karnak guide owns
its walking target separately and continues only on the actual chest or story
receipt. [Timed Karnak guide](FF5_KARNAK_20261105.md#november-27-timed-treasure-route)

### December 11 selected destination replaces the puzzle walk

The Great Sea Trench log records a chest walk starting at `51949.046` and
entering battle at `51950.343`. When the battle ended at `51965.968`, the
earlier guide started another walk and reached a switch. The normal battle
return still had the chest. The guide independently scheduled a new route
on the same field-ready event and that route took control of Autowalk.

When an explicit destination walk is accepted, Autowalk now retires the
preceding guide's preview and queued automatic continuation before asking
for the selected route. That route keeps its exact identity through battle
and replans once from the ready field. A battle during a guide-owned walk
still uses the guide's native return checks. Shift+G can resume guidance
from the current puzzle state.

Offline, `autowalk_native_check` resumed the original chest through the
native battle-return entry points and verified the first movement input.
`puzzle_guide_check` and `ff5_library_owner_check` verified that the old
guide stays idle without speech and can be requested again. The existing
Great Sea Trench routes passed `ff5_trench_route_check`.

Installed in FFV together with the [Teleport input fix](STORYLINE_AUDIT_20261203.md#queued-december-10-pathfinder-lock-after-dungeon-teleport).
The startup smoke test resolved all 47 exports. Defender detected no
threats in the 22 exact payload files, and installation matched those
hashes while preserving 27 protected file states and seven saves.

## November 27 continuation through doors

Karnak Castle’s automatic doors can enter and leave the native Gimmick
state on the same map while a route still has several turns to go. This
previously canceled autowalk. The matching binaries for all six games
request that state from `EventProcedure.EventOpenTrigger`. FFIV–VI also
have script-open doors identified by the navigation bake. The bake saves
the script asset from the same row as the already verified contact and
collider changes. The script hook compares the asset with that floor’s
bounded door list before the native event starts.

Autowalk pauses only after one of those calls actually requests the native
door phase. It keeps the selected destination and releases movement during
the animation. On return to the same map, the field observer invalidates
the old geometry before marking the door complete. The regular input
owner waits for the native controller and final placement, then requests
one route from the current position. Existing expected-map continuation
takes over whenever a real map transition starts. Manual input, battle,
party changes and menus interrupt the walk. Battle has its own field-return
sequence described above.

The native fixture covers the stock and scripted door sources, a door
with no state change, the wait for controller ownership and final
placement, one replan for the original destination, and an unrelated
script. Karnak Castle gameplay confirmation remains pending.

## November 27 facing and automatic interaction

Autowalk uses the planned cardinal heading after the final native move
finishes. The Fire-Powered Ship control prefixes previously put their heading
only in localized guidance. The route now carries the heading and the
control's native entity ID, type and cell through the same follower.
The side-room unlock uses its verified normal interaction approach.

The independent Auto-interact preference is saved under Navigation and
defaults off. With it enabled, selected ordinary NPCs, chests and objects
can use one native confirm at their planned approach. The verified ship
switch prerequisites can do the same. A fresh native interactive search
must occur after the turn. The current observer, heading, actionable
target, ID, tile, layer and any available selected live identity must match.
Manual input and the navigation stop key have priority. The wait ends
after a quarter-second if the native target never matches.

The field owner releases movement before calling `FieldPlayer.TakeAction`.
Native keyboard and touch paths call the same method in the installed
titles. FFIII's keyboard path calls it from the field controller's callback.
Each interaction retains the game's usual dialogue, scripts and world
changes. The November 28 continuation rules govern required interactions.

The offline checks exercise zero-step facing, post-turn native searches,
same-ID impostors, a different observer and layer, the stop key, manual
input, native interaction veto and one action per arrival. The full ship
route replay checks the authored headings and entity IDs while retaining
all forward and return trips. In-game playback remains to confirm.

## November 28 walking obstacle correction

The manual readout observes each direction independently of the wall sound.
A quick turn can replace an older pending sample. A direction still held
after a completed step gets one trailing check at the new tile. Only a
stationary attempt that the native field collision check rejects refreshes
directions. The latest route and movement generations must still match.
The same held direction at the same tile speaks once. Map and battle entry
retire the observation before it can read the native player again.

## December 10 directional puzzle guides

Shift+G can give the puzzle's verified field leg to the existing native
walker. This respects the Autowalk and Auto interact settings. A manual
spell or menu choice still uses its own instruction and game controls.
Native arrival and operation receipts advance the guide; automatic route
readout only controls spoken route continuation. FFIV's Troia contact
underfoot uses a separately routed adjacent tile before routing back onto
the switch.

When an active guide repeats an instruction during a native menu, Shift+G
keeps the current Autowalk preference for the next field leg. The native
menu owns the choice, spell or item use. The guide requests movement when
the game returns field control and the applicable receipt is available.
Disabling Autowalk clears the pending walk.
[Menu handoff replays and installation](STORYLINE_AUDIT_20261203.md#december-12-directional-guides-and-native-menu-handoffs).

FFV continues to use Karnak's existing deadline and the Castle Exdeath
passage's exact single-input release. Jachol and the Pyramid use the
settled phase observation. FFVI uses its established roof, Sealed Gate
bridge and Owzer door opening observations. A windowed route submits
only its approved movement phases to the input owner. Before starting
the first edge, the walker checks the native tile duration against the
conservative end of that opening. A stale release cannot fall back to a
general route through the timed tiles.
The installed FFVI `FieldPlayer.GetMoveSpeed` at RVA `0xFF2DE0` returns
the `0.24`-second base interval divided by the current movement
magnification. The test uses that interval for FFVI. The binary evidence
stays in the workspace's non-repository research folder.

The focused guides and native input fixture cover stale routes, explicit
stop, native choice ownership, exact arrival and continued movement with
automatic readout off. Physical route replays use shipped map data.
Final reruns and installation status are tracked in the
[active work queue](STORYLINE_AUDIT_20261203.md#first-in-the-work-queue--autowalk-for-every-directional-puzzle-guide).

## November 29 Shift+G route readout

The shared authored guide, FFIII form and circuit guides, FFV guide and
FFVI story guide pass the same leg limit as manual pathfinder directions.
The route worker supplies the spoken prefix and keeps the underlying
walking phases. The next action stays with the route that reaches it.
Guide-owned automatic readout observes the spoken tiles and restarts the
current guide from the live position after the chunk, a confirmed obstacle
or field return, or the expected map arrival. Native action receipts still
decide guide progress. Automatic readout off leaves further walking
directions to Shift+G. Timed crossings keep their separately timed cues and
their complete movement preview where one is needed.

In Karnak, the existing Autowalk and Auto-interact settings still control
movement and chest interaction. Ending Autowalk gives one manual readout.
The cutoff still announces that it is time to leave. Offline evidence for
the setting, chunk completion, and native-ready arrival is recorded under
`build_check/ff5-library-guide-readout-20261129/`. Natural play remains
pending.

## November 27 manual route readout

The shared Navigation menu saves the full readout switch, the chunk size
and the automatic continuation switch. Full readout defaults off, so new
settings start with three direction runs at a time. Chunk size accepts one
through twelve. Turning full readout on gives the original directions format.
Saved choices take precedence. Automatic continuation defaults off. The
game-specific language catalog resolves all seven menu and help entries in
the twelve supported languages.

The navigation worker formats the spoken prefix from the same route
phases used for the full report. It keeps the underlying route and
Autowalk plans intact. An action and its facing instruction stay with
their actual arrival. The worker provides exact walking cells for an
incomplete chunk when those cells can be observed. The native movement
input callback schedules a bounded position sample for that issued chunk.
Verified progress to its end requests fresh directions for the same
selected target. Menus, transition prefixes, battle entry and target
changes retire old walking instructions. Automatic continuation uses
queued speech.

Cross-floor continuation requires the observed route entry and a ready
arrival on the expected map. Battle entry keeps the manual route’s selected
destination while retiring its old walking instructions. When native
Player or Transportation state returns, the readout waits for field
readiness and the placed player before planning once from that position.
An ordinary target keeps its identity. Storyline reads the current objective
again, allowing native battle progress to advance it. The return refresh
also owns scripted battlefield-to-map handoffs.

A spoken same-floor interaction, such as a Fire-Powered Ship switch,
records its verified standing tile. Native event or gimmick entry at that
tile and the subsequent same-map return trigger one refresh after the
route and entity state have been invalidated. The new route uses the
resulting collision and player position. A truncated chunk leaves future
actions unarmed. Autowalk owns its existing separate behavior.

Leaving a spoken chunk quietly retires its walking progress while keeping
the destination available for correction. The existing movement observer
checks a settled, unchanged on-foot pose after a cardinal input. One
native edge query must deny that attempted step before the readout asks
for directions again. The input attempt and pose own this check, so a
held direction stays silent across reroutes. Releasing the control or
moving to another edge admits a new attempt. The wall sound and its
cooldown are independent of route speech. The same settled-movement
sample retires the readout on arrival at a verified final route tile.

The FFV Steam log shows the battle return to Player state and same-map
Event and Gimmick returns. The native offline fixture verifies a single
refresh, no reads during loading, the actual landing, and cancellation
on title or with the setting off. Its movement replay covers a west
overshoot, a separate blocked north move, releasing and retrying, and a
stationary pose with an open edge. The ship route replay checks navigation
through the changed switch layouts. Audible timing remains for gameplay
confirmation.

[Readout verification procedure](../TESTING.md#manual-route-readout)

## November 24 final dismounts and moving NPCs

The FFIV game log shows a planned dismount one step from Magnetic
Cavern, followed by an Autowalk block. Autowalk now stops on the planned
landing cell if a selected world exit is the immediate follow-up. It
announces the pending dismount and leaves the player there. A verified
landing that is part of a longer onward route retains its usual input
and continuation.

The log also shows a walk to a Black Chocobo ending as soon as the actor
moves. A settled player tile and a moved, still-selected NPC now yield
one fresh route to the same live actor on the existing Navigation worker.
Autowalk holds native movement until the result arrives. It stops and
faces the NPC from a legal interaction square. The cave route also
rechecks its Chocobo Village contact on arrival before announcing the
mount action, so the indirect route retains the cavern selection.
Existing retry bounds and manual-input cancellation apply throughout.

## November 23 global Autowalk shortcut

Alt+Shift+Backslash invokes the existing Autowalk setting in all six games,
with either navigation layout. It uses the shared global input context,
so the shortcut works in the foreground game wherever normal mod shortcuts
are available. It saves the same per-game setting as F8 → Navigation and
announces the new value. Turning it off cancels an active walk through the
existing settings notification. The shortcut is listed as Toggle autowalk
under F8 → Controls → Keyboard bindings and can be remapped there.

October23 [NPC detour/temporary doorway behavior](NPC_BLOCKERS.md#october23-mysidia-detour-and-temporary-occupancy-follow-up)
replans after a newly obstructed native edge or stalled tile instead of stopping
immediately. Complete detours win. Open-approach patrol waits retain the selected
goal and release movement while fresh snapshots are searched; true narrow gates
retain manual handback. Retry cadence, bounds, cancellation, locales and offline
versus gameplay evidence are maintained in that linked feature record.

## October 16 controller/mode audit

The tester's exact game, native mode and input device remain unknown. Two concrete defects
were found: eligibility accepted only ordinary key controllers and FFVI's key airship;
the cached controller could be replaced by the last initialized inactive alternative,
without observing native controller switches. A failed FFVI flight hook also disabled
ordinary walking. These are fixed independently; they are plausible causes, not a claim
that the tester's exact failure has been reproduced.

`live_context.cpp` observes native `FieldMap.OnSwitchPlayerController` **after** its original
and captures the actual current controller. Later inactive Init callbacks cannot overwrite
a live enabled owner. The fallback reads only the native FieldController player/controller
array, bounded to 32 entries, matching the real player, active object and InputEnable.
No scene search or native pointer goes to a worker. Ordinary key, touch route/vector,
FFIII special-airship, all-six key/touch airship and III/V/VI key/touch ground-bird profiles
are supported. Capability failure is per profile and cannot disable ordinary walking.

Airship key controls use the native two-shoulder cardinal branch; touch airships retain
their actual translation-mode setting. Turning mounts and nontranslation touch airships
use bounded analog steering through their original axis callback and native LateUpdate.
`native_steering.h` derives countersteering from native acceleration/cap/decay; it waits
until heading/momentum settle before requesting forward motion. Native collision, speed,
animation, encounters and position/camera updates remain native. Turning requires observed
angle progress and has a 15-second ceiling; a stalled turn stops. Native TwoStep controls
are up/down choices with a no-op movement callback: they ask the player to choose an option,
rather than inventing a spatial route. Existing manual III/VI airship boarding stays manual.

A request during a temporary input handoff waits at most .75 seconds without movement,
then requests a fresh worker route from current state. Focus/menu/manual input, map identity,
settings and BattleEntering invalidate that request. Hook failure, input readiness and
choice ownership now have distinct feedback. No game-thread wait, sleep, scene scan,
script execution, transform write, direct MoveTo call or new diagnostic key is introduced.
Remapped direction requests share the existing start/stop policy.

Offline evidence: `tools/re/autowalk_modes.py` records matching game/dump hashes, all native
controller declarations, method signatures/body hashes/aliases and actual transportation
master rows for all six. Outputs are in
`build_check/autowalk_controls_2026_10_16/native/`. Original native rotation coefficient .2,
cap 2*scale and decay .1 are preserved in the steering replay. 540 heading/momentum/scale/
direction cases settle within 122 simulated frames, with no forward movement before alignment.
`active_controller_check` uses actual lifecycle/selector code; `autowalk_native_check` uses
actual movement detours with all applicable mode profiles, missing-flight-hook isolation,
handoff replanning/timeout, and immediate battle/manual cancellation. Existing replay covers
all six baked map sets. These tests do not establish actual game-frame, collision response,
audible latency or every mount's gameplay behavior; the targeted user checks are in TESTING.

The durable matching-binary/signature/body-hash/alias/transport receipt is
[autowalk_modes_native.json](autowalk_modes_native.json); disassembly remains in the local
build-check record and can be regenerated with the audited offline tool.

User request: autowalk as a core feature for FF1–FF6 on navigable maps, a persistent menu
toggle, Backslash to walk when enabled, a separate full-route speech toggle, and an option
to use beacons and spoken directions together. Ordinary autowalk is explicitly authorized;
game launch/control and runtime probes remain user-side. Sol performed the implementation,
review and offline verification without delegation, under the shared model policy.

## Implementation and ownership

- `src/core/fieldnav/autowalk.cpp`, `autowalk_route.h`: shared native input adapter and pure
  cell follower. No game-specific walker, transform writes, teleportation or script execution.
- `field::PathInfo::walk_phases` carries exact cells/layers and manual action boundaries,
  separately from `world_path` and speech. `full_description` has every current-map leg;
  ordinary repeated directions keep their existing six-leg cap. Across maps, future legs
  are calculated only after native arrival, with current story gates and NPC state.
- Arrival now carries a structured `arrival_direction` in each phase. The shared
  `field::face_player` service calls the player's inherited `FieldSpriteEntity.LookAt`
  with the cardinal native Vector2 and `changeAnimDefault=true`, then verifies the
  name-resolved `FieldEntity.directionVector`. It turns in place after movement has ended,
  including zero-movement arrivals and NPCs across counters; no confirm action is sent.
  Ordinary direction speech still retains its facing guidance. Autowalk says "Arrived"
  after confirmed native facing, retaining the manual guidance if turning fails.
- Baked maps supply phases through `baked_nav::fill_result`. The native searcher fallback
  converts its world points to cells and keeps native collision/layer handling. The old
  FF5 evidence establishes that native search points are world coordinates, not grid cells:
  `breadcrumb_chain.cpp` source header. Origin `(0,0,0)` is valid; navigation checks the
  player/transform instead of treating that position as missing.
- `baked_nav::walk_edge` checks live solid NPCs, directional gates, movement rules, passages
  and stair layers before each new tile. Closed native exit/town cells are allowed only on
  a phase's final edge, matching the planner; live gates and native collision still veto them.
  A moved selected NPC stops the original walk instead of reporting a stale arrival.
- `Mod.NavigateToEntity` owns entity request policy for Backslash/P and controller LT.
  `WaypointHandler.PathfindToCurrentWaypoint` uses the same walker for Slash/controller LT.
  An active request stops the walk. A changed selection or manual movement stops
  the active walk. Reviewing the selected entity preserves it.
- Settings in F8 → Navigation audio: `Autowalk`, `SpeakAutowalkPath`, `BeaconWithDirections`, all
  default false. The existing `AudioBeacons` setting still controls beacon playback.
  Enabling combined mode also enables Beacon Navigation; the user may explicitly switch
  beacons off afterwards. With autowalk off, combined mode restarts the beacon and speaks directions. With
  autowalk on, `SpeakAutowalkPath` controls route speech independently of combined mode.
  Settings use the existing per-game INI persistence and grouped menu/controller ownership.
- `GameStatePatches.IsFieldNavigationReady` exposes the existing native Player (3) / Transport
  (4) readiness rule to input and waypoints. Field feature keys work in both; game toggle
  gates keep the narrower Player-state rule where the native game requires it.

## Native evidence, signatures and lifetimes

`tools/re/movement_calls.py` reads the installed matching PE files and each dump, without
loading them. Complete instruction/call records are `ff1_movement_calls.txt` through
`ff6_movement_calls.txt` here. These confirm in every game:

1. Global `InputDevice.ObserveInput` calls `get_InputAxis` rather than inlining it, then
   tests against zero and dispatches the axis to enabled `IInputDeviceListener` instances.
2. `get_InputAxis`: native a Vector2 return, instance receiver and hidden MethodInfo pointer; the eight-byte value
   returns in RAX. The existing native input source executes first. Real movement input
   cancels the walker before any synthetic axis is returned, including native remaps/touch.
3. `Last.Map.FieldPlayerKeyController.OnTouchPadCallback(Vector2)` receives its eight-byte
   argument in RDX, multiplies by **16 native units**, and calls the player's native MoveTo
   virtual slot. Collision, encounters, dash speed, triggers and stairs remain native.
4. `Last.Entity.Field.FieldEntity.get_IsMoving` includes the current movement time/list.
   Autowalk returns zero while moving, and advances/turns only after completed displacement.
5. The controller's inherited `fieldPlayer` and `<InputEnable>k__BackingField` are name
   resolved and checked for the current live player. No native player/controller pointer
   is retained between calls. The follower stores copied route data; entity pointers are
   identity tokens only. An exception cancels the walk and returns physical input.

FF1 example RVAs: ObserveInput `0x3AB370`, get_InputAxis `0x3AC240`, KeyController callback
`0x963560`, IsMoving `0xE8A400`. All-six current RVAs and caller instructions are retained
in the per-game exports. The code resolves names, never these fixed addresses.

Read-only headless Ghidra reused `FF1_Analysis` with `-process -noanalysis -readOnly` and
`DecompileMany.java`. Local export `ff1_autowalk_decompiled.c` confirms ObserveInput,
get_InputAxis and IsMoving; the archive has no function defined at the movement callback,
so its complete matching-binary disassembly above supplies that evidence. Ghidra discarded
its in-memory language-version changes. No archive import/overwrite or analysis timeout.

Cancellation occurs on focus loss, physical input, mod input ownership, battle/menu/dialogue,
native input disable, unavailable field state, stale player, changed route/map, blocked next
cell or two seconds without movement. Battle cancellation never resumes automatically.
`events::Kind::MapChanging` fires before old-map invalidation. Only a planned cross-floor
destination may wait for the matching next map. On the final approach to an exit, native
input disable or fading arms that wait before map construction can invalidate the old player.
MapChanged starts an event-bound readiness wait, replacing the old one-shot 0.8-second
timer. It resumes only when native Player/Transport state, input ownership, the current
controller and the fade are ready. Each wait is bounded to 30 seconds; an unexpected map,
battle, menu, dialogue, focus loss or manual input cancels it. `autowalk_transition.h` owns
the tested expected-map/readiness lifecycle. The original MapGoal/name/kind survive every
leg, including routes that leave a floor and return to it. A pending destination is retained
through the final leg so asynchronous scanning and the beacon can keep the same target.
Autowalk owns that continuation, so the existing spoken-route callback cannot read a leg
when `SpeakAutowalkPath` is off. There is no new speech deduplication or keyboard mod mode.

## Scope, verification and remaining gameplay checks

The walker applies to ordinary tile movement on field maps and world maps,
including native tile-controlled vehicles and automatic canoe/snowcraft
traversal. Auto-interact uses the verified Confirm boundaries described above.
Manual phase boundaries announce the required action and stop. Custom
flight and choice controllers require their supported input route.
Unreachable/story-gated destinations retain the existing route explanation.

Offline production-follower tests cover turns, duplicate native cell points, zero-movement
arrival/facing, stairs, unexpected displacement, revisited cells, world seams, manual warps
and boarding. `tools/autowalk_check.cpp` also replays sampled routes from every baked submap
with a walking cell: **2,292 routes across all six games, zero failures**. Another 258 maps
have no baked walkable cell (including presentation/non-navigation maps); these are not
claimed gameplay-tested. Native-name/ABI checks pass for all six games. The canonical build
runs the follower check and the existing route, map-state, scheduler and hook-coexistence checks.

Runtime movement timing, map transitions, controller handback and actual collision/encounter
behavior remain user-unconfirmed. Follow the concise checklist in `../TESTING.md`.
Build/smoke/deployment results and the final DLL hash are recorded there and in project memory.

## Arrival/transition follow-up evidence

The user explicitly requested physical arrival facing and continuation through floor
transitions. `tools/re/autowalk_arrival_calls.py` retains all-six native calls, actual PE
SHA-256 values and manifests in `ffN_arrival_calls.txt` / `ffN_arrival_manifest.tsv`.
`FieldSpriteEntity.LookAt(Vector2,bool)` takes this/axis/flag/MethodInfo in RCX/RDX/R8/R9.
In FF1/FF2 it inlines the base direction update; FF3 calls `FieldEntity.LookAt` instead.
The checker handles both compiler paths and verifies both native direction-vector writes
in every game. FieldSpriteEntity is FieldPlayer's inherited LookAt override; its animation
calls display the idle-facing sprite and do not move, teleport or activate the target.

Read-only headless Ghidra reused FF1_Analysis with `DecompileManifest.java`, defining missing
metadata functions only in memory and discarding all changes. Local export
`ff1_arrival_complete.c` confirms sprite/base LookAt, GotoMap CanEnter, trigger overlap and
FootEvent PreExcute/Excute/RequestTriggerAction. FF1 facing RVAs are base `0xE881F0`, sprite
`0xE94CC0`; FootEvent trigger request is `0x645520`. GotoMap's stay callback is a no-op;
native foot/overlap processing owns map activation. The walker supplies the last ordinary
direction towards the native transition cell, and the game owns the transition itself.
Examined warps are routed to an interaction cell and faced before the manual instruction;
their activation remains manual. No game was launched and no runtime probe was requested.

Offline checks now include all four arrival headings, zero-movement facing, counters,
slow fades/input disable, expected/unexpected maps, cancellation and a route that returns
to its starting floor. A real baked GotoMap → matching PointIn → interactible route is
also replayed in every game, in addition to the existing 2,292 sampled map routes.
All passed. Native facing and actual multi-floor gameplay still await user confirmation.

## Vehicle action follow-up, October 13

The user now explicitly authorizes automatic boarding/disembarking/landing through
native input, including controller navigation requests. This supersedes the earlier
manual vehicle boundary above; unrelated interaction confirms remain manual.

Phase metadata carries VehicleAction and transportation identity/facing, separately
from translated speech. Ship/water-craft legs include the adjacent boarding cell and
extra shore tile. The follower emits ordinary input for WalkOn/WalkOff boundaries;
walk_edge retains native collision and checks the baked ride/foot/landing rules.
No world/transform/mechanics or grid writes occur.

Explicit boarding and landing use the ready field's current world action binding.
Input manager and listener routes receive the same single-frame edge. Obsolete
or unsafe requests release it. The confirmed native transportation id and input-ready
controller own continuation, with a bounded 10-second failed-action wait. On-foot and
owned automatic-content modes are valid walking continuations.

### December 2 world action order

The native FieldMap player update checks its world action before the movement
observer in all six installed games. In FFV those calls are at 0x3808B0 and
0x3808CB. A successful world command skips that movement observation.
Previously an action queued during the movement observation was available
after the world action's poll and expired before that poll ran again.
The FFV Ground Bird controller selects the native AirShip input format.
The default field format uses Action, and the AirShip format uses Cancel.
This separately explains why a simulated Confirm could miss a Black
Chocobo landing. The original gameplay log cannot attribute the successful
button inputs that followed the reported autowalk stops.

Autowalk releases steering on the settled stance and offers one edge
for the next complete input frame. It checks the same map, tile, source
vehicle, ready controller and the live `FieldMap.keyWorldAction` when
the edge is requested. Boarding resumes only after the planned native
model appears. Landing resumes after the native walking mode is ready.
Manual input, mod menus, party changes, battle and map transitions retire
an obsolete edge. A declined handoff releases control and reports that
the vehicle action did not complete. Observation does not run in the
native loading window.

FFV destination routes and direct Black Chocobo selection issue this same
world action. The planner's FFIII and FFVI parked deck boundaries still
stop for the player's input. Native shore movement owns walk-on and walk-off
ships. The FFIII Enterprise conversions, FFIV hovercraft and airship,
FFV sailing airship takeoff and ordinary mounts, and FFVI flight landing
use the native binding when their established route emits a world action.
FFV's native vehicle choices and the FFIV cargo actions still stop at their
existing manual boundaries.

FF6 FieldPlayerKeyAirshipController.LateUpdateObserveInput 0x5F3FD0 uses its cardinal
branch when isDownPageUp or both isDownShiftDown/isDownShiftUp are set. OnKey(2/3)
and OnKeyUp(2/3), RVAs 0x5F4610/0x5F45B0, are the native shoulder input callbacks.
Autowalk supplies both only during the original update, restoring pre-existing holds.
OnTouchPadCallback 0x5F4670 receives the common InputDevice axis and stores it.
MoveToAxis 0x5F4330 rotates that axis by the native bird-camera angle, normalizes it
and submits one 16-unit movement to the native entity; autowalk supplies the inverse
rotation and waits for native IsMoving completion. It never calls MoveToAxis directly.
SwitchInputEnable also registers the current flight controller in the shared player cache.

Local bounded exports: ignored build_check/re/ff6_equipment_party_airship.txt and
ffN_vehicle_input.txt, in addition to existing ffN_movement_calls.txt. Native behavior,
not merely class presence, established these inputs/geometry. Native input pulses are
inactive outside their exact frame/release frame; listener names are not read for this
purpose while autowalk has no pulse. All engine pointers remain on the native owner.

Existing Backslash/P and controller LT entity requests share Mod.NavigateToEntity;
Slash and waypoint LT share WaypointHandler.PathfindToCurrentWaypoint. Autowalk mode
selects the walker in those common actions; controller input does not have a separate
route policy. Gameplay timing and untested vehicle/story cases remain user-side.

Final canonical build, all-six 2,292 baked route replays, route-worker and actual-native-
input fixtures pass. Exact planned action cells prevent stale-route confirms; unexpected
vehicle identities cannot resume a ride. Installed/hash-verified in all six games with
the menu/results follow-up recorded in MENU_DETAILS.md. New automated boarding/landing,
FF6 flight and controller handback remain gameplay-unconfirmed. Existing user confirmation
of FF2 ship routing and cross-vehicle path directions is not autowalk confirmation.


## FF3/FF6 airship follow-up, October 14

The user withdraws automatic airship boarding for FF3 and FF6. Plane and special
plane boarding phases keep their manual instruction but carry VehicleAction::None,
so the walker stops at that boundary without Confirm. Ordinary ships retain their
existing action policy, and already-steering routes remain available. Future deck
automation would have to walk to the wheel, interact, select Take the wheel, wait
for the native steering transition/readiness, then replan/continue. This sequence
is documentation only; no wheel interaction automation was added.

The FF6 native late update consumes its stored input axis before calling the
common InputDevice getter at its tail. Providing only the latter left the previous
route direction in place at a corner or stop. Before original flight processing,
the owner now publishes the current route axis through native OnTouchPadCallback,
using the existing inverse bird-camera rotation and both native shoulder callbacks.
The same callback releases the stored synthetic axis after cancel/arrival; native
manual input has priority. No direct MoveToAxis, heading/transform, grid or vehicle
state writes are introduced. Input remains isolated on the native owner thread.

The actual-source native-input fixture now models the recovered consume-then-observe
order, and checks corners, stored-axis release, arrival, cancel, manual priority,
inverse rotation and pre-existing shoulder holds. It passes. The safe controller
check accepts the FF6 flight controller as well as ordinary walking input. A bounded
off-route diagnostic records map/cell/layer/native vehicle identity if a user-side
retest still stops. Real Falcon flight/handback timing remains gameplay-unconfirmed.


## October25 Ur counter follow-up

[Counter geometry and ownership](INN_COUNTER_MP_20261025.md) records the zero-ID
clerk omission, active-relay snapshots and real-map all-six regression coverage.
Quick floods copy flags once per new job; projection stays on Navigation, and
per-entity native-side queries consume immutable relay geometry without waiting.
Runtime callback/first-audible measurements remain unmeasured.
