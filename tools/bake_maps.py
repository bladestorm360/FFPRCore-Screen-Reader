"""
Bake one compact binary per game from the map dumps (tools/mapdump) for the native mod's
baked-map router: FFPRCore-Screen-Reader/data/<game>/maps.bin, embedded in hid.dll as MAPS_FFN.

Usage:
  python bake_maps.py <ff1|ff2|ff3|ff4|ff5|ff6|all> [--out <dir>] [--check]
  (plain `python`; reads tools/mapdump/<game>_grids.json, _objects.jsonl, _submaps.json and
   <game>_master/{map,transportation,transportation_group,landing_group}.txt)

What is baked, per sub-map (the Tiled sub-map "Map_20011_1"; a world map is "Map_10010"):
  * native movement direction masks per layer (Bottom 0, Ground 1, Upper 2), including
    half-tile restrictions and the native parser's specific diagonal stair connections;
  * the hidden-passage grids (cells the player walks that the game's searcher never enters);
  * world maps: the terrain attribute ids (one per cell, 1-32) and the per-transportation-GROUP
    passability layers "Transportation01".."NN" (0 open, 1 blocked: the riding route grid);
    FFIV Underworld and Moon use the ground collision slot for their on-foot sub-collision faces;
  * the routing objects: entry points (PointIn), exits (GotoMap), layer changes (ToLayer),
    counters (RelayInteraction), talk targets (NPC, ShopNPC, Entity, AnimEntity,
    TreasureBox), teleports (TelepoPoint), vehicle pads (TransportationEventAction),
    events, open triggers, collision entities, save points and IgnoreRoute / MoveArea rects.
Plus the masters the router needs: map id -> sub-map (map.txt: id, map_name), the
transportation rows (id, group, landing group, type, message id), the transportation groups'
32 terrain-type flags and the landing groups' flags.

Binary layout (little-endian; every offset is from the start of the file):
  header   "FFPRMAP1" u32 version(2) u8 game u8[3] pad
           u32 strings_off u32 strings_count      (u32 off per string; UTF-8, NUL-terminated)
           u32 submaps_off u32 submap_count
           u32 maps_off    u32 map_count           ({i32 map_id, u32 submap_index})
           u32 transport_off u32 transport_count   ({i32 id, i32 group, i32 landing_group,
                                                     i32 type, u32 message_str})
           u32 tgroup_off  u32 tgroup_count        ({i32 id, u32 mask32}: bit n-1 = type n ok)
           u32 lgroup_off  u32 lgroup_count        ({i32 id, u32 mask32})
  submap   u32 name_str i32 first_map_id u16 w u16 h u8 flags(bit0 world, bits1..2 native loop axes) u8 layer_mask
           u8 transport_layers u8 pad
           u32 collision_off[3] u32 passage_off[3] u32 attribute_off u32 transport_off
           u32 objects_off u32 object_count
  grid     RLE of bytes: (u16 run_length, u8 value)* until w*h cells; offset 0 = absent.
           Version 2 collision bytes: allowed up/left/right/down bits 1/2/4/8 and native
           diagonal bits 16/32/64/128; zero is blocked. Version 1 used 0 open / 1 blocked.
           Grids and object coordinates are relative to the native MapRange rectangle.
           Layer order Bottom, Ground, Upper. The transport block is transport_layers grids
           back to back, each prefixed with u32 byte size, group 1 first.
  object   u8 type u8 layer i16 tx i16 ty u16 tw u16 th i32 a i32 b i32 c i32 d
           u32 name_str u32 group_str                (34 bytes; fields per type below)
Object fields: PointIn a=point(object_id) b=direction c=entity_id; GotoMap a=dest map_id
b=point_id c=entity_id d=direction; ToLayer a=target layer b=direction c=entity_id;
RelayInteraction a=object_id c=entity_id; NPC/ShopNPC/Entity/AnimEntity/TreasureBox
a=link_object_id b=accept_action_direction c=entity_id d=flags(1 collision, 2 all_layers,
4 script, 8 navigation action, 16 wanders, 32 loose pickup, 64 stand on the Entity tile facing north,
128 interact while standing on the Entity tile;
a TreasureBox also carries content_id << 8 in d);
Warp (baked only: an Event / Entity whose script's Main runs ChangeMap, unless the destination's
continuation script changes map straight back, a cutscene) a=dest map_id b=dest point_id
c=entity_id d=step_on(1 Event, 0 examined, low byte 2 reviewed manual travel + optional approach mask bits 8..11; bit16 ordinary scripted world exit); Event/TransportationEventAction a=script_id b=action_id c=entity_id
d=ignore_route_link_object_id; OpenTrigger a=link_object_id c=entity_id; TelepoPoint
a=goto_entity_id b=pointin_entity_id c=entity_id; CollisionEntity a=collision_type
b=through_condition_type c=entity_id, name_str=target_transportation_ids; SavePoint
c=entity_id; IgnoreRoute / MoveArea / NonEncountArea: the rect only.
Read-only on the dumps. The C++ reader is FFPRCore-Screen-Reader/src/core/field/baked_map.cpp.
"""
import json
import hashlib
import re
import os
import struct
import sys
from audit_event_labels import trap_identifier
from scripted_transition_identity import destination as reviewed_transition_destination, entry_flags as reviewed_transition_entry_flags, conditional_destinations as reviewed_conditional_destinations
from scripted_transition_identity import ff6_scripted_departures, kuza_transfers, quelb_entrances
from submarine_entrances import reviewed as reviewed_submarine_entrance

HERE = os.path.dirname(os.path.abspath(__file__))
MAPDUMP = os.path.abspath(os.path.join(HERE, "..", "..", "tools", "mapdump"))
DEFAULT_OUT = os.path.join(os.path.dirname(HERE), "data")
LAYER_NAMES = ["Bottom", "Ground", "Upper"]
GAMES = ["ff1", "ff2", "ff3", "ff4", "ff5", "ff6"]

# MapConstants.ObjectType (dump_map_objects.OBJ_TYPE_NAME); the baked type byte is the same id.
BAKED_TYPES = {
    "PointIn": 0, "GotoMap": 3, "ToLayer": 4, "Entity": 5, "NPC": 6, "TreasureBox": 7,
    "OpenTrigger": 8, "SavePoint": 9, "AnimEntity": 10, "EffectEntity": 11, "MoveArea": 13,
    "RelayInteraction": 16, "ShopNPC": 17, "CollisionEntity": 19, "TelepoPoint": 20,
    "TransportationEventAction": 21, "IgnoreRoute": 22, "NonEncountArea": 23,
    "Event": 2, "RandomEvent": 28, "SwitchEvent": 30,
    "Warp": 100,   # baked only: an event whose script changes map (a=map_id b=point_id d=step_on)
    "TransitionHelper": 101, # reviewed native-exit companion; original identity fields retained
    "PrecisionPoint": 102, # owned passage point: a/b twice tile-center x/y, c passage, d order
    "CurrentArea": 103, # owned permanent native current rectangle;never a destination
}
TALK_TYPES = {"NPC", "ShopNPC", "Entity", "AnimEntity", "TreasureBox"}


