# FFV and FFVI unique locations

The field entity scanner adds eight coordinate-only destinations when their
surface map is ready. They appear in All and Unique Locations. The same
directions, autowalk and route beacon entry points take a ground target and
keep native vehicle ownership, landing, walking and story rules in force.

## December 10 landing directly above a landmark

The previous FFV delivery revision `60f2d05` reproduces five failures
for the Prototype Island centers on the same baked map. The adjacent
landing shortcut routed an aircraft already above the marker to another
tile for a final walk. A ground landmark now accepts the current tile
when the aircraft is directly overhead and all native movement, occupancy
and landing checks pass. The nearby approach remains available for
ordinary exits and destinations that require it. The same eight-location
route check covers the exact landing, walk and Black Chocobo limitation.

## Browsing and category order

Unique Locations follows Map Exits and precedes Events. The owner's FFV log
showed the selected Prototype Island rows starting full route previews from
the Lix approach. Those previews took 291 to 773 milliseconds on the route
worker. Changing categories canceled the preview before its title and item
were submitted to speech.

The ready-map scanner now supplies the fixed rows directly from the baked
world registry. Unique Locations includes them before any reachability,
vehicle or moving-entity filter completes. Browsing reads the selected row
and its wrapped straight-line bearing. The regular directions action still
requests a ground route and native landing. The owner confirmed that the
Black Chocobo cannot land on the five Prototype Islands.

The focused build passed navigation speech, route worker and all-six NPC
label checks. The speech fixture verifies the category announcement and
marker bearing within the same request, even with the asynchronous browse
worker held. The smoke host resolved all 47 exports. Defender scanned 22
exact payload files with zero detections. DLL SHA-256
`b76744d2625bae238c505120d03a2392eb173fa512ca37203ee1794392ee8889` was verified
in FFV and FFVI. Each install preserved the 138 protected file states.
The staged build and deployment evidence are
under `build_check/landmark-browse-20261201`.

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
