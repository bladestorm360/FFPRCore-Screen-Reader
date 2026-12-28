# Imperial Palace Storyline and timed soldier tour

## Current behavior

Storyline handles the escort and Emperor Gestahl. Shift+G becomes
available after the native four-minute timer starts. The tour guide
offers the 24 soldier contacts and omits each soldier after their own
conversation receipt is written. The next guide leg follows the ready
field return after a conversation or battle. Existing Autowalk and
Auto-interact settings control how the player reaches and talks to each
soldier. Fight or answer a prompt using the game's normal controls.

The guide finishes when all 24 contacts have receipts or closes when
the native clock ends. The timer and native events retain control of
the tour and banquet. Storyline covers the tour exit, the resumed
banquet after the break receipt, and the final scene on map 166. The
normal dialogue reader announces the banquet questions and options.

### Visual descriptions

With Visual descriptions enabled, the Imperial Palace scenes announce the
escort, the first audience, both halves of dinner, and the reward messenger.
The cues describe entrances and exits, changes in the group's positions and
the table arrangement, and gestures during the conversation. Taking the
break and staying at the table each have their own continuation cues.

| Scene | Native map and script | Description anchors |
| --- | --- | --- |
| Palace approach | 165, `sc_e_0469` | Retainer 28 approaches and walks back toward the palace. |
| First audience | 176, `sc_e_0473` | Retainers 1 and 2 reposition. Gestahl 15 lowers his head and leaves. Cid 18 arrives and departs. Party slots spread out and regroup. |
| Banquet opening and recess | 177, `sc_e_0502_1` | The fade uncovers dinner. Soldier 1 guides the party. Cid 2 joins, Gestahl 5 leads the toast, and the script branches at the break. |
| Sparring | 177, `sc_e_0505_1` | The red flash is described on the branch that displays it. |
| Banquet continuation | 177, `sc_e_0504` | The camera recentres after the break. The retainers turn, Leo enters, greets the party, and leaves, and the next fade reveals the party alone. |
| Reward messenger | 166, `sc_e_0506` | Messenger 42 approaches and departs. The party leader reacts while the messenger is there. |

