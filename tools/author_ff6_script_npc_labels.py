"""Use the existing localized roles for verified native NPCs with script tags."""
import argparse
import csv
import json
import re
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CATALOG = ROOT / 'data/ff6/translation.json'
OBJECTS = ROOT.parent / 'tools/mapdump/ff6_objects.jsonl'
LANGUAGES = set('en ja fr it de es ko zht zhc ru th pt'.split())

ROLES = {
    'ev_e_0020専用:NPC1男性': '男性',
    'ev_e_0020専用:NPC3男性': '男性',
    'sc_e_0146:NPC12魔導アーマー帝国兵': '魔導アーマー帝国兵',
    'sc_e_0150:NPC1お爺さん': 'お爺さん',
    'sc_e_0110:NPC帝国軍隊長': '帝国軍隊長',
    'sc_e_0219:NPC男性': '男性',
    'sc_e_0220:NPC犬': '犬',
    'sc_e_0221:NPC鳥': '鳥',
    'sc_e_0226:NPC1商人': '商人',
    'sc_e_0232:NPC1商人': '商人',
    'sc_e_0225:NPC1初心者の館の男': '初心者の館の男',
    'sc_e_0223:NPC1男性': '男性',
    'sc_e_0247:NPC2踊り子': '踊り子',
    'sc_e_0248:NPC船員': '船員',
    'ev_e_0558：NPC1男性': '男性',
    'ev_e_0558：NPC4女性': '女性',
    'ev_e_0558：NPC7女の子': '女の子',
    'sc_e_0313:NPCダンチョー': 'ダンチョー',
    'sc_e_0113:NPC3帝国兵': '帝国兵',
    'ケフカ:sc_e_0115~0118': 'ケフカ',
    'sc_e_0124~0125:カイエン': 'カイエン',
    'sc_e_0125~0127:カイエン': 'カイエン',
    'sc_e_0127~0128:カイエン': 'カイエン',
    'sc_e_0124~0125:NPC帝国兵2': '帝国兵',
    'sc_e_0125~0127:NPC帝国兵2': '帝国兵',
    'sc_e_0127~0128:NPC帝国兵2': '帝国兵',
    'sc_e_0174:NPC車掌': '車掌',
    'sc_e_0194:NPC幽霊': '幽霊',
    'sc_e_0192:NPC幽霊': '幽霊',
    'sc_e_0191:NPC幽霊': '幽霊',
    'sc_e_0215:カイエンに話しかけ魔列車を後にする': 'カイエン',
    'sc_e_0071:NPC9帝国兵（緑色）': '帝国兵',
    '帝国兵sc_e_0474': '帝国兵',
    '魔導アーマー帝国兵(sc_e_0552)': '魔導アーマー帝国兵',
    '兵士:ev_e_0038': '兵士',
    '幽霊10sc_e_0185': '幽霊',
    '幽霊14sc_e_0185': '幽霊',
    'ロック編中～お酒前:NPC1爺さん': 'お爺さん',
    **{f'sc_e_{101+i:04d}:NPC帝国兵{i}': '帝国兵' for i in range(1,9)},
}
SERVICE_ROLES = {
    '@actor/85/9/sc_e_0226:NPC1商人',
    '@actor/87/14/sc_e_0232:NPC1商人',
}


def can_interact(row):
    prop = row['props']
    action = prop.get('action_id')
    if action == 2:
        return bool(prop.get('script_id') or prop.get('message_key'))
    if action == 4:
        return any(prop.get(key) for key in (
            'script_id','message_key','target_character_status_id','close_message_key'))
    return action not in (0, None) or bool(prop.get('script_id'))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    options = parser.parse_args()
    catalog = json.loads(CATALOG.read_text(encoding='utf-8'))
    maps = defaultdict(list)
    with (OBJECTS.parent/'ff6_master/map.txt').open(encoding='utf-8-sig') as stream:
        for row in csv.DictReader(stream):
            maps[row['map_name']].append(int(row['id']))
    source_names = set()
    interactions = []
    scoped = {}
    with OBJECTS.open(encoding='utf-8') as records:
        for line in records:
            actor = json.loads(line)
            raw = actor['name']
            is_npc = actor['type'] in (6, 17)
            if is_npc and can_interact(actor):
                interactions.append(raw)
            if raw not in ROLES:
                continue
            assert is_npc, f"A non-NPC uses {raw}"
            source_names.add(raw)
            for map_id in maps[actor['submap']]:
                key = f"@actor/{map_id}/{actor['props']['entity_id']}/{raw}"
                # A known service role is more specific than the NPC's art.
                if key not in SERVICE_ROLES:
                    scoped[key] = ROLES[raw]
    assert source_names == ROLES.keys(), 'The reviewed native NPC placements changed'
    # Actor keys also win in Japanese, where unscoped names use native text.
    alias = 'sc_e_0071:NPC9帝国兵'
    scoped[f'@actor/38/103/{alias}'] = '帝国兵'
    for raw, role in (ROLES | scoped | {alias: '帝国兵'}).items():
        label = catalog[role]
        assert label.keys() == LANGUAGES and all(label.values()), role
        if options.check:
            assert catalog.get(raw) == label, raw
        else:
            catalog[raw] = label
    for raw in set(interactions):
        english = catalog.get(raw, {}).get('en', '')
        assert not re.search(r'\bevent[\s#]+\d+', english, re.I), raw
    if not options.check:
        CATALOG.write_text(json.dumps(catalog, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(f'FFVI: {len(ROLES)} raw NPC names and {len(scoped)} actor aliases verified in all 12 languages')


if __name__ == '__main__':
    main()
