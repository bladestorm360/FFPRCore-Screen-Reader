# FFV and FFVI unique locations

The field entity scanner adds eight coordinate-only destinations when their
surface map is ready. They appear in All and Unique Locations. The same
directions, autowalk and route beacon entry points take a ground target and
keep native vehicle ownership, landing, walking and story rules in force.

| Game and map | Landmark | Ground cell |
| --- | --- | --- |
| FFV, 1 | Prototype Island 1, nearest Crescent | 183,231 |
| FFV, 1 | Prototype Island 2 | 171,231 |
| FFV, 1 | Prototype Island 3 | 165,235 |
| FFV, 1 | Prototype Island 4 | 156,233 |
| FFV, 1 | Prototype Island 5, farthest west | 136,230 |
| FFVI, 1 | Triangle Island, World of Balance | 233,46 |
| FFVI, 2 | Triangle Island, World of Ruin | 237,50 |
| FFVI, 2 | Dinosaur Forest | 197,50 |

The installed encounter grids and monster-party masters identify the five
isolated walkable FFV components in region 182. Every component contains
Prototype and has a native FFV airship landing at or nearest its center.
Black Chocobo transportation record 5 uses landing group 4, which accepts
terrain IDs 7, 8 and 9 in the installed master. The five component footprints
contain IDs 3, 4 and 6. The live Istory log independently confirms a landing
at (36,40), whose installed terrain ID is 7. A chain marker requested from
aboard the Black Chocobo reports the airship if the owned vehicle route fails.

Intangir identifies the World of Balance island and Zone Eater identifies the
World of Ruin island. Tyrannosaur and Brachiosaur identify a continuous 52-cell
forest in the World of Ruin. The Falcon's closest legal landing terrain to the
forest center is (198,47). Explicit directions use the aircraft's real route
and continue on foot to the forest marker. The aircraft planner may select
another legal nearby landing based on the origin.

The installed asset census, bundle hashes and selected native source locators
are retained outside Git under `tools/map_descriptions_20261201`. The exact
runtime registry is in `src/core/field/world_landmarks.h`. The route fixture
uses the actual baked grids and tests the ground arrival, native landing action
and walk, including when an ordinary flyover of the same cell is cached.

## Local verification

Source checkpoint `b83d399851f3c2cde7c250f5174b1ea725c4502d` completed the
route worker, scene timing, navigation speech, transition input, map naming,
NPC label and draft map-reader checks. The service audit checked 485 native
services and 213 corrected roles. The build had 73 embedded resources and
resolved all 47 forwarded exports in the offline smoke host.

Defender reported zero detections on the 22 staged payload files. Local
installation in FFV and FFVI matched every scanned file. Each installation
verified 138 protected file states across all six games. The installed DLL
SHA-256 is `d15013a2863831cfdc39ed1f4c548deb81b1100157894e3c3c0c06ce4500cd4a`.
The source candidate, scan manifest, and installed results are under
`build_check/lix-unique-locations-20261201`. Gameplay confirmation is pending.
