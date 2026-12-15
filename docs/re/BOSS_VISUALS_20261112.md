# Boss animation speech in FFIV, FFV and FFVI

## December 15 FFV ending report battles

Four noninteractive battles show a fighter demonstrating a technique
for their current job. The ending action script opens a bounded pose
observation on the native battle thread. The observer consumes one
drawn attack, casting or skill pose per battle. Readiness, battle exit
and the description setting gate the observation.

The enemy fade uses the exact ending command's stack. Readback records
its first partial tint and confirms the body of enemy 514, 515, 516 or
517 in the current battle before speaking. There is no retained sprite
object or queued read. The two sprite magnifiers observe the native
sprite assignment in their prefab Start methods. Effects 331 and 332
use the existing loaded-effect activation callback. Descriptions use
the visible form and sequence. Points and totals come from the visible
report panel through its own state entry. See the [ending coverage and
verification](VISUAL_DESCRIPTIONS_20261119.md#four-scripted-battles-and-results-in-the-ending).

## Queued December 10 FFV Castle Exdeath Gilgamesh

The owner reports missing battle animation and transformation descriptions.
The prior audit identified the native morph line. Replay the encounter
to identify the visible form change and any other actions whose visuals
carry information beyond the game's normal battle announcements. Time
each needed cue from its verified animation onset. This belongs to the
[Castle Exdeath Gilgamesh scene](VISUAL_DESCRIPTIONS_20261119.md#queued-december-10-ffv-castle-exdeath-gilgamesh-scene)
after the six-game Storyline audit.

Castle Exdeath starts encounter 473 with enemy 373 and artwork 266.
The morph dialogue runs in its original AI command. Battle script
`sc_b_0124` uses the dedicated `GilgameshChange` command to create
enemy 334 in slot 5, with artwork 267. The native routine yields with
result 1 while the request is busy. The mod reads after its completed
result and requires the new slot, artwork and drawn body. A bounded
main-thread check can cover the remaining first-render delay. The cue
describes the extra arms and blades, and its pending read ends with
the battle. On-demand appearance continues to use the live sprite.

## Queued December 7 FFV Metamorph transformations

In Ghido's Cave, the owner reported an undescribed Metamorph animation.
The FFV game log (session `369710640`, part 0) speaks the enemy name alone
at 370074.968 and 370166.546. Its existing sprite description covers the
robed base form.

The installed battle data gives four Metamorph variants (141 and
472–474) the same base sprite, asset 130. Their AI selects a visible form
change on the second turn through abilities 845–853 and restores the base
form through 857–860. Both use the native deformation function (type 73,
visual 101). The selected bodies include summon and enemy sprites. The
current deformation descriptions omit all four Metamorph variants.
[Pixel Remaster encounter reference](https://www.soloplayguide.com/games/final-fantasy-v-pixel-remaster/guide/41-ghido-s-cave).

Describe the visible transformation when it starts and identify the new
form when the game shows it. Describe the reversion at its own onset.
Verify the visible timing, all four AI variants, repeated changes, and the
return to the base sprite through the normal battle path. Use the actual
displayed sprite to identify the form. Detailed animation timing remains
unverified. Hold implementation with the queued description work.

## December 4 FFV Atomos party status

The current FFV log, session `105797515`, records repeated separate Atomos
pulls and Wormhole at 117852.156. The individual animation progress value
restarts on each pull. `Current.AtmosAct` at RVA `0xD7AAD0` compares the
player body mesh's committed local X against `-100`, after applying any
additional script movement. The installed `AtomosMove` provider at RVA
`0x5F0620` supplies the eligible fallen players and their first visible
drag position. Party status reports how far that player has moved from
that position toward the Wormhole boundary. It reads the rendered body's
current position at the time of review. The value is appended after the
status effects in all the existing party readers. It is omitted until
Atomos selects that player and after revival, withdrawal or battle exit.
100 percent means the body has crossed the game's strict boundary.

The readout is available with automatic animation descriptions off. At most
four start positions are retained for the current battle. Native objects
are read by their battle owner and no observation runs on a worker. The
two focused checks cover the progression, the native boundary, the
visibility and lifecycle gates, the status-line order and all 12 locales.
Both checks passed offline, and the verified build is installed in FFV.
Gameplay confirmation is pending.
[Installation evidence](../SECURITY_AND_DISTRIBUTION.md#december-4-ffv-barrier-tower-and-battle-feedback).
[Queued victory scene coverage](VISUAL_DESCRIPTIONS_20261119.md#barrier-tower-antenna-scenes).

## December 2 FFV Archeoaevis defense shifts

The player's FFV log records the guardian's opening fight without a phase
cue. The story dialogue introduces its ability to change weaknesses.
The first three phase transitions use abilities 833, 834 and 835 to apply
parties 602, 603 and 604. The fresh bodies 302, 303 and 304 replace bodies
301, 302 and 303 in order. The four phases use different elemental defense
groups and the same gold and pale olive sprite, asset 262, in the same
formation slot and position. The native flash state alternates the active
body. The cue describes the defense change and makes no claim about a
visible color change, a perceptible flicker or individual elements.

The existing replacement observer queues “Archeoaevis changes its
elemental defenses” after the matching new body draws. The effect of the
native fourth-phase defeat and revival continues through the native battle
message. The offline fixture checks all three swaps, the draw gate, the
revival and wrong-body exclusions, and all twelve locale entries.

## November 27 FFV Atomos and Magnet

Atomos's fallen-target action 1140 uses its FFV calculation provider.
The provider's completion loop advances with Unity's delta time and
requests lateral Event offsets. It selects eligible fallen units before
motion begins. `BattleSpriteEntity.UpdateEntity` applies the change to
the battle transform and records the applied offset. The observer speaks
after the first advancing offset commits on a currently drawn body.
It uses at most four targets and retains only offsets and native identity
values. A stage-only, zero-progress or hidden update cannot announce a
pull. Repeated frames in the same action remain quiet. Battle teardown
retires all pending presentation.

The encounter script's separate `Current.AtmosAct` checks the active
battle and empty execution stack, then consults the Wait-mode menu and
the fallen targets' applied path toward the native threshold. It can
request Wormhole after the drag. The cue follows the motion producer and
does not depend on Wormhole or an estimated countdown.

The Steam log shows Liquid Flame's humanoid, hand and vortex descriptions
played in the reported fight. It also shows Magnet's name without an
accessible result. Native ability 483 checks the first selected party
member's formation and moves a back-row target to the front. A front-row
target stays in place. The FFV-specific result observer uses the concrete
battle-unit parameter overload and reports the target's committed row or
that they were already there. The party's Row command has a separate
ability identity and retains its own behavior. Both results use the base
battle speech stream and all twelve locales.

The native-detour fixtures exercise delayed commit, actual draw, repeated
motion, a new pull and teardown. Magnet checks cover both row outcomes,
an unchanged back row, repeated callbacks and the separate Row ability.
The fixtures run offline. [Delivery evidence](../SECURITY_AND_DISTRIBUTION.md#november-27-ffv-scene-timing-and-magnet)

## November 27 FFV Liquid Flame transformations

Liquid Flame's three counter paths use the same native party replacement
function. Abilities 619, 620 and 621 lead to the humanoid (party 445,
enemy 290, art 253), the hand (654, 291, art 254), and the vortex (655,
292, art 255). Every form can change into either of the other two.

The descriptions already identified the three incoming shapes in all
twelve languages. The FFV observer previously decided whether to speak
before the native callback finalized the replacement. During that point
the flashing sequence can still show the outgoing body or leave the new
one waiting for its first draw. FFV now uses the existing post-completion
observer. It checks the current enemy list for the exact incoming unit
and queues the description only when its body is drawn. The observation
can run for up to four frames and retires at battle teardown or when
Visual descriptions is turned off. It retains an identity and a cue key.

The offline playback check covers all six ordered changes, all three
same-form cases, late drawing, a different roster, teardown, and the
setting off. The available Steam logs show the observer installed.
Gameplay confirmation of spoken timing is pending.

## November 27 FFV boss animation audit

After installing the Liquid Flame fix, the follow-up joined all 383
monster AI scripts, 42 encounter scripts and the common battle script
with the ability, function, monster and formation masters. It checked
2,816 field scripts for boss calls and found 51 calls to 49 formations.
Those formations, boss-score variants and authored encounter assignments
formed a 120-formation review pool out of the 658 formation rows. This
pool includes repeat, optional and scripted variants.

The review followed multi-ability counters as well as ordinary actions.
It checked 67 sprite actions, 23 party replacements, 36 monster swaps,
44 enemy additions, and the encounter scripts' bespoke movement and
effects. It compared changes against the reviewed art and the native
English messages. The shipped cues remain localized in all twelve
languages.

| Added cue | Verified trigger and presentation |
| --- | --- |
| Siren's blond hair and blue dress return. | Ability 611 commits art 250 after her undead phase. Her earlier undead transformation retains its native line. |
| The soldier changes into a huge steel claw on two legs. | Ability 819 uses effect 103 to reveal Iron Claw, art 227. Native dialogue identifies the bounty hunter. The cue describes the visible body after the sprite commits. |
| The old man flickers into a blue dragon with pale green wings. | Alte Roite's ability 639 replaces him with Jura Aevis, art 263. His native text introduces the change. The cue waits for the actual new body. |
| The fallen Gargoyle flickers back into view beside its partner. | The survivor uses ability 822 and party 601. Both restored bodies must draw before the one revival cue. |
| A blue flower appears beside the Dragon Pod. | The FFV add-enemy action finishes its appearance animation. The observer checks the actual live slot, the matching Flower identity and the drawn body. A failed add or repeated completion stays quiet. |

Wing Raptor, Sandworm's resurfacing and the Neo Exdeath body reveal
already have cues. Native messages cover Twintania's charge,
Archeoaevis's revival and the Void engulfing Exdeath. The additional
Archeoaevis, Carbuncle, Melusine and Bahamut mode rows retain the same
sprite. Wendigo and Pantera's selector updates change eligibility and
health on the existing roster. They provide no basis for revealing the
real target in narration. Timers and ordinary named attacks keep their
native feedback.

Atomos's drag remained open in this pass. The follow-up above binds its
cue to the applied motion of the rendered battle body.

The production-detour fixture runs all five additions against their
native timing, live roster and locale requirements, and retains all six
Liquid Flame transition cases. Installed in FFV. Natural-play speech
remains to confirm. [Delivery evidence](../SECURITY_AND_DISTRIBUTION.md#november-27-ffv-boss-animation-audit)

## November 24 FFIV Leviathan windup

The owner's FFIV log reads the attack name at `160476.812` and `160604.968`.
The preceding silent sprite change had no cue. In `sc_ai_190_Leviathan`,
ability 368 uses function group 212 to shake and swap to the lower-headed
sprite (206). The encounter pauses before it runs Tidal Wave (133). Later,
ability 367 uses group 211 to bring back the upright sprite (208).

The existing visible sprite-completion observer now queues concise cues
for both poses in all twelve locales. A first-turn upright reapplication
produces no cue when the sprite is already upright. Leviathan's attack
name continues through the native battle message reader. The offline
fixture exercises the matching action, same-sprite suppression, and
native completion on the production detour. This FFIV build also carries
the pending Asura face wording below.

## November 24 distinct incoming boss forms

The owner's FFIV log records the same “Asura changes faces” announcement
at `159585.250`, `159595.078` and `159603.578`. The three faces were already
visible to the observer and shared a single sentence. Each cue now briefly
identifies the incoming expression and color. The native Asura encounter
and the installed sprites provide the following mapping.

| Incoming face | Native asset and mode | Automatic description |
| --- | --- | --- |
| Calm | 212, mode 1 | Asura turns her calm, pale face forward. |
| Angry | 213, mode 0 | Asura turns her angry red face forward. |
| Grinning | 214, mode 2 | Asura turns her grinning blue face forward. |

Both the regular action and the counter can reveal each face. The native
command may later update the AI mode while keeping the current sprite.
The existing presentation guard and completion timing still apply. The
focused fixture runs all three faces through both action paths and checks
their follow-up mode changes, queued timing and 12 locales.

The current cue catalog across all six titles was reviewed for the same
wording gap. In FFVI the Ifrit and Shiva swaps now include their crouched
or floating posture and distinctive sprite details. Chadarnook's demon and
goddess cues now identify visible features of the revealed painting form.
Future transformation cues should briefly identify the new visible form,
stance or expression. Use existing native announcements when they already
identify the new form. Invisible AI state is outside visual narration.

## November 23 FFV Neo Exdeath reveal

The final battle's `sc_b_30601` gives the native speeches before replacing
Exdeath with party 608. The authored reveal observes the later
`Current.NeoExDeathMove` command after the native replacement loads. It
uses the existing ready battle state and reads at most nine slots on the
owner thread. Enemy 388 carries the visible body. The other targetable
parts use transparent art. After the body is drawn, the description
queues once per encounter with the Visual descriptions switch enabled.
The command's native return is preserved. The fixture covers a closed,
hidden, disabled and repeated reveal with a fresh battle state.

## November 23 FFIV Elemental Lords rematch

The owner's Giant of Babel log announces the rematch and its generic
Elemental Lord target. It has no description for any of the three enemy
swaps. The encounter starts with Scarmiglione and uses party replacements
541, 542 and 540 to reveal Cagnazzo, Barbariccia and Rubicante in that order.

FFIV's `BattleFunction37.ChangePartys` alternates the old and new bodies.
`StartEnd` queues destruction of the outgoing body as the swap completes.
The old check ran before that cleanup and depended on same-frame renderer
visibility. The FFIV cue now uses that completion as its trigger. On the
owner thread it checks the current battle status list for the exact incoming
unit and its drawn body, for up to four frames. It reads the existing list
directly, preserves only an identity across frames, and cancels on teardown,
an enemy list change, or when Visual descriptions is turned off. No new
hook, game-object allocation, or ongoing frame reader is needed.

The three cues describe the flicker and the new art in every game locale.
Cagnazzo arrives crouched in foaming blue water, Barbariccia appears inside
a pale wind spiral, and Rubicante appears with his red cloak open and one
hand raised. Native attack announcements retain their existing producer.
The focused fixture runs all three transitions with delayed drawing and
checks one queued cue, the switch, roster changes and teardown.

After the results, the same log records the four farewell lines from
`85768.687` through `85777.078`. The defeat scene was a separate omission
in the audit. Stairwell map 248's `sc_e_0071_1` plays four particle effects
as the speaking actors disappear. The new calls use the existing visible
field-effect producer. Each begins on its own authored action and queues
behind the line that precedes it.

| Lord | Effect actor and animation instruction | Verified effect details |
| --- | --- | --- |
| Scarmiglione | 11, 67 | Dark smoke and rings in asset 260. |
| Cagnazzo | 12, 80 | Blue foam and splashes in asset 261. |
| Barbariccia | 13, 93 | Green wind and glow in asset 262. |
| Rubicante | 14, 105 | Fire rings and glow in asset 263. |

All four action bindings, installed effect assets, and the 12 translations
per cue were checked offline. Audible confirmation is pending.

The FFIV log at 14413–15138 shows Barbariccia's attacks and the
wind warnings after attacks hit the barrier. Her encounter script
changes the sprite on abilities 318 and 317 without a matching
message. The later mode reset on 319 carries the normal sprite.
This is the primary replay case.

## Script evidence and coverage

The installed asset audit examined the 257 FFIV, 383 FFV and 430
FFVI monster AI assets, and the 13, 42 and 52 encounter scripts.
The audit matches master monster, ability and function records
to the encounter branch, native text and presentation producer.
The extracted scripts, messages and native traces are workspace
research outside Git under `tools/boss_visuals_20261112`.

| Game | Confirmed silent visual changes covered in source | Native context retained |
| --- | --- | --- |
| IV | Barbariccia's wind, Mom Bomb's swelling, Octomammoth's silent tentacle losses, Cagnazzo's water receding after the wave, Rubicante's cloak, Odin's sword, Asura's faces and the elemental lords' silent replacements. | Mist Dragon has a native message for each form. Cagnazzo's buildup, lightning break and shell defense have native messages. The near-final Octomammoth change and the scripted Rubicante encounter use their native messages. |
| V | Wing Raptor opens or folds its wings. Liquid Flame changes among three distinct images. Sandworm's resurfacing is tied to a verified position change and the native emergence script. Archeoaevis's first three phase changes each announce the elemental defense shift. | Wing Raptor's counter warning follows an attack. Gilgamesh's morph, Twintania's charge and Archeoaevis's revival have native lines. |
| VI | Ymir and Angler Whelk withdraw and reappear. Chadarnook's recurring switches expose the demon or goddess sprite. Ifrit and Shiva switch places. Opera Ultros moves between positions. | Ymir's short cry stays in the native message reader. Chadarnook's opening exchange and Ultros's first spoken entrance stay with the game. |

## Runtime ownership

December 14 FFVI shell fix. The no-select condition provides its current
sprite directly. A successful Ymir or Angler Whelk emergence changes
the standing animation on the first native clock, when Unity can
still report the head as undrawn. Speech follows that committed
animation. Withdrawal still requires a visible head before the
transition. The native detour regression covers both head IDs,
repeated state, and an initially undrawn reveal.

IV and V bind type 45 to `BattleFunction24.Create`. FFV also uses
`DeformationEnemyFunction.Create` for the Wing Raptor master changes.
The corresponding native staging call supplies the requested art.
`ExecuteChangeSprite` or `ExitChangeSprite` must finish installing that
different art on the same visible body before the mod queues speech.
FFIV folds those two completion methods into one body. Each battle
can retain eight copied identity records. The party-change completion
checks the old body has left and the replacement body is visible.
The presentation check rejects same-image requests. Exact encounter and
action parameters preserve native context where it describes the change.

VI observes the transition to a verified no-select emergence or
retreat pose for the two head sprites, the two espers and the
dedicated Opera Ultros effect. The Chadarnook script's
native alpha write identifies the revealed body. Its shadow write
has no cue. The observer resolves that body in the native enemy
array only on the matching script's reveal and limits the read to
nine slots. Sandworm verifies the same enemy body's displacement
and waits for the emergence operation to progress.

All observers run on the owner thread after BattleStart. Battle entry,
battle end and title close the gate. There are no update-loop hooks,
new workers, retained engine objects on workers or game-thread waits.
Cues enter the normal queued speech producer. Every cue has all 12
game locales and follows the existing Auto/manual language setting.

## Verification

The focused policy fixture passes exact forms, mode-only and same-art
rejection, native-message precedence, and all 12 localized entries for
each of 29 cues. The linked build, entry and feedback fixtures,
8,427 native name checks, isolated smoke and exact-payload scan
passed. The installed FFIV, FFV and FFVI payloads match the scan.
[Delivery evidence](../SECURITY_AND_DISTRIBUTION.md#november-12-ffivvi-boss-animation-cues).

Gameplay confirmation is pending. On the next relevant encounter,
listen for Barbariccia's wind rise and fall, Wing Raptor's wings
opening and closing, or Ymir's head withdrawing and emerging.
Each visible change should speak once when it happens. For Mist
Dragon, listen for the game's form messages without an added cue.
The offline checks cover form selection and the native battle-entry
sequence. Audible timing and native-frame responsiveness require gameplay.

## November 13 missing cloak and wing announcements

The installed FFIV DLL included the first feature. Its log confirms the
old observer registered, then reports Rubicante recovering 3,216 HP with
neither cloak cue (session 26532, lines 279–281 and 19078). The provider's
type-45 branch goes through BattleFunction24 in both games. FFIV Create
is at RVA `6D5D50`, and FFV Create at `7356B0`. It uses Value2 as a sprite
asset and Value1 as an AI mode. FFV type 73 instead uses Value1 as the
replacement monster ID, Value2 as the effect, and Value3 as the mode.
The original reader watched the latter class for both routes and lost a
pending cue when the earlier animation reapplied the previous art.

Rubicante's repeatable fight uses abilities 336 and 337 for opening and
closing. Its mode resets can also request the closed form. The other
scripted encounter retains its accompanying native dialogue. The fix
preserves same-art silence and observes the finished body presentation.
No new per-frame callback or native state write is involved. The
production-detour fixture exercises staging, completion, omitted writes,
hidden art, repeated art, teardown, native dialogue precedence and both
FFV action families. FFVI's separate pose and alpha producers did not
use the affected hook. No matching FFVI fight was present in the actual
game log. [Delivery evidence](../SECURITY_AND_DISTRIBUTION.md#november-13-ffiv-and-ffv-boss-sprite-correction).
