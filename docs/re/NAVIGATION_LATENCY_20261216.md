# December 16 navigation latency

## Report and evidence

The current target is 25 ms from a navigation request to a usable answer, including capture, waiting, computation and publication. Game execution and audible onset are separate verification stages. The owner reported up to two seconds before movement in Figaro Castle and further delays after the prior queue isolation fix.

The owner's FFVI log recorded a 2,360 ms Figaro B1 request, including 2,290 ms waiting behind destination inventory. After queue isolation, the comparable Figaro calculations still took 40–75 ms in several requests, with total times of 67–117 ms. At the Zozo weapon shop, the first category and destination submission took 575 ms. The cold map projection took 119 ms across frames, the view took another 337 ms to publish, and the selected chest ran its own gate proof. Warm category changes took 33 ms for nearby targets and 100–125 ms for the chest. At the same pose, further keys started exit group calculations of roughly 201–295 ms each. These figures come from the live log before this implementation and include the game's dispatch cadence where the end-to-end event records it.

## Why the shared planner could stall in FFVI

`CMakeLists.txt` links one `ffpr_core` into the DLL used by all six titles. Its `baked_router.cpp` searches tiles and its `baked_nav.cpp` plans between rooms. Each game supplies its own collision, exits, live actors and progression facts. Shared code also handles some mechanics specific to one title, such as Figaro's relocated world exit.

The repetition came from how the shared destination list asked for routes. With exit grouping on, it compared sibling exits to keep the closest usable copy. Browsing requested a fresh inventory even when the player stood still. That work used `find_across` separately for each remote exit, with further proofs where a wandering NPC or trap could change the result. The calls started from the same captured position and kept searching the same floors. Zozo exposed the cost with its 18 connected floors. Figaro's worst input sat behind an inventory job, and the Storyline planner then explored the next part of the world before it had sent the player out of the castle. The shared exit-group work is visible in the October 30 FFIII follow-up `5f1cc7c`. The evidence establishes the repeated work and its cost, with the first build that exposed the FFVI slowdown still undated.

The next owner log records Zozo objects and the Inn chest reaching speech submission in about 17–18 ms in several inputs. A blocked Weapon Shop Ruffian still spent 54 ms in a separate local-target route proof and reached submission in 67 ms. The general 25 ms target remains open outside the verified cases.

## Implementation

- `baked_nav.cpp` shares indoor FFVI floods, exact exit distances and verified first contacts within one owned calculation. The same gate and NPC policies retain separate cache entries. Cache entries hold immutable bake references and copied observations and have a 4 MiB distance-storage limit. Ordinary grouped destinations keep the existing nearest-usable order and event, trap and return rules.
- `entity_filter.cpp` computes route distances only where they can change a grouping or world reachability decision. `entity_scanner.cpp` retains a queued map-entry scan through a temporarily unready native field and guards its original map and game session. The first bounded capture and publication slices can run when their inputs are ready, without scheduling an empty extra frame first.
- The relocated Figaro Storyline leg proves the castle departure using the current castle state. Both active western exits lead to the same Kohlingen arrival. The next plan uses the world state at that arrival. `floating_connections.inl` conservatively proves which on-foot world returns cannot improve a route, retaining possible alternative land pockets and every interior that might contain the selected goal.
- The immutable bake indexes native layer switches in original order. Unweighted floods avoid repeating collision work for tiles already reached at their shortest distance. Weighted floods retain their relaxation policy.
- Long world routes reuse legal cardinal edges across arrival headings. The reverse distance calculation skips tiles it has already reached at their shortest distance. This keeps directional collision, turn costs and native transition rules in the same search.
- FFVI ships and airships try the existing legal approach and landing before searching for an indirect dungeon return. A failed direct approach still uses the ordinary fallback.
- Browse starts its first bounded capture on the input. Explicit cross-map routes resolve the exit name when their finished result reaches the native owner. That publication records the added owner-side formatting time alongside capture time. Slow browse timing is logged from input through publication for all games.

## Verification

The FFVI replay uses the actual map bake and scenario records. Its `--latency` case enforces exact agreement with the original 25 Zozo exit distances and the three affected Figaro-to-Zozo first legs. Report worker wall time separately from native-frame and screen reader delivery time. This replay uses copied fixture observations and runs under the shared Windows resource limits. It cannot establish the time to audible speech or the next native movement update.

