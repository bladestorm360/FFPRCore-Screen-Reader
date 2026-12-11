# FFV Storyline routes from Castle Bal to the ending

The owner reported the failure directly after the return to Bal gate
scene. The [moat passage fix](../MAP_LABELS.md#castle-bal-moat-passage-after-the-gate-scene)
was built and installed first. The actual path starts at the reported
pose, requires the native passage interaction and has four onward legs
through the castle to Krile's scene. The route test passed all five legs.
[Installation record](../SECURITY_AND_DISTRIBUTION.md#december-3-ffv-castle-bal-moat)

The audit covers the remaining FFV Storyline objectives beginning in
Krile's room. Earlier-game objectives and the other five games are outside
this pass. The reported wind drake, Ghido and Surgate description fixes
were installed during the route audit. The owner has placed the remaining
speaker-description audit after Storyline verification across all six games.
[Overall audit ledger](STORYLINE_AUDIT_20261203.md)

| Order | Coverage | Status |
| --- | --- | --- |
| 1 | Return scene landing in the moat through Krile's room | Offline verified and installed. The FFV gameplay log records crossing the moat and reaching Krile. |
| 2 | Krile's room through the end of Galuf's World, including Surgate and the direct fleet branch | Offline verified and installed. The follow-up replay passed 104 production legs, including the mounted and on-foot Ghido approaches and the Surgate contacts. Gameplay confirms the original castle route and the native manual landing at Ghido. The follow-up audible output is pending. |
| 3 | Merged world through the Rift entrance, including the tablet route and native optional branches | Offline verified and installed. The production replay passed the Guardian Tree, shrine return, Fork Tower approaches, and all four tablet routes. |
| 4 | Rift entrance through the ending | Offline verified and installed. The production replay passed the chains in both directions, both castle roof copies, and the final Exdeath contact. |

For each route, start from the native player position and vehicle state
after the previous objective or its continuation. Feed that state into
the production Storyline contact selector and route worker. Follow the
returned transition and its arrival, then request the next leg. Verify
the final step, interaction, or vehicle action against the native contact.
Record missing transitions, loops, blocked conditions and unresolved
native landings as gaps. A contact that resolves in the map data is only
an input to this check. The replay cannot confirm live timing or inputs.

FFV's GPS tables describe area markers, display flags and map positions.
No native active-objective tracker has been identified in the inspected
FFV UI and save model. These Storyline steps use the native event receipts
and the interaction or transition that writes each one.

## Galuf's World route changes

- After Krile, the north tower exit and the drake on the patio lead to the
  same flight scene. Storyline routes the wind drake to a legal landing
  near Ghido's Island and ends with a walking step onto the scene contact.
  Ghido's Island and the Barrier Tower use the World 2 terrain changes
  recorded in the game's map foot rules. The fleet requires
  a native landing with the wind drake. The deck approach reaches the room
  exit before Storyline requests Xezat's current position.
- The deck attack scene puts an enemy at Ground (17,38), the only tile of
  the gangway that leads to the next encounter. The original replay used
  the correct party arrival at (17,29) and the actor's off-screen prefab
  position. The corrected replay applies the scene placements. Storyline
  routes to the gangway encounter until its victory continuation records
  ScenarioFlag2 35. The other deck enemies can remain active. Returning
  from below deck uses the native stairs before following an active actor.
- After destroying the barrier generator, re-enter the activated escape
  contact from an adjacent tile. Ghido's cave uses the existing stone and
  flooded-passage guide. On the way back from Ghido, the cave entrance
  returns the party to its submarine. The surfaced craft can land on the
  coast west of the Great Forest of Moore. The exterior approach reaches
  the actual forest entrance.
- The two hollow trees are ordinary interactions. Storyline picks each
  closed passage's control before routing to the fire. The rescue trigger
  first reveals the moogle refuge. The scripted moogle in the refuge opens
  the onward route to the Guardian Tree.
- The first Castle Exdeath scene requires standing on the upper level.
  Storyline uses the existing moving-floor and bridge guide inside the
  restored castle. The empty treasure chest enables the Gilgamesh encounter.
  The replay also checks the exit from that scene to Exdeath's final room.

The first Galuf's World checks exercised 94 Storyline legs, 16 Ghido puzzle
episodes, 10 forest legs and 109 Exdeath puzzle legs. The follow-up replay
checked 104 production legs with zero unresolved contacts. It includes the
actual wind drake landing before the foot trigger, both castle gate step
triggers, the soldier's talk position, and the library route before and after
the stationary elder's group retires. The sealed and opened barrels were
reached from the actual library landing. The companion checks replay their
native state changes before Storyline resumes on the far side.
[Installation record](../SECURITY_AND_DISTRIBUTION.md#december-3-ffv-surgate-wind-drake-and-shop-update)

## Merged-world and Rift checkpoints

### December 10 Death Valley and Library follow-up

The first post-Antlion approach at map 408 uses actor 65 and commits
ScenarioFlag2 slot 85, absolute receipt 341. The scene hides the
approach actors and shows rope event 21. The live report advanced three
steps north, then the next Storyline request at `597298.890` returned
“Destination is no longer available.” It was still seeking the hidden
approach. Storyline now follows the native sequence 65, 21, 18, 19, 20.
The replay starts at the battle return, follows each new script's ready
position and tests the position near Boko from the report. The last
script returns control aboard Boko on the merged world map.

The Library roof on map 274 returned “No path” at `598155.968`. Once
the owner walked downstairs, the request used the Library exit. The
roof now uses the same scripted exit through the lower floors. The
replay covers the roof stair landing, the position near the scholar,
and the return from Ghido's scene on 2F. The scripted exit on 272 checks
the merge receipt and transfers to map 19, PointIn 18. The world route
from that arrival reaches the Guardian Tree entrance. The 190-leg
merged-world replay passed with zero unresolved contacts and zero
owner-only calls. The verified Pyramid package also included these fixes
and was installed in FFV on December 10.
[Exact payload record](../SECURITY_AND_DISTRIBUTION.md#december-10-ffv-pyramid-treasure-routes).

- Tycoon's welcome and overnight scenes gate separate contacts. Faris's
  rescue uses the live rope scene followed by the native escape warp. The
  replay includes the western Guardian Tree exit and quicksand contact as
  distinct handoffs toward the Pyramid.
  These scene description passes remain queued after the six-game Storyline
  audit. [Tycoon visit](VISUAL_DESCRIPTIONS_20261119.md#queued-december-10-ffv-castle-tycoon-welcome-and-banquet),
  [Boko reunion](VISUAL_DESCRIPTIONS_20261119.md#queued-december-10-ffv-boko-reunion-after-tycoon),
  [Death Valley](VISUAL_DESCRIPTIONS_20261119.md#queued-december-10-ffv-death-valley-and-antlion),
  [Ghido's first merged-world scene](VISUAL_DESCRIPTIONS_20261119.md#queued-december-10-ffv-first-merged-world-ghido-scene),
  [the Guardian Tree and Shifting Sands](VISUAL_DESCRIPTIONS_20261119.md#queued-december-10-ffv-guardian-tree-and-shifting-sands-scenes),
  and [the Pyramid of Moore opening](VISUAL_DESCRIPTIONS_20261119.md#queued-december-10-ffv-pyramid-of-moore-opening).
- The Island Shrine entrance has its own seal scene. The vent toward the
  tablet requires the first lever on and the second off. Return to the
  lever room from the deep floor and turn both off for the vent to the
  entrance side. Use the parked aircraft after leaving the shrine. The
  Fork Tower approach uses the native door before the later Catapult
  replaces it. The tower retains its party assignment and paired battle guide.
  [Queued Island Shrine descriptions](VISUAL_DESCRIPTIONS_20261119.md#queued-december-10-ffv-island-shrine-entrance).
- Land the upgraded airship and dive at the paired sea tile outside the
  Great Sea Trench. The first corridor control opens the way to the
  separate skull and chest puzzle. The return takes the available stairs
  and boards the submarine before the route to Istory Falls.
- Istory Falls opens its seal after the gargoyle battle. In the first
  cavern, native contact 43 moves the party one tile south from Ground
  17,28 to 17,29. That current reaches the western bank and can be
  represented by an ordinary automatic crossing. The other entrance
  currents retain their existing boundaries. In the lower spike room,
  the third control opens the final drop. If the recovered aircraft is
  still underwater, return to the cave, board it and surface before flying
  into the Rift.
- Use the native chain interaction to descend from the Rift desert.
  Calofisteri's first interaction enables the battle on the forest exit.
  The castle route uses the active Halicarnassus contact. Gilgamesh guards
  the mandatory final portal after Twintania, and the final approach uses
  Exdeath's actual battle contact.

### Rift chain crossings

The route crosses three gaps on the bottom floor of the chain room. Each
chain is approached from the side its native motion expects. Its paired
return chain restores the other landing. The graph uses those six native
contacts and waits for the game to finish each interaction before the next
walking leg. The verified bake changed no terrain, physical actors, or
exit metadata across the 655 rooms.

| Crossing | Forward contact and landing | Return contact and landing |
| --- | --- | --- |
| Entrance platform | 16 to 12,7 | 18 to 11,3 |
| Middle platform | 19 to 10,15 | 17 to 11,10 |
| East platform | 20 to 20,4 | 21 to 19,12 |

The replay beginning at the native chain-room entrance checks the forward
route through the room. A separate reverse replay starts at the arrival
from the next floor and must use the three paired return contacts before
the native exit. Movement evidence and the generation procedure are in the
external workspace analysis folder `tools/ff5_late_storyline_20261203`.

The next completed replay covered 180 production legs with zero unresolved
contacts. It reached the western exit from the post-Lenna position, reset
the Shrine lever and rode the return vent, and reached Fork Tower from
the air and on foot. It includes the chain-room return, the alternate
Twintania roof, the Gilgamesh portal, and the last native battle trigger.
The final candidate passed the Fork Tower approach with the airship
parked on the party's current landing tile. The native finale records
Storyline completion in the continuation after the final battle. Both
chapters of `ff5_storyline_progression_check` passed, along with the
companion Pyramid, Fork Tower, Island Shrine, Great Sea Trench, and
Istory Falls route checks.
[Installation record](../SECURITY_AND_DISTRIBUTION.md#december-3-ffv-merged-world-and-rift-storyline)
[Queued finale and ending descriptions](VISUAL_DESCRIPTIONS_20261119.md#queued-december-11-ffv-exdeath-finale-and-ending)

#### December 11 Rift Ruins side chains

The FFV log at 76335.187 identified the chest on map 529 at Bottom (26,3)
from map 528 at Ground (15,11). Both rooms have the same displayed name.
The log at 76459.156 shows the same chest failing from the next room,
map 530. The old bake reproduced the missing route in the production
planner from the first room.
The chest has no progression prerequisite. The bake represented the six
chains along the main route but omitted all four side-platform chains.

From the chain-room entrance, use the first two chains. On the lower
walkway, use the rightmost chain from its south side. It lands one tile
south of the chest. Face north and interact. To return, face east from
that same landing and interact with the chain beside the chest.
From the next room, return through the south exit. The chain near that
entrance descends to the lower walkway with the rightmost chain.

| Native actor | Approach | Landing |
| --- | --- | --- |
| 22 | Bottom (24,4) | Bottom (23,12) |
| 23 | Bottom (26,4) | Bottom (27,12) |
| 24 | Bottom (27,12) | Bottom (26,4) |
| 25 | Bottom (23,12) | Bottom (24,4) |

The native scripts move the player relative to the approach. The bake
therefore binds each chain to its verified approach and arrival. Map 529
gained four transfers and four landing records. The other 654 rooms,
all collision grids, and all existing objects, exits and transfers match
the previous bake. `audit_rift_ruins_chest` exercises treasure browsing,
the routes from both logged rooms, the chest interaction, the return to
map 528, and both directions on the neighboring side platform.
The focused build passed both Storyline replays and the browse check.
The 236-leg merged-world replay completed with zero unresolved contacts.
[Installation record](../SECURITY_AND_DISTRIBUTION.md#december-11-ffv-rift-ruins-chest)

At 78512.281 the updated route stopped at actor 21 and said “interact to
cross.” FFV had Autowalk enabled and Auto-interact off. Enable the separate
setting under F8, Navigation, Auto-interact to have Autowalk operate the
chains. The production replay verified the native actor, facing and onward
route on all ten chain links. The native input fixture verified that the
west-facing descent stops for manual input with Auto-interact off, confirms
once with it on, and resumes toward the same chest once the same-room
landing is ready. The enabled case is verified offline.

#### December 11 Rift Forest tree roots

The manual interaction at Ground (52,41) on map 543 now uses Tree Roots in
the Pathfinder and interaction cue. It still browses as an Interactive
Object. The production replay reaches Ground (52,42), facing the roots,
and continues through the native encounter trigger after the scene.
The live and copied labels passed the entity scanner check. The localized
label is present in all twelve languages. The update is installed in FFV
with the December 11 enemy status and Dungeon label fixes.
[Queued scene descriptions](VISUAL_DESCRIPTIONS_20261119.md#queued-december-11-ffv-rift-forest-tree-roots)

#### December 11 Rift Dungeon NPC labels

The owner log at 81252–81256 on map 551 shows seven numbered Scene trigger
entries under NPCs on map 560 (`Map_30591_7`). The native contacts are
drawn sprites, not scenery markers. NPC 37 uses the horned knight sprite
`mo_ff5_n005_c00`. NPCs 3–8 share the old man's sprite `mo_ff5_n104_c02`.
The exact actor entries localize Horned Knight and Old Man in all twelve
locales and keep their original NPC interactions and story conditions.
The native cutscene events and other Dungeon NPCs keep their own identities.
The live and projected translation lookups passed offline for all seven.
[Queued Catastrophe interaction descriptions](VISUAL_DESCRIPTIONS_20261119.md#queued-december-11-ffv-catastrophe-interaction)

## December 10 Catapult rescue

Cid's rescue starts at the passage exit in Catapult Living Quarters. After
Fork Tower, walk through the center hall from the save-point side. The
actual contact is map 292, actor 12, at Ground (10,10). The Pathfinder
classifies it under Map Exits because it transfers to Catapult Passage.
Storyline selects the same contact when its airship-upgrade objective is active.
Cid appears inside the following scene.

The native passage always transfers to map 291, point 2. After receipt 145
and before receipt 146, the transfer starts the rescue continuation. The
final world callback records receipt 146. The existing clue puzzle in map
293 is a separate branch that ends with the pull-switch receipt 313.
In the owner log at 630155–630224, the NPC list was empty and the clue
guide finished. The Storyline request at 630233.796 was already targeting the
Rift's next objective, which explains why it routed north without mentioning
Cid. The save-point route reached map 294 at 630247.578. Its return door
places the player north of the rescue contact.

From that landing, one more step south reaches the exit. The production
contact replay passed the step in all three native receipt states, before
Fork Tower, during the rescue window, and after the upgrade.
