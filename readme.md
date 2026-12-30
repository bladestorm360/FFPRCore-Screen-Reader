# Final Fantasy Pixel Master Core Screen Reader V1.2

## Purpose

Adds speech, menu and battle reading, pathfinding, optional autowalk and audio navigation to FINAL FANTASY I-VI Pixel Remaster on Steam. One set of files supports all six games. Keyboard and controller controls are supported.

V1.2 improves Storyline, vehicle and dungeon routing, especially in FFV. Autowalk can follow supported puzzle steps and resume toward the same destination after a battle. The release also adds on-demand map, terrain and Bestiary descriptions, and improves announcements for visible enemy statuses. The Windows setup checks GitHub for updates and manages installations across all six games.

## Known Issues

The player confirmed completing FFI through FFV with the mod. Many automatic animation cues are still missing or have not played in reported testing. In FFV this includes the final Exdeath event, battle and ending through the credits. Some dialogue speakers and battle targets, including Neo Exdeath's four target regions, are still missing on-demand sprite descriptions.

In FFV, the field Magic menu still displays the standard MP cost with a Gold Hairpin equipped. The mod reads the value the game shows. In battle the game displays the reduced cost and the mod reads that value.

Some game-specific screens, airships and scripted map exits still need gameplay confirmation. The latest beacon, storage, status and navigation corrections passed offline checks; their remaining listening checks are documented separately. Intermittent stalls are still under investigation; automatic timing logs remain enabled. FFIII and FFVI automatic airship boarding is disabled: board and take the wheel manually before requesting a flying route. FFVI flight autowalk has passed offline checks but still needs gameplay confirmation. A report of a numbered character name in battle results remains unreproduced; additional diagnostics are included. Report missing or repeated speech with the game's ffpr_screen_reader.log and a short description of what happened.

Timing diagnostics run automatically in every session and use that same log. If intermittent lag returns, note what you were doing and report it. The five previous log files are retained as ffpr_screen_reader.1.log through .5.log, so the affected run can still be checked after restarting.

Logger health is recorded every ten seconds, with session and part identifiers. Logs also include current result-buffer contents and name-field provenance, mod actions and speech submission results. For a report, keep ffpr_screen_reader.log and the numbered files together; a numbered file can be an earlier part of the same session.

## Install

Requires 64-bit Windows, a Steam Pixel Remaster game and a running screen reader such as NVDA or JAWS. The release includes Prism 0.18.3, SDL3 and OpenAL Soft with its HRTF data and notices. MelonLoader, BepInEx, Python and separate dependency downloads are not required.

For guided installation or updates, download FFPR-Screen-Reader-Setup.zip, extract it, and open InstallFFPRScreenReader.exe. Select the games you want to manage, or choose Select all detected games. Install or update checks the latest stable GitHub release and changes only games that need it. Check for updates reports versions without downloading the mod. Use Rollback or Uninstall with the selected games closed.

For manual installation, download the versioned Final Fantasy Pixel Master Core Screen Reader ZIP from the release.

1. Close the game and extract the zip.
2. Open the game's installation folder using Steam's Manage, Browse local files command. This is the folder containing FINAL FANTASY.exe, FINAL FANTASY II.exe, and so on.
3. If an older screen reader is installed, remove its DLL from the game's Mods folder: FFI_ScreenReader.dll, FFII_ScreenReader.dll, FFIII_ScreenReader.dll, FFIV_ScreenReader.dll, FFV_ScreenReader.dll or FFVI_ScreenReader.dll, as appropriate. Keep your UserData folder.
4. Open the extracted Final Fantasy Pixel Master Core Screen Reader folder. Copy its contents into the game folder, including the .ffpr-deps folder. hid.dll and SDL3.dll must sit beside the game's EXE. Keep Prism at .ffpr-deps/prism/prism.dll and OpenAL Soft at .ffpr-deps/openal-soft/soft_oal.dll, with their notices.
5. Start your screen reader, then the game. The title screen should speak. Repeat these steps for each game you use.

The included license files should stay with the mod. Other mods' MelonLoader or BepInEx installations may remain; remove only the old screen reader DLL.

Settings are saved separately for each game in ffpr_screen_reader.ini. Old settings are imported once from UserData/MelonPreferences.cfg. Existing waypoints are retained in UserData/waypoints.json, or UserData/ffvi_waypoints.json for FFVI.

To update, close the game and replace the release files. To uninstall, remove hid.dll. Your settings and waypoints can remain.

## Keys

Mod keys require the game window to have focus. Field controls require the field to be active with no menu open. Mod keys are disabled while typing in the game's name fields. There is no keyboard mod mode. Shared mod commands use the same defaults in all six games. The lists below describe those defaults.

