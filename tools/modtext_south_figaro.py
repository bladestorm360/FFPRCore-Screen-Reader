"""Verify South Figaro's named choices in the authored localization catalog."""
from pathlib import Path
import json
from modtext_named_choices import choice_rows

root = Path(__file__).resolve().parents[1]
catalog = json.loads((root / 'data/ff6/mod_text.json').read_text(encoding='utf-8'))
choices = choice_rows()[6]
for key in ('Choose Courage.', 'Choose Remove disguise.', 'Choose Remove her bindings.',
            'Choose Take it.', 'Choose Wind the clock.'):
    assert catalog[key] == choices[key], key
print('South Figaro choice labels match all 12 game locales.')
