"""Promote completely reviewed physical transfers to ordinary map destinations.

This is offline bake metadata, never runtime script parsing. Whole source and
continuation hashes stay pinned to the existing functional reviews. Narrative
scripts are not identified by the mere presence of ChangeMap.
"""
import hashlib
import json
from event_label_identities import WORLD_EVENT_REVIEWS
from review_travel_bookkeeping import ALLOWED
import phantom_train_exits
import south_figaro_passages
import serpent_passages
import vector_passages
import blackjack_passage

_reviews={(r['game'],r['submap'],r['group'],r['id'],r.get('object_type',2)):r
          for r in WORLD_EVENT_REVIEWS if (r['label'] in
          {'Map entrance','World map transition','Passage'} or 'primary_transfer'in r) and 'continuations' in r}

# These vents alone use floor 428 as transit during their animation. The
# ordinary stairs on that floor retain their own playable routes.
ISLAND_VENT_DESTINATIONS = {
    ('Map_30471_3',6):(430,5,'sc_e_0304_2'),
    ('Map_30471_4',16):(429,2,'sc_e_0497_2'),
    ('Map_30471_4',17):(431,1,'sc_e_0306_2'),
    ('Map_30471_4',18):(432,1,'sc_e_0307_2'),
    ('Map_30471_4',19):(433,1,'sc_e_0308_2'),
    ('Map_30471_5',5):(430,5,'sc_e_0304_2'),
    ('Map_30471_6',7):(430,5,'sc_e_0304_2'),
    ('Map_30471_7',7):(430,5,'sc_e_0304_2'),
}

def entry_flags(game,obj):
    if game == 'ff5' and (obj['submap'], obj['id']) in _METEORITE_TRANSFERS:
        return 1 << 29
    if game=='ff6':
        if flags:=blackjack_passage.entry_flags(obj):return flags
    if game=='ff6'and(flags:=serpent_passages.entry_flags(obj)):return flags
    if game=='ff6'and(flags:=phantom_train_exits.entry_flags(obj)):return flags
    # Called only after destination has validated this exact review's complete
    # source graph. These six native underwater entries dismount inside their
    # script; requiring a ground landing first would make them unreachable.
    row=_reviews.get((int(game.removeprefix('ff')),obj['submap'],obj['group'],obj['id'],obj['type']))
    return 1<<18 if row and row.get('vehicle_entry')=='submarine'else 0

def conditional_destinations(game,obj,script):
    if game=='ff6' and (variants:=blackjack_passage.cargo_variants(obj,script)):return variants
    if game=='ff6'and(variants:=vector_passages.variants(obj,script)):return variants
    row=_reviews.get((int(game.removeprefix('ff')),obj['submap'],obj['group'],obj['id'],obj['type']))
    if not row or row.get('review_grammar')!='contextual_conditional':return []
    assert script and _sha(script)==row['script_sha256'],'Conditional source body changed'
    prop=obj['props']
    assert (prop['action_id'],prop['entity_id'],prop['script_id'],obj['name'])==(row['action_id'],row['entity_id'],row['script_id'],row['raw'])
    main=next(s for s in script['segments']if s['Label']=='Main')
    actual=[[*m['operands']['iValues'][:2],m['operands']['sValues'][0]]for m in
            script['mnemonics'][main['EntryPoint']:main['EntryPoint']+main['Count']]if m['mnemonic']=='ChangeMap']
    assert actual==row['conditional_transfers'] and len(actual)==2,'Conditional destination structure changed'
    return [tuple(v)for v in actual]

def _sha(value):
    return hashlib.sha256(json.dumps(value,sort_keys=True,ensure_ascii=False,
                                    separators=(',',':')).encode()).hexdigest()

