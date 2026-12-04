# Storyline route audit across the six Pixel Remasters

The remaining FFV routes were audited first at the owner's request. The
rest of this pass proceeds in game order. The owner asked to hold speaker
description work until the Storyline audit for all six games is complete.
The speaker audit then covers all six titles. Its current read-only census
is retained externally in `tools/dialogue_sprite_audit_20261203`.

The held descriptions also include the reported FFV attack on Xezat's
fleet. The owner log identifies the upper-deck attack scene on map 347
between log times 41376 and 41433. The native scene producer is
`sc_e_0109`. Review its individual animation starts when description
work resumes.

| Game | Authorized scope and current milestone |
| --- | --- |
| I | Active. The opening through the Canoe award passes offline, including the voyages, the available clues, the Earth Crystal, and the route from Lich to Crescent Lake. Next are the Fire Crystal and the airship. |
| II | Queued after I. |
| III | Queued after II. |
| IV | Queued after III. |
| V | Remaining campaign from Castle Bal to the ending replayed offline and installed. Earlier destinations remain outside this pass. [FFV route audit](FF5_LATE_STORYLINE_20261203.md) |
| VI | Queued after IV. |

For each game, identify the native active-objective producers. Where the
game supplies no tracker, use its native event receipts and relevant
story state. Replay each covered objective from the scene or interaction
that preceded it. Follow each returned transition with its actual landing,
including vehicle and map state. Check the route to each required
interaction, trigger, or prerequisite in the production pathfinder with
the intended shipped data. Nearby contact fixtures can support this work.
They do not establish the route from a preceding objective by themselves.

## Final Fantasy I opening

The native GPS catalog and saved GPS flags describe map markers, positions,
and visibility. The opening routes use the actual ScenarioFlag1 receipts
from the opening, the audience, the rescue return, the Lute gift, the bridge
construction, and the prologue. The opening's final player placement is
Overworld Ground (145,155), one tile north of the earlier nearby fixture.
The [opening route replay](../../tools/ff1_storyline_route_check.cpp) uses the
real cutscene endpoints, follows each reported map transition, and verifies
the expected actor or step trigger. It also exercises both Cornelia dancer
clues that Storyline offers during these chapters.

The first run reached five main contacts and both clues. The map 1 bridge
route ended at (143,146) while native event 89 occupies (145,145). The
bridge scenery shares that tile and caused inferred routing to treat it as
an examination target. The correction gives the Storyline objective the
exact step goal. World contacts use the shared movement layer while native
indoor contacts retain their own layer.

The corrected replay walks from the post-construction castle arrival,
through the south exit, and onto the bridge event at (145,145). Following
Bikke's ship award, the next objective walks to the actual Pravoka exit
and returns to the Overworld at (203,143). Native ship acquisition places
model 4 at (203,146). The replay boards there, sails to (134,204), then
walks the three Marsh Cave floors to the Crown chest. It carries the actual
parked ship position through the Western Keep, Matoya, the elven prince,
the Cornelia powder chest, and Nerrick. All 56 production legs pass, with
zero unresolved contacts and zero native calls from the replay worker.
Replay and resource receipts are retained in
`build_check/ff1-storyline-opening-20261203`. The ship-award input identity
and bounded analysis are retained outside Git in
`tools/ff1_storyline_audit_20261203`.
The FF1 directory is absent from the configured Steam library, so FF1
installation is pending. The offline campaign audit can continue.

## Final Fantasy I from the canal to the Canoe

The replay uses the Dwarf Cave placement after Nerrick's canal scene. It
follows the moving ship location and verifies the Vampire, Star Ruby,
Giant, Sadda, stone slab, and Lich contacts from their preceding quest
states. From the restored Earth Crystal, the native return lands at
Overworld (58,180), and the route goes on to the Canoe sage. The cumulative
check passes 91 production legs with zero unresolved contacts and zero
worker-native calls. The report is in the opening replay evidence directory.