def read_csv(path):
    """Header and rows. The dumped masters end their lines in CR CR LF (dump_masters.py wrote the
    game's CRLF text through a text-mode file), so blank lines appear between rows; they are
    dropped, and a row shorter than the header is padded (trailing empty columns)."""
    rows = [l.strip("\r\n").split(",") for l in open(path, encoding="utf-8") if l.strip()]
    header = rows[0]
    body = [r + [""] * (len(header) - len(r)) for r in rows[1:] if r and r[0].strip()]
    return header, body


def to_int(v, default=0):
    try:
        if v in (None, "", "None"):
            return default
        if isinstance(v, bool):
            return int(v)
        return int(v)
    except (TypeError, ValueError):
        try:
            return int(float(v))
        except (TypeError, ValueError):
            return default


class Strings:
    def __init__(self):
        self.list = [""]
        self.index = {"": 0}

    def add(self, s):
        s = s or ""
        if s not in self.index:
            self.index[s] = len(self.list)
            self.list.append(s)
        return self.index[s]


def rle(cells):
    """(u16 run, u8 value)* over a bytes-like of cell values."""
    out = bytearray()
    n = len(cells)
    i = 0
    while i < n:
        v = cells[i]
        j = i + 1
        while j < n and cells[j] == v and j - i < 65535:
            j += 1
        out += struct.pack("<HB", j - i, v)
        i = j
    return bytes(out)



def tile_row(o):
    """The top tile row of a dumped object.

    Tiled anchors a TILE object (one with a gid: NPCs, chests, exits, relays, switches) at its
    BOTTOM-left corner, a rectangle object at its top-left. dump_map_objects.py stores ty = y / 16
    for both, so every tile object came out one row too far south: Bafsk's clerks were baked at
    row 7 while the live entities stand at row 6, and no counter relay matched (user,
    2026-10-11: "Item Shop Clerk 2 ... No path"). The live positions were right all along.
    """
    y, h = to_int(o.get("y")), to_int(o.get("h"))
    if o.get("gid") is not None:
        return (y - h) // 16
    return y // 16

def layer_index(name):
    for i, n in enumerate(LAYER_NAMES):
        if (name or "").startswith(n):
            return i
    return -1


def collision_rows(coll, li):
    """The collision rows of layer index `li` in a sub-map's collision asset, or None.

    The layers are normally "BottomCollision" / "GroundCollision" / "UpperCollision", but the
    asset is the collision asset, so every tile layer in it is collision data whatever it is
    called: FF2's Map_20071_1 (Josef's house in Salamand) and 13 FF3 maps name theirs
    "GroundObject", and requiring the "Collision" suffix baked them with no open cell at all
    ("No path" to everything in the house; user, 2026-10-11). The suffixed name wins when a
    layer index has both.
    """
    exact = LAYER_NAMES[li] + "Collision"
    if coll.get(exact):
        return coll[exact]
    for ln, rows in coll.items():
        if layer_index(ln) == li and rows:
            return rows
    return None


def baked_collision_layers(game, name, grid, bounds):
    collision = grid.get("collision") or {}
    if game != "ff4" or name not in {"Map_10020", "Map_10030"}:
        return collision
    # The package supplies a separate directional ground overlay for this world.
    rows = (grid.get("sub_collision") or {}).get("GroundSubCollision", [])
    x, y, w, h = bounds
    if (collision or not grid.get("attribute") or not grid.get("transportation")
            or not w or not h or len(rows) < y + h
            or any(len(row) < x + w or "?" in row for row in rows[y:y+h])):
        raise ValueError(f"FFIV {name} requires the extracted GroundSubCollision layer")
    return {"GroundSubCollision": rows}


def grid_cells(rows, w, h, wide):
    """Rows of hex digits (one per cell, or two with `wide`) -> list of ints, row-major."""
    cells = []
    for y in range(h):
        row = rows[y] if y < len(rows) else ""
        for x in range(w):
            if wide:
                t = row[2 * x:2 * x + 2]
                cells.append(int(t, 16) if len(t) == 2 and t != "??" else 0)
            else:
                c = row[x] if x < len(row) else "1"
                cells.append(int(c, 16) if c != "?" else 1)
    return cells


# MapConstants.CollisionFilter / DirectCollision, recovered from the matching
# IL2CPP metadata field initializers. Bits are native allowed directions:
# up=1, left=2, right=4, down=8, diagonals=16/32/64/128.
COLLISION_FILTER = (15, 0, 14, 11, 7, 13, 6, 9, 0, 0, 0, 0, 0, 0)
DIRECT_COLLISION = (0, 0, 0, 0, 0, 0, 0, 0, 11, 22, 208, 104, 219, 126)
DIAGONAL_RULES = (
    (11, 208, -1, -1, 2, 4, 1, 8, 32, 64),
    (104, 22, -1, 1, 2, 4, 8, 1, 128, 16),
    (22, 104, 1, -1, 4, 2, 1, 8, 16, 128),
    (208, 11, 1, 1, 4, 2, 8, 1, 64, 32),
)


def collision_masks(rows, w, h):
    """Recovered MapUtility.ParseCollisionMappingData, without world wrapping.

    Raw triangle tiles are closed; the native parser connects their adjacent
    open cells with specific diagonal stair edges. Half tiles retain cardinal
    direction masks. Treating every nonzero raw id as a wall loses both rules.
    """
    raw = grid_cells(rows, w, h, False)
    result = [COLLISION_FILTER[c] if c < len(COLLISION_FILTER) else 0 for c in raw]

    def index(x, y):
        return y * w + x if 0 <= x < w and 0 <= y < h else -1

    for pos, cell in enumerate(raw):
        direct = DIRECT_COLLISION[cell] if cell < len(DIRECT_COLLISION) else 0
        if not direct:
            continue
        x, y = pos % w, pos // w
        for cmp, rev, dx, dy, hb, hr, vb, vr, hd, vd in DIAGONAL_RULES:
            if direct & cmp != cmp:
                continue
            hi, vi, di = index(x + dx, y), index(x, y + dy), index(x + dx, y + dy)
            hm = result[hi] if hi >= 0 else 0
            vm = result[vi] if vi >= 0 else 0
            dm = result[di] if di >= 0 else 0
            if not (hm & hr and hm & vb and vm & vb and vm & vr):
                continue
            dd = DIRECT_COLLISION[raw[di]] if di >= 0 and raw[di] < len(DIRECT_COLLISION) else 0
            if (dm & hr and dm & vr) or (di > 0 and dd & rev == rev):
                result[hi] |= hd
                result[vi] |= vd
    return result