def ff6_scripted_departures(game, obj, script):
    """Match FFVI's ordinary scripted world borders and Figaro cellar doors."""
    props = obj['props']
    entity = props.get('entity_id', -1)
    if game != 'ff6':
        return ()
    submap, script_id = obj['submap'], props.get('script_id')
    if submap in ('Map_20051_1', 'Map_20371_1') and script_id in (1203, 1204):
        name, digest, editor_id, point = {
            1203: ('sc_e_0273_0', '4349dc90d53caa7dd719651f81cfe7a0a64e5ce76af0f949ce317780f5eab235', 20, 3),
            1204: ('sc_e_0276_0', 'b2859ee4afb8306eb0b63a84d962feb68a6328e6030c36b18e696e01e1203e17', 21, 2),
        }[script_id]
        world_of_ruin = submap == 'Map_20371_1'
        assert (obj['id'], obj['type_name'], obj['group'], entity, props['action_id']) == (
            editor_id if world_of_ruin else editor_id - 1, 'Event', 'entity_default', 0, 2)
        assert script['name'] == name and _sha(script['mnemonics']) == digest
        # The physical door transfers first. Its optional arrival dialogue
        # keeps the same exterior and entrance in each playable version.
        return ((247 if world_of_ruin else 21, point),)
    if (submap, script_id) == ('Map_30031_5', 1252):
        assert (obj['id'], obj['type_name'], obj['group'], entity, props['action_id'], obj['name']) == (
            14, 'Event', 'entity_default', 1, 2, 'ワールドマップ遷移用トリガー')
        assert script['name'] == 'sc_e_0036_0'
        assert _sha(script['mnemonics']) == '8f12ec00f3d8611c8edc00395658badbcc135f7651a9de2b690a875be86bc4d2'
        return ((1, 4),)
    if (submap, script_id) == ('Map_10010', 1187):
        assert (obj['id'], obj['type_name'], obj['group'], props['action_id'], obj['name']) == (
            entity + 44, 'Event', 'entity_default', 2, '帝国首都ベクタへのGotoMap')
        assert entity in (220, 221) and props['target_transportation_ids'] == '1'
        assert script['name'] == 'sc_e_0461_0'
        assert _sha(script['mnemonics']) == 'ae1b8174c6607ee63b788406c09d60e6f7eb36fe4ee91703106a55745178a7de'
        return (143, 1), (149, 1)
    if (submap, script_id) == ('Map_20250', 1188):
        assert (obj['id'], obj['type_name'], obj['group'], props['action_id'], obj['name']) == (
            entity + 5, 'Event', 'entity_default', 2, '帝国城から帝国首都ベクタへのGotoMap')
        assert 59 <= entity <= 67 and script['name'] == 'sc_e_0469_0'
        assert _sha(script['mnemonics']) == 'b4ac26ee10facd5c530b2b0362a6f11f1660dbc936b9f60d299def58cc9e14d0'
        return (143, 7), (149, 7)
    if (submap, script_id) == ('Map_30421_3', 1181):
        assert (obj['id'], obj['type_name'], obj['group'], entity, props['action_id'], obj['name']) == (
            7, 'Event', 'entity_default', 5, 2, '迷いの森3から迷いの森4orワールドマップへのGoto')
        assert script['name'] == 'sc_e_0214_0'
        assert _sha(script['mnemonics']) == '18c8e3e05ebc143223559391f4f0dc620fe1ab122b74f3f415bd835fce532bb3'
        return (354, 1), (1, 13)
    borders = {
        ('Map_20010', 1180): (324, 352, 'EventGotoMap', 'sc_e_0001_0',
            'ce9c5bff75c3af34cb7e04b9286b7da80517cc3c6e953bb382e73cab01aaea9e', (1, 1), (2, 20)),
        ('Map_20050', 1179): (344, 545, 'フィガロ城からのGotoMap　', 'sc_e_0279_0',
            'b3f13d50c990c2021f24851573a72cc5e1153e58f4ab2d64e8407ba1cfdaaace', (1, 2), (1, 38)),
        ('Map_20370', 1192): (52, 253, 'フィガロ城からのGotoMap　', 'sc_e_0674_0',
            '8f3bfab99947d07452b5812eb24ec521bde31a43d2caf524fae96b6cbe93738f', (2, 8), (2, 28)),
        ('Map_30510', 1169): (148, 153, 'ゾゾからワールドマップへのGoto', 'sc_e_0730_0',
            '21d9cd32bdf70186079c851e76f784ef19ebf03e936f9c3fcb7ba495f3527b6d', (1, 21), (2, 13)),
    }
    if (border := borders.get((submap, script_id))) is None:
        return ()
    first, last, raw, name, digest, original, alternate = border
    assert (obj['type_name'], obj['group'], obj['name'], props['action_id']) == (
        'Event', 'entity_default', raw, 2)
    assert first <= entity <= last
    assert script['name'] == name and _sha(script['mnemonics']) == digest
    # Resolver::active selects the native world or relocation arrival.
    return original, alternate

