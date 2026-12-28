# Equipment, shops and result detail follow-up, October 13

Implemented, offline-verified and deployed/hash-verified in all six games.
The user confirmed Verbose/Brief modes work on October 13. Other new follow-up cases remain pending.
Sol owns implementation, native investigation and verification. No game was launched or probed.

## FFV Gold Hairpin and the field Magic menu

The December 4 screenshot shows Lenna’s field Magic menu displaying
**MP Cost 4** for Cure with the Gold Hairpin equipped. The FFV log records
the equipped Hairpin and the matching spoken cost. The unadjusted field
value is a known game display limitation. The mod reports the displayed
number. The owner’s battle screenshot displays Cure at **2 MP**, and the
log reports that value at 116883.031 and 116963.031. The FFVI field
ability reader likewise uses the rendered MP value. This check covers
the menu display and speech.

## Queued December 11 FFV shield chooser speech during opening

In the field Equip menu, the owner reports that holding Up as the
left-hand shield chooser opens repeats “Empty” while items are highlighted.
After the list settles, it announces the highlighted item during both
single steps and rapid navigation with the arrow held.

The installed FFV log records “L. Hand: Empty” at `55735.390`, then
“Artemis's Bow” at `55735.562`. Nine “Empty” announcements follow from
`55735.765` through `55736.687`. The next announced row is Leather
Shield at `55736.859`, followed by the expected shield names. The
sequence recurs at `55782.453`–`55783.328`, and the preceding rotated
log has another occurrence at `55277.156`–`55278.468`. The log captures
speech and does not establish which item was highlighted at each repeat.

Replay the field Equip replacement chooser immediately after changing
from a right-hand weapon to an empty left-hand slot. Hold Up during
opening and continue through the settled list. Check which rendered row
owns focus as the chooser opens and as held input advances it. Each
readout should follow the actual highlighted item. A genuinely empty
slot or row should still say “Empty”. Check rapid navigation after the
chooser settles and repeat the same entry using single presses.

## User screenshot evidence: FF2

The replacement chooser selects Spear (quantity 1) for Leila's right hand, currently Dagger.
Its character comparison panel shows actual before/after numbers as well as arrows:

| Statistic | Before | Proposed | Visible arrow |
|---|---:|---:|---|
| Attack | 26 | 30 | Green up |
| Defense | 21 | 21 | None |
| Magic Defense | 39 | 39% | None |
| Accuracy | 68 | 68% | None |
| Evasion | 59 | 53% | Red down |
| Magic Interference | 56 | 91 | Red up |

The percentage suffix is printed after the proposed value where shown; it applies to
that statistic. An increase in Magic Interference is undesirable, hence the red up arrow.
The bottom panel in the first screenshot is the item's own bonuses: Attack +11,
Accuracy +55, Evasion +2, Magic Interference +40. Those are not the replacement's net
changes (+4 attack, -6 evasion, +35 interference). The second screenshot changes only
this bottom panel to "A metal-tipped spear." The native Q / controller X/Square toggle
owns which panel text I reads.

The separate slot screenshot selects Dagger in R. Hand. L. Hand (Favored Hand) contains
Mythril Sword; Arms None, Head Gold Hairpin, Body Silver Cuirass. Current character
stats are Attack 33, Defense 21, Magic Defense 39%, Accuracy 68%, Evasion 59%, Magic
Interference 56. There are no proposed values or arrows here. Its bottom item panel
shows Attack +7, Accuracy +65, Evasion +2, Magic Interference +5. Slot focus must never
announce character comparisons: slot label plus item name with Autodetail off; those plus
current bottom panel with it on; I reads that panel in either case. The user's subsequent
screenshot shows R. Hand, L. Hand (Favored Hand), Arms, Head and Body as rendered text.
The displayed Favored Hand qualification belongs in the automatic slot readout in both
Autodetail states, including when both hands contain the same weapon.

Layout: the left menu has Items, Magic, Equip, Status, Formation, Key Terms,
Configuration, Quick Save, Save, Load. The top equipment commands are Equip, Optimal,
Remove All. In the replacement screenshot the inventory shows Mythril Spear 2,
Mythril Mace 3, Battle Axe 1, Longsword 1, Spear 1, Longbow 2. The right panel shows
Leila, the right-hand item being replaced, her sprite and her other equipment.
The comparison is below those panels; the switchable information panel is beneath it.

