# Magitek Factory physical passages, November 4

The broader audit found missing native passage links in the Magitek Factory.
The production planner could not reach walkable Ground10,45 or the lower/upper
regions served by native controls. Eleven exact ladder/conveyor variants now
connect those regions. Ten crossings retain manual interaction; one conveyor
jump is automatic. Native collision grids, existing objects, other rooms,
initializer programs, arrival definitions and the19 story/five static guides
are preserved. Combined Main build/delivery and natural gameplay remain pending.

## Exact source and physical behavior

The factory/research cohort contains27 original identities across six rooms.
All physical identities resolve, and all six current source initializer programs
match the existing data. The new author accepts only seven hash-qualified native
scripts and nine physical controls on396/643/397. It follows their bounded
direction dispatch/player-puppet movements using the previously established
FFVI direction, MapRange and relative-layer contracts. Invalid/unsupported
operations fail; only actual walkable approach sides and final cells are emitted.
Native local1–3 writes are flap presentation receipts, executed by the game.
The mod neither executes the scripts nor writes those locals.

The source-qualified metadata adds eleven Warp/PointIn pairs,22 objects, confined
to Map_30521_1, Map_30521_11 and Map_30521_2. There are no geometry edits or removed
objects. The643 variant lacks controls46/31 and is not granted those operations.
The hidden passage1110's real continuation finishes at17,28 Ground, matching
existing397/PointIn11; it needs no arrival correction. Before185 the Shiva marker
only provides its native message/187; the later battle aftermath186 and animated
189/190 pickups keep their real native conditions. Research switch7 is the real
operation; action0/scriptless30 is its appearance counterpart. Cid's native
minecart/battle scene remains a scene rather than an invented ordinary exit.

These are individual physical passage/control or ordinary scene operations,
not a new ordered puzzle recipe. Existing directions provide the required
interaction and native passage continuation. Native vent frame regions and
three Kefka scene regions are not additional independent puzzle steps. Each of
the27 discoveries has an explicit source-qualified semantic disposition.

## Normal-direction continuation correction

Actual passage checks exposed a small integration bug in ordinary directions.
The crossing planner knew the control and exact native landing, but its caller
tried to rediscover the portal by testing which object contained the final
walking cell. Manual interaction ends beside an object, so the receipt was lost.
The strict puzzle-guide path already retained its exact receipt.

The existing worker now carries that same-floor manual planner receipt and
preserves it only when current map, next map and actual planned endpoint match.
It clears a superseded incoming trap receipt when choosing the new manual
operation. The established note_trap_start/record_map_arrival owner still requires
the operation to start and then reach its exact landing before completing it.
Names containing “trap” are legacy internal names, not a user-facing trap warning.
No new hook, native read, input action, pointer ownership, queue, wait or search
is introduced. The work adds bounded owned comparisons to the existing worker
result path. Native frame/audible responsiveness is not inferred from offline
fixture time.

## Ownership, extension and evidence

author_magitek_passages owns exact offline metadata; review_magitek_factory owns
the27 explicit dispositions. Existing baked routing and same-floor receipt
owners consume them. [The factual manifest](magitek_passages_native_20261104.json)
pins source scripts/contracts. Recovered source stays outside all Git trees in
the parent tools/puzzle_audit_20261030/broader_audit_20261104 factory archives.
Do not extend the native movement grammar or grant a missing control merely
because a room resembles another version; qualify the actual source/side first.

Actual current checks pass eleven arcs/eleven physical approaches/50 assertions
with zero wrong-owner calls. Native-start and exact-arrival tests reject premature
completion. The real source194 removal keeps the old ladder unavailable. The
all-six route consumer passes with105 manual arcs/84 directional variants. Trap
regression retains exact first legs, repeat protection and native arrival checks;
stale long-warning expectations are updated to the requested “Trap required.”
The route/arrival behavior is unchanged by that fixture-only text correction.

The before failures, failed helper/fixture assumptions and exact source/output/
resource identities are retained under build_check/broader_audit_20261104.
All work is Sol-only and capped at2GB aggregate/25%CPU/one worker. No game was
launched, controlled or probed; no Main DLL was installed. After final combined
delivery, natural factory progression should confirm the ladder/jump actions
and resumed directions. No early gameplay test is requested.

