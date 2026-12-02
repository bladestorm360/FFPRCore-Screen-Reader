# FFV Catapult clue guide

## December 2 warp point after Gohn Meteorite

After winning the Gohn battle and hearing Cid and Mid explain the
intersection, the owner returned to the meteorite exterior at (12,12).
Storyline tried to reach a world-map cell in the same request and said
`No path` three times. The native preparation scene records bit 198 and
returns to map 307 at PointIn 3. The southern exit takes the party back to
world PointIn 24. The corresponding final briefings can also occur at
Walse or Karnak. Their own world exits use PointIn 12 and 9 respectively.

Storyline now gives the local World Map exit from those meteorites,
including their connected interior rooms. On the world map the same
objective picks Event 138 at (146,115). The game enables it after the
full briefing and accepts an on-foot approach. The installed world
terrain table resolves this exact tile from raw 49 to 6 before flag 996,
then to 20 when the briefing lights the warp. The route uses the same
conversion, including 20's ground access and lack of an airship landing.
The normal planner uses
the ready vehicle observations for boarding, flight and landing, then
walks to the actual event. That script takes the party to the second
world and records completion there.

The replay from the reported (12,12) position reaches the native south exit.
The deeper-floor replay reaches the same exterior, and the world replay
boards a parked airship, lands, and reaches Event 138 on foot. The fix
passes the 156-objective FFV suite and is included in the verified
[local description delivery](VISUAL_DESCRIPTIONS_20261119.md#december-2-verified-local-delivery).

### Directions after boarding

The follow-up log shows that newly requested directions aboard the
airship at (62,158) dropped the landing and walking phases, then said
`Already here` over the warp. The player landed at (145,115) and
walked east to trigger the scene. Event 138 now uses the mounted-to-foot
planner for both Storyline and Events. This forces a separate legal
landing and a final walking leg even when the request starts directly
above the event at (146,115). Normal coordinate-only waypoints keep their
own entry rules.

## December 2 the airship after a water landing

The owner heard `On Ship` immediately after landing north of the Wind Drake
at Walse. After reloading, only Ship and Wind Drake appeared under Vehicles.
The reader log records the party at (204,85), the sailing craft at (204,82),
and the failed Storyline requests to Karnak at (121,91). A replay with just the
Wind Drake reproduces the failure. Its movement and landing rules do not
provide a complete route to that contact.

FFV can switch the airship to a sailing model on a water landing. The
resident `sc_airship_to_ship` and `sc_ship_to_airship` scripts select inverse
transportation transfers. The installed `Current.TransfarShipOfFirstWorld`
and `TransfarAirShipOfFirstWorld` methods exchange flight 6 and sailing 14.
The native variants are 11 and 15 during the Ronka upgrade, and 7 and 17
or 19 and 18 in the merged world. The normal Ship, Fire-Powered Ship and
submarine have their own IDs and actions. The shared name producer now calls
the four exact sailing forms `Airship in sailing mode` in all 12 locales.
Movement speech and the Vehicles list both use that name.

The route worker matches the observed sailing model to its world and the
same story receipts that select the native takeoff script. On foot it
requires a real walk-on shore and the exact parked craft. Aboard it begins
at the current cell. For a single native action the route uses Confirm and
expects the exact flying model. The merged world's Take off or Dive menu
reads its actual highlight and waits for the player to choose. The Ronka
aircraft's Fly higher or Land menu also gets a manual route stop. The
existing flight, landing and walking planner
continues the trip. Exit and event reachability use compatible flight
terrain and shore rules. A plain vehicle selection still gives directions
to board the craft. A mounted Catapult event still ends at its own native
activation pad and the Karnak entrance still requires reaching it on foot.
The merged-world destination check uses the same receipt-145 pad
availability as event browsing. The native map initializer keeps this pad
available after the aircraft is upgraded.

The active-Walse replay takes four steps around the entrance and boards
the craft from the south. It reaches the Karnak entrance in 97 movement
steps. The selected route took 5.257 ms on the bounded offline worker,
with three searches and no world floods. The prior live failures took
331–440 ms of worker computation. The merged-world replay stops for
Take off and then reaches the actual Catapult pad. Ordinary Map Exits,
Events browsing, all 156 FFV Storyline objectives, the native landing
choice hooks and the autowalk suite passed.

The focused build verified 73 resources and 47 forwarded smoke exports.
Defender reported no detections in all 22 exact payload files. The Steam
FFV installation matches DLL SHA-256
`0583973d362160d9483f9543017dff9ebfc210fd1edb3d1da1a2a2dc008305be`.
The guarded installer verified 138 protected file states. Logs, resource
receipts and install evidence are in `build_check/ff5-walse-wind-drake-20261202`.
The owner's next game log confirms the sailing boarding announcement at
841404.171, flight at 841408.000, and entry to Karnak at 841428.796.

## December 2 Walse to Karnak Meteorite

The owner completed Cid's Walse encounter and left the meteorite. On World
Map the router still searched for Cid's interior cell on map 249. Backslash at
836902.218, 836938.390 and 836940.140 returned `No path`. The native contact
at World Map (121,91), entity 49, is a foot-only scripted entrance. Its
`sc_10010_to_30140` travel routine enters Karnak Meteorite at point 1. The
world leg now uses that entrance and the local leg resumes at Cid on map 249.
On the Walse exterior the same objective first uses the actual exit at (12,19).

The focused replay uses the Walse world arrival at (204,85), reaches the Karnak
entrance by flight in 89 steps, and resumes at contact 5 from the Karnak arrival.
The flight case took 2.127 ms on the test worker. The complete route from foot
with an observed same-tile parked Airship took 143.552 ms on the worker. Both
are offline timings. The earlier live failures computed for 298–399 ms. The
fixture covers the original Catapult return, post-Ronka landing and all 156 FFV
Storyline objectives as well.

All six Steam installations have DLL SHA-256
`e3a4c5da731ea77901de8c99416d20597f49cbc4387d7a5dbd4bf6b528d3f56f`.
The focused build checked 73 resources. Smoke forwarded 47 exports. Defender
reported no detections in the 22 exact payload files, and the guarded installer
verified the installed hashes and 138 protected file states. Evidence is in
`build_check/ffpr-walse-and-native-interactions-20261202`. Natural gameplay of
this candidate is pending.

## December 2 post-Ronka landing under Events

The owner confirmed Storyline gave `3 West, land`, then `land` over valid
ground. On the same flight, Events listed only Catapult Hangar at 834690.312.
The report also records the ordinary landing and the start of the native party
scene at 834705.109.

Events now adds one localized `Land the airship` marker on World Map while
airship 20 is occupied, receipt 74 is set and receipt 75 is clear. Its coordinate
follows a proved landing using the Storyline movement and terrain rules.
Directions recalculate from the current pose and stop for the manual Land
command. The selected marker survives a change in the nearest landing tile.
The existing Catapult Hangar event and entrances use their own native contacts.

The browse replay covered the reported return pose, current legal ground,
open ocean, both destination filters, cancellation, changed pose and expired
state. The two filter cases ran in 0.926 ms and 1.041 ms on the bounded worker.
Stopping the ocean search at the first eligible reachable tile reduced the
same 39-step case from 34.790 ms to 2.456 ms in the offline fixture. Storyline
passed all 156 FFV objectives. Evidence is in
`build_check/ff5-post-ronka-events-20261202`. This marker is included in the
December 2 Walse delivery above.

## December 2 first landing after Ronka

After Galuf and Krile left through the Gohn Meteorite, the owner was already
aboard the airship at World Map cell (62,163). The 830700.515 Storyline
request tried the Catapult pad at (205,202) and failed. The earlier Ronka
return left an additional prerequisite missing from the Storyline order.

The native return script `sc_e_0075_12` records receipt 74, removes the
old aircraft and spawns temporary airship 20 at the logged cell. Its
ordinary landing action invokes `sc_e_0076_3`. That starts the scene where
Bartz, Lenna and Faris decide to follow Galuf. The scene returns them to
the world map, installs airship 6 and records receipt 75. The Catapult
pad accepts the regular airship as defined by its native target mask.
Receipt 76 still belongs to Cid's note at the Catapult.

Between receipts 74 and 75, Storyline now finds terrain appropriate for
the temporary airship and ends with the native landing action. On valid
ground the directions can give the landing instruction immediately. The
existing scripted landing planner is shared with the Lunar Whale. Its
native landing command remains manual. The following Storyline request
uses the actual Catapult pad and resumes at Cid's note inside.

In the logged (62,163) position, the replay finds ordinary ground three
steps west at (59,163). The checked terrain includes the native post-Ronka
Gohn terrain projection. The bounded nearby flight avoids a world flood
at the cutscene return and took 1.349 ms in the offline worker replay.
The reclosed-switch route took 1.068 ms in the same build. The complete
Storyline, browse and remote-exit offline checks passed.

The focused candidate checked 73 resources. The smoke host forwarded
47 exports and Defender reported no threats in 22 exact payload files.
The installer checked 138 protected file states. FFV now has DLL SHA-256
`14c42ca87406f3b58711e979df4788accaabd70fb20e2ebfc4b70b7d68e57837`.
The evidence is in `build_check/ff5-post-ronka-storyline-20261202`.
The later owner log confirms the Storyline landing route and the native scene.

## December 2 Storyline switch after the guardian

With the treasure fix installed, the owner heard all 12 distinct chests
marked opened from the Level 4 save point. Storyline still failed there
at 829956.687 and 829959.875, with the crystal entrance selected and both
copies of the passage closed. The owner found the reachable switch on 646.
Native Confirm operated it at 829998.625. The route then reached Level 5
and the owner entered the crystal scene.

The existing switch guidance previously ended once the guardian receipt
was set. It now also serves the crystal entrance before the ending scene
receipt. From Level 4, if the current native door and the projected other
door are both closed, the planner tests the route to the switch first.
From farther away the ordinary path is tried first. The objective persists
through the switch interaction. The entrance on either connected Level 5
copy completes that same objective. The closure contact is still excluded
from ordinary treasure and switch travel.

The focused offline replay checks the exact save point (304,13,20), its
nine-step first leg to the real stair, the arrival at the reachable switch,
and the seven-step stair leg after the native opening receipt. The direct
intentional crystal path from Level 5 and the earlier King Tycoon and
treasure routes also pass. The reported save-point worker replay took
1.302 ms in the bounded harness. Live capture, queue and audio time are
outside that measurement. The new build's gameplay confirmation is pending.

## December 2 Ronka treasure inventory and cutoff

The native chest flags 110–121 identify 12 treasure chests. Level 2 has
one, Level 3 has three, Level 4 has six, and Level 5 has two. The Level 4
maps 304 and 646 share flags 114–119, positions, interaction layers and
native entity IDs. The Level 5 maps 305 and 647 share flags 120–121 in
the same way. The alternate rooms have distinct exits and switches.

The owner's later log records collecting 5,000 gil at 828016.718 in
Level 4. The local position was (41,24), south of chest 46 at (41,23).
The alternate-floor cache still called that chest unopened at 828022.625
and offered no route to its duplicate. In the same sequence the six live
Level 4 entries and the other six unique chests were all marked opened.
The verified 188-, 212- and 213-row announcements followed `Category: All`
in three gameplay sessions. Treasure Chests reached 18 on Level 4 and 14
on Level 5 when the remote results included a second copy of the live floor.

The inventory groups these eight paired chests by native flag. A local
entry takes precedence over a copied row so that the active chest's opened
state updates immediately. Selection can survive switching floor copies.
The planner verifies the corresponding chest on both maps by type, entity
ID, layer and cell before routing to the usable copy. Both directions and
Autowalk keep the original chest as the goal through intermediate stairs
and face the correct native chest on arrival.

In the earlier owner run at 826452.343–826557.171, the Level 4 switch
disappeared after use on map 646. A route to the original switch on 304
crossed Level 5 contact 50 at (23,14), which enters the crystal chamber
and closes the dungeon. Ordinary plans now exclude that exact contact
on both Level 5 copies, including route retries and cached walking paths.
Storyline selects the contact explicitly after the guardian using receipt
74, then guides the first airship landing when the scene completes. The separate
southern return at (23,28) still leads back to Level 4. The west stair at
(19,21) on 646 arrives at (15,15) on 647, on the chest side. From that
arrival, walk nine steps south and face south for the first chest. Walk
two steps east and face east for the second.

The focused `storyline_check` replays the reported gil chest through an
alternate-map selection, both west-stair chest routes and the intentional
crystal contact. It also checks that the post-guardian treasure and switch
backtracks cannot step on the cutoff. `remote_exit_check` checks all 12
entries in both All and Treasure Chests from all six chest-bearing map
variants. It verifies the live row wins and the selection survives a map
copy change. These are offline checks using the production baked geometry
and state model.

The owner requested a separate FFV deployment. The focused build checked
73 embedded resources. Storyline, browse and remote-exit checks passed.
The smoke host forwarded 47 exports. Defender reported no threats in the
exact 22-file staged payload. The installer verified 138 protected file
states and installed DLL SHA-256
`9929c0ec71c1fb615db7c89a9bd246b7f80b7dc7ab6e0b3bfd57563819ad383a`.
The previous verified candidate is reproducible from `b647cfa`.
Evidence is in `build_check/ff5-ronka-inventory-20261202`. Gameplay
confirmation of the new routes is pending.

## December 1 upper Level 5 stair routes

The owner took the one-step south exit at (25,12) on Level 4 to reach
the Level 4 save point in another part of the map. The exit arrives at
Level 5 PointIn 1, cell (23,2). From there the save point at (13,20)
and five chests in the eastern pocket were reported unreachable.
The geometry legitimately joins disjoint parts of both floors.

The offline replay reproduced the failure after arrival with both live
and projected blocker rules. The floor graph gave Level 5 exit 12 a
28-step score through a closed stair face. The step-by-step planner
could not enter that exit from the arrival pocket. It could reach exit 6
at (31,14). The indoor graph now uses the exact terminal movement
predicate for all eight neighboring positions. It preserves solid
obstacles, trap rules and movement direction restrictions. World exit and
vehicle searches follow their existing rules.

The corrected stair graph also disqualified the assumed approach to the
normal copy of the Level 4 switch. The upper maze reaches the connected
copy by Level 5 exit 20, which arrives at map 646 PointIn 14. The native
switch on that copy opens the stair to the King on map 647. From maps 304
and 305, Storyline tries the original King room when it is physically
reachable and uses the connected copy when it is necessary.
Same-dungeon guidance excludes world travel. Allowing the indoor objective
to search outside the dungeon made Level 1 direct the player back to the
gangway, while the gangway sent the player back to Level 1.

The final offline replay reached the save tile, proved the legal return
for all five eastern chests and followed one chest route to its endpoint.
Thirteen walking legs from the gangway reached the real switch with no
trap crossing. The checks also followed the last stair after the native
switch state and reached King Tycoon on either floor copy. Storyline,
browsing and remote exit checks passed. The smoke host forwarded 47 exports
and Defender found zero matching detections in the exact 22-file payload.
The FFV installation verified 138 protected file states and DLL SHA-256
`38a6a9dfc0ab1fae3c6edab48ea02436b52eeefa75e19f6bbafbc8f93edd6223`.
Gameplay confirmation of the new routes is pending. The focused build and
delivery evidence are in `build_check/ff5-ronka-floor-routes-20261201`.

The original gameplay references are 774975.953–774985.968 and
775045.781–775069.906. The before-change outputs are in
`build_check/ff5-ronka-return-chooser-20261201/save-reproduction.txt`
and `save-graph-diagnostic.txt` alongside it.

## December 1 airship chooser and Ronka return

The version with the initial takeoff cue announced that ascent was available
when the upgraded ship opened its flight chooser. The game subsequently
kept the pilot’s highlighted action in `selectedUp`. The two native choices
are Fly higher and Land. The reader announces the initial highlight and how
to reach the other choice. An accepted Up or Down movement reads the newly
highlighted choice. A repeated selection stays quiet. The game retains
Confirm, Cancel and terrain eligibility. When the lower arrow is selected,
the word “Land” announces that choice. The field announcement “Can land”
continues to reflect the native landing guide.

The native world action enables the two-step controller before `SetAction`
installs both actions and draws the highlight through `SwitchSelectAction`.
`OnKeyDown` uses that same method for Up and Down.
Confirm dispatches the action represented by the resulting selection bit.
Closing or cancelling disables the controller and clears the callbacks.
The reader observes these two existing calls for mounted world airship 11.
It reads the current choice on the native owner thread, keeps no menu
pointer or cached choice and schedules no repeated reads.

Leaving the exterior uses script 1132, whose world continuation restores
airship 11. Script 221 ascends again, keeping the recorded launcher and
cannon victories. At Lix, the owner’s route from (174,47) failed by searching
for a world exit to map 299. The actual parked airship was at (177,44).
Storyline now binds to the currently observed upgraded airship on foot.
When aboard, it explains how to choose and confirm Fly higher. On arrival
the existing native battle receipts continue to select the remaining action.

After the Soul Cannon, native exterior event 80 moves the party to the
gangway, map 633. The owner reached (13,4) on that gangway and the route
to King Tycoon was blocked by the real Level 4 door. On the normal Level 4
map, entity 58 runs switch script 2029 and hides its own actor and door
collider 78. The alternate Level 4 copy also sets ScenarioFlag2 slot 182.
Each copy's last stair arrives at PointIn 11 of its own Level 5, where
the King uses the same interaction.
Storyline preserves its King Tycoon objective while routing to the ordinary
switch. The live gate owns the local decision. When it disappears the
existing planner takes the stairs to Level 5. This is a single field
interaction and uses normal Storyline guidance.

The focused Storyline replay passed all six titles. The logged Lix re-entry
reaches the upgraded airship in six steps. The gangway replay reaches the
first interior stair in 18 steps. Both Level 4 copies guide to the switch
and then through their last stair to the King without crossing a side
return event. The landing fixture verifies the initial highlight, accepted
selection changes, native close and reopen, and independent terrain speech.
These are offline checks. The owner confirmed the earlier cannon fight,
gangway entry and original takeoff cue in the game log.

The focused production build verified 73 resources and the smoke host
forwarded all 47 exports. Defender found zero matching detections in the
unchanged 22-file payload. After FFV closed, the guarded installer verified
138 protected file states and the installed FFV SHA-256
`fbacf519a0098cd2594631a34308db209d84a81c7970d4ef85e0e1c0f902c6f1`.
The other five installations retained their DLLs. Gameplay confirmation
of these new changes is pending. The combined evidence is in
`build_check/ff5-ronka-return-chooser-20261201`.

## December 2 Ronka treasure backtrack after the guardian

The earlier gameplay run is 826452.343–826557.171. The party returned
to the connected Level 4 map 646 and used its adjacent switch. The
switch opens the southern passage and hides itself. Once it vanished,
Objects selected the duplicate switch on map 304. The route led through
map 647 and crossed the crystal-room event at baked tile (23,14).
That event starts the sequence that ends access to the ruins.

The offline route replay blocks that tile on both Level 5 map identities.
From map 646, the west stair at (19,21) leads to map 647 at (15,15).
Both Level 5 treasures are reachable from that landing. Nine steps south
reaches the tile next to the first chest. Two steps east from there
reaches the tile next to the second. The southern passage on map 647
has a separate return warp to Level 4 at (23,28). It clears the switch
flag and its continuation keeps the landing obstruction hidden.
The original map 304 switch has no reachable interaction tile from
the logged branch with the crystal event blocked.

Evidence is in the workspace's
`tools/map_descriptions_20261201/ff5-ronka-switch-safe-return.txt`.
This native geometry replay led to the treasure cutoff guard documented
above. It uses the installed map grid and state scripts.

## December 1 Ronka assault and ascent

The owner entered Ronka Ruins on map 299 aboard the fortress airship at
(16,22), layer 2. Storyline previously selected a contact from the hidden
Soul Cannon group. The owner then reached the eastern launcher of the
western pair and entered its battle. That real arrival anchors the replay.

The launcher events are entities 75–78 in the exterior map's native
`ev_e_0072` group. Each victory persists a separate ScenarioFlag2 slot
12–15. The last victory starts the reveal, which persists slot 16 and
selects `ev_e_0073`. Storyline uses a remaining launcher until all four are
defeated, then follows event 79 once the cannon is revealed. A save already
past the cannon skips those prerequisites. The exterior map projection
treats its exact startup explosion call as cosmetic. Its timer callbacks
play the explosion actors' animations and sound. The initializer's later
entity commands own the visibility and collision changes. After the cannon,
Storyline guides the player through exterior event 80. Its native script
dismounts the fortress airship and transfers to map 633. Normal interior
routing resumes from there.

Installed transportation row 11 has Up script 221, which flies to Ronka.
The keyboard and controller chooser receives the native Up action from
`WorldActionCommand` after Confirm. The reader says “Can take off” at
that opening when Up is supplied for the upgraded world airship. The
native landing guide continues to announce “Can land” on available ground
after observing native terrain eligibility. The new observer runs at the
chooser opening with native readiness checks and uses no recurring scan.

The focused checks passed 154 FFV Storyline objectives and the all-six
landing guide fixture. The Ronka replay covers the logged arrival, four
separate victories, a save with one launcher still active, the reveal,
the cannon, and the local step into the interior. The focused build
verified 73 resources, the smoke host verified 47 exports, and Defender
found zero matching detections in the unchanged 22-file payload. FFV
installation verified SHA-256
de1b481e7dd29f5a7423a9f43d9c8388df887f6d63f0a230f0e78c1383453b76
and 138 protected file states. Evidence is in
`build_check/ff5-ronka-launchers-20261201`. In the next run, Storyline routed
from (11,12) to the remaining west launcher at (10,12), then onward to the
launchers on the east. After the reveal, the direction from (16,16) was
“2 North” at 772647.328. The game opened the Soul Cannon fight at
772652.359. The post-battle entrance and the Up-choice speech await
in-game confirmation.

## December 1 scripted exits

The owner's log at 764652 shows a one-step south route from (10,9) in
Catapult Living Quarters, map 292. The target at (10,10) was listed as
Scene trigger. All three branches of script 437 first go to Catapult
Passage, map 291 PointIn 2. One branch then runs the native upgrade scene.
The default and alternate placements of entity 12 are both Map Exits.

The Catapult doorway at (22,13) on map 295 has the same distinction.
All branches of entity 8's script 198 first reach the hangar on map 296,
PointIn 1. The first arrival can start the airship scene. The existing
north Living Quarters door to map 294 and the other reviewed scripted
doors retain their native identity.

The other reported item is map 293 entity 17 at (18,12). Its script 2024
offers rest and moves the party only within that room. It remains in
Events. The save-point tutorial and conversation-only contacts also
keep their existing categories.

The identical-size rebake changes exactly three bytes, one existing exit
classification bit per placement. The earlier scanner replay failed all
three local and remote classifications. The reviewed record pins the
exact departure and optional continuation for each placement. The small
label refresh preserves prior manually corrected labels. Evidence is in
the sibling `tools/map_descriptions_20261201` directory and
`build_check/ff5-catapult-20261201`.

### Catapult Hangar and Airship

The owner's world-map vehicle interaction listing at 765304 was the
Catapult Hangar entrance. Map 1 uses script 1035 and map 19 uses script
1156, each with nine aircraft-only contacts around the landing pad. Both
retain their native aircraft restrictions and publish the localized
Catapult Hangar event name. The first-world script can start the Ronka
scene before the regular hangar arrival.

The owner's in-hangar listing at 765367 was map 296 entity 44 at
(35,5), one tile south of the party. Its manual script 1107 chooses the
first or merged world by the existing world receipt. The native
continuation boards the appropriate ship. Its row now says Airship
under Vehicles, and the interaction marker uses the same name. The
planner still directs the player to an adjacent facing tile for the
native interaction, with no automatic boarding input added.

The labels come from the exact identities in `tools/event_identity_reviews.json`
and the twelve-locale FFV catalog. Both live and remote browsing use the
verified event identity. The recorded contact and installed script/table
facts are in the same sibling evidence directory.

The focused check covers 391 contextual records, all 18 pad names and
both Airship projections. The route replay passes 98 assertions and 68
legs, including the initial hidden launch control and the observed
south-facing interaction in both world states. The smoke host resolved
47 exports. Defender scanned the exact 22 files with no matching
detections. The verified candidate SHA-256 is
`b2b9dfb73e829423c420bb8fb81f77acc5030e4c16c6ca6f25e3888586b6fb18`.
Installation was deferred while FFV was running. The verified combined
candidate below delivered this work. The separate candidate's reports are
in `build_check/ff5-catapult-vehicles-20261201`.

The urn and switch descriptions are verified offline in the map-description
worktree alongside the Gohn sightings and destruction scene.
[Visual cues and replay evidence](VISUAL_DESCRIPTIONS_OPENINGS_20261119.md#december-1-ffv-catapult-and-gohn-scenes).

### Return after Gohn's destruction

The owner's log at 766407, 766411, and 766412 recorded Storyline requests
from the first world after the destruction scene. The objective was the
conversation with Cid and Mid at hangar entity 45. A cross-map search
could not enter the aircraft-only pad and spent 393–509 ms on the worker
before returning No path. The log at 766506 reproduced the failure after
the player landed outside Jachol.

First-world receipts 67, 70, and 76 route to the landing pad at (205,202)
while the party is on the world map. Merged-world receipt 146 uses the
pad at (206,200). The fourth tablet enables that pad in the native world
initializer, even when an opaque terrain update prevents the rest of the
initializer from being projected. The normal vehicle planner uses an
eligible current or parked aircraft. Directions end with the native
landing action, then use the actual objective inside the Catapult on
the next request. The original approach through Gohn still enters by
the underground passage.

The first-world replay starts at (62,158), where the cutscene returns
control. Both aircraft variants reach the pad in 157 steps and take
35–37 ms of worker time in the throttled fixture. A separate replay
starts at the Jachol entrance with the airship parked one tile west.
The following leg starts at the native hangar's PointIn 4 and reaches
the conversation, with the earlier hangar introduction confirmed in
the owner's rotated log. Both merged-world craft variants pass.

The focused Storyline and contextual scanner checks passed, the smoke
host resolved all 47 exports, and Defender found no detections in the
exact 22-file payload. The guarded FFV install verified all payload
hashes and 138 protected file states across six games. The installed
DLL SHA-256 is
`a0710f24d9afd6ddc1b6726459240e8dcdb78323f96d79d6fef2499af8775a78`.
The reports are in `build_check/ff5-ronka-return-20261201`. Gameplay
confirmed the route at 768036–768058. The owner boarded near Jachol,
followed directions to the landing pad, entered the hangar, and reached
the conversation with Cid and Mid.

### Launch after the conversation

The owner initially stepped past the launch stance while approaching from
the side. The native control is used from the tile immediately north of it,
facing south. After stopping on that tile, the owner confirmed successful
boarding. The log records the Airship interaction marker at 768676, the
boarding at 768681, the World Map arrival at 768682, and onward Storyline
directions to the Tycoon meteorite. The owner kept the existing directions.

Source/focused **Closed, November2 UTC**. Complete bounded evidence and exact
frozen inputs are in build_check/ff5_catapult_20261102/completion.json. No new
DLL was built or installed for this checkpoint. The original all-six final
build/smoke/security/deployment and remaining FFV/VI audit stay open.

## Player behavior and native progress

Shift+G guides from the Catapult293 entrance and each resumed clue state. It
first tries the unpaid clue. Where entry/exit of the central bedroom crosses
the native rest contact17, it stops there and says to choose No if asked to
rest. The next native-ready event continues the guide. A player already on
that contact is never directed to stand there again. Arrival is not a progress
receipt. The initial push switch29 only offers a repeatable hint and is not
invented progress or a required clue.

| Required action | Entity | Native script | Completion flag |
| --- | --- | --- | --- |
| Examine planter |30|sc_e_0224_1|309|
| Read notepad |31|sc_e_0224_2|310|
| Examine urn |22|sc_e_0224_3|311|
| Read fallen book |23|sc_e_0224_4|312|
| Pull final switch, choose Yes |18|sc_e_0224_5|313|

Completed clues remain retired. Final313 finishes the guide and retires earlier
actor dependencies; No leaves it unfinished. Chest access is separately proved
closed before the complete native receipt chain and open afterward. Instructions
do not disclose chest contents. Six original instructions cover all12 supported
languages through the existing automatic/manual language selection. Shift+G
repeats owned advice during native menus/events; Ctrl+G cancels the guide and
its preview. Manual game interaction and native choices remain required.

The fallen book starts at staged home(-2,8), then native urn/initializer actions
place it at10,14 on the same layer. The existing exact ID/raw/type loaded-floor
capture owns its current pose. Native directions North/South read it; East/West
exit without312. The bake applies a source-hash-guarded mask5. Its only binary
delta is offset537171,15→5, in the unchanged791643B FFV bake. No collision cell,
trap, other object or map changes. Ordinary directions/browsing consume the same
mask and native current pose. The east pocket11,14/12,14 is disconnected after
the book falls and is not a valid arbitrary resume.

## Ownership, source and bounds

Original mod leaves are src/games/ff5/catapult_model.h/.cpp; resource author is
tools/author_ff5_catapult.py. They use the existing library_guide.cpp controller
and library::Plan result, without a second native owner or new hook. One
explicit/native-ready capture reads five scenario bits, five exact hidden
controls and current position. Final313 bypasses retired actor/position needs.
Missing/malformed/over-budget observation stays unknown. Layout/target work and
routing stay on the Navigation worker, using owned values only. No native VM,
flag/save write, game pointer or ordinary-movement control scan is added.
Native event bursts coalesce; cancellation/map epochs retire stale workers and
route continuations, including switches between the Library/Catapult leaves.

Source bindings are Map_20231_4 and exact scripts above, plus rest sc_e_0432 and
initializer sc_map_20231_4. Eight primary comparison programs and earlier7/UI-
opaque archives remain outside Git in ../tools/ff5_catapult_20261101/. Only
original tools, factual locators/hashes and guide data belong in this repository.
Native contracts reuse FFV DLL355bb0eccd3cf6a2cb70d48f2329379eb98d4b5085971d46985154a882dcfb17
and dump99239a856351c4cc7310bae2679af73085efebc765a00459b4d64cf088ee7aa3.

The rest-No path's UI call is Current.ChangeStateToEvent2B5700,240B SHA256
f06c5887afeefc2980c5db196a5d572d6f7c185a221ee2dd9ed98ef124ba8182. It changes
the main-game UI/input phase to Event12. The exact No path returns before
puppets, recovery, map or progress changes. Only this comparison call is treated
as navigation-neutral; the shipped general projector remains opaque for it.
Factual native body pins: ff5_catapult_ui_native_20261102.json. Source-bearing
body: external entry_ui_native.txt. --entry-ui --check verifies existing bytes
without re-export/execution. Existing map_transition.cpp native Event12 refresh
and entity_nav.cpp request_rescan own continuation after native control returns;
no special timer or new hook is needed.

## Completed evidence and preserved failures

Final frozen integration111.091s/454230016B, exit0/children drained; globally
serial enforced aggregate1GB,8.33%CPU/below-normal, finite1800s per target.
This is resource-throttled offline evidence, not measured game responsiveness.

-85 complete/native-prefix/re-entry episodes,229 actual operations, all six
 initializer occupant variants, both usable book sides, native No and chest gate.
-18 ordinary book routes and browse checks retain actual10,14/current identity.
-One actual FFV native controller:100 assertions, including retained Library
 lifecycle, bounded observations, no blocked-frame/movement scans, stale results,
 menu repeat, preview ownership, missing position and final native completion.
-2256 Library and60 Catapult plans in12 languages, plus malformed/unknown/cancel
 resources and translated native Mid continuation.
-Retained Library441states/1000edges/188observations,521 complete episodes/
 6946operations/210layouts/240walking regions/5431cells, zero dead states/loops/
 worker-native reads;12 physical root profiles/14 native hops.
-Shared static86 controls/52 recipes and exact Catapult/native/source/authors pass.

The initial fixture wrongly treated isolated east book cells as valid resumes.
The real entrance required an unrepresented rest contact, and the first guide
candidate could repeat a paid planter before leaving the room. Actual consumers
caught these; the completed guide retires paid clues and uses actual player
position for transit. The UI-opaque comparison and a fixture with impossible
313-only/fresh earlier flags were corrected from exact native contracts. Failed
reports/receipts remain in this evidence folder; the first27-failure raw report
was overwritten by the following run, so only its recorded output/resource
receipt is retained. Later18/19/24-failure reports are preserved separately.
They are not current passing evidence or installed payloads.

The preceding all-six PuppetCore.Ready dependency is separately source/focused
Closed:790 inputs/all27 consumers, completion in
build_check/puppet_ready_integration_20261101/. All six Ready producers activate
the target before each new body. The old omitted Show kept Catapult book23
hidden; the corrected compiler produces the visible10,14 book. That integration
preserved every authored map-state field/PC/actor slot and the accepted Library
design. Native pins: puppet_ready_native_20261101.json; raw bodies external.
Do not reopen those Closed designs for internal refactoring. Necessary new-leaf
integration must preserve the established owner/result/thread contracts.

Natural gameplay, audible/real-native/frame timing and final combined shipping
checks remain distinct and pending. No game launch, attach, runtime probe or
dependency installation was performed. The original45–75min estimate overran
because of the now Closed shared Ready dependency and exact entry qualification;
this finite player capability is now integrated. Next is Ghido's stone-chest
mechanic under the same all-six audit ledger, then remaining FFV/VI coverage.
