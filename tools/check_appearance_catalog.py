"""Check exact appearance keys against the frozen local artwork indexes."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import sys


ROOT = Path(__file__).resolve().parents[1]
LANGUAGES = {"en", "ja", "fr", "it", "de", "es", "ko", "zht", "zhc", "ru", "th", "pt"}


def load(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def read_index(directory, files, name):
    path = directory / name
    found = hashlib.sha256(path.read_bytes()).hexdigest()
    if files[name] != found:
        raise ValueError(f"Frozen index changed: {path}")
    return load(path)


def expected_placements(directory, baseline, coverage, title):
    facts = baseline["games"][title]
    files = facts["prior_visual_index_fingerprints"]
    enemies = read_index(directory, files, f"{title}-inventory.json")["enemies"]
    invisible = {int(identity) for identity in coverage[title]["transparent_rows"]}
    invisible.update(int(identity) for identity in coverage[title]["missing"])
    yield from (f"Enemy appearance {art}" for art, row in enemies.items() if row["id"] not in invisible)
    for kind, suffix in (("Field", "field-costumes"), ("Character", "battle-costumes"), ("Weapon", "equipment")):
        for art, row in read_index(directory, files, f"{title}-{suffix}.json").items():
            if row.get("bundle") and (kind != "Weapon" or row.get("id")):
                yield f"{kind} appearance {art}"


def valid_party_bindings(title, actors, pages, catalog):
    if actors is None and pages is None:
        return True
    if (title == "ff1" or not isinstance(actors, dict) or not isinstance(pages, dict) or not pages or
            any(not key or type(value) is not int or not 1 <= value <= 64 for key, value in pages.items()) or
            set(actors) != {str(value) for value in pages.values()}):
        return False
    for profile in actors.values():
        if not isinstance(profile, dict):
            return False
        art = profile.get("art")
        ids = profile.get("ids")
        if (not isinstance(art, list) or not 1 <= len(art) <= 4 or
                any(not isinstance(key, str) or f"Field appearance {key}" not in catalog for key in art)):
            return False
        if title == "ff3":
            if ids is not None:
                return False
        elif (not isinstance(ids, list) or not 1 <= len(ids) <= 4 or
              any(type(value) is not int or not 1 <= value <= 64 for value in ids)):
            return False
        if "shared" in profile and (title != "ff6" or profile["shared"] is not True):
            return False
    return True


def valid_speaker_binding(title, value, catalog):
    def valid_id(actor):
        return type(actor) is int and 0 < actor < 2**31

    def valid_art(art):
        return isinstance(art, str) and f"Field appearance {art}" in catalog

    if type(value) is int:
        return valid_id(value)
    if not isinstance(value, dict):
        return False
    if value.keys() == {"partySlot"}:
        slot = value["partySlot"]
        return title == "ff6" and type(slot) is int and 0 <= slot < 5
    if value.keys() == {"npcScript", "art"}:
        return valid_id(value["npcScript"]) and valid_art(value["art"])
    if value.keys() == {"group"}:
        group = value["group"]
        return (isinstance(group, list) and 2 <= len(group) <= 6 and
                all(isinstance(row, dict) and row.keys() == {"actor", "art"} and
                    valid_id(row["actor"]) and valid_art(row["art"]) for row in group) and
                len({row["actor"] for row in group}) == len(group))
    if value.keys() != {"actors", "art"} and (
        value.keys() != {"actors", "alternate", "art"} or value["alternate"] is not True
    ):
        return False
    actors = value["actors"]
    return (isinstance(actors, list) and 1 <= len(actors) <= 11 and
            all(valid_id(actor) for actor in actors) and len(set(actors)) == len(actors) and
            valid_art(value["art"]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("index_dir", type=Path, help="The external frozen artwork index directory")
    parser.add_argument("titles", nargs="+", choices=[f"ff{n}" for n in range(1, 7)])
    locales = parser.add_mutually_exclusive_group()
    locales.add_argument("--all-locales", action="store_true", help="Require all supported languages")
    locales.add_argument("--locale", action="append", choices=sorted(LANGUAGES),
                         help="Require the given language for a translation checkpoint")
    args = parser.parse_args()
    required = LANGUAGES if args.all_locales else set(args.locale or ())
    baseline = load(ROOT / "docs" / "re" / "visual_inventory_baseline_20261120.json")
    coverage = read_index(args.index_dir, baseline["local_shared_indexes"], "enemy-coverage.json")
    failures = 0
    for title in args.titles:
        expected = set(expected_placements(args.index_dir, baseline, coverage, title))
        if title == "ff6":
            # The talking treasure chest in map 540 uses scenery art.
            expected.add("Field appearance mo_ff6_b032_c00")
        directory = ROOT / "data" / title
        shipped = load(directory / "appearances.json")
        overrides = load(directory / "mod_text.json")
        bindings = shipped.pop("field_dialogue", None)
        party_pages = shipped.pop("field_party_dialogue", None)
        party_actors = shipped.pop("field_party_actors", None)
        if not valid_party_bindings(title, party_actors, party_pages, shipped):
            print(f"{title} invalid party dialogue bindings")
            failures += 1
        if bindings is not None:
            if not isinstance(bindings, dict) or any(
                not location.isdecimal() or not isinstance(scripts, dict) or
                any(not script.startswith("sc_") or not isinstance(pages, dict) or
                    any(not message or not valid_speaker_binding(title, entity, shipped)
                        for message, entity in pages.items())
                    for script, pages in scripts.items())
                for location, scripts in bindings.items()
            ):
                print(f"{title} invalid field dialogue bindings")
                failures += 1
        missing = expected - shipped.keys()
        unexpected = shipped.keys() - expected
        for key in sorted(missing):
            print(f"{title} missing {key}")
        for key in sorted(unexpected):
            if not key.startswith("Status appearance "):
                print(f"{title} unexpected {key}")
                failures += 1
        failures += len(missing)
        absent = Counter()
        for key in sorted(expected & shipped.keys()):
            localized = {**shipped[key], **overrides.get(key, {})}
            if not isinstance(shipped[key].get("en"), str) or not shipped[key]["en"].strip():
                print(f"{title} empty English appearance: {key}")
                failures += 1
            for language in LANGUAGES:
                if not localized.get(language, "").strip():
                    absent[language] += 1
        for language in sorted(required):
            if absent[language]:
                print(f"{title}: {absent[language]} missing descriptions in {language}")
                failures += absent[language]
        print(f"{title}: {len(expected) - len(missing)}/{len(expected)} exact appearance keys. "
              f"Outstanding locale entries: {sum(absent.values())}.")
    return failures != 0


if __name__ == "__main__":
    sys.exit(main())