| Replayed calculation | Original | Revised |
| --- | ---: | ---: |
| Zozo grouped exits, 25 distance probes | 235.5–240.6 ms | 12.8–19.8 ms |
| Figaro B1 to Zozo, next map 22, five steps | 44.0 ms | 2.1 ms |
| Figaro exterior to Zozo, next map 1, three steps | 47.8 ms | 1.3 ms |
| Kohlingen world map to Zozo, next map 383, 177 steps | 45.8 ms | 10.1 ms |

The final replay also browsed the Zozo Inn chest identified by the log. Its projected gate proof took 9.7 ms and returned “Story gated.” The scanner fixture held the first map scan through nine simulated native readiness gaps. It checked that each scan waited without accessing field data or starting a worker, then published the initial list and answered only the newest pending key.

The world grid benchmark found additional slow FFVI routes before the final world search change. The World of Balance case fell from 56.1 to 12.7 ms and the World of Ruin case fell from 38.9 to 14.2 ms. Their shortest distances were 264 and 256 tiles. All 16 long-route cases across the six games completed in 21.3 ms or less on the final run. These are grid timings. Full vehicle planning also includes boarding, landing and an approach on foot.

The full route worker check reported zero routing failures, with no sampled FFVI onboard route above 25 ms. The FFVI bulk parked-vehicle case took 8.9 ms for 52 exits. The full synthetic vehicle benchmark still exceeded 25 ms in FFII, FFIII and FFV. The highest reported time was 104.3 ms for an FFIII transport case. FFII's world category preparation also took 27.6 ms. A shared 25 ms end-to-end ceiling remains unverified, including native input, movement and audible delivery in FFVI.

## Local delivery

The focused build passed nine checks and verified all 79 embedded resources. The FFVI campaign fixture covered 441 assertions over 535 production legs with zero worker-native calls. The isolated startup test resolved and forwarded all 47 HID exports. Microsoft Defender reported no detections on the exact 22-file payload. Exclusions were unverified and no local signing certificate was available. The FFVI Steam installation matched all 22 hashes and all 28 protected file states matched their preflight values. No game was launched.

The installed DLL SHA-256 is `4ccc657b100f494f5da6d280a107ea9cf1a56f94687a0ca10d19378e4e99ef72`. The previous local release is reproducible from `a3f1801cbb3723e80e4abd7a929cc1572e27067d`. The final timings, candidate, scan and installation receipts are under `build_check/ffpr-navigation-latency-20261216`.
# December 21 shared indoor routing

FFI through VI now reuse indoor tile floods, native entry-point lookups and
exit approach distances during a single route proof or exit listing. The
cache stays with the copied observation and separates gate and NPC policies.
Projected origins, strict event avoidance, world travel, the Baron stair
chest and the explicit Ronka crystal approach use their existing searches.
Native exit eligibility and each route's first leg are still checked.

`browse_route_check` compares shared and separate searches on real baked
map connections in all six games. `npc_gate_check` checks the manual wait
directions and `autowalk_native_check` checks quiet retries on the native
input path. These checks cover owned calculations and input contracts.
They leave end-to-end game responsiveness to ordinary gameplay evidence.

Zozo's December 17 loaded-floor and rooftop changes made the December 16 exit
list stale. An isolated replay with the preceding planner and current room data
returned the same 23 exit distances as the candidate in all three runs. The
worker samples were 16.1–17.7 ms for the preceding planner and 11.2–14.1 ms for
the candidate. The three selected first legs also matched. These are offline
worker samples under the resource cap. Native input and audible timing are
still open.

The focused build passed nine checks and verified 79 resources. The FFVI
Storyline replay covered 537 production legs, and the Opera replay covered the
optional score pause and all eight performance, retry and arrival episodes.
The startup smoke passed. Microsoft Defender reported no detections on the
exact 22-file payload. The exclusion query was unverified. Local FFV and FFVI
installations matched every staged hash and preserved 28 protected file
states each. The installed SHA-256 is
`5b48e5a739ee7c093a54ffe3cefdf8e2b14deb05cdec4ba475fe46f395146cfe`.
Receipts are under `build_check/ffpr-navigation-opera-20261221`.
