"""Verify South Figaro's named choices in the authored localization catalog."""
from pathlib import Path
import json
import sys
from modtext_named_choices import CHOOSE, LANG, choice_rows

root = Path(__file__).resolve().parents[1]
catalog = json.loads((root / 'data/ff6/mod_text.json').read_text(encoding='utf-8'))
choices = choice_rows()[6] if '--native-evidence' in sys.argv else None
for key in ('Choose Courage.', 'Choose Remove disguise.', 'Choose Remove her bindings.',
            'Choose Take it.', 'Choose Wind the clock.'):
    row = catalog[key]
    assert set(row) == set(LANG) and row['en'] == key, key
    for locale in LANG:
        prefix, suffix = CHOOSE[locale].split('{0}')
        line = row[locale]
        assert line.startswith(prefix) and line.endswith(suffix) and len(line) > len(prefix) + len(suffix), (key, locale)
    if choices is not None:
        assert row == choices[key], key
print('South Figaro choice labels verified in all 12 game locales.')
