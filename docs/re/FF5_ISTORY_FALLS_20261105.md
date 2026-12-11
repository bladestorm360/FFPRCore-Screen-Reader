# Istory Falls routing — verified

## December 10 merged-world approach

The entrance to Istory Falls is reached through the Seabed Cave. With the
upgraded airship, land on open sea and dive. On the underwater map, use the
exit named Cave Submarine. Inside the cave, head for the door leading into
the next chamber and follow its exit to the surface. From there, walk to
the Istory Falls entrance.

The owner log records failed requests for the Falls from the upgraded
airship at `631188.203` and from the Black Chocobo at `631284.984`. The
Black Chocobo also failed to reach the actual seabed exit at `631280.187`.
The earlier Storyline replay approached Istory from the submerged Trench
route. It missed the player's direct selection from the surface. The old
surface route attempted a landing and walk to the destination.
The nearby listing for Istory Falls B6 comes from a separate native
entrance. Its developer name refers to the Rift, but actor 765 actually
uses script 1228 and transfers Boko to B6 Point 2. The initial December
10 install hid that exit based on the developer name. The follow-up
restores the real Boko entrance. The Seabed Cave still leads to the
dungeon entrance on foot.

The decoded native route starts with a legal dive near the underwater
entrance at (57,65). It enters the cave at map 620, proceeds into map 475,
and returns to the surface at the isolated landing (66,49). The final leg
walks to the surface entrance at (56,44). The route keeps the original
Istory Falls selection throughout. From a Black Chocobo, the planner
requires a legal forest dismount and walk to the observed upgraded airship
before planning the dive.

The approach reuses the copied-state submarine planner and ordinary
native entrances. It adds no setting, native input command, or owner
thread polling. The route stops for the native landing and dive commands
and resumes from the observed seabed arrival.

The focused production replay passed 55 requests with zero failures.
It starts at the logged flying-airship and Black Chocobo positions, and
also tests the upgraded airship already sailing. The Black Chocobo case
uses a legal nearby parked airship because the log does not give its
parked location. It checks the dismount and board phases before the dive.
The replay verifies that the selected entrance persists through the
dive and both cave rooms, and that the scanner omits the false B6 exit.
The focused run measured 865 ms total and 119 ms peak worker planning
time over all 55 requests. It did not measure game-frame or speech
latency. Gameplay confirmation remains open.

Focused verification: run `build.bat --check ff5_submarine_journey_check`
and inspect `build_check/ff5_submarine_journey_report.txt`.

The local FFV installation was verified on December 10. The production
build repeated the 55 submarine requests and passed the 68-leg Istory
Falls route check, both later FFV Storyline replays, remote exits, and
Pirates' Hideout. The proxy smoke test resolved all 47 exports. Defender
reported no threats in the 22 exact payload files, and all installed hashes
matched. All 27 protected file states and seven saves matched before and
after installation. The installed DLL SHA-256 is
`2a14a0147c58ede41b32c8dc1354cc74be6c20bf5b56df1d2ee3a6e143e4c183`.
Install evidence is in `build_check/ff5-pirates-route-20261210/istory-install`.

## December 10 B5 chests, B1 waterfall and Magic Lamp

The owner log shows the B5 axe chest reported as Story gated at
`637497.500`, with the other two chests reported as missing navigation
data at `637499.484` and `637500.890`. Their scripted copies appeared
under Objects at `637573.703` and `637574.218`. Treasure records 3 and 4
are off-map. Scripts `sc_e_0457` and `sc_e_0453` award those rewards
through the actual chest actors. Stand south and face north for both
interactions. The other facings cause damage and can raise the spikes.
The ordinary axe chest's spikes block the safe stance when extended.
The B5 switch opens a safe approach beside the chest and also enables
the two drops to B6. Handle the drops as native one-way transfers.

