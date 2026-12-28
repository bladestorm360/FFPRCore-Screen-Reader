# Storyline route audit across the six Pixel Remasters

## December 28 FFVI Vector after the Blackjack crash

After two encounters on the way to the Imperial Palace, the log shows
the remaining overworld route going from 85 steps at 410094.906 to
46 at 410121.875. The player stopped Autowalk at 410124.437. The exit
list then showed “Event required” on a 33-step route from (93, 189)
to Vector's entrance at (120, 187).

The two world entrances use native script 1187. It checks receipt 226
and loads either Vector map 143 or aftermath map 149. It requires no
separate event. Pathfinder now treats the selected entrance's trigger
as the exit itself. The native foot-only rule still applies. The return
route goes through aftermath Vector and takes the north stairs to the
Imperial Palace.

### Continuing after the arrival in Vector

The newer owner log requested the banquet at 3739.250. After a battle it
entered aftermath Vector at 3773.953. The planner published an 87-step
leg toward palace map 165. The log has no movement callbacks for the next
3.75 seconds, then the game returned to the overworld. The same save
entered Vector again and a palace chest request reached the palace.
No optional conversation was selected by the Storyline request.

The production route replay enters through both overworld tiles. From
the actual arrival at Ground (32,61), the first walking step is north
and the full leg avoids all five south exits. The field handoff had a
separate defect. A request made while the native player was still
settling could publish after input became unavailable. A discarded
result could also leave Autowalk waiting without a continuation owner.
The arrival now stays in charge through both conditions. It checks the
settled player and controller before planning and before applying the
result. The existing goal carries forward to the palace.

The input replay reproduces both failure conditions without starting the
game. The original log does not record why its published result failed
to move, so natural gameplay confirmation of the reported episode is
still open.

### Recorded stop after accepting the northbound leg

In the next owner session, requests 1 and 2 both correctly landed on
aftermath Vector. Each accepted the 87-step leg from (32,61) to the north
exit at (28,0), then stopped in the same frame. Neither trace recorded
an offered movement axis or native movement callback for that leg. A
separate later walk from inside Vector reached the palace. There, request
5 entered map 165 and the log showed Storyline explicitly relinquishing
ownership to Puzzle Guide.

The added stop receipt identifies the cancellation call site and frame.
Those two requests rule out a wrong exit plan. The Palace handoff was
independently removed with the entire Palace guide. Its ordinary Storyline
contacts and native dialogue remain accessible.

### Confirmed Storyline cancellation on Vector autosave

In the next owner session, the player loaded File 2. Request 1 crossed
from the overworld to map 149 and accepted the 87-step route north in
frame 1408. The same frame recorded a stop at `entity_nav.cpp:311`, the
save-slot change branch in `review_storyline_on_field_return`. No native
load occurred between those Storyline legs.

In the installed FFVI executable, `FieldMap.MapShowTitle` passes the
autosave slot to `SaveSlotManager.Save` at the call site `0x353178`. Its
standalone `FieldMap.AutoSave` does the same at `0x34f15a`. The
successful save path writes `CurrentSlotId` at RVA `0x7c2379`. Native
loading also writes that field. A change to it is insufficient to
establish a new game session.

The production navigation speech fixture reproduces the stop when an
active banquet walk enters Vector and the published slot goes from the
loaded slot to the autosave slot. Storyline now holds the route's existing
branch preferences across native saves in the same game session. The
ready-field review retires a route from a different native main-game
lifetime and restores the loaded slot's preferences. The existing title
boundary also clears old route ownership. The test exercises both cases
through the normal Storyline request and field return handlers.

## December 17 spoiler-free destination labels

The owner's FFVI log shows the two available character scenes announced by
name with Storyline spoilers off. The scene provider had marked its titles
as public, using the same exemption as the native scenario chooser.

The shared labeler now uses **Main storyline** for the generic campaign
destination across all six games, including a campaign with one available
destination. Additional private choices use **Side story 1**, **Side story 2**
and so on. Numbering follows the current choices while the saved selection
uses the branch ID. Scene titles appear with Storyline spoilers
enabled. FFVI's scenario selection room continues to name the choices the
game already presents, and an optional hint uses its **Clue** label.

The browse and Storyline fixtures passed, including the two reported scenes,
spoiler toggles, and list renumbering on completion. All twelve language
entries, startup and exact-payload checks passed. FFV was installed and
verified. FFVI was running at that checkpoint. Evidence is in
`build_check/ffpr-story-labels-item-bonuses-20261217`.

## Queue resumed after V1.2

