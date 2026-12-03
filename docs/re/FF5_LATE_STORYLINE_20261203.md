# FFV Storyline routes from Castle Bal to the ending

The owner reported the failure directly after the return to Bal gate
scene. The [moat passage fix](../MAP_LABELS.md#castle-bal-moat-passage-after-the-gate-scene)
was built and installed first. The actual path starts at the reported
pose, requires the native passage interaction and has four onward legs
through the castle to Krile's scene. The route test passed all five legs.
[Installation record](../SECURITY_AND_DISTRIBUTION.md#december-3-ffv-castle-bal-moat)

The audit covers the remaining FFV Storyline objectives beginning in
Krile's room. Earlier-game objectives and the other five games are outside
this pass. Animation narration has a separate open request.

| Order | Coverage | Status |
| --- | --- | --- |
| 1 | Return scene landing in the moat through Krile's room | Offline verified and installed. The FFV gameplay log records crossing the moat and reaching Krile. |
| 2 | Krile's room through the end of Galuf's World, including Surgate and the direct fleet branch | Offline verified and installed. The focused replay passed 94 route legs. Gameplay confirmation is pending. |
| 3 | Merged world through the Rift entrance, including the tablet route and native optional branches | In progress from the first native landing in the merged world. |
| 4 | Rift entrance through the ending | Pending physical route replay. |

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
  same flight scene. Ghido's Island and the Barrier Tower use the World 2
  terrain changes recorded in the game's map foot rules. The fleet requires
  a native landing with the wind drake. The deck approach reaches the room
  exit before Storyline requests Xezat's current position.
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

The [install record](../SECURITY_AND_DISTRIBUTION.md#december-3-ffv-galufs-world-storyline)
identifies the production build. The focused tests exercised 94 Storyline
legs with zero unresolved contacts, 16 Ghido puzzle episodes, 10 forest
legs and 109 Exdeath puzzle legs. The companion checks replay their native
state changes before Storyline resumes on the far side.
