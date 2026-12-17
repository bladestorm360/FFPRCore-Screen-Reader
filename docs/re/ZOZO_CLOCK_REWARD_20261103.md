# Zozo clock, native choices and hidden reward

## December 17 clock choices by label

The owner's normal playthrough confirmed that the Weapon Shop lists the
settable clock as Clock with Zozo Inn as floor context. Autowalk reached the
Inn and the player reached the clock menu. The first and repeated guide
announcements still gave the numbered menu slots.

Both clock guides now identify the native choice labels for the three hands.
In English the labels are **(6:00)**, **(0:10)** and **(0:00:50)**. The
offline choice verifier checks the selected native message keys against the
game's message tables and the guide text in all 12 supported languages. The
model checks how the wording is delivered, and the controller checks repeated
guidance during the native choice without additional reads or routing.

The focused model and controller checks passed. The startup host resolved all
47 exports. Defender reported no detections on the 22 scanned payload files.
Defender exclusion status and a local signing certificate were unavailable.
The installed FFVI payload matched all 22 hashes and 28 protected file states.
Gameplay confirmation of the updated speech remains open. Evidence is in
`build_check/ff6-clock-choice-labels-20261217`.

## December 16 follow-up after quickload

The installed revision was active in the owner's new log. After a quickload
into the Weapon Shop, the scanner projected 18 floors and 92 remote objects.
The Inn's treasure appeared in the list, while the settable clock remained
missing from Objects. The log records the loaded Weapon Shop floor, without
the interpreter bank's own map and area values.

The first repair required the copied interpreter map and saved area to agree.
Its test assigned those values explicitly. Against that repair, the new replay
reproduced seven failures with missing or stale bank receipts across the Weapon
Shop and Zozo street. Both native MapInitialize branches clear map locals before
the Inn tests the clock score. The scan and route planner now supply the captured
field identity to the shared map-state resolver. For the Inn alone, projection
from another floor models a fresh score of zero, even if the interpreter still
tags its bank with the Inn's ID. The loaded Inn continues to use its local
state, including hiding the clock after the passage opens.

The route replay exercises the real connected-floor object projection and
selection route. The scanner replay supplies the exact baked projected actor
at the inventory handoff and exercises the Current Map Objects list through
selection. The object label is **Clock** and the room name is separate.

All five focused checks passed. The route replay found the clock in all five
origin and bank-state combinations. It also passed the original 13 cases and
four floor continuations. The startup host resolved all 47 exports. Defender
reported no detections on the 22 exact payload files. Its exclusion status was
unavailable and no local signing certificate was available. The FFVI
installation matched all 22 payload hashes and 28 protected file states. The
DLL SHA-256 is `ef3423f6b265cf65ddeb6a155b246a2f745b4ebdbacaa0cace810c0a936598af`.
Gameplay confirmation remains open. Receipts are in
`build_check/ff6-zozo-clock-followup-20261216`.

## December 16 clock missing from Objects

The owner's current log is in the weapon shop. Its cross-floor Objects list included the clue clock and left out the settable Inn clock. The replay reproduced both the missing row and the failed route when requesting that exact clock as an ordinary object. The Inn was already in the connected floor list, with its treasure chest listed separately.

On a fresh arrival from within Zozo, FFVI `FieldController.MapInitialize` calls `DataStorage.ClearMapLocal` before the Inn's initializer runs. On the installed native binary this is the same-area branch at RVA `30AD6E`, and it clears the map-local bank. The projection previously treated the remote clock's score as unknown, so its initializer could leave the clock's visibility undecided and the Objects list omitted it. The shared resolver now applies the verified fresh-arrival value for that score when projecting this room from another floor of Zozo. The loaded Inn still follows its native score, including hiding the clock when the passage opens.

That replay went from two failures to zero using matching map and area values.
The seven focused checks, startup smoke, exact 22-file Defender scan and local
FFVI installation checks passed. All 28 protected file states matched the
preflight. The later quickload exposed the remaining gap above. Receipts for
the first repair are in `build_check/ff6-clock-target-20261216`.

The old static solution correctly identified the clock and6:10:50, but ended
at an opened-door waypoint. The new sixteenth FFVI story recipe continues to
the actual hidden chest. Native treasure115 completes the objective on both
the solution floor386 and hint floor387, including a return after map-local
state resets. Contents remain type-only. The fifteen earlier story guides and
all five static recipes are retained unchanged.

## Native controls and progress

Map_30511_3 is386. Its real solution control is Entity11 at Ground7,20;
Map_30511_4/387 Entity3 is a message-only hint clock. The guide approaches the
real386 Point1 from the hint floor, then resolves current local actor state.
It never borrows map-local1 from another floor to declare the wall open.

