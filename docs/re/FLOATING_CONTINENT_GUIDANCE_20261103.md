# Floating Continent complete map and story guide

See the [audit ledger](MAP_AUDIT_FOLLOWUPS_20261028.md) for the wider assignment.

Shift+G covers the timed escape mechanics through the final edge. Ctrl+G
stops. Storyline covers the normal journey, Ultima Weapon, the collapse and
the native story continuation. The selected chest drives its Pathfinder
directions and Autowalk. Minimal verbosity gives directions and actions.
Verbose adds context. Treasure labels identify the type.

Storyline can route to the native trigger 155 while its passage blocks marker
74. The game presents the choice upon contact. The exact return to upper 70,37
retires the trigger as a fallback through the authored position predicates.

During escape, collect chest10 from the east before either21/22 changes the
stage to11. The latter closes native walls24–27 and cuts off the approaches.
The guide requires the actual treasure152 receipt before recommending those
collapse triggers. A resumed stage11 with the chest missed continues the escape
and explains the lost approach. No collision/terrain relaxation is used.

The alternate west collapse31 sets299 and spawns encounter18. Its native victory
records area7=1. A real resume check initially failed because that branch was
missing; the guide now clears18 before returning through29 and the chest/exit
sequence. The normal safe route never invents encounter18 when it is absent.

The timed guide routes to the final edge, where the native menu takes focus.
The guide expires when the player remains at the edge (receipt 296) or leaves
the continent. For Storyline, the native continuation passes through maps 119,
431, 605, 608, 334, 582, 1, 584, 2, 192 and 190, then finishes at ready map 191
with receipt 297.

The save-room432 guide returns through the actual431 PointIn3 at Upper90,50.
Its factual entry is Default9,11. An earlier working note called the return
PointIn2; the source has no such marker. Exact source lookup corrected the note
and recipe before qualification. The existing bake already has the correct
PointIn3/continuation; no new save-room geometry or arrival override is needed.

| Responsibility | Source and contract |
| --- | --- |
| Authored objectives | `tools/author_floating_continent_guide.py`,18th story guide on431/631/432. Both shared-geometry aliases select phase by actual receipts. All17 older story/five static recipes and prior catalog values preserved. |
| Rule evaluation | `src/games/ff6/story_model.cpp`; existing bounded32-guide model. New player_x predicate reads the existing owned cell, with no new native capture. Native flags/area/treasure receipts own advancement. |
| Live guide availability | `src/games/ff6/story_guidance.cpp` checks the native escape start and edge receipts on the ready owner. `entry_when` in the recipe applies the same receipts to map-entry announcements without gating Storyline. Both airship triggers have empty advice and are excluded from modal hints. |
| Initializer projection | `tools/author_floating_continent_state.py`, exact hash guard in `tools/bake_map_state.py`: four native scenery/timer-registration initializer operations are projection no-ops. Real game timer and scenery still execute. Other state code and rooms unchanged. |
| Automatic passages | `tools/author_floating_continent_passages.py`: twelve exact native transfers/arrivals. Same-map encoding preserves431/631 identity, current native layer and all collision. Native geometry/objects/masters remain; only12 Warp/12 graph-only PointIn rows added. |
| Native evidence | `floating_continent_native_20261103.json`: exact script identities, two choices, save return, irreversible chest and final continuation. Raw recovered bodies/disassembly remain outside every Git tree. Existing FFVI build-matched timer/scenery evidence is in the external `ff6_floating_continent_20261103` archive. |
| Language | `tools/modtext_floating_continent.py` maintains the missed-chest and gate text in all 12 languages. The game provides its own choice text. |
| Physical qualification | `tools/floating_continent_route_check.cpp`, `tools/floating_continent_cases.json`: actual authored model plus production planner, native-state blockers and real bakes. Four complete alias journeys, save return, missed chest, alternate collapse and waiting resume. `--diagnostic` retains the earlier investigative census. |