## Reader ownership and controls

- EquipmentInfoWindowController.SelectContent owns slot focus; set Focus::Slot before
  the original and read the rendered partText, optionText and equipTextView.nameText after
  it. FF5/FF6's displayed bothHandsText is also retained; hidden qualifications are omitted.
  Native nested
  EquipmentStatusController.SetDifferenceData callbacks cannot disclose deltas here.
- Replacement SelectContent / SetDifferenceData captures bounded rendered comparisons
  into the shared Information buffer. Arrows review it; WASD keeps native selection.
  Normal controller D-pad/left stick remains native selection; controller mod-mode
  D-pad/shoulders review the buffer. I/right-stick up/West details reads the current
  information panel, including while comparison capture/worker assembly is pending.
- Controller scripts may be disabled without hiding their graphics. Container ownership
  uses live active hierarchy; text/image eligibility still checks the renderer.
- Capture uses the shared 0.5 ms elapsed budget between native calls, at most 64 stat
  rows; only owned strings enter the review worker. Highlights/close/settings cancel
  obsolete capture/publication. No worker wait or new speech deduplication is added.
- Shop focus uses name only when Autodetail is off, name and its actual displayed
  ShopInfoView.descriptionText when on; I reads that same current toggled panel.
  Existing native item-index event guard remains. Shop party comparison supplies
  stronger/weaker/equipped/impossible icons, not numeric before/after statistics.
- Items -> equipment-details is a real native path in all six games, not only FF6.
  ItemWindowController.EquipmentInit activates it; UpdateView reaches detail SetData,
  SetPage refreshes the current page, and state Equipment is 7 in KeyInput UI.
  The extra buffer contains visible status, ability, magic and elemental-icon rows,
  plus the current parent description. Attribute SetAllContentEnable/SetEnableAttribute observe highlighted icons;
  disclosure also requires their rendered image. Four lists are bounded to 64 rows
  each, icons to 16 per row and observed row masks to 128 entries/scene. FF1–FF5 change icon color; FF6
  swaps enabled/disabled sprites. Gray icons are not item properties.

Exact all-six native/schema exports remain local in ignored build_check/re/:
ffN_equipment_schema.txt, ffN_equipment_detail_schema.txt,
ffN_equipment_party_airship.txt and ffN_vehicle_input.txt. The latter two exports
were produced by bounded Capstone reads of named, matching-dump native functions;
no whole-scene capture or runtime inspection was used.

## Battle party queries

BattlePlayerInfomationController.Initalize, UpdateView(players, isTarget), and
SetFocus(player, focused) identify the current native party owner and acting player.
Read its active ordinary/target rows and rendered name/HP/MP/condition graphics;
never use hidden parameter values as substitutes. H matches the native focused or
executing player. Number keys preserve list slot indices even if an intervening row
is hidden; cycles skip those empty slots. Party row count is bounded to nine.

## December 28 FFVI Esper spell focus

The Carbuncle screenshots show native focus moving from the Esper heading
to Reflect. The footer changes from Ruby Light and 36 MP to the spell's
description and 22 MP. The player log also shows the old Information buffer
reading unrelated copied rows while the native panel has no row speech.

The shipped FFVI key-input controller commits focus through
`SelectAbilityDataContent` for zero-based spell rows and `SelectMagicStone`
for the heading at cursor index −1. Its wait-input callbacks cover both
movement directions and wrapping. The mod observes those native calls
after the view update. It checks the active page, matching native cursor,
and the one rendered row. Revisiting a row speaks again. The shared
Information buffer contains only the column headings and displayed
level-up bonus. I reads the current native description and cost, so it
also works when Autodetail is off.

The focused replay exercises changing spell rows, wrapping to the
heading, hidden and stale rows, the bonus buffer, and the focused footer.
The native menu keeps ownership of movement and equip actions.

## Speech preferences and essential messages

