"""Check the all-game speech contract and the localization of affected recipes."""

import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LOCALES = set('en ja fr it de es ko zht zhc ru pt th'.split())
FOLLOW_UP = re.compile(
    r'\b(?:request\s+(?:(?:the|roof|puzzle)\s+)?(?:guide|guidance|directions)\s+(?:again|after)'
    r'|repeat\s+the\s+guide|then\s+use\s+Shift\+G|use\s+Shift\+G\s+after)\b', re.I
)


def load(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def recipe_strings(value):
    if isinstance(value, dict):
        for key, item in value.items():
            if key in {'text', 'note', 'introduction', 'complete', 'inactive', 'blocked'} and isinstance(item, str) and item:
                yield item
            elif isinstance(item, (dict, list)):
                yield from recipe_strings(item)
    elif isinstance(value, list):
        for item in value:
            yield from recipe_strings(item)


def main():
    files = [*ROOT.glob('data/*/mod_text.json'), *ROOT.glob('data/ff*/puzzles.json')]
    files += [path for path in (ROOT / 'src').rglob('*') if path.suffix in {'.cpp', '.h', '.inl'}]
    files += [*ROOT.glob('tools/author*.py'), *ROOT.glob('tools/modtext*.py'), *ROOT.glob('tools/extend*.py')]
    files.append(ROOT / 'docs/re/ordinary_puzzle_interaction_fixtures_20261106.json')
    for path in files:
        assert not FOLLOW_UP.search(path.read_text(encoding='utf-8-sig')), path.relative_to(ROOT)

    common = load(ROOT / 'data/common/mod_text.json')
    localized = 0
    # FFII and FFIII store their operation instructions in these recipes.
    # FFV and FFVI have both generic and timed route recipes.
    for number in (2, 3, 5, 6):
        folder = ROOT / 'data' / f'ff{number}'
        catalog = common | load(folder / 'mod_text.json')
        recipes = load(folder / 'puzzles.json')
        assert isinstance(recipes, dict)
        for label in set(recipe_strings(recipes)) & catalog.keys():
            translations = catalog[label]
            assert LOCALES <= translations.keys() and all(translations[lang].strip() for lang in LOCALES), label
            localized += 1

    ff6 = load(ROOT / 'data/ff6/puzzles.json')
    continent, = (row for row in ff6['story_guides'] if row['id'] == 'floating_continent')
    contacts = [target for rule in continent['rules'] for target in rule.get('targets', []) if target.get('entity') == 71]
    assert len(contacts) == 2 and all(target['kind'] == 'interact' and not target['text'] for target in contacts)
    print(f'All six games: no follow-up prompts in {len(files)} inputs. {localized} localized recipe strings verified.')


if __name__ == '__main__':
    main()
