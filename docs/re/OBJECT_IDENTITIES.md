# Object identities and interaction appearances, October 22

Implementation/source audit complete for the extracted actionable Entity/AnimEntity
set; combined build and delivery are recorded in the fix register. The first pass
did not finish this audit, and its "unsupported" wording was incorrect. Remaining
identities were traced through sprites, map art, direct messages, script actors
and native interaction contracts. Gameplay activation and physical speech remain
separate player checks.
[Status and remaining gameplay checks](../FIXES_2026_10_22.md).

## Burning Home encounter names

The twelve moving flame contacts in FFVI Burning Home call formations
159 and 160. The door ambush on map 414 calls formation 412. Each
contains Balloons, monster 223. The rescue trigger on map 420 calls
formation 450, whose enemy is Flame Eater, monster 279. The labels use
the native monster names for each of the twelve supported languages.

Field browsing and destination speech use **Battle** and **Boss Battle**
by default. **Speech → Storyline spoilers** switches these to **Battle
with Balloons** and **Battle with Flame Eater**. The speech formatter
matches FFVI map, entity, and script before applying the names, including
when browsing other floors. It reads the preference when speaking and
retains the route identity and approach instructions for each encounter.

The local player log recorded “No active timers” on entry and inside.
The exterior and all nine Burning Home room scripts have no countdown.
The rescue guide activates because these maps have encounter and boss
targets. The Flame Eater follow-up transfers the party out, so collect
both chests before the boss if desired.

## Thamasa item merchant

The local log at 78526.343 identifies the other-floor item merchant
in Thamasa. Map 181 has two actor-zero placements at the same counter,
selected by the story. Both spell out the same localized item shop role.
NPC labels should omit internal flag names and state suffixes. The
shared translator uses the corrected names in live and remote views.

## December 28 FFVI Strago's door and Thamasa merchants

The reported Event points to actor 10 at layer 2, tile (6,22) in map 185.
Native script 568, `sc_e_0540`, transfers both branches to Thamasa
map 180, entrance 8. The post-rescue branch starts `sc_e_0540_1` after
that transfer and records receipt 276. The current bake already contains
the traversable warp. Its native object type is Event, which caused both
Pathfinder projections to label it Scene trigger. The known door identity
now supplies Exit to Thamasa to the live and other-floor views. Storyline
continues to target the same physical threshold for the post-rescue scene.

The player log shows the “After Flag” suffix for both counters on map 182.
The native early NPCs and later shopkeepers share the corresponding armor
and weapon merchant names in all 12 locales. Their display names come
through the existing translation catalog for both selection and interaction.

## December 10 FFV Phantom Village Black Chocobo

The owner log records “Interact: Ride the Chocobo” and the same action
as an NPC name. Both read the localized name for Phantom Village actor
80 on map 177. The label uses Black Chocobo in all 12 languages. Its
native identifier and boarding interaction still resolve to `sc_e_0277`.

## December 10 FFV merged-world pirate ship

The Objects list showed “Ship” and attempted to route to (211,45).
Merged-world map 19 (`Map_10040`) keeps actor 500, the pirate ship
puppet used by `sc_e_0137_6`. The actor has no interaction script or
collision. Its scene can move it away from its editor position.
The live scanner skips that exact actor by map, type, ID and raw name.
The Vehicles list still uses the native transportation models.

## December 10 FFV Library roof scholar

FFV's roof on map 274 labels the song teacher from his script identifier.
The owner log at `598101.453` shows the acquisition phrase in the NPC
list. Actor 66 now uses the role Scholar in all 12 supported languages.
The label is scoped to his native map and actor identity. The NPC label
check exercises the live and cross-floor label lookups.

## December 10 FFV Pyramid Mecha Heads

The Pyramid of Moore 4F moving actors 121 through 126 on map 417 use
their native Mecha Head name in the NPC list and in route instructions.
The owner log at `599425.203` and `599426.953` locates the incorrect
wait prompt for actor 126. Each actor's lookup now uses the game's
localized monster name, with the battle script identifier retained for
matching the actual actor. The live and route snapshot lookups use the
same scoped labels in all 12 supported languages.