- Speech / Status damage: persistent default on. Only a preference check was added to
  the established deferred, visible field-damage producer. No new cooldown, content
  deduplication, damage suppression or eligibility guard was introduced.
- Speech / Stat delta detail: persistent Verbose (0, default) / Brief (1). Verbose
  retains before/after readings; Brief uses gains/losses from complete rendered
  numbers and their visible units, retaining character/hand/weapon identity. FF2
  EvasionRate/AbilityDefense tables use the primary percentage plus a secondary
  multiplier: a secondary-only gain uses x, not %. Raw item bonuses/descriptions
  are not replacement deltas and keep their own native panel text.
- Native displayed learned/level-up rows are essential summary/buffer entries in every
  Autodetail state. Job-mastery message fields replace numeric growth rows and are
  treated as essential messages, using native field eligibility, not a text heuristic.
  Current native phase/visibility/generation guards remain; no later rewards are exposed.

## Treasure contents approval

User reported remote Castle Deist entries revealing Hellfire, Egil's Torch and other
unopened rewards. Native live treasure detection and remote baked naming formerly used
contents. Default-off Speech / Spoil treasure chest contents now gates both name
resolution paths. Entity::display_name also masks cached chest names immediately when
off; selected route/beacon target names use that method. Live opened/unopened state,
remote floor names, native story filtering and distinct chest identities remain. Current
map now retains collected other-floor chests and labels their opened state from the copied
native treasure flags. Missing flag/mapping stays unspecified, rather than Unopened.
Opting in permits the actual derived PropertyTresureBox.ContentId and baked ContentId
names; it does not authorize unrelated hidden information.

## Delegation and verification status

Bounded gpt-6-luna, medium: preferences/menu/12-locale labels for Status damage,
Stat delta detail, Spoil treasure chest contents and two gain/loss format strings.
Luna reported JSON/locale/placeholder/diff checks, no builds or runtime checks. Sol
reviewed the changes and owns core behavior/integration and final regression checks.
No Astra delegation. Canonical build passes: 7,077 native-name checks, zero missing; 122 used / 327
defined action/query names, zero undefined. All actual-source offline regressions and
isolated DLL smoke pass; all six deployments match SHA-256 `B09ED487633FF7075C63480673D050A231C0635E7D511345DA48CCA715BE21E6`.
Prism prerequisites were verified read-only and unchanged. Gameplay is distinct and
remains user-side.

Actual-source checks cover all-six slot/candidate/extra-item/shop Autodetail and live-I
behavior, nested hidden previews, page refresh, visible elemental highlights versus gray
icons, disabled party scripts and stable number slots, status warnings default/on/off
with original damage calls and repeated valid events, and live/remote chest masking.
Results checks cover always-automatic learning/level-up text and buffer retention,
phase-wide I, Brief numeric/multiplier/weapon changes, optional-detail settings,
owner/generation cancellation and ten manager/listener input gates. Native-input
checks cover planned confirm/back, boarding waits/handback, exact action-cell rejection,
manual cancellation, inverse FF6 camera rotation and shoulder-state restoration.

The first fixtures exposed harness startup/signature omissions; those were repaired.
The all-six name check exposed FF6-only SetEnable; bounded native inspection established
color producers in FF1–FF5 and sprite producers in FF6, now handled through the common
SetAllContentEnable/SetEnableAttribute contract. On-demand tests caught a renamed action
key in the extra pane and it was corrected before deployment. All final checks pass.

Current whole-world offline benchmark: 24 worlds, 16 far routes; worst flood 6.413 ms
and route 50.861 ms. The boarded-world suite covers 103 eligible world/transport cases
(85 have no eligible start/landing destination): worst route 26.751 ms, filter 10.637 ms.
These are fixture compute measurements with ordinary run-to-run/machine-load variance,
not comparable target-game/unmodded baselines or audible/Unity callback timings. No
universal microsecond response claim is made; native capture, worker queue and audible
response remain distinct. The user has already confirmed prior pathfinding responsiveness
and smooth battle transitions; this does not confirm new automated vehicle controls.

## Subsequent slot/settings/treasure/Wyvern correction, October 13