def kuza_transfers(game, obj, script, scripts):
    if game != 'ff5' or not script:
        return ()
    ids = {
        ('Map_30311_1', 41): (5, 1276, (344, 1), (653, 1)),
        ('Map_30311_2', 9): (4, 1277, (345, 1), (654, 1)),
        ('Map_30311_5', 9): (4, 1277, (345, 1), (654, 1)),
        ('Map_30311_3', 9): (1, 1278, (344, 2), (653, 2)),
        ('Map_30311_6', 9): (1, 1278, (344, 2), (653, 2)),
    }
    key = obj['submap'], obj['id']

    def transfers(body):
        return [tuple(op['operands']['iValues'][:2]) for op in body['mnemonics']
                if op['mnemonic'] == 'ChangeMap']

    if key in ids:
        entity, script_id, original, merged = ids[key]
        row = _reviews[5, obj['submap'], obj['group'], obj['id'], obj['type']]
        assert _sha(script) == row['script_sha256']
        assert (obj['props']['entity_id'], obj['props']['script_id'], obj['props']['action_id']) == (entity, script_id, 2)
        assert transfers(script) == [original, merged]
        return original, merged
    if key != ('Map_30311_4', 35):
        return ()
    assert (obj['props']['entity_id'], obj['props']['script_id'], obj['props']['action_id']) == (3, 2233, 2)
    assert _sha(script) == '3e3a48d9f7217cfdd917019e7743e9ef6eb51e2b1472c4f354a2d3a74f8a313f'
    assert transfers(script) == [(569, 1), (654, 2), (654, 2), (345, 2)]
    cutaway = scripts['Map_30601_5', 'sc_e_0420_1']
    assert _sha(cutaway) == 'c9e6f8680eb99e1f9c4c81887326190f58ca474af98de0cec074ea1fb541018c'
    assert transfers(cutaway) == [(345, 1)]
    for floor, digest in (
            ('Map_30311_3', '998ecf7927865fa2919f47ea58231c8eb27b638204ab781ee019fa608adadb94'),
            ('Map_30311_6', '2e48b7d9f514fdc96d362f7d347ab6d2d41b1dd94062a44c4b6bb5fe3b1f7893')):
        resumed = scripts[floor, 'sc_e_0420_2']
        assert _sha(resumed) == digest and not transfers(resumed)
    # The Rift cutaway returns control in Kuza. Publish the real landing.
    return (345, 2), (654, 2), (345, 1)

def kuza_transfers(game, obj, script, scripts):
    if game != 'ff5' or not script:
        return ()
    passages = {
        ('Map_30311_1', 41): (5, 1276, (344, 1), (653, 1)),
        ('Map_30311_2', 9): (4, 1277, (345, 1), (654, 1)),
        ('Map_30311_5', 9): (4, 1277, (345, 1), (654, 1)),
        ('Map_30311_3', 9): (1, 1278, (344, 2), (653, 2)),
        ('Map_30311_6', 9): (1, 1278, (344, 2), (653, 2)),
    }
    key = obj['submap'], obj['id']

    def transfers(body):
        return [tuple(op['operands']['iValues'][:2]) for op in body['mnemonics']
                if op['mnemonic'] == 'ChangeMap']

    if key in passages:
        entity, script_id, original, merged = passages[key]
        row = _reviews[5, obj['submap'], obj['group'], obj['id'], obj['type']]
        assert _sha(script) == row['script_sha256']
        assert (obj['props']['entity_id'], obj['props']['script_id'], obj['props']['action_id']) == (entity, script_id, 2)
        assert transfers(script) == [original, merged]
        return original, merged
    if key != ('Map_30311_4', 35):
        return ()
    assert (obj['props']['entity_id'], obj['props']['script_id'], obj['props']['action_id']) == (3, 2233, 2)
    assert _sha(script) == '3e3a48d9f7217cfdd917019e7743e9ef6eb51e2b1472c4f354a2d3a74f8a313f'
    assert transfers(script) == [(569, 1), (654, 2), (654, 2), (345, 2)]
    cutaway = scripts['Map_30601_5', 'sc_e_0420_1']
    assert _sha(cutaway) == 'c9e6f8680eb99e1f9c4c81887326190f58ca474af98de0cec074ea1fb541018c'
    assert transfers(cutaway) == [(345, 1)]
    for floor, digest in (
            ('Map_30311_3', '998ecf7927865fa2919f47ea58231c8eb27b638204ab781ee019fa608adadb94'),
            ('Map_30311_6', '2e48b7d9f514fdc96d362f7d347ab6d2d41b1dd94062a44c4b6bb5fe3b1f7893')):
        resumed = scripts[floor, 'sc_e_0420_2']
        assert _sha(resumed) == digest and not transfers(resumed)
    # The Rift cutaway returns control in Kuza. Publish the real landing.
    return (345, 2), (654, 2), (345, 1)