def map_bounds(info, objects):
    """Native MapRange rectangle, else the tilemap extent (FF6 shared room sheets)."""
    for obj in objects:
        if obj["type_name"] == "MapRange" and obj.get("group") == "entity_default" and obj.get("w") and obj.get("h"):
            # ParseMapRange uses signed integer division, which truncates toward zero.
            # A pixel origin of -2 is tile 0, not Python's floor-divided tile -1.
            def native_div(value):
                value = to_int(value)
                return value // 16 if value >= 0 else -((-value) // 16)
            return tuple(native_div(obj.get(k)) for k in ("x", "y", "w", "h"))
    return 0, 0, to_int(info.get("width")), to_int(info.get("height"))


def crop_rows(rows, bounds, wide=False):
    x, y, w, h = bounds
    stride = 2 if wide else 1
    return [row[x*stride:(x+w)*stride] for row in rows[y:y+h]]


def native_loop_axes(rows, columns):
    """Exact map-master loop metadata; aliases must agree on physical geometry."""
    axes = {}
    for row in rows:
        name = row[columns['map_name']]
        value = to_int(row[columns['loop_type']])
        assert 0 <= value <= 3, (name, value)
        assert name not in axes or axes[name] == value, ('Conflicting loop aliases', name)
        axes[name] = value
    return axes


def loop_flags(world, axes):
    # Preserve existing world bytes/semantics. Explicit axes are needed for
    # collision-grid rooms such as Shrine5F and Flying Fortress4F.
    return 1 if world else axes << 1


