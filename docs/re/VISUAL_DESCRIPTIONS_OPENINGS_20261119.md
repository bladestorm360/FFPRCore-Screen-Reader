# Opening and prologue visual actions

## December 2 FFV Ronka chamber, escape and meteorite farewell

The later FFV log records Bartz's warning at 830166.953, Galuf naming
Exdeath at 830217.187, and Exdeath speaking at 830240.218. Between those
lines the Earth Crystal breaks, the fragments are revealed in colored
light, the camera circles over the world map, and magic gathers in the
chamber. Exdeath then appears at the far end. Exact visible movement,
particle, and sprite commands anchor those descriptions.

The complete native cutscene audit follows `sc_e_0075` through
`sc_e_0075_12` to the return of field control. It adds 23 descriptions in
12 languages, including the king advancing and stirring, Exdeath raising
his arms, the fragments circling the group, Bartz being thrown down and
Exdeath vanishing. The king's intervening gestures and collapse precede
his final lines. His daughters reach for him, and his body flickers out.
The native `FlashDown` frames alternate opacity on the fallen sprite.
The escape captions follow the shard lights, explosions in the chamber
and gangway, and electrical flashes through the connecting passage.
The existing exterior explosion cue covers the ruins breaking apart.
The final cues cover Krile following Galuf into the meteorite and the two
moving warp effects before the world map returns. Ordinary dialogue
staging on the airship retains the native speech.

Bindings use the exact title, room, native command, actor and original
draw evidence. The focused replay rejects adjacent commands and covered
shots and verifies each visible action speaks once. The static check
matches the script indices, puppet tracks, official sprite and effect
assets and all supported locales. The offline records are in
`build_check/ff5-ronka-full-scene-20261202`. Gameplay confirmation and
local delivery are pending with the description catalog.

## December 2 FFV Ronka crystal chamber threat

The player's FFV log records the king's threat at 826574.312 and the
girl's first line at 826616.187. The intervening shots now use the
chamber shake, meteor cutaway, the companions scattering on return,
the girl's raised hand, and the king's fall after the lightning strike.

The cue follows instruction 41 in `sc_e_0075` for the chamber shake.
The cutaway on map 596 uses the same actor, asset and visual command as
the opening meteor. The cue waits through the native fade. Back on map
306, the longer `sc_e_0075_2` uses the first visible backward jump at
instruction 190, the casting effect at 291 and the visible fallen king
pose at 317. The girl's name is left to the subsequent dialogue.

The exact command and locale checks cover all five captions. Offline
replay verifies movement, the cutaway fade, the actual casting effect,
and the king's rendered fall. Gameplay confirmation is pending.
Evidence is in `build_check/ff5-ronka-crystal-20261202`.

## December 2 FFV King Tycoon leaves the Ronka chamber

The player's FFV log places the king's taunt at 826326.546 and Lenna's
next line at 826340.250. Both Ronka room layouts, maps 305 and 647, use
the same continuation after the taunt in `sc_e_0074_1`. Lenna jolts to the
side in her Surprise pose. The king takes one step aside and then walks
up the aisle between the stone figures. The party starts to follow.

The caption speaks on the king's longer walk at instruction 65. The
existing motion cue requires the visible king sprite, actor 1 with
field art `mo_ff5_n012_c00`, and a changed position. The former binding
used a ship atlas. Both layouts and all 12 locales pass the corrected check. The offline
replay covers the first step, actual movement, drawing and one caption
per event in both layouts. The caption stays in the Ctrl+M delivery
queue. Evidence is in `build_check/ff5-ronka-tycoon-20261202`.

## December 1 FFV Ronka cannon reveal

The owner’s log identifies Bartz’s “So much for their defenses!” and
Lenna’s following question. The next command shakes the airship scene
on map 601, after the dialogue and pause in `sc_e_0485_1`. The view then
cuts to map 299, where actor 3 plays the cannon’s rising animation in
`sc_e_0485_2`. The installed frame sequence moves the steel-gray cannon
and its orange details into view from beneath the fortress. A later cut
returns to the deck before Galuf’s line.

One cue describes the deck shaking. The second cue waits for the rising
sprite to be visible. The installed command and art checks cover both
shots, and the scene replay covers event timing, visibility and
one announcement per native occurrence. Both captions have all 12 locales.
The captions are queued with Ctrl+M and await gameplay confirmation.
Evidence is in `build_check/ff5-ronka-scene-20261201`.

## December 1 FFV Catapult and Gohn scenes

Catapult Living Quarters describes Bartz's two-handed push, the frog
jumping from the urn, the open book on the floor, and the passage that
opens when the final switch is pulled. The switch pose belongs to the
confirmed push branch. The urn uses the actual frog animation, followed
by the placed open-book sprite. The pull waits for the native tile-region
frame to change. Choosing No and leaving the wall unchanged produces no
description.

Gohn introduces the blue-and-gold older man when he first becomes visible
in `sc_e_0365`. The other three sightings use their actual placement or
Show command. The description leaves the man's identity for the dialogue.
The exterior destruction cutaway describes the grassy hillside and
exposed rock during the camera shake. The alternate shot describes the
airship deck. After the change back to the world map, the Ronka cue
describes the sand in the hollow where the town stood. The map's Ctrl+M
overview separately uses the current visual state of that basin.

The Adamantite upgrade describes Cid and Mid hurrying between the pipes
and gears before Bartz wakes. The cue uses Cid’s first full visible crossing
in map 298, `sc_e_0071_1`, at command 72. The replay verifies that the earlier
staging commands and the next dialogue scene produce no repeat.

The new rows use existing scene producers. A sprite staged with SetPos
requires displacement and a visible matching sprite in the same native
event. The bounded observation keeps the actor lookup on the owner thread.
The replay checks both destruction branches, actual switch and sprite
changes, fade suppression, and one cue per native occurrence. A separate
check matches eleven command placements to the installed data and verifies
all ten captions in the twelve game locales. Reports are in
`build_check/ff5-gohn-catapult-scenes-20261201`. Playback in the game will
be verified with the map-description release.

## December 1 FFV Lix childhood memory

The current FFV log identifies the scholar conversation in Lix by its
opening line and records the subsequent children's dialogue. Lix map 130
uses `sc_e_0057_1` after a fade. It hides the adult party and places child
Bartz as actor 22. The installed grass path and blue roof line up with the
child's route and roof position. The tint changes from red to dark blue as
the script advances, before the child looks around and raises both hands.

The descriptions observe the existing Show, Move and CueAnim producers at
instructions 74, 80 and 106. The first requires the visible child sprite.
The jump also requires actual displacement. The last checks the visible
raised-hands pose. The callbacks carry the scene generation and discard
observations when the scene, map or setting changes. All three use the
normal noninterrupting speech queue and have 12 locale entries.

## December 1 FFV Crescent quake and ship sinking

The local FFV log has the harbor dialogue and Bartz's warning in both
sequences. Those scenes had no visual cue in the production registry.
The waterfront cue uses map 123, main script `sc_e_0055`, instruction
10. `External.Misc.Shake` at FFV RVA `0xA43390` calls `Shaker.Play`
at `0x3D4CB0` before returning its control result. The mod copies the
exact instruction and ready event identity before the native call. It
queues speech after the call, subject to the same fade, event and
Visual descriptions controls as other scene cues. The pair of shake
commands belongs to one harbor scene. The six-second ambient repeat
uses a distinct timer script and stays quiet.

The sinking scene transfers to world map 1. Its continuation
`sc_e_0363_1` starts shaking behind a fade and stages water effect actor
458 at instruction 55. The installed `ef_ff4_m_007` prefab has six
particle systems, including four emitting splash and ripple systems
with zero start delay. The shot uses a 0.7-second reveal. The existing
particle observer checks visible emission after the fade, bounded to
two seconds and the current event generation. It observes at most six
emitters per frame on this asset. Each cue uses the game's 12 locales.

The focused scene replay, dialogue appearance suite and all 142 source
bindings passed. The build verified 73 resources and 9,338 native names.
The smoke host resolved 47 exports. Defender reported no threats on 22
scanned files. The signing store had no certificate, and Windows denied
the exclusion query. The scanned FFV candidate SHA-256 is
`040522bdf4ff48f03bdd19d8c967fcff6ffda90988d1dc99d73762c5812fe116`.
The guarded installer found FFV running. Installation and audible
confirmation are pending. Receipts are in `build_check/crescent-quake-20261201/`.

## November 29 FFV Fire Crystal and Karnak playback

The owner confirmed the duct panels and both floor breaks in the FFV log.
The four lines occur at 574340.546, 574343.218, 574369.031 and 574373.093.
The last werewolf page plays at 574375.578. The crystal and werewolf cues
are absent before the next map transition at 574394.093. The castle escape
log likewise has a separate exterior event before the shard scene and has
no blast description. These observations describe the public V1.1 build.

The chamber and castle use short puppet tracks. A deferred renderer
observer tied to one slot can lose its actor before a delayed emitter
begins. The revised PlayAnim and SetPos hooks capture the exact first
instruction before the native call. These five reviewed on-camera actions
use their native start or placement as evidence. Particle starts require
the native playing flag and a populated emitter array. The scheduled cue
holds only the event identity and its registry entry. A different event,
script or map, an obscuring fade, or disabled descriptions prevents speech.

| Visible beat | Native source and onset |
| --- | --- |
| Fire-Powered Ship engine blasts | Map 271, `sc_e_0046_1`, actor 42, instruction 172. The explosion emitter in `ef_ff4_e_003` starts at 0.40 seconds. |
| Flames rise from the chamber floor | Map 104, `sc_e_0047`, actor 105, instruction 643. The already playing flame moves into the shot on completion of SetPos. |
| Fire Crystal flashes and scatters shards | Map 104, same script, actor 75, instruction 877. The first shatter flash in `ef_ff5_e_004` starts at 0.94 seconds. Its later shard effects stay part of the same line. |
| The werewolf flickers in red light | Map 104, same script, actor 100, instruction 888. The revealed actor's native `Flash3` clip starts with an opaque pose and changes alpha at 0.20 seconds. |
| Karnak Castle's exterior explodes | Map 1, `sc_e_0048_2`, actor 320, instruction 43. The camera has already completed its opening fade. The first explosion emitter starts at 0.40 seconds. Later bursts belong to the same shot. |

The displaced flame, shatter, flicker and castle timings follow the
installed assets at simulation speed 1. The script replay covers the four
field scripts at 30, 60 and 144 Hz. It verifies the scene and dialogue order
and checks all 140 registered bindings against the twelve-language catalogs.
The source-only receipts and external native asset evidence are indexed
under `build_check/ff5-fire-chests-20261129` and
`../tools/ff5_fire_crystal_20261129`. Audible confirmation of these revised
cues remains open.

The combined build passed the native scene and dialogue presentation
fixtures, the chest and Karnak guide checks, and 2,959 ship route legs.
The isolated smoke verified all 47 exports and Defender reported no
threats across the 22 exact local files. The scanner's exclusion query was
protected. The FFV installer verified 22 installed hashes and 23 protected
states. Installed DLL SHA-256 is
`988dbf7682ad6f260e717335e354e910cd62866a66d23f409b1080d301cb438d`.

## November 27 FFV field timing and repeatable replay

The owner's FFV log identified omissions both before and after Liquid Flame
and around four dialogue anchors in the Fire Crystal chamber. The previous
boss inventory examined encounter scripts and did not cover the adjoining
field events. The field cue table also lacked bindings for these scenes'
relocated effects and requested tile poses. The Fire-Powered Ship aftermath
had one registered engine-burst cue. Its fixed 16-frame observation window
can end before some of the installed blast emitters start at 0.40 seconds.
The red screen tint is a separate field color filter. Native loading fades
still block scene cue observation.

| Script | Presentation order covered |
| --- | --- |
| `sc_e_0046`, map 271 | The red-lit mist draws before page 03. After dismissal, the staged flames first appear and then visibly move across the chamber before formation 445. |
| `sc_e_0046_1`, map 271 | The return fade precedes the engine blast request. Actor 42's effect can report its first visible particle during a bounded 0.48-second window. The queen's actual down sprite draws before page 04. |
| `sc_e_0047`, map 104 | After page 11, the right and left duct regions change and the werewolf raises both arms. Fire spreads between pages 12 and 13. Two floor changes fall between pages 13 and 16. After page 16, the crystal shatters and the werewolf flickers in red light before the map transfer. |