### Remapping mod controls

Open F8, Navigation, Controls, then Keyboard bindings or Controller bindings. Select a command in its named context to hear its current binding. Each command has Capture, Key or Primary input, Modifiers or Modifier input, Unbind and Reset binding options. Left/Right changes the input fields; select Capture to enter a new binding directly. Keyboard bindings accept Control, Shift and Alt combinations, function keys through F24 and keypad keys. To capture a controller chord, hold the first input and press the second. Release a single controller input to finish capturing it. Buttons, triggers, stick directions and supported extra buttons can be assigned. Escape cancels capture; use the Key field to assign Escape itself.

Conflicts in overlapping contexts are announced; unbind the other command first. Reset all bindings restores every mod binding after a confirmation. Settings remain separate for each game. The Letters and Brackets navigation layouts remain selectable, and each layout has its own editable bindings. Mod-menu, confirmation and text-editing commands can also be changed; actual typed characters retain their normal meaning. The Global controller entry Toggle controller mod mode changes the button that enters and leaves Mod Mode. Each Mod mode context has separate bindings for its individual functions, including field information, battle information, results review and dialogue repeat. The old mode button is freed after reassignment; a function may use it once conflicts are cleared. Controller mod mode remains controller only. Configure the game's own controls in the game menu.

Opening and closing the mod menu have separate entries, both defaulting to F8 on keyboard. Keep a usable way to navigate and close the menu when changing its controls. If needed, with the game closed, remove only the lines beginning with `Binding.` from ffpr_screen_reader.ini to restore control defaults while preserving other settings.

### Game

- W, A, S, D or arrows: move and select.
- Enter: confirm.
- Backspace or Escape: cancel.
- Tab: open or close the game menu.
- Q: switch the current stats/description or Esper panel where available; random name on naming screens.
- 2 / 3: previous / next native page or character where shown. On equipment information screens these change the numbered page; Q changes the footer without advancing that page.
- F1: walk/run where the game permits it.
- F3: toggle random encounters.

### Mod

Choose a pathfinding layout in F8, Navigation, Navigation keymap. Letters is the default; only the selected layout is active. The choice is saved separately for each game.

Under F8 → Navigation, **Full route readout** defaults to Off, so directions are read one chunk at a time. Turn it on for the full readout. **Route legs per readout** defaults to three and accepts one through twelve. A leg is consecutive movement in one direction, such as “2 south.” Backslash or P, depending on your layout, reads directions from where you are. Shift+G uses the same settings for puzzle-route directions. With **Automatically speak next leg of route** on, directions refresh when you finish the announced movement, return to the field after battle, or complete a route transition or a spoken switch interaction. A detour stays quiet until a blocked walking attempt triggers fresh directions from that tile. Holding the direction against the obstacle speaks once. Automatic continuation defaults to Off. Press the same guide or directions key again for the next chunk when it is off. Native puzzle cues, including the timed “Go now” cue, follow the puzzle's own timing. These settings are independent of Autowalk.

Autowalk turns you toward an interaction target when you arrive. **Auto-interact** under F8 → Navigation defaults to Off. Turn it on to use the game's interaction once at a planned stop. Autowalk resumes toward the selected destination after a required switch or elevator finishes. At the selected NPC, unopened chest, or interactible object, it uses the interaction and ends the walk. Handle any choices shown by the game as usual.

When Autowalk stops at a manual interaction, listen for the game's interaction marker to hear the object or NPC. Autowalk still speaks route instructions such as waiting for the crane to dock.

During a walk, an automatic door can briefly take control. Autowalk waits for it to open and continues toward your original destination, including routes that cross floors. This works with Auto-interact off.

Autowalk pauses or finds a detour when a moving NPC blocks the way. Manual directions can identify the NPC to wait for. In FFVI's Opera House, guided Autowalk stops at the score before the performance. Read it if you wish, then start Autowalk again.

Autowalk also resumes toward the same destination after battle, once field movement returns. With Auto-interact on, it opens your selected unopened chest from the correct stance.

You can read the current entity during Autowalk. If Next or Previous Entity wraps back to the same entry, the walk continues. Selecting a different entity stops the old walk.

During FFV's timed Karnak Castle escape, F8 → Navigation → **Karnak escape route** offers **Equipment then Elixirs** (default), **Equipment only**, and **All chests**. The first two choices collect Ribbon, Elven Mantle and Main Gauche first. Every route heads to the courtyard fight at three minutes remaining or less. The countdown pauses while the mod menu is open.

Press Shift+G for the chosen route. With Autowalk off, the guide speaks directions with the same chest priorities. With Autowalk on, it walks each leg. Chests open automatically only when both Autowalk and Auto-interact are on. Turning off Autowalk during the guide switches to spoken directions. Finish each battle and close its result or reward screens to continue.