The owner asked to complete the existing queue, then finish the full FFVI
navigation audit. The [ordinary Pathfinder audit](#december-14-ffvi-ordinary-pathfinder-audit)
is complete offline.
The release tag `v1.2` is the resume baseline. Its aggregate Storyline
replay passed in all six titles. FFI through FFV have also been completed
in gameplay. The remaining FFI–IV audit is limited to Storyline.

| Work | Resume point or completion evidence |
| --- | --- |
| Directional puzzle Autowalk | The shipped guide catalog passed the all-six offline verification. The native menu handoff fixes are installed in FFV and FFVI. [Movement and menu evidence](#december-12-directional-guides-and-native-menu-handoffs). |
| Six-game Storyline | The campaign route passes offline in all six titles within their assigned scope. The [FFVI finale](#december-12-ffvi-darills-tomb-through-kefkas-tower) closes the main campaign replay. Keep shared route-loop recovery and ordinary exit and event wording in the queued corrections below. |
| Branching Storyline | Follow the [recorded FFV and FFVI plan](#queued-december-10-branching-storyline). Verify that a selected branch retains its identity through each required interaction and travel step. |
| Reported navigation and menu issues | Review the [route handoffs](#queued-submarine-autowalk-handoffs), [vehicle landings](#queued-destination-aware-surfacing-and-landing), [FFV object reports](OBJECT_IDENTITIES.md#queued-december-8-ffv-quelb-well-label), [Catch results](BATTLE_FEEDBACK_20261023.md#queued-december-8-ffv-catch-outcomes) and [shield chooser](MENU_DETAILS.md#queued-december-11-ffv-shield-chooser-speech-during-opening). Credit already verified fixes where the code and route match the report. |
| Visual descriptions | After the six-game Storyline pass, continue the [queued scene work](VISUAL_DESCRIPTIONS_20261119.md) and [all-six speaker review](VISUAL_DESCRIPTIONS_20261119.md#queued-speaker-sprite-coverage). Use the actual start of each animation. |
| Full FFVI navigation audit | Offline complete. Both worlds and all 632 baked floor assets are covered. All 591 initially flagged entries have a production approach or native disposition. The verified fixes are installed in FFVI. Gameplay confirmation remains open. |

Each checkpoint records the reproduced case, production-entry verification
and local installation where applicable. The first pass uses existing
guide and pathfinder checks to identify coverage gaps before expanding the
fixtures. Coverage and effort for the full FFVI audit follow the route
inventory for that audit.

### December 14 FFVI ordinary Pathfinder audit

Acceptance is the actual interaction or trigger for each supported exit,
NPC, treasure, save point, object or event. Use both worlds, native entry
points, known movement modes and progression states. Confirm cross-map
arrival and continuation, and retain the player's selected destination.
Only physical travel belongs under Map Exits. Actual scenes and vehicle
operations keep their own categories. NPC labels agree with Interact speech.

The first production-router geometry pass used 632 floor assets and both
overworlds. From the baked entry points, 5,019 of 5,516 candidate rows had
a geometric route to the correct trigger or interaction approach. The 497
other rows need disposition against active-state, spawn, directional entry,
vehicle and scripted-movement evidence. The geometry pass ignores story
hazards while seeking a witness. Counts include dormant scene actors and
separate tiles of multi-tile doors. Playable route coverage is still open.
Reproduce the inventory with
`build.bat --check ff6_navigation_audit_check`; the report identifies each
unproved map, object, layer and tile.

The first progression replay adds 386 distinct owned states exported from the
campaign route fixture. It found 1,788 routes, including exact playable-state
witnesses for 118 of the 497 initial gaps. During this pass, 509 active rows
had no approach from the sampled starts and 306 rows stayed inactive in their
sampled states. There were no disagreements between the approach search and
the route search. The state report covers both ordinary destinations and
actors that appear or move during story progression. These counts describe
the sampled states and do not establish absence of an approach in all states.

The expanded inventory also includes 1,405 authored routing arcs that
often share a native trigger. It finds 1,311 geometric approaches to those
arcs. The 387-state replay, including the Baren Falls revisit, found
2,149 route witnesses with zero approach mismatches. Baren Falls initially
enables seven return triggers. Its nine lower reset counterparts are hidden
by the initializer. The production route reaches an active return trigger
from the mountain-trail entrance. The earlier battle still has its own
continuation and the later jump uses World of Balance PointIn 37.

Reports now retain each transfer's destination, arrival point and movement
flags. The 389-state replay adds both verified Lethe rest arrivals and applies
the mounted approach rule to the Falcon pads. It found 2,198 route witnesses,
including 160 of the 591 rows without a static geometric approach. Both
Lethe save points and all 30 Falcon pads have an approach in the tested states.

Five independently rerun cohorts cover the Observation Post's party gates,
Ebot's Rock room variants, the Phantom Train's 16 witnessed stages,
Kefka's Tower's three parties, and the Sealed Gate's 37 source-backed
journeys. These tests establish the documented movement stages. Additional
approaches for individual staged actors remain in the route inventory.
The Imperial Camp mask check also verifies the moved dog. Owzer's 33-case
replay includes the four hanging-chest contacts and their native passages.
The four off-map chest-check actors belong to those same encounters.

The production-planner replay uses the same map data and frozen state and
geometry reports. Its `--navigation-approaches <geometry> <states>` mode
verified 147 exact approaches from the geometric gap list. The lower-level
state search verified another 13 approaches. Of 997 attempted plans, 476
hit the 125 ms offline limit. Those individual attempts remain unproved.
The replay retained the exact approach or transfer receipt before counting
a result. It recorded zero worker-native calls. An earlier pass spent
several minutes on one search. The bounded rerun completed in 76 seconds,
with unchanged report inputs and a drained process tree.

The dedicated Figaro replay now checks all four desert arrival points before
and after relocation, bringing the campaign check to 381 assertions across
508 production legs. Each branch owns 202 authored border arcs. For each
branch, 190 have static approaches. Each remaining arc is next to a reachable
tile of the same scripted border. Both authored Zozo floor390 entrances reach
the same 93 Ground tiles in the static pass. The original audit treated seven
Bottom home positions as stationary. The exact route assets move these
residents between layers. The current future-floor replay reaches actual
interaction poses for all seven through floor389. The region replay also
confirms all three moving South Figaro actors at their native waypoints.

The first static pass incorrectly treated the flood boundary as the final
approach for some scene and save-point actors. The corrected pass checks the
last legal edge under the same terminal rules as the route search. This
resolves 156 of the 591 initial geometry gaps and leaves 435 static gaps
with zero approach/search mismatches. Replaying those 156 from the frozen
campaign and specialized states yields 47 exact production approaches,
with 25 individual attempts timing out. Dedicated train, tower, cave and
recovery poses also supply nine exact approaches. Across the available state
runs, the full planner has witnessed 156 distinct contacts on the original
gap list.

Independent map-exit, all-six mounted first-hop, transport and Autowalk
checks pass, including 178 South Figaro exits, 50 mounted first hops and
595 sampled FFVI follower routes. The Dreamscape fixture now checks the
current navigation-only guide policy and still verifies the ordinary
post-waking pickup path. It passes 35 assertions. The Cyan and Solitary
Island checks likewise preserve the ordinary quest and raft routes while
respecting the current guide scope. Both bridge chests in the Cave to the
Sealed Gate have exact interaction approaches. The western chest branches
from the main route at the second waiting tile, then reaches its interaction
through three timer phases. The focused cave check passes 39 journeys and
six continuations.

The four affected Magitek Factory chests share the same native treasure
flags in maps396 and643. Each exact chest contact is reachable from its
source-qualified passage landing during the first visit. The later Vector
entrance reaches none of those four from its only authored arrival.
The scoped factory replay passes 93 assertions. The entrance routes to the
right and middle ducts reach actors59 and61 from native PointIn1. Their
scripts update the duct animation, local and companion trigger without
moving the player. From those tiles the planner reaches the existing
one-step approaches to stair31 and ladder46. The focused fixture verifies
their exact landings and chest contacts, including the subsequent transfer42
for the two lower east chests. The initial uninterrupted directions can
report the duct event. The audit verifies the staged route and preserves
the native event boundary. See `factory-entry-ducts.csv` and the focused
Magitek transfer report.

The [Imperial Camp tent repair](SABIN_SCENARIO_REVIEW_20261103.md#december-14-tent-passage)
reaches the inside chest from the native entry and returns through the
southbound opening. Its two real arrival positions also supply geometry
witnesses for 65 more Camp rows. The exterior chest approaches are verified
after the native visual-mask changes. The early eastern chest route uses
the same position before its scripted chest interaction and after it becomes
an ordinary treasure box. The opening's native590 enables the optional
armored resident at its initialized pose. For the warning at the western
boundary, the playable approach reaches either of two neighboring tiles
with the same native pushback script. The farther tile has that same script
and sits behind the already reachable warning. See `camp-mask-contacts.csv`
and `last-contacts.csv`.

The [Tower encounter repair](NPC_GEOMETRY_CONTEXT_20261029.md#december-14-tower-encounter)
verifies recognition of a moved resident from the neighboring floor,
the actual door landing and the interaction after entering. The old
route rejected the initialized position before reaching the door. The
that build passed all 381 campaign assertions across 508 production
legs and passed the six-game dialogue pagination replay.

The final disposition ledger covers all 591 flagged entries out of 6,921
candidate contacts and routing arcs. Each has a verified approach or a
source-backed disposition, including temporarily hidden scene actors,
adjacent copies of the same native trigger, and deliberate pushbacks. The
ledger retains exact map, actor, layer and receipt references under
`build_check/ff6-pathfinder-20261214/gap-dispositions.csv`.

The multiparty replay exports each active party's ready position and
native state. A production planner pass from those positions confirms
11 of the 16 remaining Phoenix Cave and Kefka's Tower contacts in that
sample, including exact same-map transfer arrivals. The fixture checks
the transfer's actor, active layer, step and native PointIn. The separate
Phantom Train replay finds three reachable contact copies in the pursuit
group. Thirteen other copies are stationary and blocked in all four
verified chase phases. Two Figaro scene copies are hidden by the native
initializer in the corresponding playable phases. These are scoped
dispositions for those actuation states, with native placements recorded
in `ready-actor-flood.csv`.

The last continuations cover Figaro's three bedroom residents, South
Figaro's two helper exits, the hatch opening and drop on the Phantom Train,
the Phoenix Cave retreat prompt, and the remaining Tower conveyor and fall
landings. The Tower approach reaches the last conveyor from the prior
conveyor's native landing and verifies its resulting arrival. The train
replay independently reaches the hatch-opening step, then reaches the drop
from the exact tile where the opening finishes. Two unselected resident
groups have no activation command in the matching script inventory, and
their room initializers activate other groups. Both entries are inactive in
the corresponding playable states tested.

Three source-hashed initializers now project the native party gates. The
two Figaro rooms require active Edgar for the alternate rest scene while
its progression flags allow it. The Thamasa scene requires active Strago
and Relm until its native completion receipt. The mod copies these roles
through the existing bounded party observation. The same fixture reproduced
six selection failures with the old initializer data and passed 403 checks
and 516 production legs with the corrected data. The focused acceptance
also covers missing or unknown membership and the finished-scene branches.

The final local build includes the [dialogue pagination fix](MENU_DETAILS.md#december-14-native-dialogue-confirmation-breaks).
The campaign, map-state, native map-state and 169 dialogue pagination
checks passed. The isolated host verified 47 exports. Defender scanned 22
exact payload files with stable hashes and reported no detections. The
optional Defender exclusions query was unavailable. The scanned payload is
unsigned. FFV and FFVI both verify DLL SHA-256
`54d41961a3356a412d4ef8054f5f1717787d6e98f1a3f4386a46ddbc376eec0c`
and retain all 27 protected file states per title. Receipts are under
`build_check/ffpr-party-scenes-20261214`. Gameplay audio and in-game route
timing remain unconfirmed.

The records in `build_check/ff6-pathfinder-20261214` keep the geometry and
state outcomes separately. Rebuild `ff6_navigation_audit_check` and
`ff6_storyline_route_check` under the normal resource limits, then use
`ff6_navigation_audit_check --record-routes`,
`ff6_storyline_route_check --navigation-states`, and
`ff6_navigation_audit_check --states <campaign-report>`. Use the same game
data for all three commands. State witnesses include the active layer, entry
tile, vehicle and native progression banks. Native choices retain their own
separately verified continuation states.

The first repair slice covers the reported South Figaro shop loop and guide,
the verified Imperial Palace exit to Vector in both story states, and the
repeated light-path readout. The next slice covers the unresolved approaches
by map and state. The final slice verifies shared vehicle handoffs, ordinary
exit readouts and end-to-end routing before audit closure.

#### South Figaro return and encounter speech

The next delivery corrects the logged route after the cider battle.
The Storyline plan reaches the boy, then takes the inside passage after
the local interaction receipt. It no longer offers a Heavy Armor sentry
as the interaction to clear an incidental obstacle. The production replay
passes 47 South Figaro checks and 47 continuations. The full main campaign
replay still passes 307 checks and 473 production legs.
[Route and staircase evidence](SOUTH_FIGARO_INFILTRATION_20261104.md#december-14-route-loop-and-spoken-steps).

The same delivery describes Locke's costume actions and removes NPC
developer numbers in both pathfinder and Interact speech. Exact native
actor keys preserve the service roles and work in Japanese. The FFV
fleet replay checks eight physical deck exits and both manual hatch
states, including the native arrival for each direction.
[Costume action sources](VISUAL_DESCRIPTIONS_20261119.md#lockes-south-figaro-costume-encounters).

The local candidate embeds 79 verified resources and passed nine
focused checks, 47 proxy export smoke checks, and the exact 22-file
Defender scan with no detections. It is installed and hash-verified in
FFVI and FFV, with 27 protected file states verified per game. The
DLL SHA-256 is
`a870e2ee0c7ddb43b6c20972ea2ed89b9356a71101a97c0eb9b64aa8143d7c69`.
No signing certificate was available. Defender exclusion inventory
required unavailable access. Gameplay and audible timing remain
unconfirmed. Receipts are under
`build_check/ffpr-south-figaro-followup-20261214`.

#### South Figaro clue, cave presentation, and native route evidence

The guide reaches the pre-cider old man before the merchant who has the
cider, then routes back after the battle. The first conversation has no
native story flag. Either visible clue page records it until the game
initializes again. The password outcomes, Celes's introduction and rescue,
and the last cave approach use 29 additional field cues. The machine's
description follows its first visible battle frame. See the [scene record](VISUAL_DESCRIPTIONS_20261119.md#south-figaro-password-and-celes-scenes).

The focused build verified the 48 South Figaro assertions and 47 native
continuations, the 338 campaign checks and 503 native route legs, and the
factory's original and return-floor transfers. It installed in FFV and FFVI
with DLL SHA-256 `c8d6495f32e91cf6c012efb1556cf528aaecae25d08eab9289495a503f2bea31`.
The proxy smoke test resolved 47 exports. Defender detected no threats in
the 22-file payload. The installer verified 27 protected file states per
game. The exclusion query required unavailable access and the DLL was
unsigned. Receipts are under `build_check/ffpr-south-figaro-scenes-20261214`.

#### Falcon entrances and Lethe save points

The world inventory names the two Falcon landing sites as Map Exits in the
live and remote lists. The production replay checks the exact landing action
from the Falcon for all 30 pad positions and checks both destination groups
from town. Tests also take the actual player pose at each Lethe River rest
stop and reach its save point through the ordinary pathfinder.

The campaign replay passed 373 checks over 504 route legs. The native
discovery fixture, expanded geometry inventory, 16 Lethe assertions and
169 dialogue assertions passed. The exact installed DLL SHA-256 is
`a90aec2ebd028d94ff14c327106338af421b183538fd7ca74b2d3d1d9677a92d`.
The verified build is installed in FFVI and FFV. The isolated smoke host
resolved all 47 exports, and Defender reported zero detections for the 22
payload files. The install verified 27 protected file states in each game.
The DLL is unsigned and the optional exclusion query could not run with the
available access. Receipts are under `build_check/ffpr-falcon-map-exits-20261214`.

## First in the work queue — Autowalk for every directional puzzle guide

December 7 owner priority. Across all six Pixel Remasters, every puzzle
guide that gives directions must start Autowalk when the player presses
**Shift+G** with Autowalk enabled. This applies to every directional step
in each guide, including routes to prerequisites, interactions, and exits,
and the next leg after a puzzle state change or map transition.

Inventory every directional guide and exercise each of its routes through
the normal **Shift+G** binding with Autowalk enabled. Verify actual movement
to each required tile or interaction stance and continuation from the
resulting state. A spoken route alone fails acceptance. The fix is complete
when the full inventory passes.

December 10 checkpoint. The shared authored guide covers twelve active
recipes in FFI, FFII, FFIV and FFVI. FFIII adds six form families and the
fourteen-leg chocobo circuit. FFV's guide owner covers the authored story
rules and its library, book, stone, catapult, Jachol and Pyramid models.
FFVI's story guide owns its field legs and special timed crossings.

The shared guide and the FFIII owners now hand proven route phases to
Autowalk through the usual guide command. A native arrival or operation
receipt refreshes the next step, including when automatic route readout
is off. The shared controller passes all 47 directional starts and 45
control receipts. The FFIII controller passes all fourteen circuit
waypoints, and the production loop replay passes 484 steps. The changes
also cover Troia switch re-entry and FFV/FFVI guide-owned walking.
The combined offline checks and exact-payload verification passed.
[Autowalk behavior and evidence](AUTOWALK.md#december-10-directional-puzzle-guides).

The FFVI choice hints retain an active guide's walking intent. The new
Lethe regression follows the guide command to the first raft, repeats
the native choice hint, then checks that the route to the next raft
starts after field readiness. The 23-check combined build passes,
including production replays for Lethe River and Imperial Palace and
the Serpent Trench controller. The next verified payload includes the
Castle Exdeath follow-up and is installed in FFVI. FFV awaits
process exit. The offline Storyline audit resumed at Palamecia.
[Castle Exdeath report and fix](FF5_EXDEATH_20261105.md#december-10-east-cue-and-stair-approach).
The later bridge report passes both the real restoration route and the
Storyline guide's Autowalk handoff offline on the same verified payload.
[Bridge replay](FF5_EXDEATH_20261105.md#december-10-storyline-autowalk-at-the-bridge).

#### December 15 Narshe chest routes

The owner reported blocked chest routes after forming a party at Jun's
House and regaining movement there. The log places the starting floor
at map 17. Its local chest opened at 102665.703. The Chief's House chest
on map 14 and six chests in the house on map 16 received “Story gated”
at 102666.765–102671.875. Routes to the Field Science chests waited
for Gau even after the player interacted with him. The owner then
walked out through the ordinary exit and reached Narshe 1F at
102701.250. The exterior offered both house entrances as local exits.

The offline replay reproduced all seven false gate labels and both
approaches that waited for Gau. From indoors, the route worker cannot
read the street's local wall state. The two possible branches at
`sc_map_20010` instructions 69–73 differ in the wall actors. With the
reported story receipts, neither branch loads the later Locke locks at
instructions 95 and 104–105. The old obstacle check treated every
conditional group as a possible obstacle whenever any branch differed.

The projection now retains the set of groups reached by at least one
completed branch for obstacle checks. Destination discovery still
requires an established common group. Unsupported or incomplete
initializers retain conservative obstacle handling. The change runs in
the existing route planner using copied state. It adds no native reads.

The complete focused replay passed all 176 cases. All nine chests routed
through Jun's front door from both reported positions. The follow-up
requests reached the real entrances and the interaction stance beside each
chest. All six later Locke doors passed their closed, unlockable and opened
cases. The replay uses the existing map bake and transition data. The
treasure house entrance is map 3 Event 197, which uses `sc_e_0431_0`
to enter map 16 at PointIn 1, with its further scene selected by native
story flags. On a first visit to the Adventuring School, the Old Man
stands in its approach until his introduction. `sc_map_20010` instructions
57–58 load actor 144 while receipt 79 is clear. `sc_e_0019` instructions
33–38 move him aside and hide him, and instruction 6 commits receipt 79.
The route can stop for that real conversation and continue through the
school entrance afterward. The replay artifacts are in
`build_check/ffpr-narshe-chest-routes-20261215`.

The shared route check still expected the pre-conveyor FFVI travel
inventory. Comparing the baked objects identified one added west-facing
manual crossing in `19ec227` and no further changes to that inventory.
The fixture now checks the exact existing conveyor on map 396, actor 42,
including its native arrival, and expects 115 manual crossings with 90
approach restrictions.

The map-state, exit, browse, shared route and NPC checks passed. The
production build verified 79 embedded resources. The smoke host resolved
all 47 exports and Defender reported no threats on the 22 exact payload
files. The files were unsigned and exclusion status was unverified.
The first installer preflight serialized two absent waypoint files as
empty objects in Windows PowerShell. Running the preserved-file check in
the workspace's PowerShell recorded their absence correctly. The guarded
installation verified 22 payload files and all 27 protected states.
Installed FFVI DLL SHA-256
`4e2095ad9c625dd5cb4593bfd012dea7b49203ad8655d3b841234e8025864b9d`.
Gameplay confirmation of the new routes is open.

### December 15 Narshe streets and the mine entrance

The owner's log shows the route from the chief's house stopping repeatedly
on the way to the treasure room. A later trip through the mines and Jun's
House reached the treasure room and all six ordinary chests. The street
replay reproduced the original 101-step plan. At its 55th step it tried
to enter the east stair from the west. The native ground tile at (48,26)
has no west entrance. Its upper-layer collision tile, incorrectly used
before the layer switched, allowed the planned west edge.

The reviewed edge now uses the street approach to the stair and continues
to native Event 197 at the treasure room. The route replay requires a
legal stair approach on map 3 through to the map 16 entrance and keeps the
existing school introduction and Locke door checks.

When the selected destination is in the side mines and the native rock
and its closed collider are both present, directions and Autowalk lead
to rock 132 at (15,56). The next action is to twist the stone. The original
cave destination stays selected. The ordinary route resumes using the
native entrance once the collision is removed. Storyline uses the same
rock as the objective during Banon's scenario.

Offline checks passed 183 Narshe cases, including the 107-step street leg,
the closed and opened rock states, and the scripted chest's native
interaction. The Storyline replay passed 404 checks and 517 production
legs, with zero native calls on the worker. The six-game route worker,
browse and map title checks also passed. The reports are in
`build_check/ffpr-narshe-access-20261215`.

The verified FFVI installation uses DLL SHA-256
`759783aa467663dd9a7eed1a79bbf7c6957df108ceb62db0be4dc5a56fd66c31`.
The smoke host resolved 47 exports. Defender reported no threats on the
22 exact staged files, and the install verified all 22 plus 27 protected
file states. The payload was unsigned and exclusion verification was
unavailable. Gameplay confirmation of the revised street approach is open.

### December 11 FFVI guide first opened during a choice

The resume baseline passes 23 guide, route and native input checks. The
Lethe route replay reaches the first raft on map 345 and gives a two-step
walk to the second raft from the native landing at Ground (14,13) on
map 346. The previous controller test first enabled the guide before
walking to the initial raft. Starting it directly at that raft's native
choice lost the walking intent and skipped the next route request. The
added controller regression reproduces the failure with Autowalk enabled.

Lethe, Serpent Trench and Imperial Palace now keep walking intent when
the player requests the guide during a native choice and Autowalk is on.
They still speak the choice and leave the game's input in the player's
hands. Field readiness owns the next route request. The regression also
checks the Autowalk-off case and the exact published Lethe movement.

The focused build passed all seven checks, including keyboard bindings,
native Autowalk, the Lethe routes and both of the other choice controllers.
Smoke verified all 47 proxy exports. Defender scanned the 22 exact payload
files with zero detections and unchanged hashes. The FFVI installation
matched all 22 files and preserved 27 protected file states. The installed
DLL SHA-256 is
`0f64327a86b2fbae56f76b60764f3cb8b568f0d63d9df7e38b17596dabe7cd47`.
Evidence is under `build_check/queue_20261211`. Gameplay timing remains
separate from the offline controller and route replays.

The wider FFV and FFVI guide replays exposed an outdated Gerad fixture.
Restoring the native Solitary Island completion receipt let the replay
follow the authentic Gerad route through 28 map continuations. The default
build now runs that case. [Gerad verification](GERAD_PASSAGE_20261104.md#december-11-guide-replay).

### December 12 directional guides and native menu handoffs

The physical replays now advance the production walker with its input
axes. They apply the next scripted receipt after the walker reaches the
required tile or interaction stance. FFI passes 96 Slab and Citadel
route legs, plus every Citadel maze entrance and guardian state. FFII
passes 154 legs, including the patrol refresh and the handoff at Cid.
FFIII passes 222 form-guide legs and the 484-step chocobo circuit.
FFIV passes 51 legs, including the return onto Troia's underfoot switch.

The previous controllers lost a fresh walking request during Fynn's
keyword menu, the Nepto Mini menu and the Surgate book interaction when
the guide was already active. With automatic readout off, the next
field route never started. The new regressions require zero movement
while the native menu owns input, then check the exact next destination
after the game returns control. FFV also checks canceling the pending
walk by switching Autowalk off before the menu closes.

The shared authored controller restores the request after the keyword
receipt. FFIII carries it through the native spell or item menu. FFV uses
the existing field-ready refresh to choose the regular, timed or Karnak
route with the current native state. The six focused checks pass, including
all 47 authored directional starts, 95 FFIII controller cases and 255 FFV
owner cases. The build verified 79 embedded resources and all 47 proxy
exports. Defender scanned 22 exact payload files with zero detections and
unchanged hashes. Each of the FFV and FFVI installations matches all 22
files. The installer preserved 34 protected FFV file states, including its
saves, and 27 for FFVI. The installed DLL SHA-256 is
`3f36d46c7d5ee70ae96bba5f1d2581307286b15bbcb69f79fe41c6739bc2324d`.
Evidence is under `build_check/shift-g-physical-20261212`. The remaining
FFV and FFVI guide routes still need physical follower verification.

The next FFV replay group passes the Shifting Sands, Gohn, the Istory
flower quest and Sunken Tower of Walse. It also passes Surgate's book
placement and wrong-shelf recovery, Ghido's stone puzzle, and the Catapult
clue puzzle. The pathfinder produced 1,567 legs for the two desert
layouts and 575 for air, the battle approach, and the exit at Walse.
Surgate verifies 148 native progress and re-entry states and 55 map
transfers. All eleven route and controller checks passed. The separate
FFV timed and cross-floor group and FFVI follower replays continue.

The first FFVI group passes the Burning House, Esper Cave, Floating
Continent, Darill's Tomb, Phoenix Cave, and Kefka's Tower. In the Burning
House the walker reaches the urgency scene, waits at moving flames and
continues after six exact native arrivals. The Phoenix and Tower tests
stepped 859 and 964 tiles through their party-switch routes. The same
group verifies the Lethe River, Gerad, Sealed Gate, Owzer's Mansion, and
the Narshe light and Zone Eater roof routes. Ten checks and the separate
Burning House case pass. The rest of the FFVI catalog is in verification.

The final FFV group passes all fourteen checks. It covers Karnak's timed
chest and exit routes, the Ship Graveyard jumps, the three Great Sea Trench
switches and tablet transfer, Jachol's moving skull switch, the Pyramid's
timed floor and treasure routes, both native Boko checkpoint layouts, the
Castle Exdeath passages, and the Library and Fire Ship puzzles. The Fire
Ship replay exercises 2,959 production legs and 18,300 walked tiles. The
Library tests verify 441 native-shaped layout states and 1,008 walked
tiles. The separate native-owner tests pass the deadline, cancellation,
interaction and map-return cases. These FFV tests complete the directional
guide verification for the shipped catalog.

The closing FFVI group passes all 22 checks. It covers the remaining
guide routes and operation receipts, including both Narshe defenses, both
Opera episodes, the Phantom and Dream Trains, the Zone Eater crossings,
Maranda and Mt. Zozo, the clock reward, Ancient Castle, Ebot's Rock,
South Figaro, Solitary Island, the Imperial Palace, Mobliz, Serpent Trench,
Vector, the Yeti Cave, Tzen and Mount Kolts. The model check confirms
709 physical identities. The native input and owner checks confirm the
normal Shift+G request, ready-state handoffs and authored timing windows.
The route replays and follower tests confirm the matching map contacts and
movement against the shipped data. Runtime audiovisual timing remains a
gameplay measurement. Directional guide verification is closed offline
with the FFV and FFVI update installed.

## Storyline audit scope and progress

The remaining FFV routes were audited first at the owner's request. The
rest of this pass proceeds in game order. The owner asked to hold speaker
description work until the Storyline audit for all six games is complete.
The speaker audit then covers all six titles. Its current read-only census
is retained externally in `tools/dialogue_sprite_audit_20261203`.

The held descriptions also include the reported FFV attack on Xezat's
fleet. The owner log identifies the upper-deck attack scene on map 347
between log times 41376 and 41433. The native scene producer is
`sc_e_0109`. Review its individual animation starts when description
work resumes. The December 4 report also covers the separate post-battle
field actions after each interactable encounter on deck.
[Post-battle description scope and log anchors](VISUAL_DESCRIPTIONS_20261119.md#december-4-ffv-fleet-post-battle-animations).
The same queue includes
[Gilgamesh’s summon during the boss fight](VISUAL_DESCRIPTIONS_20261119.md#gilgamesh-summons-enkidu)
and [the victory scene with Galuf hanging from the ship](VISUAL_DESCRIPTIONS_20261119.md#after-gilgameshs-defeat).
It also covers [Syldra's scene at the Pirates' Hideout](VISUAL_DESCRIPTIONS_20261119.md#queued-december-10-ffv-syldra-at-the-pirates-hideout)
and [Bahamut's encounter at North Mountain](VISUAL_DESCRIPTIONS_20261119.md#queued-december-10-ffv-bahamut-at-north-mountain),
plus all four [Fork Tower party placements](VISUAL_DESCRIPTIONS_20261119.md#queued-december-10-ffv-fork-tower-party-placement)
and the [merged-world Catapult upgrade](VISUAL_DESCRIPTIONS_20261119.md#queued-december-10-ffv-merged-world-catapult-upgrade).
The [Istory Falls entrance and boss scenes](VISUAL_DESCRIPTIONS_20261119.md#queued-december-10-ffv-istory-falls-scenes)
include the Gargoyles, the Sealed Tome opening the entrance, and Leviathan.

The December 10 Fork Tower change removes its dedicated puzzle guidance.
Storyline owns the ordinary route from the split event through both tower
climbs and the two spell interactions. The player selects each of the Left
and Right events. Puzzle guides are for mechanics that obstruct or change
the route. [Fork Tower Storyline details](FF5_FORK_TOWER_20261105.md#december-10-storyline-and-party-placement).

| Game | Authorized scope and current milestone |
| --- | --- |
| I | Main campaign verified offline from the opening through Chaos. Local installation awaits the FF1 game directory. |
| II | Main campaign verified offline from the opening through the final Emperor and the ending receipt. The FFII game directory is absent. |
| III | Main campaign verified offline from the opening through the Cloud of Darkness and ending receipt. The FFIII game directory is absent. |
| IV | The production replay verifies the main campaign from the opening through Zeromus and the ending receipt. FFIV is absent from the installed library. |
| V | Remaining campaign from Castle Bal to the ending replayed offline and installed. Earlier destinations remain outside this pass. [FFV route audit](FF5_LATE_STORYLINE_20261203.md) |
| VI | The main campaign passes offline from the opening through Kefka's Tower and the native victory receipt. [Finale and replay](#december-12-ffvi-darills-tomb-through-kefkas-tower). |

For each game, identify the native active-objective producers. Where the
game supplies no tracker, use its native event receipts and relevant
story state. Replay each covered objective from the scene or interaction
that preceded it. Follow each returned transition with its actual landing,
including vehicle and map state. Check the route to each required
interaction, trigger, or prerequisite in the production pathfinder with
the intended shipped data. Nearby contact fixtures can support this work.
They do not establish the route from a preceding objective by themselves.

## Final Fantasy I opening

The native GPS catalog and saved GPS flags describe map markers, positions,
and visibility. The opening routes use the actual ScenarioFlag1 receipts
from the opening, the audience, the rescue return, the Lute gift, the bridge
construction, and the prologue. The opening's final player placement is
Overworld Ground (145,155), one tile north of the earlier nearby fixture.
The [opening route replay](../../tools/ff1_storyline_route_check.cpp) uses the
real cutscene endpoints, follows each reported map transition, and verifies
the expected actor or step trigger. It also exercises both Cornelia dancer
clues that Storyline offers during these chapters.

The first run reached five main contacts and both clues. The map 1 bridge
route ended at (143,146) while native event 89 occupies (145,145). The
bridge scenery shares that tile and caused inferred routing to treat it as
an examination target. The correction gives the Storyline objective the
exact step goal. World contacts use the shared movement layer while native
indoor contacts retain their own layer.

The corrected replay walks from the post-construction castle arrival,
through the south exit, and onto the bridge event at (145,145). Following
Bikke's ship award, the next objective walks to the actual Pravoka exit
and returns to the Overworld at (203,143). Native ship acquisition places
model 4 at (203,146). The replay boards there, sails to (134,204), then
walks the three Marsh Cave floors to the Crown chest. It carries the actual
parked ship position through the Western Keep, Matoya, the elven prince,
the Cornelia powder chest, and Nerrick. All 56 production legs pass, with
zero unresolved contacts and zero native calls from the replay worker.
Replay and resource receipts are retained in
`build_check/ff1-storyline-opening-20261203`. The ship-award input identity
and bounded analysis are retained outside Git in
`tools/ff1_storyline_audit_20261203`.
The FF1 directory is absent from the configured Steam library, so FF1
installation is pending. The offline campaign audit can continue.

## Final Fantasy I from the canal to the Canoe

The replay uses the Dwarf Cave placement after Nerrick's canal scene. It
follows the moving ship location and verifies the Vampire, Star Ruby,
Giant, Sadda, stone slab, and Lich contacts from their preceding quest
states. From the restored Earth Crystal, the native return lands at
Overworld (58,180), and the route goes on to the Canoe sage. The cumulative
check passes 91 production legs with zero unresolved contacts and zero
worker-native calls. The report is in the opening replay evidence directory.

## Final Fantasy I from the Canoe to Onrac

The replay follows the Canoe route to Marilith and then the native
Ice Cave drops, encounter handback, and Levistone interaction. The
original Storyline request repeated a trap from the post-pickup
island for both the airship and the optional clue. It tried to prove
the whole journey from inside the cave before the world travel could
bind to live vehicle state.

Both targets now use the production departure search while the party
is inside the cave after the Levistone award and before raising the
airship. The island takes one drop, the B3 passage and southern B1
exit 19. From the northern B1 entrance the same target reaches exit
13 in one step with no drop. Both native exits land on the world at
(192,177). The planner resumes to the appropriate destination from
that placement. It retains the encounter handback if actor 26 is
present. There are no new game hooks or native observations.

The airship scene returns the party at (212,234) and parks the craft
at (212,230). The replay retains the actual landing state through the
Caravan, the faerie's release, the spring, and the woman in Onrac. The
cumulative check passed 144 production legs with zero unresolved
contacts or worker-native calls. Reports are in
`build_check/ff1-storyline-opening-20261203`. FF1 installation
remains pending because the game directory is absent.

The existing Ice Cave regression also passed 30 episodes with 100
transitions, 50 deliberate drops and zero failures.

## Final Fantasy I from Onrac to the Warp Cube

The replay faces the real Onrac barrel and checks its native transfer
to Sunken Shrine point 101. From there it reaches the Rosetta Stone and
Kraken through the connected floors. The crystal-room portal returns
the party to the world, and the replay reaches the Onrac scholar and
Dr. Unne from that arrival. It then reaches Lufenia's Chime contact,
the Mirage Tower clue, and the Waterfall Cave encounter. The latter's
victory clears its actor and allows the native Warp Cube award.

## Final Fantasy I from the Warp Cube to the ending

The original Tiamat route left the Waterfall Cave but repeated a trap
from the world arrival. A second replay started inside the Mirage
Tower and routed back out. Each native transfer could be reached from
its own floor, including the encounter at the Cube portal. Storyline
now uses the entrance and each next native arrival as its route target,
replanning once the new floor and its actors are observable. The replay
boards the parked airship after the Waterfall Cave, lands at Mirage
Tower, verifies all seven native stairs and warps, and reaches Tiamat
after the required tower encounter.

The finale replay verifies the Black Crystal interaction, the repeatable
portal on reentry, the guard before the Lute slab, the four fiends, and
Chaos. It also checks the repeatable Onrac barrel after the Rosetta Stone
award. The ending receipt completes Storyline. The campaign check
passes 101 assertions and 209 production legs with zero unresolved
contacts or worker-native calls. Baseline and passing reports are in
`build_check/ff1-storyline-opening-20261203`. No game was launched.

The existing regression suite passed for all six games after its FFV
Library assertions were updated to call the current guide function.
This was a test reference change. The independent FF1 tests in that
suite passed 238 assertions and 61 physical legs.

## Final Fantasy II opening

The inspected GPS providers supply location and vehicle markers. No
native active-objective list was identified in those providers or the
matching field and save interfaces. Storyline reads the native saved
receipts and learned words, including the separate Learn and Ask
actions. The opening replay starts at the leader's final placement in
the Altair recovery scene and follows both sides of the Fynn and Scott
handoffs before testing the native Canoe state after Minwu joins. The
existing contact check is supplemental to the cross-area replay.

After the captive rescue, the original route matched a staging
Sergeant on the lower layer. The native initializer enables the
same-ID encounter in the ground-layer `ev_e_0014` group.
Storyline now binds that variant. The replay verifies that it is
unavailable before the rescue and after victory. From Paul's actual
scene endpoint it reaches the Sergeant, the Mythril chest and Tobul
in order. All 52 route legs pass with zero unresolved contacts and
zero worker-native calls. The baseline and passing reports are in
`build_check/ff2-storyline-opening-20261203`. The FF2 game directory
is absent, so local installation is pending.

The next replay follows Tobul's handover through the Bafsk launch,
the optional pass chest, and Hilda's alternate Altair room. It
verifies each Learn and Ask contact at Poft and Altair, Josef's
handoff, and the opened Snowcraft storeroom. The cumulative
result is 97 production legs with zero unresolved contacts.

After Sunfire, the active pursuit trigger spans the Kashuan departure
doorway. Routing to the ordinary exit behind it failed from the actual
scene position. Storyline now uses the central scripted trigger and the
replay checks its unavailable states before Sunfire and after the
pursuit. The route continues from the scene's real world placement to
the guard, the captive cell bars, Hilda and Cid, the engine, and the king
in Altair. The cumulative result is 155 production legs with zero
unresolved contacts and zero worker-native calls.

The Deist replay begins aboard Leila's ship at its native world
placement, retains its location during land travel, and routes back
aboard for the return to Altair. It follows the child's moved position
at the castle, the wyvern exchange and the Life Spring. The cumulative
check passes 201 production legs with zero unresolved contacts.

The replay also follows the Coliseum arrival and rescue, the rebel
camp, Fynn's recapture, and the native word exchanges that open the
secret wall. It reaches both masks and continues through the
doppelganger to the crystal rod. The cumulative check passes 260
production legs with zero unresolved contacts or worker-native calls.

The Leviathan replay sails from the retained ship location, verifies
the Roundworm and escape actor, and continues from the native ship
placement into Mysidian Tower. It reaches the three Gigas encounters,
Minwu and Ultima, then the mirror, wyvern and first Emperor. It returns
to Cid at Paul's house. The cumulative check passes 328 production
legs with zero unresolved contacts. The archived airship-award routine
places the craft at (148,58) near Poft. The bounded source evidence is
retained outside Git in `tools/ff2_storyline_audit_20261203`.

### Final Fantasy II Palamecia and the ending

The December 10 replay starts from the actual room placement after Cid's
award. It walks to the parked airship, boards, and flies to the native
landing contact. The flight ends with a Land instruction that starts
`sc_e_0084` and its entry continuation. From that arrival the replay
reaches the required Palamecia pit, follows its landing, and routes to
Leon's interaction. His continuation relocates the party to Fynn and
parks the airship at its new position.

From Fynn, the route reaches Hilda to learn Jade Passage, then verifies
the world entrance and the real cave exit that starts the final dungeon.
Each exit is followed from its actual arrival. The last walking leg ends
one tile south of the Emperor, facing him. The ending continuations
`sc_e_0089_6` and `sc_e_0089_7` write receipt 82 before returning to the
title. The cumulative replay passed 177 checks over 370 production legs
with zero unresolved contacts and zero worker-native calls. The late
check confirms the existing production routes and needed no DLL change.

### Final Fantasy III opening

The connected replay starts from the post-battle return of control in
Altar Cave. It follows the rock approach and interaction, the Land Turtle,
and the Wind Crystal's audience. The subsequent route leaves through the
native cave exit and reaches Topapa, the optional Kazus clue, the Kazus
traveler and Cid. Repeated world and interior legs use their actual arrival
points. The opening passed 16 checks over 21 production legs with zero
unresolved contacts and zero worker-native calls. Cid's conversation
selects the desert boarding contact for the next connected replay.

The continuation verified boarding Cid's airship, landing at Sasune and
returning to the parked craft for the Sealed Cave. The previous Storyline
route reached the cave entrance but failed with the inner wall closed.
It now selects the ordinary hidden switch on 162, actor 7, before Sara.
Receipt 224 releases the wall. From the switch's real approach, the
replay takes the opened stair to Sara, then proceeds to the Djinn and
the king's reward. A party already beyond the wall can still approach
Sara directly.

The king awards the canoe after the victory. The replay retains both
that automatic transport and the parked aircraft's actual location by
the cave. The boulder now uses its native aircraft-only step contact.
The route checks the missing-aircraft case, an already-mounted approach,
and returning to and boarding the parked craft. It continues from the
native (84,47) placement after the boulder to the Caanan scene. The
cumulative run passed 41 checks over 68 production legs with no unresolved
contacts or worker-native calls. Local FFIII installation awaits a game
directory.

The original summit request reached Dragon's Peak from Caanan, then took
the south exit from map 165 to world map 1 at Ground (89,69), where
directions ended. The Storyline stage now targets the northern contact 0
at Ground (11,3). Its callback transfers to the summit and sets receipt
25. The replay walks to the contact from the exact lower arrival and
then to the Bahamut scene from the summit's ready position.

The same replay checks the Tozus world gate with and without Mini.
The native cave route reaches the Vikings’ leader after the moving
pirate steps north out of its one-tile bottleneck. Both observations
are exercised. The route reaches the statue, enters Nepto Temple with
Mini, reaches the Giant Rat, returns to the statue with the Eye, and
selects the Gulgan after the statue's receipt. There were 61 checks,
96 production legs, zero unresolved contacts and zero worker-native
calls. No local FFIII game directory was available.

The Tower replay boards the Enterprise at its native berth after
Nepto, lands on the approach to the Gulgan, and goes through the Frog
waterway. After the last voice scene, the former Medusa objective
failed from Ground (17,7) on 179. Storyline now selects the hidden
switch, actor 7 at Ground (12,6), while receipt 225 is clear. From
the real interaction stance it takes the opened stair and reaches
Medusa. A party beyond the wall can continue to Medusa directly.
The subsequent flame interaction returns the party to world map 1,
PointIn 22. The cumulative replay passed 81 checks over 120 production
legs with zero unresolved contacts and zero worker-native calls.

The replay continues from the tower's world return, using the parked
Enterprise to reach Dwarven Hollows. It follows the native Frog dive,
Gutsco's fight and the return and placement of the Horn of Ice. The
previous Salamander objective fails from the world exit of the Hollows
while the Molten Cave B3 door is closed. Storyline now targets the rock
on B3 (map 191, actor 9) via the existing hidden-switch instruction, and
keeps the dwarf's optional clue. Receipt 199 opens the passage. The
replay reaches the rock both from the Hollows and from the owner's
recorded B3 position. It then walks from the interaction stance to
the Salamander and Fire Crystal, and returns by the still parked ship
for the dwarf's Tokkul warning. A party beyond the door can proceed
straight to the Salamander. The cumulative replay passed 103 checks
over 151 production legs with zero unresolved contacts and zero
worker-native calls. The next connected replay begins at the end of
the Tokkul warning scene.

From the position where the dwarf's warning leaves the party, the
replay returns to the moored Enterprise and reaches the Tokkul capture
trigger. It follows the actual jail arrival, the captive soldier and
the Mini-only escape hole, clears Mini after the transfer, and reaches
Hein in his throne room. Hein's victory and the Living Woods scene
run in one continuation. The latter sets both receipts and restores
control on world map 1. The world callback `sc_e_0061_1` places the
controlled leader at (42,65) after loading PointIn 26. From there, the
replay uses the relocated ship and reaches King Argus and Cid to
complete the Enterprise upgrade. All 119 checks over 174 production
legs passed with zero unresolved contacts or worker-native calls.
No local FFIII installation was available.

The Wrecked Ship route used to end on the Floating Continent after
Cid's upgrade. The planner now proves the active world 2 door and
its interior approach to Aria, using the actual Enterprise border
crossing while retaining Aria as the destination. The replay boards
the upgraded Enterprise at the same berth Cid modified, takes off,
crosses to the flooded world at (32,216), lands on water beside the
ship and reaches Aria. The original Enterprise fails the crossing test.

After Aria joins, the previous path to the Water Shrine failed on the
Wrecked Ship's lower floor. The isolated replay verified that each
stair, the pier exit and the onward voyage were individually valid.
Storyline now takes those stairs in order and recaptures the Enterprise
at the pier. The same journey continues to the shard, the Cave of
Tides entrance, Kraken, and the native return of control at the inn
in Amur. The replay passed 132 checks over 201 production legs, with
zero unresolved contacts and zero worker-native calls. The before
report is retained under `build_check/ff3-water-crystal-20261210/`.
The existing cross-world and underwater checks also passed with
zero failures and zero worker-native calls.

The continuous replay now reaches Goldor from the Amur inn. It
visits the four old men and Gill, follows the sewer floor transitions
to the rescue, reaches Delilah and applies her native return to Amur.
Without the key or a Thief, the locked route does not complete.
One Magic Key, or a Thief in the active party, opens the selected door.
The replay verifies the adjacent interaction and its facing, records
the native opening, and continues through the remaining floors to Goldor.
The victory releases the Enterprise at its verified world berth and
selects the Saronia flight. The full replay passed 147 checks over
228 production legs, with zero unresolved contacts or worker-native calls.

The Saronia replay boards the released Enterprise, flies into the
native crash trigger and starts from the actual castle arrival. The
previous Storyline target went straight to the tavern while its entrance
was occupied. Elder 47 on map 115 blocks the door until conversation
`Map_20220/sc_e_0222` records ScenarioFlag1 128 and moves him aside.
Storyline now selects that conversation first. Saves with the later
Alus receipt skip the prerequisite. The new objective is localized
in all 12 supported languages.

After the elder moves, the production route reaches Alus, returns to
the castle guard, follows the arrival after Garuda and reaches the
engineers. The replay uses the newly placed Nautilus to reach Doga's
Manor. All 162 checks across 250 production legs passed with zero
unresolved contacts and zero worker-native calls. The before and after
reports are in `build_check/ff3-saronia-20261210/`. The configured local
Steam library has no FFIII executable for deployment.

From Doga's controlled standing position after the introduction, the
previous Storyline path left the Manor and reported no path from the
Surface World. Storyline now directs the party to the actual wall
switch, then to the small opening with the localized Mini requirement.
Once inside the grotto, it selects the circle. The replay examines
both controls at their adjacent stances, uses the native Mini gate,
follows every grotto transfer and verifies the circle scene's
Surface World PointIn. The next objective is the underwater opening
to the Temple of Time. The full replay passed 170 checks and 258
production legs with zero unresolved contacts or worker-native calls.
Before and after reports are in `build_check/ff3-doga-circle-20261210/`.

The replay continued from the native Manor return to both underwater
Temple of Time contacts. It boarded the upgraded Nautilus at its
preserved berth, dived and reached the actual Temple arrival on each
route. Inside, Noah's Lute is reachable using an active Thief or two
Magic Keys. The replay verifies that both native locks stay closed when
the party has neither capability. The full replay passed 180 checks over
279 production legs with zero unresolved contacts or worker-native calls.

After the Lute, the replay takes the Temple stairs back to the native
submarine boarding scene, surfaces and lands at Unei's Shrine. Waking
Unei enables a separate conversation. That conversation sets map local 1
and enables the Fang of Fire contact. Storyline now follows both contacts
before continuing to Unei's Ancient Ruins scene.

The first Invincible boarding contact is in the cabin reached from the
Ancient Ruins on map 157. The copied initializer now ignores only the
source-pinned `Current.SetGpsTargetInvincible` display call in
`Map_20301_1/sc_map_20301_1`, leaving its receipt 83 branch and actor
selection intact. The replay follows every intervening floor, the cabin
contact and the scene's transfer to map 143. It passed 194 checks over
302 production legs with zero unresolved cases or worker-native calls.
The before and after reports are in `build_check/ff3-unei-return-20261210/`.

From the first controllable pose in the Invincible cabin, Storyline
now directs the party to the helm. The replay boards the parked
Invincible, follows the mountain passages to the Cave of Shadows and
reaches the Fang of Earth. After the award, the lower cave uses its
actual return stairs and the native world arrival. The replay then
changes from the Invincible to the retained Nautilus, reaches both
Doga encounters and the key award, and approaches each of the four
Fang statues on foot. It passed 211 checks over 343 production legs
with zero unresolved contacts and zero worker-native calls. This
checkpoint uses `after-nautilus-observation.txt` in the same evidence folder.

The finale replay follows the native Ancients' Maze doors, Titan and the
Earth Crystal, then the Syrcus Key door and Crystal Tower mirror scene.
It resumes at the first playable Xande approach and follows the World of
Darkness branches through each guardian and Warrior of Dark. The final
contact reaches the Cloud of Darkness. Only the ending receipt closes
Storyline. The full FFIII replay passed 240 checks over 391 production
legs with zero unresolved contacts or worker-native calls. The record is
`finale-report.txt` in the same evidence folder.

## Final Fantasy IV from Baron Castle to the Sand Ruby

The [production route replay](../../tools/ff4_storyline_route_check.cpp)
starts at Cecil's first controllable castle position. It follows Rosa,
Cid and the attendant, then walks onto the eastern door in Cecil's room.
The first replay reached the attendant and jumped straight to the Mist
Dragon. Storyline now directs the player to the departure scene. Its
native continuations join Kain and return control on the world map at
(107,145) with receipt 5.

The replay follows the Mist Dragon and Mist scenes, the Kaipo inn and
Rosa, and Tellah in the Underground Waterway. The old stage sent the
party to the waterfall after meeting Tellah. The first camp uses map
166, actor 6, and sets receipt 11. The second uses map 169, actor 20,
and sets receipt 96, which enables the playable waterfall on map 170.
Storyline now routes to both camps and continues from their actual
positions. The audit also follows Octomammoth, the approach to Damcyan,
Edward's scene, and the hovercraft to the Antlion and Sand Ruby.

The focused check passed 14 assertions across 48 production legs, with
zero unresolved contacts and zero worker-native calls. Evidence is in
`build_check/ff4-storyline-opening-20261210`. FFIV is absent from the
configured Steam library.

## Final Fantasy IV from Kaipo to the Twin Harp

The next replay carries the same hovercraft from the Antlion to Kaipo,
then follows Mount Hobs, the Fabul defense, the king's passage scene, the
harbor departure and Mysidia. The Fabul king scene restores control on
the bedroom exit tile. The earlier route ended there with zero steps.
The route now verifies a step away and back onto actor 2 before recording
the actual map 55 arrival.

The replay follows Mount Ordeals, both Scarmiglione encounters, Cecil's
trial and the elder's scene. It waits for the White Mage patrol to clear
two successive cells in Mysidia before continuing through Devil's Road.
The Baron side now sends the party to the town door after the portal's
arrival, followed by Yang's encounter and the Baron Key. The route uses
that key at the native Old Waterway door, then reaches Baigan, Cagnazzo
and Edward from the Enterprise's scripted departure position in Baron.

### Magnetic Cavern entrance

The previous route stopped on the world map at the Troia landing. Storyline
now uses the actual Magnetic Cavern world entrance while outside the cave.
The production replay follows the parked Enterprise from Troia to the
Black Chocobo Forest, walks to the live mount, and boards from the correct
side. The bird leaves the forest at (46,41). The planner finds a legal
landing, then walks through the world entrance and reaches the cave's
metal-equipment checkpoint. Inside the cave Storyline resumes its saved
objective. The cumulative replay passed 33 checks and 138 route legs with
zero unresolved contacts and zero worker calls into the game.

### Magnetic Cavern return

The expanded replay reaches both Dark Elf interactions and walks to the
Earth Crystal. The earlier return from the crystal reached map 195 at
(14,7) and then reported no path to Edward. The Storyline objective now
first routes to exit 3 on map 192. It reaches this exit from the crystal
room and takes the native world arrival at Point 22, (79,41).

### December 10 owner checkpoint

The owner paused the audit. The last verified physical contact is the
Magnetic Cavern mouth and its world arrival at (79,41). Resume there
with the Black Chocobo parked at the actual landing cell from the inbound
replay. The first check returned 38 cases and 161 production legs with
zero reported failures. Its onward leg assumed manual flight from the
cavern to Troia. The expanded check exposed that assumption. It planned
Confirm to board model 7 followed by 66 cells of manual flight. Boarding
runs the native `Map_10010/sc_bchoco_0001` return-to-forest command. Replay
the resulting forest arrival and the foot route back to Troia before
accepting Edward's route.

The expanded replay also reported “Destination is no longer available”
from Troia's crystal room (map 98, (6,17)) to Kain's airship (world map 1,
actor 135). Recheck this from the real post-scene pose after fixing the
forest leg. The replay contains the next Tower of Zot case and has yet
to reach it. The expanded run recorded 39 checks, 162 production legs,
one reported failure and zero worker calls into the game. Evidence is
`build_check/ff4-storyline-opening-20261210/zot-approach-checkpoint.txt`.
The retained FFIV changes are a source checkpoint awaiting the remaining
route checks. No FFIV package was installed.

The outstanding order remains FFIV through the ending, then FFVI.
The earlier FFV campaign stays outside the audit scope. Animation and
speaker-description audits remain behind the six-game Storyline audit.
The FFV Istory Falls priority fix was [verified and installed](FF5_ISTORY_FALLS_20261105.md#december-10-merged-world-approach)
before this checkpoint.

### December 11 FFIV Troia to the Tower of Zot

The native `Map_20111_2/sc_e_0039` audience sets ScenarioFlag1/38 and
ScenarioFlag2/27. During that chapter, `Map_10010/sc_map_10010` hides the
Enterprise and then loads the Kain encounter group `ev_e_0040`. The copied
state projector cannot resolve the vehicle command. It previously treated
Kain's contact as unavailable while routing from inside Troia.

The Storyline worker now accepts that exact remote contact only between
the audience and the Tower arrival receipts. The world map's ready actor
observation still determines whether the contact is available on arrival.
The replay leaves the crystal room through the main gate, arrives at
Overworld Ground (40,69), and faces actor 135 from (41,69). The encounter
sequence reaches map 202 and returns control at (18,24). The continued
replay walks the actual tower stairs to the Magus Sisters on map 206.

The focused check passed 45 assertions and 177 route legs, including the
route from the audience, the missing-actor case, and the cases before and
after the encounter. This checkpoint still used a provisional free-flight
segment at Magnetic Cavern, excluded from its completion evidence. FFIV
is absent from the configured game library. The bounded results are in
`build_check/queue_20261211`.

### December 11 FFIV Magnetic Cavern return and Underworld

Model 7's world takeoff runs `Map_10010/sc_bchoco_0001`. It flies the party
back to the Black Chocobo Forest under native control. The earlier replay
incorrectly supplied a 66-cell flight leg after boarding. Storyline now
ends the route at the observed mount. The next directions request after
the native return starts at the party's actual position. The
offline replay uses the authored world approach to the forest at (46,41)
and walks all the way to Edward. The recorded return establishes the
outdoor arrival and subsequent travel on foot. The live landing cell
remains owned by the game. [Recorded FFIV Pixel Remaster return](https://www.youtube.com/watch?v=6frFDnXHKwU&t=16272s).

After Barbariccia, the party returns to the west tower of Castle Baron.
Its exit works. The west tower 1F record was missing native area 4, so
Storyline could not split the castle departure from the onward vehicle
journey. The added area metadata leaves initializer state unknown. The
replay takes the courtyard exit, boards the Enterprise, reaches the
Agart well, and flies into the Underworld through the crater.

At Dwarven Castle, the front gate returns to the wrong side for the
approach to the Tower of Babel. The soldier on map 125 runs
`sc_s_20151_2`, sets ScenarioFlag2/22, and opens the back passage.
Storyline routes to the soldier while the passage is closed. It then
walks through the Dwarven Base and out at Underworld (101,90). The
continued replay reaches Dr. Lugae, uses his key at the cannon room,
reaches Yang, leaves the tower, and speaks to the Baron engineers.
The game-owned prerequisites match the documented castle route.
[Dwarven Castle walkthrough](https://gamefaqs.gamespot.com/pc/323467-final-fantasy-iv-pixel-remaster/faqs/79579/dwarven-castle-and-dwarven-base).

The Cave of Eblan objective now selects the actual world entrance before
the indoor contact. This gives the existing vehicle planner the shore
approach it needs. From the upgraded Enterprise, the replay picks up the
hovercraft at its observed position, drops it near Eblan, lands and
boards the hovercraft, then enters the cave on foot. The route reaches
Edge and continues through his parents' encounter. The next check must
observe Rubicante at the position assigned by that scene. The expanded
run reached 254 production legs with zero worker-native calls. FFIV is
absent from the installed library. [Cave of Eblan approach](https://www.soloplayguide.com/games/final-fantasy-iv-pixel-remaster/guide/24-cave-of-eblan).

### December 11 FFIV Sealed Cavern and the Lunar Whale

The replay observes Rubicante where the parents' scene places him, then
follows the party through the lower tower, out aboard the Falcon, and
back to King Giott and Cid. The Sealed Cavern route reaches the front door
and uses Luca's Necklace. From that native pose, the old next objective
could not reach the Dark Crystal because three door battles interrupt the
route.

Storyline now routes to the required door contacts in sequence. The doors
are map 269 actor 9, map 274 actor 32, and map 289 actor 10. Their victory
scripts set ScenarioFlag2 slots 1, 10 and 14 respectively. The game owns
each battle and its completion flag. The routes leave the side-room doors
available through ordinary navigation. An already collected crystal skips
all three prerequisites. [Sealed Cavern walkthrough](https://gamefaqs.gamespot.com/pc/323467-final-fantasy-iv-pixel-remaster/faqs/79579/sealed-cavern).

The production replay completed 80 checks and 320 route legs with zero
failures and zero worker-native calls. It crosses the native ropes, reaches
the crystal, returns through the Demon Wall and Kain scenes, and follows
the Falcon's drill to the surface. It ends this checkpoint at the raising
of the Lunar Whale. The Moon, Giant of Babel and final boss are the remaining
FFIV route checks. FFIV is absent from the installed library.

### December 11 FFIV through Zeromus

The complete FFIV production replay passes 93 checks and 369 route legs
with zero worker-native calls. From Mysidia it boards the observed Lunar
Whale, operates the crystal through its native actor, lands on the Moon,
and reaches the Crystal Palace through the real Lunar Path entrances.
The return replay uses the parked Moon craft and its own cabin crystal.
It follows the Giant of Babel through the CPU, the native Moon return,
the Crystal Palace entrance to the Lunar Subterrane, and the final route
to Zeromus. The ending receipt closes Storyline.

The build's default checks now include the full FFIV route replay using
the repository's navigation data. All six games' Storyline checks passed
with 79 FFIV objectives. FFIV puzzle routes passed 30 episodes and 51
production legs. The shared browse replay also passed. The real game
owns battles, scenes, and save writes. FFIV cannot be deployed without
its game installation.

### December 11 FFVI Narshe to Figaro

The first replay starts at the playable Narshe arrival in Magitek armor,
Ground (38,49). It drives the four exterior contacts, the mine guard
line, Ymir, Arvis and the escape to the Moogle Defense. The mine's native
entry uses map IDs 323 and 324. Storyline refers to shared map assets as
632 and 633. The replay checks the actual map asset, actor and contact
cell so a native alias does not count as a different room.

After the defense, the game returns to Narshe Ground (38,60). From the
world exit at (84,34), the planner could not reach Figaro. The World of
Balance initializer's Veldt check only chooses music. Every branch rejoins
at operation 41 before selecting the map actors. The navigation bake now
continues at that join. Figaro's surfaces and gates still use the native
story conditions, including the two genuine world entrances.

The corrected replay passed 18 checks and 24 production legs,
including the direct route from the Narshe departure to Edgar's actual
throne-room interaction and the entrance's open, submerged and reopened
states. All-game Storyline, browse and FFVI defense checks also passed.
The canonical build verified 79 resources, and the smoke host resolved
all 47 exports. Defender recorded zero detections and stable hashes for
the 22 staged files. The installed FFVI payload matched all 22 files and
preserved 27 settings and save file states. The DLL SHA-256 is
`b9a7ceb67b1f7e0a470832c7a40dfe7a372805d416dd4b91db51187bc324e804`.
The receipts are under `build_check/ff6-figaro-20261211`.

### December 11 FFVI Figaro Castle departure

Edgar's second conversation is available only after the west-tower
matron's scene publishes receipt 16. Storyline now directs the player to
that conversation first and skips it for existing saves beyond receipt 17.
It identifies Edgar and the two Imperial guards by their actual roles.
The guest-room step uses Ground (12,26), the finished map's PointIn 1
from the courtyard door. The game starts the next scene on entry.

The replay starts from the native pose after each scene. It checks the
matron, Edgar, the two relocated guards and Kefka, Locke, the guest-room
door, the progress conversation during the fire, and Edgar's escape. It
then follows the Chocobo route from World of Balance (65,77) to the guard
at South Figaro Cave. The opening and castle replays pass 32 checks and 52
production route legs, including the two native states on either side of
the matron's receipt and the actual Chocobo dismount before the cave.
All six Storyline and browse regressions and 15 existing FFVI local guide
replays passed. The regular build now includes this replay. The new
phrases have all 12 game language entries.

The canonical build verified 79 resources and the smoke test resolved
47 exports. Defender scanned the exact 22 unchanged payload files with
zero detections. The installed FFVI payload matched all 22 and preserved
27 settings and save file states. Installed DLL SHA-256
`2f3a6d7dfaa12c9e2ac45a010e4bd88c6b663624857b4c71c7a90aa857390043`.
The evidence is under `build_check/ff6-figaro-interior-20261211`.
The next replay continues from the South Figaro Cave guard to Mount Kolts
and the Returners' Hideout.

### December 14 FFVI route after the Figaro escape

The player's File 2 loads on a Chocobo at World of Balance (65,77).
The log at 5943.000 and 5946.031 reports “Destination is no longer
available.” The save has ScenarioFlag1 slot 24 set and slot 25 clear.
The castle's dive sets both slots, then both Magitek battle event variants
clear slot 25. The cave's field initializer and soldier dialogue branch
use slot 24. Storyline now uses that persistent stage marker to select
the cave guard from the player's saved position.

The saved-state regression fails with slot 25 as the completion signal.
With slot 24 it finds the 26-step world leg from (65,77) to the cave,
checks the Chocobo dismount, reaches the guard on foot, and advances
to Mount Kolts after the guard's receipt. The FFVI campaign replay
passes 232 checks and 462 route legs. Storyline, party runtime and
save-load regressions passed. The scanned FFVI installation matches
DLL SHA-256 `1cad28e5ea298f4067ee0b9624eead823fb4b7c39ac47ac61c6acf1821fd39af`
and preserves 27 settings and save file states. The local evidence is
under `build_check/ff6-figaro-chocobo-20261214`.

After installation, the player's log shows File 2 loading, Storyline
planning from the original Chocobo position, Autowalk starting at
6448.546, the party going on foot at 6459.843, and arrival at the cave
guard at 6463.437. The guard's dialogue follows at 6465.968.

### December 11 FFVI Mount Kolts and Returners progress

The production replay crosses South Figaro Cave from the guard's return
pose, enters Mount Kolts from the world map, reaches the sighting and
Vargas, and leaves the mountain for the Returners' Hideout. The old
Storyline step asked for Banon while the escort guard still occupied the
initial route. In the old replay, the planner identified the guard but
could only finish the leg with a generic interaction instruction.

The new step selects the actual guard on map 67, actor 27. His scene
`Map_20081_1/sc_e_0056` records scenario 101 and room local 1. An old
scenario receipt can persist when the room resets, so the live Storyline
owner checks the room's own local before the first Banon conversation.
Before entering the room, the route uses its native PointIn 1. The
replay now exercises the guard's first approach and the re-entry case.

The route reaches the second hideout guard after the three party
conversations, continues to Banon's choice, and reaches the first raft
from his acceptance scene. From there, the existing Lethe guide owns the
raft choices and battle. The scenario room's native starting position
reaches all three unfinished scenario contacts. Sabin's native world
return (161,37) reaches the Imperial Camp introduction. Locke's start
uses the existing South Figaro disguise guide. Banon's world return
(93,42) reaches Narshe's south entrance, the guard trigger and the stone
that opens the mine door. The light path's local route separately passes
34 resume cases. The original failures and the production replays are in
`build_check/ff6-returners-20261211`.

The first replay from the north exit returned to the light room and left
Narshe entirely. Separate production checks confirmed the mine's exit,
the 26-step bridge crossing to the Ground rear door, and the room's
approach to the final scene. The revised objective walks through both
native exits and keeps Arvis selected. It supplies both arrival receipts
to Autowalk. The full replay crosses from map 317 to the bridge at Upper
(27,8), changes layer on the bridge, uses rear door 188 to PointIn 2, and
reaches the closing scene. The focused replay passes 52 checks and 105
production legs with zero failures and zero worker-native calls. The
canonical build passed the six-game Storyline and browse checks and the
navigation speech check. Smoke resolved all 47 exports. Defender scanned
22 unchanged payload files with zero detections. The local FFVI install
matched all 22 files and preserved 27 settings and save file states. The
installed DLL SHA-256 is
`98285e7879f71c325047770da36c1a0af082a505dc55c2bfad01b2ca8ff47380`.
[Pixel Remaster rear-door walkthrough](https://gamefaqs.gamespot.com/pc/323473-final-fantasy-vi-pixel-remaster/faqs/79876/lethe-river-and-narshe-terra-edgar-and-banon).

The next scenario replay starts from Sabin's verified Imperial Camp
arrival. After the king's scene, `Map_20101_1/sc_e_0120_0` on map 76,
actor 12, reaches Cyan's quarters and transfers to the camp. Its native
continuation supplies receipt 90. The three successive encounters
started by camp NPCs 95, 302 and 305 use `sc_e_0124` and supply receipts
91 through 93. The local production replay reproduced the unavailable
contact before those receipts and reached all four prerequisite contacts.
Earlier in the camp, it also reproduced the failed route to the river
after Kefka's first encounter. A second interaction with the relocated
Kefka supplies receipt 87 and the subsequent route reaches the river
contact. The full scenario replay exercises these steps in order.

### December 11 FFVI Sabin through Nikeah

The Storyline replay now reaches both Kefka encounters, the river,
Doma's king and Cyan's quarters, the three required Imperial guard
interactions, and the escape. It then crosses the forest to the train,
reaches Cyan on the platform after the separately verified train
sequence, and follows both Baren Falls scenes to Mobliz. With Dried Meat,
the same route reaches a real Veldt encounter tile for Gau. His native
recruitment then makes the Crescent Mountain approach available.

The December 15 [Cyan battle correction](SABIN_SCENARIO_REVIEW_20261103.md#december-15-cyans-three-battles)
adds the direction check missing from this earlier replay. Storyline now
routes to a side of Cyan that starts the battle in each of the three
remaining camp states.

The Serpent Trench gives receipt 521 on reaching the Nikeah docks. The
sailor at map 96, actor 6, starts the separate ferry scene that gives
receipt 135. Storyline switches from the Trench route to the ferry on
arrival and completes Sabin's scenario on departure. The optional pub
visit has its own receipt and the sailor is reachable without it.

The combined FFVI fixture passes 75 checks and 145 production route legs
with zero failures and zero worker-native calls. The separate Crescent
fixture verifies 28 assertions and 11 local route legs. The full Phantom
Train fixture and native choice controller were replayed earlier in this
audit. The canonical build verified 79 resources and the smoke test
resolved all 47 exports. Defender scanned the 22 exact files without
detections. The FFVI installation verified all 22 files and preserved
27 protected file states. Its DLL SHA-256 is
`e579d2d4d103c05179a06fd500e889273577220375ab6bd40d852fd2e507e78d`.
Evidence is under `build_check/ff6-sabin-20261211`.
The next campaign replay begins at the Narshe cliffs meeting after the
scenario reunion.

### December 11 FFVI Narshe reunion and Figaro relocation

The reunion arrives on the Narshe cliffs. The replay reaches the native
party-formation interaction and hands control to the defense guide. The
defense victory sets receipt 138 and returns control in Arvis's house.
The original route from there to the Figaro quartermaster failed because
an unsupported party check made the earlier Imperial door locks appear
possible. The corrected projection keeps the current chapter's party
NPCs as possible obstacles and leaves their availability to the observed
actors. The original sets for earlier chapters stay separate.

After restoring the house doors, the replay exposed a second error. The
rear door could send Storyline back into the house. Storyline now walks
nine steps to the front door, reaches Narshe's Upper street at PointIn 12,
and follows the actual front gate and world entrance through both Figaro
basement floors to the quartermaster. It retains that contact through
each door. [Pixel Remaster route corroboration](https://gamefaqs.gamespot.com/pc/323473-final-fantasy-vi-pixel-remaster/faqs/79876/narshe-and-figaro-in-search-of-terra).

The next replay reproduced an incorrect world arrival after the move.
The castle edge used PointIn 2 on both sides. The verified native
departure script selects PointIn 38 after receipt 142. The bake now
represents both arrivals and the planner selects the active one. The
comparison covers all 638 geometry and transport records. The only
changed route objects are the 202 perimeter pads. The replay leaves
Figaro on the Kohlingen side and reaches Dadaluma, Ramuh and the four
magicite pickups in order.

The six companions share a single native regrouping scene. The active
party determines who is still standing in the room. Storyline offers
the room entrance from elsewhere in the tower and uses the companions
observed after the room loads. The replay gets to Gau with one party and
to Celes with another, including a repeat approach from the tower. It
then follows the native return to the foot of Zozo, the Jidoor meetings,
the letter and the Opera House entrance. The Opera phase checks also
passed separately.

The cumulative replay passes 89 checks and 196 production legs with
zero failures or worker-native calls. The shared Storyline and navigation
speech checks passed. The standard build verified 79 resources and all
47 smoke exports. Defender found zero detections across the 22 exact
payload files. The FFVI install matched all 22 and preserved 27 protected
file states. Its DLL SHA-256 is
`86b751747cc6436535e57b592b7371ce0292db453d741d2d889de7e47d3684ee`.
Evidence is under `build_check/ff6-narshe-opera-20261211`.
The next replay starts from the native arrival aboard the Blackjack
after the opera.

The World of Balance castle entrance itself also moves. Its re-entry
geometry after receipt 142 needs a separate check in the full FFVI
navigation audit. The current Storyline replay is testing the playable
departure from the relocated castle.

### December 11 FFVI Vector and the factory conveyors

The continuation after the opera puts the party aboard the Blackjack.
The replay reaches Setzer from that arrival. The next native scene starts
the party on foot on the southern continent. The old Storyline stage
pointed to the optional healer and depended on receipt 180. The factory
route instead enters Vector at PointIn 1 and hands off to the existing
guard-distraction guide. That guide reaches the man by the crates and
uses the real bypass. Native receipt 523 records the crate landing.
[Pixel Remaster route walkthrough](https://gamefaqs.gamespot.com/pc/323473-final-fantasy-vi-pixel-remaster/faqs/79876/vector-and-the-magitek-factory).

The existing guide remains active at that landing. The replay crosses
Vector to the actual factory entrance and arrives on the first floor
at PointIn 1. The first floor had no route across the moving platform
beside the ladder landing. Entity 42 runs the source-qualified player
movement to Ground `(20,45)`. With that link the production route
descends the ladder, boards the moving platform and reaches the first
entrance to the next floor. It keeps the Kefka scene selected through
both same-floor movements and the floor transfer.

The first replay past the platform then stopped at the second floor's
conveyor. Two controls there run the same native action. That action
opens the way by hiding the controls and collision actors and starting
the two eastbound belts. The replay reaches an available control and
retains the Kefka scene while the game performs the action. It follows
the belts in their native direction and uses the real landing at the
end of the second conveyor. Autowalk uses its existing native script
receipt to resume after the control interaction.

The victory over Ifrit and Shiva enables two conversations before the
magicite appears. Storyline reaches Ifrit and Shiva's real interaction
at the visible sprite, and accepts either native conversation order.
The replay then reaches both pickups, Number 024, the research switches,
Cid, and Setzer at the end of the mine-cart escape. The delivery replay
passed 104 checks and 225 production legs with zero failures and zero
worker-native calls. The factory passage check passed 58 assertions
across all 12 manual arcs. The shared Storyline, Autowalk and navigation
speech checks passed. Smoke verified all 47 exports, and Defender
reported zero detections across the 22 exact payload files. The FFVI
install matched every payload hash and preserved 27 protected file states.
Installed DLL SHA-256
`a874612fcb782711ac4777e3773b97fdbe81a3d5f94aec108eac587d8c1e0994`.
Evidence is under `build_check/ff6-vector-factory-20261211`.
The next replay begins at the first controllable scene in Maduin's memory.

#### December 21 Vector Autowalk handoff

The owner's log at 197181 starts Storyline Autowalk in Albrook map 129
at layer 2, cell 20,24. The route continues through Albrook map 125 and
the overworld. The 197202 arrival in Vector reaches its expected PointIn
at layer 1, cell 32,61. The incoming walker plans a leg toward the
Returner while the local Storyline guide independently requests the
guard-distraction route. The latter speaks a manual directions chunk.

The FFVI Storyline walker now offers a ready arrival to its current
objective before replanning. The handoff checks the same selected branch
and contact map, then retires the incoming walk before the local guide
captures the landing. Ordinary intermediate maps keep the incoming
walker. The local guide takes the original walking intent, and a manual
Storyline directions request speaks directions independently of the
Autowalk preference. Native choices keep their original controls.

The offline Storyline replay passed 449 checks over 539 production legs.
Both the reported Albrook start and the post-opera landing reach Vector
PointIn 1. The Imperial replay passed 129 assertions, including the
Returner interaction, the crate transfer, and the first playable factory
arrival. The owner and guide fixtures confirmed a single handoff after
native input readiness and separate manual and walking entry points.
Startup smoke passed. All 22 installed files matched the Defender-scanned
payload and all 28 protected file states were preserved. Defender reported
no detections. The exclusion query was unverified. Evidence is under
`build_check/ff6-vector-handoff-20261221`. Gameplay confirmation remains
open.

#### December 21 Vector approach announcement

The next owner log shows one Storyline handoff at 1555.625 and the local
Autowalk start at 1555.656. The authored approach immediately says
“Choose the first option.” Movement follows, with several replans before a
destination change at 1557.921. A later route starts at layer 1, cell 37,51,
inside Vector. No choice appeared during that portion of the route.

The first leg now uses the localized instruction to talk to the Returner.
The native prompt and answers belong to the dialogue and choice readers.
The guide has no answer cached for that approach. Script 401 on Map_20210
asks whether the party is ready after the Returner offers to distract the
guards. Choosing Yes sets local 1 and enables the crate interaction.

The Imperial replay passed 130 assertions. Routes from the entrance and the
owner's later position both reach the verified Returner interaction. The
accepted route continues through the crate and the first playable factory
arrival. The Storyline replay passed 449 checks over 539 production legs.
The guide runtime, native Autowalk and dialogue paging checks passed. Startup
smoke passed, all 22 installed FFVI files matched the Defender-scanned
payload, and all 28 protected file states were preserved. Defender reported
no detections. The exclusion query was unverified. Records are under
`build_check/ff6-vector-approach-20261221`. Gameplay confirmation remains open.

#### December 21 Named guide choices

The six-game audit found positional choice instructions in the FFV and FFVI
guides and in FFVI's choice and navigation readers. Wording now uses the
localized option labels from the extracted menu text for the relevant scripts.
The FFV Jachol chest and Sandworm prompts use the game's ordinary Yes answer.
In FFVI this covers the South Figaro sequences, letters, Rust Rid, Lethe
River, Serpent Trench, Sealed Gate, Darill's epitaph, the Floating Continent,
Ebot's Rock, the Dreamscape and the Yeti's cave.
Zozo's clock already used the displayed times.

At Vector, the existing native Select observer recognizes the Returner's
question by `E0373_00_143_a_03`. An active guide aimed at that Returner arms
one speech event. The choice reader says “Choose Yes” after both rows are
visible. Focus changes use ordinary choice speech. The field guide still
names the Returner on approach. At the palace, an early-exit guide request
speaks the actual displayed answer for the current soldier receipts.

Darill's four inscription choices remove each used entry. The authored
instruction therefore gives the original option labels in solution order.
The Floating Continent return prompt's native selection zero enters the
airship branch. Declining returns the
party to the ledge. The escape guidance names both of the game's wait
labels because that menu changes after the initial wait.

The 12-locale catalog check and all 14 offline production checks passed.
The Vector fixtures cover the exact prompt, inactive guidance and a choice
whose second row is still hidden. The FFV owner and model checks exercise the
Sandworm staging route and the encounter answer separately. Startup smoke
passed. Each installed copy in FFV and FFVI matched all 22 scanned payload
files and preserved 28 protected file states. Defender reported no detections.
The exclusion query was unverified. Evidence is under
`build_check/named-puzzle-choices-20261221`. Gameplay confirmation remains open.

#### December 21 Blackjack helm instructions

The Blackjack flight deck uses ordinary navigation. When a route needs the
airship to depart, the route stops at the helm and tells the player to interact.
The shared choice reader announces the choices when the player opens that menu.
The named-choice update had added a separate Take the wheel cue to the route.
The route now leaves the choice wording to the native menu. The helm continues
to lead to the actual saved position of the airship.

Offline checks exercised both owned-airship menus and the guest flight, native
choice speech and the existing Storyline routes. All passed. Startup smoke passed,
the 22 installed FFVI files matched the Defender-scanned payload, and all 28
protected file states were preserved. Defender reported no detections. The
exclusion query was unverified. Evidence is under
`build_check/blackjack-native-helm-20261221`. Gameplay confirmation remains open.

#### December 22 Vector dialogue and choice speech

The Returner's dialogue explains the decision. Storyline routes to the
Returner, and the normal dialogue and menu readers speak his question and
the highlighted response. The dedicated answer announcement was removed.
The native acceptance receipt still dispatches the onward leg to the crate.

### December 11 FFVI Maduin's memory

The mine-cart escape leads into a sequence with eight native progression
receipts, 196 through 203. The former Storyline sequence offered only
three of the contacts. The objective now follows the playable sequence
using the ordinary NPC approaches and the later village gate. The guard
conversation uses the two approaches that actually advance the scene.
Receipt 203 retires the sequence for saves that have already completed it.

The first production replay from the controllable arrival on map 156
reported that Madeline was unavailable. The initializers for maps 155,
156 and 160 stopped projecting when they encountered color effects.
Archived code for the two effects at FFVI RVAs 2BC3A0 and 2B2AD0 resolves
to the game's monochrome and color filter setters. These calls leave
actor selection to the following native branches. The state compiler
accepts the three exact source-fingerprinted calls and preserves the other
556 records and all existing geometry. The corrected replay reaches all
eight receipts from their preceding playable positions.

The final memory scene returns the player to the Blackjack's Upper
layer at (16,6). The replay reaches the flight control in two steps,
continues from the native guest-flight position (22,93), and reaches
Narshe through the south entrance. The guard's event takes the party to
the elder's house, where the native scene records 207. The cumulative
offline run passed 113 checks and 240 production route legs with zero
failures and zero worker-native calls. The shared Storyline check passed
131 ordered objectives, and the Imperial travel check passed 119
assertions. Smoke verified all 47 exports. Defender reported zero
detections across the 22 exact files, and the FFVI install verified
every payload hash and preserved 27 protected file states.
Installed DLL SHA-256
`561b23da99624f3d1f4e565484705b96b6c67361dcc7ba34d60458595a810b99`.
Evidence is under `build_check/ff6-esper-memory-20261211`. Continue
from the elder's house after the report in Narshe.

### December 12 FFVI Narshe departure and Sealed Gate approach

After the briefing, Storyline stalled in the elder's house. The
Observation Post and Narshe are on separate walking regions of the
World of Balance. Storyline now retains the Observation Post while
leaving through the elder's front door and the real south road. The
arrival receipt uses the world movement layer so the next route can
read the parked Blackjack. The replay boards the aircraft, reaches its
controls on the Upper deck, takes off, lands, and enters the post.

The first post scene writes 217 and removes its approach triggers.
Storyline now tracks that scene separately and advances to the native
cave entrance. The replay crosses the post, takes its east exit and
enters the cave at Ground (6,12). The indoor puzzle guide takes over
from that arrival. The production replay passed 115 checks and 249 legs
with zero failures and zero worker-native calls. The separate inner
cave replay verified 37 physical journeys and six continuations.
The guide runtime, native Autowalk input and shared Storyline checks
passed. Smoke verified 47 exports. Defender reported zero detections in
the 22 exact payload files, and the FFVI install matched all hashes and
preserved 27 protected file states. Installed DLL SHA-256
`cff1991e6f1fc3e33fd62703039b35899756340345f123edec946c56b1647b46`.
Evidence is under `build_check/ff6-sealed-gate-20261211`. Continue
from the native return after opening the Sealed Gate.

### December 12 FFVI grounded Blackjack and Imperial Palace

The replay leaves the cave through its shortcut and reaches the native
return scene at the Observation Post. That scene puts the party back
on the grounded Blackjack. The route stalled on the deck before the
cargo stairs. The native black-sky effect at RVA 28A4B0 changes the
background. The next native instruction loads the cabin entrance.
The focused initializer projection preserves that group selection.

The cargo door has two native world arrivals. Its original arrival is
available after the opera and before the factory is finished. The
crash-site arrival is available after returning from the Sealed Gate
and before finishing the Thamasa confrontation. The other verified
branches show a closed-door message and leave the party aboard.
Both arrivals retain their native guards. The bake preserves all
638 geometry and transport records.

The production replay takes the cabin stairs, exits at World Ground
(83,239), walks to Vector, and enters the Palace. It steps onto the
actual escort trigger at Upper (8,18). The earlier inferred approach
stopped one tile short. The Palace guide takes over at the actual
entrance. The cumulative run passed 127 checks and 270 production legs,
including the cargo door's open and closed variants, with zero failures
and zero worker-native calls. The existing Palace guide replay reaches
all 24 soldier contacts, the banquet scenes and the final reward.
Evidence is under `build_check/ff6-palace-20261212`.

### December 12 FFVI Albrook voyage and Thamasa arrival

The reward scene returns control at the Imperial Palace. The replay
leaves the Palace, reaches Leo at Albrook, and reaches the innkeeper
for the overnight scene. After that scene Leo is still the relevant
contact at the dock. Speaking to him boards the ship and writes native
receipt 265. Storyline now offers that contact before asking the player
to speak to Terra aboard the ship. The new objective uses all 12
supported languages.

The replay reaches both ship conversations and disembarks through the
native Crescent Island event. From the landing it enters Thamasa and
reaches Strago through his actual house entrance. The cumulative run
passed 134 checks and 288 production legs with zero failures and zero
worker-native calls. The Palace replay passed 36 assertions and 66 route
legs. Smoke verified 47 exports. Defender reported zero detections
across 22 exact payload files, and the FFVI install matched all hashes
and preserved 27 protected file states. Installed DLL SHA-256
`98a9fe6ce3a3e632f6812d88a5969e22a0f65a3b41a10850c2df7d7d6ab18169`.
Evidence is under `build_check/ff6-palace-20261212`. Continue from the
native town arrival after Strago's introduction.

### December 12 FFVI Burning House and Floating Continent handoffs

Storyline now reaches the Thamasa inn and the town contact that starts the
rescue. The native contact writes receipt 273 and brings the party into
the Burning House. That arrival hands off to the existing local guide.
Returning through Strago's house after the rescue uses the exact doorway
trigger for receipt 276. The approach to the Esper Cave likewise ends on
its native trigger before the local guide takes over.

The route after the cave reaches Kefka from General Leo's playable position.
The following scene leaves the party on the world map beside the relocated
Blackjack contact. Storyline first boards through that contact and waits for
the deck. The flight control then starts the native Floating Continent trip.
Completed rescue and flight receipts retire earlier objectives on old saves.

The campaign fixture follows 299 production route legs from the opening
through the Floating Continent arrival. It passes 143 checks with zero
failures and zero worker-native calls. The Burning House replay passes
12 legs and six native floor transfers. It waits for four moving flames
in controlled snapshots, replans after each legal one-tile movement,
and reaches the exact boss trigger. The Esper Cave passes 31 assertions
and 29 route legs. The Floating Continent guide passes 66 steps across
eight cases. These checks use the production router with owned snapshots.

The 79 embedded resources and all 47 smoke exports passed. Defender
reported zero detections across the 22 exact payload files. The installed
FFVI payload matches all 22 hashes and preserves 27 protected file states.
Installed DLL SHA-256 is
`db8ba3e593af59b82808828fabc72e5af9322e984d747f6db8971a7fc68c4660`.
Evidence is under `build_check/ff6-thamasa-20261212`. Continue through
Solitary Island, Figaro's relocation, Darill's Tomb and Kefka's Tower.

### December 12 FFVI Solitary Island and Figaro relocation

The production replay reaches Cid from Celes's first playable cabin
position and reaches the Nikeah pub from the final raft landing. The
prior Storyline tried to reach Setzer directly after Figaro surfaced.
Its basement exit also led to the World of Balance castle. The replay
followed that incorrect transition to the old world map and reproduced
the missing path. The eastern World of Ruin exit has no walking route
to Kohlingen. The castle's relocated exit reaches both town entrances.

Storyline now directs the player to the quartermaster's native Kohlingen
choice. The two World of Ruin basement doors lead to their real exterior
arrivals. All 202 exterior exit tiles follow native relocation receipt
337. The World of Ruin initializer's Veldt query selects music and sound.
The offline map projection skips that sound choice so it can read the
actual castle entrance positions. The native game still runs the query.

The replay re-enters the castle from the eastern desert, reaches the
quartermaster, follows the western exit to Setzer and continues through
the real Darill's Tomb entrance to the first sluice. All 153 checks and
321 production route legs pass with zero worker-native calls. The data
comparison preserves every room's collision, transportation and native
actors. The Gerad guide passes 52 assertions and 28 real continuations.
The normal build verifies 79 resources and all 47 smoke exports.
Defender reports zero detections across 22 exact files, and the FFVI
installation verifies those hashes and preserves 27 file states.
Installed DLL SHA-256 is
`aa64823c03321eb183c115e04d8a7e7a304bf75eadd2ad48c9bef580b421763b`.
Evidence is under `build_check/ff6-ruin-20261212`. Continue through the
tomb, the Falcon's first flight and Kefka's Tower.

### December 12 FFVI Darill's Tomb through Kefka's Tower

At Darill's Tomb, the previous route selected the sluice's optional
reset after the water was raised. It could also lead back through the
turtle room after Dullahan's defeat. Storyline now selects the real
second sluice, follows the raised-water passage and turtle to Dullahan,
and advances to the tomb's exit scene after victory. The optional
inscription puzzle remains available with Shift+G. In Setzer's memory,
Storyline hands off to the local guide until the Falcon is usable.

The replay follows the turtle's same-map landing and Dullahan's real
interaction stance. The post-victory route reaches the exact step trigger
in the boss room. The native first-flight trail's final position and
movement layer put the Falcon at Ruin world tile (67,188). The replay
flies 80 steps to the real Kefka's Tower landing tile at (137,198),
verifies the landing instruction and resumes from the native staging
room. At the three-party entrance, Storyline hands off to the local guide.
Kefka's victory receipt closes the objective.

The campaign replay passes 163 checks over 341 production route legs
with zero native calls from the worker. Scripted scenes, battles and
vehicle transfers use verified native receipts and ready positions in
the replay. These cases were exercised offline.

The separate tomb guide passes 28 objectives and 44 continuations. The
Tower guide replays 27 actions and 58 native transitions through the final
three-party switch. Shared Storyline and native Autowalk checks pass.
The canonical build verified 79 embedded resources and all 47 proxy
exports. Defender scanned all 22 exact payload files with zero detections
and unchanged hashes. The FFVI install verified those 22 files and kept
27 protected file states intact. The installed DLL SHA-256 is
`fa5feab80545ecbf3717265d999c1bb432b2f2d8a6fbf04c6eca3d0f9ba7003c`.
Receipts are under `build_check/ff6-falcon-20261212`.

### Queued December 10 branching Storyline

Work follows the current six-game Storyline audit. Initial scope is the
four tablet routes in FFV's Merged World, their prerequisites, and
character recruitment in FFVI's World of Ruin.

**Selection and directions.** Use the existing Storyline destination
keys on keyboard and controller to browse eligible unfinished branches.
Keep the current campaign objective as the initial selection and allow
manual selection of another branch whenever there is a choice. Give
each branch a stable identity independent of its immediate map contact.
Directions and Autowalk follow the selected branch to its next verified
action, including any reachable prerequisite. Re-evaluate that step
after native receipts, map and vehicle transitions, and save loading.
Derive branch choices on existing saves from native state. Restore the
player's selection when reloading the same save if it still supports that
branch.
When the selected branch completes or becomes unavailable, announce
that change and refresh the choices. Cancel superseded route work when
the player changes branches. Use known names or locations when they can
be spoken without a spoiler. Give an ordinal and total when generic
labels are needed. Use the existing Storyline spoilers setting for
full branch names and unrevealed prerequisites.

**Ordered implementation checkpoints**

1. **Inventory native progression in both games.** Use any native
   active-objective trackers. For scripted progress, record each branch's
   eligibility, next playable contact, prerequisites, completion receipt,
   and changes that disable or replace it. Capture conditional actor
   spawns, vehicle state, party requirements, and alternate recruitment
   states. Keep unknown prerequisites visible in the verification record.
   Build on the existing [FFV](../../src/core/field/storyline_ff5.inl)
   and [FFVI](../../src/core/field/storyline_ff6.inl) receipt readers.
2. **Connect selection to the existing router.** Extend the single
   objective and clue selection in [Storyline](../../src/core/field/entity_nav.cpp)
   to carry the chosen branch and resolve its active step from native
   state. Reuse the production Pathfinder, Autowalk, and existing
   local puzzle handoffs. Preserve the current behavior for linear
   chapters and optional clue conversations.
3. **Complete FFV's tablet branches.** Cover the Pyramid of Moore,
   Island Shrine, Great Sea Trench, and Istory Falls. Include Fork
   Tower and the Catapult upgrade wherever the native conditions
   make them prerequisites. Selecting an underwater tablet before
   the upgrade should route to the earliest verified reachable action
   that leads to it. Once the native entrances permit it, offer
   each underwater tablet independently. Keep the Rift available
   when its own native conditions are met.
4. **Complete FFVI's reunion branches.** Offer every eligible
   unfinished World of Ruin recruitment. Respect the Falcon, required
   items, earlier scenes, and recruited or active party members where
   the game checks them. A dependent reunion should lead to its first
   actionable prerequisite when the player can pursue it. Account
   for native choices that make a reunion unavailable on a save.
   Keep Kefka's Tower available when its own conditions are met.

**Acceptance.** Replay each branch from relevant saves through the
production Pathfinder and the normal Storyline directions and Autowalk
commands. Check the real approach, action and arrival at every handoff.
For FFV, test the gates before and after the Pyramid, Island Shrine,
Fork Tower, and the Catapult upgrade. Verify surface-to-seabed handoffs
and both orders of the underwater tablets if allowed by native state.
For FFVI, test before and after obtaining the Falcon, multiple legal
recruitment orders, and dependent or unavailable reunions. Verify each
finale with eligible optional branches still open. Check branch
switching mid-route, persistence across reload, removal on native
completion, and spoiler-safe speech. Compare linear chapters and
clues with the existing behavior. Close each game's branch coverage
after all in-scope routes and prerequisite paths pass.

#### December 12 branching checkpoint

FFV's Merged World initializer enables the Rift at native receipt 139.
Island Shrine receipt 142 enables Fork Tower. Fork Tower receipt 145
exposes the Catapult upgrade, and receipt 146 enables the diving craft.
The Great Sea Trench and Istory Falls check their own gargoyle and tablet
receipts. Great Sea Trench uses world 29 event 76 and vestibule 624. Istory
Falls uses world 29 event 75 and the cave through maps 620 and 475. Neither
entrance waits for the other tablet. The main campaign remains the initial
selection. Either underwater branch can follow the same reachable Shrine,
Fork Tower and Catapult prerequisites without losing its own identity.

The first production replay reached both underwater entrances out of order
and reached the Rift with the Shrine tablet unfinished. It reproduced two
missing returns when switching branches from inside the dungeons. The
Trench branch now starts from Istory's actual return warp, and the Rift
branch uses the actual exits on the way out of the Trench. The merged-world
replay and the existing post-Bal campaign check pass. Branch browsing uses
the existing destination keys and native localized names under Storyline
spoilers. Save identity, automatic continuation and the full runtime delivery
are still in progress.

| FFVI reunion | Native state and sources verified so far |
| --- | --- |
| Sabin | Tzen 201 quake and rescue entry, 433/434 child and actual return. Full scene commits 312. [Tzen rescue](TZEN_RESCUE_20261104.md). |
| Terra | Initial Mobliz sequence 316–320, then the Falcon-era hidden house 354–355 and full return 356. [Mobliz routes](MOBLIZ_PUZZLES_20261104.md). |
| Cyan | Lola, reply, pigeon, Rust Rid and the rusted door before the return from the summit commits 365. [Cyan and Mt. Zozo](CYAN_ZOZO_GUIDANCE_20261104.md). |
| Gau | The native battle join function writes 370 in the World of Ruin, separate from the earlier Dried Meat receipt 126. Ground (217,84) on world 2 is in encounter region 297 with Veldt terrain 32. The reunion needs an opening in the active party. |
| Shadow | Waiting on the Floating Continent must end with actual receipt 298. Native Veldt cave rescue then commits 372. The Coliseum chooses encounter 1021 for wager content 135 while 372 is set and 375 is clear. The cave chest is 491/9, treasure receipt 185. Coliseum result script 0750 joins Shadow and sets 375. [Rescue route](VELDT_CAVE_GUIDANCE_20261104.md). |
| Relm | Saving Shadow on the Floating Continent enables Owzer's Mansion directly. Otherwise rescue receipt 373 enables the native 0755 conversation with Thamasa's innkeeper on 305/46 after a real area exit and re-entry clears area-local 1. The full bookshelf scene after Owzer's battle joins Relm and sets 391. [Owzer's Mansion](OWZERS_MANSION_20261103.md). |
| Strago | Cultists' Tower's eight entrance contacts run the same 0776 reunion with active Relm. It sets 392 for either a free slot or reserve recruitment. [Cultists' Tower](CULTISTS_TOWER_20261103.md). |
| Mog and Umaro | The later Narshe mine contact 319/18 joins Mog at 393. The frozen esper and cave are separate prerequisites. The actual Umaro recruitment requires active Mog and commits 398. [Yeti's Cave](YETI_CAVE_20261104.md). |
| Gogo | Ground (237,50) on world 2 is in region 267, which selects set 454 with native Zone Eater encounter 336. The Zone Eater dungeon route ends on 507 with recruitment 410. [Zone Eater crossings](ZONE_EATER_CROSSINGS_20261103.md). |
| Locke | Native Phoenix Cave landing script 0792 uses the world 2 descent pads, then stages two parties on the Falcon and enters map 497. Native 0828 starts the final reunion in the cave and commits 408 after the complete Kohlingen return on map 262. [FFVI route evidence](FF6_STORY_NAVIGATION.md). |

The FFVI location tracker stores world map and area identifiers, vehicle and
GPS markers. No native active quest list was found. Branch state uses the native
scene receipts. FFV and FFVI expose `SaveSlotManager.CurrentSlotId`. The
mod reads it on the ready field owner for branch preferences. The native
game can publish a new slot on both saves and loads. Active Storyline route
ownership uses the native main-game lifetime.
Branch changes retire obsolete route work. Receipt and map changes recheck
the selected branch after field readiness. The slot reader and browse flow
have separate offline cases in the save and navigation speech checks.

The first FFVI replay reached Tzen, Mobliz, Maranda, the Veldt cave and
Jidoor from the Falcon's first world position. It recorded two rejected
Mog approaches and one rejected world route or landing assertion. The Narshe
mine initializer requires the earlier light-path receipt 68 before enabling
Mog's later contact. The first replay save omitted that earlier receipt.

**Owner stop checkpoint.** The replay now includes receipt 68. The current
FFVI offline report has 182 assertions and 364 production route legs. It
reaches Gau's and Gogo's encounter tiles on foot, and reaches the actual
Falcon pads for Phoenix Cave and Kefka's Tower with the landing instruction.
The three failed assertions share one unresolved route. From the Falcon's
first-flight position on world 2, the planner cannot reach Narshe's late
entrance for Mog, which is also the first prerequisite for Umaro. Native
Narshe 3 uses exit 201 to the ruined mine copy 637, then exit 3 to 318 and
exit 4 to 319/18. Explicitly staging those contacts still fails before
reaching the first one. Resume by proving the world landing and the actual
Narshe entry, then follow those mine transitions individually. The blocked
replay is retained in `build_check/ff6_storyline_route_report.txt` with its
limits in `build_check/ff6-branch-native-handoffs-job.json`.

The existing six-game linear Storyline replay passed. FFV's merged-world
regression replay passed all 242 route legs. The new save-slot, destination
browse and Autowalk input cases are authored and awaiting execution. A
production candidate was built earlier in this checkpoint, but it failed
the required FFVI route check and the source has since changed. Neither game
was redeployed. Finish the remaining branch replay cases and the final
delivery checks before installing. Leave the reported navigation, menu and
battle issues and the description work in their recorded order. The full
FFVI navigation audit still follows the existing queue.

#### December 12 Narshe recruitment routes

The completed FFVI campaign audit covers the main Storyline through Kefka and
the authored directional guides through the ending. The reunion routes are
additional optional Storyline destinations. This follow-up covers Mog and Umaro.

Mog and the prerequisite leg of Umaro's branch enter Narshe through the real
Falcon landing and town arrival. The western route takes the World of Ruin
mine copy and its actual room entrances to Mog's interaction. The branch
checks the game's join receipt before advancing. A later replay save carries
the main-story receipts that retire the opening patrols and moogle defense.

The northern mine initializer selects its World of Ruin exits before showing
the foreground scenery. Its projection used to discard those exits at the
scenery call. The source-pinned Narshe author now models that display-only
operation the same way as the reviewed town initializer. The late cave exits,
their native layers and arrival points carry the route across the northern
mine loop. From the western mine bridge, the route crosses Arvis's house
from its rear entrance to its front door, then follows the walkable street
to the northern trail. The cliff arrival hands off to the existing Yeti's
Cave guide for the frozen esper, jump, lower-cave interaction and recruitment.
[Pixel Remaster northern mine walkthrough](https://vorxu.com/final-fantasy-6-pixel-remaster/walkthrough/esper-world-and-narshe-cliffs)

The FFVI replay passed 186 assertions and 415 production route requests
with zero failures or worker-native calls. It reaches Mog's real interaction
with either branch selected, then reaches the cliff from the Falcon and from
Mog's post-conversation position. The Yeti's Cave replay passed 24 assertions.
The six Narshe door tests passed all 93 cases. The six-game Storyline,
save-slot, navigation speech and native Autowalk checks also passed. The data
comparison confirmed a single scenery projection change.

The build verified 79 embedded resources and the smoke test resolved all 47
exports. Defender reported zero detections across 22 exact candidate files.
The local account could not verify scanner exclusions and has no signing
certificate. The FFVI installation matched all payload hashes and preserved
27 recorded file states. Installed SHA-256
`45917ba3493e1f89a45ff8138c12f09f8c86ffa95f6e9f545abeb5f25a3d49b3`.
Local evidence is in `build_check/ff6-narshe-recruitment-20261212`. FFVI was
closed during installation. Gameplay confirmation remains open. Other queue
items and the wider destination audit retain their pickup order.

#### December 14 FFVI recruitment audit

The production replay passed 201 checks and 446 route legs with zero failures
or worker-native calls. It covers the opening through Kefka and the optional
reunion branches. The established local guides supply the verified inner
routes in Tzen, Mobliz, Zozo, the Yeti's Cave, Owzer's Mansion, Zone Eater's
Belly, Phoenix Cave, and Kefka's Tower. The Veldt cave replay supplies both
rescue continuations. Shadow's replay resumes from the rescue's native
Thamasa inn arrival with the Falcon parked nearby. It reaches the Ichigeki
chest and separately verifies the Coliseum wager interaction.

Relm's innkeeper requires a real departure and return after the rescue.
Storyline routes to the World of Ruin exterior, then to the innkeeper and
Owzer's Mansion. Cyan's letter branch verifies Lola's retry and the pigeon,
then reaches Zozo and hands off to the route through the rusted door and
up to the summit. Strago's contacts now use the existing copied active-party
scan to project the native Relm gate. The tower fixture verifies that the
same entry exposes the contact with active Relm and hides it with Relm in
reserve. No native script execution, new hook, or save write was added.

The Tzen, Mobliz, Cyan, Veldt cave, Owzer, Cultists' Tower, Yeti, Zone Eater,
multi-party, and FFVI model and owner checks passed. The wider ordinary
destination audit remains in its recorded queue. Gameplay confirmation of
the recruited-character routes and timing is open.

#### December 14 FFV tablet and prerequisite destinations

FFV's main Storyline follows the mandatory route to the Rift once the
airship is recovered. The Pyramid, rescue at the Guardian Tree, ship
boarding, Island Shrine, Fork Tower, Catapult rescue and upgrade, Great
Sea Trench, and Istory Falls each have separate selectable identities.
The ship's first boarding after the Guardian Tree opens the late choices.
Before the underwater entrances are usable, each branch routes through
the next required Shrine, Tower or Catapult action. Native Catapult
contact 292/12 starts both Cid's rescue and the upgrade. They share one
destination and finish only when the new craft returns to the surface.
The two underwater tablets can be visited in either order.

With spoilers off, the browse list announces Main storyline and numbered
branches. The numbers describe the current list. The saved selection
follows the branch's identity through a prerequisite or a renumbering.
With spoilers on, branch speech uses the destination names. The old saved
Rift selection restores the main Storyline. Completing a branch retires
it and refreshes the available choices.

The merged-world production replay passed 272 legs with zero unresolved
contacts or worker-native calls. It covers leaving the shrine for Fork
Tower, the Catapult approach, the two underwater orders, and reaching the
Rift with unfinished tablets. After the party split, switching to the
main Storyline still guides through the tower's required exit. The native
browse fixture passed both spoiler settings, save reload, branch
switching and completion speech.

## Galuf's World submarine return

December 7 priority fix. After the Barrier Tower escape, the surfaced
submarine was parked at world map 12, (125,153). The player was on the
western side of the river outside Castle Bal, Quelb, or Drakenvale. The
navigator tried to reach Ghido as an ordinary dungeon route and considered
unrelated trap branches. The vehicle planner tried to reach the submarine's
water tile as a destination.

The two Gil Cave entrances connect the banks on foot. From the north side
of Quelb, the route first crosses town and leaves by its south exit. Board
the submarine by walking north from (125,154). The Vehicle entry and
Storyline use the live vehicle position outdoors and its enabled saved
position from an interior. The player chooses Dive and Storyline picks up
the existing seabed approach.

The receipt 117 replay passed 46 production route requests with no
unresolved contacts, including the reported exterior positions, the native
arrivals inside Quelb, Castle Bal, and Drakenvale, the Vehicle entry and
directions, the cave crossing, boarding, and Dive. The receipt 118 regression
passed 13 requests. Neither replay made owner-only calls from its worker.

## Post-Ghido Storyline return

December 7 owner report. After the Guardian Branch scene, receipt 118
leads from Ghido's chamber (map 375) to the return pool. The installed
FFV log (session `369710640`, parts 0–1) records restored control at
370901.937, Storyline's route from (13,16) to the pool contact at
(12,33), and the B5 arrival on map 374 at 370917.515. From the actual
arrival at (8,12), Storyline repeatedly reports “No path” to the
submarine vestibule on map 618 at (7,10). See 370920.000, 370922.171
and 370929.750.

The return pool's editor arrival points to the dry side of B5. The native
continuation `sc_e_0258_1` instead restores control at (8,12), on the wet
side. The routing data now uses that position and models the one-way B5
Passage three steps north at (8,9). Native actor 6 runs `sc_e_0257`, which
restores control on the dry side at (8,6). The bake pins the departure,
swim, and Passage scripts to reviewed hashes. Their commands matched the
installed cave bundle. The decoded data delta is confined to these two
floors and preserves native objects, terrain, and all other route links.

The extended receipt-118 replay follows the pool prompt from the reported
post-scene position, crosses the Passage, walks through the B4 stairs and
remaining cave transfers, and reaches the submarine return interaction
from (7,9) in the vestibule. The old data reproduced “No path” from the
wet-side arrival. The corrected data passed 31 production route legs
with zero unresolved contacts, including separate wet-side and dry-side
starts and the existing Moore cases. The receipt-117 regression passed
46 legs with zero unresolved contacts. These runs use the production
pathfinder and model the verified native transitions offline. Gameplay
confirmation is pending.

### December 8 stone chamber return

The owner reloaded a B4 quicksave. Installed log session `435410687`,
part 0, shows the party at (6,22) on map 373. At `435541.796` the gated
route proof found a route only with gates removed. Storyline said “No
path to the next step” and browsing the submarine exit and beds said
“Story gated”. The cave genuinely has a closed door, with a reachable
stone operation that opens it.

The southwest B2 passage (map 370 actor 29) enters the chest chamber at
(11,6) and runs `sc_e_0252_9`. The native arrival puts the stone in the
southwest chest and closes the center door. The December 7 replay
carried the center-open state through this transfer and missed the reset.
The new replay applies both verified B2 passage resets before planning
from their destinations. It reproduces the B4 failure with the southwest
layout as well as the later failure reached from the pool. The replay
uses the logged quicksave position and the native puzzle script outcomes.

For exits toward the submarine after Ghido, Storyline and target
directions use the actual route to the stone chamber when the door
blocks the ordinary route. Inside, they give directions to the chest
holding the stone, then to the center chest once the party carries it.
The player confirms the native choices. The planner reads the resulting
state before routing through the opened center door. These steps also
apply to the browsing reachability readout. The approach runs on the
existing route worker using copied state and performs no native work.
The return uses the existing baked map geometry.

The focused replay passed 97 route legs for the return, including the
B4 start, both chest approaches and all six submarine exit, rest-room
and bed targets. The approach-to-Ghido regression passed 46 route legs.
Both ran with zero unresolved contacts and zero owner-only worker calls.
[Verified FFV installation](../SECURITY_AND_DISTRIBUTION.md#december-8-ffv-stone-chamber-return).

## Queued submarine autowalk handoffs

December 7 owner report on the installed FFV submarine route (`d78bdce`).
The earlier offline replay verified route geometry. This gameplay report
covers dispatch and continuation at three native handoffs.

1. **Walk-on boarding.** Autowalk did not board the surfaced submarine.
   The log announced “board the Submarine North” at `369859.500` and
   “On Submarine” at `369861.531`. Replay the final step from (125,154)
   to (125,153) on map 12 and confirm that Autowalk itself produces the
   mounted state before continuing.
2. **Automatic Dive.** Autowalk announced “Autowalk stopped, dive here”
   at `369863.750`. The installed route marks Dive as a manual boundary.
   Verify the native Dive action and its safe automatic handoff, then
   confirm that the party reaches map 18 aboard the same submarine.
3. **Auto interact after entering Ghido's Cave.** Autowalk reached the
   underwater entrance and the game loaded the submarine vestibule
   (map 618). The mod announced “Interact: Scene trigger” at `369878.640`
   and again at `369931.015`. The owner reports that Auto interact did
   not activate the scene. Verify which contact produced that prompt and
   exercise the actual forward Storyline handoff into map 369. Actor 63
   in the vestibule sends the party back to the submarine. Confirm that
   any automatic input is bound to the intended contact and that a
   step-on entrance is crossed through movement.

The installed game log records the arrivals and spoken prompts. Input
delivery remains unverified. Keep the work queued until the owner resumes
implementation.

### Queued December 8 Auto interact at route handoffs

When Autowalk and Auto interact are enabled, Autowalk should send the
game's native command at the verified handoff on its route. Cover
boarding, diving, surfacing, takeoff, landing, disembarking, and
interacting with the selected event or a required prerequisite. Apply
the same behavior to equivalent handoffs in the other games where those
actions are available. Walk-on boarding and step-on events use movement
onto the verified tile.

Verify the actual target and native action at the approach. For a
vehicle command, check the resulting travel mode. For an event, check
that the intended event starts. Confirm the new map or state is ready,
then continue to the same selected destination. Include the logged
submarine cases above, Dive and Surface on both FFV world pairs, and the
upgraded airship's takeoff. Replay these cases with Auto interact off
as well, so the route still gives the instruction and waits for the
player's command.

## Queued December 10 pathfinder lock after dungeon Teleport

The owner reports that pathfinder commands become unresponsive after
Teleport returns the party from a dungeon in FFV. Opening and closing
the menu restores them. In the installed FFV log, Teleport is announced
at `625256.000`. The map transition at `625261.687` records `AbilityMenu`
among its pre-clear flags. The owner opens the menu at `625267.906` and
closes it at `625268.500`. Pathfinder category speech resumes at
`625268.828`. An earlier Teleport has the same transition flag at
`625044.218`. These are replay anchors. The flag alone does not establish
which input gate remained closed.

On December 11, the installed FFV log recorded Teleport at `52277.687`,
the seabed map becoming ready with `AbilityMenu` active at `52283.109`,
and 33 destinations published at `52286.203`. The flag was still active
at the next map transition at `52307.390`. Opening and closing the main
menu cleared it, then Pathfinder accepted the next command at
`52313.453`. The FFV job and ability tracker owns this flag. It was
still closing the field input context after the new map was ready.

The map transition cleanup now calls FFV's existing job and ability
tracker reset when the player reaches the ready field on foot or in a
vehicle. The shared cleanup still clears the common Magic menu state.
`fade_ready_check` exercised that entry point for all six game IDs,
including ordinary menu return and preserving battle-owned state.
`transition_input_check` reproduced the blocked field context and
verified browse, directions, and Storyline keyboard dispatch after it
cleared, with both keyboard layouts. The native spell/item escape replay
in each installed game remains in the audit for gameplay confirmation.
The verified FFV payload was installed on December 11 with the combat
Autowalk resumption fix. Its DLL SHA-256 was
`f81dc9229a5f93c6a532d8b67d8f50ac8d5c41a25710e23c9bf7bec1bf17c27f`.

## Queued December 8 FFV cave submarine labels

The return-to-submarine interaction in Ghido's Cave Submarine (map 618,
actor 63 at (7,10)) appears as “Exit” under Objects. The installed FFV
log (session `442250953`, part 0) shows that entry from the cave at
`443211.171`. After the party reaches the vestibule, the log announces
“Interact: Scene trigger” at `443221.140` and “On Submarine” at
`443224.062`.

The undersea cave that leads to Catoblepas has the matching return
interaction on Cave Submarine (map 616, actor 63 at (7,10)). Check its
spoken label and category in the vestibule and from the connected cave.
The installed log confirms Ghido's case. It only shows the Catoblepas
route's ordinary inbound map exit from the seabed.

For both boarding contacts, use the localized label “Submarine” under
Vehicles, including when found from a connected floor. Verify that
directions still lead to the correct interaction and that using it
returns the party aboard the submarine. Keep the actual map entrances
and stairs in Map Exits.

## Queued destination-aware surfacing and landing

December 7 owner request. When the party is already aboard, plan toward
the selected destination before choosing where to surface or land. In FFV,
start with the submarine return toward Castle Bal or Quelb. For a submerged
submarine, verify the route to a legal surfacing point, the surface voyage
to a legal disembarkation shore, and the walk from that shore to the actual
entrance. Surfacing happens at the chosen position. The player must reach
it aboard the submarine and use the native command.

Prefer the reachable landfall with the shortest valid final walk. Use
vehicle travel to break ties. Apply the same priority to a legal landing
when already flying. When starting on foot, use the actual parked vehicle
and prove the boarding approach from its current position.

Before delivery, replay from an underwater position where the first legal
surfacing point leaves a longer walk, from an already surfaced submarine,
and from an airborne approach. Verify the landing masks, the last walking
leg, and the no-route result when the only candidate is on a disconnected
shore. Include the reported walk to a parked submarine as a regression.
The December 8 request below activates FFV submarine routing. The
aircraft landing work remains queued.

### Queued December 10 landing beside a selected vehicle

From the airborne airship, the owner selected the Black Chocobo on the
merged world map. The FFV log at `625482.015` shows a single flight phase
on map 19 from (111,102) to the Black Chocobo at (173,232). Autowalk
announced arrival at `625495.109` while the ship was still airborne. The
player found a landing spot manually and got off at `625506.406`. A
second route reached the Black Chocobo interaction at `625507.578`.

For vehicle destinations in all supported games, apply the native landing
rules at the end of the flying leg. Choose the closest reachable legal
landing tile that also has a walk to the target's real boarding approach.
Take account of the parked vehicle and other native landing blockers. Keep
the selected vehicle through landing and continue to the boarding stance.
Replay this logged FFV route and cases where a closer tile is blocked or
has no walking connection. Verify both manual guidance and Autowalk,
using the existing Auto interact setting for the actual commands.

### December 8 FFV submarine map links

The owner prioritized the submarine portion. In installed log session
`436955562`, part 0, the party returns from Ghido and surfaces at
(26,116) on Galuf's World. From there, requests for Drakenvale and
Surgate at `437561.093` and `437562.296` report “No path”. At
`437583.406` the same vehicle dives back to the same position and the
two native underwater entrances become available again.

The existing FFIII paired-world search now also supports FFV worlds
12/18 and 19/29. The Galuf pair uses craft 8 on both maps. The merged
pair uses sailing airship 18 above water and submarine 13 below.
Native `sc_submarine_up` establishes the surfaced merged craft and
`sc_submarine_down` owns the return to submerged travel. The merged
map has disconnected water areas. After the verified upgrade, the
route can use native takeoff to model 19, fly to a valid dive point,
land and dive. It publishes a usable leg at each transition and keeps
the original destination for the next request.

Legal depth changes require the deep-water surface tile, a legal
submarine tile underneath, and the native surfacing terrain. Routes
to land compare the valid final walks from reachable shores, using
travel to break ties. The World map inventory includes unlocked exits
on the paired map. The worker uses the existing copied state, route
blockers, and real scripted entrances. Dive, Surface, and Take off are
native confirmation points. The worker keeps native resource and input
ownership on the existing paths.

The production replay reproduced the logged failures on the installed
baseline. The corrected replay reached Drakenvale, Surgate, and Quelb
from the reported Moore surface and seabed positions, and exercised all
six underwater entrances, a real parked-craft approach, the merged
airship conversion, and the paired inventory rules. Twenty-six route
requests passed in 245.670 ms combined, with 35.557 ms peak worker
compute and zero owner-only calls. The installed gameplay log supplies
the original position and failure. The replay models subsequent native
transfer and confirmation points. Game frame and audio latency are
unmeasured.

### December 8 FFV Moore route and Dive continuation

Installed FFV log session `442250953`, part 1, reproduces two failures.
On the surfaced submarine at (112,102), browsing the Forest of Moore
marker at (56,121) reports a repeating trap at `443283.656`. Selecting
Moore village produces “Autowalk stopped, dive here” at `443298.062`.
The submarine arrives on the seabed at (77,89), but the directions key
reports “No entity selected” at `443303.687` and `443304.359`.

The active front entrance (surface map 12, actor 52, (35,116)) stands
across the walking approach from the Moore basin to the inner forest
marker (actor 201). When the branch is available after meeting Ghido,
the route uses the real front entrance and retains the selected marker
through the Dive and Surface legs. The native forest entrance supplies
the original arrival into map 377. The route still honors the entrance's
activation and the forest's own progression.

At a planned FFV Dive or Surface boundary, Autowalk releases movement and
keeps the destination and paired world crossing for native arrival.
Both world pairs use this behavior. An explicit stop while walking still
clears the route. The planner and Autowalk use the existing native
transition gates and input owners.

The installed build passed 38 production route requests. From the
logged position, the forest route dives at (76,88), surfaces at
(26,116), and walks to the active door. The village route uses the
logged dive point (77,89) and reaches the village door after surfacing.
The replay checks both arrivals against the production transition
handlers and verifies each retained destination. The input fixture
checks that Dive and Surface release movement and preserve the
selection in both world pairs. No gameplay or game-frame timing was
measured in these checks.

## Queued route-loop recovery

December 7 owner report. With Storyline selected outside Castle of Bal,
FFV twice announced “Trap route would repeat. Choose another route.” The
game log places the party on world map 12 at layer 1, `(85,176)`, one
step south of the castle entrance. Planning to map 375, `(13,23)`,
failed at `366566.109` and `366567.265`. The
[focused submarine correction](#galufs-world-submarine-return) covers this
route and retains the parked location as an offline regression.

Use this report to fix route-loop recovery in the shared navigator. Find
which crossing returns the planner to an equivalent state and verify the
actual walk, vehicle transfer, or prerequisite that advances the route.
Keep cycle detection as an internal safety guard. When it rejects one
branch, continue searching for a usable route to the same destination.
Account for changed game state when a return crossing is legitimate.
If progression genuinely blocks the destination, explain the verified
prerequisite and give directions to its next reachable interaction. Keep
the existing spoiler policy for any unrevealed details.

Remove the player-facing instruction to choose or find another route from
both the trap and ordinary transition loop fallbacks in `baked_nav.cpp`,
including their localized variants. A repeat flag belongs in diagnostics.
For unresolved planner failures, report that the navigator could not plan
the route. Reserve progression-gated readouts for evidence of a real gate.

Before deployment, replay the Bal departure and all intermediate transfers
through the production planner with the intended game data. Verify the
destination or its next actionable prerequisite, preservation of required
one-way traps, recovery when one candidate loops, and bounded termination
when every branch cycles. Exercise both directions and browse readouts for
Storyline and ordinary destinations through the shared code. Preserve the
existing audit pause and keep this item queued for pickup.

December 11 resume. The trap and ordinary transition guards report “No
safe route found” and retain both repeat flags in diagnostics. The trap,
transition, Bal, submarine, Istory Falls and Pyramid route checks pass.
They cover state changes and deliberate one-way drops. Keep the exact Bal
origin and destination from the report in the remaining route audit.

## Queued false warp prompts

Review the shared route readout during the navigation and Storyline audit.
Describe the verified interaction at the end of the current leg. Name the
destination for an ordinary walking exit. Say to examine the relevant
event or object for an examine interaction. Reserve warp wording for
actual warps and preserve the specific prompts for traps, currents and
other special traversal. A scripted transfer can implement an ordinary
doorway or an interaction. Its route-data type alone is insufficient to
choose the spoken action.

Start with FFV fleet session `98474187`, parts 1 and 2. The first three
routes have confirmed map arrivals. The manual case reaches the hatch
approach.

| Route or contact | Log evidence to replay |
| --- | --- |
| Above Deck to Below Deck, map 347 actor 24 to 349 | “Step on the warp” at 100754.109, followed by the normal Below Deck arrival at 100756.875. |
| Below Deck, map 349 actor 3 to 350 | “Step on the warp” at 100761.421, followed by the next room arrival at 100763.500. |
| Below Deck, map 350 actor 10 to 352 | “Step on the warp” at 100767.984, followed by the arrival at 100770.656. |
| Below Deck, map 352 at Ground 7,11 | “Examine the warp” at 100774.609 and 100853.843. The bake has two story-dependent examine links at the hatch. Verify the active event and label its interaction for each relevant state. |

The cross-floor action selection in `src/core/field/baked_nav.cpp` uses
warp wording for generic scripted links. Replay the fleet cases through
the production planner and verify the resulting browse labels, directions
and arrival instructions with their actual triggers and destinations.
Include true step-on and examine warps as regressions. Review the shared
classification on the other routes in the audit’s authorized scope.

## Pickup after the owner-requested pause

The verified FFII replay is checkpointed at `f20c420`. It reaches Cid
after the Cyclone and selects the Palamecia landing on receipt 76.
The December 10 [finale replay](#final-fantasy-ii-palamecia-and-the-ending)
continued from the actual airship award at world (148,58) and verified
the landing, pit, Leon's handoff, Jade Passage and the final Emperor.
The opening evidence is in `build_check/ff2-storyline-opening-20261203`.

After FFII, continue with FFIII, FFIV and FFVI in that order. FFV's
authorized audit starts at Castle Bal and the earlier destinations
remain outside that scope. FFV has the fleet fix and, as of December 4,
the spoiler-free Surgate barrel change at `1efa6be`. The owner kept
the rest of the audit and description queue paused.

Include [route-loop recovery](#queued-route-loop-recovery) and the
[false warp prompts](#queued-false-warp-prompts) when the navigation and
Storyline audit resumes.

Once the Storyline audit is complete, resume the held scene descriptions
and the missing speaker sprite descriptions across all six games. The
scene queue includes the fleet attack, the post-battle deck actions
and Gilgamesh’s actions in the victory scene. It continues to
[Xezat opening the Barrier Tower tunnel](VISUAL_DESCRIPTIONS_20261119.md#barrier-tower-tunnel-opening).
The next group is the
[Barrier Tower antenna sequence and unnamed voice](VISUAL_DESCRIPTIONS_20261119.md#barrier-tower-antenna-scenes).
Tie each action's narration to its verified animation start.
The post-Atomos description pass includes every continuation through the
first controllable sea-floor position and the linked submarine sequence.
The [Castle Exdeath Gilgamesh encounter](VISUAL_DESCRIPTIONS_20261119.md#queued-december-10-ffv-castle-exdeath-gilgamesh-scene)
also needs coverage from the actions before battle through the return of control.
The [Castle Exdeath victory continuation](VISUAL_DESCRIPTIONS_20261119.md#queued-december-10-ffv-after-the-castle-exdeath-victory)
needs coverage through the first controllable position in the merged world.

### Post–Barrier Tower prerequisite correction

The December 4 FFV log shows control restored on map 353 at `(10,15)`.
The direct NPC route planned to Galuf's baked position at `(10,19)`.
Its final walking tile is `(10,18)`, facing him from the north. The
Storyline target returned “Destination is no longer available” because it
selected the escape trigger before the conversation that enables it.
`sc_e_0115_11` commits receipt 115 and loads the sea-floor Galuf NPC,
entity 8 at `(10,20)`. His script `sc_e_0115_12` enables the escape event
group and sets ScenarioFlag2 138. Step event 16 on the row at `(10,16)`
then starts `sc_e_0116`. The event's baked walking tile is `(10,15)`.
The final continuation restores the party aboard
the submarine on map 18 at `(169,165)` and commits receipt 116. The old
offline route fixture started with the conversation flag already set.
The focused replay reproduced the inactive old target, walked three steps
to Galuf's interaction and three steps from that position to the enabled
escape trigger. The follow-on replay started at the native submarine
landing and verified the next destination. Ten production route checks
passed with zero unresolved contacts and zero owner-only calls on the
route worker. These checks ran offline against the FFV delivery map data.

### December 14 FFVI scenario selection

Storyline on the native scenario-selection map offers Locke, Banon and Terra, and Sabin as independent destinations. Their names are available with either spoiler setting because the player can already see the scenario choices. Each branch points to the actual scenario actor and uses its own completion receipt. Completed actors leave the active list. Unknown completion state does not grant access, and later reuse of the map does not bring back the scenario list. Outside the room, the game's chosen scenario owns Storyline progression.

December 14 delivery verified build `ed144d28db224742bedf069da85b80a68f8057fa5883778dd7db87e8069b7837` from source checkpoint `fa19e5d`. The 19 focused checks passed. The FFVI production replay covered 287 checks and 471 route legs, including the native scenario contacts in every completion order. The isolated host loaded the DLL and verified all 47 exports. Defender reported no detections for the 22 exact payload files and their hashes held. The optional Defender exclusion query returned access denied. The installed FFVI and FFV file hashes matched the scanned payload, with 27 protected file states verified per game. Gameplay audio remains unconfirmed. Local receipts are under `build_check/ffpr-accessibility-20261214`.

### December 22 returning from the Narshe cliffs

The owner's log records the correct Storyline contact at the Imperial
Observation Post while the party is on the cliff bridge. The prior planner
searched for the overseas goal before leaving Narshe. After a confirmed
crossing, the search encountered an already used edge and ruled out the
separate world-departure attempt. That produced “No safe route found” on maps
19, 327 and 326. Backslash started another route without the previous route's
history, and the same stop could recur at the next crossing.

For the native Observation Post objective after the Narshe meeting, the
planner uses the held destination and verified crossing history to prove
departure from the cliffs or mines. The overworld search begins from the
actual, observed overworld arrival. The legal transitions between different
levels of the North Trail remain available, and the repeat guard still rejects
a second use of the same directed crossing.

The Storyline fixture starts at the bridge where the owner requested Autowalk
and at the next cliff arrival. It replays the native handoffs with the
crossing history retained and checks the onward Observation Post contact.
Build, owner-log and route evidence are in `build_check/narshe-exits-20261222`.

The capped offline replay passed 452 checks and 566 legs. The two departure
replays preserved their crossing history through the mines and reached the
Observation Post contact. Planning from the tested cliffs and mine positions
took 8 to 16 ms per request in that fixture. Overworld and Blackjack legs were
outside the change. The fixture's elapsed time includes the enforced CPU cap
and cannot establish live frame or speech latency.

### December 22 airborne Blackjack from Narshe

The active objective after the Narshe meeting retains the Imperial Observation
Post through the helm and native takeoff. While the party is already airborne
on the World of Balance, the route now uses the active world entrance to the
required PointIn 1. The normal world movement planner supplies the flight,
landing and final foot approach. This avoids searching unrelated overworld
exits while proving the route to the known ingress. The planner tries the
bounded nearby landing search before the full search and checks the exit on
the world movement layer. The foot route still has to find and board the
parked ship when needed.

The production fixture starts at the owner's takeoff tile and a neighboring
tile. It uses the active Storyline objective and feeds each resulting flight
and walking step through the movement check. [First-edge failure and repair](AUTOWALK.md#december-22-ffvi-blackjack-flight-out-of-narshe).

The full capped replay passed 461 checks and 568 route legs. At the reported
takeoff tile, the capped fixture took 35 ms after the fix, down from 182 ms.
At the neighboring tile it took 49 ms, down from 147 ms. These measurements
include worker setup and scheduling and are above 25 ms. They do not establish
in-game response or frame cost. The fixture made zero native calls from the
route worker. The exact payload passed smoke and Defender checks and was
verified after installation in FFVI. Gameplay timing remains open.

### December 23 Blackjack cabins and the Imperial Observation Post

The player's log recorded “No path” for the main objective from the
Blackjack Boarding Room at Ground (7,10). Ordinary Pathfinder navigation
then reached the helm through the Lower Passage and Lounge. After takeoff,
Storyline flew and landed at the Observation Post. The log recorded the
second failure at the west arrival, Ground (6,17). Requests were sent to
the local Puzzle Guide, and no route was requested for the active event.

For the active Observation Post objective, an enabled helm now supplies the
walking route from inside the ship. Each leg retains the original event
and the actual door and arrival. The deck uses the existing saved-aircraft
flight proof and pauses for the helm interaction. The normal choice reader
announces Take the wheel. The ready overworld supplies the actual flight,
landing and foot approach.

At the Observation Post, Directions and Autowalk use the regular Storyline
route to the active scene. The campaign shared a stale Puzzle Guide handoff
for this ordinary story event. The same native party state that selects the
approach now supplies the spoken prerequisite for a missing Terra or a solo
party. Incomplete state is reported without guessing at a live route.

The focused build passed 469 FFVI Storyline assertions over 585 production
route legs, including complete routes from the logged Boarding Room and
Lounge positions and from the deck arrival. The direct post replay reached
the scene one step from the west entrance. The absent, solo and unknown
party cases returned the expected readouts. Imperial travel, the shared
Storyline checks and native Autowalk checks also passed.

In the capped offline replay, the interior walking and local post legs
took 0.67–1.15 ms per request. Helm proof took 38–109 ms and the following
airborne plans took 50–160 ms including fixture scheduling. The worker made
zero native calls. These figures do not measure in-game frame or speech
latency. The build took about 20 minutes under the shared resource limits.
The verified DLL is installed in FFVI. Gameplay confirmation is open.
[Player check](../TESTING.md#december-23-ffvi-imperial-observation-post) ·
[Payload verification](../SECURITY_AND_DISTRIBUTION.md#december-23-ffvi-imperial-observation-post).
