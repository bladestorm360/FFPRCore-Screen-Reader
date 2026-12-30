# FFVI Solitary Island: fishing, both outcomes and the raft

Source/route/controller/shared integration/documentation are Closed. No Main
DLL, installation, game launch or live probe. This
five-discovery slice does not finish the broader all-six audit.

## Exact source and responsibilities

`solitary_native_20261104.json` records44 current script hashes and93 physical
facts for upper island190, cabin191, beach192, cliff193 and raft room597.
The room names are Map_20290, Map_20291_1, Map_20300, Map_20310 and
Map_20291_2. Map194 is unrelated; the Sabin-scenario area named Cabin73/74
also remains a separate pending scope. Extracted scripts remain in the
established external Solitary context archive, outside every Git tree.

`author_solitary_guide.py` owns the original recipe; `modtext_solitary.py` owns
four instructions in all twelve supported languages. The recipe's guidance
metadata exposes the catch, reroll and feeding steps to Navigation Puzzle Guidance.
`solitary_passage.py` and `author_solitary_passage.py` own the exact manual
departure/landing correction. Extension requires current source fingerprints,
actual player poses, route checks and previous-data preservation.

## Fishing loop

Shift+G goes only for the fastest fish, beach NPC 16. It uses movement-speed
entry 26 and gives a 32-point benefit. Scenario 549 selects its spawn, and catch
receipt 301 sends the guide back to Cid. When the fast fish is absent, Cid's
normal interaction rerolls the spawns. Feeding consumes every carried fish,
including any catches the player collected independently. Both native story
outcomes are guided.

The guide waits for native field control after rerolls, catches and feeding.
While the fastest-fish step is active on the beach, it uses the normal native
interaction observer. The build-matched FFVI field Player update calls
FieldController.UpdateObserver and InteractiveTargetObserver.SearchInteractiveArea.
With Autowalk enabled, the guide retakes ownership when normal field control
returns on the beach or in Cid's cottage. Publishing the final Autowalk leg
arms that exact contact. The input callback reads one bounded actor position
per settled frame. A valid planned step can still advance during an
unavailable live position, subject to the normal native movement validator.
At a stale approach the guide requests a fresh route from the settled
position. The route worker receives copied cells. Temporary misses retry at
intervals of at least 120 milliseconds. Pressing Shift+G during an active
contact leg replaces its pending route with a fresh request.

As soon as the fish is adjacent, the walker faces it through native input.
The observer verifies the candidate, action availability and live tile on the
next owner frame. The native controller must queue an event for the exact
actor before the guide releases the walk. If the fish leaves range or the
game declines Confirm, the chase continues. The same one-shot field Confirm
opens Cid's conversation for feeding or a reroll. Both contacts work with
Auto-interact off. The guide leaves dialogue input with the player. Turning
Autowalk off, stopping the guide, leaving the map and entering battle retire
an outstanding contact. With manual directions or audio navigation, the
player handles movement and interaction.

The December 30 player log reached the fish and spoke “Arrived” before the
guide armed the beach contact. Later attempts kept planning from the same
tile with no intervening movement. The ready handoff now arms the contact
on each destination floor. The replay also covers a missing live position
while a valid route edge exists and rejection of a cancelled planner result.

The next December 30 log showed the beach handoff and two calls to the
player action routine for actor 16, without a catch. The installed FFVI
GameAssembly, SHA-256
`0029a22ed933aa3b6ea3b1290060502267f514d61ba6e6619308d844557f2ffd`,
shows that field Confirm looks up a candidate and requests its event task
before playing the player action. The field key controller's Confirm entry
is at RVA `0x5F4F60`. The guide constrains the key controller's lookup to
the observed actor. The touch-route controller uses its interactive-entity
action at RVA `0x5FCE40`. Both paths use the queued task returned by the
entity event request at `0x2F5330` as their receipt. After a refusal the
next attempt is spaced by at least
60 milliseconds. Native catch flag 301 still determines progression to
Cid. The offline trace is in the external `ff6-navigation-native-20261214`
research folder. Replay coverage includes the rejected action, a settled
native Confirm, both manual contacts, and preserving Cid's dialogue.