User gameplay evidence confirms Verbose and Brief modes work; the setting moved from
Battle to Speech because it also governs equipment comparisons. StatDeltaMode key,
options, default and setting-change handlers are unchanged; saved Brief stays Brief.
Actual-source modal fixtures check the single Speech entry and saved preference in all six.

The previous item-name-only slot policy omitted rendered labels. The new native owner
read captures partText and optionText in all six, plus bothHandsText in FF5/FF6, before
the item name. Render eligibility owns Favored Hand and both-hands qualifications.
Autodetail adds only the current native item panel; I remains panel-only. Existing slot
comparison exclusion and hidden nested-preview guards remain. Actual-source fixtures
cover all five supplied slot labels, identical hand items, visible/hidden Favored Hand,
both-hands labels, both Autodetail states, I/page toggles and no slot deltas.

RemoteObject now carries optional opened state from Resolver::treasure_opened, matched
by baked map/entity ID/story group to the extracted native GetFlag treasure bit. The
already-owned flag snapshot enters the Navigation worker; no extra native traversal,
worker engine read or synchronous pathfinder operation is added. Current map used to
exclude collected remote chests entirely; it now retains and labels them. Unknown state
retains the generic chest name; content disclosure remains independently default off.
Live FieldTresureBox.isOpen continues to own same-floor state. All-six real bake/flag
fixtures exercise zero, set and unavailable bits; real connected-floor projection checks
retain an opened chest on every game without native worker access.

FF2's raw-name placeholder policy excluded every 飛竜/Wyvern, including actual NPCs.
The extracted Deist room is Map_30061_5, map master 180: active native NPCs have action 2
and script IDs 189 (sc_e_0166) or 65 (sc_e_0050). The matching extracted scripts contain
3 and 5 Msg commands respectively. An actionable FieldNonPlayer with a script or direct
message now bypasses the name-only placeholder filter; native CanAction, active scene,
vehicle, lifetime and story-group gates remain. Remote NPC projection carries the existing
baked script flag for the same positive inclusion. Scriptless/message-less Wyvern vehicle
and cutscene placeholders remain excluded. Classification does not inspect future dialogue
text or disclose it before interaction.

Sunfire's 太陽の炎トリガー用 is a native Entity with script 38 (sc_e_0034), Goddess's Bell's
女神のベルトリガー用 is Entity with script 29 (sc_e_0028). Both scripts contain Msg, but those
objects retain the Event category and safe approved object labels; dialogue alone does not
turn objects into NPCs. Actual-source scanner fixtures cover scripted/message-only Wyvern,
non-actionable NPCs, placeholder exclusion, keyword objects and remote naming/conversion.
The source/script JSONL and matching masters remain in ../tools/mapdump; no runtime probe.