def quelb_entrances(game, obj, script):
    if game != 'ff5':
        return ()
    source = {
        ('Map_10020', 62): (17, 1120, 'sc_world2_to_20180',
            '6ac382ddb72733bc055588d7d061984e6ac868e3d2fd4b58cef19193e81e3e9f'),
        ('Map_10040', 183): (91, 1232, 'sc_world3_to_20180',
            'a627f9ce6b50b7877afaf10dbbb070599e5657094dd8165df75d6a9b2f83dee9'),
    }.get((obj['submap'], obj['id']))
    if source is None:
        return ()
    entity, script_id, name, digest = source
    prop = obj['props']
    assert (obj['type'], obj['group'], prop['entity_id'], prop['script_id'], prop['action_id']) == (
        2, 'entity_default', entity, script_id, 2)
    assert script['name'] == name and _sha(script) == digest
    # Entering from the north faces South and arrives inside the north gate.
    # Other directions use the south entrance, including its first-visit scene.
    return ((161, 1, 14), (161, 6, 1))

def karnak_pub_destination(obj, script_name, scripts):
    variants = {44: 'entity_default', 31: 'ev_e_0052'}
    if obj['submap'] != 'Map_20061_5' or obj['id'] not in variants:
        return None
    prop = obj['props']
    assert (obj['type_name'], obj['group'], prop['entity_id'], prop['script_id'], prop['action_id'], script_name) == (
        'Event', variants[obj['id']], 33, 146, 2, 'sc_e_0052')
    source = scripts[('Map_20061_5', script_name)]
    assert _sha(source) == '0eafe4c2c5b2bca822b43f4adc17b6bc72fc7d1aa5cae7b5fcbd05ad4f8c0439'
    assert _sha(scripts[('Map_20061_6', 'sc_e_0052_1')]) == '500b9ec3981ef76e2a7649c08d83c374d9ca1e399b643641d713b3d6c74ef7a0'
    assert _sha(scripts[('Map_20061_6', 'sc_e_0190')]) == 'd8ac50944011d66b9bb67c4a113749519e8894ade738ef67a205c5b09de9bb2c'
    # The two story scenes play after the same native 2F arrival as plain entry.
    transfers = [(row['operands']['iValues'][:2], row['operands']['sValues'][0])
                 for row in source['mnemonics'] if row['mnemonic'] == 'ChangeMap']
    assert transfers == [([93, 1], ''), ([93, 1], 'sc_e_0052_1'), ([93, 1], 'sc_e_0190')]
    return 93, 1, ''

# The meteor flight is staged on the world map. The other interior is the
# first playable landing. Use the PointIn at the final player pose, even
# where native ChangeMap first places the cutscene at the door.
_METEORITE_TRANSFERS = {
    ('Map_30131_2', 10): (
        'entity_default', 2, 118, 'sc_e_0041',
        'a03821859cae256c20771e4a2c1942543719bc4dc35263eb5f527160235ec18a',
        'sc_e_0041_1', 'b258e1eeb1b5854dd278eb8e926f77e493624861b807554d6660b1dc69cbf5b5',
        247, 1, 'Map_30141_2', 'sc_e_0041_2',
        '74927a58d9cacdb5c8d67b9952c2a2274f1300c9623807622ab5804c3b723c6c', (14, 14), (16, 25)),
    ('Map_30141_2', 16): (
        'ev_e_0001', 8, 356, 'sc_e_0041_3',
        '9ba49db86a708f47ed2897fdb10bb88a1032a7a9a40603380976170ad17a11bb',
        'sc_e_0041_4', 'a35b477bb9ffee055cf6290f6525c1d042066119bb8d14913b05e37178a36d13',
        246, 2, 'Map_30131_2', 'sc_e_0041_5',
        'aae77742ecb62507d3526c8ae86561ba9a218a185db64761244854ef2bdd0a3f', (15, 14), (15, 24)),
}