## Queued December 8 FFV Quelb well label

The Objects list calls the well in Quelb “Frog”. Installed log session
`439123046`, part 0, records that label at `439654.765` and again at
`439658.468`. The latter readout places the party one step north of
the well. The route reaches the interaction stance at (21,36).

Quelb map 161 (`Map_20180`), actor 86 at layer 1, (21,37), owns the
interaction through `sc_e_0498`. The actor has asset ID 0. The visible
well is part of the map art. Inspecting tile (21,37) in the retained
render `../tools/map_descriptions_20261201/ff5-art/161.png` shows the
stone opening and the bucket assembly above it. The current event
label for this actor is `Frog`.

For the later fix, give this exact object the localized label `Well`
in browsing and arrival prompts. Preserve the existing interaction
stance and confirm that examining the well starts its native scene.

## Queued December 8 FFV Surgate King's Chamber book

The owner reports that `Book1` and `Book2` in the Objects list refer to
the same physical book in Surgate Castle King's Chamber (map 155).
Installed log session `436955562`, part 1, announces `Book1` with
“Navigation map data unavailable” at `438652.609` and `438654.656`.
At `438656.500`, `Book2` is four steps north. Directions from (3,10)
reach the interaction stance at (3,6), and Autowalk reaches the book.

For the later fix, match the live actor and baked entry by identity and
interaction. Expose one reachable entry for this book in the chamber.
Replay the same starting position and check the chamber both locally
and in the wider castle inventory.

## Queued December 8 FFV Moore item shop chest entries

Remove the two placeholder chests from the mod's treasure list in Moore
Item Shop, map 150 (`Map_20161_3`). Match actor 5 at ground-layer (6,7)
and actor 6 at ground-layer (9,7). Installed FFV log session `446497093`,
part 0, lists both as opened and unreachable from town and from inside the
shop. See `446663.859`, `446664.296`, `446821.953`, and `446823.531`.

The reachable counter tiles serve the two shopkeepers. The shopkeepers
occupy the only open tiles beside the chest records, and the floor has
no hidden approach or unlock event. Both records reuse earlier treasure
flags.

Verify the two entries are absent when browsing inside the shop and from
Moore's wider map. The real town treasure on map 147, actor 38, must
remain discoverable and reachable.

## Gate and evidence rules

The reported screenshot is FF2's green barred doorway. The user's interaction text
identifies an Iron gate. Static matching resolves Map_30081_2 / ev_e_0055, entity29,
tile12,31, raw identifier 鉄格子, script77/sc_e_0055 and message E0055_00_192_a_01.
No interaction or game script was executed. The native raw-name label is Iron gate.

Tiled GID2025 is an editor/prefab marker outside the chip_108/chip_109 tile range;
it is not the gate's rendered sprite identity. GID-based propagation was rejected.
Actual mapobject assets were resolved through mapobject master asset_name into the
installed mo_ffN_* asset bundles, and the textures were visually inspected outside
Git. FF2 asset72 is the green barred gate; a live property with that asset ID gets
Iron gate even when its developer name is missing or ambiguous.

`tools/event_label_identities.py` contains52 reviewed mapobject sprite IDs across
all six games. The inspected contact sheets and exact extracted assets remain at
C:/Games/Dev/Unity/FFPR/tools/issuefix_20261022/ffN_object_sprites.png (plus two zooms).
The follow-up adds extra_sprites.png and numbered context-sheet iterations in that
same external directory. No copied sprites, game source or script bodies enter the repository. The table is
mod-owned classification metadata, not a game asset distribution.

| Game | Reviewed sprite IDs and physical labels |
|---|---|
| I | 103 Submarine;106/107/109/111/113 Orb;117/128 Crystal;119 Rock;138 Warp Tile;144 Tablet |
| II | 69/157 Orb;72 Iron gate;173 Ship;175 Ladder |
| III | 124/138 Crystal;126 Orb;135 Chakram;127 Horn;130 Lute;131 Fang;132 Staff;133/134/136 Sword;217 Grass;218 Rock |
| IV | 137/140/141 Crystal;142/143 Sword;144 Spear;145 Guillotine;310/346 Airship |
| V | 95 Crystal;101 Rock;105/106 Book;107 Map;108 Letter;117 Tablet |
| VI | 94 Letter;96 Crystal;103 Statue;106 Machine;151 Raft;157 Weight;265 Diary |