def bake_game(game, out_dir, check=False):
    grids = json.load(open(os.path.join(MAPDUMP, f"{game}_grids.json"), encoding="utf-8"))
    submaps = json.load(open(os.path.join(MAPDUMP, f"{game}_submaps.json"), encoding="utf-8"))
    objects = [json.loads(l) for l in open(os.path.join(MAPDUMP, f"{game}_objects.jsonl"), encoding="utf-8")]
    raw_by_sub = {}
    for obj in objects:
        raw_by_sub.setdefault(obj["submap"], []).append(obj)
    bounds = {n: map_bounds(info,raw_by_sub.get(n,[])) for n,info in submaps.items()}
    master = os.path.join(MAPDUMP, f"{game}_master")

    strings = Strings()
    names = sorted(submaps.keys())
    sub_index = {n: i for i, n in enumerate(names)}

    # --- masters -------------------------------------------------------------------------
    h, rows = read_csv(os.path.join(master, "map.txt"))
    col = {c: i for i, c in enumerate(h)}
    loops = native_loop_axes(rows, col)
    maps = []
    first_map_id = {}
    submap_of_mapid = {}   # map master id -> sub-map name (map.txt map_name)
    mapids_of_submap = {}  # sub-map name -> every map master id that uses it
    for r in rows:
        mid, mname = to_int(r[col["id"]]), r[col["map_name"]]
        if mname in sub_index:
            maps.append((mid, sub_index[mname]))
            first_map_id.setdefault(mname, mid)
            submap_of_mapid[mid] = mname
            mapids_of_submap.setdefault(mname, set()).add(mid)
    maps.sort()

    h, rows = read_csv(os.path.join(master, "transportation.txt"))
    col = {c: i for i, c in enumerate(h)}
    transport = []
    for r in rows:
        transport.append((to_int(r[col["id"]]), to_int(r[col["transportation_group_id"]]),
                          to_int(r[col["landing_group_id"]]), to_int(r[col["type_id"]]),
                          strings.add("" if r[col["message_id"]] == "None" else r[col["message_id"]])))

    def flag_rows(fname):
        hh, rr = read_csv(os.path.join(master, fname))
        out = []
        for r in rr:
            mask = 0
            for i in range(1, min(len(r), 33)):
                if r[i].strip() == "1":
                    mask |= 1 << (i - 1)
            out.append((to_int(r[0]), mask))
        return out

    tgroups = flag_rows("transportation_group.txt")
    lgroups = flag_rows("landing_group.txt")

    # --- warps: an event whose script changes map (2026-10-10) ------------------------------
    # script.txt maps an object's script_id to its asset name; a script whose Main segment
    # runs ChangeMap [map_id, point_id] is a teleport: FF1's Citadel of Trials pads
    # (sc_war_30071_N), trapdoors ("落とし穴"), Pandaemonium's warp zones. A step-on Event is
    # a hazard for ordinary routing (the player would be whisked away) and an edge for the
    # cross-map router; an examined Entity is only an edge.
    #
    # NOT a warp (2026-10-11): a cutscene that comes straight back. FF1's opening-credits Event
    # on the Cornelia bridge (Map_10010 (145,145)) runs ChangeMap to the scene map 124, whose
    # arrival script sc_e_0006_1 runs ChangeMap back to the world map: the player ends where
    # they stepped. Baked as a step-on warp it closed the only bridge cell, and every place
    # north of the bridge (Matoya's Cave, Pravoka) was "Requires vehicle" (user, 2026-10-11).
    # The rule: when the ChangeMap's continuation script (its string operand), looked up on the
    # destination map, itself runs ChangeMap to a map id of the ORIGIN sub-map, the event is a
    # round trip and stays a plain Event. Trapdoors, warp pads and script exits ("to the world
    # map") never come back, and a one-way story warp (FF5 "to the Interdimensional Rift",
    # FF4 Devil's Road) goes on to another map: all of those stay warps.
    script_names = {}
    try:
        hs, rs = read_csv(os.path.join(master, "script.txt"))
        cs = {c: i for i, c in enumerate(hs)}
        for r in rs:
            script_names[to_int(r[cs["id"]])] = r[cs["script_name"]]
    except (OSError, KeyError):
        pass
    scripts_by_key = {}   # (submap, script name) -> the dumped script
    scripts_by_parent = {}
    scripts_path = os.path.join(MAPDUMP, f"{game}_scripts.jsonl")
    if os.path.exists(scripts_path):
        for l in open(scripts_path, encoding="utf-8"):
            s = json.loads(l)
            scripts_by_key[(s["submap"], s["name"])] = s
            scripts_by_parent.setdefault((s['map'], s['name']), []).append(s)

    def shared_trap_script(obj, name):
        script = scripts_by_key.get((obj['submap'], name))
        raw = obj.get('name') or ''
        if script or not trap_identifier(raw):
            return script
        # FF5 FieldController.GetScriptData tries MapModel.GetScript then
        # MapManager's resident name bank. Accept only one same-package script.
        candidates = scripts_by_parent.get((obj['map'], name), [])
        return candidates[0] if len(candidates) == 1 else None

    def main_change_map(s):
        """(map_id, point_id, continuation script name) of the first ChangeMap in the script's
        Main segment, or None."""
        segs = s.get("segments") or []
        main_count = next((seg.get("Count", 0) for seg in segs if seg.get("Label") == "Main"), None)
        ms = s.get("mnemonics") or []
        for m in (ms[:main_count] if main_count else ms):
            if m.get("mnemonic") == "ChangeMap":
                ops = m.get("operands") or {}
                iv = ops.get("iValues") or []
                sv = ops.get("sValues") or []
                if len(iv) >= 2 and iv[0] > 0:
                    return int(iv[0]), int(iv[1]), (str(sv[0]) if sv else "")
        return None

    def change_map_targets(s):
        """Every map id a ChangeMap anywhere in the script (any segment) goes to."""
        out = set()
        for m in s.get("mnemonics") or []:
            if m.get("mnemonic") == "ChangeMap":
                iv = (m.get("operands") or {}).get("iValues") or []
                if iv and iv[0] > 0:
                    out.add(int(iv[0]))
        return out

    def round_trip(origin_submap, dest_map_id, continuation):
        """True when the continuation script on the destination map changes map back to a map
        id of the origin sub-map: a cutscene, not a warp. Unknown continuation: False (a warp)."""
        if not continuation:
            return False
        dest_sub = submap_of_mapid.get(dest_map_id)
        cont = scripts_by_key.get((dest_sub, continuation)) if dest_sub else None
        if cont is None:
            return False
        return bool(change_map_targets(cont) & mapids_of_submap.get(origin_submap, set()))

    def ordinary_world_exit(obj,script):
        # Identify travel from matching per-game script/master facts, never from
        # an FFVI convention or the mere presence of a script. Mixed room/world
        # branches and narrative/encounter scripts retain their existing kind.
        if not script or obj['type_name'] not in ('Event','RandomEvent'):return False
        targets=change_map_targets(script)
        if not targets or not all(submap_of_mapid.get(mid,'').startswith('Map_1') for mid in targets):return False
        raw=obj.get('name')or'';name=script['name']
        explicit=bool(re.fullmatch(r'sc_(?:map_)?[0-9_]+_to_(?:world(?:_[0-9]+)?|[0-9]+)',name))
        named=bool(re.search(r'ワールドマップ|world.?map',raw,re.I))
        travel={'Nop','Branch','Jump','Exit','Return','ChangeMap','RemoveTelepoCache','AddTelepoCache','ResetFlag','SetFlag','FadeIn','FadeOut','Wait'}
        commands={m['mnemonic'] for m in script.get('mnemonics')or[]}
        return explicit or (named and commands<=travel)

    warps = 0
    scenes = 0
    arrival_path = os.path.join(DEFAULT_OUT, game, 'warp_arrival_overrides.json')
    arrival_overrides = json.load(open(arrival_path, encoding='utf-8')) if os.path.exists(arrival_path) else []
    stand_on_contacts = {(row['submap'], row['object_id']) for row in arrival_overrides if row.get('stand_on_contact')}
    used_arrivals = set()

    # --- objects per sub-map ---------------------------------------------------------------
    by_sub = {}
    import desert_currents
    for current in desert_currents.areas(game,objects):by_sub.setdefault(current['submap'],[]).append(current)
    for o in objects:
        t = o["type_name"]
        if t not in BAKED_TYPES:
            continue
        # Native FieldEffectBoardEntity owns a solid, non-trigger collider only
        # when PropertyEffectEntity.Collision is true. Retain those route walls,
        # not the thousands of purely decorative effects or new destinations.
        if t == "EffectEntity" and (o.get("props") or {}).get("collision") is not True:
            continue
        # The one sc_transition_* object across the six shipped map sets is
        # Fynn throne room's companion to its native GotoMap. Its script asset
        # is not packaged. Require every reviewed identity and the exact native
        # exit overlap; never suppress a story scene merely for sharing a tile.
        if game=='ff2' and o['submap']=='Map_20041_7' and o['id']==104:
            p=o['props'] or {}
            assert t=='Event' and to_int(p.get('entity_id'))==96 and to_int(p.get('script_id'))==1504
            assert script_names.get(1504)=='sc_transition_20041_7' and to_int(p.get('action_id'))==2
            peers=[x for x in objects if x['submap']==o['submap'] and x['group']==o['group'] and
                   x['layer']==o['layer'] and x['type_name']=='GotoMap' and
                   (x['x'],x['y'],x['w'],x['h'])==(o['x'],o['y'],o['w'],o['h'])]
            assert len(peers)==1 and to_int(peers[0]['props'].get('entity_id'))==84
            assert to_int(peers[0]['props'].get('map_id'))==40 and to_int(peers[0]['props'].get('point_id'))==2
            helper=dict(o,type_name='TransitionHelper')
            by_sub.setdefault(o['submap'],[]).append(helper)
            continue
        by_sub.setdefault(o["submap"], []).append(o)
        sid = to_int((o["props"] or {}).get("script_id"))
        # A reviewed NPC can itself provide a manual physical crossing (Istory's
        # sheep). Ordinary conversations must never become automatic graph edges.
        reviewed_npc_crossing = t == 'NPC' and any(
            row.get('same_map') and row.get('interaction_travel') and row['submap'] == o['submap']
            and row['entity_id'] == to_int((o['props'] or {}).get('entity_id'))
            and row.get('object_id') == o['id'] for row in arrival_overrides)
        if sid and (t in ("Event", "RandomEvent", "Entity", "AnimEntity") or reviewed_npc_crossing):
            s = shared_trap_script(o, script_names.get(sid, ""))
            if departures := ff6_scripted_departures(game, o, s):
                for target, point in departures:
                    arc = dict(o, type_name='Warp', props={
                        'entity_id': o['props']['entity_id'], 'map_id': target,
                        'point_id': point, 'step_on': 1 | (1 << 16),
                    })
                    by_sub[o['submap']].append(arc)
                    warps += 1
                continue
            if entrances := quelb_entrances(game, o, s):
                for target, point, mask in entrances:
                    arc = dict(o, type_name='Warp', props={
                        'entity_id': o['props']['entity_id'], 'map_id': target,
                        'point_id': point, 'step_on': 1 | (mask << 8) | (1 << 16),
                    })
                    by_sub[o['submap']].append(arc)
                    warps += 1
                continue
            if passages := kuza_transfers(game, o, s, scripts_by_key):
                for target, point in passages:
                    arc = dict(o, type_name='Warp', props={
                        'entity_id': o['props']['entity_id'], 'map_id': target,
                        'point_id': point, 'step_on': 1 | (1 << 16),
                    })
                    by_sub[o['submap']].append(arc)
                    warps += 1
                continue
            corrections = [(index, row) for index, row in enumerate(arrival_overrides)
                           if row['submap'] == o['submap'] and row['entity_id'] == to_int((o['props'] or {}).get('entity_id'))
                           and ('object_id' not in row or row['object_id'] == o['id'])]
            for correction in corrections or [None]:
                import ebot_warps
                random_outcomes=ebot_warps.outcomes(game,o,s)
                reviewed_dest=reviewed_transition_destination(game,o,script_names.get(sid,''),scripts_by_key,scripts_by_parent)
                dest = reviewed_dest or (main_change_map(s) if s else None)
                if game == 'ff5':
                    import forest_journeys
                    import death_valley_journey
                    # Keep these scene contacts as scenes while using the
                    # playable arrival for the route graph.
                    dest = forest_journeys.destination(o,s,scripts_by_key) or dest
                    dest = death_valley_journey.destination(o,s,scripts_by_key) or dest
                if correction and correction[1].get('same_map'):
                    index, row = correction
                    assert dest is None
                    assert s and s['name'] == row['continuation']
                    dest = (row['destination_map'], 0, row['continuation'])
                if dest and round_trip(o["submap"], dest[0], dest[2]):
                    scenes += 1   # a cutscene that returns: the cell stays open, no edge
                elif dest:
                    point = dest[1]
                    if correction:
                        index, row = correction
                        assert dest[:2] == (row['destination_map'], row['original_point'])
                        assert dest[2] == row['continuation']
                        cont = s if row.get('same_map') else scripts_by_key[(submap_of_mapid[dest[0]], dest[2])]
                        digest = hashlib.sha256(json.dumps(cont, sort_keys=True, ensure_ascii=False, separators=(',', ':')).encode('utf-8')).hexdigest()
                        assert digest == row['continuation_sha256'], 'Reviewed trap landing script changed'
                        if 'departure_sha256' in row:
                            digest = hashlib.sha256(json.dumps(s, sort_keys=True, ensure_ascii=False, separators=(',', ':')).encode('utf-8')).hexdigest()
                            assert digest == row['departure_sha256'], 'Reviewed route departure script changed'
                        if 'arrival_cell' in row:
                            # Owned graph-only PointIn: scripts may finish somewhere
                            # other than their native ChangeMap point, or on the same map.
                            point = -100000-index
                            x, y, layer = row['arrival_cell']
                            arrival = dict(submap=submap_of_mapid[dest[0]], type_name='PointIn',
                                           tx=x, ty=y, x=x*16, y=y*16, w=16, h=16,
                                           layer=LAYER_NAMES[layer], group='', name='Reviewed trap landing',
                                           props={'object_id':point, 'entity_id':-1})
                            by_sub.setdefault(arrival['submap'],[]).append(arrival)
                        else: point = row['arrival_point']
                        used_arrivals.add(index)
                    w = dict(o)
                    w["type_name"] = "Warp"
                    w["props"] = {"entity_id": (o["props"] or {}).get("entity_id"), "map_id": -1 if correction and correction[1].get('same_map') else dest[0],
                                  "point_id": point, "step_on":
                                  (2 if correction and correction[1].get('interaction_travel') else 1 if t in ('Event','RandomEvent') else 0) |
                                  ((int(correction[1].get('approach_mask',0))<<8) if correction else 0)}
                    if correction and 'recurring_source_cell' in correction[1]:
                        # One native looping turtle owns this recurring pose.
                        # Relocate only its derived manual graph companion;
                        # preserve the physical actor, counters and water grid.
                        assert game=='ff6'and t=='NPC'and o['submap']=='Map_30641_1'and o['id']==19
                        assert correction[1].get('same_map')and correction[1].get('interaction_travel')
                        x,y,layer=correction[1]['recurring_source_cell']
                        assert (x,y,layer)==(47,27,1)
                        w.update(tx=x,ty=y+(1 if w.get('gid')is not None else 0),x=x*16,y=(y+1)*16,layer=LAYER_NAMES[layer])
                        w['props']['step_on']|=1<<20
                    if correction and 'factory_crane_source' in correction[1]:
                        assert game=='ff6' and t=='NPC' and o['submap'] in ('Map_30521_1','Map_30521_11')
                        assert s['name']=='sc_e_0378' and to_int(o['props']['entity_id'])==52
                        x,y,layer=correction[1]['factory_crane_source']
                        assert (x,y,layer) in ((5,22,1),(8,22,1))
                        ox,oy,_,_=bounds[o['submap']]
                        w.update(tx=x+ox,ty=y+oy+(1 if w.get('gid') is not None else 0),layer=LAYER_NAMES[layer])
                        w['props']['step_on']|=1<<30
                    # A reviewed physical fall can share the ordinary-script
                    # resolver (FFV's quicksand). Its exact landing correction
                    # explicitly retains trap semantics,not a silent travel arc.
                    if not(correction and correction[1].get('trap_transfer'))and(reviewed_dest or ordinary_world_exit(o,s) or (correction and correction[1].get('ordinary_travel'))):w['props']['step_on']|=1<<16
                    if correction and correction[1].get('automatic_current'):w['props']['step_on']|=desert_currents.CURRENT_TAG
                    if correction and correction[1].get('elevator'):
                        assert game == 'ff5' and t == 'Entity' and correction[1].get('interaction_travel')
                        w['props']['step_on'] |= 1 << 28
                    if correction and correction[1].get('rope_crossing'):
                        assert game == 'ff4' and correction[1]['same_map'] and t == 'Event'
                        w['props']['step_on'] |= 1 << 27
                    import tycoon_exit
                    w['props']['step_on']|=tycoon_exit.flags(game,o,s)
                    from review_field_event_contacts import scene_transfer
                    w['props']['step_on'] |= scene_transfer(game, o, s, dest)
                    import fork_exits
                    w['props']['step_on']|=fork_exits.flags(game,o,s)
                    if reviewed_dest:w['props']['step_on']|=reviewed_transition_entry_flags(game,o)
                    if reviewed_submarine_entrance(game,o,s,scripts_by_key,submap_of_mapid,dest):
                        # The native entry script owns dismounting. These are
                        # destinations reached in submarine mode, not land doors
                        # or narrative scenes. Whole bodies/arrivals are pinned.
                        w['props']['step_on']|=(1<<16)|(1<<18)
                    # Reviewed mounted scene entry: sc_e_0070 starts Leviathan's
                    # sea scene, then disembarks inside the script before its
                    # ChangeMap(228,1). It must be entered while still sailing.
                    # Bind to script identity/activation, never guessed terrain
                    # or a coordinate exception. Other mounted entries require
                    # their own native/script evidence before extending this set.
                    if game=='ff2' and o['submap']=='Map_10010' and s and s['name']=='sc_e_0070':
                        assert t=='Event' and dest[:2]==(228,1)
                        digest=hashlib.sha256(json.dumps(s,sort_keys=True,ensure_ascii=False,separators=(',',':')).encode('utf-8')).hexdigest()
                        assert digest=='dc8afd54d6cf4c57dd07198f367116322dc09789f55d1b4f21eb9698193c7252', 'Reviewed Ship-entry script changed'
                        assert any(c['mnemonic']=='SysCall' and
                                   c['operands']['sValues'][0]=='乗り物から降りる(BGM変更なし)'
                                   for c in s['mnemonics'][:next(seg['Count'] for seg in s['segments'] if seg['Label']=='Main')])
                        w['props']['step_on']|=1<<17
                    if game=='ff5' and o['submap']=='Map_10010' and s and s['name']=='sc_10010_to_30050':
                        # The canal's native event keeps Ship2 aboard and moves
                        # that same model inside. A town-style landing is invalid.
                        assert t=='Event' and dest[:2]==(210,1)
                        entry_properties=o['props']or{}
                        assert (entry_properties.get('entity_id'),entry_properties.get('script_id'),entry_properties.get('action_id'),entry_properties.get('target_transportation_ids'))==(63,1004,2,'1,2')
                        digest=hashlib.sha256(json.dumps(s,sort_keys=True,ensure_ascii=False,separators=(',',':')).encode('utf-8')).hexdigest()
                        assert digest=='9ba57213b9254e7423bfcb2ac32fdf8a4716cb2d3e1191d2e76a02714cb7fada','Reviewed Torna Ship-entry script changed'
                        w['props']['step_on']|=1<<17
                    if random_outcomes and random_outcomes[0][1]:w['props']['step_on']|=ebot_warps.RANDOM
                    by_sub[o["submap"]].append(w)
                    warps += 1
                    if random_outcomes:
                        assert tuple(dest)==random_outcomes[0][0]and not correction
                        for alternate,random in random_outcomes[1:]:
                            extra=dict(w);extra['props']=dict(w['props'],map_id=alternate[0],point_id=alternate[1])
                            if random:extra['props']['step_on']|=ebot_warps.RANDOM
                            by_sub[o['submap']].append(extra);warps+=1
                    variants=reviewed_conditional_destinations(game,o,s)
                    if variants:
                        assert not correction and tuple(dest)==variants[0]
                        for alternate in variants[1:]:
                            extra=dict(w);extra['props']=dict(w['props'],map_id=alternate[0],point_id=alternate[1])
                            by_sub[o['submap']].append(extra);warps+=1

    assert len(used_arrivals) == len(arrival_overrides), 'Reviewed arrival override did not match its object'

    # Optional owned finer geometry; currently none is shipped. Actual gameplay
    # invalidated the Ice shortcut: normal routes must use B3/B1's real drops.
    # Never treat clearance from trigger centers alone as physical route proof.
    precision_path = os.path.join(DEFAULT_OUT, game, 'precision_passages.json')
    if os.path.exists(precision_path):
        for passage in json.load(open(precision_path, encoding='utf-8'))['passages']:
            room = passage['submap']; layer = passage['layer']; points = passage['points']
            assert game == 'ff1' and room == 'Map_30061_4' and layer == 0
            assert len(points) == 7 and passage['id'] == 1
            assert all(abs(x-bx)+abs(y-by)==1 for (x,y),(bx,by) in zip(points,points[1:])), 'Passage requires ordered cardinal half steps'
            pits = [o for o in objects if o['submap'] == room and o['type_name'] == 'Event' and trap_identifier(o.get('name') or '')]
            assert sorted(to_int(o['props']['entity_id']) for o in pits) == passage['trap_entities']
            for order, (x, y) in enumerate(points):
                # tx/ty remain ordinary footprint coordinates so generic map
                # indexes never mistake the half-grid values for actor cells.
                by_sub[room].append(dict(submap=room, type_name='PrecisionPoint',
                    layer=LAYER_NAMES[layer], tx=x//2, ty=y//2, x=x//2*16,
                    y=y//2*16, w=16, h=16, name='', group='mod_navigation_precision',
                    props=dict(half_x=x, half_y=y, passage=-100000-passage['id'], order=order)))

    if game == 'ff6':
        # The native world initializer moves these same step-on doors. Keep
        # both poses in the graph so its exit indexes can find either one.
        for submap, group, doors, setters in (
            ('Map_10010', 'ev_e_0278', (209, 210), ((114, 115), (137, 138))),
            ('Map_10020', 'ev_e_0674', (154, 155), ((), (81, 82))),
        ):
            native = scripts_by_key[(submap, 'sc_' + submap.lower())]['mnemonics']
            layout = by_sub[submap]
            for i, entity in enumerate(doors):
                (door,) = [obj for obj in layout if obj['type_name'] == 'GotoMap' and
                           obj['group'] == group and obj['props'].get('entity_id') == entity]
                for poses in setters:
                    if not poses:
                        continue  # the Ruin's eastern doors keep their authored positions
                    setup = native[poses[i]]
                    _, actor, body = setup['operands']['iValues'][:3]
                    assert setup['mnemonic'] == 'SetPuppet' and actor == entity
                    move = native[body + 1]
                    x, y = move['operands']['iValues'][:2]
                    assert move['mnemonic'] == 'SetPos' and native[body + 2]['mnemonic'] == 'Exit'
                    pose = dict(door, tx=x, ty=y + 1, x=x * 16, y=(y + 1) * 16)
                    assert door.get('gid') is not None and tile_row(pose) == y
                    if poses == setters[0]:
                        layout[layout.index(door)] = pose
                    else:
                        layout.append(pose)

    def pack_object(o):
        t = o["type_name"]
        p = o["props"] or {}
        a = b = c = d = 0
        name = o.get("name") or ""
        c = to_int(p.get("entity_id"))
        if t == "PointIn":
            a, b = to_int(p.get("object_id")), to_int(p.get("direction"))
        elif t == "GotoMap":
            a, b, d = to_int(p.get("map_id")), to_int(p.get("point_id")), to_int(p.get("direction"))
        elif t == "ToLayer":
            a, b = to_int(p.get("layer"), -1), to_int(p.get("direction"))
        elif t == "RelayInteraction":
            a = to_int(p.get("object_id"))
        elif t == "EffectEntity":
            d = 1 # collision-only role; never an interactive/scene destination
        elif t in TALK_TYPES:
            a = to_int(p.get("link_object_id"))
            b = to_int(p.get("accept_action_direction"), 15) or 15
            same_tile = (o['submap'], o['id']) in stand_on_contacts
            if game == 'ff6' and o['submap'] == 'Map_30600' and 490 <= o['id'] <= 493:
                # These four switches accept Confirm from their own tile.
                # Their zero mask rules out every adjacent approach.
                entity, script = ((135, 606), (96, 613), (87, 614), (80, 615))[o['id'] - 490]
                assert o['group'] == 'entity_default' and p['entity_id'] == entity
                assert p['action_id'] == 2 and p['script_id'] == script and p['front'] is False
                same_tile = True
            if same_tile:
                # Reviewed floor controls keep the native zero mask. Their
                # colocated action accepts a zero displacement, unlike every
                # direction from an adjacent tile.
                assert game == 'ff6' and t == 'Entity' and p['accept_action_direction'] == 0 and not p['collision']
                b = 0
            if game == 'ff5' and o['submap'] == 'Map_20231_4' and c == 23:
                # The fallen book accepts input on all sides, but its actual
                # script exits without reading it when facing East/West. Keep
                # the native successful North/South approaches for every route
                # consumer, including its authoritative current-floor pose.
                assert t == 'Entity' and name == 'sc_e_0224:本棚から落ちた本'
                assert script_names.get(to_int(p.get('script_id'))) == 'sc_e_0224_4'
                source = scripts_by_key[(o['submap'], 'sc_e_0224_4')]['mnemonics']
                digest = hashlib.sha256(json.dumps(source, sort_keys=True, separators=(',', ':'), ensure_ascii=False).encode()).hexdigest()
                assert digest == 'bd6c7f8d4338a71e37091cb9b291ebb1e7d92020e5df2dfb2e9c2039589f9d93', 'Reviewed Catapult book script changed'
                branches = [m for m in source if m['mnemonic'] == 'BranchByPlayerDirection']
                assert len(branches) == 1 and branches[0]['operands']['iValues'][:4] == [2, 12, 7, 12]
                b &= 5
                assert b == 5
            flags = 128 if same_tile else 0
            if p.get("collision") is True or (t in ("NPC", "ShopNPC") and p.get("collision") is not False):
                flags |= 1
            if p.get("all_layers"):
                flags |= 2
            if to_int(p.get("script_id")):
                flags |= 4
            # Match native NPC discovery: RunScript without a script/message
            # is a staged actor, although native CanAction classifies it as talk.
            # Retain its collision/identity for routing; only discovery changes.
            action = to_int(p.get("action_id"))
            inert_npc = t in ("NPC", "ShopNPC") and action == 2 and not (
                to_int(p.get("script_id")) > 0 or p.get("message_key"))
            # Blank Talk with no status or closing message has no dispatch effect.
            # Keep its collider and identity; nonzero scripts remain conservative.
            inert_talk = (t in ("NPC", "ShopNPC") and action == 4 and
                          to_int(p.get("script_id")) == 0 and not p.get("message_key") and
                          to_int(p.get("target_character_status_id")) == 0 and
                          not p.get("close_message_key"))
            if action and not inert_npc and not inert_talk:
                flags |= 8
            if t in ("NPC", "ShopNPC") and to_int(p.get("move_type")) not in (0, 1) and p.get("move_step"):
                flags |= 16   # Native None/Stamp remain on their tile; Area/Route/Following travel.
            if (game == 'ff4' and o['submap'] in ('Map_20271_1', 'Map_20271_2') and t == 'Entity'
                    and script_names.get(to_int(p.get('script_id'))) == 'sc_sty_20271_1'):
                # Both Lunar Whale interiors dispatch the same rest script from
                # the bed tile. North is the in-game bedside presentation.
                assert action == 2 and p['accept_action_direction'] == 0 and p['collision'] is False and p['front'] is False
                flags |= 64
            d = flags
            if t == "TreasureBox":
                if p.get("pick_up") is True:d |= 32  # native disappearing loose treasure
                # The chest's content id above the flag bits (2026-10-11): a chest on another
                # floor is listed by its contents, as the live list names chests.
                d |= max(0, to_int(p.get("content_id"))) << 8
        elif t in ("Event", "TransportationEventAction", "RandomEvent", "SwitchEvent", "TransitionHelper"):
            a, b = to_int(p.get("script_id")), to_int(p.get("action_id"))
            d = to_int(p.get("ignore_route_link_object_id"), -1)
            if t == "TransportationEventAction":
                name = str(p.get("target_transportation_ids") or "") + "|" + name
        elif t == "OpenTrigger":
            a = to_int(p.get("link_object_id"))
        elif t == "TelepoPoint":
            a, b = to_int(p.get("goto_entity_id")), to_int(p.get("pointin_entity_id"))
        elif t == "CollisionEntity":
            a, b = to_int(p.get("collision_type")), to_int(p.get("through_condition_type"))
            name = str(p.get("target_transportation_ids") or "")
        elif t == "Warp":
            a, b, d = to_int(p.get("map_id")), to_int(p.get("point_id")), to_int(p.get("step_on"))
        elif t == 'PrecisionPoint':
            a, b, c, d = (to_int(p.get(key)) for key in ('half_x', 'half_y', 'passage', 'order'))
        elif t == 'CurrentArea':
            a,b,c,d=to_int(p['direction']),0,0,to_int(p['source_entity'])
        layer = layer_index(o.get("layer"))
        if layer < 0:
            layer = 1
        tw = max(1, to_int(o.get("w")) // 16)
        th = max(1, to_int(o.get("h")) // 16)
        ox, oy, _, _ = bounds[o["submap"]]
        return struct.pack("<BBhhHHiiiiII", BAKED_TYPES[t], layer, to_int(o.get("tx"))-ox, tile_row(o)-oy,
                           tw, th, a, b, c, d, strings.add(name), strings.add(o.get("group") or ""))

    # --- sub-map blobs -------------------------------------------------------------------
    blobs = bytearray(b"\0")     # offset zero is reserved for absent data
    sub_recs = []
    stats = {"submaps": 0, "world": 0, "cells": 0, "objects": 0, "bytes": 0}

    def put(data):
        off = len(blobs)
        blobs.extend(data)
        return off

    for n in names:
        info = submaps[n]
        g = grids.get(n) or {}
        region = bounds[n]
        _, _, w, h_ = region
        coll = baked_collision_layers(game, n, g, region)
        passage = g.get("hidden_passage") or {}
        attribute = g.get("attribute") or {}
        transport_layers = g.get("transportation") or {}
        is_world = bool(attribute) and not g.get("collision")
        layer_mask = 0
        coll_off = [0, 0, 0]
        pass_off = [0, 0, 0]
        if w and h_:
            for li in range(3):
                rows = collision_rows(coll, li)
                if rows is None:
                    continue
                cells = collision_masks(crop_rows(rows,region), w, h_)
                coll_off[li] = put(rle(bytes(cells)))
                layer_mask |= 1 << li
                stats["cells"] += w * h_
            for ln, rows in passage.items():
                li = layer_index(ln)
                if li < 0:
                    continue
                cells = grid_cells(crop_rows(rows,region,True), w, h_, True)
                pass_off[li] = put(rle(bytes(1 if c else 0 for c in cells)))
        attr_off = 0
        if attribute and w and h_:
            rows = next(iter(attribute.values()))
            attr_off = put(rle(bytes(min(255, c) for c in grid_cells(crop_rows(rows,region,True), w, h_, True))))
        tr_off = 0
        tr_count = 0
        if transport_layers and w and h_:
            # "Transportation01".."NN": group n is layer n (1-based), in order.
            ordered = sorted(transport_layers.items(), key=lambda kv: kv[0])
            block = bytearray()
            for ln, rows in ordered:
                data = rle(bytes(1 if c else 0 for c in grid_cells(crop_rows(rows,region), w, h_, False)))
                block += struct.pack("<I", len(data)) + data
                tr_count += 1
            tr_off = put(bytes(block))
        objs = by_sub.get(n) or []
        obj_blob = b"".join(pack_object(o) for o in objs)
        obj_off = put(obj_blob) if objs else 0
        sub_recs.append((strings.add(n), first_map_id.get(n, -1), w, h_, loop_flags(is_world, loops.get(n,0)), layer_mask,
                         tr_count, coll_off, pass_off, attr_off, tr_off, obj_off, len(objs)))
        stats["submaps"] += 1
        stats["world"] += 1 if is_world else 0
        stats["objects"] += len(objs)

    # --- assemble ------------------------------------------------------------------------
    HEADER = struct.calcsize("<8sIB3sIIIIIIIIIIII")
    SUBMAP = struct.calcsize("<IihhBBBBIIIIIIIIII")
    sub_table_off = HEADER
    maps_off = sub_table_off + SUBMAP * len(sub_recs)
    transport_off = maps_off + 8 * len(maps)
    tgroup_off = transport_off + 20 * len(transport)
    lgroup_off = tgroup_off + 8 * len(tgroups)
    strings_off = lgroup_off + 8 * len(lgroups)
    # string table: u32 offsets then the UTF-8 bytes
    str_bytes = bytearray()
    str_offs = []
    base = strings_off + 4 * len(strings.list)
    for s in strings.list:
        str_offs.append(base + len(str_bytes))
        str_bytes += s.encode("utf-8") + b"\0"
    blob_base = base + len(str_bytes)
    blob_base += (-blob_base) % 4

    out = bytearray()
    out += struct.pack("<8sIB3sIIIIIIIIIIII", b"FFPRMAP1", 2, GAMES.index(game) + 1, b"\0\0\0",
                       strings_off, len(strings.list), sub_table_off, len(sub_recs), maps_off, len(maps),
                       transport_off, len(transport), tgroup_off, len(tgroups), lgroup_off, len(lgroups))
    assert len(out) == HEADER

    def rel(off):
        return blob_base + off if off else 0

    for (name_i, mid, w, h_, flags, lmask, trc, coff, poff, aoff, troff, ooff, ocount) in sub_recs:
        out += struct.pack("<IihhBBBBIIIIIIIIII", name_i, mid, w, h_, flags, lmask, trc, 0,
                           rel(coff[0]), rel(coff[1]), rel(coff[2]), rel(poff[0]), rel(poff[1]), rel(poff[2]),
                           rel(aoff), rel(troff), rel(ooff) if ocount else 0, ocount)
    for mid, si in maps:
        out += struct.pack("<iI", mid, si)
    for row in transport:
        out += struct.pack("<iiiiI", *row)
    for gid, mask in tgroups:
        out += struct.pack("<iI", gid, mask)
    for gid, mask in lgroups:
        out += struct.pack("<iI", gid, mask)
    assert len(out) == strings_off
    for o in str_offs:
        out += struct.pack("<I", o)
    out += str_bytes
    out += b"\0" * (blob_base - len(out))
    out += blobs
    stats["bytes"] = len(out)

    os.makedirs(os.path.join(out_dir, game), exist_ok=True)
    path = os.path.join(out_dir, game, "maps.bin")
    with open(path, "wb") as f:
        f.write(out)
    print(f"{game}: {stats['submaps']} sub-maps ({stats['world']} world), {stats['objects']} objects "
          f"({warps} warps, {scenes} round-trip cutscenes kept as events), {stats['cells']} collision cells "
          f"-> {stats['bytes']} bytes: {path}")
    if check:
        verify(path, game, grids, names, bounds)


def verify(path, game, grids, names, bounds):
    """Decode every collision grid back and compare with the dump (the RLE round trip)."""
    data = open(path, "rb").read()
    hdr = struct.unpack_from("<8sIB3sIIIIIIIIIIII", data, 0)
    sub_off, count = hdr[6], hdr[7]
    SUBMAP = struct.calcsize("<IihhBBBBIIIIIIIIII")
    bad = 0
    for i in range(count):
        rec = struct.unpack_from("<IihhBBBBIIIIIIIIII", data, sub_off + i * SUBMAP)
        w, h = rec[2], rec[3]
        n = names[i]
        coll = baked_collision_layers(game, n, grids.get(n) or {}, bounds[n])
        for li, ln in enumerate(LAYER_NAMES):
            off = rec[8 + li]
            rows = collision_rows(coll, li)
            if not off:
                if rows:
                    bad += 1
                continue
            cells = []
            p = off
            while len(cells) < w * h:
                run, v = struct.unpack_from("<HB", data, p)
                p += 3
                cells.extend([v] * run)
            want = collision_masks(crop_rows(rows,bounds[n]), w, h)
            if cells != want:
                bad += 1
                print("  mismatch:", n, ln)
    print("  verify:", "OK" if not bad else f"{bad} grid(s) differ")
    if bad:
        raise ValueError(f"{bad} collision grid(s) differ")


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if not args:
        print(__doc__)
        sys.exit(1)
    out_dir = DEFAULT_OUT
    if "--out" in sys.argv:
        out_dir = sys.argv[sys.argv.index("--out") + 1]
    games = GAMES if args[0] == "all" else [args[0]]
    for g in games:
        bake_game(g, out_dir, check="--check" in sys.argv)


if __name__ == "__main__":
    main()
