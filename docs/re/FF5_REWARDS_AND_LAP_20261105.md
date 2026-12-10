# Kuza rewards and Boko's world checkpoints

Kuza's seal uses the game's actual tablet possession receipts and consumes
the corresponding item. Each open seal permits three independent weapon
choices. The player can examine the weapons and choose among the remaining
ones. There is no correct order. The four Boko checkpoints likewise set
independent receipts. Their labels and exact mounted vehicle restrictions
already match the native map. The Phantom Village reward checks the matching
set of receipts for its native world state.

The November review classified these 22 discovery identities as ordinary
story, item and vehicle interactions. The December update adds guidance
for the full mounted lap.

The source review pins 24 complete programs, four native tablet item IDs,
all twelve pickup receipts, and the four mounted checkpoint identities.
All 481 production hashes and 118 canonical producer guards pass.
66 FFV discovery leads remain in the broader audit.

## December 10 Kuza exits and NPC names

Kuza's staircase events are Map Exits. The playable destinations of
the 1F stair, hall stair and passage stair depend on the merge receipt.
The sealed chamber's scripted cutaway can show the Rift before
returning the party to Kuza. Connected-floor browsing follows the
playable return and keeps the Rift inventory separate. The route
replay verifies both castle layouts, the cutaway return and access to
the Rift's own inventory.

The recovery-jar attendant uses the orange-robed scholar sprite. The
Phantom Village lap NPC uses the blue-turbaned man sprite. Both exact
event identities reuse the corresponding names in the twelve language
catalog. Rift encounters that previously named the opponent in the
browse list use the neutral scene-trigger label.

### Sealed Room return exit

The December 10 owner log lists the last remaining “Scene trigger”
at `626324.953` and `626333.125`. Walking onto (21,15) in the Sealed
Room returns the party to the passage at `626332.765`. This is map 346,
actor 3, script `sc_e_0420`. Its ordinary branches return to point 2
on the original passage (345) or its merged-world version (654).

The current-floor scanner and connected-floor projection now read the
same native state decision as the production route resolver. The ordinary
return appears in Map Exits as “Exit to Kuza, the Sealed Castle.” The
story cutaway remains an event in the state that plays it and still
resumes at the castle. The real exit still uses the step onto (21,15).
The live detector and connected-floor checks passed for both layouts,
the cutaway and its subsequent return. A normal merged-world scan reads
the two decisive saved flags for this actor. The current and cross-floor
route checks reached the expected native return points without errors.

## December 10 mounted Boko lap guidance

After recovering the airship, enter the Phantom Village pub through
its rear door and talk to the man with the blue turban downstairs.
Mount Boko and press Shift+G on the merged world. With Autowalk
enabled the normal walker follows each checkpoint route. With
Autowalk off the guide speaks directions. The guide reads the
native bank selected by world layout, skips recorded contacts and
asks the player to return to the pub when the fourth receipt is set.

The first activation flag is shared with a Surgate library event.
The guide requires the same quest activation as the native world
initializer, an unclaimed reward, the recovered airship and the
actual mounted Boko model. The four step-on contacts use exact native
placements from the early initializer in either layout. The later
scenery and terrain updates do not affect those positions.

The owner log also confirms ordinary Autowalk was moving between
checkpoints while the browse and directions actions said “Event
required.” The selected checkpoint is the step-on destination, so the
readout excludes that marker from the intervening-event warning.
Recorded contacts disappear from browsing when the native scene
parks and hides them. A user-selected checkpoint ends at its native
contact, and Shift+G can continue to the remaining ones.

## December 10 Phantom Village world entrance and Quelb approach

The merged world's initializer chooses one of five sets of positions for
Phantom Village's three foot-only entrance actors (110, 1052 and 1053).
The actors retain their native name and transfer to map 177 at PointIn 1.
The owner log showed the fifth layout with contacts at (171,232), (172,233)
and (174,234) after the village disappeared from Map Exits.

The scanner and the pathfinder use the same reviewed actor and position
match as the live terminal-trigger projection. Browsing ranks the active
contacts on foot or after a legal owned-vehicle landing. Directions end
at the selected contact. Keeping the actor match and the native transfer
destination together avoids admitting unrelated coordinates as exits.

The owner log also shows Autowalk repeatedly stopping with Boko on
(83,148), on the edge to the Quelb entrance at (83,147). That entrance
only accepts foot transportation. The route worker already includes
that condition. The per-step validator now accepts mounted transit over
the reviewed foot-only footprints while retaining the native collision
query. The same condition protects flight over Phantom Village's
original foot-only trigger footprints.

Evidence comes from the owner FFV rotated log and the extracted
`Map_10040/sc_map_10040` world initializer (SHA-256
`5992d5ff6369b3f9769c66493bcffb33f2bda9fdab2c7090f82c6649654c5b4a`).
The transfer is pinned in `tools/world_event_reviews.json`.
The focused replay passed all five layouts from both foot and airship,
and followed the reported Boko route through each native edge check.
The checkpoint check passed 92 assertions over 24 production legs.
In each receipt bank it verifies that the three recorded contacts
no longer block the route to the outstanding one. A checkpoint
directions request cannot substitute a dismounted approach.

The focused DLL contains 79 embedded resources and resolves all 47
exports in the startup smoke host. Microsoft Defender reported no
detections for the exact 22-file payload. Windows denied the exclusion
query and the local signing store had no code-signing certificate.
The December 10 FFV install matched all 22 hashes and preserved 27
protected file states and seven Steam save files. The installed DLL
SHA-256 is `7226a45683a8eadbc5ba7b2fa6cb04f4f84381c8dd17897bfa0c4c78926667c8`.
Receipts are in `build_check/ffv-kuza-village-20261210/`.
