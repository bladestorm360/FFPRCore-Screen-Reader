"""Audit the authored Ctrl+M prose and assemble the six shipped catalogs."""

import argparse
import csv
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
DRAFTS = ROOT / "data/map_description_drafts"
GAMES = tuple(f"ff{number}" for number in range(1, 7))
LOCALES = ("en", "ja", "fr", "it", "de", "es", "ko", "zht", "zhc", "ru", "th", "pt")


def unique_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"Duplicate JSON key {key!r}")
        result[key] = value
    return result


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=unique_object)


def distinct_ids(field):
    values = field.split(",")
    if not all(value.isascii() and value.isdecimal() and str(int(value)) == value and int(value) > 0
               for value in values) or len(set(values)) != len(values):
        raise ValueError(f"Invalid map IDs {field!r}")
    return values


def validate_prose(record, source):
    if not isinstance(record, dict) or set(record) != set(LOCALES):
        raise ValueError(f"{source} requires exactly the 12 supported locales")
    for locale, prose in record.items():
        if (not isinstance(prose, str) or not prose or prose != prose.strip()
                or any(ord(char) < 32 for char in prose)):
            raise ValueError(f"{source} has invalid {locale} prose")
        if locale != "en" and prose == record["en"]:
            raise ValueError(f"{source} copied English into {locale}")


def read_drafts():
    english = {game: {} for game in GAMES}
    translated = {game: {} for game in GAMES}

    def add_english(game, ids, prose):
        for identity in distinct_ids(ids):
            if identity in english[game] or not prose or prose != prose.strip():
                raise ValueError(f"{game} map {identity} has duplicate or invalid English prose")
            english[game][identity] = prose

    def add_translation(game, ids, record):
        validate_prose(record, f"{game} map {ids}")
        for identity in distinct_ids(ids):
            if identity in translated[game]:
                raise ValueError(f"{game} map {identity} was translated twice")
            if english[game].get(identity, record["en"]) != record["en"]:
                raise ValueError(f"{game} map {identity} English draft differs from its translation source")
            translated[game][identity] = {locale: record[locale] for locale in LOCALES}

    for game in GAMES:
        file = DRAFTS / f"{game}-en.tsv"
        if file.exists():
            for row in file.read_text(encoding="utf-8").splitlines():
                identity, prose = row.split("\t")
                add_english(game, identity, prose)
    for row in (DRAFTS / "worlds-en.tsv").read_text(encoding="utf-8").splitlines():
        game, identity, prose = row.split("\t")
        add_english(game, identity, prose)

    for filename in ("primary-world-locales.json", "other-world-locales.json"):
        for game, records in read_json(DRAFTS / filename).items():
            for identity, record in records.items():
                add_translation(game, identity, record)
    for game in GAMES:
        file = DRAFTS / f"{game}-locales.json"
        if file.exists():
            for identity, record in read_json(file).items():
                add_translation(game, identity, record)
        file = DRAFTS / f"{game}-complete.tsv"
        if file.exists():
            with file.open(encoding="utf-8", newline="") as stream:
                reader = csv.DictReader(stream, delimiter="\t", quoting=csv.QUOTE_NONE)
                if reader.fieldnames != ["ids", *LOCALES]:
                    raise ValueError(f"{file.name} has an invalid column header")
                for row in reader:
                    identity = row.pop("ids")
                    add_translation(game, identity, row)

    # Each recipe is chosen by the author after reviewing the map art. Phrases
    # carry the same visual claim in each locale and contain full sentences.
    phrases = {}
    with (DRAFTS / "visual_phrases.tsv").open(encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream, delimiter="\t", quoting=csv.QUOTE_NONE)
        if reader.fieldnames != ["key", *LOCALES]:
            raise ValueError("The visual phrase table has an invalid column header")
        for row in reader:
            key = row.pop("key")
            if not key or key in phrases:
                raise ValueError(f"Invalid or duplicate visual phrase {key!r}")
            validate_prose(row, f"Visual phrase {key}")
            phrases[key] = row
    for row in (DRAFTS / "recipes.tsv").read_text(encoding="utf-8").splitlines():
        game, ids, keys = row.split("\t")
        recipe = keys.split()
        if len(recipe) < 2 or len(recipe) != len(set(recipe)):
            raise ValueError(f"{game} map {ids} has an incomplete visual recipe")
        record = {locale: " ".join(phrases[key][locale] for key in recipe) for locale in LOCALES}
        add_translation(game, ids, record)
    return english, translated