The missing B1 chest in the log is actor 18 at (7,21), reported
unopened and unreachable at `637726.687`. The other two B1 chest rows
were opened. The northwest waterfall contacts provide its approach
before the fourth tablet. The two added graph arcs are on map 476 and
preserve the native ground layer.

The Lamp is a separate interaction from the tablet on map 484. The
B5 log reports the Lamp unreachable at `637577.296`. Boko crosses the
river west of Regole to the upper Falls entrance. Source authority is
the transport restriction 9 on world actor 765 and native
`sc_10040_to_30521_9` transferring to map 484, Point 2 (12,5).
The Lamp interaction is at (12,7). The usual dungeon drop arrives at
Point 1 (12,36), across a separate part of the room. Directions from the
lower dungeon explain that the upper entrance requires Boko.

The production check passed 87 assertions over 107 route legs. It
followed the B1 chest to its actual interaction from both B1 and B5,
checked all eight B5 switch layouts and the remote treasure listing,
and rode Boko from west of Regole to the Lamp ledge. The scanner check,
55 submarine replays, and both later FFV Storyline replays also passed.
The map-data comparison found only two added waterfall arcs and their
landing points. The original objects, terrain, and transportation layers
matched across all 655 submaps.

The December 10 follow-up was installed in FFV after the
47-export proxy smoke test and Defender scan of 22 exact payload files.
The installed hashes matched the scan, and all 27 protected file states
and seven saves matched before and after installation. The installed
DLL SHA-256 is
`36ebcad7d0cc5d0bfe707b66c29fa8b7eada2b8a5a96ba053d79496df6fc91b1`.
The installation receipt is in
`build_check/ff5-pirates-route-20261210/istory-b5-install/ff5-install.json`.
Gameplay confirmation remains open.

The main route remains ordinary navigation. The lower spike room has three
independent controls. The third alone opens the two drops to the final cavern.
The replay from all three actual entry points reaches that control in every
layout. The other two affect directional treasure traps. The upper timed
switch stops one waterfall contact for an optional chest. These controls keep
their existing Switch labels and interaction routes. They do not add a puzzle
guide. The timed optional interaction is outside this routing correction.

The original planner treated six waterfall contacts as ordinary walkable
events. A route starting at Ground 16,2 counted eleven south steps through
the current. The game starts the current after nine steps and moves the player
two more. The bake now records six directed same-floor transfers and the real
arrival of each. Normal directions end their walking count at the current and
use the existing localized ride instruction. Routes resume from the actual
arrival. The native event remains responsible for movement.

The four Bottom contacts each carry the controlled player one tile south.
Ground contacts 37 and 38 carry two tiles south. During those moves, native
layer contacts 17 and 45 switch to Bottom. Source qualification follows
Puppet.Move through the native simple movement list, FieldEntity.MoveTo and
the per-cell SquareMoveFinished callback. The layer trigger registers its
perfect-position callback while the actor is moving. Each completed cell
preserves the current vertical position and dispatches that callback. This
qualifies the intermediate layer contact for 37 and the final contact for 38.
The exact native methods and both complete field programs are pinned in
ff5_istory_falls_native_20261105.json. Recovered bodies stay in the sibling
non-Git source capture.

The timed switch hides contact 38 while native scenario358 is set. Its complete
expiry callback clears the receipt, restores the actors and checks the trigger
under the player. The existing guarded-arc mechanism projects only this exact
current. The optional chest behind it reports Event required when a route on
that floor fails with the current running. The switch itself stays reachable.
The route uses the copied native state, with no added timing read or automatic
switch operation. Current duration and actual gameplay remain native behavior.

The existing two upper-floor traps reset the three spike states and land at
Ground 19,13 or 6,18 on the lower floor. The lower final drops reach the existing
Ground 12,36 point after the complete destination callback. Those arrivals and
all earlier gate, trap and guide records are preserved. The bake adds only six
derived movement arcs and their graph points. Source authority, physical replay
and gameplay confirmation are tracked separately in the audit ledger.

