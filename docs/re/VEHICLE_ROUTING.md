# Vehicle goals, reasons and mounted filtering, October 22

December 1 FFV [airship choice and Ronka return](FF5_CATAPULT_20261101.md#december-1-airship-chooser-and-ronka-return)
reads the initial Fly higher or Land selection and reads actual highlight
changes. The terrain landing cue continues to follow the native field guide.

December 11 FFV merged-world chooser opens with “Take off selected.” or
“Dive selected.” Cursor movement reads “Take off” or “Dive” from the native
highlight. Both opening lines omit the extra key hint in all 12 languages.
The native-source fixture covers both opening selections and both directions
of cursor movement. The combined build and installation receipts are under
`build_check/ff5-flight-choice-20261211`. The FFV install also includes the
Trench inventory and Gogo guidance updates. It matched all 22 scanned files
and preserved seven saves and 27 protected file states. Its DLL SHA-256 is
`8d103a49bf86323ec7f96f1dc66d8c548796bfac6bb268b4c76aa59983b766c0`.

Later October29 human follow-up: [ordinary-flight preference](INVINCIBLE_PREFERENCE_20261029.md)
minimizes required Invincible mountain actions before distance, including landing
selection. The human confirmed Doga's Manor needs Nautilus through the winds;
that restriction is correct and unchanged. Installed FFIII0a511191 passed canonical/smoke/package/scan checks.

Current October29: [Invincible mountain crossing](INVINCIBLE_MOUNTAINS_20261029.md)
source/delivery Closed in FFIII ad0d80c1. Worker geometry matches native model10/11
cardinal1/2-mountain action, physical2/3-tile costs and real far-side legality.
Owned parked-provider/category/full-route checks publish Falgabard in Map Exits,
manual crossing/facing boundaries stop autowalk, then legal landing and entrance.
No new native capture/hook/input or bake terrain. Nautilus and other games retain
their capability boundary; original page/surface/vehicle-name/Duster fixes remain.

Current audit source after b2cacd6f delivery: [vehicle applicability ledger](MAP_AUDIT_FOLLOWUPS_20261028.md)
records a valid native Player1 skipping parked aircraft and unfiltered synthetic
entries depending on flight reachability. Actual provider/category host3→0;
existing Saronia/continent checks pass. New require_reachable policy preserves
strict vehicle-aware proof and one nearest physical unfiltered representative
with unknown distance. This later source is not yet deployed. Per-leg target-ID
and vehicle-hidden actor capture remain open, including automatic canoe order.

October28 explicit human follow-up: [Nautilus dive/underwater](NAUTILUS_ACCESS_20261028.md)
adds real native Can dive guidance and reviewed submarine-entry Map Exits. Ordinary
world doors now use the existing legal landing/final walking planner for every
manual vehicle, including Nautilus8/9; only verified mounted entry/pad/scene rules
retain aboard arrival. Doga's Manor and northern Saronia landing assertions pass.
Current map disables accessibility/story-gate pruning while preserving real
object presence and explicit physical grouping; selected directions still report
actual blockers. All-unlocked-vehicle capture/per-leg applicability remains an
open audit checkpoint, not declared fixed by these entry/filter corrections.

October28 human follow-up: [nearby destinations](LOCAL_GUIDANCE_20261028.md)
with a legal ground route retain walking within15-tile proximity; required
crossings and already-boarded movement keep their existing behavior.

[October25 chocobo/Owen follow-up](CHOCOBO_OWEN_20261025.md) preserves native
partial collision faces, restores Owen's adjacent on-foot entrance/filter, and
keeps chocobo riding to the closest equally short legal dismount approach.
Examined entrances sharing native exit tiles use their real interaction/facing
positions. Supported Boko/Magitek entry remains mounted; NPC/object interaction
and actual landing/Toad conditions remain native. Final combined build passes
all checks and is installed/hash-verified in all six games.

[October25 terminal-entry correction](TRANSITION_ROUTES_20261025.md) prevents
walking through a town entrance while approaching a parked vehicle. Selected
exits and mounted flight retain their native rules. Shared checks pass and the
exact scanned combined build is installed/hash-verified in all six games.

[October25 loading-context correction](LANDING_LOAD_20261025.md) keeps native
Show/Switch guidance, but construction/fade observations only seed the current
state. Shared readiness owns speech; initialization cannot replay at control return.

October25 [landing guidance producer follow-up](FF3_FEEDBACK_20261025.md)
observes native ShowLandingGuide as well as SwitchLandable in all six games.
A visible native guide owns Can land; stale movement-speech state cannot veto
it. This changes guidance only, preserving native terrain and route rules.

October24 [Leviathan sea-scene entry](LEVIATHAN_20261024.md) permits its reviewed
Ship entry without a fictional landing; ordinary native town rules remain.

## October23 live Ship follow-up

Later October23 deployment: the user lifted the FFII hold and requested deployment.
The [Castle Fynn/NPC build](CASTLE_FYNN_20261023.md) includes this correction and is
now hash-verified in all six games, including FFII. The earlier hold below is a
historical deployment record. Gameplay retest remains pending.

Implementation complete; canonical offline and isolated smoke checks pass.
FF1/III/IV/V/VI are installed and hash-verified. FFII deployment is explicitly
held by the user; its existing DLL/SDL remain unchanged. Gameplay is unconfirmed.

The latest FFII log (session1103039828, V0.9.5) records Canoe travel on
world map1, then Ship list failures at1103299.312 and1103300.921 and a
No path direction result at1103301.671. The last successful captured origin is
(83,90). The failed job takes0.021ms and has no search-result diagnostic.
The log does not record the rejected Ship coordinates, so its exact live target
cannot be replayed from this log. The old cell_of retained out-of-range local
transform cells even though the world graph already wraps. A copied live Ship
position can therefore produce empty goal cells before search and the reported
generic browse/direction failure. The new actual-source regression reproduces
that rejection, then verifies physically identical world copies reach the same
Ship using the legal Canoe/boarding route. Gameplay confirmation remains pending.

### Implementation and native evidence

field/baked_nav.cpp cell_of retains the native float tile conversion, validates
finite/integer-safe observations, then wraps world x/y by that bake's width and
height. This shared boundary serves cell_at, player origin, native obstacle and
parked-vehicle snapshots, route reuse and beacon tracking. Indoor out-of-bounds
coordinates remain out of bounds; oversized/NaN/infinite observations produce an
invalid cell instead of an unsafe cast or plausible destination. No native actor,
map grid, story flag or game-owned route state is changed.

route_to_goal now logs the copied target/map/kind/size/current transport when
goal discovery rejects before search. It runs on the existing Navigation worker,
including bounded asynchronous diagnostics, and adds no speech. The existing
boarding_route still obtains the exact Ship cell and a legal adjacent approach
using owned auto-use transport groups, then the WalkOn phase. Browse and explicit
directions consume the same plan; this is not an unconditional reachable label.
Live barriers, directional entry, hazards, traps, native landing and actual
ownership checks remain in force. There are no new controls, settings, output
keys or localization changes.

Matching FFII GameAssembly.dll static evidence confirms MapUtility's
CorrectionMapAreaRangeWidth RVA AA0B00 and CorrectionMapAreaRangeHeight AA0760
correct a position outside the map rectangle by its width/height. Native transport
visual offsets use FieldCharaEntity.SetOffsetUnit; these offsets do not justify
inventing a new route or vehicle location. Source-bearing disassembly and its
DLL/dump SHA256 provenance stay outside Git at
../tools/ship_route_20261023/native.txt and provenance.json. The bounded original
extractor/receipts are in ignored build_check/ship_route_20261023/.

Capture cadence, native-owner pointer checks and worker queue/cancellation remain
unchanged. Only copied coordinates cross the existing RouteSnapshot boundary.
Conversion adds a constant finite/range test and two world-only modulus operations;
it introduces no scan, loop, cache or native callback wait. Existing actual-source
worker affinity and cancellation tests remain mandatory. The placement in the
existing large planner file retains its shared coordinate boundary; splitting the
surrounding pipeline is unnecessary for this small correction.

### Verification and remaining player check

The scoped fixture uses real FFII terrain, a Canoe-only bank, a Ship-only water
tile and current native Canoe state. It checks five positive/negative world-copy
offsets, identical full directions and browse action, exact boat/WalkOn endpoint,
the old unwrapped-goal rejection, unchanged indoor bounds and invalid observations.
All-six parked-vehicle cases also check both world axes. Existing 103 boarded
world/transport cases, 582 exit candidates, gate/filter/trap/cancellation and
worker-affinity coverage run through the canonical build. These are owned offline
fixtures, not a reproduction of the missing live Ship coordinate or audible
latency. The initial expanded fixture exceeded the host stack (C00000FD); copied
state now lives on the heap in a separate fixture function. No stack limit was
increased. Final canonical build/smoke and deployment receipts follow here.

Canonical build passes all regressions, 7,182 native names with zero missing,
125 used/333 defined wiring names with zero undefined and 47 HID exports.
The smoke host forwards all 47 exports and exits normally. Five world-copy
Canoe-to-Ship cases, all-six parked world-copy checks and the retained 103 boarded
transport/582 exit cases pass. This run's broader fixture maximum route/filter
compute is 30.515/14.452ms; six-category preparation maximum is 2.881ms.
These are offline computation observations, not a comparable latency baseline,
native callback measurement or request-to-audible certification. The existing
request/capture/queue/compute/submit and data-age diagnostics remain available.

The attempted all-six deployment correctly refused the running FFII process;
the user then said “hold deploy to ffii for now. other games are fine”. The
other five DLLs match the tested build; FFII DLL/SDL bytes and timestamps still
match their pre-deployment recovery. All 144 protected Prism/OpenAL/settings/
waypoint files retain their bytes/timestamps across all six games. Recovery,
before/after manifests, reports and smoke log are in
build_check/ship_route_20261023/. The built DLL is 10,557,952 bytes, SHA256
ce462c5f92002e182661a9e899b7836c80856ebbc21eb252592d7cda12a708a0.

After the user lifts the FFII deployment hold and the fix is installed, when
convenient at the reported location, select Ship and request directions.
Expect usable directions and the boarding action; if already beside it, expect
the boarding direction. No replay or additional capture is required in advance.
No game was launched, controlled or probed. The published V0.9.5 asset is preserved.

## October22 correction and previous verification

Implementation complete; actual-source offline route checks pass. Gameplay retest
is pending, including the user's exact location, which was not supplied. Shared
behavior applies across all six games; native ownership, terrain and story gates
remain authoritative. [Current combined verification](../FIXES_2026_10_22.md).

## Ship/Canoe report and correction

The user saw Ship (Requires vehicle) while explicit directions said Requires Canoe,
even with the Canoe owned. Two independent defects were found in `field/baked_nav.cpp`:

- Browse RouteSnapshot copied ownership/groups and parked vehicles but omitted
  localized vehicle_names. Both request_browse_route and request_route now call
  native-owner capture_vehicle_names. Workers receive the same owned strings and
  vehicle records with game pointers removed. Genuine requirements use the same
  specific name in both descriptions and directions.
- The general transfer planner tried to ride and land after reaching a selected
  parked boat. Its water cell has no walking area for that last leg, falsely
  rejecting a valid approach with the owned Canoe. boarding_route now recognizes
  that exact selected Ship/submarine cell. It walks to a legal adjacent approach
  with owned auto-use groups, checks the native directional edge and blockers,
  then ends at the boat via the existing WalkOn boarding phase. It does not invent
  a walkable water tile or require a fictional disembarkation afterward.

A usable indirect route reports its specific action, such as board the Ship, rather
than claiming a missing vehicle. Trap warnings retain priority. Genuinely blocked
routes retain specific missing requirements; possession alone does not defeat map,
access, landing or scenario gates.

## Current map with vehicles hides mounted destinations, October 22

User report: while riding a Chocobo, Current map with vehicles hid destinations
that Current map showed; an earlier similar Ship issue was recalled. The exact
game/map was not separately specified.

Filter queries use TargetKind::Infer. On a riding grid, native transition inference
could yield an empty goal footprint even though the mount could cross the terrain;
explicit Transition already used the walking footprint. goals_for now retries an
empty inferred world goal using that footprint, with vehicle/type/landing values
cleared, then the existing mounted/landing flood decides actual reachability.
This changes goal discovery, not collision/vehicle ownership or transition rules.

## Bounds, lifetime and evidence

EntityCursor capture stays on the native owner under existing CaptureBudget slices.
Owned immutable snapshots go to the Navigation lane; no Unity/IL2CPP pointer is
usable by the worker. Route/browse owners and cancellation epochs retire obsolete
requests; publication validates the current target/map/pose/vehicle. Existing grid-
bounded flood arrays, iteration cancellation and overload rules are unchanged.
See [threading](THREADING.md), [autowalk](AUTOWALK.md) and [map state](MAP_STATE.md).

route_worker_check now constructs a real FF2 Canoe-only river approach to a Ship-only
water destination, verifies successful WalkOn at the exact boat cell and a matching
specific browse action. All-six mounted scenarios compare inferred and explicit
transition footprints. The broader retained fixture covers103 boarded world/transport
cases (85 have no eligible representative start/landing target),582 world exits and
parked-vehicle cancellation; these counts do not certify all gameplay locations.
Final timing observations and player retest are in the fix register/TESTING. No game
was launched, controlled or probed. Extend these paths through the same snapshot and
planner for both output consumers; do not add separate string-only requirement rules.

## October23 second live-identity correction

The earlier coordinate-only fix was insufficient: the latest log's selected Ship
had NPC collision layer-1, and a sprite origin can differ from its transportation
model. The [current combined follow-up](WORLD_EXIT_FOLLOWUP_20261023.md) binds
vehicle targets to that same captured model used by distant boarding routes. It
preserves transport identity in browse, directions, autowalk and beacon requests.
Known parked water tiles may supply a goal, with actual shore/boarding proof still
required. Missing models never become arbitrary coordinates. Current build is
deployed and hash-verified in all six games; gameplay confirmation remains pending.


## October24 shorter world-object routes

[Current vehicle comparison contract](OBJECT_VEHICLE_SHORTCUTS_20261024.md)
supersedes the old rule of trying parked vehicles only after walking fails.
Vehicle/map filter modes compare legal candidates for Objects and all ordinary
world destinations; current floor retains walking when available. Current mounts
land before ground interactions. Native vehicle-action pads retain their separate
contract. Exact target/model identity, native landing, cancellation and manual
special-flight controls remain unchanged.

The December 11 FFV log placed the party beside the parked airship near
Ghido's Cave. Selecting the faraway Black Chocobo reported a 409-step walk
because the direct boarding approach returned before the vehicle comparison.
The selected bird now uses the same shorter owned-vehicle comparison as
ordinary destinations before appending its exact Confirm. The airship must
land on a legal unoccupied tile connected to the boarding stance.

### December 11 Pathfinder after diving and entering the Walse dock

The owner log records the route to the Tower of Walse Submarine surviving
the dive to map 29 at 43749.687. The scan found five local and 41 remote
entities. Browsing and directions were silent when the keys kept starting
scans before the first category list could publish. At the Walse dock
(map 622), the scan found three local and 45 remote entities and the same
key/restart pattern recurred. The worker log records runs interrupted after
0.5 to 2.6 seconds. These are background durations, separate from the game
thread. A manual rescan followed by enough time for publication restored
browsing on the seabed. Route planning and the selected exit had already
worked after the dive.

The scanner now keeps its first category job in flight until it can publish.
While waiting, only the latest explicit Pathfinder key is retained. Native
map changes and state invalidations still retire obsolete jobs. The first
publication for a map records its row count and time in the game log, in
addition to the existing entity capture receipt. The scanner fixture holds
the worker and replays repeated browse and directions requests on both maps
and on the return to the seabed.

The December 11 FFV install passed the cold scanner replay, all-six Browse,
Autowalk and transition-input regressions, Pirates' Hideout landings,
55 submarine journey replays, 305 Istory Falls route legs and 479 FFV
Storyline route legs. The isolated smoke host resolved all 47 exports.
Defender reported no threats across 22 staged files and the installed
hashes matched. The guarded installer preserved all seven save files and
27 protected file states. The installed DLL SHA-256 is
`310fe97c42dab92e304a98e965f8bd32c9e44a157482228d5c52f59c79bd6647`.
The local proof is `build_check/ff5-istory-tablet-20261211/ff5-navigation-install`.
The fixture established publication and input progress offline. Live
latency and the subsequent gameplay results await player confirmation.

#### World Map refresh cost and the Walse doorway

With World map and Map Exit Filter selected, the installed diagnostic reported
84 ms collecting the merged seabed inventory, followed by 787 ms preparing
its grouped list. At the Walse dock, collection took 66 ms and the list took
2,158 ms. The repeated visit recorded 67 ms and 2,165 ms. The slow stages
are worker and publication elapsed time. The log shows one full cross-map
route search per grouped surface door, including repeated searches when there
was no arrival on that surface map in the ordinary travel graph.

The exit-distance request now reuses the absence of a surface arrival within
one FFV snapshot after both the normal search and the trap-enabled search
complete. Searches that reached the surface, were bounded out, or were
cancelled provide no reusable result. The native vehicle planner can still
surface, and explicit directions still calculate the selected journey.

World map had excluded the live actors in the dock as if it were an ordinary
indoor map the player had chosen to browse from afar. The Sunken Tower of
Walse now displays its local inventory during the visit and resumes World map
on the seabed. The saved filter is retained. Both native variants of the
dock's north doorway reach the same first tower floor. The bake marks the
existing transfer as a Map Exit. Its two game-owned arrival scripts still
start the timed section. The dock's Confirm control is Submarine in Vehicles.

In the resource-bounded offline replay, grouping on the merged seabed fell
from 714 ms to 271 ms. All 24 grouped surface distances matched independent
route requests. Grouping the dock's local list took less than 1 ms once its
rows were available, compared with more than two seconds for the former world
list in the owner log. These figures exclude live capture and speech. The
tower doorway was reached from both the native submarine arrival and the
tower return. The submarine fixture also passed 55 route requests. The tower
fixture passed 575 route legs and 257 owner tests. Browse and Autowalk checks
passed for the six games. The bounded check is
`ff5_submarine_journey_check.exe --inventory` and the local evidence is in
`build_check/ff5-underwater-inventory-20261211`.

The December 11 local FFV install matched all 22 scanned payload files. The
smoke host resolved all 47 exports and Defender reported no threats. The
installer preserved all seven saves and 27 protected file states. The
installed DLL SHA-256 is
`3590bd1ac77f157ab551ba7524f77e6438f49e6f7a2f0a3299a72d7142a56432`.
`walse-and-seabed-install` under the evidence directory holds the receipts.
Gameplay confirmation of the new list response remains with the owner.

#### FFV dungeon entry while World map is selected

The owner entered Phoenix Tower 1F at `52474.359`. The scanner correctly
collected five live entities for map 495 at `52474.421`. The saved World
map preference then hid the live entities and published 32 overworld exit
rows. Browsing next announced the entrance to Phoenix Tower 1F on the
World Map. Great Sea Trench and Sunken Tower of Walse exposed the same
filter behavior before the individual fixes above. The FFV surface and
seabed pairing expands the World map list. The scanner's interior policy
caused that list to be used inside the tower.

FFV now limits the World map inventory to maps marked as world maps in
the loaded bake. Towns, dungeons, and submarine docks use the existing
Current map inventory with live actors and connected local floors. The
saved filter stays selected and resumes on the surface and seabed. This
replaces the Walse and Trench map-ID exceptions in discovery.

The previous scanner failed 608 of 635 local map classifications with
the World map filter selected. The baseline also failed first browse on
both Phoenix Tower floors and in a previously visited cave. The replay
holds the same saved setting on entry, checks the first local browse,
then returns to the merged world surface and seabed. It includes the
Walse and Trench docks and the other three filter choices.

The updated scanner classified all 635 local bakes and six world bakes
correctly. The production pathfinder reached Phoenix Tower from the Black
Chocobo, then checked the first-floor return door and wall interaction
from the native arrival, and the upward stairs on the second floor.
The replay also passed 55 submarine route requests, 575 Sunken Walse
route legs, and 18 Trench puzzle legs. Browse routes passed across all
six games. These are offline results. The installed game has yet to be
played with this change.

The December 11 FFV install matched all 22 scanned payload files. The
isolated smoke host resolved all 47 exports and Defender reported no
threats. The installer preserved seven saves and 27 protected file
states. The installed DLL SHA-256 was
`f679c70a2d8f9ef154ffe1d8264d7b88debf1915fc9440bb9dda47a7ce14f409`.
The bounded build, baseline, and install receipts are under
`build_check/ff5-world-browse-scope-20261211`.


#### FFV Rift Airship and submarine dock controls

The first controllable Rift room uses a manual Airship return control
at map 606, actor 6, `(13,5)`. The owner followed its original approach
from `(13,4)` and heard “Exit” at `57436.437`. It now appears as Airship
in Vehicles on the current floor and from connected floors. The
interaction reader uses the same name. Confirm still follows the
native transfer to merged-world PointIn 27.

The Sunken Tower of Walse dock (622) and Great Sea Trench dock (624)
both use actor 63 at `(7,10)`. Their Submarine names and Vehicles
category are already defined for the live and connected-floor rows.
The interaction reader now announces Submarine for these controls too.
The controls return to seabed PointIn 43 and 44 respectively.

The scanner replay verified the names and Vehicles category for live
and connected-floor rows. Route and interaction checks passed for all
three controls. The December 11 FFV install matched the 22 scanned
files, resolved all 47 exports in the isolated smoke host, and
preserved seven saves and 27 protected file states. The installed DLL
SHA-256 was
`3e137b0d724a85465b9927153e151c4a5c985b2897b5c12aeb5acf505fbff8d2`.
The route, security, and install receipts are under
`build_check/ff5-rift-navigation-20261211`.

## October27 movement wording: scope ledger

Status: source checkpoint complete, Closed; final combined delivery pending.

User-scoped wording correction at `field/baked_nav.cpp::plan_browse_snapshot`: the pre-action movement phrase now comes from the captured current `RouteSnapshot.vehicle`, not the destination craft. Airships type3/8 say Fly; ships/submarines type2/6 say Sail; mounts and foot say Walk. Native type7 is game-specific: FFIV Hovercraft is a watercraft/Sail; FFV Wind Drake is a mount/Walk. Auto Content type5 uses Sail for I-III Canoe ID2; FFII Snowcraft ID5 remains Walk. Parked-vehicle boarding approaches remain Walk because the snapshot begins on foot. No geometry, timing, native observation, route phase or action changed.

Two mod-owned phrase keys, `Fly {0}, then {1}` and `Sail {0}, then {1}`, have all12 supported locale values with each placeholder once. Auto/manual language policy is unchanged; `tools/modtext_vehicle_wording.py` maintains the entries. Actual production browse assertions pass for airborne Enterprise before water landing and FFII ridden-Canoe distant-Ship browse before boarding. An earlier Walk expectation failed as expected and was updated. Full navigation and landing follow-ups pass. Canonical evidence:8287 names/0 missing;142 used/349 defined/0 undefined; `route_worker`0 failures; 47-export smoke pass. Earlier intermittent standalone `route_worker` 0xC00000FD is retained as a known fixture issue, not a universal stability claim. DLL11,037,696 bytes, SHA256 `9a4a87e3082b709a78a407035abc0f9b9e2d5f4c82d78e94fe03d5140bd6e8ab`. Localization, navigation, Enterprise and worker reports are in `build_check/vehicle_wording_20261027/`.

Fixed formatting is on the existing worker path; no additional hook, capture, native read or queue was added. Reported route-worker samples are offline computation only; native/frame/audio/request-to-audible cost remains unmeasured against the cumulative25ms application-lag blocker. October26 installed baseline/history above remains distinct. October27 candidate is uninstalled and gameplay-unconfirmed; no game launch/control/probe occurred. Wording source is Closed. Continue the explicitly authorized outward and return floating-continent transition work, then Temple of Water investigation; Libra/Study display audit remains separately queued. See [WORLD_EVENTS](WORLD_EVENTS_20261026.md) for the current scope ledger.
## November 24 FFIV hovercraft pickup and Adamant Grotto

The owner's log records the Enterprise boarding and successful carrying
state, followed by “Can lower hovercraft” at `160942.593`. Pickup had no
mod announcement. `TransportationEvent.IsLandingEvent` (RVA `3274A0`)
checks uncarried hovercraft ID 2 from hooked Enterprise ID 10. Its pickup
branch returns handled and displays the disabled ordinary landing guide
while leaving the caller's ordinary landing flag as received. In the
carried branch the same method sets that flag from the cargo's native
lowering test. The existing hook now treats these as two separate actions
and queues “Can pick up hovercraft” on entry into the first. Both cues
respect field readiness and use the same position and state as the game.

At Adamant Grotto the observed release is near `(227,127)` on surface map
1. The next instructions at `161008.187` direct the Enterprise one tile
north to land. During `OnStartLanding` (RVA `327D50`), a parked hovercraft
in the pickup area takes priority over parking the Enterprise. The native
duplicate-transportation check resolves the centered three-tile square
through `FieldController` RVAs `282490` and `282310`. Each axis includes
one tile on both sides of the craft, including diagonals.

The worker now parks the Enterprise outside that square and finds a valid
foot approach back to the hovercraft. Ground transition tiles are excluded
from cargo release. The Adamant Grotto replay uses the actual surface
contact `(224,123)` for map 117 and the observed release. It checks the
release, separate landing, foot approach and a positive hovercraft ride
to the island before the final entry. Directions and exit distance use
the same preparation. The pickup and landing checks remain native and
owner-thread only. The route change adds no new flood or game-thread work.

## November 13 FFIV hovercraft pickup and lowering

The FFIV log gives the attached hovercraft a bearing of 90.5 steps west
and routes to (128,128) from (216,117). After the native lowering sequence
it routes to the newly parked (214,118). The matching FFIV binary parents
the hovercraft to the Enterprise on pickup and restores its map parent
on lowering. The cargo transform's local origin was mistaken for a map
position. While attached, the entity row follows the carrier and says
“Carried by the Enterprise.” The route worker and beacon receive no
boardable target for the attached craft. After lowering, the real model
becomes a target at its live map-local position. FFIV's normal return to
field control requests a new snapshot on the relevant maps after Gimmick.

Native `Serial.FF4.Map.TransportationEvent.IsLandingEvent` at RVA 3274A0
has one matching body. For Enterprise-with-hook ID 10 carrying hovercraft
ID 2, it writes the result of the native hovercraft lowering check to the
boolean output. This is also the check the native confirmation path uses.
The mod forwards the original once, observes that result and announces
“Can lower hovercraft” on a new available edge during ready field control.
Ordinary airship landing keeps its own guide. The carry bit comes from the
ready SaveMapManager/SaveMapData instance, with no singleton construction,
native delegate invocation, or save writes by the mod. The two strings are
available in all 12 game languages.

Native trace and assembly provenance are in the external
`tools/ff4_underworld_20261112` archive. Offline checks cover native result
forwarding, the distinct cue, fade suppression, live attached/parked
positions and readiness-gated same-map refresh. In-game confirmation is
pending. With the hovercraft attached, move the Enterprise until the
lowering cue sounds. Lower it using the normal game control, then select
Hovercraft and request directions to its new position.

## November 15 FFIV Falcon and hovercraft routes

**Offline verified and installed.** **Current map with vehicles** includes
destinations reachable by relocating the hovercraft. Browse and directions
share the reachability rules and retain the selected destination through the
handoffs. The installed game's carry action belongs to the Enterprise with the hook.

1. Fly the Enterprise to the hovercraft and pick it up if it is parked elsewhere.
2. Carry it to a usable release tile and lower it onto the map. The party
   remains aboard the Enterprise after lowering.
3. Fly to a legal Enterprise landing with a walkable approach to the released
   hovercraft. Land and park the Enterprise separately, then walk to and board
   the hovercraft from the ground.
4. Use the hovercraft to reach the selected destination.

Later verification should cover an already carried hovercraft, a parked
hovercraft that needs relocation, and a release site with no usable Falcon
landing and walking approach. Routes must respect the carry unlock, native
release, landing and boarding rules, hovercraft terrain and any story gate.

The current FFIV Steam log records Falcon travel and filter selection at
262240.390–262260.375. The owner supplied the lowering and separate
boarding sequence. The November 13 Enterprise pickup and lowering evidence
above covers the related Enterprise behavior.

The installed transportation master binds the two Falcon variants to IDs 8
and 9 and the hooked Enterprise to ID 10. FFIV `IsCarryingHoverShip` at
RVA 327450, `IsLandingEvent` at 3274A0, `OnMoveFinished` at 327BF0, and
`OnStartLanding` at 327D50 all require ID 10 for cargo behavior. Their
native checks refer to the owned hovercraft model, ID 2. The lowering
branch uses `CanLandToWorldMap(int)` at 275C40, which checks other vehicle
occupancy, the appropriate collision rule, and the cargo's own landing
attribute table. The planner still needs to prove both that release and a
separate parking position with a legal foot approach. The trace is in the
external November 13 hovercraft archive cited above.

The Surface World planner uses the copied native cargo receipt and actual
vehicle poses. It checks the carrier's approach to the parked hovercraft,
hovercraft release terrain, a distinct carrier parking cell, the ground
approach from that cell, and the hovercraft's ride and final landing. The
parking search also supports release sites that require walking from a
landable area. A previously released hovercraft is preferred when it can
complete the journey. The reachable list evaluates those ground approaches
once per owned snapshot and the directions worker builds the exact legs.

Directions stop at a pickup or lowering action and retain the selected goal.
After the native action, a fresh snapshot supplies the actual flight mode and
cargo pose. A directions request then gives the next leg. The full plan
includes the separate Enterprise landing and the subsequent ground boarding
action. The game supplies the pickup and release controls. Both action
instructions are localized in all 12 languages. Autowalk uses the published
leg and stops at the manual action.

The production replay uses the surface entrance at (224,123). It verifies
the with-vehicles listing, complete attached and parked-cargo journeys,
starting on foot, retained destination through manual cargo actions,
separate parking, and walking to board the craft after release. It also
checks unavailable parking and the Falcon's independent vehicle identity.
The attached journey took 32 ms in the resource-capped offline fixture on
the navigation worker. Gameplay and end-to-end audible timing remain unmeasured.
[Delivery record](../SECURITY_AND_DISTRIBUTION.md#november-19-ffiv-hovercraft-journeys).

## November 15 FFIV airborne vehicle interaction loses selection

While flying the Falcon on the Overworld, the owner reported
that the selected Vehicle interaction event sometimes loses focus during
repeated directions requests. Using the destination select keys restores
the event. The owner noticed this around the “Planned landing is … in a
straight line” fallback. That association and behavior on other airships
still need verification.

The FFIV Steam log `ffpr_screen_reader.1.log` gives directions for the
selected Vehicle interaction event, followed by “30.5 steps Northwest in
a straight line” at 262792.968. At 262793.953 and 262794.656 it says “No
entity selected.” The next destination selection at 262795.328 restores the
event, and directions resume at 262795.687. The specific “Planned landing”
wording appears in earlier Castle Baron directions at 262215.906 and
262217.390. That route resumes detailed directions at 262218.359 without
a new selection.

Later acceptance is to retain the same vehicle interaction through repeated
directions requests while flying and through any landing fallback, so the
player can continue without reselecting it. Preserve explicit selection
changes and the handling of genuinely unavailable targets. See the existing
[target retention contract](TARGET_RETENTION_20261024.md#selection-ownership).

The surface map has distinct Falcon descent tiles at (112,198) and (112,200).
Native IDs 1072 and 1075 share script 357 and the same pad name. Before the
fix, regrouping by that name kept the first row in the new distance order.
That could drop the still-available selected tile before selection was
restored. The group now prioritizes a continued objective or exact selection,
including a recreated native row with the same identity and anchor. Unselected
groups keep their normal order. An unavailable tile remains unselected.

The focused filter replay exercises both logged coordinates. It verifies
selection through movement and native row recreation, and verifies that an
unavailable objective does not transfer selection. Installation is verified
in all six games. Gameplay confirmation remains pending.
[Delivery record](../SECURITY_AND_DISTRIBUTION.md#november-19-vehicle-destination-focus-and-ffiv-markers).

## Magnetic Cavern approach, November 24

The FFIV game log records the same surface entrance at (79,40) as “Story
gated” aboard the Falcon and “Requires vehicle” on foot. The cavern
entrance is an ordinary map transfer. Its approach is accessible through
the Black Chocobo's forest landing rules. The game identifies the nearby
source of flying Black Chocobos as Chocobo Village.

The route keeps the original cavern entrance selected and plans the
ordinary travel leg to Chocobo Village. In the village the next request
selects a reachable live mount NPC. Talking to that actor returns the
party to the surface aboard a Black Chocobo. Subsequent directions use
the actual ridden vehicle, a legal forest landing and the foot approach
to the cavern. The native mount interaction supplies vehicle ownership.
The exact cavern entrance uses its verified vehicle prerequisite to
explain a blocked approach.

## December 1 moving Black Chocobo directions

### Mounted FFV category and directions response

The owner's trace aboard Black Chocobo 5 on first-world cell (99,192)
records 416.725 to 470.935 ms from browse input to speech submission.
Queue time is below 0.5 ms and the speech SDK is below 1.3 ms. The worker
separately spends 207.380 ms on a cross-map search for North Mountain,
then proves a route on the current world map. The relevant original
samples are in `tools/map_descriptions_20261201/ff5-flight-browse-owner-log.txt`
outside the Git tree.

In FFV's inclusive map inventory, a ready flight view stays usable when
the party moves. Category selection and individual destination browsing
use existing rows and speak a new wrapped straight-line bearing. The
Black Chocobo and the airship share this behavior. The native transition
gate and the selected live identity still apply. Reachable-only filters
retain their route qualification. A browse bearing makes no reachability
claim. Explicit directions provide the route or its verified blocker.

The worker tries the ridden aircraft before a cross-map detour. For a
single ground contact, it checks at most four adjacent landing candidates
and runs one bounded flight search. The fast result must prove landing
permission and the exact final ground step. It accepts a route within one
tile's detour of the straight cardinal approach. Other approaches still use the full
landing and detour planner. Both FFV aircraft types can use the existing
moving-flight rebase and bearing readout. The native dismount input and
distinct landing terrain remain owned by the original vehicle route.

Focused speech and scanner checks exercise an already published world
inventory after movement, with no capture, reachability or browse route
queued for a selection. They cover Black Chocobo 5 and both ordinary FFV
airship types. The six-game route fixture preserves the real Istory
grassland landing at (36,40) in three steps. Its recorded-cell North
Mountain approach retains the same (226,40) landing and 232 steps in
59.752 ms, compared with 90.569 ms for the first landing optimization in
the same capped fixture. These are worker compute samples. The native
game's response after deployment awaits the owner's gameplay.

Four focused checks passed, including 75 Jachol route and 388 scanner
records. The smoke host verified 47 exports and 73 embedded resources
matched their inputs. Defender reported no threats in 22 staged files,
with the exclusion query unavailable. The normal FFV installer verified
the scanned file hashes and 138 protected file states across the six
games. The installed DLL hash is
`f3a339bb9fa5be581a969b8d1ebe1a7cbecd5156a4d140d1e57717df5a5af478`.
Build, scan and installation evidence is under
`build_check/ff5-flight-jachol-20261201/`.

The FFV log at 740403–740407 shows repeated worker plans for one
Backslash request. The Black Chocobo crossed a tile before each plan
returned. The owner rejected each old origin, requested a full new route,
and only spoke once movement paused. Each native capture in the logged
cluster took about 0.4–0.6 ms. The worker attempts took 123–179 ms
apiece, so retrying whole routes delayed speech across several attempts.

The already-ridden Black Chocobo uses the moving airship response on
same-world directions. FFV transportation 5 and FFIV transportation 7
both have native type 10 and forest dismount rules. A changed origin can
recompute the flight leg once toward the existing legal landing, using
the copied flight grid. A second origin change publishes a straight-line
bearing to that landing through the speech-only result. The exact foot
leg is retained for a settled response. A map or vehicle change retires
the result. Autowalk and other strict path consumers still require the
current tile. This fix adds no native hook, movement call or per-frame
job and changes no transportation permissions.

The owned flight fixture replays the FFV log's starting tile, diagonal
drift, wrapping and continued movement, and a dismount before publication.
Its initial request took 109.213 ms and its bounded flight adjustment
took 2.583 ms in the capped fake-owner run. The six-game route suite
passed with zero failures. The shared map name and navigation speech
checks, Crescent scene check and isolated smoke host passed. Defender
reported no threats on the 22 exact files for the combined FFV build.
Its DLL SHA-256 is
`6ea98e2d1637d0154abf310b5c2795bc82b48dbdac7539e9e58dd002df209f1d`.
The guarded installer found FFV running. This candidate includes the
Istory label and Crescent cue fixes. Audible and in-game timing remain
unverified.
## December 2 Confirm stances and occupied landing cells

After the Tycoon Meteorite exterior exit, the FFV owner heard `Interact:
Airship` at 835874.734, followed by directions to step south and board north.
The same-cell branch of the native Confirm input checks the active icon at
the player's position before performing its forward search. The six installed
controllers use that order. Confirm routes now prefer the captured vehicle's
tile if the player already occupies it or the walking route can reach it
safely. An established adjacent approach remains available for other terrain.
The action at the vehicle's tile has no facing direction. The directly selected
craft gives its boarding action at the end of the approach. The existing
walk-on ship and submarine cases and manual FFIII/FFVI airship decks keep
their own phase rules.

The native world landing check uses `IsDuplicateTransportationAll` to reject
overlap with another enabled same-map vehicle. The worker now compares
landing candidates with the captured positions of other parked models. It
does this for the fast adjacent landing, the full landing search, the
reachable-floor projection, and the post-Ronka event. Flight can still cross
the occupied cell. FFV also calls the native duplicate check before a positive
landing cue while the relevant flight context is ready. The current aircraft
identity is passed to the game's check.

The focused checks covered the same-cell Airship, a parked Wind Drake on the
preferred landing cell, the alternative legal landing and world entry, and
occupied/free native guide observations. The reports and installed hashes
are in `build_check/ffpr-walse-and-native-interactions-20261202`. No runtime
replay was required for these checks.
