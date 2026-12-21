# FFVI Imperial travel and party mechanics

Source/focused verification complete; no Main DLL, installation, game launch
or live probe. This is one finite sixteen-discovery slice of the broader audit,
not completion of the all-six assignment. Sol only. Flight performance remains
outside scope; the change below corrects travel validity.

## Source ownership and exact controls

The frozen discoveries are Vector5, Imperial Observation Post5, Albrook3 and
Blackjack3. The two frozen inventories and their source fingerprints remain
unchanged. `imperial_travel_native_20261104.json` records119 exact script hashes
and233 physical actor facts. Original extracted scripts and nine current native
functions remain outside every Git tree in the established Imperial context
archive. No recovered implementation or game-code snippet is included here.

`author_imperial_state.py`, `author_imperial_guides.py`, `blackjack_passage.py`
and `vector_passages.py` validate those identities before deriving metadata.
`review_ff6_imperial.py` owns the sixteen semantic dispositions. Unrelated
previously Closed designs remain unchanged.

## Vector: complete navigation guide and actual factory variants

`vector_infiltration` is Navigation guidance on map 143 before scenario 194.
Shift+G and Storyline route to the Returner (entity 61). The approach
instruction names him. After contact the game asks if the party is ready.
An active guide says “Choose Yes” once the verified question's native options
are visible. The regular choice reader speaks the option the player browses.
The guide waits for
the game's acceptance receipt (local 1) before routing to crate 60. It then
routes from the crate's final landing to factory entrances 28 through 30.
The existing eligible-map entry notice and independent puzzle-type preferences
apply.

The crate's final player pose is57,34 Ground. Earlier Upper positions in the
choreography are not valid arrivals. One exact graph-only same-map passage and
arrival override represent the manual native operation; collision grids and
physical actors are unchanged. Native523 is its receipt. Guard aftermath0375_1
resets523/local1, so the guide returns to the real distraction instead of using
a stale crate step. Unknown local state cannot fabricate success.

Three exact0375 detection regions and their three stationary guard puppets
70/71/72 now block onward traversal while selected by the native initializer.
Their battle aftermath resets the bypass and places the player back outside;
their ordinary interaction is not an unlocking action. Normal factory
directions are Story gated before the real distraction, then use the actual
crate landing after Yes. The old man and the actual manual controls retain
valid approach paths. This also prevents the generic NPC-approach fallback
from implying that talking past a fixed guard opens the factory.

Three exact entrance actors115/116/117 use1109. Native194 chooses396/1 before
completion and643/1 afterward. The bake now retains both variants at each real
entrance; six destination-qualified guards require known state. Unknown194
certifies neither. This does not globally prohibit map396 after194: a different
internal staircase may legitimately reach it. First infiltration completes at
the actual ready396 arrival. The accepted factory passage design stays intact.

Vector0405's three frozen aliases are one ordinary automatic reunion, not three
puzzles. Its full178/179/119/world-camera/395/155/156 chain leads into the
controllable Esper World flashback after195. That separate frozen discovery
must still be reviewed; this scene does not finish the whole Terra quest.

## Observation Post: actual party selection and pushback

The complete native162 initializer establishes these distinct cases:

| Native phase | Actual onward condition |
| --- | --- |
| Before207 | Soldier0350/0352 still returns the player outside after victory. |
|207, before225; Terra absent |0440 pushes back to World1/28. |
|207, before225; solo Terra |0441 pushes back to World1/28. |
|207, before225; Terra plus another member;217 unset | Five0442 regions own the allowed scene. |
|207, before225; qualified party;217 set | The first scene is finished and passage is open. |
|225 onward | The party requirement is retired; later native groups apply. |

The Terra/solo checks precede217. Missing Terra on a repeat visit remains a
real restriction until225;217 alone cannot open it. Two exact previously
unsupported initializer branches now read owned Terra/member inputs. Twenty
exact *blocked* soldier/missing-Terra/solo actor identities are barriers under
normal group selection, including with NPC avoidance off. The five allowed0442
regions are never substituted for these barriers. Unknown party inputs retain
possible pushback rather than certify onward travel. Explicit physical control
goals keep the established manual-approach behavior.

`imperial_post_party` is Other guidance, selected only after207 and before225.
It explains that active Terra and at least one other current character are
required, routes a qualified party to the real scene, and waits for ready217.
The completed predicate retains the party requirements on repeat visits. The
Other toggle controls this solution independently of Navigation guidance.

Canonical Terra1 and the current member count are copied in the existing
bounded FFVI role pass; no additional getter, roster scan, hook or polling is
added. Reserve ownership is insufficient. The exact native character/member
branches B5B680/B5C600 and counter7C6620 use the same current-corps/nonzero-member
semantics. Missing/unfinished/oversized/empty input remains unknown. Both new
owned values participate in the route-state signature.

## Albrook: local pushback and ordinary voyage preparation