Letters layout:

- J / L: previous / next destination.
- K: announce the selected destination.
- P: request directions or beacon navigation. With Autowalk enabled, start walking; press again to stop.
- Shift+J / Shift+L: previous / next destination category.
- Shift+K: reset to All.
- Shift+P: cycle Current floor, Current map with vehicles, Current map, World map.
- World map lists destinations and town/dungeon entrances across connected world maps. In FFV, it shows the local list when you enter a town or dungeon and returns to world destinations on the surface or seabed. In the other games, use Current map to browse inside a town or dungeon.
- Ctrl+P: toggle the layer transition filter.

Brackets and backslash layout:

- Left bracket / right bracket: previous / next destination.
- P: announce the selected destination. K is inactive in this layout.
- Backslash: request directions or beacon navigation; start/stop Autowalk when enabled.
- Shift+left bracket / Shift+right bracket: previous / next destination category.
- Shift+P: reset to All.
- Shift+Backslash: cycle Current floor, Current map with vehicles, Current map, World map.
- Ctrl+Backslash: toggle the layer transition filter.

Common commands in both layouts:

- Backtick, above Tab: rescan the map.
- Press Ctrl+M in the field for a description of the full current map. To choose the description language, open F8, then Speech, then Map description language.
- Shift+M: toggle the map exit filter, grouping exits by destination on each floor and retaining the nearest usable exit per floor.
- Alt+M (FFV and FFVI): announce the current terrain on world and local maps, or the battle terrain during combat.
- Alt+Backslash: toggle the event group filter, grouping repeated triggers for the same event and preferring the closest reachable trigger. Also available under Navigation in the mod menu.
- Ctrl+Shift+Backslash: toggle Hide story-gated destinations (default Off). Also under F8 > Navigation. This hides proven story barriers while keeping uncertain destinations and ordinary NPC obstructions. Visible story-gated destinations on your floor also give their straight-line bearing when highlighted or repeated with K or P.
- Ctrl+arrow: teleport north, south, west or east of the selected destination, if Navigation / Teleport shortcuts is enabled (default off).
- Shift+G: start or repeat the current navigation puzzle step, including the current direction at supported navigation pop-ups. Treasure destinations use generic labels by default. Minimal is the default: directions and needed actions without activation or step announcements. Select Verbose under F8 > Navigation > Puzzle guide verbosity to include them.
- FF6 story guidance gives brief directions and necessary party-switch instructions. Parked parties block both guidance and normal paths; when approaches are occupied, directions stop one step before the party and append “Blocked by Party n”. Terra/Banon defenses warn once when an enemy enters three tiles; Shift+G repeats the danger and identifies the closest party when all positions are known. Otherwise guidance aims for the commander who ends the defense.
- Save points have their own Save Points category. FF6 animation/tutorial companions do not add duplicate destinations.
- Objects contains things examined or used, such as statues, fountains and gravestones. Events contains automatic walk-on triggers; classification follows each object's actual activation.
- Native name entry reads the existing editable name when the field opens. Left and Right speak the character you move over. Up and Down read the full name without moving the caret. Home and End move to the beginning and end. Backspace and Delete speak the removed character or selection. Boss targets distinguish verified heads and shells, Chadarnook forms and FF5 Neo Exdeath body areas.
- Ctrl+G: stop the puzzle guide.
- FFV, Castle Exdeath 7F. Use chest directions or Shift+G. With Autowalk on, the guide approaches the moving tile, times the step, and continues after checking the alignment. With Autowalk off, request guidance on the moving tile and take the single step in the direction spoken at the cue. Puzzle Timing Cues in Navigation audio controls the accompanying tone.
- FFVI, Cave to the Sealed Gate. Request directions once for a chest or Storyline destination. Autowalk reaches each bridge control and crosses when the bridge opens. In manual mode, follow the directions at each “Go now” cue. The cue repeats on later openings. Under Navigation audio, Sealed Gate Bridge Pings points toward the next step while the crossing is open.
- FFVI, Narshe light puzzle. Start the guide with Shift+G. Under Navigation audio, Narshe Light Path Pings points toward the next step on the light path. Both puzzle ping settings start off and work independently of Beacon Navigation.
- Cave Autowalk announces “Autowalk started” once and “Arrived” at the selected chest or gate objective. Intermediate crossings continue silently.
- G: announce gil.
- M outside battle: announce the current map.
- V: announce walking or the current vehicle.
- H: announce the active character's vitals and visible conditions in battle; party information elsewhere. FFVI also reports airship heading and altitude when applicable.
- T in battle: announce the active turn.
- In battle, `/`, `.`, `,`, `M`, `N` read party slots 1–5, including visible conditions, Critical and the displayed Doom count. They also work in native item and magic submenus. Outside battle, waypoint keys and M retain their existing functions. In shops, 1–9 read equipment comparisons. Each party check is independently remappable.
- R: repeat the current dialogue or message.
- Field and battle dialogue speak a page at a time. In FFVI dialogue with an explicit pause, press Enter or the bound Confirm button to hear the next part. R repeats the current page or part.
- I: read the highlighted item's, spell's or setting's details. On the Equip command screen, I opens a review buffer of the character’s equipped items and empty slots. Autodetail reads the full list on opening. In Status, I includes the visible character sprite description. When FFVI shows the Blitz input bar, I reads the displayed sequence. In replacement comparisons and shops, I reads the current stats or description panel. In the mod menu, I describes the highlighted setting.
- Shift+I: read the controls displayed on the current screen.