The scene registry uses the existing native command observer with exact map,
script, instruction and actor bindings. Actor cues require a rendered costume
and use displacement, direction changes or a verified pose where applicable.
Party-slot movements use the drawn member in the current save. The two shot
reveals wait for the native fade to clear. There are 44 authored cues in 12
languages. The existing scene timing replay exercises their visual guards.
[Gameplay and offline checks](../TESTING.md#december-28-ffvi-banquet-descriptions-timer-and-defeat-speech).

### Timers and defeat speech

The player log records the banquet sparring timer counting down in encounter
158 and the native result scene after victory. Outside the palace, the two
observed defeats follow Zombie on both party members at 31329.828, and
Zombie on Terra followed by Petrify on Locke at 31395.140. The FFVI
condition master marks KO, Petrify and Zombie as game-over conditions.
The defeat message reached the speech producer about 80 milliseconds after
each final status. The shared battle message producer now queues the result
behind the status speech.

The player log also records two identical 1:52 announcements after
reloading. FFVI's old T action traversed cached screen and field widgets and
accepted their residual text. Native `ScreenTimerManager.UpdateController`
and `BattleScreenTimerManager.UpdateController` both consult the current
global timer and its display flag. `RemoveGrobalTimer` clears that owner.
The FFVI readout now observes those same conditions and reads the displayed
digits from the current screen's own controller. T and Ctrl+T in battle
share the battle source. Each request records the context, whether the
native timer requested a display, and whether visible digits were read.
The tour and sparring scripts still control their own clocks.

### Timer and contact evidence

The latest player log shows the announcement of the four-minute limit
while no timer was active. After returning to player control on map 176,
the existing timer readout reported 3 minutes 59 seconds. Native sequence
`sc_e_0473` records receipt 229 immediately before installing the
240-second timer with callback `sc_e_0502_0`. That specific running timer
and the active tour receipts gate guide availability. Receipt 255 also
closes the tour. The model filters the soldier contacts by receipts
230–253 and prefers finishing the current floor before crossing to another.
The 120-second banquet break is a separate native event.

`tools/author_palace_tour.py` verifies the audited native script hashes
and exact physical contacts. The native timer observer copies only a
bounded scalar during ready-field requests and publication. The
production model and route replay consume owned state.

## Retired whole-banquet guide

The following investigation records the retired guide and its original
offline checks. The native receipt and contact evidence remains relevant
to the ordinary Storyline route.

The twenty-third FFVI guide covers the invitation/escort, timed soldier tour,
every banquet question, optional break battle, resumed dinner and final reward
scene. The earlier pre-invitation encounter181 is a separate ordinary story
event. Canonical scope remains the five frozen Palace discoveries; the connected
guide additionally qualifies all24 actual soldier controls across165–179.

| Native stage | Guidance and actual completion |
| --- | --- |
| Invitation/escort | Selected by226; approach165/27, wait for its real227 scene, then approach Emperor176/15. Native229 starts the240-second timer. |
| Soldier tour | Offer only still-unvisited230–253 targets on their actual floors. The ordinary production planner chooses the next reachable soldier. Four encounters award the talked-to receipt even on a native loss; the mod never fabricates victory or repeats a consumed conversation. |
| Finish the tour | After all24 are known complete, route to176/17. The current native Yes/No recommends returning to the tour until all24 are met. The native timer may also expire; missed soldiers are not silently marked complete. |
| Banquet | Shift+G reads the exact current native question. Toast/war/Doma/Kefka use their actual best option IDs. Ask all three distinct questions, then end that menu; recall the question actually asked first using native local4. Reordered options retain their current index. |
| Break | Choose the break, then approach one of the four real177 soldiers. The current native Yes/No starts the120-second battle. Native256 owns its result/timeout receipt; it is not inferred from the mod route. |
| Resume | Approach177/13 after256. Current questions include resuming, final words, cooperation and its confirmation. Full257 and the actual177/3 return precede the final route. |
| Final scene | Route to166/41. Only258 can finish, and the controller waits for field readiness after the complete native dialogue. Earlier255/256/257 never substitute. |

Navigation guidance owns the tour and its finish-tour choice. Non-navigation
guidance owns banquet/break answers and those associated objectives. Both use
the [independent type controls](PUZZLE_TYPES_20261104.md); Minimal still gives
the necessary action/directions without a step caption. A disabled stage is
withheld rather than skipped. Native rendered dialogue/cursor reading remains
available. Internal scores and future reward contents are not narrated.

`tools/author_palace_guide.py` pins90 connected native scripts and38 physical
controls in `palace_native_20261104.json`;16 native choice sites are qualified.
Source-bearing archives and disassembly remain outside Git under the existing
`tools/puzzle_audit_20261030/broader_audit_20261104/` research directory. The new
recipe does not alter terrain, native objects, arrival overrides or map state.
Its opt-in target predicates use the existing32-condition/32-target bounds;
all older targets retain their previous semantics.

The narrow observer in `src/games/ff6/palace/choices.cpp` attaches only to the
source-matched native External.Message.Select. Its real outer namespace is
Last.Interpreter.Instructions; nested Core/Format fields resolve through their
actual declaring types. `tools/re/palace_contract.py` explicitly checks these
nested bindings and matching DLL/dump/native provenance. The static native
one-argument Select returns the existing integer interpreter result unchanged.

Only Palace176/177 are watched. On the native owner and actual first clock
(counter.clockCount1), the observer checks the current-instruction/PC identity,
at most4096 instructions and an option-array bound of8, then copies at most
six32-character keys. A lookback of at most3 rows permits only intervening
Wait/Nop before the actual Msg. This distinguishes asking from remembering
despite identical option IDs, and identifies generic empty-ID Yes/No questions.
Unknown/mixed/duplicate/truncated keys withhold advice. Waiting ticks copy no
strings/arrays. No native pointer is retained, native choice/timer/state is
never written, and the hook submits no speech, worker task or timer.

Explicit Shift+G reads only the necessary current locals (at most3), one break
bit, or at most24 tour bits. Field routing still uses owned worker snapshots.
Map/battle/title boundaries retire the copied question; menu-open/readiness
guards prevent advice outside the current native UI. Type changes quietly
retire guide work/cache; enabling mid-question can use the still-current native
observation. Full scene completion uses the existing readiness continuation.

Focused evidence:159 actual native-observer/controller assertions pass,
including option permutations, eight question histories, real first-question
recall, generic Yes/No, unknown states, PC/string bounds, lifetime and both
type controls. Ten thousand waiting detours take1.970ms aggregate in the
throttled fake-native fixture, with zero string copies; this is not actual
game-frame or audible latency. The real-bake guide journey passes36 assertions,
66 route legs and883 cardinal cells, reaching all24 distinct soldiers and the
final reward. This proves route validity from the representative owned fixture
poses, not native240-second completion or actual speech/movement timing.
Current story model589 identities and retained Opera/controller checks pass.

Source/focused/documentation Closed. Native/locale/source-preservation/semantic
checks pass; exact source/report/executable/resource hashes and the retained
fixture compile failure are in broader_audit_20261104/palace_completion.json.
The successful route/model/Opera tree peaked at472219648 bytes under its enforced
2GB/25%-CPU slot. All22 older story recipes and the actual terrain/native
objects/state/arrival bytes are preserved. Combined DLL/build/smoke/security/deployment and natural
gameplay were pending at that historical checkpoint. The current guide
ends with the timed soldier tour.