def meteorite_destination(obj, script_name, scripts):
    row = _METEORITE_TRANSFERS.get((obj['submap'], obj['id']))
    if row is None:
        return None
    group, entity, script_id, departure, root_hash, flight, flight_hash, map_id, point, room, arrival, arrival_hash, pose, placements = row
    prop = obj['props']
    assert (obj['type_name'], obj['group'], prop['entity_id'], prop['script_id'], prop['action_id'], script_name) == (
        'Event', group, entity, script_id, 2, departure)
    root = scripts[(obj['submap'], departure)]
    transit = scripts[('Map_10010', flight)]
    landing = scripts[(room, arrival)]
    assert (_sha(root), _sha(transit), _sha(landing)) == (root_hash, flight_hash, arrival_hash)
    changes = lambda body: {(*op['operands']['iValues'][:2], op['operands']['sValues'][0])
                            for op in body['mnemonics'] if op['mnemonic'] == 'ChangeMap'}
    assert changes(root) == {(1, 1, flight)}
    assert changes(transit) == {(map_id, 1, arrival)} and not changes(landing)
    assert all(landing['mnemonics'][i]['mnemonic'] == 'SetPos' and
               tuple(landing['mnemonics'][i]['operands']['iValues'][:2]) == pose for i in placements)
    return map_id, point, arrival

# Tower roller/duct travel uses movie-only map545 between two playable rooms.
# Pin all three complete bodies. Returning the first transfer strands routing
# in a scene with no player-controlled exit; the final continuation/landing is
# authored separately in warp_arrival_overrides. No generic cutscene collapse.
_TOWER_PASSAGES=(
 ('Map_30871_4',56,12,998,'sc_e_0970','ローラーで別マップへ',
  (('Map_30871_4','sc_e_0970','b2f33fdbc2899c16d68fc208c6e624b6ce28837c59fe57a7ab3fc8fe486fdb89'),
   ('Map_30871_3','sc_e_0970_1','ca819692050687e415f5795a81f9be7a95398fdf1a6dcc8fd8f9012eaf9d4e76'),
   ('Map_30871_2','sc_e_0970_2','0acc00388ed50e56a4fa2e343e9f2b216e400d94bb828b93ce483c7c838fd514')),
  (545,1,'sc_e_0970_1'),(544,3,'sc_e_0970_2')),
 ('Map_30871_2',23,13,999,'sc_e_0971','ダクトで別マップへ',
  (('Map_30871_2','sc_e_0971','e943a916c8681f497bfc04fe2e2a32ec570d27c7072beddff6f7719654c4028b'),
   ('Map_30871_3','sc_e_0971_1','2548f8a485e2642b20374c5bc93c45e21e9f62111e65902b827f5b0d1affe92d'),
   ('Map_30871_4','sc_e_0971_2','5463b6220a3d1657dd98151173057d1708038ed5c0144d7d3631e446519af826')),
  (545,2,'sc_e_0971_1'),(546,2,'sc_e_0971_2')),
)

def tower_destination(obj,script_name,scripts):
    for submap,object_id,entity,script_id,name,raw,chain,first,final in _TOWER_PASSAGES:
        if (obj['submap'],obj['id'])!=(submap,object_id):continue
        prop=obj['props']
        assert (obj['type_name'],obj['group'],prop['entity_id'],prop['script_id'],prop['action_id'],obj['name'],script_name)==\
            ('Entity','entity_default',entity,script_id,2,raw,name),'Tower passage identity changed'
        bodies=[]
        for room,label,digest in chain:
            body=scripts.get((room,label));assert body and _sha(body)==digest,'Tower passage body changed'
            bodies.append(body)
        def transfers(body):
            main=next(s for s in body['segments'] if s['Label']=='Main')
            return [tuple([*m['operands']['iValues'][:2],m['operands']['sValues'][0]])
                    for m in body['mnemonics'][main['EntryPoint']:main['EntryPoint']+main['Count']]
                    if m['mnemonic']=='ChangeMap']
        assert transfers(bodies[0])==[first] and transfers(bodies[1])==[final] and not transfers(bodies[2])
        return final
    return None