Current map includes connected dungeon/town floors. Chests use generic labels unless Speech / Spoil treasure chest contents is enabled; opened state is included when known. Boat routes include the direction for boarding and landing, for example: 16 North, board the Ship North, 15 West, land South. The boarding and landing steps are not counted twice.
Every other-floor object keeps its floor name, including known opened/unopened chest state. An object on this floor that needs a detour through another floor says "Requires travelling through [floor] first". Browsing announces steps and direction only when a current route reaches the object directly, without another floor, warp, trap or intervening event.
Use Current map to keep eligible events and interactive objects available while travelling between floors. Tracking retains the original object and its floor through each leg. If the object becomes unavailable, tracking stops instead of switching to a different object.

Each individual map exit routes to its highlighted tile, including entrances that lead to the same floor. World map exit lists include reachable transition trigger tiles. The map exit filter updates the nearest entrance after movement; turn it off to browse individual reachable entrances.

Speech / Entrance suffixes adds stable letters to distinct exits sharing a destination name, including different destination IDs and floors, such as Coliseum (A) and (B). Adjacent tiles of one doorway share a letter. Both entrance suffixes and event grouping default off and are saved per game.
Reachable locked doors remain in Objects even without a key or unlocking ability. Directions lead beside the door so you can examine it; the room behind it can still be blocked. Separate obstacles preventing access to the door still count as barriers. In Current map, proven reverse exits from future floors are omitted from the list while their forward entrances and the complete routing graph remain. Uncertain or one-way connections stay listed.

Scene triggers can be selected as destinations. For a story-gated destination, directions to a reachable scene trigger are included when one is available.

### Storyline and visual descriptions

- Choose Storyline with the destination category keys. Use the normal destination and directions keys to hear the current objective and reach its next route leg. The category follows the current save and advances after the game's progress markers change.
- Some Storyline stages offer an optional native clue conversation. Use the destination selection keys to switch between the conversation and the direct objective.
- FFVI Storyline also offers named character scenes alongside the main route. The choices follow the current party and the game's scene requirements. The route can bring the party to a scene, and the game still handles its choices and dialogue.
- On the relevant FFV and FFVI world maps, choose **Unique Locations** just after Map Exits. Browse the names and straight-line bearings, then use your usual directions command for a route. FFV has five Prototype Islands southwest of Crescent, numbered from east to west. FFVI has Triangle Island in each world and Dinosaur Forest in the World of Ruin.
- With spoilers off, linear Storyline selections speak “Destination” or “Clue.” In branching sections, use the destination keys to choose “Main storyline” or a numbered branch. For destination names, open the mod menu with F8 and turn on **Speech → Storyline spoilers**.
- Press I during dialogue to describe an identified speaker whose sprite is visible. During battle, press I while targeting an enemy to hear its current form and visible effects. Press Ctrl+I to describe the acting character, their visible equipment and current effects.
- Press Ctrl+I on a bestiary detail page to hear the battle appearance description for the monster sprite shown there.
- Automatic animation narration uses the same screen reader voice as game dialogue. Its gameplay status is under Known Issues.
- **F8 → Speech → Visual descriptions** controls automatic scene cues and on-demand appearance descriptions. It defaults to On. Game dialogue and the usual item and spell descriptions remain available with either setting.
- During FFVI's Solitary Island fishing, **Shift+G** guides you to the fastest fish and back to Cid. With Autowalk on, the guide catches the fish or opens Cid's conversation in reach, even with Auto-interact off. Manual directions and audio navigation leave those interactions to you. Advance Cid's dialogue yourself. The puzzle guide finishes after either outcome. **F8 → Navigation → Save Cid automatically** lets you talk to Cid to trigger his recovery.