Eight actual guide/planner cases cover66 actions, including full16-action normal
and12-action escape journeys on both aliases. The save-room case validates its
real transition arrival; alternate-collapse and native-wait cases retain actual
state and collision. Actual `ff6_story_check` validates all prior guides/current
target identities, every new state, unknown receipts and completion. Actual
`ff6_story_runtime_check` covers phase availability, neutral route delivery,
native choice focus and the intermediate Storyline maps through ready 191.

The guide adds no hook, timer, poll, native pointer on workers or input action.
Existing copied cells/flag snapshots and context/preview cancellation are reused.
The new XY guard and finite rules are evaluated on owned worker data. All build,
extraction and fixture trees retain shared2GB aggregate/25%CPU/one-worker limits.
Resource-throttled fixture times do not establish audible/game-frame responsiveness.
The cumulative25ms application-lag rule remains, with natural gameplay separate.

The initial20–30min source/physical estimate was exceeded while native ordering
and return/escape branches were settled. Original failed orderings, wrong landing
hypotheses and the real alternate-encounter failure are preserved under
`build_check/floating_continent_guide_20261103/`. No terrain adjustment was used
to conceal those counterexamples. Older Closed designs are retained.

All69 original discoveries/69 physical instances have explicit source-qualified
dispositions; earlier decisions remain unchanged. Current audit coverage is
960logical/992physical, with350 FFV/343 FFVI candidates pending. Canonical build
retains the guide/state/passage/locale/semantic checks and actual route fixture.
Final integration41.612s, peak aggregate tree288149504bytes,
2GB/25%CPU/one worker,exit0/children drained. Exact identities and failed attempts
are retained in completion.json. No combined Main release/install is claimed.

## December 29 destination listing