Albrook125/Event74's0426 trigger pushes the player to43,23 or45,23. Its exact
active footprint is now an obstacle even when ordinary NPC avoidance is off.
There is a real route around this local guard: the entire port must **not** be
marked closed. Native257 or284 removes the group. The acceptance check must
preserve the alternate route and verify that it avoids the active trigger.

The voyage sequence is ordinary native story interaction. Leo0512 owns263
and, when needed, the Shadow naming introduction28. The full inn-rest callback
owns264; ship arrival0515_2 owns265; the Celes/night continuation owns266; the
later Leo0517 conversation owns267; and0518_1 owns268 after Shadow joins and
the actual world transfer completes. The ship variant623 initializer selects
these native phases. Approaching an earlier Leo NPC cannot grant a later
receipt or create a general travel edge. No additional puzzle answer or whole
story walkthrough is invented from ordinary dialogue/resting.

## Blackjack: manual flight from the actual saved aircraft

The former119/Entity9 graph companion incorrectly treated World PointIn1 as
the final flight arrival. That point is Narshe; native BJoutboard instead runs
OnTheVehicle4, which places the player at the actual Blackjack. A new exact
source-qualified flag excludes this fallback edge from every generic graph
traversal. The physical control and its initializer visibility are unchanged.

The worker proves the continuation using one owned future context at the saved
enabled craft4/world1 cell, then returns only the real current-floor approach
and manual flight action. It retains the final destination and actual pending
arrival. The route ends at the helm interaction. The shared choice reader
speaks Take the wheel and the other options as the player browses the menu.
The guest903-unset branch has no menu and uses its native SetVehicle22,93.
Unknown ownership or a missing owned-aircraft pose cannot invent a departure.
Exit eligibility and selected directions use the same reviewed expansion.

The existing ready saved-vehicle reader is extended only to FFVI craft4/world1.
It checks owner/readiness, existing singleton state, exact resolved fields,
at most32 records, actual enabled ownership, finite in-range cells and the
matching transport master. It does not clone/create native state, transform an
unloaded actor, serialize data or retain a game pointer. Captures request it
only for eligible map119 route/exit contexts; FFIII's accepted reader remains
unchanged in behavior. Other games abstain before accessing native state.

Exact current native vehicle functions are archived externally with DLL/dump
hashes: OwnedTransportationData Position48F870, MapId486A10, Enable48F750;
SetPositionToTransportation309830; ConvertEntityPositionB34700; and
OnTheVehicle2EFFA0. The save producer converts world positions through the
map accessor's cell conversion; saved X/Y are grid cells. The native boarding
operation uses the actual loaded craft pose after restoring that saved data.

The two0347 captain aliases are automatic negotiation/coin scenes. Their whole
script contains no Select; party composition only changes dialogue. No player
Heads/Tails puzzle is invented. Full119/575/world1/24 continuation owns178.
The separate Floating Continent option retains the accepted guide and actual
three-member selection round trip. This slice does not reopen that design.

## Verification and extension boundaries

Focused checks use actual owned readers, guide/controller code, state VM and
production routing against the real bake. They are fixture evidence, not
measurements of game-frame lag, audible response or gameplay confirmation.
There is no new periodic work or native call in the routing worker. Cancellation
is retained; the dynamic flight expansion has one source/future/control path
and cannot recursively board another119 departure.

Two new instructions are localized into all twelve supported languages,
including the actual localized canonical Terra name. The previous27 FFVI
guides and full prior FFVI catalog are preserved. Preservation also compares
all638 room geometries, native objects, transport grids, masters, previous
arrivals and all state outside the explicit source-qualified repairs.

Retained failed fixtures distinguish implementation findings from test errors:
visibility-only versus consumed factory availability; strict unknown guards;
an absent dynamic marker when the ordinary baker path did not call reviewed
entry flags; a guessed non-entrance Albrook target instead of actual138,203;
missing143 coverage in the controller's test facade; and an incorrect whole-
port-closure assertion despite the real alternate route. None was installed.

The final ordinary-route check also caught a misleading NPC-approach prefix
before the factory distraction. Exact stationary guard metadata fixes that
case without omitting real NPC collision or reopening the NPC-routing design.
A separate browse fixture initially put the remote map in the destination
field; explicit named fields corrected the test, not the routing contract.

Final evidence:120 Imperial route assertions;19 actual Terra/member reader
assertions; the actual saved-aircraft reader;659 guide identities and current
native-owner guide controller; all-six state VM and production-route suites
pass. Sixteen semantic decisions,638-room preservation and two keys in all
twelve locales pass. This verifies representative source/state/route behavior;
it does not certify game-frame or audible responsiveness.

`build_check/broader_audit_20261104/imperial_completion.json` retains source
hashes and resource receipts; reports and executables are copied under
`ff6_Vector/final_*` before another slice can replace the common outputs.
Full combined build, smoke/security checks, guarded deployment and user-side
gameplay confirmation remain separate and pending.
