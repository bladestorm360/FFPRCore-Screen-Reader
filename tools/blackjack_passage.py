"""Exact deck controls and the native cargo door of the Blackjack."""
from pathlib import Path
import hashlib,json
ROOT=Path(__file__).resolve().parents[1]
PROOF=json.loads((ROOT/'docs/re/imperial_travel_native_20261104.json').read_text(encoding='utf-8'))
CARGO_SCRIPT = 'sc_e_0346_0'
CARGO_ROOM = 'Map_20171_5'
CARGO_HASH = '3ff0801136a425c17072a2adf1a2b84fe0f62ffbebbdeb6d7898c5b82d7e1130'


def pin_cargo_script(script):
    encoded = json.dumps(script, sort_keys=True, separators=(',', ':'), ensure_ascii=False)
    assert hashlib.sha256(encoded.encode()).hexdigest() == CARGO_HASH


def cargo_variants(obj, script):
    if obj['submap'] != CARGO_ROOM or obj['id'] != 14:
        return []
    props = obj['props']
    assert (obj['type_name'], obj['group'], obj['layer'], obj['tx'], obj['ty']) == (
        'Event', 'entity_default', 'GroundObject', 10, 37)
    assert (props['entity_id'], props['action_id'], props['script_id']) == (1, 2, 1182)
    assert script['name'] == CARGO_SCRIPT
    pin_cargo_script(script)
    # The story branches select different real World of Balance arrivals.
    return [(1, 23, ''), (1, 42, '')]


def cargo_denial(script, index):
    if (script['submap'], script['name']) != (CARGO_ROOM, CARGO_SCRIPT) or index not in (2, 10, 17):
        return False
    pin_cargo_script(script)
    return True

def entry_flags(obj):
 if obj['submap']!='Map_20170'or obj['props'].get('entity_id')!=9:return 0
 row,=[a for a in PROOF['actors']if a['room']=='Map_20170'and a['entity']==9 and a['type']=='Entity']
 assert(obj['id'],obj['type_name'],obj['group'],obj['name'],[obj['layer'],obj['tx'],obj['ty']],[obj['w'],obj['h']])==(row['object_id'],row['type'],row['group'],row['raw'],row['cell'],row['size'])
 assert row['script']=='sc_e_BJoutboard'
 return 1<<23

def validate(scripts):
 for room,name in(('Map_20170','sc_e_BJoutboard'),('Map_10010','sc_e_BJoutboard_1')):
  body=scripts[room,name]
  assert hashlib.sha256(json.dumps(body['mnemonics'],sort_keys=True,separators=(',',':'),ensure_ascii=False).encode()).hexdigest()==PROOF['source_script_hashes'][room+'/'+name]

def destination(obj, name, scripts):
    if obj['submap'] == CARGO_ROOM and obj['id'] == 14:
        return cargo_variants(obj, scripts[CARGO_ROOM, name])[0]
    if not entry_flags(obj):
        return None
    assert name == 'sc_e_BJoutboard'
    validate(scripts)
    # The dynamic flight uses its native saved position. The generic
    # graph excludes the fallback point in this metadata.
    return (1, 1, 'sc_e_BJoutboard_1')
