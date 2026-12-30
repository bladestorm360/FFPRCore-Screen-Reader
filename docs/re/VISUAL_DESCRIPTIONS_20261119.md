# Visual description audit
The six-game catalog and visual speech are installed and offline verified.
All 2,789 visible artwork entries have descriptions in all 12 languages.
The status audit accounts for all 525 installed condition rows. The
original field-script reconciliation is preserved as historical evidence.
[Audit scope and completion criteria](VISUAL_DESCRIPTIONS_OPENINGS_20261119.md#next-audit-after-usage-resets).

## December 30 FFVI Solitary Island raft departures

The recovery and bereavement branches each describe Celes approaching the
raft and leaving the cave. The beach descriptions follow Cid's farewell
and Celes's movements in the recovery branch, and her solitary departure
in the bereavement branch. Both follow the raft along the shore and out to
sea. Once the branches join, the scene describes the overhead view, its
change of direction, and Celes on the coast before field control resumes.

The catalogue uses native puppet and animation starts, the player's first
visible movement on the raft, and the uncovered shot at each fade. The
offline source check binds 20 cues to exact commands and actors across the
two cave scripts, two beach scripts and shared crossing and landing. The
scene fixture checks one announcement per cue and suppression on other
instructions. Natural gameplay has yet to confirm the new descriptions.

## December 30 FFVI summit and departure

The December 30 playthrough entered the summit on map 431. The original
Gestahl page already had an actor binding, stored under the timed escape
map 631. Both IDs share the same field asset and staging. The catalogue
now has the same positive-identity speaker links on 431. The Narshe
guard scene needed the same correction for map 323 and its variant 632.
Thirty existing bindings gained their missing map copy. Three voiced
spell calls use Gestahl's placed sprite, and the unnamed Celes and
escape reactions use the visible puppet in the native party slot.

The FFVI script census found 4,416 unique map, script and page placements.
Of those, 2,643 have catalogue bindings and 23 already have documented
offscreen or unused dispositions. The remaining named voice is the
Narshe guard on map 317 before the guards come into view. Its camera
starts near row 13 and moves two tiles toward the guards, who are staged
at row 0. The following action brings them in. The 1,749 unnamed unbound
placements mix narration, menus, offscreen voices and unattributed speech.
The census cannot establish a visible speaker for each of those pages.
The on-demand reader checks the exact staged actor's live renderer.

The summit narration follows the opening camera track, the first spell
overlay, the statues flaring, the duel, Shadow's arrival, and the escape
handoff. The new scene table uses native dispatch for simultaneous
tracks, the actual movement or animation command for actions that start
later in a track, and the uncovered shot for fades. It reuses the event
generation, transition and draw guards. Four existing cues for the
statues, smoke, shock wave and planetary fracture now use the same scene
table, with one cue at each visual onset. Puppet dispatch looks up the
instruction in its ordered group before resolving the current script.

Both final ledge branches commit to the same twelve native map
continuations. The result includes boarding, the summit seen from
above, the ruptures below it, the Blackjack breaking up, the world
transition, and the bird and cottage on the island. In the playthrough,
the scene lasted about three minutes and forty seconds from Shadow's
arrival through Cid's first line. The native flyover alone waits twenty
seconds. Native Event owns the intermediate maps. Navigation reads
Player or Transport state after the scene exits at the Solitary Island
cottage on map 191. The resumed log reached that map at 186879.031 and
confirmed field movement through the fishing beach and back to Cid.

The bounded source audit matched all 83 cue bindings and their twelve
locales against the installed-build extraction. It also checked the
native map chain and that the cottage dialogue precedes script exit.
See [the scene replay](../../tools/replay_animation_timing.py) and the
[natural gameplay scenarios](../TESTING.md#december-30-ffvi-summit-and-departure).

## December 30 FFVI Kefka dialogue follow-up

The field script inventory finds speaker bindings for all 117 named Kefka
page placements and all 68 named Gestahl placements. That covers binding
presence. It does not establish that the earlier reader resolved every
drawn speaker in gameplay. The installed Kefka field bundle confirms the
atlas key used by the description catalogue.

The reader now uses the active field interpreter through event-action
handoffs. If the interpreter has released the page, the verified script
action can still identify the exact map, script and page. The visible actor
must continue to match the page binding. The Thamasa line at instruction
91 of `sc_e_0551_1` specifically uses the active Kefka puppet 84. Its
previous two-actor binding expected a second Kefka puppet that the script
stages later, at instruction 1224. The fixture exercises the camp, Magitek
Factory, Thamasa and Floating Continent bindings, as well as the handoff,
wrong-script and hidden-actor cases.

## December 29 FFVI Leo and Blackjack continuation

The battle renderer describes the smoke appearances and the attack on Leo
after his encounter with Kefka. The field renderer describes Kefka's
movements and the lights in the square, Terra on the Blackjack, and the
flight toward the Floating Continent. [Scene locators and verification](FF6_THAMASA_CID_20261229.md).

## December 29 FFVI Esper Cave and Thamasa animation timing

The gameplay log heard the chamber shake at 84559.140, then Ultros's
first line at 84566.671. The puppet movements had no spoken descriptions.
The field continuation ran from 84811.015 to 84825.109 with native
dialogue alone. The earlier octopus disappearance cue was attached to
setup behind the fade. The revised cue describes Relm and the changed
chamber when the view returns.

FFVI's `External.Puppet.ExecPuppet` calls `Integrator.ExecutePuppetCores`
on its first native clock. The cue uses that clock, the exact field script,
map, command location and native event generation. It preserves the
original return and speaks after dispatch on the same owner clock if the
view is uncovered. Shakes, color washes and reveals use their own native
commands.

| Scene | Native onset evidence |
| --- | --- |
| Ultros before battle | `sc_e_0547` dispatches the drop at 30, the party's fall at 43, the movement toward the statues at 88, the party's reaction at 122 and the last rush at 200. |
| Ultros aftermath | `sc_e_0547_1` reveals the changed chamber at fade 2, then dispatches Strago's reaction at 71 and Relm's turn and wink at 86. |
| Espers on the ledges | `sc_e_0551` dispatches Relm's jump at 204, the staggered approach of the Espers at 247 and Strago's surprise at 314 before native page `E0551_00_430_a_02`. The dragon, party bracing, recoil and stronger blue light have their own cues. |
| Thamasa arrival of Kefka and Magitek | `sc_e_0551_1` starts the party reactions at 420 and 481, pans up at 531, and dispatches Kefka's entrance at 581 and armor movement at 605 and 661 before page `E0551_01_180_a_14`. |
| The attack and magicite | Dispatch 693 starts the attack before the first red flash at 64. Dispatches 736 and 774 throw the soldier and party. The cast at 855 is followed by alternating color washes and crystals moving toward Kefka through dispatch 1044, before page `E0551_01_180_a_17`. |
| After the torch order | Dispatch 1077 sends the armor apart after page `E0551_01_180_a_18`. The flares, Leo's movement and fall, and Kefka's jumps have their own starts through dispatch 1141. |

All 58 cue entries in the two field groups match their native commands.
The replay covers first-clock speech, the fade and event guards, and all
twelve locales. [Natural play](../TESTING.md#december-29-ffvi-esper-cave).

## December 29 FFVI Esper Cave

On map 422 the local game log records a silent Gimmick at 80224.203 and
player control at 80224.234. The actor is Relm. Both `sc_e_0541` and
`sc_e_0542` assign her a field movement route and leave the interpreter
before the route completes. Their matching map assets are `Map_30551_1`
route 541 and `Map_30561_1` route 542. In the latter she pauses and turns
back. The new producer qualifies the exact script and placed actor, then
checks rendered displacement on the native owner. Its observation is
bounded to 90 frames and at most 1.2 seconds. A new event, session, map or
unready native state retires the observation, which carries no native pointer.

Thamasa introduces Relm before the cave. Inside the cave, the two silent
sightings and the statue scene give no dialogue identifying the girl as
Relm. The first local identification comes in the battle dialogue at
`E0547_01_425_b_10` and `E0547_01_425_b_11`. Descriptions through the
statue scene therefore call her “a girl” in all twelve locales.

The remaining cave events were checked against their own script and pose,
motion, camera, or fade evidence.

| Visible action | Native evidence |
| --- | --- |
| Bridge jumps | Visible player Lerp 10 in each of `sc_e_0543` through `sc_e_0545`. |
| Statue scene | Strago's movement and Relm's fall in `sc_e_0546`. The existing Locke cue still comes from his visible dialogue page. |
| Battle approach and aftermath | Chamber shake, Ultros's entrance and the party's fall in `sc_e_0547`. His field sprite disappears in `sc_e_0547_1`. |
| Pit falls | Player movement in `sc_e_0548` through `sc_e_0550` and the post-fade landing shakes in their continuations. |
| Esper meeting | The dragon steps out, the party recoils, and blue light flashes in `sc_e_0551`. The fade reveals the Espers and the continuation moves the view to Thamasa. |

The statue plaques and the save-point explanation present their information
through native dialogue. The cave replay covers all 22 new hook entries and
all twelve locales, including fade suppression and the short Relm scene's
return to field control. [Natural play](../TESTING.md#december-29-ffvi-esper-cave).

## December 29 FFVI Thamasa fire

The local FFVI log places Strago's first call outside the burning house
at 77324.250 and the group casting sequence at 77387.484–77407.765.
The existing inn-alarm descriptions end before this scene. All twelve
new descriptions use map 180 and the exterior event `sc_e_0523`.

| Visible action | Native evidence |
| --- | --- |
| Camera rises and the fire surges | Camera displacement at 181 and the burning house tile animation at 190. |
| Strago tries twice and villagers arrive | Strago's sprite at 275, the same cast-effect actor at 323 and 431, and the elder's on-screen movement at 346. |
| Villagers gather, cast and recoil | Movement at 512, the elder's visible cast particles at 569 and Strago's recoil at 600 after the second flame group appears. |
| Locke and Terra join Strago and enter | Movement at 680, the final shake at 108 and the party leader's movement at 774 before the fade and transfer to map 412. |

The descriptions use the existing field hook, draw, and event-generation
checks. Each cue has all twelve locales. The entry cue follows the leader
toward the door while the exterior is visible. [Gameplay check](../TESTING.md#december-29-ffvi-thamasa-fire-and-burning-home).

### Flame Eater rescue and return to control

The local log records the battle win at 78336.812, Strago searching for
Relm at 78357.453, Shadow's escape line at 78400.578, and field control
in Relm's Room at 78516.812. The two continuations have 24 cues in all
twelve locales. The descriptions span the burning room and the conversation
in Relm's Room until Shadow and Interceptor leave.

| Native continuation | Visible action and timing |
| --- | --- |
| Map 420, `sc_e_0539_1` | Fade 3 reveals the search. The motion at 185 shows Interceptor dragging Relm, and 206 brings Strago to her. Shake 20 and fade 32 reveal the group down near the flames. The dog paces before Shadow drops in at 350, lunges at 398, and the flame actors disperse on their native tracks. Shadow's hand rises at 484 before the exterior view gives way. |
| Map 186, `sc_e_0539_3` | Fade 6 reveals Relm standing in her room. Exact actor tracks describe her reactions and the others' movements during the conversation. Shadow and Interceptor's exit movements at 398 and 407 lead into the native room-title and autosave handback. |

The room reveals use completed, uncovered fades through the existing
field scene checks. The last cues follow the departing actors before
native readiness returns, so no description is attached to autosave.
[Gameplay check](../TESTING.md#december-29-ffvi-thamasa-fire-and-burning-home).

## December 28 FFVI Thamasa inn alarm

The player log identifies Strago waking the party at 34862 and asking
them to help Relm at 34895. On map 184, the paid-rest script
`sc_e_0522` brings in the night filter before the fade at instruction
20. The following tracks cover Strago rushing in, Locke falling from the
bed, Strago waving, Terra and Interceptor getting up, and the party
rushing outside while Shadow pauses behind them. The exterior script
`sc_e_0522_1` on map 180 applies the reddish-purple tint before its
completed fade. These 11 cues cover the alarm through its return to the
village. The Burning House has its own native entry and scene sequence.

## December 28 FFVI Albrook inn and voyage

The player log identifies Locke's conversation with Celes at 33579–33592,
the departure order at 33840, and Terra's night conversation with Leo at
33910–33996. The scene pass follows the sequence through landfall on
Crescent Island. Each of the 48 cues uses the existing visual descriptions
setting and has 12 locales.

| Visible scene | Exact native scope |
| --- | --- |
| Inn and night conversation | Map 130, `sc_e_0514` and `sc_e_0514_2`. Map 125, `sc_e_0514_1`. Narrates the dim room, Locke leaving, the outside shot, Celes's movements, Locke left alone, and the morning return. |
| Boarding and sailing | The dock exchange hands off to map 1, `sc_e_0515_1`. The overhead transport and its eastbound turn are visible before the first deck shot on map 623 in `sc_e_0515_2`. The second deck shot has the native blue night filter. |
| Night at sea | Map 623, `sc_e_0516`. Covers the deck watch, Terra and Leo's movements, Leo's departure, Shadow's entrance and gestures, and Locke's visible seasickness. Map 1, `sc_e_0516_1`, returns to the ship seen from above. |
| Approach and landfall | Map 623, `sc_e_0516_2`, `sc_e_0517` and `sc_e_0518`. Covers the deck after the crossing, the last exchanges, and the group leaving. Map 1, `sc_e_0518_1`, shows the shore approach and fades in with the party on the island. |

Commands and puppet bindings were checked against the local FFVI
Imperial Travel script extract and map entity placements. The descriptions
follow a rendered actor move, gesture, camera displacement, or completed
fade. The terminal FFVI fades use the completion return before the
interpreter clears the scene's owner.
[Offline checks and gameplay status](../TESTING.md#december-28-ffvi-esper-focus-and-albrook-voyage).

## December 28 FFVI Imperial Palace audience and banquet

The Imperial Palace pass covers the retainer's arrival at the entrance,
Gestahl's first audience, both parts of the banquet with and without a
recess, Leo's entrance and departure, the party's regrouping, and the
reward messenger. The native anchors distinguish the room reveals and
group movements from the individual gestures.
[Scene coverage and native evidence](IMPERIAL_PALACE_GUIDE_20261104.md#visual-descriptions).

## December 28 Sealed Gate and Blackjack aftermath

The player log at 409645.234 identifies the cinematic Sealed Gate chamber
as the map behind “Entering Map 606.” The gate opening and the escape
from the cave use three continuations of the same scene. The first moves
Terra forward and reveals Kefka and the soldiers behind the party. The
next replaces Terra's sprite with her Esper form and moves the gate's
two halves in opposite directions. The final continuation fades in on
the shaking chamber and fallen party, then sends rocks across the entrance.

The Blackjack deck continuation on map 585 flashes white and shakes
before the Espers pass in front of the deck. Later passes approach from
both sides. A red flash accompanies another impact and two party members
fall. The separate overworld shot reveals the Blackjack trailing smoke.
The new cues follow the active camera, draw, fade or shake producer. They
do not use hand movements as a substitute for those scene beats.

### Sealed Gate chamber and Blackjack crash follow-up

The player's playthrough records the Sealed Gate chamber at 409645.234,
the three approaches in the Kefka cutaway at 409704.328–409717.687, and
Terra's direction to return to the airship at 409756.343. The Blackjack
flight begins in a separate scene after the party leaves the cave.

The chamber reveal and tremor now use `sc_e_0460_1` instruction 8 and
`sc_e_0460_2` instruction 32. Encounter 454 runs `sc_b_0460_1`. The
native Esper effects 2106, 2107 and 2108 start at instructions 71, 79
and 88. The first two descriptions lead into Kefka's following visible
pages. The third accompanies the first page after the effect for Terra's
appearance. The mod uses the ready battle's exact script and page.

The flight cuts from a following camera to a stationary one in
`sc_e_0461_3`. The new cue follows the overlay clearing at instruction
42. The picture fades to black before the native impact sound. On the
next fade-in, map 119 `sc_e_0461_5` instruction 7, the party leader has
been placed in the lying pose on the deck. That reveal supplies a crash
aftermath description. All seven added cues use the Visual Descriptions
setting and have 12 locales.

Both offline replays passed and the verified update is installed in FFVI.
Gameplay playback remains unconfirmed.
[Build and installation](../SECURITY_AND_DISTRIBUTION.md#december-28-ffvi-sealed-gate-and-blackjack-descriptions).

### What remains open in the audits

The frozen artwork, playable map and named speaker inventories have
separate completion records. The latest speaker pass resolved the named
backlog. Unlabelled pages with insufficient evidence of a visible speaker
remain for review. The campaign-wide scene review also remains open across
all six games. Its fixed field inventory recorded 5,277 unresolved entries
at the December 14 comparison. These are review candidates, and later
completed scenes reduce that historical count. The historical battle audit
recorded 26 unverified presentation boundaries. Follow-up work has verified
both the tier reveals and the nine individual target positions in the
Statue of the Gods finale. Rydia's visual entrance in the Golbez encounter
still needs an exact native presentation boundary. Gameplay timing
confirmation is tracked separately.

[Field and battle audit records](VISUAL_DESCRIPTIONS_OPENINGS_20261119.md#november-20-battle-scene-audit)
· [Speaker review](#december-15-six-game-speaker-review-results)
· [Statue of the Gods](VISUAL_DESCRIPTIONS_FF6_20261119.md#statue-of-the-gods-in-the-final-battle).

## December 15 description queue resume

The owner resumed the existing description queue after the Storyline
pass and added Sabin's first Imperial Camp scene through Cyan's
introduction. The list below is the requested scene queue. The speaker
review follows the scene entries. Reuse verified work where a queued
sequence already has partial coverage.

- [FFVI Imperial Camp and Cyan's introduction](#december-15-ffvi-imperial-camp-and-cyans-introduction) covers the full opening scene and the gate handoff to the player.
- [FFV Ghido’s pool, shore and audience](#queued-december-7-ffv-ghido-scene) passed offline and is installed in FFV.
- [General Leo and Kefka at the Imperial Camp](#december-15-general-leo-and-kefka-at-the-imperial-camp), including the poisoning and Kefka’s animated battle model, passed offline and are installed in FFVI.
- [Doma's king and Cyan's family](#december-15-domas-king-and-cyans-family) passed offline and are installed in FFVI. I describes the verified Kefka, soldier, sentry and king pages. Continue the [speaker audit](#queued-speaker-sprite-coverage) across FFVI and the other five games.
- The owner added the [Magitek Armor escape, Phantom Train detachment and Siegfried encounter](#december-15-magitek-armor-escape-and-phantom-train-scenes).
- The owner added the [Baren Falls dive and Gau's introduction](#queued-december-15-baren-falls-and-gaus-introduction).
- The [Narshe reunion and Imperial attack](#queued-december-15-narshe-reunion-and-imperial-attack) passed offline and is installed in FFVI.
- The [Forest of Moore fire](#queued-december-8-ffv-forest-of-moore-fire-scene), [Guardian Tree sequences](#guardian-tree-animation-coverage) and [Castle Exdeath scene with Krile and the werewolves](#queued-december-8-ffv-castle-exdeath-scene-with-krile-and-the-werewolves) passed offline and are installed in FFV.
- The [FFV Exdeath finale and ending](#queued-december-11-ffv-exdeath-finale-and-ending), including the four scripted report battles, credit animations and final save, passed its offline checks and is installed in FFV.
- [Xezat's fleet and the Barrier Tower](#fleet-and-barrier-tower-coverage) passed their scene and battle replays and are installed in FFV through the submarine handoff.
- [Six-game speaker review](#december-15-six-game-speaker-review-results) accounts for every remaining named caption and adds verified sprites to unlabelled conversations.

### December 15 FFVI Imperial Camp and Cyan's introduction

The owner’s FFVI log enters the Imperial Camp at tick 73078.765, hears
Sabin, the soldiers and Kefka, and reaches the charge at 73145.812.
The Doma sentries and Cyan's protected naming scene follow through
73198.843. The log also confirms the repaired scenario introduction
and its full repeat earlier in the same session.

The added visual cues begin with Sabin crouching to watch the camp. The
native soldier and Kefka tracks provide their approaches, turns, and
departures. The camera cuts to the grounds outside Doma Castle, where
the captain raises both arms and the troops charge, spread out, and
engage the defenders. Inside the castle, a sentry runs up to another
and a swordsman appears and raises a hand. The native introduction and
name entry identify Cyan. The sequence continues through the gate
opening, the sentries making way, and the gate closing before control
returns on the castle grounds.

The exact sources are map 350 `sc_e_0099`, map 75 `sc_e_0099_1`, map 76
`sc_e_0099_2` and map 75 `sc_e_0099_3`. The 24 cue bindings match the
native instruction and active puppet. Character motion requires the
existing rendered actor and displacement checks, and the gate uses its
native tile animation frame change. All cue text has 12 locales. The
observer uses the existing event, renderer, fade and skip guards.

The focused production replay passed all 201 FFVI cue cases, including
the 24 new bindings. Dialogue appearance and pagination, 79 embedded
resources, and the isolated 47-export smoke check also passed. Defender
reported no threats for the 22 exact payload files. The DLL is unsigned
and the exclusion query was unavailable. The scanned DLL is
`c634e14e7f8fbacfeb4fc16d78e761d9c9207242a4b032ef038646523004a5e3`.
The first installation attempt stopped at the closed-game guard while
FFVI was running. The later [Cyan Storyline delivery](SABIN_SCENARIO_REVIEW_20261103.md#december-15-cyans-three-battles)
installed the shared build containing these same 24 cues in FFVI.
Original receipts are under `build_check/ffpr-imperial-camp-descriptions-20261215`.

### December 15 General Leo and Kefka at the Imperial Camp

The owner's FFVI log records Leo speaking to the soldiers from tick
74138.890, Sabin's reaction after Leo leaves at 74245.234, and the start
of Kefka's scene by the river at 74269.953. These are `sc_e_0114` and
`sc_e_0115` on map 350. Follow the first soldier's approach, the
messenger's arrival and Leo's departure. Then follow Kefka at the river,
Leo's warning and exit, the soldiers and Sabin's intervention. The
field exchanges and the later poisoning each have their own producer.
The owner log records the second Kefka confrontation at 74658.687 and the
river poisoning scene at 74722.781. Its Doma continuation shows the first
sentries collapse before Cyan runs to the king. Keep the visible camp
scenes separate from their native spoken explanations.

The owner also reported that I was silent for Kefka in battle and in
field dialogue. Fight 490 uses native animated enemy 368, with the same
Kefka costume as animated enemy 373. The five shipped animated-enemy
rows use three costumes. Shadow uses `bc_ff6_p004`, Gau uses
`bc_ff6_p012`, and Kefka uses `bc_ff6_p018`. I resolves the costume
of the visibly drawn player-style enemy model. The distinct artwork for
ordinary monsters still comes from their displayed sprite.

### December 15 Doma's king and Cyan's family

The owner requested descriptions of the king's death and Cyan's later
discovery of Elayne and Owain. The FFVI owner log reaches the king at
74929.765, the final exchange at 74987.687, and Cyan's reaction at
74995.406. The family scene begins at 75077.296. The approach through the
castle uses `sc_e_0119`, the throne room uses `sc_e_0119_1`, and the
quarters entry transfers from `sc_e_0120_0` to `sc_e_0120` on map 81.
The cues follow Cyan's movements beside the motionless king, the sentry's
arrival and departure, and Cyan's approach and reactions beside his
wife and son. The narration uses their visible poses.

The full camp sequence now has 71 cue bindings. The 46 additions cover
Leo and the soldiers, Kefka at the river, the Doma sentries falling,
the king's death and Cyan's discovery in his quarters. The earlier
collapse cue now describes the first guard at its original instruction.
The existing
fade and actor checks tie each cue to its native script and visual
command. The river cue describes Kefka leaning over the water. The
next shot shows the effects on the castle guards. All 43 new cue texts
have 12 locales.

The camp and Doma speaker pass adds 56 page bindings. I uses the script,
message and visible actor for the Imperial soldiers, Kefka, the captain,
the Doman sentries, and the king. The same sentry line is spoken by
different soldiers on map 75 and map 83. The two placements each have
their own binding. The king's five pages use actor 2 and his drawn
`mo_ff6_p023` costume.

The replay passed 248 FFVI cue cases, 23 Ghido cue cases, and the
dialogue appearance and battle focus checks. The six-game NPC label and
dialogue pagination checks passed. The catalog has all 666 expected
FFVI appearance keys in all 12 languages. The initial replay exposed a
duplicate first-collapse cue. Reusing its native instruction once
cleared both the duplicate speech and replay failures.

The 79-resource build passed the 47-export smoke check and Defender
reported no threats across the 22 exact files. SHA-256 is
`df82f3c5ebac2c7a0673ab15340a411ef081536c6bd083bc58df6e3d612bf9c9`.
The first install attempt stopped while FFVI was running. The later
[Phantom Train delivery](PHANTOM_TRAIN_JOURNEY_20261103.md#december-15-treasure-approaches)
installed these camp and Doma changes in FFVI. The original scan receipts
are in `build_check/ffpr-camp-doma-descriptions-20261215`. Gameplay
confirmation remains open.

### Queued December 15 FFVI NPC and scene trigger labels

The owner reported `Kefka: Events 0115-` in both the Imperial Camp NPC
list and Interact prompt, and `Event 0124-` under NPCs when Cyan begins
fighting the Imperial troops. Audit the FFVI placed actors that carry
script references and use their character or role names in both paths.
The camp build adds Kefka's plain localized name to both lookups.
The priority [Storyline correction](SABIN_SCENARIO_REVIEW_20261103.md#december-15-cyans-three-battles)
confirms that the second label is Cyan himself. The player speaks to him
from a side that starts the battle. His three NPC entries use Cyan.

### December 15 Magitek Armor escape and Phantom Train scenes

The camp escape covers `sc_e_0128_1` on map 350 through the
return of control. Its 24 bindings describe the soldiers' approach,
the party's reactions, the visible mounting motions and the armor
moving through camp. Each cue has text in all 12 languages. The two
party variants were verified against their native branches, including
Shadow's optional parts. Sixteen visible dialogue pages have exact
speaker bindings. The early vehicle announcement comes from the game.

The scene and dialogue replays passed. The candidate has 272 FFVI and
23 Ghido cue cases, with all 79 embedded resources verified. It passed
the 47-export smoke test and the exact 22-file Defender scan. FFVI
was open during the install attempt. The candidate and evidence are
under `build_check/ffpr-battle-and-magitek-20261215`.

The owner requested descriptions for the decision to detach the rear
cars and for the detachment itself. The owner log reaches the decision at
79117.906 and the two lever interactions at 79144.343 and 79167.656.
Follow `sc_e_0188` through its party variants on map 624, the first
lever on map 362, the exterior cutaway `sc_e_0189_1`, the return
through `sc_e_0188`, and `sc_e_0190` through restored control. Verify
the preceding pursuit and roof jump in `sc_e_0186` and `sc_e_0187`.

The owner also requested the before- and after-battle animations around
Siegfried's chest on map 365. The owner log reaches his introduction
at 79519.453 and the battle at 79534.265. Follow the interaction in
`sc_e_0202` and the post-battle continuation `sc_e_0202_1` through the
chest's appearance and the return of control.

The post-Phantom Train battle sequence starts at the front of the
train in `sc_e_0214_1`, continues through the exterior stop and inside
arrival in `sc_e_0214_2` and `sc_e_0214_3`, and ends after the family's
departure on map 372 in `sc_e_0214_4`. The owner heard only the existing
boarding cue, logged at 79954.546. Preserve it and cover each of the
other verified animation onsets, including disembarkation, the waiting
passengers, Cyan's pursuit and reaction, and the final field handoff.

The train checkpoint adds 68 native cue bindings across five party
lineups on the roof and both arrival and farewell variants. The 48
distinct descriptions use all 12 locales. The replay covers visible
sprite motion, changes to the actual lever and door tiles, fade
reveals, cues between dialogue pages, and the final return to control.
The original family boarding line remains its own cue.

Twenty page or placement bindings cover Cyan's camp appearances,
Sabin's roof sprite, Siegfried, Cyan at the station, and Elayne and
Owain. I can search the larger live actor lists in the camp and train
exterior for these exact placements. The FFVI party lookup also uses
the game's character-specific puppet slot. A hidden sprite and
Siegfried's first offscreen line stay silent.

The owner log at 80730.062 shows the lone `Event` NPC one step west
after the train stops. It leads to `Cyan: ...` at 80763.218 and the
overworld handoff. The map 372 actor is Cyan, ID 1, and the name now
uses his localized NPC label.

Native command, actor, costume and locale validation passed. Production
replays passed the 68 bindings, ordinary dialogue pagination, speaker
lookups, six-game NPC labels, battle feedback and train chest routes.
The SHA-256 for the 79-resource candidate is
`4f9eed273175e0b9a5d6627c6dbc7b468dcbe9c50f7a2dbc66a6e20a0796c2fd`.
It passed the 47-export smoke check and the exact 22-file Defender
scan. FFVI remained open at installation. The staged candidate and
receipts are under `build_check/ffpr-phantom-train-descriptions-20261215`.

### Queued December 15 Narshe reunion and Imperial attack

The owner log has the three-group reunion title at 82150.734, Locke's
warning at 82214.203, the Imperial cutaway at 82270.046 and movement
returning on the cliffs at 82408.500. Cover `sc_e_0249` through
`sc_e_0249_6`, including each group's entrance, the confrontation with
Celes, Kefka's orders, the troop movement, and the party heading for
the cliffs. Include the visible deployment and start of the attack
from `sc_e_0256_2`. The owner keeps control of party formation. The
[priority battlefield-guide fix](FF6_STORY_NAVIGATION.md#december-15-narshe-defense-puzzle-guide)
is tracked separately from these descriptions.

The installed update adds 38 animation and scene cues in all 12
languages. The native comparison verified the room and actor behind
each movement or pose. It also verified 31 dialogue pages for the elder,
Arvis, Banon, the messenger, Edgar, Celes, Kefka, and the uniformed
soldiers. Both soldier lines require the verified matching costumes to
be visible. The production timing and on-demand appearance checks passed,
including hidden actors, unrelated commands, and repeated native clocks.

DLL `5183c3774ad973f13b30499e1783473b51f81d1053e0c10e0ba835e52b1bb8f5`
passed the 47-export smoke test and the exact 22-file Defender scan.
Installation verified all 22 files and 27 protected file states. The
receipts are in `build_check/ffpr-narshe-reunion-20261215`. The player's
natural gameplay confirmation is open.

### December 15 Narshe victory and the frozen esper

The owner reported missing animations after defeating Kefka at
Narshe. The FFVI log locates Kefka fleeing at 102318.250, his field
retreat line at 102326.031, Edgar asking about the esper at 102330.656,
and the party witnessing Terra and the esper react through at least
102392.859. Formation 506 returns to `sc_e_0259_1` on map 19.
The esper scene continues through `sc_e_0259_2` on map 20,
`sc_e_0259_b` on map 581, then `sc_e_0259_3` on
map 20. The flight in `sc_e_0259_4` on world map 1 ends
at `sc_e_0259_5` in Jun's House.

Follow the victory handoff, Kefka's retreat and the party's movements
to the esper. Then review Terra and the esper's individual movements,
other characters' reactions, visible effects and changes of view
through the sequence's actual destination and returned movement.
Bind separate cues to each significant visible animation, including
actions between or without dialogue. Verify playback with the normal
field scene and speech readers in all twelve languages.

#### Narshe victory scene implementation

The new bindings follow 49 native instructions across the six continuations
and retain the established transformation reveal. The battle return shows
the cliffs, Kefka turning and vanishing, and the leader's ready stance.
Kefka's spin is cued on the second authored facing change, after the first
turn has established his direction regardless of the battle approach.
The next view follows the camera toward the esper, the movement on the
ledge, Locke recoiling, the companions falling and Terra approaching the
ice. The close view follows Terra's steps, alternating flashes and the
eruption of light. The ledge return follows her spin, takeoff and the
trail of sparkles. In Jun's House, the cues cover the approach to Locke,
his movements, Edgar entering, the opening door and the group gathering.
Native dialogue and the party arrangement menu own their own speech.

`sc_e_0259_4` uses `SetVehicle` with native ID 7 and boards Trance.
The owner's native state log at 102455.687 records Event 12 entering
Gimmick 11, which is distinct from player-controlled Transport 4. The
new cue observes the exact `External.AirShipAutoManipulate` start
instruction. Its interface implementation starts the native task machine.
Only a matching event generation, world map, script, Trance identity and
drawn player allow speech. The first draw waits through the native fade.
The first fade observation expires after one second. Later cues check the
visible shot as the motion starts, with a 0.15-second draw window. Each
observer stops on an event or map change and keeps only scalars across
frames. The cue leaves the task machine in native ownership and uses the
current transport ID and sprite draw for its observation. The source
inventory and native trace are outside Git in
`tools/ff6-battle-chains-20261215` at the development workspace level.

The playback fixture passed all 50 cues, including the existing Trance
reveal, across the six continuations. It checks the visible cue against
the expected instruction, silence behind the fade, wrong transport and
event cancellation. The native cue and all-six vehicle regressions also
passed. The exact DLL `00a7c627075faacd2d9eb8d6140be62d25e6f9e88e0a23ecbd28834a04b82b76`
is installed in FFVI. The 47-export smoke test and the exact 22-file
Defender scan passed. The files were unsigned and exclusion status was
unverified. Installation verified 22 payload files and 27 protected
states. Receipts are in `build_check/ffpr-narshe-victory-20261215`.
Gameplay confirmation is open.

#### Terra's flight and the airship reader

The owner's log shows the Trance boarding line at 102455.687 and
airship compass and altitude announcements through 102486.734.
The native flight sequence boards transportation ID 7. ID 8 is
the other Trance record. They share the airship movement type and
controller with the Blackjack and Falcon, IDs 4 and 5.

The FFVI flight reader checks the native transportation identity
and actual input owner before sampling the flight camera. It accepts
the Blackjack and Falcon during ready field control. The `V` readout
uses the current transportation name for flight, so the Trance sequence
reads according to the live transport record.

The offline replay exercised both Trance forms, the Blackjack and Falcon,
and normal transport and loading transitions. It passed with silent camera
readouts for both Trance forms. The FFVI build is installed at DLL SHA-256
`fee8ebee868f053d67e332570bccb1e85c03aea97cf4fe8edc0d49cdc03351ae`.
The smoke host resolved all 47 exports. Defender reported no threats on
the 22 exact payload files. The files were unsigned and exclusion status
was unverified. Installation verified 22 payload files and 27 protected
states. Receipts are in `build_check/ffpr-trance-and-npc-names-20261215`.
Gameplay confirmation of the flight change is open.

### Queued December 15 Baren Falls and Gau's introduction

The owner requested the dive into Baren Falls and the sequence that
introduces Gau on the shore afterward. The log reaches the jump choice
at 80832.031 and Gau's naming screen at 80927.875. Follow `sc_e_0218`
on map 375 through the dive and battle entry, `sc_e_0218_1` through the
transfer, and `sc_e_0218_2` on map 376 through Gau's appearance, the
party's reactions, the naming screen, his departure and returned
control.

The owner also requested Gau's first recruitment on the Veldt.
Follow the battle-to-field transition after feeding him Dried Meat
through his visible arrival, interactions with Sabin and Cyan, his
joining the party and the return of control. This is a separate
sequence from his introduction on the shore. The owner log records
Dried Meat at 81123.125, the first exchange at 81159.546, and the
Leap and Rage demonstration from 81311.328. Cover `sc_e_0239_b` on
map 574 and the demonstration in `sc_e_0239` on world map 1.

### Queued December 15 Crescent Mountain Cave entrance

The owner requested the entrance scene with Gau from the party's arrival
through restored movement. The owner log enters the cave at 81527.875
and reaches Gau's response at 81559.609. The scene is `sc_e_0242` on
map 378. Follow the party and Gau through each visible action before,
between and after the dialogue.

The treasure scene on the same map begins at 81594.890 in the owner
log. The work covers the group's approach, Gau's gestures, discovery
and inspection of the glass bowl, and the rapids scene after the
party leaves the cave. Preserve the existing cue for Gau bending
forward on the first treasure page.

The Baren Falls, Gau and Crescent Mountain work adds 76 animation cues
and six placed speaker bindings. The cue replay covers the dive, the
shore and naming scenes, the recruitment and the Imp demonstration,
both cave scenes and the rapids. It retains the existing bowl-scene cue.
The installed game data was checked for the command, actor and visible
art behind each cue. All 76 cues have text in the 12 supported languages.
The production replay passed all 76 additions and 363 earlier scene
cues. Speaker lookup, ordinary pagination, battle feedback and results,
Phantom Train routes, and the six-game NPC label audit also passed.

The 79-resource candidate, SHA-256
`a593069b8932f499109595c6a54b6b3b06ba1724b7e55f5fb68e92de63367b9c`,
passed the 47-export smoke check and the exact 22-file Defender scan.
The installer found FFVI open. Receipts are in
`build_check/ffpr-veldt-descriptions-20261215`. Live cue coverage remains
to be confirmed in gameplay. The cumulative Narshe defense build later
installed these descriptions in FFVI. [Installation evidence](FF6_STORY_NAVIGATION.md#december-15-narshe-defense-puzzle-guide).

## Queued December 7 FFV Ghido scene

The owner reported missing descriptions for the pool jump and the full
first meeting with Ghido. Cover the B5 pool encounter, the jump into the
water, the swim and climb to shore, and the audience through receipt of
the Guardian Branch and restored player control. This stays in the
description queue after the six-game Storyline audit.

The FFV gameplay log (session `369710640`, part 0) enters B5 at
370676.593, opens the pool choice at 370678.921, and arrives in the
chamber at 370691.625. It records the separate shore crossing completing
at 370697.843 and the meeting beginning at 370698.578. The installed map
and script exports identify the actions to review.

1. **Pool and jump.** B5 (map 374), event 1, runs `sc_e_0256`. It stages
   the turtle in the pool and shows Bartz's reaction. The Yes branch
   starts the arm raise and leap into the pool in the actor track at
   commands 109–113. Verify the pool effect, the movement into the
   water and the fade separately. Declining the choice keeps the party
   on B5 and must leave the jump cue silent.
2. **Arrival and shore.** The native transfer to map 375 runs
   `sc_e_0256_1`. The visible lead appears in the water, spins, raises
   his arms and moves toward the bank before control returns in the
   chamber. Separately, event 10 runs the climb onto dry ground in
   `sc_e_0436`. Use the start of each visible action as its cue.
   [Verified shore movement](SCRIPTED_SHORE_LANDING_20261029.md).
3. **Ghido's audience.** Event 1 on map 375 runs `sc_e_0117`. Review all
   31 calls to the actor and effect tracks in order. These include the
   party gathering around Ghido, both pokes and Ghido's reactions, his
   turn and leap that send party members backward, the party's gestures
   and repositioning during the conversation, the sparkle and appearance
   of the Guardian Branch, and the party reforming before control returns.
   The native ending grants the branch and records ScenarioFlag1 117.

The log locates the choice, transfers and dialogue. The native tracks
identify the animation candidates. Verify what actually draws and time
each description from its own animation onset, including actions between
dialogue windows and after the last line.

December 15 checkpoint. The pool reveal, choice-gated jump, water arrival,
swim and shore jump use their four native scripts. The full audience has
cues for the party gathering, both separate pokes and turtle reactions,
Ghido's turn and leap, the party's recoil, Ghido and Bartz moving and
gesturing, the sparkle and branch reveal, the bow and the regroup before
control returns. The native branch that declines the jump exits without
reaching the jump track. The Guardian Branch remains a native award.

The source comparison matched 23 registrations and 22 distinct phrases in
12 locales. The combined production replay passed all 23 Ghido bindings
and 201 FFVI cases. Dialogue appearance and pagination, 79 embedded
resources, the 47-export isolated smoke test and the 22-file exact Defender
scan passed. The installer verified all payload hashes and 27 protected
states in FFV. FFVI was running and retained its prior build at this
checkpoint. The scanned DLL is
`b48e4c2324068de61acdadb0ef6eb0b45908ae3cf8f74efa80a789021c42abd4`.
Receipts are under `build_check/ffpr-ghido-descriptions-20261215`.
Gameplay confirmation remains open.

## Queued December 8 FFV Forest of Moore fire scene

The owner reported missing visual descriptions during the fire scene.
Replay the native `sc_e_0119` sequence from the fire trigger through
the intervening cutscene and return of control in the burning forest.
Verify the visible fire effects, character actions and scene changes.
Give each distinct action or effect a concise description at its own
animation start, including sequences between dialogue windows and
after the last line. Use the existing Visual descriptions setting
and cover all twelve languages when implemented. Keep this work
after the six-game Storyline audit.

[Native fire scene and playable arrival](FF5_FOREST_OF_MOORE_20261105.md#fire-and-refuge-arrivals).

The update covers 15 native cues with ten distinct descriptions in all
12 languages. The sequence covers the shaking ground, the party's
reactions, the world-map fire and the return to either burning forest.
The native `Shake` callback reads its third operand to start or stop the
movement. The two starts use that producer and the three stop bindings
were excluded from speech. The world fire and the moving flames use
their actual visible particles. The production replay passed every cue,
including the four shared instructions on both map layouts.

DLL `db424788e46ca5defc0f697bd2ca913771a72188db0ab33d5f1bfad7eaa58089`
passed dialogue regression checks, the 47-export smoke test, and the
exact 22-file Defender scan. Installation verified all 22 files and 27
protected file states in FFV. Receipts are in
`build_check/ffpr-moore-fire-20261215`. Timing in gameplay remains open.

## Queued December 8 FFV Guardian Tree boss scenes

The owner reported missing visual descriptions in the Guardian Tree
scenes before and after the boss fight. Replay the buildup through
battle entry, then the victory sequence through the return of player
control. Verify the visible character actions, effects and scene
changes. Time each description to its animation start, including cues
between dialogue windows and after the final line. Use the existing
Visual descriptions setting. Keep this work after the six-game
Storyline audit.

Give special attention to the full sequence in which Exdeath is
unsealed. Follow the visible changes to the seal and crystals, and
track where each party member goes, what happens to them, and how
they react. Continue tracking the party across cutaways and
transitions until control returns. Describe each verified action at
its own start.

The FFV log from session `463842218`, part 1, records the Guardian Tree
dialogue around `465471.250`. Use it to locate the sequence and verify
the animation cues against what the game displays.

### Queued FFV aftermath of Galuf's fight with Exdeath

Replay the field scene from the end of Galuf's fight with Exdeath
through the brief return of player control. Then speak to Krile and
follow the next scene all the way through the next return of control.
Track what happens to Galuf, Krile and the other party members
throughout both scenes. Describe the missing
visible actions and effects at their animation starts, including
actions between dialogue and after the last line. Keep this work
after the six-game Storyline audit.

The owner confirmed that Galuf's animation was described. Preserve
that coverage and verify the existing cue's timing against the
visible action during the replay. FFV log session `463842218`, part 1,
records the end of the battle at `466017.312`, the return to Guardian
Tree Interior at `466019.562`, and the existing cue for Galuf,
the party gathering, and Krile's reaction at `466051.812`.
The same log records the interaction with Krile at `466147.953`
and the next scene's dialogue from `466157.375`. Verify the actions and
effects around her and the party during this separate scene.

Include the dialogue pages in these scenes in the
[six-game speaker sprite audit](#queued-speaker-sprite-coverage).

### Guardian Tree animation coverage

The 60 cues cover the seal chamber, the opening battle, the crystals
shattering and exposing Exdeath, the party being struck down, the cutaway
to Krile with the moogle and wind drake, and Galuf shielding Krile and
walking toward Exdeath. The return from Galuf's battle follows Exdeath's
retreat, the healing attempts, the reactions around Galuf, and the brief
return of control. The separate interaction with Krile follows the tree
and crystal effects, the transfer to Krile and the flight away.

The source check matches each cue to its script command and staged actor
across maps 12, 167, 383 and 384. Each line has all 12 locales. Movement,
tile changes, actor poses, color and visible effects follow their existing
native producers. The previously heard Galuf appearance cue still belongs
to its original dialogue page. Speaker coverage is tracked in the audit
above. Gameplay audio confirmation is pending.

The scene replay passed all 60 new cues alongside the earlier FFV and
FFVI cases. Dialogue appearance, pagination, Serpent Trench choices,
Storyline runtime and the 35-case FFVI party menu check also passed.
The isolated check resolved all 47 exports, and Defender reported no
threats in the 22 exact payload files. The DLL is unsigned and exclusion
verification was unavailable. The installer verified 22 installed files
and 27 protected states in each of FFV and FFVI. The installed DLL SHA-256
is `3a6bbbd870bccc6eeea9c3554a9d3bfd2443e0972ec79bf9272f941d74d19486`.
Receipts are under `build_check/ffpr-party-and-guardian-20261215`.

## Queued December 8 FFV Castle Exdeath scene with Krile and the werewolves

Review the Castle Exdeath 3F scene from Krile's first movement through
the cutaway to Kelger and the werewolves. Follow the return to Krile,
the visible changes in the castle, and the party through restored
control. Describe each distinct action and effect at its verified
animation start, including actions between dialogue windows and after
the last line. Keep this work after the six-game Storyline audit.

FFV log session `467074750`, part 0, records Krile's scene by
`467205.000`, Kelger's cutaway by `467220.515`, and the return to
Krile by `467298.453`. Use the native `sc_e_0123` sequence and its
continuations to locate the animations during replay.

The 22 cues follow Krile breaking from the group, the party's movements
behind her, the werewolves gathering around Kelger, and the appearances
and departures of Galuf and Kelger. The return to Krile describes the
green light, flashes, camera shake, regrouping and tile change by the
stairs. The exact native cue sources are maps 319, 166 and 393. The
stair cue uses the tile animation, which shares an ID with a separate
minimap marker. All lines are available in the 12 game locales.

The production scene replay, dialogue appearance and pagination checks,
and FFVI party menu regression passed. The isolated host resolved all 47
exports. Defender reported no threats in the 22 exact payload files.
The DLL is unsigned and exclusion verification was unavailable. The
guarded installer verified all 22 files and 27 protected states in FFV.
The installed DLL SHA-256 is
`7ae3401eb750c3d274e5a7759c1becbfe78fc8dabc452501159cdfec63bb6084`.
Receipts are under `build_check/ffpr-castle-krile-20261215`. Gameplay
audio confirmation is pending.

### FFV movement cue registration

The first Ghido, Guardian Tree and Castle Exdeath builds contained 20
movement cue bindings whose native producers were registered only in FFVI.
The individual cue replays called their detours directly. Those checks
passed while the FFV runtime missed the native events.

Both installed games expose the same one-argument Puppet methods for
`Lerp` and `MoveTo`. FFV now registers both through the existing bounded
scene observer. The new installer-level replay checks every scene cue
against the native producer registered for its title. It reproduced all
20 gaps on the prior revision. The fixed build passed the registration
and timing checks, the dialogue replays and the FFVI party menu regression.
Movement still requires an on-screen actor and observed displacement.

The isolated host resolved all 47 exports and Defender reported no threats
for the 22 exact files. The DLL is unsigned and exclusion verification
was unavailable. The guarded installer verified all 22 installed files
and 27 protected states in FFV. The installed DLL SHA-256 is
`a6f6e798ebc9e05d77fee27e890ae7708ffbc3b547f3e9b139859fcc75f23c5f`.
The prior failure and corrected delivery receipts are under
`build_check/ffpr-ffv-movement-descriptions-20261215`.

## Queued December 10 FFV Castle Exdeath Gilgamesh scene

Review the Castle Exdeath encounter on map 403 from the first visible
action through the return of player control after battle. The reported
gap begins before Bartz says “Ah geez, not Gilgamesh again!” The line
is `E0124_00_403_a_01` in `sc_e_0124` on `Map_30441_19`. Follow the
encounter and its continuations `sc_e_0124_1` and `sc_e_0124_2` to
verify the actions around the battle and through the aftermath.

Narrate each missing visible action at its animation start, including
Gilgamesh’s actions and the party’s reactions between or after lines.
Replay the battle as part of the same scene. Capture the onset of the
transformation, what visibly changes about Gilgamesh, and any other
actions conveyed only by animation. The native transformation line
`E0124_00_403_b_06_04` announces the morph. Preserve its dialogue and
describe the visual information around it without repeating the line
or standard attack and status announcements.
Keep the scene after the six-game Storyline audit and include its
dialogue in the [speaker sprite audit](#queued-speaker-sprite-coverage).

The nine field cues match Gilgamesh's approach, Bartz's surprise and
pursuit, their standoff, the shot after battle and the chest lid's
tile animation. The battle adds a separate cue for the actual drawn
many-armed form. The native morph line stays with the battle dialogue.
Both sets of cues use all 12 game languages.
[Battle ownership and timing](BOSS_VISUALS_20261112.md#queued-december-10-ffv-castle-exdeath-gilgamesh).

The field replay and battle visual check passed, including the preserved
native result while loading, visible incoming art and cancellation.
Dialogue appearance and pagination passed. The isolated host resolved
all 47 exports and Defender reported no threats in the 22 exact files.
The DLL is unsigned and exclusion verification was unavailable.
The guarded installer verified all 22 files and 27 protected states
in FFV. The installed DLL SHA-256 is
`6b1211ac47f8206a606de1b8987538dd821bb435799c60ab7b9e9a02b144787d`.
Receipts are under `build_check/ffpr-party-opening-and-gilgamesh-20261215`.
Gameplay audio confirmation is pending.

## Queued December 10 FFV after the Castle Exdeath victory

Review the victory continuation from the return to Castle Exdeath
through the crystals breaking, the scene change, the party's reaction to
Castle Tycoon, and the first controllable field position in the merged
world. Verify what happens to the party and surroundings in each shot.
Time each missing cue to the visible action's start, including actions
between dialogue and during scenes without dialogue.

The owner log records Exdeath's defeat at `596173.562`, Lenna's first
crystal reaction at `596193.546` and the native-ready merged world on map
19 at `596267.703`. Follow `sc_e_0125_1` from the castle, `sc_e_0125_2`
on map 591 and `sc_e_0125_3` on map 19. The last continuation sets
Storyline receipt 125. Keep the description work after the six-game
Storyline audit. Include these dialogue pages in the
[speaker sprite audit](#queued-speaker-sprite-coverage).

The victory continuation now has 28 additional cues and retains the
existing first crystal shatter description. Map 406 supplies the party's
approach, the flashes and shaking, their fall, the three crystals and
the animated doorways beneath them. The three door placements use the
same audited two-frame animation. Map 591 supplies the six-second reveal,
the brief raster distortion, and each character rising and reacting.
The world-map reveal and regrouping on map 19 precede restored control.
The native source check verifies all three continuations and all 12
languages. The scene replay covers the long reveal and the new
`ScreenEffect` command alongside the existing producers.

The scene, dialogue appearance, pagination, boss visuals and FFVI
party menu replays passed. The isolated host resolved 47 exports.
Defender reported no threats in the 22 exact payload files. The DLL is
unsigned and exclusion verification was unavailable. The guarded
installer verified all 22 files and 27 protected states in FFV.
The installed DLL SHA-256 is
`4c32b4f7514918f1998f0123d388f748a2e38c7be67908296613ed3630af7624`.
Receipts are under `build_check/ffpr-castle-victory-20261215`.
Gameplay audio confirmation is pending.

## Queued December 10 FFV Castle Tycoon welcome and banquet

Review the merged-world visit from the castle welcome through the
banquet, the later courtyard and overnight scenes, and the final departure.
Continue until the player can walk again on merged-world map 19. Include
visible actions during the preparations and
Faris's entrance, what the party does between dialogue windows, and
the separate scene with Krile. Time each needed cue to its animation
start.

The welcome starts in `sc_e_0126` and continues in `sc_e_0126_1`. The
banquet preparations line `E0126_00_072_a_09` locates that part of the
scene. Follow `sc_e_0127` and the throne-room exchange `sc_e_0128`, which
starts with Krile asking about Faris and Lenna. Review the separate
pre-exit scene `sc_e_0129` on map 70 and describe the visible actions
around the bridge announcement and the party leaving. That script owns
the transfer to map 19. The owner log confirms the courtyard return at
`596429.937`, the Krile interaction by `596432.312`, the throne-room
exchange at `596515.890`, and the departure announcement at `596782.093`.
Keep these descriptions and their [speaker coverage](#queued-speaker-sprite-coverage)
after the six-game Storyline audit.

The 44 cues follow the chancellor's greeting and the guards on map 72,
then the entry into the hall, Faris in her dress, Bartz's reactions
and the dancers on map 73. The courtyard conversation with Krile,
the return to the throne room and the guard's interruption on the
way out have their own movement and pose cues. The last cue follows
Bartz as he walks out before the script transfers control to map 19.
The source check matches the five native scripts and their staged
actors across maps 70, 72 and 73. All 12 game locales are present.
The scene is installed in FFV in the shared
[Tycoon and Boko checkpoint](#tycoon-and-boko-local-delivery).

## Queued December 10 FFV Boko reunion after Tycoon

Review the reunion near the Pirates' Hideout on map 191 from the first
visible action through the party's conversation with Boko and Koko,
their departure, and the first controllable position with Boko on the
world map. Verify the visible movements and reactions throughout the
scene, and cue each needed description at its animation start.

The owner log places Bartz's first call to Boko at `596916.515` and
Krile identifying Koko at `596956.156`. Follow `sc_e_0130` in
`Map_30020` and `sc_e_0130_1` on world map 19. Keep this work after
the six-game Storyline audit and include the dialogue in the
[speaker sprite audit](#queued-speaker-sprite-coverage).

The 22 cues follow Boko running up, the characters' reactions, the
arrival of the second chocobo, the motions between exchanges, both
riders mounting, Koko waving and the ride out. The last cue follows
the native mounted reveal. The match uses the visible staged actors
on map 191 and the reveal command on map 19. Boko's and Koko's names
use the existing localized game names in all 12 locales.

### Tycoon and Boko local delivery

The scene replay exercised all 66 cues, including guarded visibility,
native motion and the real producer registration. The dialogue appearance,
pagination and FFVI party menu checks passed. The isolated host resolved
all 47 exports. Defender reported no threats in the 22 exact files.
The DLL is unsigned and exclusion verification was unavailable. The
guarded installer verified all 22 files and 27 protected states in FFV.
The installed DLL SHA-256 is
`345d105cf8e8da160dfd89307650a224b64dcd2a0ee04e1d1a1754c1d24f3e53`.
Receipts are under `build_check/ffpr-tycoon-boko-20261215`. Gameplay
audio confirmation is pending.

## December 10 FFV Death Valley and Antlion

Review the Death Valley crossing from the moment the ground gives way.
Describe what visibly happens to the party and Boko as they fall, the
actions leading into the Antlion fight, and the visible aftermath through
Faris's rescue and the return of player control. Give each action its own
cue at animation start. During the fight, cover visible actions the game
does not already explain with its battle announcements.

The owner log records the Death Valley entry at `597076.031` and Antlion
at `597123.062`. Follow the approach branches `sc_e_0131`, `sc_e_0131_3`
and `sc_e_0131_4` into map 408, then `sc_e_0131_1`, `sc_e_0131_2` and
the separate rescue continuations `sc_e_0132`, `sc_e_0132_1` and
`sc_e_0490` through `sc_e_0492_2`. Review the rope's arrival, the party's
attempts to climb, how Faris and Boko get out, and the travel back to the
world map through player control. The owner log records Bartz seeing
Faris at `597427.250` and her response at `597450.234`. Keep this work
after the six-game Storyline audit and include the dialogue in the
[speaker sprite audit](#queued-speaker-sprite-coverage).

**December 15 implementation and battle review.** The field cues cover all
three ground collapses, the fall into the nest, the two Antlion sprites closing
in, the post-battle return, the rope and separate climbing attempts, Faris's
rescue of Boko and the party, and the return to the world map. The 57 cues
are keyed to the native map, script, actor, instruction and visual producer.
Sprite movement waits for visible displacement. Rope segments are tracked
through their exact sprite and tile animation. The same English descriptions
and their 11 translations are shared across equivalent collapse entrances.

Encounter 475 and `sc_ai_336_Antlion` identify the battle actions. Dischord,
Digestive Acid, Critical Attack and Flee have native localized action names.
The two unnamed final actions switch to a variant with the same Antlion
sprite and entrance and disappearance types, and restore HP. Neither action
selects a separate visual effect. Existing native battle speech covers the
named attacks and retreat. The field cues describe the Antlions' approach
before the battle and the party's visible recovery after it.

All 57 cues passed timing and renderer checks, including consecutive climb
and slide instructions on the same actor. Dialogue pagination, boss visuals,
and FFVI party arrangement passed the focused regressions. The DLL host
resolved 47 exports. Defender found no threats in the 22 exact payload
files. The DLL is unsigned and exclusion verification was unavailable. The
guarded FFV installer matched all 22 files and preserved 27 protected file
states. Installed SHA-256
`663596af200b7ae991d761c3d9c31456ac37faf065bd701cbae8f15347d4db30`.
Receipts are in `build_check/ffpr-death-valley-20261215`. Gameplay audio
confirmation is pending.

## December 10 FFV first merged-world Ghido scene

Review the first merged-world meeting with Ghido, starting at the
scene trigger in the cave on map 630. Describe the party's and Ghido's
visible actions, reactions and scene changes from their animation starts.
Follow each cutaway and return to the cave, then the arrival at the
Library of the Ancients through the first return of player control.

The owner log identifies the cave arrival at `597537.156`, Bartz first
calling to Ghido at `597612.765` and Ghido's reaction at `597623.109`.
Follow `sc_e_0133` and its continuations `sc_e_0133_1` through
`sc_e_0133_10`. The last writes Storyline receipt 133 in the library.
Keep the scene after the six-game Storyline audit and include it in the
[speaker sprite audit](#queued-speaker-sprite-coverage).

**December 15 implementation and verification.** The 65 cues follow the
eleven stages and ten native map transfers. They cover Bartz righting
Ghido, the splinter and armored figure, the two world-map views of Tycoon,
the castle interior, the lightning and duel in the cave, the party's
landing outside, and the library meeting through the joining of the two
books. The final library stage restores the positioned player and writes
Storyline receipt 133.

The castle flames start offscreen and are moved into the shot by their
puppet. The shared position observer requires actual displacement and a
visible emitter. The focused renderer check covers both conditions and
preserves the existing sprite checks. The staged particle, sprite and
screen producers passed the normal cue entry-point replays in all 12
locales. Dialogue pagination, boss visuals and FFVI party arrangement
passed again. Exact-source evidence is recorded under the local FFV
scene extraction, including the native transfer and prefab checks.

The DLL host resolved 47 exports. Defender found no threats in the 22
exact payload files. The DLL is unsigned and exclusion verification was
unavailable. The guarded installer verified all 22 files and preserved 27
protected file states in FFV. Installed SHA-256
`c612a1518f2667e9586f6c4d8966a743af3c723b00772c9098ab197a34a193d4`.
Receipts are in `build_check/ffpr-merged-ghido-20261215`. Gameplay audio
confirmation is pending.

## December 10 FFV Guardian Tree and Shifting Sands scenes

Review the Guardian Tree visit in the merged world on map 409. Follow
`sc_e_0134` through its return of control and describe the visible
changes around the tree and the party's reactions at their animation
starts. The owner log records the arrival at `598297.187` and Bartz's
first line about the tree at `598302.953`.

Continue with the separate Shifting Sands scene. Follow `sc_e_0135`
from the world map through `sc_e_0135_1` in the desert and the native
return in `sc_e_0135_2`. Verify the visible sand movement and effects,
the party's actions, and the first controllable position before the
onward Pyramid route. Time each missing cue at the visual onset.
Keep both scenes after the six-game Storyline audit and include their
dialogue in the [speaker sprite audit](#queued-speaker-sprite-coverage).

**December 15 implementation and verification.** Nine cues cover the
walk to the Guardian Tree, the three reactions, Krile stepping back and
the party rejoining. The map stages the existing tree view and the event
animates the party around it. The separate sand scene has eight cues for
the motionless sand at the reveal, Bartz looking and jumping, Faris and
Krile following, and the return to the desert on the world map. The
return script restores the player at (50,121) and records receipt 135.
Both passed timing and renderer checks in all 12 locales. They were
installed with the Pyramid entrance descriptions below.

## December 10 FFV Pyramid of Moore opening

Review the entrance scene on map 410 from the first player interaction
through the guardian encounter and the return of control with the door
open. Verify the visible movements at the entrance before battle and
the party's actions and door animation after victory. Cue each missing
description at its animation start, including actions between dialogue
and after the last line.

The entrance uses `sc_e_0136` and the victory continuation
`sc_e_0136_1` on `Map_30460`. The owner log resumes directions to the
interior by `598733.640` and enters 1F at `598753.343`. Keep the scene
after the six-game Storyline audit.

**December 15 implementation and verification.** Fourteen cues cover the
flash, Bartz stepping back, the two field statues moving both ways, the
ground shake, the two statue removals before the return from encounter 483,
the party spacing, the Sealed Tome, its page, the doorway flames, the
white glow and the door opening. The door cue waits for the native frame
of tile region 27 to change. The party then regroups as receipt 136 is
recorded. The timing and visible-renderer checks passed for all 31 cues
across the three scenes in 12 locales. Dialogue pagination, boss visuals
and FFVI party arrangement passed the focused regressions.

The DLL host resolved 47 exports. Defender found no threats in the 22
exact payload files. The DLL is unsigned and exclusion verification was
unavailable. The guarded installer verified all 22 files and preserved 27
protected file states in FFV. Installed SHA-256
`23e7a7b0f53eec1be53929c9fbfd551709f452e88c935ad3c066d0787e14c125`.
Receipts are in `build_check/ffpr-guardian-sand-pyramid-20261215`. Gameplay
audio confirmation is pending.

## December 10 FFV Pyramid tablet aftermath

Review the separate tablet scene beginning at actor 3 in the upper Pyramid
chamber (map 426). The owner log records the interaction prompt at
`608674.593`, scene entry at `608679.421`, and the tablet award at
`608682.640`. Follow each continuation through the party's first controllable
position on the Pyramid exterior. The verified transfer chain ends with
`sc_e_0137_7` on map 410 at (25,21), Upper. [Tablet sequence and native return](FF5_PYRAMID_20261104.md#december-1-native-trap-and-timer-ownership).

Identify the visible actions in the chamber, the party's reactions, the
exterior and world-map changes, and Bahamut's appearance and movements.
Check for further visible actions after the last dialogue line. Play each
missing description at the start of its own animation or visual effect.
The award and dialogue timestamps locate the scene for review. Queue the
entire pass after the six-game Storyline audit and include its dialogue in
the [speaker sprite audit](#queued-speaker-sprite-coverage).

**December 15 implementation and verification.** The 29 added cues cover
Bartz approaching and reaching for the tablet, the shaking chamber, the
two stages of the rising floor, rooftop emergence, the coast sinking,
Bahamut's climb, the party's reactions, the ship on the water and Bartz's
last step on the roof. The existing water and dragon appearance cues
still mark their original effects. The approach uses FFV's native
`Puppet.Route` with the same first-clock, map, event and drawn-sprite
checks as other movement. The normal registration replay exercised that
FFV route entry and the previous FFVI route entries. The field animation,
renderer, dialogue pagination, boss visuals and FFVI party arrangement
checks passed. All 12 languages are present.

The DLL host resolved 47 exports. Defender found no threats in the 22
exact payload files. The DLL is unsigned and exclusion verification was
unavailable. The guarded FFV installer verified all 22 files and preserved
27 protected file states. Installed SHA-256
`d6151495ec33ac51f3f798af695e0fa75cd3cceeb19d6d79fd5e5724f727052f`.
Receipts are in `build_check/ffpr-pyramid-tablet-20261215`. Gameplay audio
confirmation is pending.

## December 10 FFV return to the Guardian Tree for Lenna

After taking the first tablet, the party returns through the Guardian Tree
to reach the land on its east side. Review the separate scene that begins
at actor 18 on map 409. The owner log records reaching that contact at
`608909.578`, the first wind drake line at `608913.828`, and Lenna's arrival
at `608926.328`. Use `sc_e_0138` and its five continuations to follow the
world-map and library cutaways, the return to the tree, the Melusine battle,
and Lenna rejoining. Finish at the first controllable world-map position at
PointIn 16 after `sc_e_0138_5`.

Describe the drake and Lenna's visible actions, the party's reactions and
the visible events during the cutaways. Include any missing actions in the
encounter introduction and aftermath. Cue each description at the start of
its animation or effect. Keep the scene after the six-game Storyline audit
and include this dialogue in the [speaker sprite audit](#queued-speaker-sprite-coverage).

**December 15 implementation and verification.** The 42 added cues cover
the drake's shadow, swoops and departure, the party rushing to Lenna,
the possession and knockbacks, the library cutaways, the drake's return,
Melusine's appearance and Lenna lying on the ground after the encounter.
The field return uses the exact preset-2 wave centered at Lenna's tile.
The final script stages everyone's approach and restores control on the
merged-world map at PointIn 16. The existing Void sphere cue marks its
original emitter. Timing, visible renderers, all 12 localizations,
dialogue pagination, boss visuals and FFVI party arrangement passed
focused checks.

The DLL host resolved 47 exports. Defender found no threats in the 22
exact payload files. The DLL is unsigned and exclusion verification was
unavailable. The guarded FFV installer verified all 22 files and
preserved 27 protected file states. Installed SHA-256
`34961c55f59961eba7970c457c8f10089f5ab6774c5d8adeee8c8bba1ba735a8`.
Receipts are in `build_check/ffpr-lenna-rescue-20261215`. Gameplay audio
confirmation is pending.

## December 10 FFV airship recovery and the Void

Review the first boarding of the ship on merged-world map 19 after
Lenna rejoins. The owner log confirms walking from the tree's east-side
return to the actual ship. The boarding prompt is at `609240.984`.
Krile's warning at `609250.468` and Exdeath's invocation at `609273.718`
locate the start of the later cutaways.

Follow `sc_e_0139` through `sc_e_0139_17`. Review the party's boarding
and the ship's recovery, Exdeath's visible actions as he summons the
Void, the effects in each location the scene visits, and the party's
reactions when the scene returns to them. Include any action after the
last dialogue and finish at the first controllable flight, when the
final continuation places vehicle 7 at (174,46) on map 19. Give each
distinct animation or effect its own cue at onset. Keep the sequence
after the six-game Storyline audit and include its dialogue in the
[speaker sprite audit](#queued-speaker-sprite-coverage).

**December 15 implementation and verification.** The 47 cues follow the
deck meeting, first airship flight, Exdeath's effects in the Rift, the
Castle Walse, Istory, Moogle Village and Lix cutaways, and the party's
reactions aboard ship. The final stage places vehicle 7 and the player at
(174,46) on map 19, records receipt 139 and reveals the controllable flight.
The FFV flight instruction calls native `Puppet.Move`, and the cue checks
for the staged ship's actual displacement while its renderer is visible.
The focused replay verified that first movement, the consecutive deck
actions, the exposed effects and cancellation during covered transitions.
All 12 languages are present. Dialogue pagination, boss visuals and FFVI
party arrangement passed the targeted regressions.

The DLL host resolved 47 exports. Defender found no threats in the 22
exact payload files. The DLL is unsigned and exclusion verification was
unavailable. The guarded FFV installer verified all 22 files and preserved
27 protected file states. Installed SHA-256
`22ab66b0b011dcde1fcdb4d7a1636f59f1ee9144104be99e8453f46816557345`.
Receipts are in `build_check/ffpr-airship-void-20261215`. Earlier finished
check transcripts were consolidated under `build_check/ffpr-december15-verification-logs.ndjson`
with their original paths and hashes. Gameplay audio confirmation is pending.

## December 10 FFV Island Shrine entrance

Audit the exterior entrance on map 427 (`Map_30471_1`). Start at actor 1
and follow `sc_e_0141` through the Gargoyles' appearance and encounter,
then `sc_e_0141_1`, `sc_30471_1_door` and the separate entrance scene
`sc_e_0493` at actor 10. Verify when each contact plays and continue
through the shrine opening and the player's first controllable position
after the entrance sequence. The owner log records both Gargoyles down
at `621157.531` and the tablet verse at `621172.140`.

Review the statues and Gargoyles at the start of the encounter, the door
and seal effects, and any visible actions between dialogue or after the
last line. Play each missing description at the start of its animation.
Keep this after the six-game Storyline audit and add any dialogue speakers
to the [speaker sprite audit](#queued-speaker-sprite-coverage).

**December 15 implementation and verification.** The cues cover the first
flash and two moving stone figures, the return after the encounter, the
ordinary door script and the separate Tome ritual. The Gargoyle wording
uses the actual `MO_FF5_B024_C00` stone figure artwork with pointed horns
and pale edges. The native map setup removes the encounter after receipt
141 and uses door flag 183. Tile region 2 owns the door change in both
opening scripts. See the combined delivery record below.

## December 10 FFV Istory Falls scenes

Keep these descriptions after the six-game Storyline audit.

- **Gargoyles at the entrance.** Start at event 1 on map 476
  (`Map_30521_1/sc_e_0149`). The native event assigns movement to
  Gargoyle statue actors 14 and 15 before the battle. Verify when each
  statue first moves and describe their appearance at that moment.
  Check the initial approach and the already-cleared entrance. The
  owner log announces entrance at `636475.421` and the two Gargoyles
  in battle at `636489.609`.
- **Sealed Tome and entrance opening.** Trace the separate post-battle
  event 70 on map 476 (`sc_e_0446`). Verify the visible action with
  the tome, the seal opening, and any other changes through the return
  of control. Time each cue to the start of the action or effect.
- **Leviathan scene.** Review the fourth-tablet interaction and boss
  scene on B6 (map 484, actor 4 `sc_e_0150` and event 5
  `sc_e_0151`). Check the lead-in, Leviathan's visible appearance and
  actions, and any post-battle actions through the first controllable
  field state. Verify which cues are missing before writing text. Keep
  the dialogue speakers in the existing
  [speaker sprite audit](#queued-speaker-sprite-coverage).
- **Leaving with the fourth tablet.** The owner reported missing animation
  cues when attempting to leave B6 after taking the tablet. The December 11
  FFV log records the pickup at `41898.062`, the confrontation at
  `41912.375`, and the later Leviathan message at `42002.375`. Start with
  the exit attempt and trace the confrontation, each visible action in the
  aftermath, and the return of control. Attach each cue to the start of
  its animation. Check the overlap with the Leviathan entry above so each
  action is covered once.

**December 15 implementation and verification.** Map 476 gets cues for
the statue motions and the separate Tome seal. The native map setup
uses receipt 149 for the encounter and seal flag 37 for the opened
entrance. On map 484, the tablet lift, red monster, water spray,
Leviathan's rise, the blue flashes, the monster's disappearance and
Leviathan's return belong to the pickup and exit confrontation. The
optional direct challenge is a separate encounter, 487. Its victory
script owns the reappearance, flicker, green light and Bartz's gesture.
The cue registry has one entry per described action in each native
continuation. See the combined delivery record below.

## December 11 FFV Great Sea Trench Gargoyles

Cover the Gargoyles coming to life at the Great Sea Trench entrance, on
B1 map 462 (`Map_30611_1`). Event 7 (`sc_e_0147`) stages a flash, shaking,
and puppet movement before the encounter. Statue actors 8 and 9 flank the
entrance. Check the visible sequence and time each missing cue to the start
of the effect or movement it describes. Verify the first approach and a
return after the encounter has been cleared.

The owner's FFV log enters Great Sea Trench B1 at `51020.953`, records
the field event beginning at `51022.890`, and announces the formation of two
Gargoyles at `51030.359`.

Continue after the battle with `sc_e_0147_1`. Review the book and page
around the tablet verse, the shaking and color changes, and the entrance
animation that opens the route to B2. Describe each visible action at its
onset, including actions after the verse, and follow the scene until the
player regains control. The owner log records both Gargoyles defeated at
`51124.109`, the post-battle event starting at `51127.453`, the verse at
`51131.140`, and field control returning at `51140.484`.

Keep both parts in the description queue after the six-game Storyline audit.

**December 15 implementation and verification.** The statue pair, flash
and tremor lead into the battle. The return reveals the cleared entrance
and follows the Tome, page, flames, glow, tile region 6 and party regroup.
Receipt 147 replaces the first-visit encounter group with the cleared
entrance group when the map initializes again.

**Combined delivery.** The entrance, Tome and Leviathan scenes add 62
cues in 12 locales. The first build exceeded MSVC's constant-evaluation
limit while sorting the larger cue registry. The scalar lookup key keeps
the original game, instruction type and signed actor ordering and builds
within the same limit. The production timing replay, renderer checks,
dialogue pagination, boss visuals and FFVI party arrangement all passed.
The DLL host resolved 47 exports. Defender found no threats in the 22
exact payload files. The DLL is unsigned and exclusion verification was
unavailable. The guarded FFV installer verified all 22 files and preserved
27 protected file states. Installed SHA-256
`ea3d62aa86d8374ae397f2d9def758336ae36c0707100f53c42a5f3166a36504`.
Receipts are in `build_check/ffpr-gargoyles-leviathan-20261215`. Gameplay
audio confirmation is pending.

## December 11 FFV Phoenix Tower appearance

Review the Phoenix Tower scene from the first visible action through the
return of player control. Cover Hiryu's actions, the party's visible
reactions, Phoenix's appearance, and any animation that follows it. Time
each missing description to the start of the action or effect, including
movements between dialogue and after the final line. Keep this in the
description queue after the six-game Storyline audit.

The owner's FFV log records the nearby scene trigger at `56374.453`,
Lenna calling to Hiryu at `56386.734`, and Krile asking about the wind
drake at `56411.140`. Use these as scene locators and verify animation
timing against the native sequence.

**December 15 implementation and verification.** The 35 cues follow
Hiryu on the summit, his launch and dive, the burning-flight cutaway,
Lenna's memory in the palace and by the drake, and the rising light,
award flash and party regroup at the tower. The native memory route
goes through maps 632, 74 and 71 before the final summit scene. The
map 70 script with the same name simply transfers to the summit. The
first-visit and already-cleared opening instructions are distinct.
The flashback flame and the small light use their staged emitters and
sprite. The final continuation records receipt 165 and restores the
player. See the combined delivery record below.

## December 10 FFV Syldra at the Pirates' Hideout

Cover the merged-world scene on map 195, from event 95 and native
`Map_30021_4/sc_e_0286` through the summon award and the return of field
control. Use the scene's visible actor and effect starts to cover Syldra's
appearance, Faris and Krile's individual reactions, and what changes
before and after the farewell. Review each action at its animation onset,
including actions between lines and after the last dialogue.

The owner log enters the hideout at `625887.265`, records Faris's first
line at `625894.312`, and announces the summon award at `625944.921`.
Keep the descriptions after the six-game Storyline audit and include the
scene in the [speaker sprite audit](#queued-speaker-sprite-coverage).

**December 15 implementation and verification.** The 15 cues use
the separate Faris, Bartz, Lenna and Krile tracks, Syldra's visible head,
four distinct reappearances and pose change, and the farewell flash.
The final movement cues reach the native summon reward and restored
field sprite. See the combined delivery record below.

## December 10 FFV Bahamut at North Mountain

Start with actor 22 on the Mountaintop (map 233), before the first
dialogue the owner heard at `627050.062`. The game enters the summit at
`627026.000`. Follow `Map_30110/sc_e_0164`, the merged-world cutaway
`Map_10040/sc_e_0164_1`, the return in `sc_e_0164_2`, and the victory
continuation `sc_e_0164_3` through the reward and restored field control.

Describe Bahamut's visual arrival and movements and any party reactions
at their animation starts. Include changes on the world map and the
summit before the encounter, plus any visual action after the battle.
Keep this after the six-game Storyline audit and cover the encounter in
the [speaker sprite audit](#queued-speaker-sprite-coverage).

**December 15 implementation and verification.** Eleven cues describe
the summit approach and party motions, Bahamut flying south into the
world-map view and approaching the mountain, the blue summit tint,
and the party's visible return and gestures after encounter 490.
The cutaway has the dragon's rendered sprite. The challenge line
and post-victory regroup use the party's summit shot.

**Combined delivery.** All 61 cues passed timing and visible-renderer
checks and are present in 12 locales. Dialogue pagination, boss visuals
and FFVI party arrangement passed the targeted regressions. The DLL
host resolved 47 exports. Defender found no threats in the 22 exact
payload files. The DLL is unsigned and exclusion verification was
unavailable. The guarded FFV installer matched all 22 files and preserved
27 protected file states. Installed SHA-256
`28ea6c45fc9f9db29e0997e6b7c25cab7cef3a2e967a589516fa5cb9c5ef87ef`.
Receipts are in `build_check/ffpr-summon-scenes-20261215`. Gameplay audio
confirmation is pending.

## Queued December 10 FFV Fork Tower party placement

Cover the party assignment on map 443. The owner heard the four choice
prompts at `628532.312`, `628567.953`, `628587.984`, and `628602.468`.
Follow the native placement for Bartz, Lenna, Faris and Krile in both
`sc_e_0143_1` and `sc_e_0143_2`, and the shared placement continuations
through the fourth valid choice and the first controllable tower team.
Describe each visible move when it begins. Then check how the scene
transitions to the first team through `sc_e_0143_6` and `sc_e_0143_7`.
Keep this work after the six-game Storyline audit.

The 29 verified bindings cover the group taking their places, four
character spins, the left or right light for each choice, the next
character stepping forward, and the response when the fourth choice
would leave all four on one side. The placement prefab produces upward
light and stars at the selected entrance. The accepted fourth choice
builds the chosen first party before entering `sc_e_0143_7`. The three
native room IDs bind the first team's arrival to the completion of the
0.35-second fade, before the interpreter exits. The owner callback
retains only the cue and event generation while the native fade waits.
The checks cover the original native return, cancellation and one
announcement when the fade clears.

## Queued December 10 FFV merged-world Catapult upgrade

Begin at the Living Quarters passage contact (map 292, actor 12) and follow
the full native rescue and upgrade sequence through the return of player
control. The owner log reaches the Living Quarters at `630996.218`. Cid's
first dialogue follows at `631005.984`, the work in the hangar is underway
by `631050.125`, and the upgrade is complete by Cid's dialogue at
`631093.468`. The submarine instruction and the farewell follow. The
world map returns aboard the airship at `631154.703`, with the first
logged Pathfinder input at `631157.796`.

Trace `Map_20231_3/sc_e_0146`, `Map_20231_2/sc_e_0146_1`,
`Map_20231_9/sc_e_0146_2`, `Map_20231_7/sc_e_0146_3`, and
`Map_10040/sc_e_0146_4`. Verify the separate character motions, work on
the airship, visible changes to the craft, and departure. Speak each
distinct action at its animation start. Review Cid, Mid, and the party in
the speaker sprite audit. Keep the work after the six-game Storyline audit.

The passage transfers directly into the scene in the next room. The 43
verified bindings follow Cid's spinning, Bartz and Mid's reactions, the
separate images of both engineers moving around the work area, and the
hangar gestures through boarding. The returning world view reveals the
Catapult, then the doors open on their native animation before flight
control resumes. The aircraft's new capability is explained in native
dialogue. Cid, Mid and the party remain in the speaker review.

The 72 bindings use 57 descriptions in all 12 languages. Timing and
visible-renderer replays passed, along with dialogue pagination, boss
visuals, FFVI party arrangement, 278 Fork Tower production route checks,
263 Fork Tower guide cases, and 85 Catapult continuation cases. The build
verified 79 embedded resources, the host resolved all 47 exports, and
Defender found no threats in the 22 exact payload files. The DLL is
unsigned and Defender exclusion verification was unavailable.
Receipts are in `build_check/ffpr-fork-catapult-20261215`.
The guarded installer matched all 22 files and preserved 27 protected
file states. The installed DLL SHA-256 is
`bb58edca2a3118bf921974c5e1da6b41ec39d4270e478cdda26664f962ddb971`.
Gameplay audio confirmation is pending.

## Queued December 11 FFV Rift desert greeting

Replay the first scene in the Interdimensional Rift desert, map 525,
event 10 at `(53,14)`. The native producer is `sc_e_0154`. FFV log
session `76093156`, part 0, enters the scene at `76156.484`. The first
dialogue is logged at `76161.921`, and field control returns at
`76194.281`. The owner reported missing descriptions for the animations.

Review the opening character movement, screen shake and flash before
the first line. Verify both screen effects between dialogue windows,
including when the seven figures become visible and disappear. Follow
the party's final movements and the restoration of the field sprites
after the last line until control returns. Describe each distinct
visible action at its verified animation start. Use the existing Visual
descriptions setting and keep this work after the six-game Storyline audit.

The nine cue bindings follow the camera's outward pan and return, the
initial shake and white flash, both ripples, the seven figures moving
into view from their offscreen placements, and their disappearance.
The party's walking display returns on the final native Show. Camera
cues require the scroll target to move. The disappearance requires
the last staged figure to have been drawn before its zero-duration
Hide changes its display state.

## Queued December 11 FFV Rift Forest tree roots

After the six-game Storyline audit, replay the Tree Roots interaction on
map 543 (`Map_30570`), entity 13 at Ground (52,41). The FFV log locates the
owner immediately south at 79172.718. Start the review at Confirm and
follow `sc_e_0155` through the point when the player regains control.

Inventory what visibly happens to the roots, the passage and the party.
The roots' effect is entity 19. Verify the order of visible changes against
the native sequence, including any changes with no dialogue. Describe each
distinct action at its animation start through the Visual descriptions
setting. The battle contacted by stepping onto entity 21 is a separate
event. Use the pre-scene Tree Roots label without revealing the encounter
name in advance.

The five cue bindings cover the sidestep, both facing changes, the light
and sparks on the roots, and the opening. The facing cues compare the
drawn actor's native direction before and after the exact LookAt call.
The roots use the `ef_ff5_e_081` emitters. The passage follows the
committed frame on region 22. Both native entity-group choices follow
the opening, and contact with the battle remains a separate action.

## Queued December 11 FFV Catastrophe interaction

After the six-game Storyline audit, replay the Catastrophe interaction in
the Rift Dungeon on map 560 (`Map_30591_7`), NPC 40 at Ground (22,7).
The FFV log voices the interaction prompt at 82878.171 and the battle
formation at 82886.734. Start at Confirm and review the field animation in
`sc_e_0157` up to the battle entrance. Check the immediate post-battle
continuation `sc_e_0157_1` through the return of field control.

Inventory Catastrophe's motions, the party's reactions and any visible
changes to the surroundings. Speak each distinct action at its animation
start, including actions without dialogue. Keep the existing Visual
descriptions setting and preserve the game's dialogue and battle callouts.

The eight cue bindings cover Catastrophe approaching and turning, the
first sustained camera shake, the door animation, the rush left that
pushes the party back, and the battle return with Catastrophe gone.
The adjacent start and stop requests at commands 10 and 11 of
`sc_e_0157` cancel before a rendered shake frame. The return cue runs
as the native fade finishes, before the receipt and Exit instructions.

**Combined delivery.** All 22 bindings passed the timing and visible
renderer checks and have 12 locales. The first renderer fixture used a
lowercase atlas label. It now uses the installed atlas convention and
passed the same check, with the first result retained. Dialogue pagination,
boss visuals and FFVI party arrangement passed. The host resolved all
47 exports. Defender found no threats in the 22 exact files. The DLL
is unsigned and Defender exclusion verification was unavailable.
The guarded FFV installer verified all 22 payload files and 27 protected
file states. Installed SHA-256
`af1266dac643f93f45b3220e6824822968e5955178acacce2043ca0bcff71093`.
Receipts are in `build_check/ffpr-rift-opening-20261215`. Gameplay audio
confirmation is pending.

## Queued December 11 FFV Necrophobe encounter

After the six-game Storyline audit, replay Necrophobe from Confirm at
map 568 (`Map_30601_4`), entity 5 at Ground (7,14). Trace the introductory
scene in `sc_e_0352`, the encounter and its `sc_b_0352` battle logic, and the
defeat continuation `sc_e_0352_1` until field control returns. The FFV log
records the first combat formation at 85543.468 and the opening barrier
dialogue beginning at 85641.984.

Review the barriers' appearance and any changes during the fight. Replay
the branch where Gilgamesh arrives and describe his entrance, movements,
and actions throughout the exchange, along with Necrophobe's and the
party's visible reactions and the final effects. Verify the defeat scene
and any changes visible on returning to the field. Bind each cue to its
animation start, including motions between or without dialogue. Honor the
existing Visual descriptions setting and the game's dialogue and battle
callouts. Add attack cues where the action is conveyed only visually.

The 11 field bindings use map 568 and the exact pre- and post-battle
scripts. They follow the green light, flashes, the robed figure's reveal,
the return and tremors, and the blue-white save point. The return fade
clears before the first new flash. The save point is described after
its zero-duration Show commits the visible state.

The 10 battle descriptions cover the drawn four-barrier formation,
individual barrier fades and the exposed boss, Gilgamesh's drawn entrance
and facing change, the recovery light, the last Flare and the explosion,
and both defeat animations. The two encounter branches use formations
502 and 609, then replacements 606 and 610. Both preserve the original
dialogue and callouts. Gilgamesh is the actual native summon in the rescue
branch. The three action descriptions follow the committed effect of the
matched native caster. Owner log
session `76093156`, rotated part 2, confirms the named attacks, dialogue
and the subsequent save-point contact. The offline replay also checks
the branch without Gilgamesh, inactive effects, other casters, duplicate
native clocks and battle exit.

The field and boss-visual checks passed in all 12 locales. The first
battle fixture did not initialize its summon fields independently. It
now supplies those fields and passed the rerun. Dialogue appearance,
pagination and FFVI party arrangement passed. The host verified 47
exports. Defender reported no threats in the 22 exact payload files.
The DLL is unsigned and Defender exclusion verification was unavailable.
The guarded FFV installer matched all 22 files and verified 27 protected
file states. Installed SHA-256
`7e838c20e8bf05dd9cd91ac902fe1132b3202771bc9ef7aa537559566ba929ff`.
Receipts are in `build_check/ffpr-necrophobe-20261215`. Gameplay audio
confirmation is pending.

## Queued December 11 FFV Exdeath finale and ending

The owner confirmed completing FFV and reported missing animation
descriptions from the initial Exdeath event through the battle, ending and
credits. Include the final save in the replay.

After the six-game Storyline audit, replay the complete final Exdeath
sequence. Start at the field approach to event 3 on map 569
(`Map_30601_5`, Ground (30,20)). Follow `sc_e_0161` and its continuations
through the opening confrontation and entry to battle. The owner log
records the pre-battle Exdeath scene beginning by 86268.750.

Review both phases of the fight, the transition in `sc_b_30601`, and
the visible defeat sequence. Continue through every post-battle scene and
the `sc_e_0162` ending branches, including the epilogue, credit visuals,
and the transition into and through the final save confirmation. Check
which ending variants the game selects and describe the visuals of the
actual branch. For the save sequence, verify speech for visible prompts,
choices, and the completion confirmation through the existing menu reader.

Inventory Exdeath's and the party's actions and environmental changes from
the first animation onward. Bind separate cues to their actual animation
starts, including actions between or without dialogue. Keep native dialogue
and battle callouts. Add cues for attacks conveyed only visually and reuse
the [existing Neo Exdeath reveal cue](BOSS_VISUALS_20261112.md#november-23-ffv-neo-exdeath-reveal)
where it covers the same action. Use the existing Visual descriptions setting.

### Exdeath confrontation through battle entry

FFV now describes the complete field confrontation on the way to the
final battle. The 102 new cues and the existing dark-sphere cue cover
the tree's face and the chamber effects, the cutaways to Tycoon,
the Pirates' Hideout and the Catapult, the party's disappearance,
the Dawn Warriors' rescue, and the return to the chamber. They continue
through the spirits' departure, the return of movement control and
Bartz's approach into formation 504.

The bindings use the commands and actor placements of
`sc_e_0161` through `sc_e_0161_9`, then `sc_e_0162`. The field
replay drives the original producers for new motion, camera position,
sprite turns, particle emission, the shaking chamber, and changes
in lighting. It verifies the drake's fade when the actor is still
drawn and native `FieldEntity.FadeStatus.Out` first takes effect.
The same check exposed a second binding for the existing dark sphere.
The final build reuses the existing localized line and verifies one
announcement. A source receipt records the script, actor and locale
check for the 102 additions. All 103 scene bindings replayed with
the expected onsets, one announcement each and 12 supported locales.

The production build and field scene, dialogue appearance, pagination,
boss visual, battle focus and FFVI party arrangement checks passed.
The smoke host resolved 47 exports. Defender reported no threats in
the 22 exact payload files. The DLL is unsigned and Defender exclusion
verification was unavailable. The guarded FFV installation verified
all 22 files and 27 protected states. Installed SHA-256
`b3422ae64c9d05425842e19a268e87a079d690cc6a65f6370c947028302cff03`.
Receipts are in `build_check/ffpr-exdeath-confrontation-20261215`.
Gameplay audio confirmation is pending. The battle transformation and
ending continue in this queue.

### Neo Exdeath's four target regions

The owner reported missing sprite descriptions on **I** during the Neo Exdeath
battle. The FFV log at 86888–86918 records the four target labels Upper right,
Center, Lower left, and Lower right. The Lower right unit carries the visible
composite sprite. The other regions use transparent target records. See the
[Neo Exdeath art notes](BOSS_VISUALS_20261112.md#november-23-ffv-neo-exdeath-reveal).

Give each target a distinct localized **I** description of its region on the
shared sprite. Match the cursor's target to the rendered art and verify all four
responses as focus changes and parts are defeated. Check what the unqualified
Neo Exdeath announcement refers to before assigning any description to it.
Check the setting with Visual descriptions on and off, and keep the manual
descriptions independent of the automatic reveal cue.

The four **I** descriptions are installed in FFV. Formation 608 supplies
native owners 389 for Upper right, 387 for Center, 390 for Lower left and
388 for Lower right. The last owner draws the entire `mn_ff5_158_c00`
composite. The native target cursor still supplies the selected region.
The artwork supplies the upper-right dragon head, the central ribbed face,
the lower-left wing and cluster of faces, and the lower-right figure and
tendrils. The unqualified target record 511 has fully transparent artwork
and no region description. The Visual descriptions setting still
governs **I**. The automatic battle reveal keeps its existing timing.

The native focus and appearance checks passed for all four regions,
transparent and hidden body cases, a defeated region leaving focus, and
the remaining selectable regions. All four descriptions have 12 locales.
The boss visual, field scene, dialogue appearance, scripted save and FFVI
party arrangement checks passed. The current owner FFV log already records
the completed-game prompt at 88477.046, the overwrite choice at 88480.781,
save completion at 88481.593 and the return-to-title prompt at 88482.968.
The scripted save replay covers those normal producers. The ending visuals
and handoff sequence remain under review.

The smoke host resolved all 47 exports. Defender found no threats in the
22 exact files. The DLL is unsigned and Defender exclusion verification was
unavailable. The guarded installer matched all 22 files and 27 protected
file states. Installed FFV SHA-256
`77e09fda376421e656fb6e7184bab7484cbd5177985d2b1e21b7584510fe4195`.
Receipts are in `build_check/ffpr-neo-regions-20261215`. Gameplay audio
confirmation of the new region descriptions is pending.

### Exdeath's transformation and Neo Exdeath's defeat

FFV now describes the transformation's flashes, jolts and distortion,
the fading light behind the new body, and the flash, shaking body and
dissolve at the end of the second fight. The original reveal still
describes the new sprite. The existing battle text announces named
actions, including Delta Attack, Almagest and Vacuum Wave in the owner log.

The first two effects are assets 317 and 318 from `sc_b_30601` at
instructions 35 and 44. The native final-boss disappear path uses
`LAST_BOSS_DOWN_EFFECT_ID` 319. All three pass through `PlayEffect`
and the fixed effect controller after the loader is ready.
The descriptions use the controller's committed active instance and
its own playing render reactions. The dissolve cue waits through the
fully opaque start of the authored fade. The mod releases observation
after the last bound reaction or battle exit. The native renderer and
effect clocks continue to own playback.

The replay verified nine descriptions in all 12 locales, including
the active root, onset, repeat, cancellation, readiness and preference
checks. Battle focus, enemy parts, battle feedback, field timing,
dialogue appearance, scripted saves and FFVI party arrangement passed.
The host resolved 47 exports and Defender reported no threats in 22 exact
payload files. The DLL is unsigned and Defender exclusion verification
was unavailable. The FFV installer verified 22 files and all 27
protected states. Installed SHA-256
`ee35e918d28bb1f9f3b32fdfa05fd3143438480c01bfc9cce82aa08252930cdd`.
Receipts are in `build_check/ffpr-exdeath-final-battle-20261215`.
Gameplay audio confirmation is pending.

### World restoration and the wind drake

FFV now describes the stars after the battle, the companions tumbling
and regrouping in the Void, the returning crystals and lands, and the
spirits' departure. The wind drake's approach and the companions'
reactions follow the actual ending branch. Each branch then describes
the final crystal reforming at the shrine.

The shared scenes use `sc_e_0162_2` through `sc_e_0162_13`. The
native ending dispatcher selects one of 15 routes to the drake, based
on the party's condition at victory. The common route and each native
lettered alternative have their own instruction bindings for the
drake's light, flight and descent. The character cues follow the
different native poses and movements in those paths. The shrine's
particles and white reveal have matching actors and instructions across all
15 copies. The scene reader reuses the actual sprite, particle, camera
and fade observations. The native interpreter continues independently.

The 258 bindings and 100 lines passed the native placement and
12-language audit. The field timing replay verified all 258 bindings,
including covered and undrawn cases, actual motion, unrelated
instructions, and repeat clocks. The native presentation regression
passed. The smoke host resolved all 47 exports. Defender found no
threats in the 22 exact files. The DLL is unsigned and exclusion
verification was unavailable. The FFV installer verified all 22 files
and 27 protected states. Installed SHA-256
`e6d352441426a5ac11d2873b0a6178a49c9fd3d7e7851c757f59acf3f92140a8`.
Receipts are in `build_check/ffpr-exdeath-restoration-20261215`.
Gameplay audio confirmation is pending. The later epilogue, the
scripted report battles and the credits remain in the queue.

### The letter to Cid and Mid and the first visits

The letter starts in the Catapult with Cid at work, Mid running in and
holding up the letter, and Cid joining him. The first visits follow the
drake over Bal and down to the courtyard, the views of Istory and Walse,
the moogles circling and the group reacting, the chancellor and sentries
at Tycoon, Faris's different appearances at Tycoon, and the drake's
interaction with the moogle back at Bal. The 463 bindings cover stages
16–23 of all 15 native ending branches. The 40 lines use all 12 locales.
The variant matching checks the native command and staged model before
sharing a line across equivalent shots.

The complete scene timing check passed, including the movement and tile
observations and the covered and skipped cases. The native presentation
and dialogue pagination regressions passed. The verified FFV installation
uses DLL SHA-256 `3677791603ae8da472d3bd921b19b5fe621ebbda1eb00232f7902202083e69a8`.
The smoke host resolved all 47 exports. Defender reported no threats on
the 22 exact payload files. The files were unsigned and exclusion
verification was unavailable. Installation verified 22 payload files and
27 protected states. Receipts are in `build_check/ffpr-cid-letter-20261215`.
Gameplay confirmation of these descriptions is open.

### Later letter visits and the first flashbacks

The letter continues through Bartz's visit to Lix and his parents' grave,
Lenna's and Faris's alternate scenes at Tycoon, three chocobo chicks hatching,
Boko and Koko at the cave, and the opening views at North Mountain. After Cid
and Mid return to the letter, the first flashbacks describe Exdeath and the
lightning in Ghido's cave, Kelger's clash with Bartz, and the early encounter
with Faris in Tule. The 460 exact timing bindings cover stages 24–31 across
all 15 native ending branches. The 45 authored lines use all 12 locales.

The scene timing replay, native cue and dialogue pagination checks passed.
The smoke host resolved all 47 exports and Defender reported no threats on the
22 exact payload files. The files were unsigned and exclusion verification
was unavailable. The verified FFV installation preserved 27 protected states
and uses DLL SHA-256
`4376dffdaa3007ae074221dd45be564137abec0383dc25f7de0120413c7c91e3`.
Receipts are in `build_check/ffpr-epilogue-memories-20261215`.
Gameplay confirmation is open. The remaining flashbacks, final reunion,
report battles and credits are still in the queue.

### Memories of North Mountain, Tycoon and the Earth Crystal

The next 440 bindings cover 50 localized descriptions. They follow the
poisoned arrow and Lenna's fall at North Mountain, the wind drake and
the climb across the summit, the Tycoon courtyard and throne room,
Syldra swimming away, the gestures and kicks by the shipwreck fire,
the light Krile follows in the woods, and the tremors and lightning
in the Earth Crystal chamber. The last shots return to Cid and Mid
and pan across the restored world. The timing matches each available
shot across all 15 native endings at their actual script offsets.

The scene timing, native cue and dialogue pagination checks passed
after all 12 locales were reviewed. The smoke host resolved all 47
exports and Defender reported no threats on 22 exact payload files.
The files were unsigned and exclusion verification was unavailable.
The FFV installation verified 22 files and 27 protected states.
Its DLL SHA-256 is
`d933ad8856ca16666ab545b8152db25ad6e4e5c7a8810ba95435aec31e0ed3b5`.
Receipts are in `build_check/ffpr-epilogue-recollections-20261215`.
Gameplay audio confirmation is open. The Guardian Tree reunion,
its final flashbacks, the report battles and the credits remain queued.

### Guardian Tree reunion, final memories and credit animations

The reunion adds 285 native bindings for 51 descriptions in all 12
languages. It covers the bouquet at the tree, Galuf's dive in Gohn,
the rescue at the Big Bridge, and the lightning, shattered crystal
and Galuf's last movements inside the Guardian Tree. The all-survivor
ending covers the birds, the light falling into the flowers and
Krile's friends joining her. The 14 other endings use the
corresponding writer, bouquet and flower animations. The common
departure describes the party's gestures, the arrival of the
chocobos and drake, and their departure from the clearing.

Nine more descriptions cover the miniature party, the moving views
of the riders, and the fades into the credits and closing screen.
The existing bird and mount cues on the same maps also pass the
scene replay. The game owns the scene sequence and save menus.
The save replay passed all six menu owners through the scripted
slot, overwrite, result and close paths. The owner log from December
11 separately confirms the visible FFV save prompt, file details,
overwrite choices, completion and return-to-title choices.

The scene timing, native cue, dialogue pagination and save/load
checks passed. The smoke host resolved 47 exports. Defender reported
no threats on the 22 exact payload files. The files were unsigned
and exclusion verification was unavailable. The FFV installation
verified 22 files and preserved 27 protected states. Installed DLL
SHA-256 is
`385d64b0e419f42967d4a69e7d6448b8ccab912c9310829134d9c62f4ca3a23a`.
Receipts are in `build_check/ffpr-epilogue-reunion-20261215`.
Gameplay confirmation of the new descriptions is pending.

### Four scripted battles and results in the ending

The four report battles use formations 434–437 and scripts
`sc_b_0162_0` through `sc_b_0162_3`. The game chooses each fighter's
technique from their current job. The first weapon, casting or skill
pose receives a cue after the native player animator runs and the
fighter is visible. The enemy fade has its own cue at the first partial
tint on the matching drawn enemy. The enlarged solo sprite, star field,
group sprites and glowing closing graphic each have their own cue.
The eight lines cover all 12 FFV languages.

Each results panel reads the displayed name, job, levels, HP, MP, EXP
and ability total after its panels slide in. Hidden or blank fields are
omitted. All results speech comes from the report view's text.

The replay covers all four formations, hidden actors and panels,
unrelated materials, inactive or unrelated graphics, repeated
observations and battle exit. It passed with the field animation,
native cue, dialogue pagination and scripted save replays. The
existing visual-description setting controls the animation cues.

The smoke host resolved all 47 exports. Defender reported no threats
on 22 exact payload files. The payload was unsigned and exclusion
verification was unavailable. The verified FFV installation preserved
27 protected states. Installed DLL SHA-256 is
`75ca473fd398aa30e997518ecf828a451c4bb33f8dab1ee2c7c3e1e6297dd207`.
Receipts are in `build_check/ffpr-ending-reports-20261215`. Gameplay
confirmation of the new descriptions and report speech is open.

## December 4 FFV fleet post-battle animations

Queued after the six-game Storyline audit. The owner reported missing
descriptions in the field scenes after the interactable battles on Xezat’s
Fleet, especially the fighting between other characters. This also
extends the earlier report of missing cues during the fleet attack.

The December 4 FFV gameplay log, session `98474187`, records three
Gobbledygook battles that return to Above Deck (map 347). Their
post-battle field events run at 98531.062–98531.812, 99489.500–99490.234,
and 99537.062–99553.843. The third is followed later by the separate
Gilgamesh scene at 99600.328. The log locates the scenes. Identifying the
actors and exact visual actions requires the native continuations and the
visible sprites.

Replay each encounter return and inventory the actions in order, including
individual attacks, movements, and reactions by the other people and
monsters on deck. Give each distinct visible action its own concise cue
at the verified animation start, including actions during stretches with
no dialogue. Check the onset order for both short returns and the longer
third sequence. Preserve the native dialogue and cover all twelve
languages when the descriptions are implemented.

### Gilgamesh summons Enkidu

The owner also reported the missing animation description during the
boss fight aboard the fleet. In log session `98474187`, part 1, earlier
battle actions announce only Gilgamesh’s name at 99862.609, 99864.312,
and 99865.031. Gilgamesh’s dialogue follows at 99865.656 and Enkidu
speaks at 99869.000. The archived `sc_ai_325_Gilgamesh` sequence assigns
the summon to ability 902, which adds Enkidu (enemy 326). The log
identifies the sequence. Verify which action starts each visible movement
against battle presentation before attaching the cues.

Give Gilgamesh’s visible summoning action its own description at onset.
Describe Enkidu’s visible entrance separately if it starts as a distinct
action. Check the native battle text and dialogue first. Cover the verified
gesture, motion, or effect when its presentation is visual only. This
battle cue stays in the held scene-description queue.

The owner’s December 4 screenshot confirms Gilgamesh’s fleet battle
sprite, `mn_ff5_139_c00`, to the right of the green, winged Enkidu. The
pose has a curved blue-white blade and a smaller pale, axe-like blade
exposed behind his shoulders. At 99965.328 the installed reader uses
the matching sprite description, including the polearm slung across
his back and both visible blades.

### Enkidu’s Web

The sticky-web line comes from the game's FFV system message
`MSG_SYSTEM_067`. Part 1 of log session `98474187` records the Web
action at 100106.718, the native line at 100108.546, and Galuf's Slow
application at 100110.562. Keep the existing native message and status
speech. The owner reserves new battle descriptions for actions conveyed
only visually, so Web is outside the held animation-description scope.

### After Gilgamesh’s defeat

The fleet’s victory scene uses `Map_30320/sc_e_0110_1` on map 347.
The December 4 log, session `98474187` part 1, ends the fight at
100457.750, enters the field scene at 100458.000 and reads Galuf’s line
about his hands at 100474.406. The original message key is
`E0110_01_347_a_04`. The scene’s positions, poses and dialogue put
Galuf hanging from the ship’s edge by the time he says it.

Review Gilgamesh’s visible actions from the return to the deck. Give
his lunge toward Galuf, spin, and fall into the water their own cues
at their respective starts. His field actor is 34, with the lunge at
120–122, turn at 133, and fall and disappearance at 140–141. Check the
opening pose after the fade in for any earlier movement.

Give Galuf catching the edge its own cue. The initial grip is in the
puppet track at 116–117, before Galuf’s hands line at 18. The later
grip animation at 161–163 follows that block of dialogue. Narrate Xezat
rushing over, then the drake’s approach and Galuf’s rescue at 171–199.
Review the rest of the deck scene through the return of player control
for remaining visible actions. Verify the drawn poses and attach each
cue to the action’s start.

### Barrier Tower tunnel opening

The owner reported the missing demolition narration on the Sea Floor.
The December 4 log, session `98474187` part 2, records Xezat's warning
at 101479.265, the two scripted map changes at 101483.578 and
101489.187, and Xezat calling the party through at 101492.093.
The Sea Floor conversation is contact 10 on map 353.

The initial scene `Map_30331_1/sc_e_0112` moves the party back after
message `E0112_00_353_a_01`. Xezat moves and takes the raised-hand
pose at 48–50. The cut to map 354 runs `Map_30331_2/sc_e_0112_1`.
The blast begins with a shake at 6, starts the effect tracks at 7, and
flashes twice at 9–10. The scene returns to the Sea Floor in
`sc_e_0112_2`, where Xezat calls the party onward and moves into
the passage before the scene gives back control.

Queue individual onset cues for the party backing away, Xezat’s
detonation action, the blast, and the opened passage and movement
into it. Verify the rendered effects and the tunnel's opened appearance
at the return from the cutaway. Keep the cues aligned with the scene
across the two scripted transfers. This is held with the other scene
descriptions until the Storyline audit is complete.

### Barrier Tower antenna scenes

The owner reported missing descriptions during the activation and
destruction of the antenna. Use the roof scene
`Map_30370/sc_e_0115` on map 367, the linked cutaways, the guardian
encounter and the return and escape scenes as the replay boundary.
In the December 4 log (session `105797515`, part 10), the roof radio
exchange starts at 117016.640 and the instruction to destroy the antenna
is at 117031.281. The script alternates the roof and the machinery cutaway.
Review the individual visible effects and character actions in
`sc_e_0115_1` through the concluding continuation. The early particle
and color changes occur before the battle. The post-battle shake and
flash sequence starts in `sc_e_0115_3`, with further onsets during the
intercut escape. Give each distinct action its own onset cue.

The supplied screenshot is page `E0115_00_367_a_04`, command 15
in `sc_e_0115_2`, logged at 117061.843 before the encounter. The
native page has an empty speaker field and no nameplate. The shot
shows the party and the antenna in a dark blue haze. No separate
speaker sprite is visible. Treat this as an unnamed voice when
reviewing the page and preserve the reveal timing. Review the
surrounding visual action under the scene description, without
binding the dialogue to one of the party sprites.

After Atomos, the narration pass runs all the way to the first playable
moment at Barrier Tower Sea Floor. The owner's log records Atomos's defeat
at 117912.562, roof dialogue at 117939.421, and the live sea-floor roster at
118175.781 on map 353. Follow `sc_e_0115_3` through `sc_e_0115_11` in script
order. Review the antenna destruction, each machinery cutaway, the wind
drake's arrival, the party's escape, Xezat's final cutaway, the flight and
the landing and staging around Galuf. Verify every visual onset against
its own script command and art. The narration must cover the silent parts
between lines, including the final staging before movement returns.
Keep the subsequent Galuf interaction (`sc_e_0115_12`) and triggered
submarine sequence (`sc_e_0116` through `sc_e_0116_3`) in the same review
queue through their separate return of control aboard the submarine.

### Fleet and Barrier Tower coverage

The fleet and tunnel-opening pass adds 51 bindings for 49 descriptions.
The attack on map 347 follows the monsters landing, the soldier being
driven back, and Xezat's movements and exchanges with the attackers.
The three Gobbledygook return scripts `sc_e_0109_2`, `_4` and `_6`
remove their own defeated actor and then fade back to the deck. The
separate first encounter return `sc_e_0489_1` shows Xezat's chase, spin,
magic, the next monster and Xezat knocked back before the camera returns
to Galuf. The Gilgamesh victory covers his lunge, spin and fall, Galuf's
grip, Xezat's movement and the drake's rescue and departure.

Battle 469 uses ability 902 and native function group 486 for Enkidu's
arrival. Its battle-effect asset is zero. That function creates Enkidu,
commits his standing animation and waits for his presentation. It has
no additional caster effect. The cue follows the drawn Enkidu in his
exact live slot. The native dialogue and Web feedback keep their
existing producers.

The Sea Floor scene describes the retreat from the wall, Xezat's raised
hand, the blasts and the revealed passage. The first replay exposed a
wall cue that required a synchronous tile change. It now allows a
bounded read of the tile's first visible frame. The opening is then
described from the return to the Sea Floor.

The next 65 bindings follow the antenna's activation, Atomos's defeat,
the rooftop and power room cutaways, Xezat's final scene, the wind
drake escape and the view of the tower outside. They continue through
Galuf's landing and the later interaction, the submarine interior, the
shot of Galuf in the cabin and player control underwater. Field
descriptions use all 12 locales. Each exact animation, motion, tint,
tile or fade comes from its own native command. The power room's large
final effect has 194 emitters in the asset. Its flash follows the
verified native start and authored timing, keeping the existing
particle observation bound. The asset and command inventory is local
under `../tools/ff6-camp-descriptions-20261215`.

The build passed all 116 field bindings, the Enkidu held-slot and drawn
entrance replay, the native cue, dialogue pagination and save checks.
The isolated smoke host verified all 47 exports. Defender reported no
threats on 22 exact payload files. The files were unsigned and exclusion
verification was unavailable. The verified FFV installation preserved
27 protected states. Installed DLL SHA-256 is
`9e11191c93ef6595c1fd9dfe8db185677f7ceac46a0eb7e7449b245d2b9e06b0`.
Receipts are under `build_check/ffpr-fleet-and-tower-20261215`.
Gameplay confirmation is pending.

## December 2 FFV warp and Galuf’s flight

The native warp chain `sc_e_0084_1` through `sc_e_0084_4` begins
in the rocky grass clearing, follows the brightness and the party’s
disappearance through the warp, and continues through the aerial view
and the landing on the island. Bartz and Lenna’s last movement before
message `E0084_00_310_a_11` owns the cue immediately before Bartz speaks.
The rendered clearing and island backgrounds supplied the terrain details.

The lensed scene on map 583 shows a floating circular image and the
captives before Exdeath’s threat. `sc_e_0372_3` displays the circle at
command 46 and flashes the placed Exdeath actor at 75. The wind drake
release on map 320 uses `sc_e_0372_6` for takeoff, Galuf’s jump, and
Krile’s wave. The world-map shot in `sc_e_0372_7` and the closer
flight in `sc_e_0372_8` have their own cues.

The main-core reveal cue follows the native FFV FadeIn command. It waits
for the overlay to clear while the matching field event remains active.
Actor cues continue to require a drawn sprite or live particle evidence.
This delivery also corrects the native FFV ColorFade attachment used
by the earlier Ronka chamber cues.

On the bridge, the visible foreground soldier in the supplied image is
actor 58. The exact native page `E0372_05_320_a_03` binds it to the red
armor appearance `mo_ff5_n101_c01` for the existing I command.
Other dialogue and hidden actors leave that binding inactive.

Gilgamesh’s first battle sprite `mn_ff5_139_c00` shows a long polearm
slung across his back. Its curved blue-white blade rises above his
shoulder and its shaft extends past his hip. A smaller pale blade with
an axe-like hook rises next to it. The localized appearance now names
those visible shapes in place of the old generic weapon wording.

### Big Bridge and Gloceana

After Krile’s warning, `sc_e_0089` starts Galuf’s run at command
58. The World 2 continuation displays the actual barrier emitter,
and the return to the bridge uses the red and white flashes and
Galuf’s displaced pose. A later shot shows Krile on the empty bridge.
The transfer to map 588 shows two white flashes followed by all four
characters tumbling into a grassy hollow beside a rocky ledge. Faris’s
drawn landing pose at command 112 precedes her first page.

The December 2 follow-up passed the focused Storyline, browse,
autowalk, scene timing, and dialogue appearance checks. The FFV catalog
contains all 604 expected appearance keys in all 12 languages. The final
DLL, SHA-256 `3a89bb54d47bb91cbf219143f508fab72878b6171397667fdf8579e7bfd592cb`,
was installed and hash-verified in all six Steam games. The smoke host
verified all 47 exports and Defender reported zero detection events across
the 22 exact payload files. The installer verified 138 protected file states.
Local evidence is in `build_check/ffpr-vehicle-warp-bridge-20261202/`.
The mod was verified offline and at installation. Live cue timing and
automatic handoffs still await gameplay confirmation.

## December 2 FFV Regole inn

The optional Regole stay starts on inn map 146. `sc_e_0090` reveals
all four in bed at FadeIn 11, then Galuf raises his arms and slips out.
The question mark over Bartz is the existing actor 10 at command 198.
The continuation on map 141 reveals the blue night tint. Bartz looks
around outside the inn before his question. Afterward, he searches
farther into town, gets an exclamation mark at actor 103’s command
119, and heads west. In the tavern on map 144, Galuf looks down and
laughs at command 89 before his first line about the brew. The cues
use the native reveal, drawn art and pose checks in all 12 languages.

## December 2 FFV Moogle Village

The owner's log identifies two separate animations on village map 136. The
first uses `sc_e_0094` when the party steps onto event 11. The first
description follows actor 33's actual retreat at command 51. A separate cue
follows the main-core shake at command 14 as the last moogle panics. The
recognition scene `sc_e_0095` uses the rescued moogle's surprise movement at
command 38, actor 65's exclamation effect at command 58, and Bartz's movement
out of the group at command 98. All precede Lenna's first recognition page.
The cues use the existing bounded renderer and command checks.

After the rescued moogle takes the party into house map 139, the owner's
route log shows a target on the village at (-2, 9), the moogle's staged
off-map position. The `Meet Krile in the Moogle Village` objective now uses
the step triggers outside the house until `sc_e_0095_2` moves the moogle
through the door and sets ScenarioFlag2 slot 36. The first leg from the
logged house arrival uses its south exit. Once the moogle appears, the
objective uses its authored doorway location and the existing live NPC
position when observed. The house conversation and treasure are optional.

The command audit and scene timing, storyline and dialogue appearance checks
passed. The route replay covers the logged one-step south exit, its outdoor
approach, and the later interaction stance. All five cues are available in
all 12 languages. The 47-export smoke check and exact 22-file Defender scan
passed. FFV was installed and hash-verified as
`ae91a1fa633a558de96277decd5568e0910efec4f6ce629668dd81ee7577f9ed`.
The installer verified all 138 protected file states and the other five games.
Evidence is in `build_check/ff5-moogle-village-20261202/`. Gameplay confirmation
remains pending.

## December 3 Wind drake, Ghido’s Island and the Surgate guards

The feeding and island scenes use native animation, movement, flash and
reveal starts. The terrace descriptions cover the drake’s refusal and
recovery, Lenna’s fall and recovery, Krile’s remedy and departure. The
island sequence follows the tremors, the party running back, the island
sinking, the cut to Exdeath and the wind drake surfacing with the party.
These cues can speak without a dialogue page. Asset identities and the
actual first visible pose qualify sprite cues. The blue flash uses the
original FFV overlay command and a ready, unoccluded event.

I uses Krile’s placed actor for her nine lines in the feeding scene. The
Surgate entrance and hall use the guards’ actual actor identities and the
red armor sprite. The spoken description uses the artwork visible in the
current scene. The opening challenge can come from either of two guards
with the same outfit.

## December 2 Krile’s wind drake and Castle Bal departure

The flight sequence starts at the visible moogle at the tree-house door. It
describes the party stepping outside, the moogle finding Krile, the guard and
drake on the terrace, the moogle formations, the two views of the flight,
the landing and reunion, the return to Castle Bal, and the throne-room arrival.
Each action uses the exact native script and command. Two page-timed cues
cover the bouncing moogle in flight and Krile turning toward Galuf. The exact
scripted pages and visible actor art also connect the reported red-armored
soldier and moogles to the I command.

The owner’s next log at 856087–856142 identifies the Castle Bal gate departure.
The seven departure cues cover the formation inside the gate, the soldiers'
movement, the gate opening, Galuf crossing, the gate closing, monsters
approaching, and the scene resuming on the bridge after the encounter. Refusing
the gate prompt does not enter those opening and closing command locations.
The departure's generic soldier pages use the same visible uniform art as the
center guard. All 30 new visual cues have wording in the 12 supported languages.

With Storyline spoilers off, the Interact prompt uses a reviewed physical
subject when available or says Scene trigger. The proven village contact says
Moogle by the tree-house door when the moogle's actual sprite is visible.
Story outcome labels require Storyline spoilers to stay enabled through speech
delivery. The native indicator still owns the interaction's range and visibility.

### Quelb’s werewolf ambush

The owner's log places the unnamed warning at 856304.953 in Kelger's house,
before Bartz replies at 856316.343. In map 165, the two early werewolves' tracks
converge on the party, then the third runs in to cut off the doorway as Bartz
recoils. The two descriptions use the visible werewolf model and those
separate native motion commands. Both have wording in all 12 languages.

The focused interaction, dialogue, scene timing and Bestiary checks passed.
Native asset inspection verified 30 action commands and the two additional
page-timed cues. The 47-export smoke test and exact 22-file Defender scan
passed. Evidence is in `build_check/ff5-bal-visuals-20261202/`.

### Quelb duel and the Dawn Warriors flashback

The confrontation uses the same native scene's door, motion, question
bubble, attack effect and shake commands to follow Kelger through the
duel. In his bedroom, Dorgann’s name makes Kelger and Galuf start. The
flashback then follows the four warriors gathering around Exdeath,
Dorgann hesitating and joining the seal, the flashes and flyover,
Exdeath disappearing, Dorgann’s farewell, and the return to the bedside.

At map 582 the native actor label uses a different Japanese spelling
from the speaker tag. Its placed asset and puppet track independently
identify Kelger as entity 2. All four of his map 582 pages now use
that exact binding, including “Look sharp, lads, he’s recovering!”
A production reader replay exercises the reported page and rejects a
different actor or an undrawn sprite. The focused checks, 47-export smoke
test and exact 22-file scan passed. The local report is
`build_check/ff5-quelb-flashback-20261202/`.

## December 3 Quelb inn meal

The meal event on map 164 uses four native pages under `sc_e_0236`. The
serving cue follows the werewolf cook's departure and return. The recovery
notice follows the player's eating poses and two blue flashes. The dessert
and reward pages follow the player's hop away from the table and step back
toward it. The descriptions are queued with those pages in all 12 languages.
They use the active script and exact message identity. The first also
requires the visible cook's costume. The native rest and shop actions share
the room but have their own scripts and receive no meal cues. The same
visual descriptions setting and native dialogue guards apply.

## December 3 Castle Bal moat passage

Confirm at the north end of Bal's outer moat starts `sc_e_0515`. This
passage plays without a dialogue box. The camera shake speaks at native
instruction 2. The visible player spins before disappearing at instruction
26, then spins into view on the inner bank at instruction 44. Each cue
submits independently on its own animation. The two spin cues check the
visible player sprite, including alternate leader and job atlases. The
return scene at the main gate uses a different script.

The installed scene script and focused detour check verified the three
separate cue starts and the absence of dialogue. The cues are available
in all twelve languages. [Local installation](../SECURITY_AND_DISTRIBUTION.md#december-3-ffv-castle-bal-moat-narration)

## December 3 FFV Dragon Grass

The owner's log covers the summit approach, the Dragon Pod battle, and the
field continuation through the Dragon Grass pickup. The first field script
describes the party gathering, Lenna and Faris rushing in, the ground shaking,
the plant appearing, the pair falling, and Bartz and Galuf intervening.
After the battle, the continuation describes the party around the plant,
the monster's disappearance, Lenna gathering the grass, and the reunion.

The cues use the exact field script, actor and instruction in the installed
FFV map bundle. Body and grass use their separate atlases. Lenna's fall and
pickup use the visible poses resolved from the installed animation data.
The post-battle cue waits for the field fade. The existing speaker pages,
battle observer and item announcement retain their own native producers.
The replay covers all ten cues at three modeled frame rates and checks
all 12 languages. Gameplay confirmation of the narration is pending.

## December 3 Drakenvale switch

The FFV switch scene moves from the cave to the mountain path and back.
The owner's gameplay log shows the switch prompt and the two scene
transitions. The first cave script starts the camera shake at instruction 4.
The exterior script positions the camera at the cliff before its fade at
instruction 3. Its tile-region actor 13 applies the open passage at
instruction 23. The final cave script places the camera back inside
before the fade at instruction 2.

The four cues use the existing scene narration hooks. The cliff and cave
reveals speak after their fades. The passage cue follows the tile region's
applied frame change. The cues require the exact map, script, instruction
and actor. Visual Descriptions controls all four. The offline replay checks
all 12 languages and all three native scripts. The actual detour fixture
checks covered shots, unchanged tile frames and repeated instructions.
Gameplay confirmation of the new narration is pending.

## Six-game NPC dialogue appearance audit

The audit compared the 12,436 extracted scripted field pages and 2,471
indexed direct-talk placements against the native speaker labels, exact
script tracks and localized appearance catalogs. All indexed direct
placement art has descriptions in every supported language. The pass
added the following dialogue links.

| Game | New page links | Same-uniform cast links |
| --- | ---: | ---: |
| I | 41 | 5 |
| II | 89 | 14 |
| III | 78 | 0 |
| IV | 45 | 3 |
| V | 61 | 14 |
| VI | 85 | 8 |

The added pages include the FFII Fynn and Imperial soldiers, the red-armored
airship crew in FFIV's opening, the guards at Walse and in Castle Bal, and
Narshe's guards in FFVI. The exact-name pass recognizes local placement
labels with an ordinal, color or position. Exact reusable native message
keys and the staged actor remain stronger evidence than these names. The
map and active script distinguish identical text reused by another scene.

For a generic line with more than one verified possible actor, a shared link
requires two to four candidates in the same atlas. On I, the reader checks
each candidate's live identity, visibility and texture. If any candidate
is absent, hidden or has a different costume, the link is silent.
The check runs on request and retains the existing 64-actor list bound.
No new per-frame observation is involved.

The external per-game audit results under
`../tools/vehicle_handoff_20261202` record the original evidence for every
link and the separate dispositions for ported and unlinked pages.
The pass leaves 51 ambiguous and 1,010 named pages without a proven placed
actor. Those counts include scenes with offscreen speakers, pages owned by
other native producers and unresolved visual attribution. This checkpoint
adds bindings for every supported source match made by the pass. The remaining
pages need stronger visual attribution before a safe link can be added.

All six catalog and locale checks, the focused speaker, interaction, scene and
Bestiary replays, smoke and Defender passed. The 22-file payload was installed
and hash-verified for FFI–FFIV and FFVI. FFV was open during that installation.
The installer preserved all 138 protected file states. Verification is under
`build_check/ffpr-npc-dialogue-20261202/`.

### Queued speaker sprite coverage

After the six-game Storyline audit, continue the sprite description
audit across all six games. The owner reported missing speaker sprite
descriptions in the Guardian Tree sequence and had checked dialogue
sporadically, so the extent of missing coverage is unknown. Include
Exdeath's unsealing, the scenes around both fights, and the separate
scene triggered by speaking to Krile.

Exercise I on direct NPC conversations and scripted dialogue pages.
Check which speaker is visibly present on each page, which sprite or
costume is displayed, and whether I reads the matching description.
Check speaker changes within the same conversation. Cover visually
identifiable unnamed speakers without revealing their identities
early. Record offscreen voices separately from pages with a visible
sprite that needs a description or a corrected binding.
Include Sabin's and Cyan's reported missing pages throughout the camp
and Phantom Train. Follow the same actors into later scenes where the
scripted sprite still lacks a binding.

### December 15 costume-qualified speaker pass

The refreshed census covered 12,436 scripted field pages and 2,471 direct
conversation placements across the six games. The direct-conversation
art has descriptions in all 12 languages. This pass added 246 exact page
bindings with existing descriptions in all 12 languages.

| Game | Added page bindings |
| --- | ---: |
| I | 0 |
| II | 54 |
| III | 14 |
| IV | 9 |
| V | 11 |
| VI | 158 |

The new FFVI pages include Doma's sentries, the retreating Imperial
troop, Narshe guards, Gau's father and opera dialogue. Each binding uses
the current field script, map, page, placed actor and drawn costume. The
eleven Imperials share one line and costume, so the reader requires the
complete visible troop for that binding. On I, the FFVI reader uses the
existing 512-entry bound. Only matching actor IDs reach the costume check.
Other games retain their 64-entry bound. The dialogue reader adds no
observation between requests for a description.

The external census and reviewed bindings are under
`../tools/dialogue_sprite_audit_20261215/`. They retain the exact page and
actor evidence. The speaker replay passed the single-costume and shared
cast cases, including hidden actors, a different costume, an incomplete
troop and an oversized list. Dialogue pagination, native cues and field
scene timing passed on the same candidate. The old combined appearance
fixture now uses drawable actors for Hide cues. The dedicated scene timing
replay covers the native overworld flight controller.

The FFVI candidate is installed and hash-verified. Startup smoke resolved
all 47 exports. Defender passed all 22 exact payload files and the installer
verified 27 protected file states. Gameplay confirmation is pending.
See `build_check/ffpr-speaker-bindings-20261215/`. FFII–FFV are included
in the offline checks and await the consolidated speaker delivery.

This checkpoint left 708 named placements across all six games. The
later passes reviewed those and the untagged pages against native
producer and visibility evidence.

### December 15 story variants and temporary speakers

The next speaker pass added 41 FFI pages and resolved all 49 named pages
in the refreshed FFI list, including eight older exact bindings already
in the reader. In FFVI it added 154 placed speaker pages and 29 temporary
party speaker pages. The temporary pages include Terra before the naming
screen and Maduin during the Esper flashback. They use the verified native
character slots and actual rendered costumes. The talking chest uses its
two-frame sprite atlas and has wording in all 12 languages.

The FFI king and elf prince, several FFVI residents and the Figaro
shopkeepers can use the same pages in different story states. The reader
checks the drawn interaction target first, or a unique visible placement
from the confirmed set. The two Figaro shop placements and their later
copies use an exact native Talk script ID when their entity ID is zero.
When neither proof is present, the page has no sprite description.
The on-demand replay passed both Cornelia placements, the Figaro Talk
script, Maduin's temporary party sprite and the corresponding hidden and
ambiguous cases. Pagination, native cues and scene timing passed.

The FFVI update is installed. Startup smoke passed, Defender scanned all
22 exact payload files, and the installation verified those files and 28
protected states. FFI and the other first four games are absent from the
registered Steam library, so local delivery for those titles is pending
an installed target. Verification is in
`build_check/ffpr-speaker-stages-20261215/`. Gameplay confirmation is open.

This checkpoint left seventeen named FFVI pages for the closing pass,
along with the remaining pages in FFII–FFV. The external audit records
offscreen voices, including the guards outside Arvis's room and Cid's
remembered voice at the cliff.

### December 17 Zozo rooftop and descent

Map 395's `sc_e_0302` uses a placed Terra with art `mo_ff6_p015`; the
generic party-speaker entry for her opening page had the wrong owner. The
exact page now uses placed actor 1 and checks the current renderer. Ramuh's
initial conversation pages already point to actor 2 and his robed sprite.
The owner's log confirmed a later Ramuh page. A hidden renderer cannot
describe either sprite.

The native speaker table leaves two verified leader pages blank. Their
script branches and the leader's staged action identify the speaker. On
those pages only, the reader looks up the active corps index using the same
native save and member source as FFVI `BranchByLeader`. It speaks the owned
character's current name and uses it in repeat speech. Native printed names
take priority and other blank captions retain their native presentation.

The scene cue registry covers Terra flickering, the camera turning toward
Ramuh, his staff movements, screen flashes, the descending magicite, the
transformation and pickup, and the crew's reactions. The tower descent has
two stage tracks depending on Gau's presence. Both descend on map 383
through `sc_e_0307_1`, and the shared lower landing includes Locke's gesture
and Shadow's optional departure. The exact animation, actor motion, camera
or flash proof uses the existing `scene_effect_cues.cpp` readiness checks.

### December 15 six-game speaker review results

The audit covers 12,436 extracted scripted field page placements and
2,471 direct conversations. The 954 outstanding named placements have
882 new sprite bindings, ten existing exact bindings, and 62 documented
scenery voices, offscreen voices or unused placements. Another 925
unlabelled pages now have an independently verified sprite owner. The
remaining unlabelled inventory includes system text, narration, scenery
and captions with no proven visible speaker in the available data. Its
per-game page records and reasons are retained outside Git under
`../tools/dialogue_sprite_audit_20261215/`.

| Game | New named pages | New unlabelled pages |
| --- | ---: | ---: |
| I | 41 | 119 |
| II | 109 | 18 |
| III | 131 | 100 |
| IV | 166 | 179 |
| V | 86 | 219 |
| VI | 349 | 290 |

The local catalogue comparison verified all 1,807 new bindings against
native pages and descriptions in all 12 languages. It also verified
every original placed and party speaker binding. Script-owned context
distinguishes reused text by the NPC's placed identity, costume and
active native script. The Final Fantasy IV twins, Doga and Unei, and the
FFVI Espers can share a caption across independently drawn sprites. On I,
the reader validates their whole cast in one bounded pass through the
current map's actor list and reads their descriptions in sequence.

The focused replay covers individual, alternate, unnamed and shared
speakers, including incorrect costumes and hidden actors. The replay
also exercises transition gates and ordinary pagination. See
`../tools/dialogue_sprite_audit_20261215/verify_speaker_delta.py` for the
complete catalogue comparison, the recorded scope and native evidence.

The final shared build is installed and hash-verified in FFV and FFVI.
Startup smoke resolved 47 exports, Defender passed the 22-file payload,
and both installs preserved 28 protected file states each. The first four
games are absent from the registered Steam library and were verified
offline. The build, scan and installation receipts are in
`build_check/ffpr-speaker-audit-20261215/`. Gameplay confirmation is open.

## December 2 FFV Underground Waterway rescue

The owner's FFV log shows Tyrannosaur defeated, the native exchange between
Lenna and the moogle, and the return to map 325. The eight scene cues use
the post-battle `sc_e_0093_1` actions for the moogle's retreat, Lenna's
steps and gesture, the moogle approaching, and its departure. On world
map 12, `sc_e_0093_2` shows it looking around and setting off along the
winding route past the sand toward the forest. The fade into `sc_e_0093_3`
describes the four characters back at the rescue spot after the moogle leaves.
The cues use existing main-thread sprite and fade checks and all 12 languages.

At 848230.468 in the owner's rotated log, Storyline routed from forest map
324 toward scene 43 in the waterway via the ordinary west exit. The pit
was one step east, as the route to a waterway chest confirmed. Once the
forest scene sets receipt 90, the corresponding Storyline objective now
targets either of the two native pit cells on map 324 until the player
enters the waterway. The pit's script `sc_e_0487` takes the player to map
325. Inside the waterway, the discovery and boss triggers retain their
native objectives. The focused route fixture uses the logged forest position.

The dialogue appearance, scene timing, Storyline and Bestiary checks passed.
The build verified 79 resources, the smoke host resolved all 47 exports,
and Defender recorded zero detections for the 22 exact payload files.
The update was installed and hash-verified in FFV as
`249125c3c77c28600ffc2e9622a81a87034aadc3fc81f08f2e033c5519f9ecd7`.
It also carries the Regole, first Moogle Forest and Bestiary updates into FFV.
The installer verified 138 protected file states and the other five games.
Delivery evidence is in `build_check/ff5-moogle-rescue-20261202/`. Gameplay
confirmation remains pending.

## December 2 FFV first Moogle Forest encounter

The owner’s FFV log records the Moogle interaction followed by the
first “Kupo!” and the party’s discussion. On map 324, `sc_e_0091`
starts actor 3’s startled hops at command 37, then opens the pit
animation (actor 7) and shakes the screen at command 4. The moogle
bounces and disappears into the opening. Galuf’s movement at 107
anchors the description of the party gathering at the edge.

The shared replay verifies each of the nine Regole and Moogle Forest
cues at its exact command. The checked payload embeds all 79 resources
and includes the nine lines in all 12 languages. The dialogue appearance
and isolated startup checks passed. Defender reported no detections on
the 22 exact payload files. The candidate and check receipts are under
`build_check/ff5-regole-moogle-20261202/`.

## Ctrl+M map descriptions

Ctrl+M reads an on-demand description of the full current map in FF1–FFVI.
It speaks a concise overview of the layout, terrain or architecture,
and major landmarks across the map. Give broad spatial relationships where
they help the player form a mental picture. Moving to another part of the
same map should still return the full overview. This applies to overworlds,
towns, interiors and individual floors as well as fields and dungeons.
Shift+M remains the map exit filter. The ready field context owns Ctrl+M.

Wendy Quest's visually authored overviews are the reference for style and
level of detail. Its Russetwood and Chillcrest entries explain the overall
setting, then locate distinctive buildings, terrain and connecting features.
Use FFPR's full current map as the scope even where Wendy Quest uses a
regional overworld read. Author the FFPR descriptions against the installed
map art and cover visually distinct map states where they affect major
landmarks. Check coverage against a fixed all-six playable-map inventory and
provide the same locale coverage as the existing visual descriptions.

### December 1 inventory and delivery checkpoint

The six installed map masters contain 2,483 map records. Movement
availability differs across the titles and does not determine whether a map
is playable. Reconcile the master identities with the installed package and
tile art, then account explicitly for scene-only records and distinct
versions. The evidence stays in the sibling `tools/map_descriptions_20261201`
directory outside Git. Installed atlas UVs start at the bottom. The first
render pass used top-origin atlas rows and was rejected after comparison
against Cornelia. The corrected pass renders recognizable whole layouts.

The corrected census has 2,429 rendered master records and 2,195 distinct
title-local layout fingerprints. Sixteen more records rendered after resolving
the installed atlas from the tile image filename. The sunken Tower of Walse
requires recording the water masks separately from the stone geometry. Its
third floor has a duplicate tileset start and one unmapped ground tile. The
two atlas candidates and both native geometry layers were compared. One
candidate paints the working blue-gray walls and platforms, while the other
is blank for the ordinary structural IDs. The draft describes the visible
large-scale arrangement. The single exceptional tile still needs disposition.
The native parser builds tile groups without filtering the editor's
per-layer visibility byte. Rendering all hidden layers recovered the FFV
Pyramid basement. The other transparent records still have no painted
tile groups. The candidate Walse floor and the recovered basement
complete the geometry witnesses for the two playable FFV exceptions.

The catalog ledger accounts for all 2,483 master IDs and requires descriptions
for 2,380. It records 52 missing-art or scripted stages, 49 world backdrop
records with no walking or save availability and no native door or player
transfer entries, and the two collisionless FFI bridge and airship scene
stages. Rendered identities without a verified exclusion stay in scope.
The local `unpainted-map-scope.txt` and `hidden-art/` reports preserve the
package, actor and native transfer evidence. The checker matched each
record in the ledger against the installed census and refused to produce
catalogs from incomplete drafts.

FFVI also uses 195 large canvases that can contain unrelated rooms. The
local `resolve_map_art.py` evidence tool isolates painted regions intersecting
the native room's collision footprint. It supplied 169 candidate room images.
The native MapRange review then identified 362 corrected views using the
game's signed coordinate conversion and actual room boundaries. Of 143
existing drafts with a changed crop, 37 visibly changed after removing blank
margins. The review corrected room-specific claims in the Returners'
Hideout, Mobliz, Kohlingen, the Opera House, the Blackjack, and other areas.
Use the bounded views when an installed range exists. The local
`native-ranges/ff6/` and `remaining-art/ff6-bounded/` folders retain those
witnesses, and `ff6-range-review-job.json` records the resource-bounded run.

English drafts cover all 120 FFI, 338 FFII, 346 FFIII, 340 FFIV and 605 FFV maps.
Shared paragraphs were checked against painted art and layout, with matching
area and title where the paragraphs depend on them. The exact matches include
FFIII's crystal chamber shells and chocobo woods and FFIV's duplicate Tower
of Babel floors. Some FFIV shops share the same structure and landmarks
across different towns. FFVI duplicates also match the isolated playable
room image. World drafts, the first FFI interiors, the Amur inn, Saronia
audience chamber and sets of matching FFIII and FFIV shops have all 12 locales.
FFV includes the early settlements, the ships and fleet, both Castle
Exdeath layouts, the Pyramid, Island Shrine, Fork Tower, the trench,
Istory Falls, Phoenix Tower and the Rift. Fork Tower's matching floors
share reviewed structural sentences and speak their tower-specific palette
in all 12 languages. Separate water-mask witnesses recover the pirate ship
deck, Torna Canal, the sunken shipwreck compartments and the tower basins.
They also reveal the Catapult's ship on 641 and confirm the open water on
579. The second FFV overworld identity uses the installed Tycoon Castle
placement. The final 49 replicated floors match the full rendered art and
dimensions, including submarine cabins and Fire-Powered Ship elevator variants.
FFVI also has English drafts for all 631 identities. They cover the towns,
the Phantom Train, the Floating Continent, Zozo, the Phoenix Cave,
Dreamscape rooms, Kefka's Tower, and the remaining distinct maps.
Identical prose is used only where the reviewed rooms share its visible
features. The checker confirms all 2,380 identities in all 12 languages.
FFI's 120 map entries and two world landmark states pass assembly
and round-trip validation. All 338 FFII entries also pass assembly
and round-trip validation across the 12 languages. This includes the
alternate Altair and Gatrea exteriors, stone tower rooms, violet
caverns and later shop interiors. All 346 FFIII entries also pass assembly and round-trip verification in all
12 languages. They include
Ur, Kazus, Sasune, Caanan, Tozus, Tokkul, the Village of the Ancients,
Castle Argus, Gulgan Gulch, Gysahl, Amur, the Saronia districts,
Doga's Manor, Duster, Replito, the Invincible, Falgabard, Doga's Village,
Dragon's Peak, Nepto Temple, the Tower of Owen, the Molten Cave, Castle Hein,
the Cave of Tides, the Amur Sewers, Goldor Manor, the Dragon Spire, the
Saronia Catacombs, the Cave of the Circle, the Temple of Time, the Ancient Ruins, the Sunken
Cave, Lake Dohr, Bahamut’s Lair, the Cave of Shadows, Doga’s Grotto,
the Ancients’ Maze, the Crystal Tower, Eureka and the World of Darkness.
All 340 FFIV entries also pass assembly and round-trip verification in all
12 languages, including Castle Baron, the Town of Baron,
Kaipo, Damcyan Castle, Fabul Castle, Mysidia, Mist, Mythril, Eblan Castle,
Troia, Agart, Eblan Settlement, the Dwarven Castle, Land of Summons,
Tomra, the Crystal Palace, the Lunar Whale, both early waterways,
Antlion Cave, Mt. Hobs, Mt. Ordeals, the Magnetic Cavern, the Tower of Zot
the Tower and Giant of Babel, the Cave of Eblan, Sylvan Cave and the
Cave of Summons, the Sealed Cavern, both lunar paths and the Cave of
Bahamut, the Lunar Subterrane, late castle variants and airship decks.
The proper names match the installed 12-language game table.
The recent FFIII–FFVI batches add 91 localized rooms with
previously verified identical layouts, including tower sections and machinery
rooms. Each group shares the exact visual paragraph already reviewed in English.
Gohn, the Catapult Living Quarters and hangar, and the outer Ronka layout
and gangway now have all 12 locales. FFV has 605 fully localized maps, covering the full installed FFV inventory. All 605 pass assembly and
round-trip verification across the 12 languages. The coverage includes
Istory, Crescent, Lix, Moore, Tule, Carwen, the Town of Walse, Castle Walse,
the Tower of Walse, Castle Tycoon, Karnak and its castle, Jachol and its cave,
the Black Chocobo Forest, Regole, Surgate Castle, Quelb, Castle of Bal,
Phantom Village, the meteorites, the Pirates’ Hideout and ship, the Wind
Shrine, the Torna Canal, the Ship Graveyard, North Mountain, the Fire-Powered
Ship, the Library of the Ancients, Gohn, the Catapult, Ronka Ruins, Castle
Exdeath, Big Bridge, Drakenvale, Kuza, Xezat’s Fleet, the Barrier Tower,
Ghido’s Cave, the Forest of Moore, the Pyramid of Moore, the Island Shrine,
Fork Tower, the Great Sea Trench, Istory Falls, Phoenix Tower and the
Interdimensional Rift. It also includes the alternate field layouts and
vehicle decks.
It includes the distinct later views of Paloom and Poft, the Altair and
Gatrea interiors, and Castle Fynn. The exact installed message
names were checked for Onrac, Lufenia and Mirage Tower in FFI, and for ten FFII
towns and castles across the first world. All 631 FFVI maps are localized,
including the Veldt and Yeti caves, Zone Eater, Ancient Castle, the dreams,
Ebot’s Rock, Kefka’s Tower and the special scenario and world views. The
production assembler wrote and verified all 2,380 localized map descriptions
and 18 branches across 10 landmark identities. The requested FFV scene
captions are included in the combined delivery queue.

The six installed group parsers and layer constructors were checked against
the local native binaries. The editor visibility bytes do not filter the
runtime's tile-group construction. The complete-layer comparison found 47
changed map witnesses. `native-layer-art/` holds the changed layouts, and
`layer-groups.txt` identifies the enabled layers behind the reviewed cases.
Amur's inn adds its entire ground layer. Saronia's audience chamber adds
the tower underneath the furnishings. FFI's ceiling layers can obscure
walkable rooms in a flat composite. Review those alongside the uncovered
floor rather than discarding the interior. Water mask color is distinct
from the native shader color. The FFIV waterway layer audit verifies the
locations of pools and channels independent of the editor's blue and green
mask colors. The recheck corrected the water placement in
Pravoka, Crescent Lake, Gatrea, the lowest Snow Cavern floor, Kazus and
Castle Sasune. The added FFI landmark details have all 12 translations.

The local layout audit records each painted footprint, wider wings, major
color regions and clearly separated sections. Use it to compare whole-map
art and verify claims, including blue-gray paving that could be mistaken
for water based on color alone. A reviewed recipe can combine complete
visual sentences that share the same meaning in all 12 languages. The
catalog checker combines those with the individually authored paragraphs,
checks locale completeness and rejects duplicate map IDs.

The same-map landmark table binds extra localized sentences to an exact
title, map and native scenario state. FFI's world initializer cues the
bridge and canal tile animations. FFII's world initializer applies the
settlement damage. FFIII's surface world opens the castle wall. FFIV's
world initializer draws the damage to Damcyan's outer wall. FFV's
world initializer hides the Tower of Walse and draws the merged-world
hollows. The same first-world initializer cues both Gohn terrain
animations once flag 66 is set, then changes their order at flag 74.
The original upper layer paints the green basin and town. The restored
desert and meteorite are witnessed in the lower-layer comparison.
All three descriptions use the existing ready-field rule table.
The exact commands and art are in the local `ff5-world-visual-changes.txt`
and `ff5-world-visual-layer-review.png` witnesses. FFVI's world initializers
paint the Floating Continent and Ebot's Rock. Both Phoenix Cave floors
restore their water and lava surfaces from the drain flag. Each comparison
uses the installed script and its exact affected art or material.
The title-local initializers and Phoenix material observations are in the
sibling map evidence workspace.

The production reader uses the ready field model and matching provision ID.
The existing data worker owns table preparation. Ctrl+M reads a single
localized entry through the normal speech queue, independent of the player's
tile. On the small set of entries with landmark states, it can append the
matching sentences after at most eight read-only bits from the existing
native flag bank. Unknown state keeps the base paragraph. The focused
fixture verifies both branch values, Auto and manual language, a provision
mismatch, and the request during a blocked transition. There is no new
field hook. The authoring and verification gate
includes all playable map identities, altered landmarks, and 12 languages.
The request follows the game's language by default. Mod Menu Speech has a
persistent Map description language override, with its usage on I. The
ready-field Help registration uses the actual configurable Ctrl+M dispatch.
Offline field-reader and modal-input tests passed. The catalog checker audits
draft coverage and, once the map scope ledger is complete, verifies all six
production catalogs against it and the reviewed prose. The production build
validates this gate before enabling the command and embedding the catalogs.
### December 2 verified local delivery

The catalog readback, field hotkey, locale override and modal binding checks
pass. The same build passes the FFV scene timing and boss appearance checks
and the all-six ally status checks. The route checks cover the Black Chocobo
and Jachol return to the Library, the actual World Map exit after Gohn
Meteorite, and boarding and landing for the lighted warp point.

All six local Steam installations have DLL SHA-256
`a2dc06629a5cbe9a880e9160ca591c5dc4b211af23e1442669790994705662e7`.
The build verified all 79 embedded resources. The smoke host resolved 47
exports, Defender found no detections in the 22 exact payload files, and
the installer verified 138 protected file states. The evidence is in
`build_check/ffpr-map-and-scene-descriptions-20261202`. The new map, scene
and route behaviors are ready for gameplay confirmation.

## November 23 focused enemy descriptions

The owner reported that I still stayed silent in FFIV after the first
target-list fix. The current log records normal Warrior and Summoner
target announcements. The selection helper returned early in FF1–FFV,
so those announcements left the reader without a stored target. The
earlier fixture accidentally kept an FFVI target alive while switching
its game to FFIV. Each game's native selection now records its own
identity. Only FFVI retains the repeat-refresh speech guard. The fixture
opens a fresh target window in all six games, then exercises FFIV's
actual I dispatch with different filtered and rooted list indexes.

The owner’s FFIV log announces Giant Soldier as the battle target without its
description. The same battle reads Rosa’s acting-character description, and
Giant Soldier has all 12 localized entries under its visible `mn_ff4_063_c01`
palette. FFIV's native `EnemysInit` and `EnemysUpdate` select an index in a
filtered list. FFIV, FFV and FFVI `SelectContent` also store the selected
enemy’s unique identity. A slot in the source list can belong to a different
enemy even when the cursor index matches.

I checks the live selected identity and the rooted enemy lists in the three
ATB games. The existing battle and cursor checks guard the request. The
enemy description takes priority over the underlying battle spell or item
detail while a single enemy has focus. In other contexts the same I key still
reads the active menu detail. The targeted fixture uses the actual shortcut
handler, a differently ordered source list, the Giant Soldier sprite, and a
still-open spell list. It also checks a changed native ID and an all-target
state. No per-frame observation was added.

## November 20 exact FF1 catalog

The FF1 catalog supplies 124 enemy keys, 76 field keys, 12 battle
character keys and 39 equipment keys from the frozen inventory. The
two field costume families with three palettes apiece have separate
wording for each palette. Enemy and character descriptions retain the
anatomy, posture, clothing and equipment visible in the corresponding art.

The existing appearance keys resolve this catalog alongside the earlier
localized entries. The mod prepares the immutable table on its existing
data worker. I and Ctrl+I perform an exact lookup after their existing
rendered-actor and readiness checks. A visible weapon still needs the
actual weapon render owner before its appearance can be appended.

The frozen-index check found 251 of 251 exact FF1 keys. The focused build
verified 68 embedded resources. The dialogue, battle focus and boss form
fixtures passed. This checkpoint supplies English for each new key.
Other locales use English for the 2,596 locale entries still awaiting
translation. Status-effect presentation, broader scenes, further script
speaker bindings and combined deployment remain open.

## November 20 exact FFII catalog

The package contains 129 enemy, 72 field, 18 battle body and portrait,
and 55 equipment entries. The 129 enemy descriptions use common anatomy
where the same drawing has multiple palettes. Each key supplies only the
colors and markings that belong to its installed variant. Art 129 is the
distinct Toad body. The eight grouped NPC outfits have separate wording
for each witnessed palette.

The frozen-index check found all 274 keys. The focused build verified
69 embedded resources and passed the dialogue, battle focus and boss
form checks. Existing localized entries cover 66 of the non-English
locale slots. FFII's equipment renderer and specific portrait presentation
still need speech bindings. The effects and further event playback remain
in the active scope.

## November 20 six-game artwork catalog

The embedded English catalog covers each available artwork key in the
frozen index. Field costumes include the exact rendered character art and
distinct poses that have separate atlas keys. Battle body and portrait
entries have separate wording when the installed art shows different
features. Each equipment key with identical cropped pixels uses the same
description as its verified representative.

| Game | Visible enemy | Field | Battle body or portrait | Equipment | Total |
| --- | ---: | ---: | ---: | ---: | ---: |
| FF1 | 124 | 76 | 12 | 39 | 251 |
| FFII | 129 | 72 | 18 | 55 | 274 |
| FFIII | 225 | 142 | 25 | 72 | 464 |
| FFIV | 247 | 166 | 30 | 87 | 530 |
| FFV | 300 | 124 | 109 | 71 | 604 |
| FFVI | 355 | 182 | 39 | 90 | 666 |
| Total | 1,380 | 762 | 233 | 414 | 2,789 |

The frozen artwork audit accounts for 11 transparent enemy rows, the
absent FFIV enemy variant with no consumer and two absent FFVI
equipment references. Those records have no visual wording. During FFVI
battle, the actual asset provider can return a field costume. The
acting-character reader now looks up that exact sprite under the
battle context, with an offline focused fixture for the reused art.

The build verified all 73 embedded resources and the dialogue
appearance, battle focus and boss visual form checks. The coverage check
matched every exact English catalog key to the frozen hashes. There are
no remaining locale gaps in the frozen catalog. All 251
visible FF1 artwork keys have Japanese wording, including enemy forms,
field sprites, battle characters and equipment. The translations retain
the variant's palette, anatomy, pose and visible equipment. All 274
visible FFII keys also have Japanese wording. These include the 129 enemy
forms, the frog drawn from inherited FFIV art, and 145 field, battle,
portrait and equipment entries. The local `ff2_palette_ja.tsv` and
`ff2_other_ja.tsv` preserve the English-linked palette observations and
the translated wording. FFIII's 464 keys now also have complete Japanese
wording. Its shared enemy descriptions preserve the body details and
append the exact palette markings for each of its 225 enemy entries.
The 167 field and character entries and 72 equipment entries include
reused asset groups. FFIV has Japanese descriptions for all 530 visible
keys. These include 247 enemy entries with changing attack and boss
poses, 166 field sprites, 30 battle forms and portraits, and 87 visible
equipment entries. FFV's 604 keys now also have Japanese wording, including
300 enemy forms, 124 field sprites, 109 battle job outfits and 71 equipment
entries. Thirty translations were reused where the asset key and English
description both matched an earlier title. FFVI completes the Japanese
base catalog with 666 keys. Its reused sprite has separate descriptions
for the field and battle. The exact coverage check requires Japanese
wording for all 2,789 keys across the six games. All six games also have
complete French wording for the same 2,789 keys, including the 1,380
enemy forms and palettes, the 109 FFV battle outfits, and FFVI's separate
field and battle wording for the reused sprite. All six games also
have complete Traditional and Simplified Chinese wording for all 2,789
keys. The Simplified Chinese catalog uses the reviewed Traditional text,
Windows character conversion and checked regional spellings. The local
`ff1_derived_zhc_review.tsv` through `ff6_derived_zhc_review.tsv` files
record conversion differences for the exact keys. All six games also have Spanish
wording for all 2,789 entries. Brazilian Portuguese also covers all 2,789 entries.
The Portuguese inventory check covers all six games, and the packaged
dialogue and battle speech checks passed. Italian also covers all 2,789 keys, including
FFV's 109 battle outfits and FFVI's separate descriptions for the same
sprite when drawn in the field and in battle. The six-game Italian
inventory and packaged speech checks passed. German also covers all 2,789
keys, including FFVI's exact field and battle variants. Russian covers all
2,789 keys across the six games. Korean and Thai complete the same 2,789 artwork keys. The strict six-game inventory check found wording in all 12 languages for every visible key. All six local installs are verified. Gameplay confirmation remains pending.

The event review also covers 119 frozen battle-script bodies. Of these,
113 belong to the six title bundles and six to their common-script
bundles. The baseline records the exact installed bundle hashes and the
fingerprint of the per-body inventory. This closes discovery of the
review corpus.

## November 20 battle status effects and equipment

The acting character's shield is read from the native guard renderer.
An exact loaded Sprite distinguishes the six installed shield groups
even when they share the same pose name. The requested read checks
renderer visibility before doing the bounded lookup. The asset loader
stays idle. The fixture confirms speech for the drawn shield, silence
when it is hidden, and rejection of another Sprite with the same name.
The native evidence and runner receipt are under the local audit folder
with the `shield-renderer` name.

FFIV through FFVI describe the raised body when Float is actually drawn.
The current condition must own a visible renderer and the native Float
offset must be positive. The accessor reads the existing displacement
slot and runs only on a requested description. The fixture distinguishes
an applied offset, a pending effect and a stale value after removal.
The wording is available in all 12 game locales.

The status review follows the 525 installed condition rows to 85
title-specific effect IDs and 13 shared icon drawings. The per-title
effect counts are 12, 15, 11, 14, 18 and 15. The local
`condition_art_inventory.py` checks prefab component types, exact Sprite
and Material texture references, authored colors and shader parameters.
The review sheets and `ffN-condition-art.json` fingerprints preserve the
art evidence. All 85 effect entries, 13 icon entries and two body pose
entries have wording in all 12 supported languages. Status rows without a
direct effect or icon were reviewed through the alternate art, material,
position and visibility producers and through their installed declarations.

The local `condition-dispositions.json` records all 525 rows against
the frozen master hashes. The 252 rows that assign an effect resolve to
the 85 verified drawings. A further 20 rows designate a visible icon
and 67 designate a described body pose, transformation, material or
drawn countdown. The remaining 54 use existing body motion, visibility or
native actions, 121 have condition logic without distinct catalog artwork,
and 11 are data-only or unassigned conditions. The archive records the
matching native classes, methods and disposition for each row. Its SHA-256
is `7b8b0cd01640b33edd1e4ca612e62c7dff052dbc52f30c05c378adcd0e4aa9f7`.
For example, the FFVI permanent Trance constructor uses the ordinary
Trance body, the Chadarnook suppression path sets alpha to zero, and
the FFVI Dance condition selects an action with a different field
background. Guard uses the current body and may draw the described
shield. FFV's two Costume and Crawling Down records assign no overlay
or icon. Scripted costumes already have separate catalog descriptions.

The manual I and Ctrl+I readers require the existing ready battle and
exact visible body. An effect needs its visible renderer, emitted visible
particles, or a live reaction targeting this exact body. A fixed budget of
64 bounds presentation checks per request. FFVI Silence has a witnessed
child renderer. The icon reader checks the acting party row and its
currently visible images. Ctrl+I also identifies both visible weapon
renderers by the native equipment asset group, with the body pose read
from the displayed sprite. These are manual readers and add no hooks.

The focused local build verified 73 resources. Battle focus, dialogue
appearance, boss visuals, party and equipment fixtures passed. The job
finished in 119 seconds with a 362,688,512-byte peak for the full process
tree. The battle fixture covers a drawn off-hand weapon and the effect
renderer visibility veto. Native gameplay and deployment remain open.

## November 20 transformed bodies and portraits

The local `status_body_art.py` checked 324 installed battle or portrait
groups outside the base character master list. The alternate body keys
cover the Mini and Toad palettes in FFII–FFV, the Pig palettes in FFIV,
and the Imp and glowing Trance bodies in FFVI. FFII and FFIV also have
different status portraits. The available portraits have their own art
descriptions. The 143 alternate body and portrait descriptions have all
12 locales.

FFV includes 109 Old and 109 Zombie battle costume sets. Comparison
against each matching normal pose found 2,280 changed frames and 336
matching frames. The installed art shows silver hair where it is exposed
in the Old poses and an olive cast in the Zombie poses. Wording follows
the exact altered pose, so a matching down or covered pose preserves the
ordinary description. The two localized differences are shared across
the affected art keys.

When asked to describe the acting character, the mod matches the actual
rendered Sprite against the initialized address and completed-asset
dictionaries. The all-six native trace confirms that the game uses these
dictionaries to populate the motion sprites. The manual reader tries at
most eight alternate groups. It invokes no resource loading and retains
no object pointers. A focused replay verifies that a loaded Pig sprite
with the same pose name cannot replace the description of a different
sprite. The appearance and dialogue checks passed with all 73 resources.
Field dialogue uses the displayed field atlas, including staged costumes.
Status portrait artwork is cataloged. The requested speech controls are
field dialogue and battle focus. Gameplay confirmation remains open.

## November 20 applied status palettes

The six installed `serial_misc_assets` tables contain 143 authored skin
palette records. Berserk has red and orange-red replacement colors.
FFVI also has olive Zombie and violet Poison palettes. The current
material determines the color when conditions overlap. All three color
descriptions are localized into the 12 game languages.

The manual reader uses the active unit's condition functions. It needs
the game's applied color witness and the same visible body renderer.
It reads the condition's existing material directly, with work charged
to the same presentation budget. It neither creates a material nor
hooks rendering. Battle focus, party status and boss visual checks
passed. The tint fixture exercises a visible palette, the restored
material and a palette belonging to a different renderer. Field visual
changes and further no-effect status art remain in scope.

## November 20 Blink, Doom and Freeze

Blink describes a visible body copy, including the phases when the original
body is hidden. The reader checks the native condition's single copy or its
bounded copy list in FFIV and FFV. Doom reads up to three drawn digit sprites
from the condition's own view in visual order. It supports the standard,
equipment and alternate native countdown owners. FFVI Freeze describes the
blue body when the owning active condition has applied the verified color
and weight to the visible shared material. All three descriptions have
12-language wording.

The checks cover hidden copies and digits, reversed digit insertion order,
countdown owner variants and active and inactive Freeze material. The
production DLL, battle focus and boss visual checks passed with 73 embedded
resources. The reader runs on explicit request under the existing battle
readiness and presentation bounds.

FFIV's separate Translucent condition uses a half-alpha tint. FFVI
Vanish removes the solid fill on the normal or Trance player shader.
Its alternate branch blends a clear tint at half weight. The description
checks those applied values on the rendered material. Vanish also has
to own that exact material. The two cues use the 12 game locales.
Battle focus, boss visual and feedback checks passed with the native
shader states, restored materials and a material owned by a different
body. The selected reads remain under the shared presentation bounds.

## November 20 additional installed battle costumes

The six manifest comparisons found six animated costume groups outside
the original master and transformation sets. All have 12-language
descriptions from their actual default and alternate poses. The local
per-group indexes hold hashes of the installed art and contact sheets
for the exact frames.

| Game | Additional art and binding |
| --- | --- |
| II | `bc_ff2_p010` has a blond, green-caped figure in a red-orange coat. The art is in the installed manifest. A current runtime role still needs confirmation. |
| VI | Locke's soldier and merchant disguises use `bc_ff6_p021_c01` and `bc_ff6_p025`. The installed condition asset selector names those exact groups. |
| VI | The Mog Suit selector reuses Mog's original `bc_ff6_p011` sprite group. The costume read follows that sprite even when a different character wears it. |
| VI | `bc_ff6_p022` is the actual walking Magitek armor. The native armor initializes with its own sprite and reads animation frames from the same group. |
| VI | `bc_ff6_p017_c01` and `bc_ff6_p023` contain a bearded figure in blue and a two-frame red and blue-green shape. Their installed art has wording and the exact sprite can be recognized. The active script or battle use has yet to be identified. |

The acting-character reader resolves the two disguises by the current
Sprite instance. A loaded asset with the same pose name is insufficient.
Magitek mounts use a separate renderer and the native riding flag. The
visible rider and walker can both speak, and a hidden walker is omitted.
Battle focus and boss visual checks pass in the linked DLL. Fixtures
cover a visible rider and armor, the armor alone, a hidden armor and
identical pose names belonging to different loaded costumes.

## Battle appearance reader

On manual I, after the existing menu details checks, the current enemy
selector reacquires the single target from its rooted native list. It
matches the current cursor index and the last admitted focus identity.
That identity never supplies a live pointer on its own. The battle-ready
gate keeps the reader out of battle entry. No new hook, background work
or per-frame scanning is involved.

The reader uses the current unit's `BattleSpriteEntity`, body mesh, renderer
and `Sprite.name`. The installed enemy Sprite names match the art master
keys for every asset present across the six games. This lets the reader
follow a changed sprite while the cursor stays on the same unit. Use the
current art key, including its palette, to resolve the localized entry.
The FF1 Goblin and Goblin Guard and FFV Wing Raptor's two forms are the
first four enemy entries, each with 12 localizations. Garland's battle
armor is independent of his field costume and resolves to its own entry.
FFII Black Knight resolves to the blue-black rider with an orange blade
through its exact native palette. FFII Leg Eater, FFIII Land Turtle, FFIV
Floating Eyeball and FFVI Guard have 12-language entries using the same
current-sprite reader. FF1's Pirate has its own combat description.
All six games have localized enemy entries.
Astos's battle sprite also has distinct wording from both of his field
appearances at the Western Keep.

FFIV Baigan has a separate description for his dark-red-caped field sprite
and the blue-lavender battle body. The right and left arm targets have their
own exact art keys, so each cursor choice describes its corresponding sprite.

The existing battle focus fixture covers the actual reader with fake
native objects. The build verifies entry gating, both Wing Raptor sprites,
hidden body, cursor change, row replacement, missing wording and all-target
focus. FFVI Chadarnook needs a material check because both forms can keep
enabled renderers. The manual reader uses the existing encounter observer's
body alpha reveal. The painted form and apparition have separate localized
entries. A new encounter, an unseen reveal or a switch to the other body
cannot return a stale description. The focus and boss fixtures cover the
two forms and the 12-language keys.

Ctrl+I uses the command actor while a command or targeting panel owns
input, and the actual party actor during execution. Both resolve through
the rooted native party row. A stale focus or an enemy action supplies no
party actor. The body renderer carries the current character status and
job. Its pose Sprite name is shared across outfits, so the initialized
native character asset table resolves the body key. The six installed
`GetAssetName` implementations have the same 70-instruction shape.
The first localized FF1 variants are Warrior and Knight. FFII Firion has an
independent battle body entry from the installed `bc_ff2_p001` group. Focus and
party fixtures passed with both job keys, hidden bodies, actor handoffs
and after-action cancellation. A visible FF1 blade can now add its own
entry to the same utterance. The first entry uses the weapon loader's
exact art group and a live rendered sprite. The DLL build verified 67
embedded resources.

## Direct and scripted dialogue appearance reader

### November 30 party speakers across the series

The local FFII, FFIV and FFVI logs identify field pages for Firion in Fynn
(`E0089_02_043_a_17`), Cecil near the ending
(`E0074_19_329_a_14`) and Locke after the moogle battle
(`E0018_02_318_a_02`). None of those pages had a placed-actor binding.
The game scripts stage their party speakers through their resident actor
pools. FFIII also uses a separate companion puppet. The native comparison
includes Sara's map 27 page `E0017_00_027_a_02`.

The shared I reader first tries an established placed-actor binding. Its
party lookup uses the current native field page, the owned player or actor
pool, and the matching renderer's live art. It supports the visible variant
when a character has multiple costumes, including Cecil's dark knight and
paladin sprites. If a costume is shared by different FFVI characters, the
reader requires the character-keyed resident actor or the exact slot from
the native party lookup. A failed slot lookup leaves no result. FFIII's
guest lookup reads only the companion and its staged counterpart. A hidden
speaker or unresolved conflicting costumes leave the page silent on I.

The installed message assets in all 12 languages agree on 191 FFII field
pages, 104 FFIII companion pages, 1,246 FFIV pages, the 1,397 existing FFV
pages and 1,411 FFVI pages. The FFII source also distinguishes Ricard's Thai
story spelling from his status-screen spelling. FFI and the four permanent
FFIII adventurers have no individually named field speaker pages. The first
game keeps its existing NPC and scripted speaker reader. All 12 locales
supply the corresponding costume descriptions.

`tools/check_party_dialogue.py` regenerates and verifies the source-derived
bindings from the external map and current localized message indexes.
The production controller fixture covers the cited named pages, FFV's
original witnesses, FFIV's conflicting costumes, and FFVI's same-art
actors. The checks use no running game. Exact build and installation
evidence is under `build_check/party-dialogue-all-20261130/`.

### November 29 FFV party speakers

The FFV log records Cid's description immediately before and after Bartz's
silent page at 605927.968. The supplied screenshot confirms that Lenna
and the other party sprites are visible on her Fire-Powered Ship page
at 606076.203. The previous reader searched the list of placed map actors.
The native `Last.Map.FieldController` keeps the player, staged party slots
and character-keyed resident actors in separate fields. The FFV build's
`GetFieldEntity` and `GetPartyPuppetEntity` call paths establish those owners.

On I, a visible scripted field page identifies Bartz, Lenna, Galuf,
Faris or Krile through a table of 1,397 native message IDs. The generated
table takes Bartz's canonical tag independently of his custom name.
`tools/check_party_dialogue.py` verifies the same bindings in all twelve
languages against the external field script and speaker indexes. The lookup
uses the five existing localized field descriptions and requires the
speaker's exact atlas on a currently visible renderer. It reads the player,
at most five staged party slots, and a keyed resident actor. Bartz has
two native identities sharing one atlas. The existing placed-actor path
still handles NPCs. No new hook or polling is needed.

The offline controller fixture covers the logged Bartz and Cid pages,
the screenshot's Lenna page, a hidden speaker, a wrong costume, and a
native transition. Build and installation evidence is under
`build_check/ff5-party-dialogue-20261129/`. In-game confirmation is pending.

### November 24 I during a visible conversation

The owner reported silence on I in conversations. The FFIV log records
Mini Blue and Mini Red in Adamant Grotto and the King of Baron in the
East Tower. Visual descriptions default to On. The descriptions for those
sprites already exist in the catalog.

The native direct Talk action launches a separate message coroutine and
returns completion. `EventProcedure.UpdateController` can release its action
slot while the field window still shows the page. The reader now permits
that lifetime. It still requires the exact displayed talk key and either
the matching visible interaction target or a unique visible direct speaker.
A working field interpreter preserves ownership of scripted pages, even
when the event action has changed or gone. The global I handler gives a
qualified field dialogue priority over underlying detail menus. A visible
event item selector, map panel or review buffer owns its own details key.

Map 117 binds Mini Blue's three spoken lines in `sc_e_0105` to actor 3.
Mini Red remains an exact direct talk through actor 4. The two installed
atlas variants distinguish their blue and red costumes. Map 21 binds the
King of Baron in `sc_e_0108` and its victory continuation to actor 6.
Cecil's response and item awards have no king or Mini attribution.
All descriptions still need the current rendered sprite.

The six installed dialogue tables and placed actor tracks qualify 1,723
additional scripted pages for I. The association requires an exact native
speaker label or native character tag, an independently named placed
sprite, and a unique matching puppet allocation in the installed script.
It ships only map, script, message and actor IDs. The scene extract and
generation evidence stay under `../tools/visual_audit_20261119`.

The runtime looks up the current field interpreter's script as well as
the current map and visible dialogue page. An event continuation can
change the script while the original event owner is still active. The
current renderer identifies the costume and must be drawn. The lookup
runs on I only. A missing, hidden or ambiguous actor leaves the page
with its existing speech. The check uses Figaro's actual speaker binding
and rejects a wrong script, invisible costume and battle interpreter.

Manual I can use the rendered field dialogue and the current message ID
from the native `MessageWindowClient`. Across the six installed binaries,
`MessageWindowClient.Play` is the direct caller of `SetContent`. An active
direct field action and its interaction target identify the speaker. When
the indicator clears, the fallback checks at most 64 rooted field entities
for a unique visible NPC with the exact active talk key. Scripted actions,
non-field windows, duplicate keys without a target and hidden sprites are
excluded from direct attribution. The scripted path has its own exact map,
script, message and actor binding for the first Cornelia soldier and king
exchanges, Princess Sarah's Lute scene variants and Garland's first two
lines. At the Western Keep, the first page resolves crowned actor 105 and
the next two pages resolve the transformed actor 106. FF1 Bikke's art matches his initial challenge and the later
post-battle dialogue. The pirate crew page has a separate speaker.
FFII uses the same reader for Hilda and Minwu's Altair opening
dialogue and Tobul's scenes in both smithies. The first smithy switches
from entity 9 to entity 6 when the smithy event group changes. FFIV map 8
`sc_e_0001_11` binds the Baron audience's Baigan lines to actor 19 and
the king's lines to actor 18. The fixture checks the switch between their
distinct rendered costumes. FFIII Topapa, FFV King Tycoon and FFVI Arvis
have exact early scene bindings on maps 12, 71 and 17. These bring the
field reader to all six games. Both paths resolve the costume from the
rendered sprite's packed atlas texture without adding hooks or frame polling.
These fifteen field appearances have entries in all 12 languages. Remaining
cutscene speaker bindings and localization are open.

The focused offline build passes the field dialogue, battle focus and
party checks. The dialogue fixture exercises explicit target resolution,
cleared indicators, ambiguous speakers, hidden sprites and windows,
transition and thread gates, and a matching scripted speaker whose map and
script can change. The six-game native name check and byte
verification of 67 embedded resources passed. Field gameplay confirmation
is pending.

## Automatic cues anchored to dialogue

The FF1 bridge construction cue uses the first visible native dialogue
page after the opening pan. Both construction branches use the same
message at this point. The reader checks the exact map, the live message
window and a rendered soldier from the construction group. It puts the
localized action before that page in the existing speech request. Later
work loops, other pages and the repeat-dialogue command keep their native
speech. The offline cue fixture covers the visible case, late message,
wrong map, hidden actor and transition gate.

The FFII Altair audience uses the same page reader. In map 6
`sc_e_0001_5`, the blocking puppet block at 99 uses actor 49 for the
brief head-lowering pose at 109 and resets it at 111. The first visible
native page at 9 follows that block. Its cue describes the completed
gesture and requires the correct live message, script and Hilda costume.
The second head-lowering action at 119 accompanies a different page and
produces no second cue. The dialogue fixture passes the first page, wrong
script, repeated gesture and hidden actor cases. The bounded build and
battle-focus check passed. All six new FFII entries have complete 12-language
keys. The FF1 Pravoka cue uses the first surrender page after the two
pirates flicker and disappear. The fixture requires the exact continuation
and live Bikke sprite, and rejects the pre-battle script. These cues are
outside the installed mod. Visible actions without a suitable dialogue
anchor and the broader scene audit remain open.

The Western Keep transformation cue uses `MSG_ASTOS_02` after the native
flash and costume change. The first speech page still describes the crowned
actor on manual I. The cue requires the transformed costume, and the
following line keeps its original text.

## Six-game source inventory

The census reads the installed Addressables bundle names, the game masters and
the local field script and object extracts. The art tables record exact
installed bundles and isolate unresolved or transparent entries. Enemy rows
distinguish alternate palettes and forms. Character outfit
and job variants use their own art records. Equipment records are candidates
for visual review of distinct sprites. Motion scripts include ordinary patrols,
movement and visual actions that native dialogue may already explain. Each
candidate still needs a scene-level review.

| Game | Enemy forms | Battle character art | Field character art | Placed NPCs and shopkeepers | Equipment art | Candidate scripts with motion |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| I | 124 | 12 | 15 | 503 | 39 | 220 |
| II | 129 | 18 | 15 | 854 | 55 | 259 |
| III | 225 | 25 | 43 | 820 | 72 | 435 |
| IV | 248 | 30 | 26 | 1,258 | 87 | 503 |
| V | 301 | 109 | 27 | 1,313 | 71 | 2,001 |
| VI | 365 | 39 | 34 | 2,214 | 90 | 1,737 |
| Total | 1,392 | 233 | 160 | 6,962 | 414 | 5,155 |

The external workspace folder `../tools/visual_audit_20261119` contains the
inventory command, per-game asset and script index, decoded art sheets and
resource receipts. The indexes preserve the asset IDs and the matching local
bundle names. Review NPC placements separately from those character masters.
The same base outfit can be used by different speakers, and a scene can change
an actor's costume. Match each description to the art visible in the current
context. Review openings first within the scene pass, and reuse the existing
coverage of silent boss form changes. [Boss animation coverage](BOSS_VISUALS_20261112.md).

Enemy sprites are now rendered into local sheets for all six games. FFIV
art 242 names palette
C02 in bundle `mn_ff4_148`, whose installed Sprite and Texture2D records
have C00, C01, C03 and C04. The base monster master and the examined battle
form producers do not select 242. The [FFIV enemy art pass](VISUAL_DESCRIPTIONS_FF4_20261119.md)
describes the 247 sprites present in the installed assets.

For FFV, `sc_e_0418` and `sc_e_0419` have full bodies on `Map_20170`.
The same names in `Map_20171_1` declare no segments, flags or instructions.
Keep those two declarations separate from the three executable variants on
that submap. Review the playable original scenes and variants individually.

The [FFII enemy art pass](VISUAL_DESCRIPTIONS_FF2_20261119.md) covers all 129
art records including the separate Toad form. The [FFIII enemy art pass](VISUAL_DESCRIPTIONS_FF3_20261119.md)
covers all 225 rows including the alternate Sea Dragon art.
The [FFV enemy art pass](VISUAL_DESCRIPTIONS_FF5_20261119.md) covers 300
visible sprites and confirms that the remaining art row is transparent.
The [FFVI enemy art pass](VISUAL_DESCRIPTIONS_FF6_20261119.md) covers 355
visible sprites, including the complete Statue of the Gods composition.
Ten FFVI art rows are fully transparent. The individual statue targets
need an encounter position and tier mapping to the composite artwork.

All 1,392 catalog rows are accounted for. The installed assets yielded
1,380 visible sprites, eleven fully transparent entries and one missing
FFIV palette. The external `enemy-coverage.json` records the decoded
alpha and catalog coverage check.

## NPC and party appearance review

Map placement IDs join to `mapobject`. Party costumes also join to
`field_character_asset` and `character_asset` by exact art, with job and
actor assignments kept separate. The contact sheets use the available
front, side and rear field frames, and the normal, ready and victory
battle frames. All six games yielded sheets for 762 field candidates and
233 battle character variants. The field count includes actors with
prop, vehicle and text-rendering sprites.

The [FF1 appearance pass](VISUAL_DESCRIPTIONS_FF1_COSTUMES_20261119.md)
covers its 76 field candidates and 12 battle outfits, including all base
and promoted jobs. The [FFII appearance pass](VISUAL_DESCRIPTIONS_FF2_COSTUMES_20261119.md)
covers its 72 field candidates, nine battle outfits and nine separately
drawn portraits. The [FFIII appearance pass](VISUAL_DESCRIPTIONS_FF3_COSTUMES_20261119.md)
covers 142 field candidates and 25 battle outfits. Its Ranger and Scholar
costumes use different numeric suffixes in field and battle art. The
[FFIV appearance pass](VISUAL_DESCRIPTIONS_FF4_COSTUMES_20261119.md)
covers 166 field candidates and 30 battle art and portrait variants,
including changed outfits for Cecil, Rydia and Kain. The
[FFV appearance pass](VISUAL_DESCRIPTIONS_FF5_COSTUMES_20261119.md)
covers 124 field candidates and 109 battle outfits. Galuf's Mime resolves
to his Freelancer sprite in the native master. The
[FFVI appearance pass](VISUAL_DESCRIPTIONS_FF6_COSTUMES_20261119.md)
covers 182 field candidates and 39 battle art and portrait variants,
including shared guest and moogle art. The installed costume inventory is
accounted for across all six games. The [equipment artwork pass](VISUAL_DESCRIPTIONS_EQUIPMENT_20261119.md)
covers 414 visible art keys and 371 representative appearances, with
shared category icons, guard and bare-hand sprites accounted for. Scene
props and exact visibility during battle use their own presentation context.

## Opening and early scene review

The [opening cue review](VISUAL_DESCRIPTIONS_OPENINGS_20261119.md)
compares the six openings with their native text and records the verified
puppet, art and effect references. Its broader scene inventory includes
6,163 field scripts with visual candidates or scripted presentation calls.

| Game | Opening source to follow | Review state |
| --- | --- | --- |
| I | World `sc_e_0001`, then bridge prologue `Map_40001/sc_e_0006_1` after the early Cornelia events. | Rough-sea and sandstorm calls and two art-backed scene actions reviewed. The bridge prologue's scroll and remaining visuals need comparison. |
| II | `Map_20020/sc_e_0001` and the continuations `sc_e_0001_11` and `sc_e_0001_12` on map 355. | Two initial branches located. Compare the motion, battle entry and native narration of each. |
| III | `Map_40001/sc_e_0001`, Altar Cave `sc_e_0001_1` and the other prologue branches. | The native prologue message and initial Altar Cave sequence are located. The camera shake precedes the dialogue. The dialogue already identifies the fall through the sinkhole. |
| IV | World `sc_e_0001`, followed by `Map_20230/sc_e_0001_1` and the Mysidia flashback `Map_20241_1/sc_e_0001_2`. | Opening formation, flashback assault and crystal effect reviewed. Some shipboard movements still need exact actor binding. |
| V | `Map_20250/sc_e_0001` and `Map_30030/sc_e_0001_1`. | Reviewed the Wind Drake takeoff following the castle dialogue. Audit the other actions and the outdoor continuation against the relevant audio-option branch. |
| VI | `Map_40037/sc_e_0001` continues through `Map_20010`, `Map_20260` and `Map_40000/sc_e_0001_4`. | The Magitek march on map 572 uses three exact armor puppets. Check the new-game and advertisement-demo entry conditions before assigning the runtime cue. |

| Verified source | Scene or appearance description | Speech placement |
| --- | --- | --- |
| FF1 `Map_20170/sc_e_0005_2`. Ten soldier puppets use `mo_ff1_n101_c00`. The first arm-motion group starts at instructions 74, 77 and onward. | Red-uniformed soldiers begin building the bridge, raising and lowering their arms together. | Once at the first visible group movement. The sprite frames show raised arms. The native messages cover the construction dialogue, and later repeats belong to the same work sequence. |
| FF1 Cornelia soldier, field art `mo_ff1_n101_c00`, Idle and arm-motion frames. | A small, square-faced soldier with dark eyes under a gold helmet. Red armor, boots and sleeves are banded in gold. The arm-motion frames show the soldier's bare hands raised. | Appearance candidate for this sprite in dialogue or an event. |
| FF1 Garland, field art `mo_ff1_n038_c00`, map 72 entity 32. | A compact dark-armored knight with sweeping silver horns and a narrow silver-gray visor. Gold and violet bands stripe the chest and shoulders. From behind, the purple cape has a gold border. | Use this field appearance during dialogue. The larger battle sprite has its own appearance under art ID 115. |
| FFII the Emperor, field art `mo_ff2_n003_c00`. | A small pale-faced figure with swept lilac hair, dark eyes and a high pointed collar. He wears a violet mantle and cape with gold trim, a gold chest piece and gold boots. | The normal field costume has a separate description from the armored battle Emperor and the final battle form, art IDs 85 and 128. |
| FFII Palamecian soldier, field art `mo_ff2_n016_c00`. | A helmeted soldier with a pale visor that shades the face, a red plume and blue-gray armor. White shoulder plates and a purple cape flare behind the shoulders. | Appearance candidate for the soldiers used in the Fynn opening. Check any individual battle identity against the equipped art. |
| FFIV `Map_10010/sc_e_0001`. Actor IDs 174–178 use `mo_ff4_v003_c01`. The five placements form a V, followed by simultaneous flight motions. | Five red-and-gold Red Wings airships fly in a V formation, their pale rotors turning. | Once as the formation begins its visible flight, before the interior shipboard dialogue. |
| FFV King Tycoon, field art `mo_ff5_n012_c00`. The takeoff pairs actor 32 with the Wind Drake's head and body. | A bearded man with dark eyes and gold trim across his blue headpiece. A pale-blue cloak flares over a dark blue, gold-banded outfit. | Use the pose and clothing of the visible field sprite. |
| FFV `Map_20250/sc_e_0001`, actors 48 and 50, `mo_ff5_n042_c00`. The takeoff sequences begin at instructions 300 and 305 and move the king with the dragon. | A gray Wind Drake with pale horns spreads its broad teal wings and lifts King Tycoon into the air. | Once after the last castle exchange, at the first coordinated takeoff. The native dialogue explains his destination. |
| FFVI `Map_40000/sc_e_0001_4`, three actors use `mo_ff6_n076_c00`. Instructions 60, 63 and 66 move them to three separate positions. | Three dark blue-gray Magitek walkers advance in a staggered formation, their heavy legs striding below broad metal cabins. | Candidate for the first simultaneous movement after the native text scroll. Confirm the new-game presentation condition. |

The cropped sprites and the exact action positions are verified from local
assets and script extracts. Follow-up is needed for the runtime presentation
signal and speech order. The scene candidates have no in-game narration yet.

## FF1 enemy art

The table uses the installed `monster_asset` row ID and the English battle name.
The IDs refer to the visible art including alternate palettes. Wording comes
from the decoded sprites with nearest-neighbor enlargement.

| Art ID | Battle name | Visible features |
| ---: | --- | --- |
| 1 | Goblin | A squat, pink-skinned figure with large pointed ears, wide eyes and a protruding nose. It wears a red cap with a trailing tip, a rusty-orange tunic and red boots, and holds a hooked silver blade overhead. |
| 2 | Goblin Guard | A squat, tan-skinned figure with pointed ears, bulging eyes and a protruding nose. A trailing blue cap matches its blue tunic and boots. It holds a hooked silver blade overhead. |
| 3 | Wolf | A lean, rusty-orange wolf crouches on four legs. Pointed ears rise above yellow eyes and a long, lowered muzzle. Its long tail curls high over its back. |
| 4 | Warg Wolf | A lean indigo wolf crouches on four legs with a lowered muzzle, a bright yellow eye and pointed ears. Its long, dark tail curls up over its back. |
| 5 | Werewolf | A vivid green wolf crouches on four legs, with a raised, curled tail. The pointed ears, red eye and long, dark-tipped muzzle are low and forward. |
| 6 | Winter Wolf | A chalk-white wolf with icy-blue shading crouches on four legs, its curled tail raised. Its pointed ears frame a red eye and a long, low muzzle. |
| 7 | Lizard | A low dark-blue lizard with four splayed, clawed feet, two large golden eyes and a long, low jaw. Gold stripes mark its curling tail and the swept crests above its head. A green forked tongue protrudes. |
| 8 | Fire Lizard | A low red-orange lizard with four splayed, clawed feet, golden eyes and a long jaw. Its tail curls upward with a gold stripe. A blue forked tongue extends below the blue and gold head crests. |
| 9 | Basilisk | A low green lizard with a red-striped curled tail, four splayed claws and red eyes. Pink crests sweep back above the head, and a pink forked tongue hangs from the jaw. |
| 10 | Hill Gigas | A muscular green giant with pointed ears, a broad nose, a clenched jaw and oversized fists. Purple bands cross its bare torso and wrists. A dark blue cloak flares behind its shoulders as it lifts one thick leg. |
| 11 | Ice Gigas | A muscular pale-blue giant with pointed ears, oversized fists and a grimacing face. Purple bands cross its bare torso and wrists, with a magenta cloak flaring behind one raised shoulder. |
| 12 | Fire Gigas | A muscular orange-red giant with pointed ears, clenched fists and bared teeth. Purple bands and a flaring purple cloak frame its broad bare torso and bent legs. |
| 13 | Sahagin | A hunched teal fishlike creature with forward-reaching, webbed claws and a bent tail. Pale spines fan out along its head and back above a yellow eye and a long snout. |
| 14 | Sahagin Chief | A hunched red fishlike creature with reaching claws, a long snout and a bent tail. Salmon-colored spines fan out along the head and back above a pale eye. |
| 15 | Sahagin Prince | A hunched yellow-green fishlike creature with an open snout, reaching claws and a bent tail. Cream spines fan out behind a bright eye. |
| 16 | Pirate | A tan, crouching swordsman with a green cap, a dark cloth over his lower face and a loose green coat. One boot is braced behind him as he holds a curved silver cutlass forward. |
| 17 | Buccaneer | A crouching swordsman with a blue cap, a dark cloth over his lower face, a blue coat and blue boots. His bare forearms brace a drawn silver cutlass with a curved tip. |
| 18 | Shark | A blue shark with a tall triangular dorsal fin, a pointed tail and swept side fins. Pale gill marks and a lighter underside frame an open jaw lined with triangular teeth. |
| 19 | White Shark | A turquoise shark with a swept tail, a tall dorsal fin and a light green flank. Its white head and underside frame an open mouth with rows of sharp white teeth. |
| 20 | Bigeyes | Two unequal, cream-colored eyeballs protrude from a round orange tangle. Their small dark pupils look forward, and long thin orange tendrils trail from the body. |
| 21 | Deepeyes | Two unequal mint-green eyeballs protrude from a dark blue tangle. A green pupil shows in the larger eye, and thin blue tendrils dangle from the round body. |
| 22 | Skeleton | A pale skull with deep eye sockets sits above a narrow rib cage and spread bony limbs. The figure crouches with a long, pale blade raised horizontally overhead. Green details show near its feet. |
| 23 | Bloodbones | A pink-tinged skeleton with dark eye sockets and exposed ribs crouches with its legs spread. It grips a long, pale sword above its skull. Red accents mark its feet and joints. |
| 24 | Gigas Worm | A red and purple segmented worm curls up with its huge circular mouth open. Long ivory fangs ring the dark throat. Tubular protrusions and hooked ends fan around the head and base. |
| 25 | Crawler | A dark green and blue segmented creature curls up beneath a huge circular mouth. Long yellow-white fangs point inward. Green and blue protrusions curl around its flared head and base. |
| 26 | Hyenadon | A lean blue hound bounds with long legs gathered below it. Pointed ears and orange eyes stand out on its lowered head. Orange markings cross its shoulders and its thin tail curls back over its body. |
| 27 | Hellhound | A lean magenta hound bounds with gathered legs, sharp ears and a pointed muzzle. Gold markings cross its shoulders and head. Its long tail curls loosely over its back. |
| 28 | Ogre | A broad purple humanoid with a heavy jaw, a scowl and thick arms. It wears gold-edged straps and tall gold boots, and grips a large knobbly brown club across its waist. |
| 29 | Ogre Chief | A broad green humanoid with a heavy jaw, a scowl and thick arms. Blue straps and boots frame its bulky torso. It grips a large knobbly brown club across its waist. |
| 30 | Ogre Mage | A broad blue humanoid with a heavy jaw, a scowl and thick arms. Brown straps, wristbands and boots frame its bulky torso. It grips a large knobbly reddish club across its waist. |
| 31 | Cobra | A thick magenta snake with orange markings coils beneath a raised head and curved neck. A yellow eye shows above its dark open mouth and red mouth lining. |
| 32 | Anaconda | A thick green snake flecked with violet coils beneath its raised neck. Its yellow eye and open red mouth face to the side. The long body curls back under the head. |
| 33 | Sea Snake | A long blue and lavender snake twists into three overlapping coils. Its small red eye and open purple mouth face outward from the raised head. |
| 34 | Scorpion | A low red-orange scorpion with large pincers, a dark segmented body and multiple green legs. Its thick tail arcs high over its back and ends in a hooked stinger. |
| 35 | Sea Scorpion | A low dark-blue scorpion with large pincers and pale cyan joints on its legs. Its segmented tail arches overhead and bends into a hooked stinger. |
| 36 | Minotaur | A bulky magenta bull-headed humanoid with a broad muzzle, curved gold horns and clenched fists. A blue strap crosses its bare chest. Its thin tail curls behind widely planted hooves. |
| 37 | Minotaur Zombie | A heavy green and teal bull-headed humanoid with mottled skin, red horn tips and a visible red mouth. It raises its fists beside its exposed chest, its thin tail curled behind reddish hooves. |
| 38 | Troll | A tall green humanoid with long, widely braced legs and huge forearms lifted beneath its face. Its gaping red mouth, exposed teeth and purple spines and shoulder tufts stand out against the green body. |
| 39 | Sea Troll | A tall blue humanoid with long, spread legs and huge forearms gathered beneath its face. A red mouth and white teeth show below pale hair and ragged pale shoulder tufts. |
| 40 | Shadow | A floating, tattered blue hooded cloak curls around a dark, largely concealed face with a red glint. A raised hand or sleeve holds a small glowing blue cluster, and the cloak tapers into long pointed ends. |
| 41 | Wraith | An icy-blue hooded cloak floats above pointed tatters. A yellow glare shows in the hollow hood, and a raised sleeve presents a pale blue and yellow cluster. |
| 42 | Specter | A lime-green hooded cloak floats above ragged points. A luminous green face peers from the shadow of the hood, and a raised sleeve holds a small green cluster. |
| 43 | Ghost | A pale gray-blue cloak and pointed hood float around a dark face with red and blue highlights. A raised sleeve presents a blue cluster. The hem hangs in sharp tatters. |
| 44 | Zombie | A thin, hunched humanoid with green flesh, red eyes and a sunken face. It shambles with both arms bent and raised. A dark green coat hangs in long strips over reddish-brown legs. |
| 45 | Ghoul | A gaunt gray humanoid with red eyes and hollow cheeks, reaching with both hands. A blue-violet coat with pale edges trails in strips around slender legs. |
| 46 | Ghast | A thin blue-skinned humanoid with a red glare and arms raised to reach. Its torn mustard coat flares in strips over reddish-brown feet. |
| 47 | Wight | A narrow skeletal figure with a red glare, brownish skin and raised hands. A long lime-green coat hangs in ragged strips around dark blue feet. |
| 48 | Purple Worm | A massive purple-blue worm coils around the base of an upright, orange-striped trunk. Its wide round mouth has long pale teeth and a dark violet throat. Two pale feelers jut into the air behind its head. |
| 49 | Sand Worm | A sand-colored, ringed worm coils at the base and raises an enormous dark mouth. Red teeth line the opening and red feelers trail behind the head. |
| 50 | Lava Worm | A heavy green, ringed worm coils around its own upright trunk. Its open mouth has a bright red throat and long white fangs, with pale feelers extending from behind the head. |
| 51 | Evil Eye | A single huge pale-violet eye sits inside a wrinkled, sandy oval body. Its small reddish pupil looks to one side. Orange teeth or bars line the narrow underside, and violet vapor curls around the body. |
| 52 | Death Eye | A single huge orange eye sits in a bright green, wrinkled oval. A dark pupil looks to one side. Gold teeth or bars line the underside, and blue vapor curls up around it. |
| 53 | Medusa | A pale humanoid with a hunched, partly concealed body and a mass of red and magenta snakes radiating from her head. Yellow eyes glint among the snakes. Her bent arms frame the draped pink torso. |
| 54 | Earth Medusa | A hunched green and violet humanoid with a dense mass of dark green snakes radiating from her head. Small highlights pick out the eyes. A bent green arm rests in front of her draped body. |
| 55 | Weretiger | A squat, broad-shouldered golden tiger creature with a striped head, red eyes and a huge open mouth. Long white fangs frame its red tongue. Thick forelegs end in broad paws. |
| 56 | Rakshasa | A squat jade-green tiger creature with dark facial stripes, bright red eyes and a roaring mouth. Pale fangs surround its red tongue, and broad paws support its heavy forequarters. |
| 57 | Ankheg | A long armored insect with a red segmented back, many gray-green clawed legs and a raised tapering tail. Green mandibles frame the broad red head at the front. |
| 58 | Remorazz | A long green segmented insect with many blue clawed legs and blue spines along its back. Its narrow tail points upward, and hooked violet claws frame the larger pale-green head. |
| 59 | Lesser Tiger | A golden-orange cat with dark stripes, a curled tail and sturdy paws. It lowers its head, narrows its eyes and bares two long white saber fangs. |
| 60 | Sabertooth | A stocky blue cat with violet stripes, a long curled tail and broad paws. Its eyes glare from a lowered face above two long white saber fangs. |
| 61 | Vampire | A pale, sharp-featured figure with violet hair, a high-collared blue cloak and dark trousers. He leans forward and holds the cloak near his face, its long hem flowing behind him. |
| 62 | Vampire Lord | A pale, angular-faced figure with swept blue hair and a high-collared crimson cloak. He crouches behind one raised arm, the cloak spread behind his dark clothes and boots. |
| 63 | Gargoyle | A crouched blue creature with a horned head, red eyes and a toothy snarl. Large bat-like wings arch over its shoulders. Long arms reach forward with red claws, above bent clawed legs. |
| 64 | Horned Devil | A crouched orange-red demon with pointed horns, a violet face and bright eyes. Great membranous wings arch above its shoulders. Long hands extend forward with blue-violet claws. |
| 65 | Earth Elemental | A tan upper body with long red hair, sharp features and two reaching arms. Below the waist, it fans into curled green shapes like leaves or tendrils. Bright green arcs frame its hands. |
| 66 | Fire Elemental | A red-skinned upper body with swept blue hair and sharp features rises out of yellow and orange flames. Two long arms spread beside it, with fire ribbons curling around the hands and torso. |
| 67 | White Dragon | A crouched blue-white dragon with a long coiled tail, a horned snout and bright eyes. Violet bat wings arch over its back, yellow spines rise behind it, and its bent limbs end in claws. |
| 68 | Red Dragon | A crouched scarlet and pink dragon with a long coiled tail, a horned head and an open jaw. Wing membranes flare above its back, and orange spines and claws catch the light. |
| 69 | Dragon Zombie | A gaunt green-gray dragon with a long coiled tail, red eyes and an exposed, bony head. Ragged dark-wing membranes, red ribs and pale claws give the body a skeletal look. |
| 70 | Green Slime | A bright green gelatinous cap hangs in soft drips from a wide dome. A thinner strand joins the top to a small lower lobe with two white eyes and a tiny pointed drip beneath. |
| 71 | Gray Ooze | An electric-blue, dome-shaped mass droops in wet strands. A hanging lower lobe has two pale eyes and a small red mouth, with a thin blue drip at the bottom. |
| 72 | Ochre Jelly | An orange-red jelly hangs from a rounded cap with thick drips. The lower lobe shows yellow eyes and a dark mouth, and a single red drop trails underneath. |
| 73 | Black Flan | A dark violet-gray jelly has a broad cap that trails into long drips. On the bulb below, two light-blue eyes and a small red mouth stand out. |
| 74 | Black Widow | A large cobalt spider with an oval, patterned abdomen and eight bent, jointed legs. Small orange eyes or markings sit at the front above pale pointed mouthparts. |
| 75 | Tarantula | A large green and yellow spider with an oval patterned abdomen and eight black-edged, bent legs. Magenta eyes face forward above pale pointed mouthparts. |
| 76 | Manticore | A yellow beast with a curled scorpion-like tail, broad brown bat wings with pale tips and a red-framed, snarling face. A clawed forepaw extends below the wings. |
| 77 | Sphinx | A gold-bodied beast with a violet mane around a pale face. Bright green bat-like wings frame its body and a curved green tail rises behind them. A clawed forepaw hangs below. |
| 78 | Baretta | A low red reptilian beast with a heavy spined shell and four stout legs. Its lowered head has a dark eye and a toothy jaw. Lips, toes and shell spikes are tipped with pale highlights. |
| 79 | Desert Baretta | A low olive-green armored beast with pink-white shell spikes and stout clawed feet. Its large lowered head shows a sharp eye and teeth below the broad plates of its back. |
| 80 | Mummy | A stooping humanoid with olive and gray wrappings, a red glare and elongated arms. Purple strips hang from its waist and wrists, and its heavy, wrapped legs are spread apart. |
| 81 | King Mummy | A stooping blue-wrapped humanoid with orange eyes, thick legs and long arms. Pale strips cross its chest and waist and hang downward in ragged ends. |
| 82 | Cockatrice | A small blue and white birdlike creature with raised feathered wings, a narrow pointed head, orange talons and a hooked, dark-edged tail. Its legs and wings spread as it takes flight. |
| 83 | Pyrolisk | A small red and white birdlike creature with raised cream wings edged in scarlet. A narrow red head points forward, and orange talons and a hooked tail trail beneath. |
| 84 | Allosaurus | A tall red dinosaur with an open, tooth-filled jaw, tiny bent forearms and strong hind legs. Its long thick tail curves up behind it, opposite its raised head. |
| 85 | Piranha | A green fish with an enormous red eye, a blunt snout and visible white teeth. Red and turquoise crests rise along its upper body, which tapers into a curved tail with a turquoise fin. |
| 86 | Red Piranha | A reddish-orange fish with a large green eye, a blunt snout and white teeth. Green and yellow fins rise along its back, and its curved tail ends in a split golden fin. |
| 87 | Crocodile | A vivid green crocodile with a long tapered jaw, four clawed feet and a thick scaly tail curled up behind it. Magenta markings stripe its armored back. |
| 88 | White Croc | A pale blue-white crocodile with beige plates down its back, a long low muzzle and a small red eye. Four clawed legs flank the body, and its long tail curves in a hook. |
| 89 | Ochu | A mostly green plant creature with a huge triangular mouth full of pale fangs. Broad magenta petals ring the mouth above dark roots. Two long tendrils curl up, one ending in a small pink tip. |
| 90 | Neochu | A red-orange plant creature with a wide black maw lined with gold fangs. Green petals and yellow roots flare beneath it. Two raised tendrils curl above, one ending in a red headlike tip. |
| 91 | Hydra | Several green, long-necked reptile heads and open jaws coil around a dark ridged trunk. Red crests and little red eyes mark the snarling heads. The narrow lower bodies tangle together. |
| 92 | Fire Hydra | Several orange-red reptile necks and toothed heads coil around a brown striped trunk. Blue spines and crests tip the twisted heads and lower coils. |
| 93 | Guardian | A squat blue-gray mechanical walker with a glowing orange circle in its round chest. Thin jointed arms end in pale claws, two struts angle behind its head, and broad feet brace underneath. |
| 94 | Water Elemental | A tapered turquoise and white vortex with a broad dark opening at the top. Striped spirals taper to a curling point, and pale droplets scatter around its edge. |
| 95 | Air Elemental | A tapered lilac and white vortex with a dark open center and striped spiral sides. Fine pale fragments float around it, and its narrow lower end curls off to the side. |
| 96 | Water Naga | A pale face with an orange forehead mark and long teal tendrils rises from a coiled blue serpent body. Hornlike points frame the head. One raised arm and the thick tail curl above the broad base coil. |
| 97 | Spirit Naga | A pale, masklike face with hornlike points and bronze tendrils sits above a coiled slate-blue serpent body. One arm lifts beside the face, and the thick tail curls into a broad dark coil below. |
| 98 | Chimera | A golden lionlike body with clawed legs carries multiple goatlike and feline heads beneath red wings. A long red serpent tail loops under the body and ends in a separate yellow-headed jaw. |
| 99 | Rhyos | A dark teal and pale-green beast carries multiple feline and horned heads beneath blue wings. A blue serpent tail loops below its clawed feet and ends in a separate light-colored head. |
| 100 | Piscodemon | A hunched humanoid with an orange, many-parted head in a pale robe with brown trim. Long gray tentacles protrude where the mouth would be, a dark cloak frames the shoulders, and one hand holds a staff. |
| 101 | Mindflayer | A hunched violet-robed humanoid with a long pale tentacled face. Broad dark shoulders frame its robed body and one hand holds a crooked blue and violet staff. |
| 102 | Green Dragon | A green dragon crouches low with an elongated red-eyed head and clawed limbs. White-and-gold wing membranes arch high on either side, and its narrow tail curves over its back. |
| 103 | Blue Dragon | A bright blue dragon crouches with a low red-eyed snout and small visible claws. Blue-white wings curve over its body, and a long thin tail arcs back over the wings. |
| 104 | Astos | A crouched, broad-shouldered green humanoid with a skeletal gray face, red eyes and pointed ears. Spines frame the shoulders, bright tassels trail behind the head, and long arms end in sharp red claws. |
| 105 | Crazy Horse | An orange rearing horse with a creamy mane, a single green horn, a raised chest and bent forelegs. Its long tail trails behind with a pale curl and green tip. |
| 106 | Nightmare | A white and lavender rearing horse with a purple mane and a single narrow blue horn. Its forelegs lift high, its blue hooves extend below, and its purple tail curls into a tight spiral. |
| 107 | Lich | A pale skull and rib cage rise above a mass of torn purple robes. Crownlike points and red streamers frame the skull. Bony hands reach outward, and bright yellow-green rings spiral around the lower body. |
| 108 | Kraken | A large purple tentacled figure with a flared head, green facial accents and curling arms. Long violet tentacles hang, coil and loop around the body. A streak of yellow runs down the curled central limb. |
| 109 | Tiamat | A mass of teal and green dragon necks and horned heads twists around a vivid pink-and-teal body. Eyes and teeth jut out in several directions. Spines, dark wing membranes and coiled tails fill the edges. |
| 110 | Chaos | A huge gold-armored demon with horns, sharp claws and heavy bent legs. Leathery green-gold wings span above its shoulders. Dark joints and violet knee and waist ornaments break up the metallic body. |
| 111 | Wyvern | A blue-green flying reptile with elongated jaws, hooked feet and a sinuous curved tail. Tall membranous wings angle upward, and a red tongue projects below the small head. |
| 112 | Wyrm | An orange-red winged reptile with a curved tail, hooked feet and a long, narrow head. Black-and-orange wing membranes rise above its body, and a violet tongue hangs from the jaw. |
| 113 | Tyrannosaur | A tall teal dinosaur with a long curved tail, large hind legs and tiny bent arms. Its raised jaw is open, showing pale teeth and a bright orange mouth. |
| 114 | Soldier | A squat purple-gray mechanical walker with a glowing red circle in its chest. Two bent jointed arms end in clawlike tips, and dark struts angle behind a narrow head with a red eye slit. |
| 115 | Garland | A broad silver-armored knight with a horned helmet, thin dark face slit and gold accents on his massive boots. A layered violet cape flares behind him as he braces a weapon across his front. |
| 116 | Clay Golem | A huge brick-red figure with a small square head, blocky torso and thick, bent limbs. One large, four-fingered hand opens toward the viewer while the other hangs in a fist. |
| 117 | Stone Golem | A huge gray-green figure with a square head, slablike chest and thick, braced limbs. One enormous hand is raised with spread fingers, the other hangs beside its torso. |
| 118 | Iron Golem | A massive blue metallic figure with a broad torso, tiny square head and thick segmented limbs. One hand is raised and spread, the other hangs beside its heavy legs. |
| 119 | Black Knight | A black and silver armored swordsman with a pointed helmet and heavy blue-black cape. He lunges with one knee bent and thrusts a long silver sword diagonally up, its guard marked in gold. |
| 120 | Death Knight | A dark bronze and brown armored swordsman with a pointed helmet and black cape. One leg is stretched into a lunge. A raised hand holds a long violet-edged sword with a gold guard. |
| 121 | Dark Wizard | A broad blue and violet armored figure behind a flat, horned headpiece. Its pale face has small glowing accents. Wide shoulders, angular gloves and braced feet fill out the dark robes and armor. |
| 122 | Dark Fighter | A broad teal and bronze armored figure with a wide, horned headpiece and a pale face. Thick shoulder plates and angular gauntlets frame a crouched stance with bronze legs and muted green boots. |
| 123 | Warmech | A red and dark-gray mechanical walker on two long bent legs. Two large rounded housings jut from its compact body, and a gold-framed circular part with a green center protrudes at the rear. Segmented tubing and pale highlights edge the armor. |
| 124 | Marilith | A many-armed figure with a long coiled purple snake body. A huge spray of pointed gold hair surrounds the pale face and red-pink torso. Curved silver blades radiate around her outstretched arms, and the coiled tail rises behind them. |

## Locke's South Figaro costume encounters

Native scripts `sc_b_0067` and `sc_b_0071` stage unnamed abilities
5000–5009 for the costume animations. Their original effect assets
2000–2009 provide the movement and pose tracks. The shared battle action
speech reads each such action as it initializes in a ready FFVI battle
with visual descriptions enabled. The separate description speaks before
or after its adjacent native dialogue as the respective producers run.
The outcome-only cues on the later costume comments have been removed.

| Ability IDs | Confirmed visual action |
| --- | --- |
| 5000, 5002, 5006 | Locke leaps toward the opponent. |
| 5001, 5003, 5007 | He raises his hands and turns through victory poses. |
| 5004, 5008 | He reappears beside the opponent and turns through the poses. |
| 5005, 5009 | He jumps back and settles into his stance. |

The real replay log showed a bare actor name in each of the three
animation actions. A cue attached to the ensuing dialogue could only
describe that single page. The action fixture covers all ten exact
identities, the three successive movements and surrounding native
dialogue. The copied reaction tracks and their extraction record remain
in the local workspace's `tools/ff6-south-figaro-review-20261214` archive.

## South Figaro password and Celes scenes

Twenty-nine cues use exact field animation commands and their native
actor ownership. The correct-password branch describes the boy moving
toward the wall, the tile animation that opens the passage, and the boy
stepping back. The wrong-password branch describes the fade revealing
Locke in the street in his own clothes. These cues follow the player's
answer.

The first Celes scene describes Locke at the cell, the two soldiers'
movement and gestures, and the prisoner lowering her head, looking away
and falling. The rescue adds Locke's approach, Celes slumping and
walking, their expressions and gestures, and their departure together.
The source verification matches every command and its actor to the
native script. The offline scene consumer checks the corresponding
producer and visibility. Gameplay audio remains a separate check.

In South Figaro Cave, the last approach starts two visible camera shakes
before Locke walks toward the sound. The first two cave triggers play sound
effects and contain no visual movement. The machine first appears in battle.
The ready battle reader uses its visible sprite to describe its treads,
toothed wheel and drill assembly. This description omits the enemy's name.