The December 29 route replay passed 36 assertions, including a reroll with
only slower fish and a fastest-fish catch while the player holds an ordinary
fish. The native owner fixture passed the observer identity, current range,
action availability and Auto-interact-off checks. The guide fixture passed
cancellation of a queued Confirm and one Confirm per catch window.
[Verified FFVI installation](../SECURITY_AND_DISTRIBUTION.md#december-29-ffvi-fastest-fish-guide).

An optional recovery assist now appears during unresolved fishing in Mod Menu →
Navigation. Turn it on and talk to Cid to use the native recovery scene. The
manual guide remains available. [Recovery assist and checks](FF6_THAMASA_CID_20261229.md).

The December 30 gameplay log reached the active episode and heard “No
puzzle guide for this map” in Cid's house and on the beach. Shift+G had
become navigation-only while the fishing steps still used the old Other
classification. The three fishing steps are available with Navigation Puzzle
Guidance enabled. The guide ends when either native outcome resolves and
field control returns. Entry announcements use the same outcome receipts.
Storyline handles the remaining journey. The route fixture exercises the
Shift+G policy for the cottage, beach, reroll, feeding, and both outcomes.

Field interaction and Pathfinder call actor 16 Fastest Fish, actors 17 and
18 Slow Fish, and actor 19 Fast Fish. The beach initializer gives actors 17
and 18 the same movement-speed entry. Storyline Spoilers uses the existing
localized fish names. Label lookup uses the exact actor and raw name on map
192. The same identity still owns each route, catch and health effect.

## Both story outcomes and the existing hidden-passage gate

Actual recovery305 opens the later route. Death525 instead sends Storyline to
the correct dead-Cid actor8, then the cliff's bird1 after the full307 arrival,
then back from the full bird scene308. The bird is a current native scene actor
selected by627_2, not a permanent initializer group. If that actor is unavailable,
the alternative is Cid8's actual repeatable cliff scene rather than a fabricated
bird respawn. Letter629 is an optional clue with no native completion receipt;
reading it is not invented as an additional story gate.

The original cabin-to-raft gate is already correct. Ordinary directions to
raft room597 are Story gated before the real outcome and become valid after
recovery305 or the complete death/bird outcome308. This state/geometry is
preserved. Storyline routes through the actual hidden passage to animated
raft3, then gives the manual boarding action.

Source poses used by the replay checks include recovered player99,39 in the
cabin (baked9,15); cliff34,25 with the exact16,0 crop (baked18,25); and the bird
scene's final native14,9/layer2 on the beach (baked Ground1). Guessed crop origins
are not arrival evidence.

The narrower island episode takes precedence on shared World2 only while
297 is set and306 is unset. It is inserted before the accepted broad Gerad
episode without changing the older recipes or their relative order. After306
World2 returns to the existing next episode. The island controller's completion
is armed by its native306 receipt and waits for field readiness; an intermediate
beach/world/cliff scene cannot finish it.

## Full ordinary raft crossing

The old graph companion for animated raft3 stopped at beach192/1 and was
classified as a trap. The complete native recovery branch0626 and death
branch0630 both continue through their beach staging, common world626_2 and
full626_3. Actual player control resumes on World2 at146,212, with306 set.

One exact existing companion now represents that complete manual ordinary
crossing and one synthetic PointIn records the factual final pose. All physical
actors, terrain, transport grids and older arrival records remain unchanged.
The actor is AnimEntity, not Entity; qualification asserts its actual type,
identity, source bodies and native all-side interaction mask. No automatic
boarding, native input, movement or flag write is performed.

Regular directions from the unresolved cabin remain blocked. Directions from
the real raft room use the full World2 arrival, retain the final destination,
require manual interaction and report no trap. The final pose has an ordinary
walking continuation to the actual Albrook world entrance. The exact manual
crossing census becomes111; previous89 directional crossings are unchanged.

## Verification limits and retained findings

The actual guide/model, owned capture/production route planner and native-owner
controller pass36 route assertions and the current669-identity guide check.
The route replay covers tasty/ordinary catch loops, reroll, held-food handling,
unknown spawn state, independent type preferences, both outcomes, the real
cliff/bird poses, hidden passage, manual raft and actual final walking route.
The controller holds through both full intermediate scene chains until ready306.
The later animated magicite also passes early353 rejection, valid uncollected
cross-floor routing and normal removal after471. It remains an ordinary pickup,
separate from the fishing solution, with type-only collectible naming.
These are source/fixture checks, not gameplay or audible-response measurements.

Preservation compares all638 room geometries, native objects, masters, all map
state, previous arrivals, all29 older guides and the full prior FFVI catalog.
Only the reviewed raft companion/one landing, one complete guide and four
localized instruction keys are changed. No timer or HP reader is introduced.

Retained failures include the initial shared-World2 episode overlap, an
incorrect cliff crop in the fixture, accidentally duplicating the fixture's
conservative bird when adding a positive current observation, and assuming
the raft was Entity instead of its actual AnimEntity. The exact type mismatch
stopped authoring/baking before writing the output. Production's unique-NPC
identity guard was preserved; only the inaccurate fixture was corrected.

Current all-six state/router checks and five exact semantic decisions pass,
including exact111/89 manual/directional census. Exact hashes, capped resource
receipts and preserved reports/executables are retained by the slice completion
receipt under broader_audit_20261104/solitary_completion.json and the scope's
final_* evidence files. Combined build, smoke/security checks, guarded deployment
and user-side gameplay confirmation remain pending after the broader audit.