def inventory_ids(ranges):
    result = set()
    for item in ranges.split(","):
        bounds = distinct_ids(item.replace("-", ","))
        if len(bounds) > 2 or int(bounds[-1]) < int(bounds[0]):
            raise ValueError(f"Invalid map identity range {item!r}")
        group = {str(value) for value in range(int(bounds[0]), int(bounds[-1]) + 1)}
        if result & group:
            raise ValueError(f"Overlapping map identity range {item!r}")
        result.update(group)
    return result


def required_maps():
    # Only the frozen native inventory's IDs and our coverage decisions enter
    # this ledger. The installed assets and game scripts stay outside Git.
    coverage = read_json(DRAFTS / "coverage.json")
    if set(coverage) != set(GAMES):
        raise ValueError("Coverage must account for all six games")
    result = {}
    for game, scope in coverage.items():
        all_ids = inventory_ids(scope["master_ids"])
        if scope["master_count"] != len(all_ids):
            raise ValueError(f"{game} inventory no longer matches the master count")
        excluded = set()
        for ranges, reason in scope["excluded"].items():
            ids = inventory_ids(ranges)
            if not isinstance(reason, str) or not reason.strip() or ids & excluded or ids - all_ids:
                raise ValueError(f"{game} has an invalid exclusion for {ranges}")
            excluded.update(ids)
        result[game] = all_ids - excluded
        if not result[game]:
            raise ValueError(f"{game} has no playable entries")
    return result


def read_landmarks(required_by_game):
    result = {game: {} for game in GAMES}
    with (DRAFTS / "landmarks.tsv").open(encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream, delimiter="\t", quoting=csv.QUOTE_NONE)
        if reader.fieldnames != ["game", "id", "flag", "value", *LOCALES]:
            raise ValueError("The landmark table has an invalid column header")
        for row in reader:
            game, identity = row.pop("game"), row.pop("id")
            flag, value = row.pop("flag"), row.pop("value")
            source = f"{game} map {identity} landmark {flag}={value}"
            if (identity not in required_by_game.get(game, ()) or not flag.isascii()
                    or not flag.isdecimal() or not 0 <= int(flag) < 1024 or value not in ("0", "1")):
                raise ValueError(f"Invalid {source}")
            validate_prose(row, source)
            entries = result[game].setdefault(identity, [])
            if len(entries) >= 8 or any(
                (entry["flag"], entry["value"]) == (int(flag), int(value)) for entry in entries
            ):
                raise ValueError(f"Duplicate or excessive landmark states for {source}")
            entries.append({"flag": int(flag), "value": int(value), **row})
    return result


def output_catalogs(catalogs, required_by_game, landmarks, write):
    payloads = {}
    ordered_catalogs = {}
    for game in GAMES:
        required = required_by_game[game]
        complete = set(catalogs[game])
        if complete != required:
            missing = sorted(required - complete, key=int)
            extra = sorted(complete - required, key=int)
            raise ValueError(f"{game} has {len(missing)} missing entries {missing[:8]} "
                             f"and {len(extra)} unexpected entries {extra[:8]}")
        records = {identity: catalogs[game][identity] for identity in sorted(required, key=int)}
        for identity, entries in landmarks[game].items():
            records[identity] = {**records[identity], "landmarks": entries}
        ordered_catalogs[game] = records
        payloads[game] = json.dumps(records, ensure_ascii=False, indent=2) + "\n"

    for game, payload in payloads.items():
        path = ROOT / "data" / game / "map_descriptions.json"
        if write:
            path.write_text(payload, encoding="utf-8", newline="\n")
        elif read_json(path) != ordered_catalogs[game]:
            raise ValueError(f"{path.name} for {game} differs from the reviewed source")
    print(f"Verified {sum(map(len, catalogs.values()))} map descriptions in {len(LOCALES)} locales")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--write", action="store_true", help="generate all six production catalogs")
    mode.add_argument("--check", action="store_true", help="verify the six production catalogs")
    args = parser.parse_args()
    try:
        english, translated = read_drafts()
        required = required_maps()
        landmarks = read_landmarks(required)
        for game in GAMES:
            total = set(english[game]) | set(translated[game])
            unknown = total - required[game]
            if unknown:
                raise ValueError(f"{game} drafts contain out-of-scope map identities {sorted(unknown, key=int)}")
            print(f"{game}: {len(total)} of {len(required[game])} drafted, {len(translated[game])} fully localized")
        if args.write or args.check:
            output_catalogs(translated, required, landmarks, args.write)
    except (OSError, TypeError, ValueError, KeyError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