### Waypoints (field only)

- Comma / Period: previous / next waypoint.
- Shift+Comma / Shift+Period: previous / next waypoint category.
- Slash: navigate to the selected waypoint; start/stop Autowalk when enabled.
- Shift+Slash: add a waypoint at your current location and name it.
- Ctrl+Period: rename the selected waypoint.
- Ctrl+Slash: remove the selected waypoint.
- Ctrl+Shift+Slash: clear this map's waypoints.

In the waypoint name window, type normally. Left/Right reviews letters, Up/Down reads the name, Home/End jumps to an end, Backspace deletes, Enter saves and Escape cancels. In confirmation windows, use Y/N or Left/Right and Enter; Escape cancels.

### Other toggles

- Alt+Shift+Backslash: toggle Autowalk in any game context that accepts mod shortcuts. The setting is also under F8 → Navigation → Autowalk.
- Apostrophe: toggle footsteps.
- Semicolon: toggle wall tones.
- Shift+Semicolon / Shift+Apostrophe: reduce / increase soundscape distance by five steps, from 5 to 25. These do nothing when Soundscape is off. They do not change the unshifted wall-tone and footstep toggles.
- Ctrl+Apostrophe: turn the soundscape on or off. Beacon navigation and spoken pathfinding remain available with either setting.
- F6: toggle beacon navigation.
- Shift+F6: switch the beacon between Follow route and Object location. The choice is saved even while the beacon is off.
- F5 in battle: cycle enemy HP Numbers, Percentage or Hidden. Enemy HP starts Hidden. The mod keeps any saved selection.
- F7: toggle Autodetail.
- F8 on the field: open the mod menu. F8 closes it directly.

Speech includes two independent settings, Interrupt speech on character turn and Enemy status announcements. Both default on when unset. Turning turn interruption off queues automatic turn speech. Manual T still interrupts. Enemy status speech announces conditions shown by a visible tint, effect, pose or transformation. Enemy KO is spoken independently of this setting. Battle results notifications once defaults on when unset and keeps every displayed message in the review buffer. Existing saved settings are preserved.

The mod menu has Speech, Navigation, Navigation audio and Battle categories. Speech starts with Game speech (default on). Turning it off mutes game and gameplay announcements; the speech-only mod menu continues speaking, including its help and close announcement. Speech also includes Autodetail, Verbose/Brief stat deltas, Status damage (default on) and Spoil treasure chest contents (default off). Navigation includes Autowalk, Navigation keymap, Teleport shortcuts, Speak autowalk path, filters and Stick Click Normalization. Navigation audio starts with its master switch (default on), followed by HRTF, Soundscape and Soundscape settings. The audio master controls automatic sounds. Manual previews remain available. It also contains the navigation sound toggles and volumes, Beacon with directions, and Sound previews. Battle contains the EXP Counter Sound toggle, volume, and preview in games with experience points. The EXP counter submenu also contains its custom sound settings when Custom sounds is on. Autowalk, Speak autowalk path, Beacon with directions, Soundscape and HRTF remain independently default off.

In FFVI, **Battle → Slots automatic matching** offers a list of outcomes when you use Slots. Choose one, let the three reels stop, then press Confirm to use the result. Back closes the list and lets you spin manually. **Battle → Slots timing cue** marks a useful stop during manual play and says “Go now” when audio is off. Both settings default to Off.

Landing Pings is available through Navigation audio in FFI, FFII, FFIII and FFV, default off. It identifies adjacent legal shores while sailing a ship or submarine, and also while using the canoe in FFI–FFIII. It works after loading a save aboard a watercraft. FFII's snowcraft and aircraft are excluded, as are FFIV and FFVI. The old field 9 beacon alias, Minus/Equals category aliases, FFIII status R and FFV Shift+Semicolon shortcuts are removed. F6 toggles beacons in every game. There are no diagnostic or data-dumping hotkeys. Backtick refreshes the navigation list without writing a data dump.

Teleport shortcuts require clear terrain and an unoccupied landing with a legal way out. A blocked, unknown or stale landing leaves you in place. Teleporting while riding is unavailable.

In the mod menu, Up/Down selects a category or setting, Enter/Space opens or toggles it, Left/Right changes a value, I reads its description, and Escape returns to the parent menu or closes from the root. Controller navigation uses the same menu and settings.

Beacon mode is also available in F8 > Navigation audio. Follow route (the default) guides you to each leg of the route. Object location pings the selected entity or waypoint directly, even through walls, without checking whether you can walk straight to it. Object mode works on the current floor; for a destination on another floor, use Follow route. On world maps, object bearings follow the shortest direction across the map edges. Both modes keep the existing arrival silence and resume when you move away. Follow route keeps its ping cadence during continuous movement and temporary replanning; moving along the known route does not require an idle frame. F6 stays the on/off switch, and Beacon with directions can still be used with either mode. Soundscape, the Autowalk setting, spoken directions and volume settings remain independent. Like other manual keys, Shift+F6 stops an active autowalk.

