# Esper Cave navigation and Thamasa story conditions

## December 29 selected treasure routes

The local log shows all three reported failures after the entrance chest
was opened at 80262.328. The user was on map 422 at baked cell (9,23).
The remaining chests are 423/8, 427/4 and 428/4. The entrance from 422
lands in a different section of map 423 from chest 423/8. Its shelf is
entered from 424 at map 423's PointIn 3.

Browsing, directions and Autowalk use the same selected-chest planner.
It first checks the current walk, bridge and pit connections. When a
scene blocks onward travel, the planner proves the approach to its actual
contact. The two Relm sightings are used only where they block the walk.
The statue scene opens the battle contact. The battle continuation opens
the three return pits into 424. The original chest remains selected through
those contacts, the battle and each real arrival. The final leg faces the
selected chest using ordinary treasure interaction. The guide keeps its
existing navigation-only policy.

The route fixture covers all three chests from the reported cell and the
original cave entrance. It advances the actual transition receipts and
checks the statue and post-battle player positions, the pit landings and
the final chest interaction. A chest reached from the far side has a direct
route even if the fixture omits earlier receipts. Both the recipe regression
and the selected-chest regression use the existing bake. The native
Autowalk fixture covers Gimmick entry before exact script acceptance and
replanning after field handback. [Natural play](../TESTING.md#december-29-ffvi-esper-cave).

### Autowalk after the second sighting

The local log shows the route to chest 423/8 reaching Esper Cave 2F at
83626.546. The second sighting returned control at 83627.015, with its
moving actor temporarily at (26,28). The planner found a 16-cell safe
approach ending in an NPC wait. The cave chest planner discarded that
result and Autowalk said “No path” at 83627.078. The same destination
planned a route to the statue chamber after the passage cleared.

The cave planner accepts the proved waiting prefix and keeps the selected
chest. Autowalk ends movement at the wait stance and uses its existing
bounded refresh to continue. Directions describe the wait without naming
the character. The focused route replay injects the logged actor after
the second sighting, holds the obstruction through two observations and
then follows the route to the same chest. The native Autowalk replay
exercises zero movement during the wait and automatic continuation.

## December 29 cave guide and floor listings

The player log records entry on map 422 at 78723.375, Thamasa contacts in
the cave list at 78724.703, and “No puzzle guide for this map” at 78737.781.
The existing recipe was classified as Other. Shift+G uses the navigation
policy, so it could never select the recipe. The navigation classification
now covers the approach, bridges, statues, pit branches and meeting. At
Ultros, it routes to the battle trigger with the ordinary approach text.

Floor browsing followed the native meeting's scripted transfer from map
430 to Thamasa map 180 and included the town's NPCs and doors. The cave's
other-floor list now stops at that transfer. The meeting itself stays in
the list and the transfer stays in the route graph for native continuation.
The decoded bake identifies the meeting as actor 24 and a scene warp to
entrance 1, distinct from the ordinary scripted exit records.

The original production fixture reproduced both reports from map 422 with
the post-Thamasa receipt. The regression exercises the guide under the same
navigation-only policy as Shift+G and follows its next steps through both
treasure branches and the meeting. The affected map bake is reused.
[The focused checks and FFVI installation passed](../SECURITY_AND_DISTRIBUTION.md#december-29-ffvi-thamasa-and-esper-cave).

## Original guide and native investigation

The twenty-seventh FFVI story guide follows the initial cave journey after
native276. It covers the two initial Relm approach scenes, the statues, Ultros,
both pit-branch treasure chests and the final Esper meeting. The sightings are
navigation cues, not requirements imposed on the later game scripts; after
actual statue279, a missed sighting never sends the player backwards.

Actual receipts are277/278 for the sightings,279 for the statue information,
280 for the completed battle and281 for the full return to Thamasa. Battle
entry or280 cannot finish the whole guide. The two treasure objectives are
427/4 and428/4, with native receipts148/149; contents are not revealed. The last
physical objective is430/24. Its native scene changes to180 and the full return
callback supplies281. The established ready-state completion owner handles
this receipt without a new hook, native read, timer or worker protocol.

The Ultros step gives the solution to the portrait mechanic: when Relm joins,
use Sketch on the enemy. The exact native battle asset sc_b_0547 owns the
Relm-entry scene, portrait dialogue and subsequent mode-dependent battle exit.
The instruction is supplied before entering that battle, using the existing
story-guide pattern for native special-command encounters. It is classified
as non-navigation guidance; the other cave operations use navigation guidance.
Disabling a type suppresses its current unsolved operation rather than skipping
its native receipt. Ordinary battle commands/targeting are unchanged.

Three bridge controls0543/0544/0545 were missing their manually operated
same-floor connections. Each actual player script performs an absolute Lerp
then two steps South. New source-qualified metadata retains its real control,
native interaction-side mask, current layer and final landing. No collision
grid or physical object is rewritten; the normal worker supplies the route
and player-operated crossing action. Native interaction remains manual.

The three pits0548/0549/0550 return through native PointIn7/8/9, followed by
eight South steps in the actual continuation. The maintained trap data already
had all three correct final landings. They are verified unchanged. An initial
new author duplicated those existing records; the focused one-arc-per-pit
assertions caught this before installation. Only those new duplicates were
removed, preserving the original data and its accepted design. Necessary pit
falls retain the existing minimal trap warning; no trap-free route is claimed.

Thamasa's five remaining discoveries are ordinary native story/information:
boy269 and woman270 are optional scenes, introduction271 includes ordinary
Strago/Relm naming and returns through180/8, and Strago273 joins/recoveries
before the actual412/1 start of the existing burning-house guide. Gung-Ho's
native283 conversation requires active Strago8; the alternate dialogue does
not set283. This changes the conversation receipt, not the validity of routing
to the NPC. No NPC path gate, duplicated rescue guide or Ebot redesign is added.

Authoring and safe extension use tools/author_esper_guide.py,
tools/author_esper_passages.py and the existing owned story model/controller.
Factual esper_native_20261104.json pins119 episode scripts,318 physical facts
and one exact battle asset/bundle. Source-bearing scripts and battle data stay
outside Git. The one new instruction has all12 translations with canonical
localized Relm and the actual rendered Sketch command name. Explicit puzzle
type metadata now covers90 recipes/native policies across all six games.

The completion receipt under build_check/broader_audit_20261104 records exact
current-source checks, preservation, failed attempts and finite resource limits.
Fixtures use representative owned positions and native receipts, not actual
game movement or audible/frame measurements. Combined DLL, smoke/security,
guarded installation and natural gameplay confirmation remain separate. No
game execution, runtime probe, new native hook or input automation is used.

The current full journey passes31 assertions/29 actual-bake legs, including
both treasure branches, all three individually routed bridge approaches and
the full final meeting. Twelve legs describe routes with necessary later pit
falls; five manual phases include the bridge tests. The current model passes
649 physical identities and the current controller passes its retained actual
producer/cancellation/completion checks. Performance numbers from throttled
fixtures do not certify actual game responsiveness. Preservation checks also
retain all26 previous story recipes and the entire prior localized catalog.
