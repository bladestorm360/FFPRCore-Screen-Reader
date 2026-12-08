# Forest of Moore routes

## December 8 chest list and directions

On map 381 the live log listed 17 chest rows after both trees. Rows
13 through 16 pointed to the far-side chest copies in map 377. At
`462826.281` and `462846.468`, an unopened far-side duplicate
spoke only its name, floor and type. Explicit navigation to that
row reached an interaction stance at `462850.859`. The browse result
correctly found a local walk to its counterpart, but the remote row
formatter omits a bearing. The separate selection at `462869.343`
returned the native pre-fire story gate.

When both copies appear in the same inventory, Pathfinder uses the
chest actor on the floor with the playable approach and keeps an
existing selection on that actor. A surviving remote row whose route
ends on the current floor speaks the proved walk. Local chests use
the normal bearing and remote chests use the first passage. The
northern pickup has the same pre-fire gate in both copies.
The forest fixture now covers the native 17-row inventory from all three
forest sections, retained selection, local and remote readouts, and the
gate. It passed 456 assertions and 128 explicit route legs.

## December 8 chest routes through the trees

Installed FFV log session `446497093`, part 5, shows failed routes from
(35,30) on map 377 to five chest rows at `452766.343` through
`452773.062`. The first tree had already opened. The far side is a
separate walkable section reached via the second passage. Maps 377 and
381 contain matching chest records, with the two near chests reachable
from the entrance and the farther chests reached via the map 381 arrival.

Session `459720656`, part 0, reproduced those failures with both trees
open at (53,26) on map 379. The second passage exit was active at
`460698.531`. The native walk entered passage 380 at `460707.125` and
arrived on map 381 at (43,57) at `460721.093`. Storyline, selected
separately, had identified the fire contact at (37,13).

The first tree is actor 60 on map 377 and opens passage 378 with flag
437. The second is actor 17 on map 379 and opens passage 380 with flag
438. The far exit of passage 380 leads to map 381. The entrance scene
uses actor 45 on map 377 and sets flag 338. Chest routing proves the
reachable tree or entrance contact when the next passage is closed and
keeps the original selection across the action and native map changes.
The entrance scene records 118 before the first passage has spawned.
Since an initializer can spawn that passage on reload, the current
door observation takes precedence over inferring its state from 118.
On either side of a closed tree, any chest already reachable from that
side has a direct walk.

Two chests can be collected near the entrance, three in the middle, and
four on the far side before the fire. Maps 377 and 381 share the same
chest actors and treasure flags. Their eastern records at (44,30),
(36,53), (52,9), and (55,54) use the actual map 381 approach. The fifth
eastern record at (38,4) is behind the fire contact. Its alternate
post-refuge pickup uses the same treasure flag. Chest routing treats
the fire contact as impassable before the scene, so selecting a chest
cannot step into the fire or change the reward. The route for the
gated chest uses the standard story-gated label.
Once the fire starts, the ordinary post-fire route can use the
native rescue contact and its separate warning.

The production fixture `ff5_forest_route_check` covers the entrance,
the logged first-tree return at (35,30), the logged second-tree position
at (53,26), the far-side landing, and the fire and post-refuge phases.
It verifies native interaction approaches, the route through both
passages, retained selections, and final facing. The Autowalk fixture
covers retention when the player manually operates a tree. The checks
passed 409 assertions over 128 production route legs, plus the
all-six Autowalk regressions.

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