def fleet_stairs(obj, script_name, scripts):
    # These native steps only change decks. Their arrival bodies restore the
    # ordinary script, fade in and save. The separate hatch can start a scene.
    links = {
        ('Map_30320', 57): (24, 'マップ遷移用', 'sc_e_0108_2', 349, 1, 'Map_30321_2', 'sc_e_0108_5'),
        ('Map_30321_2', 11): (3, '船内3', 'sc_e_0108_3', 350, 1, 'Map_30321_3', 'sc_e_0108_9'),
        ('Map_30321_2', 9): (1, '甲板', 'sc_e_0108_4', 347, 3, 'Map_30320', 'sc_e_0108_1'),
        ('Map_30321_3', 24): (10, '船室2', 'sc_e_0108_6', 352, 1, 'Map_30321_5', 'sc_e_0108_13'),
        ('Map_30321_3', 27): (6, '船内1', 'sc_e_0108_7', 349, 2, 'Map_30321_2', 'sc_e_0108_5'),
        ('Map_30321_3', 28): (8, '船室1', 'sc_e_0108_8', 351, 1, 'Map_30321_4', 'sc_e_0108_11'),
        ('Map_30321_4', 5): (2, '船内3', 'sc_e_0108_10', 350, 2, 'Map_30321_3', 'sc_e_0108_9'),
        ('Map_30321_5', 19): (2, '船内3', 'sc_e_0108_12', 350, 3, 'Map_30321_3', 'sc_e_0108_9'),
    }
    room = obj['submap']
    row = links.get((room, obj['id']))
    if row is None:
        return None
    actor, raw, label, target, point, target_room, after = row
    prop = obj['props']
    assert (obj['type_name'], obj['group'], prop['entity_id'], prop['action_id'], obj['name'], script_name) == (
        'Event', 'entity_default', actor, 2, raw, label)
    body = scripts[room, label]['mnemonics']
    assert [i['mnemonic'] for i in body] == ['Nop', 'ChangeMap', 'Exit']
    parameters = body[1]['operands']
    assert parameters['iValues'][:2] == [target, point] and parameters['sValues'][0] == after
    continuation = scripts[target_room, after]['mnemonics']
    assert [i['mnemonic'] for i in continuation] == ['Nop', 'ChangeScript', 'FadeIn', 'AutoSave', 'Exit']
    return target, point, after