Sol implemented and reviewed this narrow follow-up independently; no new delegation.
Final follow-up canonical build passes: 7,077 native names, zero missing; 122 used/327
defined action/query names, zero undefined. All actual-source checks pass, including
all-six connected-floor state, 1,886 saved chest mappings (8 unmapped chests stay unknown),
slot/favored-hand/detail behavior, Speech setting persistence and the Wyvern/keyword rules.
The matching FF2 metadata confirms PropertyNpc -> PropertyTalk -> PropertyEvent, so
script/message reads use actual inherited field ownership. Initial fake-native fixtures
omitted the property/getter contract and supplied the wrong keyword-object name; corrected
fixtures now pass. A missing timing-header include and a move-only fixture result were also
caught and repaired before deployment; the production handoff retains copyable owned data.
Isolated smoke passes all 47 exports/forwarding/boot/logger checks. All six deployments
match SHA-256 `E3F6C174CAE0FE65D969E3258B72936035EBA579BE051084B1BBB0845D0602BE`.
Prism was verified read-only and unchanged; no game was launched or probed.
[Loading dispatcher evidence and remaining Deist retest](THREADING.md#large-map-loading-dispatcher-follow-up-october-13).

## November 17 FFV field pause menu opens silently

**Deferred.** The owner reports that pressing X on the FFV field opens
the pause menu silently. The latest FFV Steam `ffpr_screen_reader.log`
records “Controls” at 429473.031 and later reads “Return to field” and
“Return to Title Screen.” It contains no “Pause” announcement for this
sequence. The log does not identify the opening key or establish whether
“Controls” was spoken at entry or after a later input.

On each opening, announce “Pause” followed by the actual initially focused
item, with no cursor movement required. In FFV that item is “Controls.”
Keep normal cursor announcements and use the game's text language for the
menu title and item.

Audit FFI, FFII, FFIII, FFIV and FFVI for the equivalent field pause menu
and verify its opening behavior and initial focus in each title. Apply the
same title-then-focus announcement across all six games wherever the menu
exists, using each title's actual focused item.

The six installed binaries have the desktop `FieldHelpController`. Its
native `Open` places the command cursor in each game. FFVI also passes a
32-bit Field, Chocobo or Airship mode. The new reader forwards the correct
signature and reads the visible pause root's selected command on the next
owner frame. The controller must remain open and the native readiness gate
must allow the read. It queues the localized title before the displayed
command in one speech sequence. A subsequent opening or scene teardown
invalidates a pending read.

## December 14 Item menu cursor handoff

FFVI's installed log showed consecutive interrupting deliveries of the first
item after entering Use and Key Items. The native command callback records a
pending item-window state before the window changes its current state. The
command reader now requires both states to identify the command bar and checks
that the window owns the controller. A fresh command-state entry rearms speech.

The item's native initial selection and the deferred fallback share one entry.
If the fallback speaks first, the next native callback for that entry can
acknowledge the same focused index. Either input-driven movement or a fresh
entry can speak again. A pending read ends when the list loses ownership.
The regression reproduced the outgoing command and duplicate first row in the
prior source. The current consumer replay passes preload and command ownership
in all six games and both FFVI list callback orders, return, browsing, rapid
back-out and close. Audible confirmation remains open.

## December 14 equipment, Status and Blitz review

On the native Equip command bar, I opens an Information buffer for the current character. It copies the visible equipment slots, including empty slots and visible hand labels. With Autodetail on, opening reads every slot. With it off, opening reads the first slot and the arrows review each line. The equipment info window's UpdateView, the selection screens and closing Equip retire the old snapshot. I in equipment comparisons still follows the focused item panel.

Status overview and details can describe the current character using the rendered image's packed atlas. The existing catalog supplies the description for that sprite. For FFVI Blitz, I reads the rows from the visible command-entry renderer in native list order. It uses actual key labels when the game draws them and localized directions for arrow sprites. The dialogue reader also speaks the directions represented by arrow glyphs in the two native tutorial prompts.

### December 15 dialogue regression

The owner reported that choosing Sabin's scenario spoke only the last
line. The actual FFVI December 15 log (03:24 session, ticks 71753.265 and
71755.390) records the same last line in both automatic speech and R.
The matched master row `E0094_00_999_a_01` has three centered lines and
no confirmation markers. The rotated log from December 14 records the
original South Figaro Cave problem with all three parts spoken together
at tick 17199.109. The first pagination fixture checked pause playback
and omitted ordinary pages with an already advanced renderer cursor.

`MessageWindowManager.SetContent` copies rendered lines and the native
page breaks as before. Ordinary speech selects the full authored page
by `currentPageNumber` during `PlayingInit`. The current drawing line
and the window's row count are independent of the ordinary speech range.
The FFVI pause path needs a valid `PressWaitData` snapshot. It uses the
marker page and UTF-16 insertion point, then advances when native
playback resumes after consuming the marker. Empty content updates keep
the current dialogue. R repeats the last announced page or segment.
The existing hooks, speaker announcements, cue and glyph handling still
own the same presentation events.

The production-hook fixture recreated the truncated result on `8c3405e`
with an unmarked three-line page and the drawing index on the last line.
The fixture models the cursor state and tests the resulting speech. The
game log records submitted speech and does not expose the cursor value.
All 12 FFVI locale rows for `E0085_01_329_b_01` contain one or two explicit
confirm waits. The fixture includes the successive end-of-line waits of
the English row, within-line waits, and unmarked authored pages across
all six games. [Gameplay checks](../TESTING.md#dialogue-confirmation-breaks).

The focused local build passed 106 pagination assertions, dialogue
appearance and battle feedback checks, and verified 79 embedded resources.
The native name check found zero missing among 9,620 names. The isolated
smoke host loaded the DLL and resolved all 47 exports. The build reused
the production cache under the 2 GB and 25% CPU limits and peaked at
477,278,208 bytes. These are offline results. Gameplay speech and timing
await confirmation.

Defender reported zero detections in the exact 22-file payload. The DLL is
unsigned and Defender denied access to its exclusion query. The verified
installer matched all payload hashes and 27 protected file states in each
of FFVI and FFV. FFI through FFIV are absent from the local Steam library.
The installed DLL SHA-256 is
`c88758dce2aa7269f420ab350d6ff14ea2d109355a7c3614ef8e7db6a31aeee0`.
Receipts are under `build_check/ffpr-dialogue-regression-20261215`.
Rebuild from this correction with `build_local.bat dialogue_pagination_check dialogue_appearance_check battle_feedback_check`
and follow the usual smoke, scan and local deployment steps.

### December 14 native dialogue confirmation breaks

This is the historical delivery record. The December 15 regression
repair above supersedes its shared pagination behavior.

The FFVI South Figaro Cave tutorial message `E0085_01_329_b_01` contains
two native confirm waits within the dialogue. The gameplay log showed one
combined utterance. The previous reader keyed speech to the window page
number, which stays the same across those waits.

The shared reader takes a bounded copy of the native lines, authored page
ends and confirmation positions in `MessageWindowManager.SetContent`.
`PlayingInit` reads the next segment when the native window starts or
resumes playback. The authored breaks and the active controller's line
limit both cap a page. FFVI supplies a UTF-16 offset within its line.
FFI through FFV supply a cumulative character position. Both are resolved
before text and arrow pronunciation are normalized. The same native
manager owns field windows and scripted battle dialogue. R repeats the
latest spoken segment. Dialogue choices and passive scrolling retain
their own native owners.

The pagination fixture passed 163 assertions across all six layouts,
including native resume, repeat, authored and automatic pages, and two
identical segments separated by native confirm. The dialogue-appearance
and battle feedback checks passed. The isolated host resolved all 47 DLL
exports. Defender detected no threats in the 22-file exact payload, though
the exclusion query required unavailable access and the DLL was unsigned.
The verified candidate is installed in FFV and FFVI, with 27 protected
file states checked in each game. FFI through FFIV are absent locally.
The installed DLL SHA-256 is
`061688e1834179e8b959a691d7581c77c065ab67b7f60df12d9eb5b53651e438`.
Receipts are under `build_check/ffpr-dialogue-pagination-20261214`.
Gameplay speech has not yet been confirmed.

The following candidate also preserves the dialogue state across an empty
native content update. The expanded pagination fixture passed 169 assertions
across the six games. This is included in the
[Falcon entrance delivery](STORYLINE_AUDIT_20261203.md#falcon-entrances-and-lethe-save-points).

All six battle status readers include the Doom count when its renderer draws the countdown digits. The renderer-backed read is shared with battle appearance and keeps the Doom status label when only that condition is known.

## December 15 FFVI party arrangement focus

Narshe's defense arrangement and the airship arrangements share the
native party-setting controller. The owner log shows the character and
slot readouts arriving on left and right once already in a section.
The native section initializers move focus without calling that selection
handler. They change the animation on both cursors, so the animation flag
alone cannot identify the active section.

The party-setting `Open` and manager `Close` own the menu lifetime.
The owner's follow-up log confirms that moving between the character
row and the slots now speaks. It also shows the first announcement
arriving after the initial input and the unwanted section phrases.

Both views fill their visible title in native `Open`. The shared manager's
opening coroutine finishes setting up the background and sets `isOpen`.
That completion publishes the on-screen title and the current option
without waiting for input. It only uses the active manager's controller.
Subsequent inputs speak the selected character or numbered slot. The
cursor observer only admits the current menu's cursors and reads the
committed section and current index. A visible matching detail pane
supplies the current stats. The focused card supplies the name when the
detail pane still belongs to another character. Horizontal directions
use native `SelectContent`. Closing the menu, changing maps or returning
to the title invalidates pending speech.

The initial focus delivery receipts are under
`build_check/ffpr-party-and-guardian-20261215`.

The revised native replay passed 41 assertions across one-, two- and
three-party layouts. It reproduced the opening with no input, a yielding
native background transition, an unrelated menu, both section changes,
horizontal moves, and close with speech pending. The isolated host
resolved all 47 exports. Defender reported no threats in the 22 exact
files. The DLL is unsigned and exclusion verification was unavailable.
The installer verified all 22 files and 27 protected states in FFVI.
Receipts are under `build_check/ffpr-party-opening-and-gilgamesh-20261215`.
The owner's December 15 log confirms the title and focused character
at 99244.875, before the first browse at 99249.906. It also records the
return to Terra's occupied slot at 99271.515, followed by ordinary
roster speech. The owner reported silence on accepting the placement
and on browsing the assigned entry.

### Placement and assigned characters

The native roster keeps the assigned member's index while hiding the
portrait and detail pane there. The shared character selection read
resolves the focused card and uses the native party membership for
its brief name and party announcement. The unassigned entry still
reads the visible job, level and vitals when present.

Both menu views commit assignments through the shared slot setter.
The party reader compares that slot's actual occupant before and after
the write. It reads the resulting slot once on the next frame, after
the native view has applied it, even when that action takes focus back
to the roster. The selected destination is also the first write in a
swap. The callback keeps the menu's lifetime and the expected occupant,
and cancels when the arrangement closes or that slot changes again.
These reads use the existing localized labels and character names.

The new replay reproduced both missing announcements on the prior
production code in all three layouts. The December 15 verification
archive retains `ffpr-party-assignment-20261215/prior-menu-check.txt`.
The installed candidate passed 60 menu checks, including confirmed
placement, occupied roster entries with hidden details, destination-first
swaps, rejected writes and closing before the confirmation could speak.
The first candidate fixture did not expose the native slot getter to
the new hook. The final fixture verified registration and called both
the setter and getter. The generic cursor handoff, Narshe gate and
multi-party guide regressions passed.

The isolated host resolved all 47 exports and Defender reported no
threats in the 22 exact files. The DLL is unsigned and Defender
exclusion verification was unavailable. The FFVI installation verified
all 22 payload files and 27 protected file states. Installed SHA-256
`b0cacc7df4109efc430bd691fa01f3d4fcc0a8ad728d8a59c3c8f086921a4f24`.
The receipts are in `build_check/ffpr-party-assignment-20261215`.
The owner's December 15 gameplay log confirms Terra, Locke and Cyan's
placement announcements followed by their assigned entries in the
roster, between 100537.562 and 100558.171.

### Character selected for assignment

Confirm speaks “selected” when the game shows its selection marker. If
Confirm also moves focus, the same announcement includes the focused
option. Browsing the marked character appends “selected” after the
available details, including their party when the detail pane is hidden.
The status follows the visible marker, including when the game hides it
while keeping the last selected ID.

Both controller types bind the dedicated marker through the native party
controller's shared cursor setter when Confirm picks a character in the
roster or the grid. The observer accepts only that marker on the current
menu and shares its pending read with the section focus observer. The
deferred read checks visibility and the committed native ID after the
handler settles. A close, map change or return to title clears the
pending read. The status label is translated in all twelve languages.

The prior production replay reproduced nine missing selection readouts
across one, two and three parties. The installed revision passed 88
assertions, including both native marker orders, staying within a
section, revisiting the marked roster entry, hidden markers, and
cancellation on close. The generic cursor handoff
regression passed.

The host resolved all 47 exports. Defender found no threats in the
22 exact payload files. The DLL is unsigned and exclusion verification
was unavailable. The FFVI installer verified all 22 files and 27
protected states. Installed SHA-256
`a485c346ce52b82efab981858ab0629130729f9a63996cc1e1f405fdf5847aa9`.
The native trace hashes, replay and install receipts are in
`build_check/ffpr-party-member-selected-20261215`. The
owner's gameplay log confirms “selected” after choosing Celes at
102621.687 and the subsequent placement at 102622.953. Revisiting
the marked entry during assignment is verified offline.
