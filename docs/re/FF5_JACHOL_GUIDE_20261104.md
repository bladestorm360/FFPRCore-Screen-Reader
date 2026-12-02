# Jachol Cave — source/focused/documentation Closed

## December 2 Castle Bal arrival and spoiler protection

After the return to Castle Bal, the owner's log placed the party in the throne
room at (14, 9). Storyline tried to solve Krile's interaction stance on the
outside upper layer and failed. The route now targets exterior arrival 7 at
the north patio. The interior path passes through Krile's room and the adjoining
passage. From the patio, the exterior's layer transition leads onto the roost
and the router uses Krile's live position for the final interaction. The lower
third-floor door opens onto a separate section of the exterior.

With Storyline spoilers off, the Castle Bal list filter omits the basement's
native Jachol contact (map 173, entity 9) and Jachol destinations. It applies to
all castle categories and audio markers. The original movement graph, the
ordinary castle stairs, and Jachol's own destination list remain available.
The opt-in setting reapplies the filter without changing the player's save.

The focused Storyline replay verified each handoff from the logged throne
position: 12 steps to Krile's room, 19 to the passage, 16 to the patio, and
six to an upper-layer stance beside Krile that avoids the drake's occupied
tiles. Navigation grouping passed with spoilers off and on. Smoke and
Defender passed for the 22-file payload. The local FFV install verified
all payload hashes and 138 protected file states. Evidence is under
`build_check/ff5-bal-roost-verified-20261202`. The owner's next play session reached Krile through the castle and started
her Storyline dialogue at 855971.921. The owner continued to Quelb after
the castle gate sequence.

## December 2 Storyline return to the Library

The owner requested the Library directions from the isolated first-world
landing at (84,176). The old route said `Requires vehicle` while the Black
Chocobo appeared beyond the barrier. The Library's receipt-58 objective now
uses the verified B2 and B1 return when an onward trip from (76,178) can
be proved. The onward check uses the Library's own foot-only world contact
and can board the observed Black Chocobo, fly, and land on suitable
terrain. An unreachable craft cannot trigger the cave detour. The
existing switch stances and native transitions carry the same objective
through the cave. The route still tries a direct trip first.

The focused replay passes 82 checks. It follows the east landing, B2
stair, B1 switch, and western world exit, then boards a Black Chocobo
parked on a verified west-side forest tile. With the bird absent, the
worker gives no cave return if it cannot prove onward access. The
original walk-on contact, flight and dismount rules remain in use.

## December 1 return from B2

The owner's log places the B2 wall climb at first-world PointIn 27,
cell (84,176). That landing has a north re-entry to B2. The recorded
B2 route to the staircase is 79 steps from (27,7) to (40,55), which
returns to B1 PointIn 2 at (29,15). B1's original world exit Event 4
was listed as Passage under Events. It matches two native destination
arcs selected by flag 125, so the former single-destination lookup
could not classify it as a map exit.

The native B1 return requires the lower wall switch 26 when the
crossover is closed. Its south interaction stance is (17,18). That
switch opens the path to switch 23, whose south stance is (13,10).
Switch 23 restores the entrance and removes its collision. From that
stance, one step west and one north enters the world-map exit at
(12,9). The first-world result uses PointIn 26 at (76,178), on the
other side of the terrain barrier. The merged-world branch uses
PointIn 31 instead. The source and cardinal routes are in the local
`tools/map_descriptions_20261201` owner log and map witnesses.

The physical exit category shows a single World Map exit. Route planning
uses the native guard to select the actual arrival. Route recovery checks the
ready-field controls and stops at the next verified manual interaction.
The first-world stranded return offers the cave only for the verified
west-side destinations. It proves onward access from the west landing
before sending the party back into B2. The existing navigation worker
owns the route and the game owns both switch interactions.

The capped route check passed all 66 assertions, including the logged
overworld landing, the return through B2, both switches and the west
world arrival. The scanner audit passed all 385 contextual records.
It verified the same exit label in the native and remote lists. Current
reports are `build_check/ff5_jachol_route_report.txt` and
`build_check/contextual_scanner_report.txt`. The owner requested immediate
FFV deployment. The focused production build reran both checks and verified
73 embedded resources. The offline smoke host verified all 47 exports.
Defender reported no threats in 22 exact payload files, with exclusion
query access unavailable and no local code-signing certificate. The
installer verified all deployed hashes and 138 protected file states
across the six games. FFV's installed DLL is
`94a19e9f7c24ee0586772297b7829ebf778e8caa99d9a8fec4e8e762b6341f71`.
The local evidence is `build_check/jachol-return-20261201/`. The user
confirms the route in gameplay.

