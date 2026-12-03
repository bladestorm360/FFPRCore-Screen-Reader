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
| 1 | Return scene landing in the moat through Krile's room | Offline verified and installed. Gameplay confirmation pending. |
| 2 | Krile's room through the end of the second world, including Surgate and the direct fleet branch | In progress. Native scenario receipts and map transfers indexed. |
| 3 | Merged world through the Rift entrance, including the tablet route and native optional branches | Pending physical route replay. |
| 4 | Rift entrance through the ending | Pending physical route replay. |

For each route, start from the native player position and vehicle state
after the previous objective or its continuation. Feed that state into
the production Storyline contact selector and route worker. Follow the
returned transition and its arrival, then request the next leg. Verify
the final step, interaction, or vehicle action against the native contact.
Record missing transitions, loops, blocked conditions and unresolved
native landings as gaps. A contact that resolves in the map data is only
an input to this check. The replay cannot confirm live timing or inputs.
