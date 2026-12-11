"""Audit all six condition presentation tables, retaining facts rather than game code.

The runtime policy only permits an exact condition name for a unique effect asset.
Shared/unknown visual identities use a generic description after renderer proof.
An asset ID is a candidate, never proof that an enemy actually displays it.
"""
import collections
import csv
import hashlib
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
DUMP = ROOT.parent / 'tools' / 'mapdump'
# The installed Reflect loaders select a dedicated application effect. The
# master row in each title describes the separate spell-bounce effect.
PRESENTATION_OVERRIDES = {5: {351: 413}, 6: {1162: 413}}

# Installed particle and body-color applications reviewed in ENEMY_STATUS.md.
# Reflect uses the separate native application asset in V and VI.
CONFIRMED_APPLICATION_EFFECTS = {
    1: {6: 85, 7: 86, 8: 84, 9: 88, 10: 87, 12: 83},
    2: {6: 49, 7: 50, 8: 48, 9: 52, 10: 51, 12: 47, 16: 206, 19: 202, 204: 378},
    3: {6: 38, 7: 39, 8: 37, 9: 41, 10: 40, 12: 36, 15: 131, 19: 128},
    4: {6: 49, 7: 50, 9: 52, 10: 51, 12: 47, 15: 157, 16: 158, 17: 156, 19: 154, 412: 155},
    5: {6: 41, 7: 42, 8: 297, 9: 44, 10: 43, 12: 40, 15: 96, 16: 97, 17: 95, 19: 93, 413: 351},
    6: {6: 68, 7: 236, 9: 70, 10: 69, 12: 67, 15: 330, 16: 331, 17: 329, 19: 327, 412: 328, 413: 1162},
}


def build(number):
    path = DUMP / f'ff{number}_master' / 'condition.txt'
    raw = path.read_bytes()
    rows = list(csv.DictReader(line for line in raw.decode('utf-8-sig').splitlines() if line.strip()))
    assets = collections.defaultdict(set)
    facts = []
    for row in rows:
        kind, asset = int(row['condition_type']), int(row['battle_effect_asset_id'])
        if asset > 0:
            assets[asset].add(kind)
        facts.append({'id': int(row['id']), 'type': kind, 'message_key': row['mes_id_name'],
                      'effect_asset': asset, 'native_target_type': int(row['target_type'])})
    overrides = PRESENTATION_OVERRIDES.get(number, {})
    for asset, kind in overrides.items():
        assets[asset].add(kind)
    policy = {str(asset): {'unique': len(types) == 1, 'types': sorted(types)}
              for asset, types in sorted(assets.items())}
    approved = CONFIRMED_APPLICATION_EFFECTS[number]
    assert all(assets[asset] == {kind} for kind, asset in approved.items())
    policy['@confirmed_add'] = {
        str(row['id']): row['type'] for row in facts
        if row['type'] in approved and (
            row['effect_asset'] == approved[row['type']] or overrides.get(approved[row['type']]) == row['type'])
    }
    report = {'game': number, 'source': str(path.relative_to(ROOT.parent)),
              'source_sha256': hashlib.sha256(raw).hexdigest(), 'conditions': facts,
              'critical': [row for row in facts if row['type'] == 4],
              'limits': 'Asset metadata establishes candidates only. Runtime requires actual native enemy effect creation and visible renderer proof. Shared assets have no unique exact-name approval.'}
    if overrides:
        report['native_application_effects'] = {str(asset): kind for asset, kind in overrides.items()}
    return policy, report


def main():
    checking = '--check' in sys.argv
    for n in range(1, 7):
        policy, report = build(n)
        outputs = {ROOT / 'data' / f'ff{n}' / 'condition_visuals.json': policy,
                   ROOT / 'docs' / 're' / f'ff{n}_condition_visual_audit.json': report}
        for path, value in outputs.items():
            if checking:
                assert json.loads(path.read_text(encoding='utf-8')) == value, f'Stale condition evidence: {path}'
            else:
                path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
        print(f'FF{n}: {len(report["conditions"])} condition records, {len(policy)} effect assets; Critical effect IDs {[row["effect_asset"] for row in report["critical"]]}')


if __name__ == '__main__':
    main()
