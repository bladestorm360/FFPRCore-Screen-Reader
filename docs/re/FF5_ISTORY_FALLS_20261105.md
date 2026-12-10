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
The nearby listing for Istory Falls B6 had been derived from a different
event. Its native script transfers to the Rift. The map reader discards
only that false B6 arc.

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