Native sc_e_0299 starts local1 at zero. Its three selections have6/5/5 options.
Exact branch/counter operands prove that only zero-based menu indices 2/0/4
increment all three correct answers. All150 combinations are checked;
only that sequence reaches local1=3. Partial values1/2 are scores rather than
the current question, so the mod never mistakes a wrong answer for a menu phase.
The existing solution6:10:50 is preserved in all twelve supported languages.

The successful native sequence hides wall actors5–9, solution clock11 and the
inside contact event10, and moves animated wall16. The real initializer restores
their actual closed/opened state on entry. No baked wall or collision is removed
to manufacture a route. Chest14 is at Ground20,14 and owns treasure115; local3
alone, proximity, arrival at the doorway and the animation are not completion.

Native sc_e_0300 is a legitimate inside-opening contact that sets local1=3 and
opens the same wall. A native Point2 arrival is already on the reward side.
The guide retains ordered clock/reward candidates so the production worker can
choose the actually reachable operation. Closed-side chest routing fails;
open-side clock routing fails after the clock is hidden; a player already behind
the wall reaches the chest without a detour through the outside control.

## Controls, ownership and bounded work

Shift+G provides the current route and instruction. At the clock, it names
the choice for each hand. While the native choice/dialogue owns focus,
Shift+G repeats the last successfully published instruction. It does not route,
advance the menu, read flags, submit a worker or suppress repeated speech.
The existing bounded512-character owned solution cache is extended only to
exact386/Entity11, alongside the accepted466 tomb control. Other destinations,
the hint floor, the chest and changed map/load contexts cannot inherit it.
Stop and existing request-generation guards still retire stale output.

The model and actual route computations continue on the existing Navigation
worker with owned flags/positions and immutable bakes. No native hook, pointer
transfer, timer, polling, game input, shared gate/vehicle change or new flag
observer is added. The existing native treasure snapshot supplies115. Normal
native field readiness and the controller retain phase ownership.

## Evidence and verification

Primary native bodies stay external in ../tools/mapdump/ff6_scripts.jsonl.
Factual source hashes, choice positions, native local and treasure receipts are
in zozo_clock_native_20261103.json. Original source author/choice verifier and
the exact ten-discovery semantic author are in tools/author_zozo_clock_guide.py,
tools/zozo_clock_choice_check.py and tools/review_zozo_clock.py. The remaining
six Zozo story/reward candidates are explicitly outside this finite clock slice.

The real production planner passes12 entrance/local/closed/opened/inside-resume/
ordered-target cases and two complete floor continuations. The actual model
resolves282 identities without failures. Actual controller and shared input
checks pass, including repeat without native flag reads/routes/workers, changed
goal/floor/load rejection and all earlier tomb/roof/Owzer cases. All89 static
controls in52 recipes remain covered. Full source/locale/native-name/wiring,
all150 choices and earlier guide/catalog/review preservation checks pass.

The first route fixture incorrectly requested the remote clock directly from
387, whose remote local state is unknown, rather than the authored real entrance
waypoint. Its two failed assertions remain archived. Correcting the fixture to
the actual shipped recipe passes all cases without a production geometry fix.
The initial15–20min source proof completed; full focused integration extended
the slice for actual consumer/controller/input checks, without a new design branch.

Focused integration122.781s/444719104B and source/preservation18.481s/285908992B
both exit0 with children drained under shared admission, aggregate2GB/25%CPU/
below-normal/one worker. These capped fixture figures do not establish actual
game-frame, usable navigation or audible response timing. No game, probe,
new native DLL, installation or agent was used. Exact evidence is in
build_check/zozo_clock_20261103. Combined native output/security/delivery and
natural gameplay remain pending; the source/focused design is Closed.

Ten exact original discoveries bring coverage to822 logical/854 physical;
350 FFV and481 FFVI candidates remain. This does not close the broader audit.
The current16-guide bounded model capacity is full; any actual additional guide
must retain a finite validated bound and all earlier model coverage.

Use Shift+G from either clock floor. In English, choose (6:00) for the hour
hand, (0:10) for the minute hand and (0:00:50) for the second hand.
Shift+G can repeat this instruction during the choice.
Once the wall opens, request guidance to the chest and collect it. Completion
must follow the native collection, and returning with the chest already opened
must not ask for the clock again. No hidden coordinates or visual inspection
are required. The separate user-requested FF3 door/key regression verification
follows this slice and does not require replaying FF3.
