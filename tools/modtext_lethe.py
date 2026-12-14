"""Check localization for the generic boarding instruction and live fork choices."""
from pathlib import Path
import json

root = Path(__file__).resolve().parents[1]
catalog = json.loads((root / 'data/ff6/mod_text.json').read_text(encoding='utf-8'))
locales = {'en', 'ja', 'fr', 'it', 'de', 'es', 'ko', 'zht', 'zhc', 'ru', 'th', 'pt'}
for key in ('Board the raft.', 'Lethe first fork choice', 'Lethe second fork choice'):
    assert catalog[key].keys() == locales and all(catalog[key].values()), key
print('Lethe: generic boarding and both live fork directions in all 12 languages.')
