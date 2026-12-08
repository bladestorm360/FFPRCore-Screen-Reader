# Forest of Moore routes

## Queued December 8 chest routes through the trees

Installed FFV log session `446497093`, part 5, shows failed routes from
(35,30) on map 377 to five chest rows at `452766.343` through
`452773.062`. The first tree had already opened. The far side is a
separate walkable section reached via the second passage. Maps 377 and
381 contain matching chest records, with the two near chests reachable
from the entrance and the farther chests reached via the map 381 arrival.

The five logged chest records at (44,30), (36,53), (38,4), (52,9), and
(55,54) have playable counterparts in map 381. The first tree is actor
60 on map 377 and opens passage 378 when flag 437 is set. The second is
actor 17 on map 379 and opens passage 380 when flag 438 is set. The far
exit of passage 380 leads to map 381. The entrance scene uses actor 45
on map 377 and sets flag 338.

For the later fix, route each selected chest through the reachable
prerequisite when its passage is closed. Preserve the selected chest
through the native interaction and map changes. Once the path opens,
lead to the actual chest approach. Chests on the player's side of a
closed tree need ordinary directions. Preserve the native story gates
for the last part of the forest.

Extend `ff5_forest_route_check` to cover all chest rows. Replay from the
forest entrance before the first scene, from the logged (35,30) return
with only the first tree open, and from the middle and far-side arrivals.
Verify each required interaction, passage landing, and final facing in
the production pathfinder. Check that both manual and automatic
tree interactions retain the original chest selection.

## Fire and refuge arrivals

The old route graph ended the fire scene on a temporary world map and the
refuge route in a cutscene room. The production replay failed to reach
either playable arrival. The updated bake keeps the scene contacts and
uses their full native returns. The fire scene ends at the existing point
in the burning forest. Both refuge continuations finish at the existing
cave point. Seven route records change. Native objects, geometry and
script execution stay the same.

The 26 discovery identities include twenty interchangeable rescue triggers,
two independent tree controls and ordinary story or recovery interactions.
The tree controls stay in ordinary navigation. After the game reveals the
refuge, routing can use the actual cave entrances. This does not require a
new puzzle guide.

The replay passed ten assertions over ten route legs. It checks the actual
tree approaches and native prerequisites, the fire arrival, the initially
unavailable refuge, the revealed refuge, and the later return. The first
tree group also has its own story prerequisite. The fixture uses that
native branch instead of assuming a new gate from the tree animation.
Twenty-one full scripts are pinned. Combined delivery remains pending.