def destination(game,obj,script_name,scripts,parents):
    """Return one proven native destination/point/continuation, or no promotion.

    A multi-destination or multi-arrival script keeps its previous classification
    until its native branch/arrival behavior has been resolved. Exact native
    actor identity is required even when a developer name happens to match.
    """
    n=int(game.removeprefix('ff'))
    if n == 5 and (stairs := fleet_stairs(obj, script_name, scripts)):
        return stairs
    if n == 5 and (meteorite := meteorite_destination(obj, script_name, scripts)):
        return meteorite
    if n == 5 and (pub := karnak_pub_destination(obj, script_name, scripts)):
        return pub
    if n==6:
        import solitary_passage
        if passage:=solitary_passage.destination(obj,script_name,scripts):return passage
    if n==6:
        import cyan_passage
        if passage:=cyan_passage.destination(obj,script_name,scripts):return passage
    if n==6:
        import veldt_cave_passage
        if passage:=veldt_cave_passage.destination(obj,script_name,scripts):return passage
    if n==6:
        import late_opera_passage
        if passage:=late_opera_passage.destination(obj,script_name,scripts):return passage
    if n==6:
        if passage:=blackjack_passage.destination(obj,script_name,scripts):return passage
    if n==6 and(passage:=vector_passages.destination(obj,script_name,scripts)):return passage
    if n==6 and(passage:=serpent_passages.destination(obj,script_name,scripts)):return passage
    if n==6 and(train:=phantom_train_exits.destination(obj,script_name,scripts)):return train
    if n==6 and(passage:=south_figaro_passages.destination(obj,script_name,scripts)):return passage
    if n==6 and (tower:=tower_destination(obj,script_name,scripts)):return tower
    row=_reviews.get((n,obj['submap'],obj['group'],obj['id'],obj['type']))
    if not row or obj['type_name'] not in ('Event','RandomEvent'):return None
    if row.get('review_grammar')not in ('travel_bookkeeping','contextual_transfer','contextual_conditional') and not row['reason'].startswith('complete travel-only'):return None
    prop=obj.get('props')or{}
    assert (row['raw'],row['entity_id'],row['script_id'],row.get('action_id',2),row['script_name'])==(
        obj['name'],prop.get('entity_id'),prop.get('script_id'),prop.get('action_id'),script_name), 'Reviewed transfer identity changed'
    root=scripts.get((obj['submap'],script_name))
    if root is None:
        candidates=[s for s in parents.get((obj['map'],script_name),[]) if _sha(s)==row['script_sha256']]
        if not candidates:
            candidates=[s for (sub,name),s in scripts.items() if name==script_name and _sha(s)==row['script_sha256']]
        assert candidates,'Reviewed transfer root is missing or changed'
        root=candidates[0]
    assert _sha(root)==row['script_sha256'],'Reviewed transfer root changed'
    bodies=[root]
    for child in row['continuations']:
        body=scripts.get((child['submap'],child['script']))
        assert body and _sha(body['mnemonics'])==child['body_sha256'],'Reviewed transfer continuation changed'
        bodies.append(body)
    if row.get('review_grammar')=='contextual_conditional':
        # Both native branches remain manual event transfers. Baking a second
        # real arc and destination-specific availability does not invent an
        # unconditional entrance or guess its current destination at capture.
        conditional_destinations(game,obj,root)
        return None
    if row.get('review_grammar')=='contextual_transfer':
        # Exact contextual review, not a generalized no-dialogue heuristic.
        # Preserve the existing first Main transfer and arrival script. Room
        # initializers can have other exits in unused segments; those are not
        # additional destinations of the selected entrance. Differing native
        # Main destinations require a separate branch/arrival proof.
        main=next(s for s in root['segments']if s['Label']=='Main')
        changes=[m['operands']for m in root['mnemonics'][main['EntryPoint']:main['EntryPoint']+main['Count']]if m['mnemonic']=='ChangeMap']
        assert changes and len({tuple(v['iValues'][:2])for v in changes})==1,'Conditional transfer needs exact native branch evidence'
        first=changes[0];actual=[*first['iValues'][:2],first['sValues'][0]]
        assert actual==row['primary_transfer'],'Reviewed primary transfer changed'
        if n == 5 and (locator := (obj['submap'],obj['id'])) in ISLAND_VENT_DESTINATIONS:
            final = ISLAND_VENT_DESTINATIONS[locator]
            assert actual[0] == 428 and bodies[1]['submap'] == 'Map_30471_2' and bodies[1]['name'] == actual[2]
            assert bodies[2]['name'] == final[2]
            moves = [(*m['operands']['iValues'][:2],m['operands']['sValues'][0])
                     for m in bodies[1]['mnemonics'] if m['mnemonic'] == 'ChangeMap']
            assert moves == [final] and not any(m['mnemonic'] == 'ChangeMap' for m in bodies[2]['mnemonics'])
            return final
        if final:=row.get('final_transfer'):
            # One exact reviewed two-stage teleport. The intermediate world is
            # not player-controlled; arrival override owns the final SetPos.
            assert n==4 and row['script_name']=='sc_e_0031'and final==[29,1,'sc_e_0031_2']
            assert any(m['mnemonic']=='ChangeMap'and [*m['operands']['iValues'][:2],m['operands']['sValues'][0]]==final
                       for s in bodies[1:]for m in s['mnemonics'])
            return tuple(final)
        return tuple(actual)
    commands={m['mnemonic'] for s in bodies for m in s['mnemonics']}
    assert commands<=ALLOWED,'Reviewed physical transfer now contains unreviewed behavior'
    targets=set()
    for source in bodies:
        for m in source['mnemonics']:
            if m['mnemonic']!='ChangeMap':continue
            operands=m.get('operands')or{}
            ints=operands.get('iValues')or[];strings=operands.get('sValues')or[]
            if len(ints)<2 or ints[0]<=0:return None
            targets.add((int(ints[0]),int(ints[1]),strings[0] if strings else ''))
    return next(iter(targets)) if len(targets)==1 else None