On B1, select Exit to World Map from Map Exits and request directions.
At each switch, face north, operate it, and request directions again. On
the isolated world ledge, select Jachol or the Black Chocobo to receive
the return through B2 when that destination is reachable from the west.

## December 1 switch crash and timer ownership

The owner's installed log enters the first wall switch event on map 284
after normal Shift+G instructions. It ends during the event, before any
Jachol phase action or later field-ready state is logged. Windows reports
an execute-access violation. The installed session contains no timer
freeze toggle. The source delay to the first native phase setup matches
the elapsed time. The Windows report has no faulting instruction or
stack trace that can establish which native call failed.

The two Jachol and two Pyramid phase detours are removed. An active
guide watches one settled phase on Jachol B1 during flag 407, or on Pyramid
8F. Jachol reads the exact skull actor's visibility. Pyramid reads the
current area's first native value. A switch must change between samples at
most 250 milliseconds apart to certify its first second. At most one
sample is made per 100 milliseconds. The early end of the sample interval
sets the deadline. Unknown or blocked state invalidates freshness. Changes
retire the old preview and queue the existing ready-field refresh.

The owner removed timer freeze from FFPR Core. T reads active field
countdowns in FFIV–FFVI. FFV's Ctrl+T reads the displayed battle timer.
FFV's mod menu still uses the native menu-state admission rule. Both direct
`Timer.Update` calls are within the native manager. Trap callbacks,
cleanup and the interpreter's instant callbacks stay with the game.
[Pyramid details](FF5_PYRAMID_20261104.md#december-1-native-trap-and-timer-ownership).

The delivery checks ran the timer actions in FFIV–FFVI, the Jachol and
Pyramid owner and physical-route checks, the FFVI roof and story controller
checks, and shared modal input. All passed. The timer fixture exercised one
callback and one cleanup during normal play and a mod menu visit. The
smoke host resolved all 47 exports. Defender scanned 22 exact staged
files with no detections. FFIV, FFV and FFVI have DLL SHA-256
`ad25f1a763651396bfc184c20159417ae1b29b2913bc1b5d556582f13fc1bc1b`.
Installation preserved the 138 protected file states. Local receipts
are under `build_check/jachol-timer-20261201`. Gameplay confirmation of
the Jachol switch and Pyramid trap is pending.

The FFV remainder pass found a missing complete Jachol solution. This new leaf
retains the accepted six-game router and FFV guide owner. It adds a sixth owned
model variant,not a redesign of the five Closed FFV leaves. The finite scope is
the first wall controls,random skull,flagless chest-door,three actual treasure
receipts and the complete native climb out in both world stages. Estimate from
native-contract completion:20–35 minutes for model,physical journeys,owner and
localization checks;record substantive expansion rather than repeating a failed
approach unchanged. The broader347-identity FFV review remains active.

## Source and exact mechanic

[Factual provenance](ff5_jachol_native_20261104.json) pins14 complete scripts,
23 named actor facts,nine exact native functions,the matching GameAssembly/dump
and metadata fingerprints,and the eight-element switch array. All recovered
scripts and disassembly remain outside Git under sibling
tools/puzzle_audit_20261030/broader_audit_20261104/ff5_Jachol_Context.

Native first controls284/25 and26 set407 and clear408. The recurring native
mechanic has six hidden seconds and three visible seconds. SetSwitchJacholCave
selects one of actual graphic IDs9..16,records its one-based column in area1,
moves actual interactive Entity8 below that graphic,and shows it. Reset hides
Entity8. Both schedule their native continuations after the exact1/60-second
instant callback. The eight graphics are TileAnimation objects,not eight
interchangeable interactive controls. Entity8's bake home is off-map at-1,0;
the current native-object route snapshot owns its actual transform. No inferred
rectangle-to-transform Y offset is used as a production route goal.

0226_3 retires those native timers,clears407,sets408 and restores the real
chest-door control6. That flagless control's Yes/first choice hides itself and
physical door7. Initializer reload shows the door again,so408 alone cannot
substitute for its actual hidden receipt. The second-floor entry is285/Point2.
The real scripted chest uses435;the two ordinary chests use treasure105/106.
Released-prisoner169 changes the scripted chest's native result,not the guide's
receipt. Reward contents remain undisclosed. Opened counterpart12 is not a
second reward or another required step.

The final real wall control285/10 runs0227. Before125 it returns to world1/
Point27;after125 it returns to Bal basement173/Point1 through the full native
sc_map_20191_6_jump initializer. The guide arms completion only after the real
climb route succeeds,and waits for an actual departure from285 plus full native
readiness on the expected final map. A second-floor arrival or a chest alone
cannot finish this complete cave journey. There is no separate command-start
receipt for the climb:after all chests and its successful instruction,another
legitimate exit from285 to the same expected final map can also retire guidance.

## Ownership and controls

tools/author_ff5_jachol.py owns the exact ten targets and eight random columns.
games/ff5/jachol_model consumes copied Flags,player cell and at most one exact
hidden-control value. The existing FFV owner observes8 only during407,or6 only
after408. No native pointer,actor scan,flag write or script execution enters a
worker. Policy selection and actual routes remain on Navigation. Unknown
observations retire targets rather than treating a missing actor as completion.

Before the timed operation,the guide stages on an actual invariant floor cell.
Fresh native show/hide boundaries cancel stale work,previews and autowalk.
A new timed route is offered only during the first second of the three-second
phase,and only to a nearby selected column. The existing live-object routing
path supplies the physical pose. A late computation or publication is refused.
The guide waits for a newly observed visible switch when the current
phase is too old to guide safely. The player operates the switch manually.

The original November implementation used hooks at Current.SetSwitchJacholCave2C3E90 and
ResetSwitchJacholCave2C0180. Their post-original work stores only a scalar phase
and timestamp and schedules the accepted coalesced continuation. There is no
new observer on ordinary frames. Actual game/audible timing is not established
by capped offline fixtures;the cumulative25ms application-lag contract remains.

Shift+G requests/repeats current guidance;Ctrl+G cancels. Navigation owns this
route and its required chest-opening confirmation independently from Other.
Minimal remains the default,with the normal eligible map-entry availability
notice. Six new short instructions have all12 supported translations;existing
Operate/Open/Continue strings are reused. Extend only with exact primary
identities/native receipts and complete route/owner witnesses. Do not predict
random positions,turn a hidden actor into a completed step,or reopen old designs.

## Verification pending

The initial current-router check passes the entrance and eight moved-switch
poses. Its first build failed on incorrect fixture helper names;the corrected
test uses the existing fixture API and retains caller-owned bake bytes for its
whole lifetime. The next model-fixture build caught Windows' near macro in a
new local variable;the corrected name is nearby. Both failed receipts remain.
Full model/physical journeys,current native-owner cases,retained Pyramid/five
leaf checks,entry notices,source/resource preservation and canonical wiring
must pass before this finite leaf is marked Closed. No Main DLL,installation,
game launch or probe has occurred. Final combined audit/delivery stays active.

## Closed focused result,November4

The full50 model/physical-route assertions pass,including24 moved native pose
variants across eight random columns,all three real chest receipts,flagless
door and the final manual climb. Current native-owner172 and retained Pyramid/
five-leaf189 cases pass,with zero worker-native access. Actual Minimal entry
notices and independent toggles pass. Both exact initializer corrections pass
the current all-six state/router checks. The root failure was the old opaque
timer opcode discarding the complete initializer result;only the two exact
programs change. All terrain/native actors/masters/old recipes/catalogs/arrival
records and earlier decisions are preserved. Four new canonical producers
bring the guard to78;all four success/failure paths pass. Source1362 functional
occurrences/245 contextual closures and repository1668-file content check pass.
Six new instructions/all12 locales;108 global classifications.

The model first refused its own ten-target resource because its initial bound
was nine. This caught a data/consumer mismatch before any Main build. Corrected
full journeys then exposed the real Jachol opaque-timer projection defect;its
failed route report is retained before replaying the same source-matched binary
against only the two corrected programs. The final native-owner batch also
checks that ordinary chest choices retain their own cached first-option answer
without a skull-phase cue. An explanatory header comment changed after that
owner compile;functional source/behavior is unchanged and final combined build
remains required. Receipts enforce hard2GB/25%CPU/one worker and drained child
trees. Capped fixture times are not actual game/audible responsiveness evidence.

1471logical/1503physical reviewed;341FFV remain. No Main DLL,install,game launch
or probe. Full broader audit and combined delivery remain active. Exact source/
report/resource freeze:build_check/broader_audit_20261104/jachol_completion.json
and ff5_Jachol/inputs.json. Natural progression after final delivery should
confirm the fresh skull cue and both native exits;no early gameplay request.