### Soundscape and spatial audio

In F8, Navigation audio, turn on Soundscape, or press Ctrl+Apostrophe on the field. Soundscape settings contains its master volume, distance (10 steps by default), and a switch, volume and preview for each cue. Volumes run from 0 to 100. Previews use your saved volume and play even when the master or the individual cue is off. Soundscape, beacon navigation and spoken directions work independently and can be used together. Existing wall bumps, footsteps, wall tones, beacon, EXP counter and landing pings retain their original synthesis, envelopes and default levels; optional HRTF spatializes those original signals.

Each nearby entity has its own repeating cue, independent of the selected destination and beacon. Only entities already eligible for the pathfinder participate; entries on another floor, opened chests and ToLayer transitions are silent. Distance is straight-line tile distance, with wrapping at world-map edges.

- NPC: mid-range chirp.
- Chest: muted chime, without revealing contents.
- Map exit: rising harmonic triple tone.
- Exit door: synthesized knock when a verified map exit has a door on its tile or within one tile, including diagonals. A standalone door is silent. The exit owns the cue, so the door event does not add a second sound.
- Event: mid-range double beep for eligible story, interaction and progress events, including ordinary warps and trial pads.
- Trap: lower double beep for explicitly identified falling, collapsing or resetting hazards. It repeats faster within two steps. A warp or forced battle alone does not classify an event as a trap.
- Vehicle: lower double chirp.
- Save point: gentle two-note cue.

Sounds pan left/right. Without HRTF, the southern half of the map uses a lower pitch to distinguish behind from ahead. Nearby cues of the same kind vary slightly in pathfinder order: normal, higher, lower, then further small variations. Long replacement clips automatically leave a gap before repeating. Every in-range entity retains a voice schedule; crowded scenes defer starts rather than selecting only the nearest entities.

Volume controls automatically remember separate HRTF and stereo levels. Use the same existing sliders with HRTF on or off; switching modes restores that mode's saved values. Each HRTF volume initially defaults to 50%, while your existing stereo levels are preserved. Active HRTF applies a single 2× output boost to every mod sound, including wall bumps, footsteps and previews. Zero volume still mutes.

HRTF is an independent, default-off setting for headphones. It places the wall tones, beacon, landing pings and soundscape in spatial audio, with map north ahead, south behind, east right and west left. This frame stays fixed when your character turns. With HRTF active, the renderer does not shift cue pitch for direction or for neighboring entities. Wall tones retain their distinct directional pitches. If HRTF is unavailable, stereo and pitch cues take over automatically. OpenAL Soft runs privately through the existing SDL output; no system OpenAL installation or audio-device change is needed. Its DLL is independently replaceable; retain the accompanying license and source notices.

### Replacing mod sounds

Create a folder named sounds beside the game's EXE. Put replacement WAV files directly inside it using the exact filenames below. Restart the game after changing files. The folder is optional: a missing folder, empty folder, missing file or invalid individual file uses that cue's embedded default. Do not put these files in the game's own audio data folders.

Use uncompressed 16-bit PCM WAV, mono or stereo, 8,000–96,000 Hz, at most four seconds per file. Stereo is mixed to mono so the mod can position the sound. WAV files with other encodings, including floating-point or compressed audio, fall back to the embedded cue. Keep replacements comfortably quiet; the menu's volume controls still apply. Continuous wall and EXP clips loop, so seamless starts and ends work best.

Custom controls, November2 source update, not installed yet: F8 → Navigation audio
→ Custom sounds. When enabled, Custom sound settings contains each applicable
sound. Use custom sound Off restores that sound's generated default. Adjust its
volume independently;50% preserves the WAV's original gain. Stereo and HRTF keep
separate saved volumes. Periodic custom sounds offer200–5000ms in100ms steps;
Confirm restores Original timing. Footstep and Wall Bump remain event sounds.
Wall Loop Off plays timed pings, with1s if no interval is selected. Wall Loop On
plays continuously; the sound designer must make its seam clean. Long wall,
counter and entity clips finish before repeating. Existing sound switches and
master volume still apply. [Implementation/delivery status](docs/re/CUSTOM_SOUND_CONTROLS_20261102.md).