The Floating Continent's cross-floor inventory includes its save room and
stops at the native return choice to the Blackjack.
[Transition and regression check](FF6_THAMASA_CID_20261229.md#floating-continent-destinations).

## December 29 selected chest routes

The map contains four type-only chest entries, shared by both Floating
Continent map IDs. The inspected playthrough recorded the first pickup and
the Gigantos victory and reward. The other two chest entries were unopened
in the same log.

| Chest | Native evidence and Pathfinder behavior |
| --- | --- |
| First | Actor 6 at upper 35,17. Treasure receipt 150. |
| Second | Actor 154 at upper 48,24. Treasure receipt 247 and native battle victory 290. |
| Third | Actor 8 at upper 98,40. The last group of controls advances through 135, 96, 87 and 80. Control 80 opens the chest approach before Ultima Weapon. The story-gate filter leaves this entry available. Pathfinder reports the passage-switch prerequisite and routes to the next verified control. |
| Fourth | Actor 10 at upper 103,21. The native timer start opens its route. Before that event, Pathfinder uses the standard **Story gated** label and the story-gate filter can hide this entry. During the escape, Pathfinder gives the active route steps. The chest is approached from the east before the collapse triggered by 21 or 22. After that collapse, the unopened entry reports the cutoff. |

The explicit chest request reuses the same authored journey and owned flag
snapshot as Shift+G. It narrows the route to selected-chest prerequisites,
retains the save-room return and removes unrelated treasures and onward
collapse from the candidate list. Backslash requests directions or starts
Autowalk according to the Autowalk setting. For these two chests it also
responds with guidance when Pathfinder feedback is normally beacon-only.
The controller retains the selected chest across native handoffs and
resumes after field readiness. Changing selection cancels the route.
Browse only reads bounded state for the two exact unopened chest identities.
The normal guide still offers the complete journey.

The route fixture covers the four chest identities, the reported third-chest
approach, a second starting position, the normal and alternate branches
toward the escape chest, the story-gate filter before and during the escape,
the cutoff and the opened receipt. The navigation speech fixture exercises
the highlighted rows, normal Directions and Autowalk dispatch, and the
beacon-only preference.
The production story model and route worker passed 88 steps across 12
cases with the existing map bake. The story controller regression also
passed. The December 29 build is installed for FFVI.

### Live chest identification

The 10:37 player session on December 29 reproduced the old labels in browse
and the generic Autowalk failure on chest three. The game reported live
targets at upper 98,39 and 103,20. Their raw tile anchors are the bottom
edges at upper 98,40 and 103,21. The previous matcher compared those raw
anchors with the live positions and missed both actors.

The two map IDs share the same native treasure actors. Pathfinder identifies
them by map, treasure type and actor ID. The guides still use their authored
anchors and the native switch and escape receipts for movement. The
navigation check uses the live positions from the log and the route replay
starts at the recorded post-battle player cell, upper 48,24. The filtered
list check covers the live positions and the shared map alias.

The startup log records the link timestamp and image size from the DLL as
loaded. The install check compares this identity with the smoke log and
verifies the installed SHA-256.
[Payload verification](../SECURITY_AND_DISTRIBUTION.md#december-29-ffvi-live-chest-identification).
The 11:04 player session loaded the recorded DLL image and confirmed both
corrected labels. It also exposed a separate switch interaction failure.

### Same-tile switch interaction

In the 11:04 player session the selected route kept its chest through a
same-map transfer and a random battle. It stopped at upper 36,37 after
returning from battle. Repeating Autowalk from that position immediately
announced Arrived again. The first switch is at upper 36,36.

All four passage switches are walkable native Entities with a zero
direction mask. The FFVI interaction check accepts zero displacement
before testing the direction mask. The exact actors and script receipts
are below. Their scripts move scenery and update the corresponding area
slot while the party remains on the switch.

| Actor | Baked contact | Native script | Area receipt |
| --- | --- | --- | --- |
| 135 | Upper 36,36 | sc_e_0578 | 2 |
| 96 | Upper 59,47 | sc_e_0585 | 3 |
| 87 | Upper 52,32 | sc_e_0586 | 4 |
| 80 | Upper 82,38 | sc_e_0587 | 5 |

The existing same-tile bake flag supplies the physical stance. The route
ends with **Interact: Switch** and waits for the player's normal Confirm.
The ready field state selects the next leg from the game's receipt.
The first four approach markers still use walking contact.
[Native zero-mask interaction evidence](MAGITEK_PASSAGES_20261104.md#december-22-escalator-and-lift-controls).

The FFVI bake round trip matched its collision data. A decoded comparison
matched every other map record and verified exactly four interaction flag
and mask changes. The route replay uses the original player position and
the position one tile south of switch 135. It requires each actual switch
tile, a manual action at arrival and the native chest interaction before
applying the corresponding receipt.
Production replay passed 99 steps in 14 cases, including the one-step
recovery from upper 36,37. Pathfinder speech and native Autowalk checks
also passed. FFVI has the verified update installed.
[Payload verification](../SECURITY_AND_DISTRIBUTION.md#december-29-ffvi-floating-continent-switch-contact).
Gameplay confirmation of the four switch interactions is pending.

### December 30 Save Point listing

The player log recorded a same-map detour from upper 98,40 to the
Save Point at upper 7,20. The browse planner used the full route description
as a fallback when the detour had no specific gate or intermediate floor.
It now publishes that detour as a straight-line bearing. A destination
reached directly through its named floor uses that floor label once.
Explicit directions still use the planned walking legs.

### December 30 escape guide timing

The playthrough log at 176135.328 recorded Storyline Walk announcing an
airship answer during the approach, before the timer. The rule for the earlier
trigger supplied that answer as soon as the route was ready. Both trigger rules
now leave the choice to the game. The map-entry announcement and Shift+G use
the start receipt 292 and edge receipt 296. The timed guide ends at the native
handoff while Storyline can complete the later scripted route. Pathfinder keeps
its selected-chest routes for both phases.
