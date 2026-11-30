# Library ordinary-route fixture integration — source/focused Closed

## November 30 B1 one-way return approach and shelf actions

The owner's return-route log picked floor shelf 275/27 on the way to
the world-map exit. Two walk attempts left the party at (18,8) on the
ground floor. The ground face of the layer-switch tile at (18,9) is
closed from the north. The same tile on the upper floor is open, which
previously admitted the invalid approach into the route. The router
excludes that exact edge, and preserves the other directions and the
separate descent. The return replay uses the logged start and the
actual exterior world-map exit.

The 12 Backslash episodes and 18 geometry and native-operation checks
pass. The corrected return reaches the world-map exit through four
shelf actions. The independent Shift+G check passes all 525 episodes
and 6,977 native operations. Peak planning was 26.736 ms in the bounded
offline build fixture, with zero worker-native reads. The earlier
targeted replay peaked at 22.791 ms. These are worker timings.

The route also carries the asset for its required shelf action so
Autowalk can continue on the same floor. See the [native shelf action
handoff](AUTOWALK.md#november-30-library-bookshelf-continuation).

## November 30 continuing through B3 on arrival

The owner's FFV log shows the route to the save point passing through
the Library passage from map 280, then taking passage door 277/30 into
the B3 maze. On arrival at (4,10) on map 281, Backslash and Autowalk
reported a story gate to the original save point on map 282. The same
capture still gave a four-step route to the first floor-contact
bookshelf and treated the examined bookshelf as story-gated.

The live B3 check now keeps each recognized actor's captured position.
B3 shelf scripts change those actors' visibility while retaining their
poses. A pose disagreement in a book prop can no longer invalidate the
whole room. The worker retains observed collision as it considers shelf
changes and uses the real contact tile for a floor trigger or examination.
Unloaded B3 still uses the baked initializer, and requests capture the
actors again after arrival and after each action.

The regression starts at the logged B3 entry and also follows the same
passage door with the save point selected. It exercises a deliberately
displaced off-map book prop and requires the route to continue through
both shelves and the book encounter. A separate request reaches the
examined bookshelf identified in the log.

All 11 Backslash replays and 18 geometry and native-operation checks
pass. The Shift+G replay completes 525 episodes and 6,977 native
operations. The bounded offline worker peaked at 24.164 ms with zero
worker-native reads. The matching DLL contains 73 verified embedded
resources. Receipts are under `build_check/library-b3-20261130/`.

The isolated smoke test resolved all 47 exports. Defender reported no
threats for the 22 exact payload files. Windows denied the exclusions
query and the signing store had no code-signing certificate. The Steam
FFV install matched all 22 scanned files and preserved 23 protected file
states. The installed DLL SHA-256 is
`1991b675e4940d0365d6a015c079c0e84aa277bc86d45b6e0db5ca160a228be4`.
This build also delivers the first-visit routing verified below.
The subsequent owner's log gives the correct next B3 shelf at
681505.468 and reaches the save-room map by 681667.203. Its later
Autowalk stops are covered by the bookshelf continuation fix above.

## November 30 first-visit Backslash directions

Backslash now uses the Library shelf routing on the first visit and on
return visits. It continues to use the selected destination. Shift+G
guides the full puzzle, including its completion event. Backslash's
worker keeps actual story prerequisites in the physical route. It can
lead to Ifrit's book, the fire seal, or the Byblos battle when that step
is needed for the chosen destination. Operations end at the real
contact and continuation uses the next ready field snapshot.

The Ifrit and Byblos flags project their native actor changes. The fire
seal and Byblos each move the party, so the owned search uses the verified
native landing for its next leg. The live root still uses the captured
actors, positions and trigger power. The projected flags and positions
are confined to the existing cancellable worker search. The Shift+G
policy has its own independent replay.

The owner's latest gameplay log confirms the earlier post-Mid build took
the route from the exterior through the upper shelves to the first
encounter floor at 677266.859. This confirms the upper outward leg of the
earlier build. The first-visit scenario is verified in the native-shaped
replay.

The eight Backslash replays include a first visit to Ifrit, a return
before defeating Ifrit, a first-visit path to Mid through both battles
and the fire seal, and a route through the lower shelves before Mid.
The return replay leaves Ifrit undefeated. The original 18 geometry
and native-operation checks pass. The independent Shift+G check passes
525 complete episodes and 6,977 native operations. Maximum Backslash
planning time was 25.421 ms on the bounded offline worker, with zero
worker-native reads. This times planning on the worker outside the game.

The focused build verified 73 embedded resources, and the isolated smoke
test resolved all 47 exports. Defender reported no threats for the 22
exact payload files. Windows denied the exclusion query and the local
signing store had no code-signing certificate. The candidate DLL SHA-256
is `b0a97990dee7f02e80f0f44b6c41eeb468fc16c3f7f3650c6252cdb5a7b0a2bf`.
At verification, Steam FFV was open. Receipts for build, scan and local
delivery are under `build_check/library-first-visit-20261130/`.

## November 30 Backslash directions after Mid

The owner's FFV log at 674927.234 and 674931.234 reported `Story gated`
from B1 layer 1 tile (10,12) to the exit at (8,12). The same visit
reported a gate to the Ether chest, lower passages, and save point.
The active shelf positions can close these routes again after Mid,
regardless of the completed storyline.

Ordinary directions with a destination selected in the Library now use
the captured actors and the normal tile router to find the next shelf
or doorway. A shelf can require stepping onto a tile or examining a
bookcase. The directions end at that action and keep the original
destination selected. After the movement or interaction, Backslash
uses the newly observed layout. An occupied floor trigger can require
stepping off and back on. The [native trigger lifetime](ARRIVALS_TRIGGER_POWER_20261029.md#power-is-current-native-state)
explains when this contact rearms. The lower maze's book is reported
as a battle prerequisite when it blocks the selected route.

The worker compares the exact shelf effects and both scripted
return-door flag resets against the route geometry. The search
visits at most 192 layouts and arrival positions and respects normal
route cancellation. It uses the existing
navigation capture and introduces no native reads. The puzzle guide
continues to use its own authored goals.

Maps 276–281 and 283 have ordinary encounter sets in the FFV map
master. The verified scope is the Library exterior and its connected
interior maps after Mid. The native comparison data stays outside Git
under `../tools/ff5_library_20261101/`. The replay uses the Backslash
planner and applies interactions with that comparison data between
requests.

The four replays reach the B1 exit from the occupied shelf in the log,
the Ether chest from the exterior, the save point from the encounter
floor, and the B1 exit from the save point. Both scripted stair returns
work and the destination is retained after each prerequisite. Maximum
worker planning time was 5.166 ms in these throttled fixture replays,
with zero worker-native reads. This measures offline planning time.
The existing Shift+G check passes 525 complete episodes with 6,977
native operations. Live player confirmation remains pending.

The focused build verified 73 embedded resources. The isolated smoke
test loaded the build and resolved all 47 exports. Defender reported no
threats for the 22 exact payload files. Windows denied the exclusion
query and the local signing store had no code-signing certificate.
The Steam FFV installation matched all 22 scanned files and preserved
23 protected file states. The installed DLL SHA-256 is
`83efdee47bcc3bede29c75f04e874605aea13ecbfb362992f27e3eca58b7d600`.
Receipts and the previous FFV DLL hash are in
`build_check/library-backslash-20261130/`.

## November 2 fixture integration

The retained nine-witness test expected every destination to be directly
reachable from PointIn1 plus permanent story flags. Five expectations were
incompatible with the already-qualified native puzzle: unopened shelves block
the upper control20/Ifrit approach and lower maze16/book14. Permanent396/397
alone do not reproduce the current shelf visibility/layout. The same five
failures occurred with the former hidden-cover override;275/281 have no cover
records. This was not a demonstrated regression in the Damcyan wall correction.

The fixture preserves all nine static profiles. Four must still route normally;
five must explicitly return Story gated, rather than an arbitrary failure,
missing destination or NPC wait. It additionally requires every same target on
a physical journey connected to the genuine fresh275/PointIn1 entrance. It
reuses the existing external-native comparison graph and first-contact route
semantics, without using the production guide's choice table as its oracle.
Separately seeded retry states cannot satisfy these positive witnesses.

All18 checks pass. The fresh native journey reaches upper20 after5 operations,
Ifrit4 after11, fire seal17 after15, lower shelf31 after8, maze16/book14 after21
and Byblos7 after25. Native closure remains441 states/1000 edges/188 observations,
zero dead states, greedy failures or worker-native reads. Existing complete
production-guide evidence remains521 episodes/6946 operations/210 layouts/
240 regions/5431 cells; this fixture does not replace that coverage.

Only tools/ff5_library_route_check.cpp changes. Production guide/owner, bake,
collision, localization and native integration stay unchanged. The prior source,
five-failure report, current exact input/report hashes and resource receipt are
in build_check/library_witness_20261102/. Qualification117.838s/467316736B,
exit0/children drained under hard2GB/25%CPU/one compiler. This is a throttled
fixture timing, not game responsiveness or a comparable build-speed benchmark.
Native comparison programs remain outside Git. Canonical main release and
natural gameplay confirmation remain separate.