## Script/identifier audit and consumers

`audit_event_labels.py` enumerates12,513 Events-category candidates, including
conditional groups. The follow-up explicitly checks every type5 Entity/type10
AnimEntity with an action, script or direct message:115/55/232/168/471/389 in I–VI,
1,430 total. All have specific identities, with zero neutral classifications or
live/remote lookup mismatches. Map aliases produce1,445 checked lookups. There
are1,693 physical-identity rows in the broader audit, including inactive copies.
The receipt is [event_identity_coverage.json](event_identity_coverage.json).

Sources include52 inspected actual sprite IDs,483 exact reviewed occurrences in
`tools/event_identity_reviews.json`, qualified physical identifiers, native direct
Talk message keys, inspected script actors and repeated physical subjects. Direct
Talk actions were a gap in the first pass: they can identify a gravestone or door
without any script_id. Script-rest beds, healing pots versus fountains, pictures,
bookshelves, costumes, machinery, vehicle controls, moving platforms and wall
panels now have physical names. A reward, a Msg opcode or an opening-door outcome
alone is insufficient. For example, FF6 Map_20110's apparently empty proxy runs
sc_e_0221, which puppets native NPC65, asset70, a bird; it is Bird, not a bridge
inferred from nearby map art. FF5's shared item-message scripts serve barrels,
pots and chests, so their words cannot establish container type.

The review table contains factual locators, field values, classifications and
evidence references only. It validates raw/native IDs before reuse. Matching
named subjects may cover repeated copies on the same map. Container types stay
exact unless the reviewed FF6 empty-chest subject applies; opened copies also
match the reviewed chest's layer/tile position when the game changes its entity
ID. Phoenix Tower's inspected repeated wall panels remain Wall, rather than
speaking their future stairs/battle outcome. Full source-bearing analysis and
context sheets remain outside Git. Local map-art reconstruction uses each actual
package's textures/aliases, bottom-origin tile sampling and animation entries;
it is offline evidence, not a captured gameplay frame.

`event_labels.cpp::safe_event_label` checks a typed PropertyDefaultEntity AssetId,
then a key of native map ID, entity ID, object type and raw identifier, then the
raw-name table. RemoteEntity building passes the same copied map/entity/type/raw
fields on the owned worker. The object type distinguishes FF4's healing Pot from
its same-ID scripted Event helper. No-action scenery copies do not veto a valid
physical identity. Ambiguous active context keys are never chosen by row order.
FF5's zero-asset tablet proxy was matched against its same native identity's
asset117; its initial Orb classification was corrected before delivery.

`@name:` values hold reviewed proper actor names and use the existing per-game
entity catalog, including the user's selected Auto/manual locale. Five missing
canonical actor entries were added from installed native monster/system-message
IDs in12 languages, with those locators in the review table. Other object nouns
use the common mod catalog. The follow-up adds60 nouns; together with the first
delivery's39 changed/new entries,99 recipe entries have checked12-language
coverage. Native names reuse verified catalog entries. Coverage/structure is
checked; no human fluency review is claimed.

No selection, interaction, native script, route geometry or treasure-content
policy changes. All native reads stay on the owner; workers perform immutable
table/locale lookups on copied values. The observer adds no native polling or
unbounded object search. The existing scene/cache lifecycle owns all pointers.
Current data resolves all1,430 actionable candidates; neutral fallback remains
defensive handling for an unrecognized game version or new data, not a permanent
"unsupported object" category. Inactive decorations and nonphysical scene helpers
remain separately classified and do not establish new interactable destinations.

