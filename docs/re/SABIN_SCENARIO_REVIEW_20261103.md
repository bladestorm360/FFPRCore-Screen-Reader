# Imperial Camp and Baren Falls discovery review, November 3

This is a source/semantic audit of78 original identities, not a new runtime
feature. Thirty camp mask regions, six other camp interactions and42 waterfall
regions are explicitly classified. Native routing/state/arrival/guide data is
unchanged. The19 existing story guides and five static guides remain intact.
Source/focused/documentation closure and exact identities are recorded in
build_check/sabin_scenario_20261103/completion.json. Combined Main release,
security, delivery and natural gameplay remain pending.

## Imperial Camp

Twenty-five on and five off regions exchange native trigger visibility and
local3 while expanding/reducing a visual mask. These are counterparts of the
same presentation behavior, not30 puzzle steps. The already Closed
[mask projection](NPC_MASK_PROJECTION_20261029.md) establishes the four exact
rendering-only commands and their native camera/material ownership. That design
is preserved. Current source initializer output matches the accepted data;
the actual current mask consumer passes both mask modes, visible/Hide21 states,
unknown local/current-versus-unloaded-floor cases and all three real dog poses.
The matching native provenance is retained with the factual manifest.

The chest presents three ordinary native choices: first starts the dog encounter
and its82 continuation; second runs the separate83 scene; third leaves. Those
already accessible native prompts are one interaction, without an ordered
spatial puzzle or story-unlock requirement. Keep actual choices/collision and
type-only treasure names. The Leo/Kefka interactions use their native84/86
progression, later encounter scripts and actor availability. The three escape
regions dismount Magitek, advance97 and transfer to world1/PointIn11. Their
story-stage eligibility is retained; no new vehicle restriction is introduced.

## Baren Falls

Ten regions start the same conversation/optional Shadow departure and124
receipt. Sixteen first-visit and16 later jump/reset regions share the native
two-choice exit and area1 decline/reset handling. These are physical counterparts
of ordinary scene/exit operations, rather than42 separate puzzles. Native prompts
and battle readers provide the required choice/battle interaction; this review
does not invent another puzzle recipe or automate input.

First visit must remain distinct from return travel. sc_e_0218's first choice
starts encounter80. Its victory continuation0218_1 changes to376/PointIn1 and
0218_2. The native beach/name scene sets125 and returns control on376; it does
not immediately transfer to world1. Only the later0269 jump returns directly
to world1/PointIn37. Source initializer tests125 before selecting those separate
families. Current compiled initializer data exactly matches source. No return
warp is granted before the mandatory first-visit battle/scene, and the first
event is not relabeled as an immediate world transfer. Decline/reset behavior
and native trigger visibility are preserved.

## December 14 tent passage

Two ground triggers use native script `sc_e_1075`. The outer trigger accepts
northbound entry and leaves the party on Ground at (16, 12). The inner
trigger accepts southbound departure and leaves the party on Ground at
(17, 16). The preserved player movement completes each crossing inside the
same map. The native event still owns the motion and visual mask.

The reviewed arrival overrides link the two exact approach directions.
The regenerated bake adds two route arcs and two arrival points in map350.
The comparison preserves all 638 room geometries, native actors, map
definitions, previously compiled routes and vehicles. The full Pathfinder
replay checks both step-on directions, their arrival receipts and the
inside chest interaction. The focused Imperial check passes 127 assertions
with zero failures. The broader geometry report also finds valid tile
approaches to two exterior chests from the native exit landing. Their
active-state interaction proofs remain open.

The local build verified 79 embedded resources, all 47 exports and five
focused checks, including the complete FFVI Storyline replay and all six
dialogue pagination layouts. Defender reported no detections and stable
hashes for the 22 exact files. The unsigned build was installed in FFVI
and FFV with SHA-256
`789cdb41886f02c3fa82debb10434044078f2e2a4d80728bb04aa8162fb778a9`.
Both installations matched the scanned files and preserved all 27
recorded settings, save and recovery states per game. The optional
Defender exclusion query was unavailable. Gameplay confirmation is open.
Receipts are in `build_check/ffpr-camp-tent-20261214`.

## December 15 Cyan's three battles

The FFVI log for session 72678390 records three attempts that played Cyan's
warning and shove. The earlier route fixture accepted any side of the actor
and reproduced the player's west-facing arrival both from Doma and after
the shove.

On camp map 350, the three Cyan actors in `ev_e_0120` use the same
`sc_e_0124` interaction. From the east the player faces west and gets the
side scene. The north, south and west sides dispatch encounter 64, 64 and 60
in order. Their native victory continuations set scenario receipts 91, 92
and 93. The map initializer hides the defeated stage's actors and places
the next group. The Storyline route uses Cyan's observed position and
requires a side that starts the next encounter. Each of the three actors is
now named Cyan using the existing localized name. The player still confirms
the interaction.

The production replay checks the final approach tile, facing direction and
target identity before applying each victory receipt. It starts from the
native Doma arrival and also tests recovery from the tile where Cyan leaves
Sabin after the first wrong approach. See
`build_check/ffpr-cyan-approach-20261215/prior-route.txt` for the original
failure.

The verified build passed 404 Storyline checks, 517 production route legs,
127 Imperial Camp checks and 106 dialogue pagination checks. It also passed
the six NPC label checks, 79 resource comparisons and the 47-export smoke
check. Defender reported zero detections for the 22 exact files. The FFVI
installation matches SHA-256
`895ed64073043ea94471da1507b6ae25a3575c5aac4b97d78b41787615c64add`.
The installer verified all 22 payload hashes and 27 protected file states.
The owner's subsequent FFVI log, session 76759453, confirms the Cyan label
and the first two soldier battle entries. The first route took 0.424 ms on
the game thread and 17.797 ms to publish. The second took 0.421 ms on the
game thread and 15.967 ms to publish. The third battle is covered offline.

## Evidence, ownership and limits

[The factual manifest](sabin_scenario_native_20261103.json) pins exact script,
initializer, continuation and original input hashes. Recovered implementations
remain outside all Git trees under the parent
tools/puzzle_audit_20261030/ff6_sabin_scenario_20261103 archive. Semantic ownership
is tools/review_sabin_scenario.py; the existing generator and mask consumer keep
their accepted responsibilities. The canonical build checks the explicit review.
No new hook, reader, worker native API, flag/inventory write, collision exception,
guide control, setting or localization key is added.

All78 decisions are appended with prior dispositions preserved. Guide/state/
arrival/terrain data is unchanged. The actual current mask check passes with
zero failures; source-only proof also checks the exact first-visit victory
continuation and125 receipt. The first check invocation lacked its local helper
and did not run a compiler; that failed receipt is preserved. The helper was
created from the existing bounded check helper and the capped check passed.

All work uses the shared2GB aggregate/25% CPU/one-worker envelope. Offline
fixture/source times do not establish game/audible responsiveness or a complete
gameplay trajectory. Sol performed the work without delegation, game launch,
control or probe. The broader all-six audit remains open.