Scene effect narration keeps the exact map, script, actor and instruction
as its identity. Show and SetPos use the first visible live particle. Move
also requires displacement from the sampled origin, and sprite cues
require the intended art and pose. The werewolf cue observes his drawn
pose blink away during the native two-frame `Flash3` alpha cycle. Tile
regions use the native change in
applied animation frame at verified on-camera cutscene positions. The
observer keeps native objects on the owner thread and holds only the
cue, event generation, puppet slot and copied position between frames.
A new scene, loading transition, or settings change cancels the observation.
The localized line is queued once per authored cue in each scene instance.

The script replay reads the local extraction. It walks the main track,
call stack, parallel puppets, explicit waits, dialogue dismissal and
transition boundaries. A branch requires a supplied condition outcome.
Use a supplied duration for native-controlled movement or fades when
their completion affects a scenario. Interpret times as modeled script
clock values. Actual presentation still needs the native draw or state
change observed by the mod. A visual command marked for review is an
audit candidate, and repeated steps in one visual beat can share a cue.

Run `python -B tools/replay_animation_timing.py ../tools/mapdump --verify-bindings`
to check the registered instruction, puppet and locale links in all six
games. Run `python -B tools/replay_animation_timing.py ../tools/mapdump --verify-ff5-fire-scenes`
to check these three scenes at 30, 60 and 144 Hz, with different ready and
dialogue timings. The current audit found 140 structurally valid bindings.
All 13 field cues in these three sequences are reachable in all three
scenarios. The production-detour fixtures separately check late drawing,
an opaque fade, scene retirement, actual movement, and a tile command that
leaves the frame unchanged. The game log confirms the already installed
Liquid Flame form speech. Natural-play confirmation of the new cues remains
pending. [Delivery evidence](../SECURITY_AND_DISTRIBUTION.md#november-27-ffv-scene-timing-and-magnet)

## Next audit after usage resets

The November 25 owner report records no major-scene narration heard in
FFIV. Audible gameplay playback remains unestablished across FFI–FFVI.
The original inventory of 6,110 distinct field script groups establishes
what was indexed. Only 65 groups had an authored cue verified offline.
Use that inventory and the later scene reviews as starting evidence.
The owner deferred the audit until usage resets and resumes this work.

Freeze a campaign-scale checklist for each of the six games from opening
through ending. Include major field and battle sequences, significant
alternate branches, and continuations across dialogue, battles and map
changes. Give FFV and FFVI room for their larger scene inventories.
For each major sequence, recover the animation, visible action and its
timing from the installed game data. Record the order relative to native
dialogue, fades and transitions. Author concise descriptions for visual
beats the game leaves unspoken, with one cue for repeated animation that
conveys the same action.

Verify as much as possible offline through the actual mod cue and speech
producers. Use installed script and asset evidence and representative
replays of native timing, visibility, state changes and speech order.
Check that dialogue queues behind an automatic description. For every
checklist entry, record the recovered visuals and timing, the resulting
cue or reason native presentation covers it, and the specific evidence
and limits. Keep major sequences with unresolved evidence visible and
resolve them as far as the available offline sources allow. Finish at
the end of the frozen major-sequence checklist. Gameplay playback and
another owner playthrough are outside the completion criteria.

## November 24 King of Baron apparition

The FFIV log shows the king's first line on map 21 before Cecil speaks.
In `sc_e_0108`, the yellow-green and white chamber flashes follow that
line. The script moves the king to his visible position and plays Flash
on actor 6 at instruction 69. The exact cue waits for the drawn red-robed
sprite and queues before the next native page. All twelve locales have
the description. [Manual speaker evidence](VISUAL_DESCRIPTIONS_20261119.md#november-24-i-during-a-visible-conversation).

## November 23 Giant of Babil aftermath

The owner's FFIV journal reaches the post-CPU exchanges after the reloaded
session. The descriptions preference still defaults to On. The installed
catalog did not contain any cues for either the post-battle dialogue or the
exterior destruction. The original audit recorded both as evidence
exceptions even though it identified staged explosions and the Giant's
placed art. That left a major story sequence without narration.

The CPU victory continues on map 249 in `sc_e_0072_1`. Its authored
page boundaries follow the explosions and white flash, Golbez's arrival,
FuSoYa approaching him and casting, the party gathering, the departure,
the renewed shaking and Kain's arrival. Descriptions use the actual
field interpreter's script, the current map and the first page of each
exact window. The event action may still name the original fight script.
The text enters the same queued utterance just before the native dialogue.

The silent exterior uses map 1, `sc_e_0072_2`, actor 1107 and its first
animation at instruction 180. That bound observation waits for visible
particles in the current event. The Lunar Whale dialogue then describes
the rescued party facing Kain and his first head-lowering gesture on
map 161 in `sc_e_0072_3`. All twelve game languages have cue text.

## November 24 FFIV narration follow-up

The original audit authored seven FFIV field cues, including the Red Wings
deck exchange and explosions around the Giant. Later follow-ups added
cues for the Giant's awakening and destruction and the Elemental Lords'
disappearances. The source anchors were established offline.
A review of the current game log and five rotated parts found no matches
for 44 existing English FFIV field cues. Some sequences predate their
updates or did not occur in this log window. The installed FFIV settings
have no override for the default-on Visual descriptions setting.

The shared effect reader now also accepts FFIV's exact native field
color-filter commands. The Baron chamber flashes, the red wash as the
Giant awakens, and the cyan and dark/light pulses when using the Lunar
Whale crystal follow the native command on its first clock. The stable
event, map and script checks still apply. A loading fade can obscure a
command. These cues avoid depending on a sprite or particle draw. The
Baron's separately authored appearance follows the king sprite, and
both ordinary spaceflight scripts gain a description for the light
streaks. The new cues use the same queue as dialogue in all 12 locales.
The earlier dialogue I-key fix is included in this FFIV delivery.

Audible behavior awaits gameplay confirmation. Both cabin crystals
provide a repeatable entry point for checking the description after
installation.

## November 23 major-scene re-audit

The owner reopened the major story scene scope for all six games. The
first checkpoint is the paired FFIV Giant aftermath and return-to-Moon
fix, with the enemy-target I repair and focused local delivery. The wider review
works from the prior frozen script inventory and the six Storyline paths.
It follows a fixed list of openings, story turns, boss aftermaths, silent
handoffs and endings that will carry a scene-by-scene decision. Each major
visual beat needs a reachable cue, a specific native line that supplies the
same information, or a named presentation blocker. Repeating a routine
animation does not open another review item. The active inventory ends
when every selected scene has that evidence and the authored cues pass
their offline checks and delivery. The earlier script-count reconciliation
alone is insufficient evidence that a scene was adequately described.

The frozen scope has 82 sequences and 1,350 field script bodies from the
prior corpus, including the direct Phantom Train, Solitary Island and
Falcon continuations. The review follows the visual beats across each sequence.
The local manifest is `../tools/major_scene_recheck_20261123/fixed-episode-manifest.json`
with SHA-256 `961061054ae051fbcefb95dab858e6d68ec2e91dbadebdf3224c99b337a8f98d`.
The companion index retains exact active script aliases, native page and
transition keys, actor placements and the current cue matches. A branch
with only a map transfer follows its destination's review.
The FFVI roots `0319`, `0610`, `0653` and `0999` outside the retained field
inventory are a short opener, state turns, a native conversation and a
script handoff. They have no independent major visual. Roots `0081`,
`0260`, `0321` and `0324` have no matching field body in this corpus.

| Game | Story sequences in the repeat review |
| --- | --- |
| FF1 | Opening and Cornelia, Garland's defeat and Sarah's rescue, bridge prologue, Bikke's surrender, Astos and the Elf Prince, canal, four crystal restorations, airship rising, faerie release, the Onrac descent, the Black Crystal and Chaos through the ending. |
| FFII | Fynn opening and Altair recovery, Scott's ring, Semitt Falls captives, Bafsk and the Dreadnought, Josef's boulder, Sunfire and the Dreadnought's destruction, Leviathan, Deist, the arena and Fynn's retaking, Ultima and Mysidia, the Cyclone, Palamecia, Jade Passage, and the Emperor through the ending. |
| FFIII | Altar Cave and the prologue, the crystal audiences, Djinn's defeat and the curse lifting, Cid's airship and the Nepto passage, Owen's Tower, Hein's Castle, leaving the Floating Continent, Aria and Kraken, Amur and the Enterprise, Goldor's chains, Saronia and Garuda, Doga and Unei, the Nautilus dive, the Crystal Tower barrier and mirror, the World of Darkness and the ending. |
| FFIV | Red Wings and the Mysidia raid, Mist and Rydia, Damcyan, Leviathan, Cecil's trial, Baigan and Cagnazzo, the Dark Elf and harp, Tellah and the Tower of Zot, Agart, Golbez and Rydia in the Dwarven Castle, Yang at the super cannon, Cid's escape and vehicle upgrades, Edge's parents, the Falcon, the Sealed Cavern finale, the Lunar Whale and Moon arrival, FuSoYa, the Giant's awakening through its destruction and the return to the Moon, and Zeromus through the ending. |
| FFV | Tycoon, the pirate ship and meteor, Wind Shrine, the Ship Graveyard, the Wind Drake and Water Crystal, Fire-Powered Ship and Karnak escape, Catapult and Ronka, the meteor journey, Galuf's world, the moogles and the Big Bridge, the Exdeath Castle confrontation, the merged world and its first Void strike, the Interdimensional Rift finale, Neo Exdeath and the ending variants. |
| FFVI | Magitek opening and Narshe, Figaro, the resistance at South Figaro, Doma and the Phantom Train, Terra's transformation and Zozo, the opera and Blackjack, the Magitek Factory and Espers, Thamasa and Leo, the Floating Continent and the world's ruin, Celes and Cid, Figaro's return and the Falcon's rise, the Light of Judgment and key World of Ruin reunions, Kefka's tower and battle phases, and the ending escape. |

### FF1 review

| Sequence | What the narration covers |
| --- | --- |
| Opening and Cornelia | The native prologue names the failing elements. Its crystal shot already has a description. The audience adds a cue for the king lowering his head and the four shards flashing in sequence. |
| Garland and Sarah | The battle challenge identifies Garland. The first post-battle page describes Sarah crouching and shaking as the party approaches her. |
| Bridge and prologue | The existing construction cue covers the first group animation. The existing bird cue leads into the native scroll. Later copies of the work movement use the same information. |
| Bikke's surrender | The existing post-battle cue describes both crew reactions before the surrender. The native dialogue explains the ship award. |
| Astos and the Elf Prince | The Western Keep cue describes the transformation. The first waking page now describes the prince stirring, before the native exchange and key award. |
| Canal | Two existing effects cover the digging and the blue water plume. The explosives exchange and result use the native dialogue. |
| Four crystal restorations | Each victory continuation describes the first glowing shard over its altar. The other flashes and party poses repeat that visual action. |
| Airship | The existing sand cue and the added airship motion describe the rise from the desert. |
| Faerie release | The existing effect cue describes the emerging lights. The spring dialogue handles the result. |
| Onrac descent | A cue begins when the woman fades from the dock. The ordinary barrel transport moves from the port to the shrine after the native boarding line. |
| Black Crystal and past shrine | The fusion cue describes the four colored shards and the dark orb. The separate Lute scene describes the missing slab when the leader is visible again after the flash. |
| Chaos and ending | A cue on the final battle challenge describes Garland being replaced in the flash. The ending uses native narration and the existing final title cue. |

### FFII review

| Sequence | What the narration covers |
| --- | --- |
| Fynn and Altair | The prologue explains the invasion. Existing fire, stars and Hilda's reaction cues cover the opening recovery. |
| Scott and the ring | Scott's collapse has an added cue. The dialogue identifies the ring and explains its use. |
| Semitt Falls | The captives and their release use the native rescue dialogue. Remaining movement is the party and captives leaving. |
| Bafsk launch and capture | The existing steam and the added rising Dreadnought cue cover the airborne departure. |
| Josef and the boulder | The boulder rolling into Josef has an added cue. His farewell follows in native dialogue. |
| Sunfire and the Dreadnought | The added engine cue covers the eruption of Sunfire. The exterior explosion already has a cue. |
| Leviathan | The first shore page describes the wave and the ship's disappearance before the native dialogue identifies the missing crew. |
| Deist and the wyvern | The sick wyvern's attempted rise and collapse have a cue. The mirror flight describes the wyvern flying across the landscape once its sprite is visible after the cut. |
| Arena and retaking Fynn | Native dialogue identifies the impostor and ambush. The regrouping and retaking use the existing field exchange and Leila cue. |
| Mysidia and Ultima | The existing sealed-door sequence and the added cue for Minwu's spell cover the opening. The dialogue names Ultima and explains the cost. |
| Cyclone | The existing funnel cue covers the approach. Native dialogue explains the threat and what changes after the fight. |
| Palamecia | The existing eruption cue and native dialogue describe the collapse and the Emperor's return. |
| Jade Passage | The existing passage and arrival cues cover the large visual transitions. Interior fades reuse the same travel information. |
| Emperor and ending | The Emperor's defeat has an added dissolution cue. The native conclusion and existing title cue cover the return and final card. |

### FFIII review

| Sequence | What the narration covers |
| --- | --- |
| Altar Cave and the prologue | The existing opening and Crystal fades support the native introduction. |
| Djinn and the curse | The native pages describe the raised ring and the Djinn dispersing like mist. The return identifies the change in town. |
| Cid and the Nepto passage | The dialogue names the airship, missing eye and restored passage. The current Nepto approach cue describes Bahamut from the drawn dragon at actor 72, instruction 37 of `sc_e_0026`. |
| Owen's Tower | A new cue describes Desch jumping into the flames. The separate whirlpool in `sc_e_0045_1` begins from a placed effect whose first visible spin lacks a verified runtime witness. |
| Hein's Castle | A new cue describes the airborne castle. The native exchange identifies Hein and explains the castle's release. |
| Leaving the Floating Continent | The native captions identify the departure and describe the world beyond. The `sc_e_0061` flyaway has no verified independent camera cue. |
| Aria and Kraken | A new cue describes Aria taking the arrow. Her final exchange and the crystal dialogue supply the outcome. |
| Amur and the Enterprise | Existing underwater bubbles support the native access and Levigrass Shoes exchanges. |
| Goldor's chains | The native dialogue explicitly describes the smashed crystal and identifies the key used to release the ship. |
| Saronia and Garuda | The Enterprise bombardment has an added cue. The existing cannon smoke and king's collapse cover the later attack and aftermath. |
| Doga and Unei | Unei waking has an added cue. The Crystal Tower and World of Darkness continuations cover the keys, sacrifice and returning light. |
| The Nautilus | The native exchange explains the ship's new function. `sc_e_0077` has no verified separate visual presentation for the upgrade itself. |
| Crystal Tower barrier and mirror | The existing mirror glow and added Cloud of Darkness appearance cover the transition. The native exchange explains how Doga and Unei free the party. |
| World of Darkness and ending | Native dialogue explains the Dark Warriors and their crystals. An added light cue and the existing final card cover the major silent ending visuals. |

### FFIV review

| Sequence | What the narration covers |
| --- | --- |
| Red Wings and Mysidia | New cues cover the fleet formation and the crystal raid. The existing first-deck cue and native crew dialogue cover the return. |
| Mist and Rydia | Added cues describe the Bomb Ring figures and the burning village. Rydia's native dialogue identifies the dragon and her loss. |
| Damcyan | Existing flames and an added view of the ruined towers describe the attack's aftermath. |
| Leviathan | The ship lurching has an added cue. Native party dialogue covers the attack and separation. |
| Cecil's trial | The sword glint has an added cue. The native trial explains lowering the weapon and becoming a paladin. The kneel-to-stand motion in `sc_b_0020` has no confirmed visible battle witness. |
| Baigan and Cagnazzo | The native introductions and battle announcements identify the disguises, forms and elemental changes. |
| Dark Elf and the harp | An added cue describes Edward's harp. The native exchange explains the weakening spell and the Dark Elf encounter. |
| Tellah and the Tower of Zot | An added cue describes Golbez's bolt. Native dialogue identifies Meteor, Tellah's final act and the rescue. |
| Agart | The existing eruption cue covers the opening to the underworld. The native exchange identifies the object used. |
| Golbez and Rydia | The ready battle's visible page after the Shadow Dragon's attacks describes the coiled dragon and Cecil's fallen allies. Rydia speaks before the actual add-fellow command. Her visual entrance still needs a verified presentation boundary. |
| Yang and the super cannon | Added explosion cues follow the native farewell and cover Yang's sacrifice. |
| Cid's escape and vehicle upgrades | Existing workshop and underground smoke cues cover the physical work and escape. The dialogue names the augments and explains their effect on travel. |
| Edge's parents and the Falcon | Edge's aura has an added cue. Native dialogue identifies the transformations, deaths and Falcon acquisition. |
| Sealed Cavern finale | Native dialogue identifies the stolen crystal and Kain's departure. The separate fleeing pose in `sc_e_0065_2` has no verified visible cue. |
| Lunar Whale and first Moon arrival | A cue describes the Whale rising. Native crystal dialogue and the travel transition establish the destination. |
| FuSoYa | The existing introduction and native dialogue identify FuSoYa and connect the Moon's history to Cecil. |
| Giant of Babil and return to the Moon | Added cues cover the awakening, smoke and attack. The existing Lords cues, the new CPU aftermath and destruction cues, the regrouping and a later Moon transit cue cover the continuation. |
| Zeromus and ending | Added cues cover Zeromus taking shape and the final burst. The native epilogue and existing title cue cover the conclusion. |

### FFV review

| Sequence | What the narration covers |
| --- | --- |
| Tycoon, pirates and meteor | The added Wind Drake cue and existing meteor and pirate scenes cover the opening departures and impact. |
| Wind Shrine | Added shard and shattering cues accompany the native account of the Wind Crystal's loss. |
| Ship Graveyard | Siren's staged mirage has an added cue. The native pages identify the people in the illusions and the deception. |
| Wind Drake and Water Crystal | A cue describes the crystal fragments after the flash. The native exchanges explain the Wind Drake rescue. |
| Fire-Powered Ship and Karnak | The queen encounter and aftermath, engine failure, Fire Crystal collapse and Karnak fire have cues. The Mid gesture covers the reunion. The visible door frame change supplies the opening cue before the map transfer, and Cid's dialogue explains where it leads. |
| Catapult and Ronka | The hatch and ship rising have added cues. Existing Ronka shots and the native exchanges cover the ruins and Krile's arrival. |
| Meteor journey and Galuf's world | The transfer has an added cue. Native dialogue names the journey and destination. |
| Big Bridge and moogles | The native battle and departure exchange cover the bridge. Added moogle reactions and the existing raised-paw cue cover the village. |
| Guardian Tree and Exdeath Castle | An added cue covers Galuf lying motionless. Native pages name his sacrifice and the later fight. The curtain of flashes before the `sc_e_0125_1` transfer has no independently verified visible cue. |
| Merged world and first Void strike | Existing merger and Void cues and an added Bahamut shot cover the main changes. Native dialogue names the growing threat. |
| Interdimensional Rift and finale | The dark sphere and Neo Exdeath have cues. The native letter variants and all four report battles are covered by the later [finale audit](VISUAL_DESCRIPTIONS_20261119.md#queued-december-11-ffv-exdeath-finale-and-ending). |

### FFVI review

| Sequence | What the narration covers |
| --- | --- |
| Magitek and Narshe | The armored arrival and frozen Esper flash accompany the prologue. The march cue uses the gameplay opening and a clear fade at instruction 15 of `sc_e_0001_4`. The title demo does not enter that gameplay opening. |
| Figaro departure | The existing cue describes Figaro sinking. The native exchange explains its escape. |
| South Figaro and Celes | An added cue describes Celes slumping in the cell. The native dialogue covers the rescue. |
| Doma and the Phantom Train | Added cues describe the guards falling and Cyan's family at the train. Native dialogue identifies the poisoning and farewells. |
| Terra's transformation and Zozo | A new cue describes Terra's Esper form. Ramuh's native explanation covers her identity and the response. |
| Opera and Blackjack | Added stage and Blackjack cues accompany the native lyrics and exchanges. |
| Magitek Factory and Espers | The native flash and Celes's visible escape movement trigger both descriptions. Native pages identify the magicite and explain the escape. See [Research Facility animation timing](#december-22-research-facility-animation-timing). |
| Thamasa and Leo | An added magicite cue accompanies the earlier Leo and Kefka descriptions and the native aftermath. |
| Floating Continent and ruin | Added cues describe the Warring Triad and smoke rising from the rupture. Native captions explain the time jump and devastation. |
| Celes and Cid | The alternate Solitary Island paths retain their different dialogue. The cliff path cues describe the fall and Celes on the shore. |
| Figaro's return and the Falcon | The existing Figaro cue and added Falcon emergence cover both returns. |
| Light of Judgment and reunions | The existing beam cue and native reunion exchanges cover the attack and who rejoins the party. |
| Kefka and ending escape | Barrier and bird cues accompany the title and winged Kefka. The completed native scrolls describe the revealed middle and upper statue tiers. [Final-battle evidence](VISUAL_DESCRIPTIONS_FF6_20261119.md#statue-of-the-gods-in-the-final-battle). |

### Verification

The repeat pass added 61 field animation bindings, 15 exact dialogue page
bindings and one battle reveal. The installed script and asset corpus
checks verified all 106 field animation bindings and 49 dialogue page
bindings in the complete candidate catalog. Each uses one of the twelve
supported locales. The new field flight observer runs only for the FFII
and FFIV native motion method. It uses the same exact script and actor
checks as the existing effect observer and cancels at the end of the
event. The FFV Neo Exdeath cue reads the visible body after the later
battle movement command. [Battle presentation](BOSS_VISUALS_20261112.md).

The fixed inventory includes findings that still need a safe visible cue.
They have explicit scene locators above. Audible timing in the running
games remains a separate confirmation. Local binding and resource evidence
is in `../tools/major_scene_recheck_20261123` relative to the checkout.

### December 28 Lute slab, Deist flight and the ship door

In FFI map 115 `sc_e_0039`, actor 9 hides under the white flash. The
scene returns to the leader at instruction 51 after the fade and a
native wait. The cue requires the leader to be drawn. On FFII map 1
`sc_e_0080_1`, instruction 67 animates the wyvern at actor 343. Its
rendered art must be `mo_ff2_n026_c00`, and the view must have cleared.
On FFV map 250 `sc_e_0045`, actor 20 controls the door tile animation
at instruction 197. The cue requires the tile frame to change while
visible. The lines have all 12 locales and use the shared scene setting.

The native source comparison for these bindings is recorded in
`build_check/scene-audit-ff1-ff2-ff5-20261228/native-scene-check.txt`.
The scene timing replay and 47-export smoke test passed. The Steam
library has no game executable for FFI, FFII, or FFV. FFV retains its
previous mod files and settings in the old directory. The verified
source is on GitHub, and local installation awaits playable copies.

### December 28 Shadow Dragon in the Golbez encounter

`sc_b_0047_2` waits for the battle to start and allows its ordinary
battle AI to run before the scripted interruption. It adds monster 182,
visible purple Shadow Dragon asset 155, at instruction 25. Three native
attacks and the resulting incapacitations precede the visible page at
38. The description joins that page under the existing battle-ready
guard, with the FFIV title and exact active script required. The
earlier summons and Rydia's later voice retain their native ordering.
All 12 supported locales have the cue.
The dialogue appearance replay passed. Steam has no current FFIV
executable, so local installation remains pending. The receipt is in
`build_check/ff4-golbez-description-20261228`.

### December 28 battle audit follow-up

| Historical finding | Current coverage |
| --- | --- |
| FFV Atomos and Neo Exdeath | The Atomos displacement producer describes the first applied pull. Neo Exdeath's movement command verifies the large replacement body before it speaks. Both are covered by the battle visual replay. |
| FFV ending report battles | The four report shots have dedicated effect and overlay descriptions. [FFV finale record](VISUAL_DESCRIPTIONS_20261119.md#queued-december-11-ffv-exdeath-finale-and-ending). |
| FFVI Presenter | The encounter uses Angler Whelk, monster head 310 and sprite asset 272. Its withdrawal and emergence are covered by the existing no-select condition observer. [Shell animation record](BOSS_VISUALS_20261112.md#runtime-ownership). |
| FFVI Vargas and Figaro magic reaction | The Vargas pages describe Sabin's entrance, the party turning and the wind clearing the field. Edgar's jump has its own exact Figaro battle page. |
| FFVI Sealed Gate and final battle | The gate cutaway covers the Espers and Terra. The statue scrolls describe each new tier and I describes the nine individual targets. [Gate and crash records](VISUAL_DESCRIPTIONS_20261119.md#december-28-sealed-gate-and-blackjack-aftermath). |
| FFVI Phantom Train running pose | The native script calls `MagicTrainAnimStart`. The call sets a flag on idle party members; their idle animator uses it to keep the running pose. The setter itself does not establish the first rendered running frame. Exact first draw remains open. |
| FFVI crown memory | The backdrop darkening has a verified effect and presentation owner, described below. |

In Terra's memory, `sc_b_0017` waits for the battle before adding Kefka
and displaying his native line. Instruction 25 then uses battle effect
2030. The installed prefab sets Kefka's laugh motion and multiplies the
backdrop color from white to black over 1.5 seconds. The cue describes
the darkening. Native laughter stays in the original dialogue.

The `PlayEffect.StartPlay` path uses `EffectEntityController.FixPlay`.
The shared battle effect observer reads the exact loaded asset at that
call, then waits for the matching active instance from FFVI's creation
callback. It reads the backdrop cue through that instance's running
color reaction once the clock reaches 0.25 seconds. Battle teardown
clears the observer. The cue has all 12 languages. The evidence uses
the installed battle-script bundle and native binary, with workspace
receipts in `../tools/ff6-finale-audit-followup-20261228`.

The battle visual check passed, including the FFV effect regressions.
The verified update is installed in FFVI. Gameplay timing remains open.
[Installation evidence](../SECURITY_AND_DISTRIBUTION.md#december-28-ffvi-vector-continuation-and-crown-memory).

## November 23 visual descriptions switch and Cid on deck

F8 → Speech → Visual descriptions saves one switch for the authored
appearance and scene speech. It defaults to On to preserve installed
behavior. On-demand field and battle appearance, dialogue and prologue
additions, silent field effects and boss visuals all use the existing Prism
speech queue. The owner's FFV log selects NVDA. Dialogue, native captions,
ordinary menu descriptions and standard battle announcements keep their
existing controls. Switching off also retires an outstanding field-effect
observation before it posts a description. Boss render tracking still owns
the observed forms. There are no new native hooks, timers or voices.

The FFV log records the Fire-Powered Ship deck scene between `66920.171`
and `66944.328`. The description catalog indexes Cid's visible speaker
sprite in map 250 and `sc_e_0045`. The automatic cue list has no action in
that scene. The script turns and moves the actors, groups the party at the
door, then runs the door animation before transfer to map 251. Cid's native
line already explains where the door leads. The distinct door opening
would make a useful single cue, while routine glances and movement can
stay within ordinary dialogue pacing. A door cue would need a verified
visible door animation presentation point. The current switch uses the
existing cue producers.

The focused checkpoint verifies the saved control in all six menus, the
appearance readers and the caption, field-effect and boss cue paths.
The checks, isolated smoke test and exact-payload scan passed. The same
build is installed and verified in all six games. Gameplay confirmation
is pending. [Delivery](../SECURITY_AND_DISTRIBUTION.md#november-23-visual-descriptions-switch).

### Speech order after an automatic description

Standalone animation descriptions, ordinary dialogue pages, captions and
scroll lines enter the existing speech queue without interruption. A
description tied to a specific page precedes that page's text in one
utterance. For a standalone cue the following page queues in order, both
when the cue is pending in the mod and when it has reached the screen
reader. Prism passes the noninterrupting flag to NVDA. The pinned backend
uses cancellation only for an explicit interrupt or stop.

The focused regression exercises the real dialogue and caption producers,
the cue bindings, the production queue and a fake Prism backend. It
checks both queue states and verifies that each follow-up carries
the queue flag. The checks passed against the code already installed in
all six games. Audible timing was not measured. Compact evidence is in
`../tools/scene_speech_order_20261123`.

### FFIV Crystal Palace reveal

The owner’s FFIV log has the opening greeting at `81961.250`, Cecil’s
question at `81976.718` and FuSoYa’s introduction at `82006.328`. The installed
configuration had no override for Visual descriptions, so the default was On.
The build playing that scene had no cue for the animation between the greeting
and question. Crystal Palace map 153’s `sc_e_0069` darkens and flashes the room
around the reveal puppet and effect asset 266 before the second dialogue page.
The field costume audit identifies the white beard and purple robe.

The exact second page adds the cue before speaking Cecil’s question, in the
same queued utterance. The introduction still supplies the name. The fixture
checks the two neighboring pages and the saved switch. The cue uses the
existing visible-page and transition checks.

### FFIV Giant of Babel awakening report

The owner’s FFIV log goes from FuSoYa’s warning at `82809.562` to Rydia’s
reaction at `82865.781` with native event changes and no spoken animation
description. The awakening is the silent overworld cut `sc_e_0070_5`.
The audit recorded smoke effect actor 1087 at instruction 97 as an evidence
exception. The same body shows the Giant’s blue armored sprite at 103,
then moves it through several steps with smoke, red tints and eruptions.
The recorded review of an effect placement did not cover this full action
or deliver a cue. The earlier “described” disposition was for the later
counterattack at `sc_e_0070_14`, whose cue binds the first explosion at
126. The log also has no matching speech for that cue before the party
boards the Giant. Its runtime admission remains unverified.

## November 20 dialogue cues

The mod now reads eight additional cues on the first page of the exact
native event message. The page has to be visible after the existing
transition gate opens. The lookup matches the title, live map, running
script and message. NPC placements also match the currently drawn atlas.
The cue is part of the existing page utterance in all 12 locales. It adds
no scene polling or native hook.

| Game | Stage and spoken addition |
| --- | --- |
| III | Altar Cave follows the leader's drop and the shake to the first page of `sc_e_0001_1` on map 153. The cue describes the four adventurers in the cavern. |
| IV | The third page on the Red Wings deck in `sc_e_0001_1` on map 342 follows Cecil's lowered head and the soldiers turning. The first finished-work page of `sc_e_0054_1` on map 325 carries one description of the engineers' work movement. |
| V | The pirate ship's first page in `sc_e_0001_1` on map 198 follows the dozing pirate and Faris's hair animation. In the crystal chamber, `sc_e_0001_2` on map 190 stages Galuf spreading his arms before the unique page. The cue checks actor 9's actual atlas, which has both the open and resting poses. The Wind Shrine page of `sc_e_0001_4` on map 209 follows the shaking chamber while the crystal is still visible. |
| VI | The first actual Narshe arrival in `sc_e_0001_5` on map 3 describes the armored party after the mounting sequence. The third page in `sc_e_1033_1` on map 122 follows Setzer's movement beside the engine. |

The focused replay passes the exact cues and rejects another script, a
transition, a hidden actor and a replaced costume. The linked build and
battle focus check also passed. These cues await the integrated install.

The FF1 bridge prologue uses the existing scroll reader to describe the
completed bird shot. The native `PrologueMessage` runs after the puppet
track on map 124, script `sc_e_0006_1`. It starts the 90-second scroll at
font size 52. That exact runtime path adds one localized sentence to the
first native line. Credits, unrelated scrolls, fades and map changes do
not claim the cue. Dialogue and modal speech checks passed, including
the native scroll path. The extraction remains outside Git under
`../tools/visual_audit_20261119`.

FFIII describes four opening shots with their existing native captions.
The first prologue caption names the dark stone passage and the figure's
green clothing and red face covering. The next shots introduce the
faceted blue crystal, the moving view of the rocky coast and clouds,
and the four adventurers standing apart in the mist.

The native prologue wrappers select their exact keys from the installed
eight-message list. The FadeMessage client records that key before
handing a 52-point caption to the current speech producer. The lookup
also checks the active field script, map and transition state. Two
shots have a visible atlas and placed actor check. Later narration,
skip and loading paths keep their original producer. All four cues use
the 12 game locales.

## November 20 battle scene audit

The frozen review accounts for all 119 installed battle script bodies
from the six games. It follows each title's encounter table, direct
native script references, the operations delivered to the scene, and
the native speech or existing boss cues. The local
`finite-battle-dispositions.json` retains every body hash and disposition.
Its SHA-256 is
`e0d4b52ffd206a3e53673f59b0a1545484dc577868271bf43652f81c1577a4d3`.

| Disposition | Bodies |
| --- | ---: |
| Battle control or ordinary battle loop | 37 |
| Native dialogue, result or battle action conveys the stage | 28 |
| Specific unverified visual boundary | 26 |
| No installed encounter or confirmed native dispatch | 17 |
| Mod speech covers the stage | 10 |
| Mod speech with a recorded earlier-stage exception | 1 |

Four FFVI descriptions enter the original dialogue utterance in all
12 locales. They describe Kefka wagging his finger, the pink-capped girl
stepping into the Ultros fight, Kefka walking and turning, and winged
Kefka descending in front of the glowing cloud spiral. The game already
voices the laugh. The final descent's earlier tier scrolls have no
verified dialogue witness. Their rendered enemies have manual art reads.

The native `EventCommand.Init` identifies the installed TextAsset by
name and starts the same Integrator in battle mode. The four messages
use the visible normal message controller, including in these battles.
The cue checks that controller, the ready battle gate, the exact native
script and the first native page. It uses no new hooks or frame work.
The remaining exceptions retain their scene-specific reason, such as
FFV's ending report overlay, Neo Exdeath's emergence after the last page,
or Atomos's displacement without a stable page. Natural cue timing has
not been tested in a game.

## November 20 pose reconciliation

The first finite pass rechecked all 6,110 frozen trace hashes. It
assigned 381 routine dispositions from exact operations and placements.
The local `finite-field-first-pass.json` retains row-level evidence. It
keeps the remaining scene judgments visible in the same fixed inventory.

The structural classification now covers 604 routine and repeated
bodies, including 72 copies of Teleport's shared effect and 42 inn
sequences with the same stay pages and motions. Other reasons include
native keyword conversations, master-selected setup and transfers to a
separately reviewed scene. The local `finite-field-structural-pass.json`
preserves the evidence against the same frozen trace hashes. Its SHA-256
is `11d3c0651c919fd2ce12d6759ba85c89ae6216756289b6d9e16ad992bd3be674`.

The local `finite-field-reconciliation.json` joins the same 6,110 bodies
to confirmed caption, scroll and rendered-scene cues. It retains exact
actions, actors, art, native calls, pages and scene handoffs.
Its SHA-256 is `03290c0f7b0ca1934efd895fef36dfa982599aebcb430b319beb67c27296f8a1`.

The final reconciliation records a disposition for all 6,110 same-map
trace groups, including all 1,109 silent priorities. It also retains the
opcodes and placed actor art behind each exception. The evidence archive
`final-field-dispositions.json` has SHA-256
`945674a48d887674558328bed9f4b73ebeb555835baa4a82b484e24ff97d9274`.

| Field disposition | All fixed bodies | Silent priority bodies |
| --- | ---: | ---: |
| At least one stage with a verified cue | 65 | 28 |
| Ordinary, repeated, or covered by native presentation | 768 | 1 |
| Additional art or action could not be timed to a verified render or speech stage | 5,277 | 1,080 |

The exception rows include the authored instruction, actor and placement
or native page where available. They do not establish a visible shot.
For example, the FFVI Magitek march initializes its sprites before the
fade, then begins three moving tracks shared with the title demo. Those
tracks have no verified new-game-only render witness. FFII's Dreadnought
capture similarly changes to a distinct frame during vehicle movement,
outside the verified show and animation producers. The fixed event
inventory review ends at this reconciliation.

The targeted reconciliation matched 42 authored pose occurrences to
unique native pages. The 24 distinct atlas and pose combinations were
decoded from the installed sprites. Fourteen stage bindings now carry
13 new cues. Celes's ending pose has two native map branches using one
spoken line. The selected moments include the fallen king in Saronia,
Exdeath's fallen armor, a moogle gesture, Krile's reunion, Locke at the
statues, and four different actions in the FFVI ending or later scenes.
Later occurrences of the same pose in a scene retain their original
dialogue. `field-pose-dialogue-dispositions.json` records all 42 choices.
Its SHA-256 is
`0216a6bb62bcce8c4a88b787aa1e485ea8399844eaa72a14347c140a4acd657c`.

These cue bindings check the exact displayed actor's art and pose at the
native first page. The pose name can have Unity's atlas clone suffix.
The focused fixture admits the current exact pose and rejects another
pose, actor, script or transition. Modal and dialogue speech checks
passed in the linked build. All 13 spoken lines have all 12 locales.

The local scene review indexes 8,504 executable field script bodies across
the six installed games. It keeps the ordered visual operations, speech
locators, presentation branches, puppet entries and placed sprites.
6,163 bodies contain at least one visual candidate or native scripted
call. This broad set includes ordinary movement, fades, hidden setup and
dialogue that already explains an action. It is a review inventory.

The local `scene_review_queue.py` groups candidates only when the installed
instruction bodies, operands, entry segments and system flags match on
the same map. It retains every script name and keeps each variant's entry
condition open for review. The queue contains 6,110 distinct bodies. Of
these, 1,109 are named story motion bodies with no local message or
general native call. The earliest audit gives these priority while
preserving the remaining bodies for review. Dialogue in a neighboring
scene can still explain what a body shows.

`scene_animation_inventory.py` resolves the live bundle and exact native
animation table for 1,762 script bodies. It records 4,586 custom clip
bindings at 10,918 instruction positions, with the frame names, offsets,
visibility and order. Built-in atlas motions, raw effect assets and
actor visibility still need their own source checks. A clip's label is
insufficient for prose. FFII's `hammer` binds to actual hammer poses,
while FFV's `Sand` binds to the ordinary frames of Boko stepping.

The table below records reviewed opening actions and a possible order for
their narration. The numbers are positions in the local compiled script
extract. Effects with direct sprite art were checked from the installed
bundles. Particle-only effects were checked from the prefab components
and their script placement. The FF1 bridge cue has an offline-checked
speech binding. All cue work is still outside the installed mod.

| Game and source | Visual action and native text comparison | Proposed cue placement and wording |
| --- | --- | --- |
| FF1 construction, `Map_20170/sc_e_0005_2` and `sc_e_0005_6` | Both scripts give the first group of ten soldiers matching arm motions during the opening camera pan. The first dialogue is about the king's orders. The following work montage repeats the arm motions. | “Red-armored soldiers raise and lower their arms as they build the bridge.” The first visible dialogue page is the verified speech anchor. The cue follows the initial pan and precedes the recurring work montage. |
| FF1 world, `Map_10010/sc_e_0001` | The opening calls the rough-sea effect at 2, switches on a sandstorm at 15 and switches it off at 22. It changes the sky at 43 and restores it at 54. The opening narration already mentions raging seas, dying winds and decaying earth. A generic darkness or rough-sea cue would repeat that narration. | At the visible start of the sandstorm, “Sand sweeps over the landscape.” A single later sky cue can cover the first visible flash beneath the dark clouds if the sky transition is visible when the native text clears. |
| FF1 bridge prologue, `Map_40001/sc_e_0006_1` | Entity 1 uses `ef_ff1_e_017`. The renderer bundle and its shared texture dependency contain pale blue-white birds in alternating raised- and lowered-wing frames. Main starts the puppet block after the fade at 3. The effect starts at 21 and hides at 22. The native `ExecPuppet` wait completes before the prologue scroll begins. | “A flock of pale birds crosses the screen.” Once when the effect becomes visible. The later scroll cannot establish that the birds are currently visible. |
| FFII Fynn, `Map_20020/sc_e_0001` | The scenario-101 branch stages the Emperor and imperial soldiers separately from the earlier ordinary town movement. Puppet 72 uses the Emperor's violet-and-gold outfit and `HandsUp` at 173. Puppet 106 starts the ring, fire and trail effect at 182, followed by the separate flame placements. The native opening narration covers the attack and the Emperor calling forth monsters. | “The Emperor raises both arms. Fire spreads across the town.” Once on the arm and fire sequence. |
| FFII Fynn Castle, `Map_20041_7/sc_e_0001_1` | Hilda, Gordon and Scott have separate named placements 51–53. Guards 54–55 and imperial soldiers 56–59 occupy opposing paths. The opening text already explains the rebels and the assault. The Hilda-specific body at 84–90 turns and lowers her head before the imperial approach. | “Hilda steps forward and lowers her head.” Use the first settled pose when that staging is visible, with no second announcement of the assault. |
| FFII Altair, `Map_20011_3/sc_e_0001_3` | The healing effect is placed above the resting actor at 111 and played at 113. Its prefab contains star particles and a glow. The dialogue already says Minwu's sigil strengthens the wounded party member. Hilda and Minwu leave in the 136 and 142 puppet bodies. | “Points of light shimmer over the bed.” Once when the healing effect appears. Keep the native description of what the sigil does. |
| FFIII `Map_40001/sc_e_0001` and its prologue branches | The Gulgan shot stages actor 3 in `Map_20141_2/sc_e_0001_3` between dark rocky walls, in a green garment with a bright red face covering. The return to `Map_40001` stages one faceted bright blue crystal (`mo_ff3_b002_c00`). The world branch moves the camera anchor north from (96,44). The local tile crop shows rocky coastal edges and waves. The far layer is a brilliant blue field with small white clouds. The cave branch places the four adventurers apart with a fog foreground. Native text explains their exploration, the earthquake and the prophecy. | A short cast or setting cue can name the green-robed Gulgan and the bright blue crystal as each appears. “The view pans across a rocky coast and white clouds” follows the world pan. “Four adventurers stand apart in the mist” describes the cave shot. |
| FFIII Altar Cave, `Map_30011_1/sc_e_0001_1` and `sc_e_0001_2` | The first camera shake at 6–9 precedes the explanation of the sinkhole. The party members turn toward one another, then three of the four move into the group and their separate puppet sprites hide. The first battle begins at 27. The post-battle dialogue identifies the monsters and the intent to leave. The individual puppet bodies briefly reappear shoulder to shoulder, then gather again. | “The four adventurers draw together” can accompany the first visible regroup before the fight. Keep the existing sinkhole and monster dialogue. The second regroup repeats the same visual information. |
| FFIV Red Wings, `Map_10010/sc_e_0001` and `sc_e_0001_6` | Five red airships use one exact rotor sprite, in the V formation. The landing continuation repeats a sequence of bird-view motion and ends with the five ships turning together. Shipboard dialogue later calls for landing. | “Five red-and-gold Red Wings airships fly in a V formation, their pale rotors turning.” Use the first grouped flight. Describe the change in formation only if the landing shot visibly changes it. |
| FFIV Mysidia, `Map_20241_1/sc_e_0001_2` | The flashback has no `Msg` instruction. Seven red-uniformed guard puppets face robed townspeople. The first strike stages twin blue slash emitters at instructions 226–235. A later impact moves the elder, and the blue crystal disappears at 402 with a bright effect placed on the same tile at 405–406. The surrounding shipboard dialogue gives the reason for the raid. | “Red-armored soldiers close in on the robed townspeople. Blue slashes flash among them.” Once at the first assault. Later, “The blue crystal vanishes in a flash.” Use the crystal's visible change. |
| FFIV shipboard, `Map_20230/sc_e_0001_1`, `_3`, `_4` and `_5` | The deck exchange uses exact poses of Cecil's dark armor (`mo_ff4_p001_c00`). Cecil lowers his helmet at `_1` 58 after the sentry's report. He raises a hand at `_3` 115 after the lookout rushes forward. The native dialogue gives the crew's mood, warning, combat order and landing approach. | “Cecil lowers his helmet” at the visible pose, and “Cecil raises a hand. The soldiers run into position” if the battle preparation is visible before the native transition. Preserve the attack and landing warnings. |
| FFV Castle Tycoon, `Map_20250/sc_e_0001` | The king and two Wind Drake body pieces use the coordinated puppet entries for king actor 32 and dragon actors 48 and 50. The native exchange gives the Wind Shrine destination. The text leaves the mount and exact takeoff to the presentation. | “A gray Wind Drake spreads its broad teal wings and lifts King Tycoon into the air.” Once at the first visible takeoff after the castle exchange. |
| FFV pirate ship, `Map_30030/sc_e_0001_1` | Actor 44 uses `Snooze` at 54, showing closed eyes and folded arms. Faris's `Hair` frames at 60 and 153 show the purple hair shifting. The dialogue at 29 already identifies the wind stopping. The two audio settings converge before the same scene animation. | “A pirate dozes on deck while Faris's long purple hair flutters.” Once in the visible setup. Keep the native wind line at its original point. |
| FFV meteor, `Map_40000/sc_e_0001_5`, `Map_40020/sc_e_0001_6` and `Map_40000/sc_e_0001_8` | The campsite sequence has Bartz and Boko, followed by the quake. The meteor effect is actor 2 on `Map_40020`, played at 21. Its prefab contains a tumbling rock, a layered cloud and violet shockwave components. The later campsite return includes a separate sand effect and more motion. | “A meteor hurtles down, trailing light and clouds.” Use when the meteor effect appears. The campsite reactions still need comparison against visible puppet positions. |
| FFVI opening narration, `Map_40037/sc_e_0001`, `Map_20010/sc_e_0001_1`, `Map_20260/sc_e_0001_2` and `Map_40037/sc_e_0001_3` | The text introduces the War of the Magi, the development of machines, the return of magic and the expedition to Narshe. The cutaways show six separately placed townspeople in Narshe and the colorful jester figure in the interior. The next branch stages three riders in armor before the line about the city. | Briefly describe the jester standing alone in the interior when the camera reveals him. The local text establishes the question about restoring magic. Spoken intent and the riders' body art can use the normal current context. |
| FFVI Magitek march, `Map_40000/sc_e_0001_4` | Walkers 2–4 use `mo_ff6_n076_c00`, and actor 5 is the snow and drifting snow effect. Positions 60, 63 and 66 start their long coordinated movement. Native local variable 7 gates the title-demo exit. The new-game branch can set the skip destination to the first Narshe scene. | “Three dark Magitek walkers stride through falling snow in a staggered formation.” Use once in the new-game march after the native opening exchange. Skip paths and title-demo ownership still need runtime verification. |

## Opening handoffs and additional poses

| Game and source | Reviewed action and placement |
| --- | --- |
| FFII opening text, `Map_40001/sc_e_0001_10` through `_16` | The seven branches render the native opening text in ten calls. The end-title prop is a hidden staging actor in these scenes. Keep the native narration and use separate cues for the town fire, castle staging and other visible actions. |
| FFII reunion and audience, `Map_20011_1/sc_e_0001_4`, `Map_20011_2/sc_e_0001_5` | The dialogue identifies the reunited companions and the person still missing. Hilda's exact actor 49 lowers her head in the audience, with two separate `LookDown` poses. A single cue can describe the first visible pose. Her dialogue supplies the rebels' decision and explains the wild rose. |
| FFIV Baron arrival, `Map_20010_1/sc_e_0001_7`, `Map_20011_1` through `_3` | Red-uniformed guards and Baigan escort the party in ordinary walking poses. The native speech says why the captain is summoned and when Baigan goes ahead. Keep the scene's escort context with those lines. |
| FFIV throne room and departure, `Map_20011_4/sc_e_0001_11` and `Map_20011_2/sc_e_0001_12` | Cecil steps toward the throne and tilts his helmet down at 247. The crystal handoff, the king's order and Kain's intervention have native dialogue. “Cecil lowers his helmet before the throne” adds the physical gesture. Kain joins Cecil again outside in ordinary movement with a spoken exchange. |
| FFV Galuf and the crystal, `Map_30011_1/sc_e_0001_2` and `Map_30041_8/sc_e_0001_4` | With the room shaking and repeated full-screen flashes, Galuf uses `HandsUp` at 56. Later the Wind Shrine closes on the mounted crystal at actor 30. Actor 30 hides at 111 as actor 75 starts the shatter effect. The king's short reaction leaves the shattering to the animation. Use one cue for Galuf's raised arms and a separate cue at the crystal break. |
| FFV camp, `Map_40000/sc_e_0001_8` | Bartz and Boko exchange nods in the two branches at 68 and 75. The native script's animation table binds both nods to lowered-head and upright poses. Bartz hops at 84. Boko then turns and alternates two stepping frames. The `Sand` alias uses those ordinary stepping frames. “Bartz and Boko nod to each other. Bartz hops and Boko steps in place” follows the distinctive part of the shot. |
| FFVI Narshe arrival, `Map_20010/sc_e_0001_5` | The introduction uses native Magitek dismount and mount calls before the first playable field. The party enters armored as the native voice directs the woman to lead. Describe a dismount or remount only at the actual visible transition. The tutorial and Narshe title continue through their existing readers. |

The traces are stored under `../tools/visual_audit_20261119` beside the
actor, sprite and effect evidence. Remaining opening action candidates
and the wider scene review remain open. A finished cue needs a verified
native presentation and playback point that respects cutscene, skip and
loading gates, as well as localization and offline verification.

The first Altair audience pose is bound and offline checked in the existing
dialogue reader. The first page follows the completed `LookDown` and
`Default` sequence. It speaks a single short line before the native text.
The later head-lowering animation retains its native dialogue. Tobul's
first scene already gives the reason for forging, then plays five hammer
sounds over the fade. His later visible hammer cycles at `sc_e_0016` 204
and 211 and `sc_e_0016_1` 11 need their own presentation point. In the
second smithy, the corresponding native talk page is at 2, before the
hammer animation starts.

## Work and repair scenes

| Game and source | Visual action and native context | Placement |
| --- | --- | --- |
| FFII Altair smithy, `Map_20011_9/sc_e_0016`, plus the smithy continuation `Map_20131_3/sc_e_0016_1` | Tobul tells the party he will make weapons and armor from the mythril. The first forging passage fades out during five hammer sounds at 30–38. Both scripts' animation tables bind `hammer` to two mirrored poses of `mo_ff2_n022_c00`, showing the actual tool raised and lowered. | The first visible cycle at 204 speaks once after the raised hammer frame appears. The later cycle at 211 and repeated smithy interaction keep their native audio. |
| FFIV Baron Enterprise upgrade, `Map_20011_20/sc_e_0054_1` | Engineer actors 2 and 3 use the two palettes of the same overalls costume. They move in paired puppet bodies at 93–101 and separately at 104–117. Actor 3 starts the first named jump pose at 112. The engineers' dialogue covers the finished attachment, hovercraft controls and onward travel. | At the first visible work motion, describe the two engineers moving into position and the engineer hopping during the work. The atlas lacks a dedicated tool frame. Keep the later repeated motions within that one cue. |
| FFV Adamantite airship upgrade, `Map_20231_9/sc_e_0071_1` | Cid wears a red coat and has white hair and beard. Mid has blond hair and a violet coat. Their paired puppets show them moving across the scene, with entrances, pauses and repositioning. The visible crossing follows the earlier setup commands. | Implemented at command 72. “Below deck, Cid and Mid hurry back and forth between the pipes and gears.” This plays once before the yawn scene. |
| FFVI optional Blackjack repair, `Map_20171_3/sc_e_1033_1` | The native dialogue explains the engine damage first. Setzer actor 6 uses `DyingR` at 104. The atlas binds that cue to the exact forward-bent sprite. Setzer is hidden and repositioned to the engine, then shown using that pose at 110. | “Setzer leans forward beside the engine.” Use the reveal after 110. The dialogue supplies the reason for the repair. |

## First FF1 event pass

This pass reviews the eight FF1 story-motion bodies without a local
message or generic native call, their relevant continuations and a set
of treasure pickup bodies. The movement and effect findings use actor
keys, decoded sprites and the installed effect prefab components.

| Game scene | Visual action and placement |
| --- | --- |
| Cornelia bridge handoffs, `Map_10010/sc_e_0005_1`, `_5` and `sc_e_0006_3` | The first two scripts place their camera and player actors for the transfer into the bridge construction. The third restores the party's appearance and control on the world map after the prologue. The distinctive visuals belong in the construction and prologue themselves. |
| Canal opening, `Map_10010/sc_e_0015_1` | One flash and two shakes accompany particle emitters for soil and stone and actor 102's distinct blue water plume. Candidate once as the plume appears: “A flash lights the ground. Dirt and blue water spray up as the canal opens.” The following room dialogue covers the opening's outcome. |
| Fairy release, `Map_20150/sc_e_0028` | The field leader raises a hand before using the bottled fairy. Actor 119 then plays `ef_ff1_e_010`, which contains fairy light and star effects. Candidate: “The leader raises a hand. Points of light rise as the fairy is released.” Use the effect's first visible sequence. |
| Levistone and airship, `Map_20180/sc_e_0025_1` and `Map_10010/sc_e_0025_2` | The subterranean shot stages the party around a small silver-blue diamond-shaped object and flashes the screen twice. The world shot uses nine sand effects, a camera change and the native airship reveal. The award message later says the party has the airship. Candidate pair: “The party gathers around a small silver-blue stone. The screen flashes white.” Then describe the airship appearing among clouds of sand at the first world reveal. |
| Crystals, `Map_40000/sc_e_0001_5` | The opening hides the player and plays actor 1's full-screen effect at 18 between fades. Its prefab contains blue, green, red and yellow crystal components, stars and flares. Candidate: “Colored crystals and points of light appear against the darkness.” Verify the effect timeline before describing their order. |
| Ending, `Map_40004/sc_e_0044_3` and `_4` | The first body shows actor 3 at 67 after the credits. Its blue outlined graphic reads “THE END.” The `_4` body hides the graphic and the preceding effect before the final save. Speak “The End” once at the actual reveal if the credits reader has not already announced those words. |
| Named treasure pickups, `Map_20011_1/sc_e_0014`, `Map_30021_3/sc_e_0010_1`, `Map_30031_3/sc_e_0017`, `Map_30071_3/sc_e_0047` and `Map_30081_8/sc_e_0033` | Each uses the ordinary treasure pickup pose and a native item announcement. The reviewed bodies use the standing character pose and standard chest interaction. No bespoke item sprite is staged in these five scenes. |
| Pravoka after the pirate fight, `Map_20040/sc_e_0009_2` | The crew's two bodies play `FlashingSurprise` at 43 and 59. The installed clip alternates opaque and transparent `Surprise_00` frames. Each actor then hides. “The two pirates flicker and disappear beside Bikke” uses the first surrender page at 11 after both blocking puppet bodies. The subsequent ship award keeps its native text. |
| Western Keep, `Map_20081_1/sc_e_0011` | The crowned actor uses the `Laugh` clip before the first line. After the first reveal dialogue, the next puppet block flashes and shows actor 106 at the same tile. The first page after those actions describes the change to the small, dark green figure. The following encounter has a separate battle description. |
| Adamantite, `Map_30111_2/sc_e_0051` | Actor 31 is a visible cluster of upright violet crystal points with bright white edging and a dark base. The cluster is hidden as the party takes it. The native award names the item. Describe the violet cluster at its visible pickup, using the actual prop instead of the ordinary treasure pose. |

## First FFII world-scene pass

| Game scene | Visual action and placement |
| --- | --- |
| Dreadnought launch and attack, `Map_10010/sc_e_0019_1` | The dark blue and gold Dreadnought rises through near and far steam emitters, with debris and wind effects around the launch. A sequence of explosions and white fade cuts follows. “Steam and debris billow as the dark Dreadnought rises” describes the first lift. One subsequent cue can cover the attack, without announcing every explosion. |
| Airship capture, `Map_10010/sc_e_0035` | Actor 232 is the small golden airship. The much larger dark craft moves alongside it, changes to the `Holding` sequence at 91 and carries a small golden shape beneath its hull in the following frames. “The Dreadnought catches the smaller airship and carries it beneath its hull” at the first visible capture. |
| Dreadnought escape, `Map_10010/sc_e_0039_8` | The world cutaway positions separate small-airship and Dreadnought actors. Steam, flame explosions, a shake and a white fade accompany the escape. “The smaller airship pulls away as explosions flash across the Dreadnought.” Use one cue at the first visible separation and explosion sequence. |
| Wind Drake flight, `Map_10010/sc_e_0080_1` and `_3` | Actor 343's decoded frames show a gold-bodied drake with broad blue wings, viewed from behind and from the side. The departure and arrival are separate scripted flights. Introduce the first departure once as the drake spreads its wings. Read a new cue only for a distinct arrival action or setting. |
| Palamecia and Pandemonium, `Map_10010/sc_e_0086_1` | The drake moves past the tall gray castle. Palamecia actor 294 has narrow towers over yellow-brown ground. The arrival effect plays on actor 384 immediately before the castle sprite hides. “The Wind Drake flies past the tall stone castle. The castle vanishes in an eruption.” The later Fynn dialogue explains the Emperor's return and the party's losses. |
| Dreadnought interior escape, `Map_30051_1` and floors `_4` through `_8`, `sc_e_0039_1` through `_7` | The seven bodies form one escape sequence. Gray-blue imperial soldiers with red plumes move in groups through several passages. Shake and overlay events recur. Describe the first visible rush through the shaking corridors once. Preserve the separate world shot as the escape moves outdoors. |
| Pirate ship, `Map_10010/sc_e_0044` | Actor 176 is a brown boat with large blue-white sails. The world shot shows it move before the fade into the pirate scene. “A small wooden sailing ship crosses the water.” The following dialogue supplies the attack and the pirates' intent. |
| Mysidian Tower seal, `Map_10010/sc_e_0074` | Actor 333 uses a full-screen effect with a circular staff glow, rising tower beam and wide wave. “A ring of light brightens and a beam rises at the tower” describes the seal animation before entry. Narrate this once across the effect's repeated glows. |
| Prison, `Map_30081_2/sc_e_0054_2` | The captive is staged in a down pose above a green spiked grate, then stands and turns from side to side. The preceding audience dialogue already orders the party jailed. “The captive rises and looks from side to side. Green iron spikes line the grate” supplies the cell's visual detail. |
| Deist and Palamecia drops, `Map_30071_3/sc_e_0112` and `Map_30141_2/sc_e_0085` | Both script-local `Turn` clips cycle the four facing poses of the field leader before transferring floors. A single cue can describe the turn and drop on the first visible occurrence. The exact native destination and route remain in navigation speech. |
| Cyclone approach, `Map_10010/sc_e_0081` | Actor 346 is the blue-winged drake. Separate wind, smoke and funnel effects surround the flight into the Cyclone. “The drake flies toward a swirling funnel” at the first full view of the wind effects. The `_2` continuation is a short positioning move. |
| Jade Passage entrance and exit, `Map_10010/sc_e_0087` and `Map_30151_13/sc_e_0088` | The first effect gathers light in a whirlpool-like circle before the transfer into Jade Passage. The exit uses a different effect with light and lightning at the transition to Pandaemonium. Describe the first visible formation of each effect where it is staged. |
| Pandaemonium ports, `Map_30161` group, `sc_e_0201` through `sc_e_0215` | All 15 scripts bind the same `ef_ff2_e_024` effect, then fade and transfer to their own destinations. Its components combine a twisted aura and lightning. One initial cue can introduce this visual. Later equivalent ports use their ordinary navigation context. |
| FFII ending, `Map_40001/sc_e_0089_6` and `_7` | The credits body shows an icy blue “THE END” graphic at 61 after the scroll. The cue identifies the actual visible card. The next body hides the graphic and its effect before the final save. |

## Additional silent scenes in FFIII–FFVI

| Game scene | Visual action and placement |
| --- | --- |
| FFIII Bahamut, `Map_10010/sc_e_0026` | Actor 72 has a curved gray tail, ribbed pale body and dark claws. It sweeps toward the party at 26. The leader looks around, then the leader's individual sprite disappears just before the flash and transport to map 166. “A bony gray dragon with a pointed wing swoops toward the party.” Describe the actual grab after the field pose or next shot establishes it. |
| FFIV Giant of Babil, `Map_10010/sc_e_0070_14` | The blue armored Giant stands opposite four tanks and a nearby airship formation. The Lunar Whale approaches on a separate track. Multiple fire effects burst around the Giant. “Tanks and airships gather around the towering blue Giant. Explosions flash around it.” Use once after the formations come into view. The following Lunar Whale scene supplies the story context. |
| FFV Ronka ruins, `Map_10010/sc_e_0075_8` | The cutaway isolates the ruins and their shadow. Actor 433 takes the moving-ruins pose, followed by a sequence of many explosion emitters and camera shake. A short cue can describe the flying ruins shaking amid repeated flashes once at the first visible burst. |
| FFV moogle, `Map_10020/sc_e_0093_2` | A white moogle with violet wings appears on the world map. It moves east and back west before turning toward the party. “A little white moogle with violet wings looks back.” Time this to the first turn rather than the routine walking. |
| FFVI Mobliz, `Map_20130/sc_e_0677_1` | The girl zigzags, runs right, then seven small white birds head away along separate paths. The other townspeople also move as the shot advances. “A girl runs through the village. A flock of little white birds scatters.” Use one cue for this shot and retain the later native explanation. |

## First FFIII world and crystal pass

| Game scene | Visual action and placement |
| --- | --- |
| Dragon flyovers, `Map_10010/sc_e_0025`, `sc_e_0026` and `sc_e_0284_1` | The three scripts use the same ribbed, pale-winged `mo_ff3_n038_c00` silhouette. The `sc_e_0026` sequence has its own approach and party disappear pose. Introduce the visible dragon once in each distinct scene, with movement details specific to its path. |
| Whirlpool, `Map_10010/sc_e_0045_1` | Actor 74 uses `ef_ff3_m_010`. The prefab contains a spinning center, layered smoke and an outward ripple. “A whirlpool circles around a churning center” at the visible effect, before the interior transfer. |
| Hein's Castle, `Map_10010/sc_e_0060_3` | Actor 73 is a tall tangled gold-brown form with a rounded top, dangling branches or roots and a shadow below. It is positioned for the moving world shot before transfer to map 205. “A mass of tangled branches moves into view above its shadow.” Use the first clearly visible motion of this prop. |
| Canoe and shadow, `Map_10010/sc_e_0281` | The canoe actor appears with a spin animation. Two independently staged dark and elongated silhouettes use the shadow art. “The canoe spins as a long dark shadow moves nearby” describes the paired movement. |
| Amur and the Enterprise, `Map_10020/sc_e_0067_1_1` | A shake accompanies the world scene, with bubbles and splash components in actor 2339's effect. The Enterprise's striped brown-and-white hull is staged separately. Introduce the appearance of the ship and the climbing bubbles during the first revealed shot. |
| Saronia cannon, `Map_20091_2/sc_e_0264` and the world follow-ups | Actor 25 is a dark, round cannonball with a pale highlight. Actor 24 supplies dust. The shot starts with a shake, then a puff and the projectile prop. “Smoke bursts around a dark round shot” at the first visible firing sequence. The airship's separate world response needs its own view match. |
| Barrier, `Map_10040/sc_e_0207`, `_1`, `_2` and `sc_e_0355` | The same circular glow asset is used for several vessels. The Invincible has multiple winglike projections and bright orange bands. The Nautilus is smaller and oval. The Enterprise uses a separate striped hull. One cue introduces the visible rings when the barrier reacts. Later equivalent approaches can retain their vehicle and route context. |
| Mirror, `Map_30261_2/sc_e_0321` | The effect's installed components contain a ring, rays, filtered light and stars. A separate native turning track moves the party into the transition. Describe the light and the first turn as the party is pulled toward the mirror. |
| Crystal audiences, `Map_30011_3/sc_e_0007_1`, `Map_30251_2/sc_e_0089_1` and the four dark-crystal rooms in `Map_30281` | Upright, faceted blue crystals and separate violet dark crystals are held on their own actors. The nearby shadow effect has a dark aura, bright eye particles and a central sphere. State the actual color and shadow action on first reveal. Later copies of the same interaction keep their native text and ordinary movement. |
## FFIV–FFVI world-scene actions

The local `scene_nodes.py`, `scene_shortlist.py` and `scene_prop_review.py`
retain the source positions, actor bindings and installed art evidence.
Particle-only effects use prefab component evidence. Sprite frames were
checked separately wherever the shot swaps a prop or plays a custom clip.
These rows are editorial cues awaiting a verified presentation point.

| Game scene | Action, visible detail and proposed wording |
| --- | --- |
| FFIV Damcyan, `Map_10010/sc_e_0015` | Three red airships move as a group. A second group starts the first explosion on actor 164 at 82 and stages successive blasts. The burning pale-stone castle at 171 hides at 148, and actor 1019 shows the damaged towers at 151. “Three red airships pass over Damcyan. Fire bursts around the pale towers, leaving them broken.” Use one cue for the attack and its result when the camera reveals them. |
| FFIV Agart eruption, `Map_10010/sc_e_0045_1` | After the shake and fade, actor 1102 starts the eruption at 36. The prefab has rings, rising columns, rock and dust components. “The ground shakes and erupts, throwing rock and dust upward.” Use once as the eruption appears. |
| FFIV sealed passage on the surface, `Map_10010/sc_e_0053_10` | Actor 1113 has a diamond-shaped, rimmed opening. The first four frames advance from a black interior through red-orange glow. Actors 1088–1097 play the smoke prefab. “A dark opening glows red as smoke spreads around it.” Place at the first lit opening. |
| FFV Catapult launch, `Map_10010/sc_e_0066_1` | The four-panel gray surface plays the hatch sequence at 33. Its opening frames reveal the gold-and-orange propeller below. The airship rises at 40, then plays `propeller` at 51. “A stone hatch opens and the airship rises into view, its propeller turning.” Describe this launch once. |
| FFV Ronka rises, `Map_10010/sc_e_0067_2` and `sc_e_0514_2` | Both branches use actor 431 and the same effect with a castle body, shadow, falling sand and an expanding dust ring. The first branch plays it at 35. “The Ronka Ruins rise above a widening cloud of sand.” Treat each branch as an alternate for the same cue. The later collapse uses its separate shot and description. |
| FFV Ghido's shrine, `Map_10010/sc_e_0476_1` | Actor 723 uses an effect with upward-moving stones, broad spray and waves. “Spray and chunks of stone rise as the shrine goes under.” Use at the first clearly visible splash. |
| FFV merged world and Bahamut, `Map_10040/sc_e_0137_2` and `sc_e_0137_4` | World effect 809 combines flying stone, dust, waves and spray. The second branch starts the effect at 33 and reveals the dragon with the `Flybaha` clip at 53. The dark dragon's wings flare blue-violet and its legs and curled tail hang below. “Water and rubble surge upward. A dark dragon spreads blue-violet wings and flies into view.” Let the second shot add the dragon if the water cue already ran. |
| FFV the Void, `Map_10040/sc_e_0138_1` and `sc_e_0138_3`, with later site-specific branches | Actor 800 uses the first sphere prefab with a black core and surrounding wind, trail and lightning. Actor 801 uses the second version. At the Ancient Library, actor 189 then switches to `HoleShift` at 32 and shows the dark navy opening. “A black sphere forms amid flashes and swirling air. A dark opening remains where the library stood.” Use the second sentence when the place actually changes. Later attacks reuse the effect but have their own affected sites. |
| FFVI first Figaro descent, `Map_10010/sc_e_0036_2` | The gray-brown castle, with bright blue central details, plays the shrinking `Hiddhing` silhouette frames at 39 before hiding. Actor 247 plays the spread-sand and dust effect. “Figaro Castle sinks into the sand, its towers disappearing in a cloud of dust.” Once on the first visible descent. |
| FFVI Figaro re-emergence, `Map_10020/sc_e_0673_1` and later travel variants | Actor 156 plays its rising `Appear` frames at 39 and settles on `figaro8` at 40. Dust actor 193 uses the complementary emergence effect. `sc_e_0278_1`, `sc_e_0279_1`, `sc_e_0674_1`, `sc_e_0675_1`, `sc_e_0882_1`–`_3` and `sc_e_1067_1`–`_3` share the descent or ascent vocabulary according to the actual track. “The towers of Figaro Castle rise through the sand.” No cue for every step of the repeated travel sequence. |
| FFVI Blackjack, `Map_10010/sc_e_0558_9` | The craft and shadow are separate actors 255 and 256. Five takeoff clips start at 49 through 58. The airship has a dark rounded balloon, an ochre lower outline and pale propellers. “The Blackjack lifts off, its dark balloon above the gold-edged hull.” Once when the hull first rises. |
| FFVI Light of Judgment, `Map_10020/sc_e_1002_2` and `sc_e_1002_4` | The beam uses two directional prefabs with beam glow, wave and spark components. The first shot plays the left-to-right prefab at 35, with a parallel long movement track. The second uses the reverse prefab. “A beam sweeps across the land, leaving a wave of light and sparks.” Reserve the additional cue for the distinct reverse strike when it plays. |

## Native playback boundaries

Twenty-two silent descriptions now have 23 exact native effect bindings.
The local `scene-effect-bindings.json` records each installed actor, track,
instruction, bundle and emitter count. Its SHA-256 is
`b7c4ace0246e7fdeae71242c40ce9ff45c7f3737e0b5c92c4484aa7b920c3532`.

| Game | Visible cue |
| --- | --- |
| I | Dirt and stones spray upward at the canal opening. The blue-water sprite follows in a separate animation. |
| II | A light ring and a rising beam show the seal opening at Mysidian Tower. |
| III | Rays and points of light spread from the ring at the Crystal Tower mirror. |
| IV | The ground erupts at Agart and throws up rock and dust. |
| V | In either native branch, Ronka rises above a widening cloud of sand. |
| VI | Figaro's first descent is accompanied by a dust cloud. A separate cue describes the first Light of Judgment beam. |

The additional bindings describe the FF1 opening crystals, fairy release
and Levistone sand. FFII adds steam at the Dreadnought, the escape flames
and the Cyclone funnel. FFIII adds the Saronia cannon smoke. FFIV adds the
fires around Damcyan, the opening to the underworld and the explosions
around the Giant of Babil. FFV adds Ghido's sinking shrine, the exploding
Ronka Ruins, the merged-world eruption and the black sphere. FFVI adds
Figaro's first return from the sand. Each cue belongs to the first verified
appearance in its own sequence.

The native `Puppet.PlayAnim` dispatch keeps its original return value.
A matching first clock inside the settled native Event state arms one
bounded render observation. The observer retains the event generation
and the core index. It resolves the current actor on the owner thread,
waits until the fade clears and checks actual particles on a visible
renderer. The installed placements contain between 2 and 66 emitters. The
reader checks at most eight per owner frame and continues at the next
emitter if needed. The request expires after 16 owner frames and ends immediately
on a changed script, map or event generation. Repeated native clocks
share that observation. The loading and map-entry gates close before
any interpreter or renderer reads. All descriptions have the 12
game locales. The focused check covers native return, transitions,
hidden emitters, missing particles, fades and cancelled observations.
Actual gameplay timing awaits the installed confirmation.

FFI through FFIV and FFVI now describe the native end card when its exact
sprite is shown. FFV describes the white birds and the mounted drake in
the closing montage. Its existing gratitude and credits pages retain their
usual speech. For sprite cues the same bounded observation checks the
drawn atlas after native `Show` or `PlayAnim`. FFVI reuses the ending
actor number for a save point in another group, so the atlas check is
required.

The reconciliation also adds the FF1 water plume, FFII's fire over Fynn
and stars above a bed in Altair, Tobul's first visible hammer swing, the
three Palamecia and Jade Passage effects, the FFIII Enterprise bubbles,
the FFV crystal shatter and the incoming meteor. Only the meteor begins
before its shot's fade. It waits for the authored 0.7-second fade interval
without consulting the renderer, then admits speech once the fade clears
and the exact effect has drawn particles. Leaving the event cancels that
read. The installed-art evidence matches all 40 direct scene bindings
and 35 localized phrases in `scene-effect-bindings.json` (SHA-256
`14e747bc1fcc9e3f989088d7eabb159b6c9d58596d820d61d78afd7067163986`).
Dialogue appearance and modal speech passed in 31.0 seconds with 73
embedded assets verified. The fixture covers hidden sprites, a different
atlas, an idle frame from the right atlas, the last of 66 emitters, a
cancelled fade delay and preservation of the original native return value.

The six installed binaries agree on the split between interpreter dispatch
and particle presentation. `Integrator.Update` can execute timers and a
sandbox while its field script is idle. Its working flag therefore only
identifies active interpreter work. `Puppet.PlayAnim` checks the core's
first clock and also handles other play and wait paths for ongoing effects.
`FieldEffectParticleEntity.PlayEffectIfNeed` can enter the same
`PlayEffect` routine on automatic activation. The effect reader takes its
entry from the exact authored animation and settles on an active renderer.

The existing dialogue admission covers visible modal content in the event
state. A silent sprite, camera or effect still needs a verified marker
for its own visible action if the current producers cannot identify it.
The caption and scroll readers use the runtime's displayed-page ownership. Local
`native_scene_path.py` and the six `ff*-native-scene-path.txt` traces
preserve the ABI and relevant paths for the silent cue work.

## Routine event review

The offline pass checked 379 native script bodies against their installed
actor placements and opcode sequences. It records each resolved script
in `scene-ordinary-review.json` beside the source traces. Other actions in
the same map remain individually reviewable.

| Scope | Bodies | Existing visual or spoken context |
| --- | ---: | --- |
| FF1 roof setup | 110 | The sole native operation beyond setup and exit controls a map roof layer on entry. |
| FF1 NPC exchanges | 75 | Native dialogue and ordinary turning to face the speaker. |
| FF1 scripted pickups | 5 | The leader uses the shared pickup pose with a native item award. |
| FF1 monster chests | 40 | The default chest lid is the only animated actor and native text warns of the monster encounter. |
| FF1–FFIV standard chest rewards | 118 | The continuation fades in and awards the chest contents. The chest receiver resolves to the generic art placement. |
| FFV guarded chest continuations | 31 | Success awards the generic chest contents. The other branch resets only the tile animation linked to that chest lid. |

The six-game native event trace also confirms that
`EventActionScript.RunScript` stores its requested name and that
`EventProcedure.EventRunScript` supplies the actual loaded script name
to the interpreter before execution. The visible page remains the
presentation anchor for the existing dialogue cues.

## Opening transitions and establishing shots

The local `opening_family.py` enumerates the 52 visual and native-call
bodies in the primary opening families. The opening tables above and the
rows below cover their main cuts, ordinary handoffs and remaining exact
presentation questions. Adjacent chapters still have their own audit.

| Game and stage | Reviewed material and proposed wording |
| --- | --- |
| FF1 crystal sequence, `Map_40000/sc_e_0001_5` | The first puppet plays actor 1 before the white fade. Its installed effect prefab contains separate red, blue and green crystals, lights and stars against a black layer. “Red, blue and green crystals shine among points of light. The screen fades to white.” Use once before the handoff to the Overworld. |
| FFII Overworld handoff, `Map_10010/sc_e_0001_2` | The authored camera track pans between its origin and the new view before a white fade leads back to the opening text. Preserve the text. A short cue can describe the pan and white fade before the next page. Terrain detail needs the exact full view. |
| FFII transfer, `sc_e_0001_6` on `Map_10010` and `Map_40001` | Both bodies change saved party membership and transfer to the Altair room. They carry no visible character action. The room, healing effect and subsequent reunion have their own records above. |
| FFIII shadowed cave, `Map_30011_6/sc_e_0001_5` | A half-opacity black overlay darkens the cave while the native prologue displays the adventurers' exploration text. The four visible placements and fog use the cave cue already listed above. The later fade returns to the prologue map. |
| FFIV Baron entrance and corridors, `Map_20011_1/sc_e_0001_8`, `Map_20011_2/sc_e_0001_9` and `Map_20011_3/sc_e_0001_10` | Camera and actor tracks continue the ordinary escort through Baron. The dialogue in the third corridor identifies Baigan's departure and the destination. The throne-room helmet gesture remains a separate cue. |
| FFV Lenna after the takeoff, `Map_20250/sc_e_0001_3` | Lenna follows the departing party with the camera and calls out about the wind and her father. This is the reaction to the Wind Drake shot above. Keep the native line and avoid repeating the takeoff. |
| FFV first campsite, `Map_40000/sc_e_0001_5` | The ground shakes. Boko, actor 22, lowers and raises his head in the repeated three-frame nod and uses the surprise pose across the hop. The other track uses a one-arm pose at 43 and a two-arm pose at 45. The decoded custom one-arm clip uses a mirrored right-hand frame. “Boko bobs his head and hops as the ground shakes” covers the visible reaction once. Confirm the other actor's live placement before naming it. |
| FFV Overworld cut, `Map_10010/sc_e_0001_7` and the `Map_10010_1` alias | The world view turns and moves in two native tracks. The first map has a separate ochre Ship Graveyard wreckage prop. “The view turns and glides over the world toward the wreckage” is a candidate where the location is in view. Inspect the alternate map's rendered prop before applying the same wording there. |
| FFV end of the opening, `Map_10010/sc_e_0001_9` | The script sets transportation 3 at (157,150), which the native table identifies as Boko. Translucency and the default pose bridge into the player's travel. A single appearance cue after the fade can identify the yellow chocobo and mounted party if both are in view. |
| FFVI Narshe cutaway, `Map_20010/sc_e_0001_1` | Two helmeted guards flank the group of townspeople. A man turns through the two `Angry` instructions at 61 and 65. The white-bearded man in blue holds `CloseEyes` at 81. The native opening text supplies historical context while this cut shows the town. “Two guards in pale helmets flank the townspeople. One man turns sharply and an older man closes his eyes.” The exact expression frames for the first man remain to verify. |
## December 14 FFVI opening and Figaro scenes

The opening now describes the changing views, townspeople and jester, the
three Magitek riders and their snowy march, the Narshe defenders, and the
frozen Esper encounter. The early field cues describe Arvis and the crown,
Terra's pursuit and fall, the memories, Locke's entrance, and the moogles'
arrival and defense formation.

After the Guard Leader, the descriptions follow Locke as he reaches Terra,
carries her into the passage, sets her down, and walks to and operates the
switch. The cliff opens and closes on its native tile animation. The return
to Terra and the characters' reactions and movements are also covered.

The throne room cues describe the first audience, including the approach,
the bows and changes in position, the king raising a finger, and Locke
walking out. After the High Priestess begins her first conversation, the
flashback cues describe the brothers moving across the room, turning,
winking, lowering their heads and parting. The final fade returns to Terra
facing the High Priestess.

The sources are the shipped interpreter scripts, scene placement and sprite
records. The observer uses exact map, script, actor and instruction tuples
in `src/core/field/ff6_opening_scene_cues.inl`. The existing field event
generation cancels old cues on map changes, battle entry and skipping.
Movement requires a changed actor position and drawn sprite. The tile cue
requires a changed animation frame. The shared title demonstration stays
silent based on the native advertisement flag. The instruction lookup
searches a presorted actor slice before reading the current script.

The native-source comparison matched all 89 authored cue triggers and their
qualified sprites. The scene replay exercised all 89 productions and all 12
locales, including wrong instructions, missing draw and movement, covered
fades, repeated clocks, title-demo suppression and skip cancellation. These
are offline checks. In-game timing around dialogue and fades awaits gameplay
confirmation.

### Kefka's first visit, audience and attack on Figaro

The first visit starts when a soldier reports Kefka's arrival in the throne
room. The next script follows Kefka and his escort through the gate. A
separate courtyard conversation stages Edgar walking toward Kefka and
stepping away, and Kefka turning and laughing. The approach cues cover the
messenger, Kefka's walk and gestures, the soldiers brushing his boots, and
the guard making way. Exact anchors are map 34 in
`sc_e_0029` and map 21 in `sc_e_0029_1` and `sc_e_0032`.

The player's December 14 log records the native reports and dialogue on this
route in the earlier build. That build had no cues for these scripts. It
loaded at the Item Shop after the earlier audience and flashback. The new
source comparison and offline replay exercise all 105 opening and Figaro
animation cues in 12 languages. A field replay with native speech output remains the check for
actual cue delivery and timing in play.

The live Figaro log identifies the audience's first page at 3504.984 and
Kefka's final threat at 3599.968. The five scene phases now use their
first visible dialogue pages after the native actor tracks complete.
They cover the soldiers' formation, Edgar stepping forward, looking
aside and retreating, and Kefka turning back toward Edgar. The departure
and the alternate laugh use their own motion commands.

The sequence after Locke's rest scene uses map 30, then maps 27 and 21
for Edgar waking, the courtyard flames, and Kefka's advance. The same
sequence describes Edgar's leap, the chocobo escape, the mechanism room,
and the castle sinking. The pursuit describes Kefka getting back to his
feet. Edgar's battle jump follows the native completion of battle effect
2043 and precedes Locke's first page in `sc_b_0036`. Each new phrase has
all 12 locales.

### December 14 scene delivery diagnosis

The six-game offline comparison checks 430 registered animation rows
against their map, instruction, puppet assignment, actor atlas where
applicable, and localized speech. This found 11 impossible Ronka
bindings. Eight King Tycoon rows expected a ship atlas instead of
`mo_ff5_n012_c00`. Three Exdeath rows also expected a ship atlas instead
of `mo_ff5_n001_c00`. The replays now supply the native character art
independently of the cue table and reject the former artwork.

The earlier 6,110 count was the fixed script inventory. Its 5,277
unresolved entries have no verified speech timing. Passing the source
comparison confirms what the hook is supposed to recognize. It leaves
native delivery and the unresolved scene inventory open. The saved
owner logs identify the contacted scenes, installed hook counts and
already submitted speech. They cannot expose the first failed render
check on each previously unspoken action.

A staged FFV File 2 uses Ronka Ruins Level 5, map 305, PointIn 12, one
walkable tile south of the chamber trigger. The file round-trips through
the save envelope and preserves the original files. The boss-clear
gate is set and Galuf is active in the four-person party. The save
has not been installed or loaded by the game. The local workspace
evidence is in `../tools/ffpr-scene-checkpoints-20261214`.

The local FFV and FFVI installs match the checked candidate
`d72e579a44814ccc279d47e91569636cdb44c3756bc4b9c928a60b91b2c0beae`.
Nine offline checks passed, including the 105-cue FFVI replay, the
dialogue and boss detours, the party gate, and the NPC labels in 12
locales. The offline host resolved and forwarded all 47 exports.
Defender reported zero matching detections for the 22 exact payload
files. Each install preserved 27 protected file states. The detailed
local receipt is `build_check/ff6-party-switch-20261214/verification.json`.

### December 14 Narshe map and particle timing

The earlier scene lookup required the alternate mine map IDs 632, 633
and 637. In the opening, the normal exits take the player to 323, 324
and 317. The same native map assets contain the same scene bodies and
place the same puppets. Five existing cues now accept both verified IDs
at the original animation instruction. They describe the mine door
shaking, the armored riders going through it, the keeper approaching,
the approach to the frozen Esper, and the guards closing in on Terra.
The alternate IDs are scoped to those exact cues. The Ronka escape
and Warring Triad comparisons found other copies of the geometry, but
their native scene transitions already select the registered map IDs.

The Narshe light effect `ef_ff6_e_004` has a minimum emitter start delay
of 0.25 seconds. At 120 input frames per second, the former 16-read
limit ran out before the first particles could appear. The specific cue
now observes for up to 0.75 seconds, still ending as soon as the particles
are visible or the active scene ends. The offline replay gives the cue
30 frames with no particles, then verifies the first visible frame
speaks. It also verifies all five map pairs and an unrelated map.

The timing investigation distinguishes these failures in existing cues
from the scripts that never received a cue. The offline results cover
the tested action paths. Audible confirmation remains open.

The focused build, scene replay, dialogue replay, Storyline runtime and
save-load checks passed. The isolated smoke check resolved and forwarded
47 exports. Defender reported no threats for the 22 unchanged payload
files. The scanned candidate is staged while the player continues in FFVI.
The local evidence is under `build_check/scene-dispatch-20261214`.

### December 14 Mt. Kolts, Returners and Lethe

Mt. Kolts has field cues for the sightings, confrontation and aftermath, and battle cues for Sabin's entrance and the party's removal. Both Returners continuations describe the wounded messenger entering, collapsing and the characters moving in response. The Lethe field cue follows Ultros's visible approach. The river battle cues follow his scripted retreat and the rafting party's actions, with ordinary attack names coming from native battle speech. Offline source verification matched 30 field timing bindings and nine synchronized battle pages against the native instructions and 12 speech catalogs for these additions. Runtime audio confirmation is a separate check.

### December 14 Banon's Narshe approach and the mine light

The player log identifies the initial refusal in Narshe as `sc_e_0088`.
Ten cues follow the guards' approach and retreat, the party spreading out,
Banon and Edgar being driven back, and the second confrontation. The mine's
`sc_e_0090` has three cues for the light tracing the route and the party
stepping out and regrouping. The extracted field source matched all 13
instruction and puppet bindings. All 12 speech catalogs have the new lines.

In battle, the native post-change pages of `sc_b_0067` and `sc_b_0071`
describe Locke's visible merchant and soldier outfits. The initial theft
message supplies no advance description. These cues cover the visible
result of the change. The moment-by-moment effect animations still need
asset and timing verification.

## December 22 Research Facility animation timing

The FFVI log from session `70450421` records the departure description
as a prefix to Locke's page at `70920.937`. Both animation descriptions
in Research Facility map 403 used that scene's dialogue producer.

In `Map_30521_8/sc_e_0402`, the Esper tracks put magicite into view just
before the first flash at instruction 8. The description now uses the
existing native flash cue. After Kefka's warning, distortion begins at
102. The parallel escape tracks follow. Celes's movement at 946 gives
the departure cue its first drawn displacement while the soldiers
move with her. Their hides precede Locke's page.

Both bindings use the existing Visual descriptions setting, active field
event checks and once-per-event ownership in `scene_effect_cues.cpp`.
The movement check expires after half a second or when the scene ends.
The dialogue pages use ordinary speech and on-demand speaker descriptions.
The wording and all twelve translations come from the existing catalog.

The offline checks exercise the native cue bindings and both former
dialogue pages. The player log and local build receipts are under
`build_check/factory-animation-timing-20261222`. Gameplay confirmation
of the new timing is pending.