`event_identity_check.py` checks the actual extracted candidates, all native map
aliases, sprite agreement and the real lookup key shape. The actual-source
native_cues fixture verifies shared identifiers resolving to different objects,
typed pot/event separation, barrel/pot script sharing, localized actors and no
native reads on the formatter worker. These do not prove runtime activation of
every conditional group or physical audible timing. No gameplay launch/probe was
used; the remaining player procedure is in TESTING.

## Interaction ! producer, ownership and bounds

`field/interaction_cue.cpp` hooks FieldInteractiveIcon.PlayNear/PlayFront after the
native engine decides range/selection. The icon's type, rendererEnable flag and
actual enabled/on-screen/nontransparent sprite renderer must be ready. Owner must
still match at publication. The cue is `Interact: [object]`. NPC names
and chest type-only labels use existing native readers; other objects use the
same safe_event_label as navigation. Full dialogue still belongs to native interaction.

The December 2 native review covered `NearTarget`, `LeaveTaret`, `Hide`, and both
Play methods across all six games. Each NPC and ordinary object leave method
clears `playingAnimKey` and deactivates the icon through an inlined Hide body.
Chest leave either inlines the same work or calls Hide. This explains why the
old icon-keyed announcement survived the leave callback for some interactables.

Play observes the native animation going from empty to active. Near and Front
changes during the same visible opportunity keep producing one message. The
same NPC, object, chest or vehicle speaks again on a new appearance. A true
draw-enable edge can also reveal an active icon. One next-frame check lets the
renderer enter the visible set if needed.

The 64 slots track outstanding worker ownership and release when work publishes.
They store no spoken text or submitted-marker history. Native Hide and
draw-disable cancel pending work. An inlined leave is rechecked before speech, and
a quick re-entry replaces any pending work for that icon. Map and battle entry
retire epochs and clear them at the safe lifecycle point. Only the copied label
and locale go to the worker. The current speech setting and displayed renderer
gate output.

The all-six `native_cues_check` passed NPC, ordinary object, chest and vehicle
re-entry with the same labels. It also covers held visibility, Near/Front
changes, delayed renderer visibility, rapid replacement and cancellation.
Natural gameplay of the updated candidate is pending. The private scratch
trace is `tools/map_descriptions_20261201/ff*-interaction-body.txt` in the
parent workspace. The replay report is in `build_check/ff5-post-ronka-events-20261202`.

### December 4 NPC interaction names

The FFV log at `125697.562` records “Interact: Scene trigger” on arrival
at the Castle of Bal innkeeper. The next native page offered a room.
The actor's verified navigation label is `Innkeeper` (map 170, actor 18).
The cue treated the script behind the conversation as an event label.

NPC discovery and interaction speech share the live actor name lookup,
including exact role labels, companions and the ordinary object-name
fallback. The interaction cue keeps the descriptive name and leaves the
pathfinder's numbering to its list. Explicit NPC name masks still apply.
Scripted events use the existing spoiler setting and physical labels.
The tree-house moogle uses its reviewed visible label when drawn and
the generic NPC label otherwise.

