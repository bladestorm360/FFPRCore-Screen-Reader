"""Verify party speaker bindings from the external native field script and message indexes."""
import argparse
import csv
import json
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT.parent / "tools"
LANGUAGES = ("ja", "en", "fr", "it", "de", "es", "ko", "zht", "zhc", "ru", "th", "pt")
CASTS = {2: range(1, 11), 4: range(1, 14), 5: range(1, 7),
         6: (*range(1, 17), *range(19, 30), 31, 32)}
# FFIII's field companion asset IDs, checked against the native companion
# table and the already reviewed character translations used by navigation.
GUESTS = {33: "サラ", 34: "シド", 35: "デッシュ", 36: "エリア", 37: "アルス",
          38: "ドーガ", 39: "ウネ", 41: "グツコー"}
WITNESSES = {
    2: {"E0089_02_043_a_17": 1},
    3: {"E0017_00_027_a_02": 33},
    4: {"E0074_19_329_a_14": 1},
    5: {"E0052_00_093_a_16": 1, "E0053_01_251_a_02": 2},
    6: {"E0018_02_318_a_02": 2},
}


def text_table(directory, name, language):
    lines = (directory / f"{name}_{language}.txt").read_text(encoding="utf-8-sig").splitlines()
    return dict(line.split("\t", 1) for line in lines if "\t" in line)


def records(master, name, key):
    with (master / f"{name}.txt").open(encoding="utf-8-sig", newline="") as stream:
        return {int(row[key]): row for row in csv.DictReader(stream)}


def field_messages(dump, title, companions=False):
    messages = set()
    with (dump / f"{title}_scripts.jsonl").open(encoding="utf-8-sig") as stream:
        for line in stream:
            script = json.loads(line)
            if not script["submap"].startswith("Map_") or script["name"].startswith("sc_b_"):
                continue
            commands = script["mnemonics"] or ()
            if companions and not any(cmd["mnemonic"] == "SetPuppet" and cmd["operands"]["iValues"][1] == -1020
                                      for cmd in commands):
                continue
            messages.update(cmd["operands"]["sValues"][0] for cmd in commands if cmd["mnemonic"] in {"Msg", "Msg2"})
    return messages


def cast_profiles(number, master, excerpts):
    field_assets = records(master, "field_character_asset", "id")
    if number == 3:
        translations = json.loads((ROOT / "data" / "ff3" / "translation.json").read_text(encoding="utf-8"))
        profiles = {i: {"art": [field_assets[i]["asset_name"]]} for i in GUESTS}
        names = {language: {name if language == "ja" else translations[name][language]: i
                            for i, name in GUESTS.items()} for language in LANGUAGES}
        return profiles, names

    status = records(master, "character_status", "id")
    defaults = records(master, "character_default_name", "character_id")
    assets = records(master, "character_asset", "id")
    field_by_character = {int(row["character_id"]): row["asset_name"] for row in field_assets.values()}
    assert all(int(row["character_id"]) in CASTS.get(number, ()) for row in defaults.values())
    profiles, name_keys, tags = {}, {}, {}
    for i in CASTS.get(number, ()):
        default = defaults.get(i)
        key = (default or status[i])["mes_id_name"]
        canonical = name_keys.setdefault(key, i)
        if default:
            tag = f"({default['tag_name']})"
            assert tags.setdefault(tag, canonical) == canonical
        # FFV's job asset IDs are not character IDs. The field asset table
        # directly associates its five current looks and both Bartz IDs.
        field = (field_by_character[i] if number == 5 else
                 field_assets[int(assets[int(status[i]["character_asset_id"])]["field_character_asset_id"])]["asset_name"])
        profile = profiles.setdefault(canonical, {"ids": [], "art": []})
        profile["ids"].append(i)
        if field not in profile["art"]:
            profile["art"].append(field)

    if number == 4:
        # The reviewed adult Rydia and violet Kain assets are separate field
        # records, while the default character status points to the first form.
        for character, field_id, art in ((4, 4, "mo_ff4_p014_c00"), (2, 7, "mo_ff4_p002_c01")):
            assert field_assets[field_id]["asset_name"] == art
            profiles[character]["art"].append(art)
    counts = Counter(art for profile in profiles.values() for art in profile["art"])
    for profile in profiles.values():
        if any(counts[art] > 1 for art in profile["art"]):
            assert number == 6
            profile["shared"] = True

    names = {}
    for language in LANGUAGES:
        system = text_table(excerpts, "system", language)
        names[language] = tags.copy()
        for key, identity in name_keys.items():
            name = system[key]
            assert name and names[language].setdefault(name, identity) == identity, (number, language, key)
    if number == 2:
        # The Thai story table uses a different spelling for Ricard from the
        # status screen. This exact page identifies him in the other locales.
        page = "E0119_00_043_d_04"
        for language in LANGUAGES:
            label = text_table(excerpts, "story_cha", language)[page]
            if language == "th":
                assert label and names[language].setdefault(label, 8) == 8
            else:
                assert names[language][label] == 8
    return profiles, names


def check(number, excerpts, write):
    title = f"ff{number}"
    dump = TOOLS / "mapdump"
    excerpts = excerpts / title
    catalog_path = ROOT / "data" / title / "appearances.json"
    catalog = json.loads(catalog_path.read_text(encoding="utf-8"))
    profiles, names = cast_profiles(number, dump / f"{title}_master", excerpts)
    messages = field_messages(dump, title, companions=number == 3)
    localized = [
        {page: names[language][name] for page, name in text_table(excerpts, "story_cha", language).items()
         if page in messages and name in names[language]}
        for language in LANGUAGES
    ]
    # Shared page IDs must point to the same person in every localized source.
    bindings = {key: character for key, character in sorted(localized[0].items())
                if all(rows.get(key) == character for rows in localized[1:])}
    unmatched = len(localized[0]) - len(bindings)
    assert all(bindings.get(key) == character for key, character in WITNESSES.get(number, {}).items())
    assert "E0052_00_093_a_15" not in bindings
    if number in (1, 3):
        assert not any(name.startswith("(") and name.endswith(")")
                       for name in text_table(excerpts, "story_cha", "ja").values())
    used = set(bindings.values())
    profiles = {str(i): row for i, row in sorted(profiles.items()) if i in used}
    for row in profiles.values():
        for art in row["art"]:
            entry = catalog[f"Field appearance {art}"]
            assert all(entry[language].strip() for language in LANGUAGES)
    if number == 5:
        assert set(catalog.get("field_party_dialogue", {}).items()) <= set(bindings.items())
    if bindings and write:
        catalog["field_party_dialogue"] = bindings
        catalog["field_party_actors"] = profiles
        catalog_path.write_text(json.dumps(catalog, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    else:
        assert catalog.get("field_party_dialogue", {}) == bindings
        assert catalog.get("field_party_actors", {}) == profiles
    assert not unmatched, (title, unmatched)
    print(f"{title}: {len(bindings)} pages and {len(profiles)} named speakers agree across all {len(LANGUAGES)} locales.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--excerpts", type=Path, default=TOOLS / "party_dialogue_locales_20261130")
    parser.add_argument("--write", action="store_true", help="Regenerate the shipped message and actor tables")
    args = parser.parse_args()
    for number in range(1, 7):
        check(number, args.excerpts, args.write)


if __name__ == "__main__":
    main()