- footstep.wav: each tile of movement.
- wall_bump.wav: collision thud.
- wall_north.wav, wall_south.wav, wall_east.wav, wall_west.wav: continuous wall proximity tones. Retain distinct pitches if you want the existing direction cues.
- beacon.wav: ordinary route or object beacon; fallback rear-direction pitch is applied by the mod.
- beacon_blocked.wav: lower beacon for a blocked or distant route in stereo fallback. Active HRTF uses beacon.wav at its original pitch.
- exp_counter.wav: looping battle-results EXP tick, where supported.
- landing.wav: vehicle landing ping, where supported; fallback directional pitches are applied by the mod.
- npc.wav: NPC chirp.
- chest.wav: unopened chest chime.
- exit.wav: map-exit triple tone.
- door.wav: exit-door knock.
- event.wav: meaningful event double beep.
- trap.wav: hazard double beep.
- vehicle.wav: vehicle double chirp.
- save_point.wav: save-point cue.

These are all mod-generated sound effects. Native game music, footsteps and menu/battle sounds remain under the game's own audio settings. The embedded defaults are original procedural sounds; their source generator is included in the repository.

### Battle results and information buffers

Battle command lists can have multiple pages. Left/Right (A/D with the native defaults) switches the page where the arrows and page number appear. FFIII Scholar uses Study and Alchemy; Alchemy replaces regular Items, and that job has no Magic command. Having MP does not add a command to the job.

Ally targeting, H and the party number shortcuts include conditions represented by visible status icons, body changes, colors or effects, even when the ordinary command HUD omits the condition column. Critical/KO follow the visible danger and knockout indicators. Generic enemies have no standard low-health danger pose in these games.

In battle Items, moving up to the equipped-gear row reads the selected gear and its visible Equipped marker. I reads its displayed description; Autodetail includes it automatically. Tab retains the game's Change Equipment action.

At battle entry in all six games, the mod announces the enemy formation with each enemy name and count, for example, "Enemy formation. 3 Goblin. 2 Hornet." Native opening messages such as "Ambushed!" and "Pre-emptive strike!" are spoken before the formation, followed by the first character’s turn and command. Pressing Control can still stop this speech. The formation is announced once per battle, independently of Autodetail; Game speech controls it along with other gameplay speech.

- Up/Down: previous/next line.
- Left/Right: first/last line.
- I: details for the current page. On battle growth and weapon-progress pages, read all current-phase deltas.
- Enter: advance the native results phase normally.

Shops read the highlighted item's price in every game. In FFV, an item row with a visible Stock value reads the item, quantity owned, then price in gil. Price and stock speech are independent of Autodetail and the native description/stat panel toggle.

Shop comparisons follow the game's single stronger/weaker/equal/equipped icon; the game can consider both eligible hands. Use Equip and choose a hand or slot to review its displayed before/after statistics. The ordinary Items list and item/job eligibility view show the item's own statistics, without comparison deltas.

In FFIII Fat Chocobo storage, Store, Retrieve and Exit speak on the command bar. Item rows read their name and visible quantity. Empty Retrieve speaks No stored items. Quantity selection reads the item, stock and selected amount, then speaks changed amounts. I reads the description; Shift+I reads the displayed controls.

Equipment replacement comparisons and extra item-detail screens use an arrow-key buffer. W/A/S/D retains native equipment selection. I reads the current item panel for comparisons and the full current buffer on an extra item-detail screen. Equipment slots speak the slot label, displayed Favored Hand and item name. Autodetail adds the current panel. Extra item-detail entry includes the displayed quantity once, and its buffer follows the current native page.

On FFVI's Esper spell panel, W/S or the controller moves the highlight and speaks the focused spell's learning progress, acquisition rate, and mastery. I reads the focused spell or summon description and displayed MP cost. The arrow keys review the column headings and any level-up bonus.

### Status, bestiary and controls lists

- Up/Down: previous/next entry; W/S also works.
- Shift+Up/Down: previous/next group where grouped; Shift+W/S also works.
- Ctrl+Up/Down: first/last entry; Ctrl+W/S also works.
- Native page and character-switch controls remain available.

### Fleeing from battle

- FFI-III: choose Flee from the battle command menu.
- FFIV-VI: hold the main keyboard 2 and 3 keys together. On Xbox hold LB+RB; on PlayStation hold L1+R1; on Nintendo hold L+R. Use normal game mode, with controller mod mode off. Keep both held to attempt escape; some battles do not allow fleeing.

These are the native default previous/next-character controls. If you remapped the keyboard, hold the corresponding previous/next-character keys instead.

### Game-specific keys