The all-six interaction fixture covers a scripted innkeeper name, a name
mask, genuine event and object prompts, and queued speech when spoilers
are turned off. The entity scanner fixture covers the discovery caller.
Both fixtures passed on both delivery builds.
[Verified FFV and FFVI installations](../SECURITY_AND_DISTRIBUTION.md#december-4-npc-interaction-names).

### December 15 FFVI named event contacts

The owner heard “Talk to Gau to Form Party” from the NPC list at
102637.437 and from the adjacent Interact cue at 102680.781. Gau's
conversation is the placement at Jun's House, map 17, actor 26.
The nine NPC placements in that room use the game's localized
character names. The other exact named conversation placements in
the audit use Rachel and the Elder. The shared label lookup supplies
these names to the NPC list, Interact and pathfinding cues. The native
script and NPC identity still control each interaction.

The native placement check verified all 11 names in every locale. The
entity scanner, native interaction and all-six NPC label fixtures passed.
The FFVI fixture checked 2,214 identities and 26,568 locale entries.
Gameplay confirmation is open.
[Verified FFVI installation](VISUAL_DESCRIPTIONS_20261119.md#terras-flight-and-the-airship-reader).

### December 15 FFVI airship party contacts

The name audit followed each reserve party member's real conversation.
The Blackjack has 11 contacts in map 121 and seven alternate scripts
reached from those same actors. The Falcon has 14 contacts across maps
269–271. The Falcon reuses entity ID 0 for these actors, so their source
records were matched by floor, conversation script and character model.
The name catalog now uses the game's canonical character spelling in all
12 languages. Most English airship entries already used the names.

The Blackjack's Setzer introduction on map 120, actor 9, also used a
description of his scene as its NPC label. His conversation and model
establish “Setzer” as the label. The native party menus and dialogue
still open through their existing scripts. The native placement and
locale receipt is in `build_check/ffpr-narshe-chest-routes-20261215`.
The all-six NPC label checks and entity scanner check passed. The update
is installed in FFVI. Gameplay confirmation is open.
[Verified local installation](STORYLINE_AUDIT_20261203.md#december-15-narshe-chest-routes).

### December 23 FFVI airship party destinations

The player's Blackjack Flight Deck log showed three NPCs from the other
rooms and omitted every reserve party contact. The reported deck position
was Upper (14,6). The map-state compiler stopped at the first unsupported
character branch in the Lower Passage initializer. The same unsupported
branch affected all three Falcon cabins.

The Pathfinder now projects the four floor initializers using the verified
current-corps and enabled roster checks. FFVI's `BranchByCharacter` at RVA
`B5B680` selects between the current corps and `GetOwnedCharactersClone` at
`57EC30`, using the variant that filters
by `IsEnableCorps`. The field snapshot reuses its bounded corps pass and
reads at most 64 roster entries on the airship maps. The navigation worker
receives two copied masks. Changes to either mask invalidate retained routes.
Unknown membership supplies no speculative destination. Once a room loads,
the live actor supplies the position and interactable identity.

The contacts appear under NPCs with their established localized character
names. Confirm at the NPC runs the game's formation conversation. The
Blackjack retains its story and roster gates, including Gau's roster check
and Mog's progression check. Falcon routes distinguish the Main, Side and
Lower Cabin contacts by their map and native names even though they share
entity ID 0. The four initializer records carry the only baked-data changes.

The focused build passed `opera_route_check`, both map-state checks, the
entity scanner check and the all-six NPC label check. The route test used
the logged Blackjack position and both native Falcon deck arrivals. It
followed six selected NPC journeys to talk range, checked removal after a
party change and required the correct live actor on the loaded floor. The
source name audit checked all 25 contacts and seven Blackjack alternate
conversations in 12 locales. The DLL matched all 79 embedded resources.
FFVI was installed after smoke and payload checks. Gameplay confirmation is
open. [Player check](../TESTING.md#december-23-ffvi-airship-party-destinations)
· [Payload verification](../SECURITY_AND_DISTRIBUTION.md#december-23-ffvi-airship-party-destinations).

## December 15 Narshe Treasure Room and Adventuring School

Map 16 is the Narshe Treasure Room. Its six ordinary chests share the
room with a scripted seventh chest at Ground (6,10). The locked placement
22 uses the same chest art and tile as the closed and opened placements
19 and 24. All three appear in Treasure Chests with the native placement's
state. Placement 22 also announces “Locked Treasure Chest” on its
interaction cue. The shared developer name has separate exact keys for
the actual doors on maps 17 and 180.

The Adventuring School status-effects lesson is map 7 actor 15. This
NPC uses the same instructor model as the surrounding instructors and
directly owns conversation script 52. Navigation and interaction announce
“Instructor” in all 12 locales.

The native and remote FFVI label audit passed, along with the six-game NPC
translation and map-title checks. The broader event identity audit still
has an existing FFV discrepancy for map 133 actor 28. The FFVI-specific
audit and verified local installation are recorded with the street fix.
[FFVI installation](STORYLINE_AUDIT_20261203.md#december-15-narshe-streets-and-the-mine-entrance).

### December 22 Narshe entrance and rest labels

The owner log identifies the Treasure Room entrance from Upper (52,39)
and its two-step route to (52,37). Native Event 197 in map 3 enters map 16
at PointIn 1. The scanner and cross-floor list publish it under Map Exits
as **Exit to Narshe Treasure Room**. Its approach uses the original
step-on doorway and the game retains the conditional arrival scene.

The Weapon Shop back room log identifies Event 6 at Ground (7,13),
two steps west of the player. Its script asks the player whether to rest.
It appears as **Rest** in Events. Its original position and native
choice are used for navigation and play.

The production scanner and Narshe route replays use the same event
identities. Source and pre-fix log evidence are under
`build_check/ffvi-slots-narshe-20261222`.

# October24 passage-label refinement

[Concealing-object evidence](HIDDEN_PASSAGES_20261024.md) now identifies Paul's
wall near his bed, Castle Fynn's wall and Narshe's rock at exact native map/entity
identities. Shared raw names stay context-qualified. Existing Clock/Fireplace and
treasure/category rules remain unchanged; final combined verification is pending.
## Kain's airship on the FFIV world map

The November 11 game log calls the Objects entry at world tile (41,70)
“Tower entrance.” The two native action entities in Map_10010 are 135 and
1126. Both represent Kain's airship at that tile. Their native identifiers
describe travel to the Tower of Zot. The reviewed label names the airship
in all 12 locales. Both identities remain interactive Objects. The Vehicles
category is for player-controlled vehicles and mounts.

The existing event identity check verifies both native contacts, the live
and copied label lookup keys, and the complete FFIV locale catalog.

## November 15 FFIV duplicate navigation markers

The owner's reports are recorded below with evidence from the
current FFIV Steam `ffpr_screen_reader.log`.

- **Lunar Whale, Fat Chocobo.** On map 357, the log lists Fat Chocobo under
  NPCs at 268079.296 and Conversation under Objects at 268081.390. The
  route goals are adjacent at (7,28) and (8,28). Keep the Fat Chocobo NPC
  destination and its native interaction. Remove the redundant Conversation
  destination from Objects and All once its ownership is verified.
- **Surface Overworld, Airship.** The log lists Airship under Objects on
  map 1 at 267901.140, with a route goal of (211,45). The owner suspects it
  represents the Enterprise or hovercraft, which already have named Vehicle
  markers. Verify the object's identity and interaction before suppressing
  it. If it duplicates a named vehicle, keep that vehicle as the destination.
  Preserve independent story contacts such as Kain's airship at (41,70).

Both Lunar Whale interiors bind the named NPC and its adjacent Conversation
contact to native service script 392. The scanner omits only the exact helper
contacts, map 161 entity 101 and map 357 entity 15. The named NPC and the
native conversation are available through their existing routes.

The logged Airship Objects row used an Interactive label. The two authored
surface-world candidates for that label are Lunar Whale scene puppets
1086 and 1127, sprite IDs 310 and 346. The emergence and storage scenes
animate these puppets, which have no independent interaction script. The
scanner omits these two exact identities. The log records the route endpoint
at (211,45) and lacks the live actor ID. The named vehicle models and Kain's
Airship retain their native destination entries.

The focused scanner checks passed for these four marker identities and
verified that Kain's Airship remains in the list. The update is installed
with gameplay confirmation pending.
[Delivery record](../SECURITY_AND_DISTRIBUTION.md#november-19-vehicle-destination-focus-and-ffiv-markers).

## November 17 FFV shop labels expose the Temp suffix

**Deferred.** The current FFV Steam log lists “Weapon Shop (Temp)” at
433107.265 and “Armor Shop (temp)” at 433110.125 in the NPC category.
Remove the parenthesized temporary marker from player-facing navigation
labels regardless of case. These entries should say “Weapon Shop” and
“Armor Shop.” Preserve the underlying identifiers for lookup and routing.

The source catalog now uses the normal shop names for those two aliases.
The label audit also found and removed the same temporary qualifier from
FFIV's Kain and FFV's Stone Statue across their existing locale entries.
