# Gerad, the turtle crossing and Figaro Castle

## December 11 guide replay

The broader guide regression selected Cid on the World of Ruin map after
Gerad's inn conversation. The fixture entered Nikeah without the native
Solitary Island voyage receipt. The final raft scene sets receipt 306
before either Gerad route can begin. The replay now carries that receipt
and checks that the Cid guide still takes precedence while the voyage is
unfinished. The checked-in route data and production guide stay the same.

The default build now runs the whole Gerad replay. It passed 52 assertions
and 28 production continuations, from the pub through the turtle crossing,
engine room and surfacing. The Imperial Palace regression passed 36
assertions and 66 route legs. The build guard check passed with the new
route check included. Reports are in `build_check/queue_20261211`.

This finite broader-audit capability covers18 logical/18 physical discoveries:
nine remaining Figaro Castle identities, two later South Figaro Cave controls
and seven connected Nikeah identities. Eight early castle interactions and the
Nikeah dancer/information regions are ordinary native scenes. They retain their
actual soldier18/19, Kefka20, Locke21, Edgar15, greeting580 and information321
receipts; they do not inherit the later turtle or engine mechanics. Each exact
disposition is authored by `tools/review_gerad.py` from immutable discovery
identities and matching script fingerprints.

`data/ff6/puzzles.json` now has the twenty-second FFVI story guide,
`gerad_passage`. Shift+G resumes from current native progress. Its ordered
rules reuse the existing bounded story model and route worker, without a new
observer, native getter, input action or worker protocol. Minimal/Verbose and
the separate owner-requested map-entry availability notice remain shared.

| Stage | Actual producer and required behavior |
| --- | --- |
| Pub | Four real bandit actors3/2/1/4 on217 set322/323/324/325 in any order. The fourth conversation dispatches0657 and326; there is no invented fifth conversation. |
| Town | Native Nikeah initialization sets327. Initial Gerad actor1 starts route201203; arrival sets575. The second conversation swaps to actor72 and starts201204; arrival sets576. Current-town local1 separates waiting from a fresh interaction. A reload uses the actually visible actor variant. |
| Boarding | The stopped Gerad conversation sets328. Real dock region218/6 starts0662→world2/1→South Figaro246/2; the final callback sets329. Repeat captain218/5 instead requires329 and the **second** option. The cached choice repeat is scoped to this exact control and floor. |
| Inn | Actual Gerad222/11 sets330. The existing accepted ordinary conversation stays unchanged. The guide then allows the real walking-world connection to the later cave; interior stages retain strict event avoidance. |
| Siegfried | Cave452/6 sets331. Real449/9 enters448/1 with0667_1 while332 is unset. That scene sets332 and returns the player at native55,30/Ground, baked17,13, before the next request. Native PointIn arrival and the subsequent scene pose are distinct. |
| Turtle | Native332 assigns the accepted looping route306411 to448/16. The player approaches the real counter from the south or north bank, faces North or South respectively, and keeps interacting until the turtle occupies the center and the native crossing starts. |
| Castle | Fleeing Siegfried454/1 sets333; jail250/14 sets334. Gerad440/1 starts the actual Tentacles battle and its callback sets335. The staged duplicate440/25 is never selected. |
| Surface | Real249/6 starts0673→world2/8→249/1. Final0673_2 sets336. The existing controller waits for actual field readiness on the final castle before announcing completion; the intermediate world animation cannot finish the quest. |

The new guide can recover from saved intermediate receipts. Unknown required
flags stop ordered selection rather than falling through to a future operation.
It never obtains a receipt from proximity, assumes a moving actor has stopped,
activates an unopened passage or performs the native choices automatically.
The typed pub/follow/ferry/cave/castle journey uses54 registered map identities;
the underlying limits remain32 story guides,128 rules and32 alternative targets.

## Exact recurring crossing