- FFI: I in the 15-puzzle reads the tile's row and column; I on new-game class selection reads the class description. F1 runs in towns/dungeons; the world map is walk-only.
- FFII: I in Ask/Learn and key-term lists reads the selected term's description.
- FFIII: I in job selection reads the displayed Equippable equipment types.
- In FFIV–FFVI, T outside battle reads the active countdown.
- FFV and FFVI: Ctrl+T reads the on-screen battle countdown. Use T for turn order.
- FFI-VI: extra equipment/item detail screens support arrow-key review; native page controls remain available.

### Game controller

Button names below use Xbox, with PlayStation in brackets. The mod announces labels appropriate to Xbox, PlayStation or Nintendo controllers.

- Left stick: movement and native menu selection.
- A (Cross): confirm.
- B (Circle): cancel.
- X (Square): native panel toggle where available.
- Y (Triangle): game menu.
- LB/RB (L1/R1): native page/character switching.
- RT (R2): native pause/page-down where available.

### Mod controller

- Back/View/Select: enter or cancel controller mod mode.
- Start/Menu/Options: open the mod menu on the active field, or close it.

#### Normal-state mod actions

- Field D-pad Up/Down: previous/next waypoint.
- Field D-pad Left/Right: previous/next waypoint category.
- Field right stick Up/Down: previous/next destination.
- Field right stick Left/Right: previous/next destination category.
- Field LT (L2/ZL): navigate to the last selected destination or waypoint; start/stop Autowalk when enabled.
- In menus, right stick Up: details, like I.
- In menus, right stick Down: screen controls, like Shift+I.
- Status/bestiary/controls lists: D-pad or left stick Up/Down reviews entries.

#### Mod mode combos

Press Back/Select, then the action button. Simple actions return to normal mode; party/buffer review remains in mod mode until cancelled.

- Dialogue: X (Square) repeats the message.
- Battle: X (Square) reads the active character; Y (Triangle) reads the active turn; LB/RB reviews party members.
- Results/information buffers: LB/RB or D-pad Up/Down reviews lines; D-pad Left/Right goes first/last; X (Square) reads details. On growth/weapon phases, details reads all current-phase deltas.
- Field: X (Square) reads gil; Y (Triangle) reads the map; A (Cross) reads vehicle state.
- Field: RB (R1) starts/repeats the puzzle guide; LB (L1) stops it.
- Field: right stick directions teleport beside the selected destination only when Navigation / Teleport shortcuts is enabled.

#### Stick clicks

- L3+R3 together on the field: toggle Stick Click Normalization.
- Normalization off: L3 toggles beacons; R3 cycles the pathfinding filter.
- Normalization on: native L3/R3 controls pass to the game. In mod mode, L3 toggles beacons and R3 cycles the filter.

#### Mod menu navigation

- D-pad or left stick Up/Down: select.
- D-pad or left stick Left/Right: adjust a value.
- A (Cross): open or toggle.
- B (Circle): return to categories, or close from the root.
- Start/Menu/Options: close directly.
- Right stick Down: read mod-menu controls.
- Keyboard I: describe the selected setting.

## Credits

- bladestorm360: mod author.
- ZKline / BlindGuyNW: original FINAL FANTASY VI screen reader and permission to include its work; inspiration for these mods.
- Stirlock: FINAL FANTASY and FINAL FANTASY III translation help, testing and obtaining Japanese entity names.
- UnexplainedEntity: FINAL FANTASY II translations and testing.
- Lethal Lawn Mower: FINAL FANTASY V translation help.
- G-rad: FINAL FANTASY VI translations, FINAL FANTASY IV testing and entity-name collection.
- Tsuda Kageyu and Vyacheslav Patkov: MinHook and Hacker Disassembler Engine. MinHook 1.3.4 is compiled into the mod; its license is included as MinHook_LICENSE.txt.
- Sam Lantinga and SDL contributors: SDL3; license included as SDL3_LICENSE.txt.
- ethindp and Prism contributors: Prism 0.18.3 speech/braille support. Its upstream license and third-party notices are included under .ffpr-deps/prism/LICENSES.

Mod source: https://github.com/bladestorm360/FFPRCore-Screen-Reader
Prism source: https://github.com/ethindp/prism/tree/94329ebeccbaee7f70b3494a290c9dfaac0184ee


Map accessibility: basic maps offer an arrow-key marker buffer with approximate
bearing/distance. The location map reads highlighted names; Autodetail adds
visible services and counters, or press I manually. Shift+I reads screen controls.
Multiple location details use arrows; native WASD/pan/zoom/switch/cancel remain.
F9 suspends game-context mod shortcuts so native controls can be used, including
inside menus. Press F9 again to restore them. The same persistent switch is in
F8 > Navigation > Controls. F8 and mod-owned dialogs remain usable while Off.
Soundscape entrances and automatic trigger tiles group independently from the
pathfinder's grouping filters, with one town-border exit source per direction.