## December 11 first-floor platform and second-floor conveyor

The campaign replay from Vector exposed another first-floor crossing.
After the ladder, the player can board the lower platform with entity 42.
Its native movement ends at Ground (20,45) on the same floor. The author
pins the exact script and adds the matching manual passage and arrival.
The earlier eleven crossings remain covered. The new pair is the only
change to the factory object tables and collision and transport data match.

Upstairs, either native conveyor control can hide the four blocking
actors and start the belts. Storyline can route to the available control
as a prerequisite to the Kefka scene. The existing Autowalk action
receipt owns continuation after the interaction. The production replay
follows the belts east and reaches the real exit to the next section.
[Campaign checkpoint](STORYLINE_AUDIT_20261203.md#december-11-ffvi-vector-and-the-factory-conveyors).

## December 22 factory chest access and return routes

The first-visit log showed two false route failures. The western chest was
behind the moving hook and its pushback row. The upper southern balcony has
its own connection to B1. The route out of the eastern chest area uses the
southern moving platform and enters B1 at the native starting point.

The bake follows the native player scripts for those crossings, the crane,
the elevator and escalator, and the B1 duct return. The crane travels between
banks on a native loop. Each bank has a fixed boarding tile and a specific
landing after Confirm. The B1 west catwalk has two upper-plane diagonal steps
over the lower duct switches. Their upper landing stays on the catwalk, while the duct
switches keep their ordinary behavior underneath. The planned manual crossing
retains its exact receipt even when the first leg of a same-floor destination
leaves for another floor. Native control and the existing arrival checks own
every interaction and route resumption.

The revised bake preserves the native objects and collision and transport
grids throughout all 638 submaps. Changes to graph crossings and synthetic
arrivals are confined to the two Factory 1F variants and Factory B1. Earlier
story closures and the later 1F variant's removed passages still use native
state. The factory routes do not promote access to the separate research
facility or Imperial Palace treasure.

The production planner check reaches all 12 distinct chests from the logged
entrance and returns to the B1 entrance from each of their approaches. It also
reaches both reported problem chests from the logged upper ledge and exits
the southern chest pocket into B1 in the separate stuck-position replay.
There were 120 assertions and zero owner violations. Reproduce with
`build.bat --check magitek_transfer_check`. For the source extraction, run
`tools/author_magitek_passages.py --check` and `tools/bake_maps.py ff6 --check`
through the shared resource runner. See `build_check/magitek_transfer_report.txt`
and `build_check/vector-and-factory-20261222` for the offline evidence. Live
gameplay confirmation remains open.

## December 22 opened chest, crane category, and B1 stair approach

The installed build's log showed the same opened chest on 1F alternate
between a route through B1 and a false progression warning. An initial
correction modeled the sampled crane bank in the crossing graph. The
subsequent recurring-crane correction below replaces that assumption.
A collision-free trial through fixed factory machinery no longer produces
or filters a progression label within these two floors. Actual route
searches still check those solid objects. Vector and later facility routing
retain their own rules.

The log also recorded the party entering B1 normally, then remaining at
Lower (9,27) while Autowalk retried the west stairs. At that ascent, the
lower-plane destination has a closed east face. The upper catwalk's open
face had allowed the planner to choose the closed lower approach. The
shared edge check now tests the incoming plane at this particular ascent,
including when revalidating a route already in progress.

The crane keeps its native ID, movement, collision and manual interaction.
Local and cross-floor discovery present the exact factory crane as an
Interactive Object. The two bank crossings stay in the route graph and the
cross-floor list contains one entry for the physical crane.

The production route replay covers the opened chest from the reported
southern position with four crane poses, and the entire B1 stair recovery
from Lower (9,27) to the 1F chest. Both and the original twelve chest routes
and returns passed. Scanner checks use the real baked actor on both 1F map
variants. The existing bake is byte-identical. See the source, build, and
installation receipts under `build_check/vector-and-factory-followup-20261222`.

## December 22 B1 same-floor Autowalk replay

The next owner log showed the previous build repeatedly moving under the
west stairs while routing to B1 chest actor 30. The production planner
reproduced the 11-step route from Lower (9,27). Its first two inputs went
west to Lower (8,27) and east back to (9,27). The second input predicted
Upper. The real field settled at Lower (9,27), and the replan kept that same
route. The replay also reproduced the wrong layer step from Lower (8,27).

The shared step resolver now leaves lower-duct traffic below the GroundObject
stair switch at (9,27). The Ground foot at (10,28) and Upper stair at (9,27)
use the authored Upper diagonal faces in both directions. The corresponding
switches are actors 94 and 77. At the top and middle of the stair, the
lower duct switches cannot turn the solid Upper stair faces into shortcuts
off the catwalk. This models the stair alongside the ordinary lower-duct
exit to Ground. Exact source evidence is in the FFVI
Map_30521_2 collision/object extraction. The matching native movement check
resolves switch Z order through `FieldController.GetOnChangeLayerPosition`
before checking the candidate move against the field. Autowalk continues
to pass through that native check.

When a factory walking leg settles off its route, Autowalk drops the kept
leg before requesting one fresh route for the same destination. A repeated
displacement at that settled position stops the walk and speaks the existing
blocked message. The normal input owner releases the movement axis during
replanning.

The regression exercises both starts in the owner log, their full routes to
the same-floor chest, both directions at the diagonal stair foot, the prior
B1-to-1F replay, all 12 original chest approaches and their return routes.
The separate native-callback fixture supplies the observed Lower settle twice
and checks one fresh request followed by a single blocked announcement.
Source-matched results are under `build_check/magitek-routing-audit-20261222`.

## December 22 escalator and lift controls

The owner log confirms the B1 west chest and the return up the west stairs
to 1F after the stair fix. The next route stopped on Upper (10,52) and said
to interact with Escalator Down. Its control is on Upper (10,53). The two
1F field variants have the same escalator and 1F lift controls. The B1 lift
uses the same interaction behavior.

All five control instances have a zero action direction mask and are
walkable. In the matching FFVI build,
`InteractiveTargetObserver.IsAcceptActionDirection` passes the difference
between the player and control positions to
`FieldMapObjectDefault.IsAcceptActionDirection`. That method accepts a
zero displacement first and then tests directional bits for an adjacent
player. The three movement scripts have no facing branch. The Factory
passage author now simulates them from the control tile itself. The bake
marks the five specific controls, and the planner ends the approach on
their own tile. The player presses Confirm there. Native scripts still
move the player and own the final landing.

The return-route replay also caught an older mismatch in remote Factory
planning. Its projected obstacle list marked every scripted trip as a
walking boundary, including the lift on 1F when planning from B1. Remote
Factory floods now close only automatic transfers. Physical collision and
the actual Confirm position still govern each manual passage.

The owner log also records two speech submissions for the B1 vent at Ground
(49,48), 16 ms apart in the same speech generation. The first came from
Autowalk's passage instruction and the second from the visible native
interaction marker. See the disposal-room follow-up below for the current
interaction speech behavior.

The bake comparison and route, Autowalk and native cue evidence are under
`build_check/factory-controls-and-prompts-20261222`. The route fixture uses
the reported Upper approach, the native landing, the chest at (7,44), and
all five control instances. The cue fixture covers new and already queued
markers, a different contact, and a later reappearance. This was the original
speech fixture for the build before the disposal-room follow-up.

## December 22 Research Facility chest approach

The owner log identifies entry 13 in the cross-floor treasure list as the
unopened chest in Research Facility 1F, map 401, actor 6 at Ground (10,19).
The route from Factory 1F Ground (4,25) said “Story gated.” The same log
records opening all twelve chests on Factory 1F and B1. The Imperial Palace
treasure in the cross-floor list belongs to a different route.

The Facility chest uses treasure flag 131. Its arrival stair and its walking
approach work before the later laboratory encounter. From Factory 1F, the
route must first reach the B1 conveyor controls 42 or 43, follow the native
belt and jump, and use the moving platform to the disposal room. The three
B1 cutscene contacts share receipt 183. The script that enters the disposal
room lands at Ground (13,10).

The disposal room's east door has one approach tile. The initial encounter
and dialogue leave Shiva on that tile. After the encounter, the conversation
scripts replace the espers with magicite. Collecting the right-hand magicite
sets 190 and clears the east door, which leads through the stairs, map 400,
to Research Facility 1F. The left-hand pickup has its own flag and the
ordinary east-door route has no prerequisite on that flag.

Browse, directions and Autowalk use the same planner. The intermediate
contact or passage keeps the selected Facility chest and the native route
receipt. Loaded interactions use the observed actor position. The mod
leaves the encounter, dialogue, pickups and actual movement to the game.
The regression follows the logged position, the B1 arrival, the right-hand
pickup, and the native Research Facility arrival. Evidence is under
`build_check/research-facility-chest-20261222`.

## December 22 recurring crane boarding

The next owner log started the installed Research Facility fix and loaded the
same west platform at Ground (4,25). The research chest still announced
“Story gated.” Both B1 switch routes failed before the disposal-room check.
The earlier replay seeded the crane at the west dock. The graph admitted
each crossing only when the sampled crane position already matched its
dock. That rejected the first leg while the crane was in transit or on the
other side.

Both matched 1F initializers assign recurring movement route 378 to actor
52. The baked west and east contacts are (5,22) and (8,22). The player
stands at (4,22) facing east or at (9,22) facing west and boards as the
native crane arrives. The plan now uses those fixed stances, exact
directional crossing edges and native landing receipts. A sampled docked
pose can supply the normal automatic Confirm target. Native validation
still checks that target at dispatch. A moving or unsampled crane yields a
manual stop. The instruction gives the facing and tells the player to wait
until the crane reaches the near bank before pressing Confirm. All twelve
FFVI languages supply the instruction. The route keeps its selected
destination through that stop.

The regression follows the reported chest from the west platform with
both docked poses, both in-transit cells and an unavailable pose sample.
It checks the browse instruction and the crane handoff, then continues
through the native conveyor, disposal room and research stairs to the
chest. Evidence is under `build_check/factory-crane-cycle-20261222`.

The round-trip fixture starts east of the crane, follows the west-facing
boarding instruction, and checks the native landing and onward walk to
the west-platform chest. It then routes from the chest back across the
crane to the east approach. Both 1F variants cover a sample at either
dock, each in-transit cell, and an unavailable sample. The recorded
direction and the spoken wait instruction must agree at each bank.
Evidence is under `build_check/factory-crane-return-20261222`.

The owner’s normal play confirmed the eastbound leg on the installed build.
The log records the wait instruction, the native crane prompt, the
crossing, and the route continuing toward B1. Westbound validation
uses the offline route replay.

## December 22 disposal-room contacts and crystal return

The player collected Ifrit's crystal, used the contact at Ground (9,8),
and arrived in Factory B1. Map 398's actor 16 activates the hook above
it and takes the party to map 397 at Ground (17,28). The event catalog
now calls the contact Hook in the Objects list and native prompt. The
east door in the disposal room is the onward route to Research.

Map 398's actor 14 is the interactive contact for Shiva's post-battle
conversation. Its exact map, actor, native type and name identify it as
Shiva in the NPC list. It still uses the original interaction pose and
script. The animated crystal is a separate Object after the dialogue.
The two pickups use independent native receipts, 189 for Ifrit and 190
for Shiva. A selected uncollected crystal shares the conveyor and moving
platform approach already used by the Research Facility chest.

The log also shows Ifrit announced by both Autowalk and the native
interaction marker. The route phase now identifies a bare interaction cue
so Autowalk can queue its stop status and let the native marker speak.
Manual directions retain the interaction name. Boarding, movement and
timing instructions such as waiting for the crane still come from the route.
The marker no longer samples the matching route contact or frame.

The production route replay reaches either remaining crystal from the Hook's
exact B1 landing. It checks cross-floor browsing, the conveyor, the jump,
the moving platform and the final pickup. Native cue and discovery fixtures
check the Hook and Shiva labels. Actual play on the updated build is pending.

Recorded gameplay evidence and offline check reports are under
`build_check/factory-disposal-contacts-20261222`.