Pre-change production-planner evidence is frozen in
`build_check/broader_audit_20261104/ff6_Figaro_Castle/before_route_report.txt`.
Across three real turtle poses and three start positions, no south-to-north
route existed. Ordinary turtle interaction worked only at its center pose.
This established a missing physical graph connection without reopening the
Closed patrol/counter observation design in
[NPC geometry](NPC_GEOMETRY_CONTEXT_20261029.md).

The physical turtle remains at its original scenery home in the bake. Two
derived manual arcs use only its source-pinned recurring center: native47,27,
baked9,10, Ground. Native counter rectangles at9,9 and9,11 give real stand
cells9,8 and9,12. Exact0668/0669 player-facing branches land at native47,25 or
47,29, baked9,8 or9,12. Side masks1 and4 prohibit the other approaches. No
water, collision cell, counter ID, footprint or layer is opened or invented.

`tools/author_gerad_crossings.py` pins the physical NPC identity, both native
facing/landing scripts, initializer and already accepted looping patrol asset.
`tools/bake_maps.py` marks only these reviewed derived arcs with bit20.
`baked_router.cpp::goals_for` then requires exactly one matching native NPC,
preserves its real footprint/layer/counter rules and applies the recurring pose
only to this manual interaction calculation. Ordinary NPC goals still use
their current captured pose. Missing/ambiguous/different-layer actors fail.
An exact arc-only332 predicate requires known availability; neither the turtle
NPC nor the door/control in front of a story gate becomes story gated.

`baked_nav.cpp` retains the structured arrival heading/manual action and says
**Face North/South and keep interacting until you cross.** Native interaction
owns the jump. The guide and autowalk stop at the bank for that manual action;
the game thread never waits for the moving turtle. No extra polling, hook,
scene scan, actor pointer transfer, input injection or speech deduplication is
introduced. Both new instructions have all12 translations.

## Evidence and limits

The factual source manifest `gerad_native_20261104.json` retains exact connected
script hashes,18 discovery identities, accepted turtle patrol fingerprint,
installed catalog/bundle hashes and native follow-route endpoints/flag facts.
Full game scripts and the two exact follow assets remain outside every Git tree
under the external puzzle-audit Gerad archives. No recovered implementation is
copied into project documents or original mod tools.

Actual model/planner qualification passes50 assertions and28 native
continuations, including both banks/all three patrol poses, actual interaction
pose restrictions, unknown/false332, wrong layer, four conversations, both
following waits, first/repeat ferries, world/cave/jail/engine/surfacing controls.
All556 physical story-guide identities resolve. The controller suite covers
the new repeat-ferry choice and the complete249→2→249 ready336 boundary.
All-six routing keeps its exact census with107 manual crossings and86 side
restrictions, plus the existing vehicle/exit/trap/state checks.

Preservation compares the pre-change21-guide snapshot against current data:
all638 rooms' terrain, dimensions, native objects, transport/master tables,
all old initializers and all21 older guides remain intact. Exactly two derived
arcs and their two derived landings are added on448, plus one arc-only332
guard. Source authorship, localization, semantic review and preservation are
canonical checks in `build.bat`.

Failed fixture attempts remain recorded: an ambiguous helper name prevented
compilation; a fixture dereferenced a nonexistent initializer record on an
ordinary unchanged floor; another compared the pre-scene PointIn with the
post-scene player pose. Corrected fixtures preserve the native area through
initializer-free rooms and apply the actual arrival continuation. Runtime fake
map registration and the older manual-arc census were updated for these exact
new controls/arcs. Production state ownership and old accepted designs were
not relaxed to satisfy those assertions.

Finite resource receipts and exact final source/report/executable identities
are recorded in `build_check/broader_audit_20261104/gerad_completion.json`.
Throttled fixture duration is not a game responsiveness or audible-latency
measurement. Full combined native build, smoke/security, guarded installation
and natural gameplay confirmation remain separate; no game was launched or
probed for this capability.

When progression naturally reaches this quest, check these operations first:
the two stopped Gerad conversations; the turtle from both banks with the
spoken facing; the engine-room return after Tentacles; final completion only
after the castle becomes playable. Report a missing interaction/route or an
early completion using the actual game log. No coordinates are requested.