The final checks passed 56 assertions over 68 routes, the retained Exdeath and
Desert current checks, and all-six state and route replay. The source checks
passed 110 canonical producer guards, 1362 functional occurrences, 245 contextual
closures and 1754 repository content checks with zero rejections. Preservation
keeps all 655 native room geometries, actors, masters, earlier arrivals and
guides. Four production files change, with 477 others preserved. No new hook
or language key is required. All resource trees drained within the 2 GB and
25 percent CPU limits. Checkpoint files are ff5_IstoryFalls/inputs.json and
istory_falls_completion.json in the audit workspace. The initial probe's
non-native switch approach was replaced by the real approach in final checks.

The V1.1 release replay caught a later regression in the pushback mask. It
marked all six redirecting contacts as impassable even though the bake had
their verified onward landings. The mask now keeps a contact blocked only
when it lacks that exact automatic-current edge. The native timer guard
still controls contact 38. The replay checks the normal exit, optional chest,
and the transition receipt needed to resume from the native landing.

## December 10 B1 ledge escape and current destinations

The FFV game log records the party on Ground 6,21 beside the B1 chest,
followed by repeated unreachable results while browsing water currents.
The three existing baked B1 currents left forty native contacts classified
as impassable pushbacks, including both ways off the chest ledge.

The B1 native contacts use three versions of the same scripted movement.
They carry the leader one, two or three tiles south. B1 has no layer-change
contact in these moves. Every final tile remains on Ground and clears the
current's trigger. The checked landing list and script hashes are in
`ff5_istory_falls_native_20261105.json`. The forty new arcs are appended so
existing generated destination IDs, including the B2 timer guard, stay stable.
The map comparison keeps all 655 room geometries, original objects and
master data. It adds only the forty B1 arcs and their arrival points.

Pathfinder treats a selected B1 or B2 current as an exact step-on event on
its native layer, with the ride instruction at the end of the walking leg.
It checks the legal final approach from the native collision grid. Browsing
allows an ordinary direction for a directly approachable current and reports
the actual first instruction when another current comes first. A farther
destination resumes from the native landing. B2 contact 38 remains disabled
while its switch has stopped the water. The game continues to control all
movement during each current script.

The previous bake reproduced the two unreachable ledge currents and the
failed route from the ledge to the B2 stairs. The updated focused replay
passes 143 assertions over 227 production route legs. It reaches each of
the 43 B1 contacts from a native entrance or the chest ledge, follows the
native transition receipts to both B1 exits, checks all six B2 contacts
on their native layers, and exercises cross-floor selection and the timed
switch. The dormant Upper actor in B2 has no walkable layer or active
movement script in that room.

The delivery build also passed the six-game browse check, including the 36
remaining FFV pushbacks, both later FFV Storyline replays, and the Desert
current replay. The built DLL SHA-256 is
`6ca0ef475229f92ac118be18155b1b1755df279db84f7f1afd0d5d817f196136`.
The local delivery records are kept in
`build_check/ff5-pirates-route-20261210/istory-currents-install`.

## December 11 tablet, submarine and Boko entrance

The owner log records the selected tablet route reaching B5, then stopping
with Story gated from the main arrival at Ground 13,15. All three native
B4 arrivals reset the spike switches. The skull switch at Ground 4,18
toggles the two holes independently of the other two switches. The same
log later records a successful fall and tablet pickup after the owner
operated the switch.

Directions to the tablet or either hole give the actual approach beside
the raised spikes and a hazard warning. The switch remains player-operated.
Once the spikes lower, the route steps into one of the two open holes and
uses its B6 landing. The same approach works for the B5 Storyline contact.

The merged-world Cave Submarine boarding controls in maps 620 and 624
use the native Confirm interaction and their real seabed transfers. Both
are listed as Submarine in Vehicles. Interior doors keep their map-exit
roles. The mounted Boko upper entrance to B6 now gives its first-leg
directions, followed by the native B6 landing, when selected in the list.
