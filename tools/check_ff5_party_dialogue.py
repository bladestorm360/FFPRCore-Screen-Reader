"""Verify FFV party speaker IDs from the external native field script index."""
import argparse
import csv
import json
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DUMP = ROOT.parent / "tools" / "mapdump"
MASTER = DUMP / "ff5_master"
CATALOG = ROOT / "data" / "ff5" / "appearances.json"
LANGUAGES = ("en", "ja", "fr", "it", "de", "es", "ko", "zht", "zhc", "ru", "th", "pt")


def text_table(name, language):
    lines = (MASTER / f"{name}_{language}.txt").read_text(encoding="utf-8-sig").splitlines()
    return dict(line.split("\t", 1) for line in lines if "\t" in line)


def master_table(name):
    with (MASTER / f"{name}.txt").open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.DictReader(stream))


def field_messages():
    with (DUMP / "ff5_scripts.jsonl").open(encoding="utf-8-sig") as stream:
        for line in stream:
            script = json.loads(line)
            if script["submap"].startswith("Map_") and not script["name"].startswith("sc_b_"):
                for command in script["mnemonics"] or ():
                    if command["mnemonic"] in {"Msg", "Msg2"}:
                        yield command["operands"]["sValues"][0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true", help="Regenerate the shipped message ID table")
    args = parser.parse_args()
    status = {int(row["id"]): row["mes_id_name"] for row in master_table("character_status")}
    assets = {int(row["character_id"]): row["asset_name"] for row in master_table("field_character_asset")}
    tag = next(row["tag_name"] for row in master_table("character_default_name") if row["character_id"] == "1")
    assert assets[6] == assets[1]
    pages = set(field_messages())
    bindings = None
    for language in LANGUAGES:
        system_names = text_table("system", language)
        speakers = {f"({tag})": 1}
        speakers.update({system_names[status[character]]: character for character in range(2, 6)})
        assert len(speakers) == 5 and "" not in speakers
        found = {key: speakers[speaker] for key, speaker in text_table("story_cha", language).items()
                 if key in pages and speaker in speakers}
        if bindings is None:
            bindings = dict(sorted(found.items()))
        else:
            assert bindings == found, language
    assert bindings["E0052_00_093_a_16"] == 1 and bindings["E0053_01_251_a_02"] == 2
    assert "E0052_00_093_a_15" not in bindings

    source = CATALOG.read_text(encoding="utf-8")
    catalog = json.loads(source)
    for character in range(1, 6):
        assert assets[character] == f"mo_ff5_p00{character}_c00"
        descriptions = catalog[f"Field appearance {assets[character]}"]
        assert all(descriptions[language].strip() for language in LANGUAGES)
    if args.write:
        catalog["field_party_dialogue"] = bindings
        CATALOG.write_text(json.dumps(catalog, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    else:
        assert catalog.get("field_party_dialogue") == bindings
    print(f"FFV party dialogue: {len(bindings)} field pages and five exact costumes in {len(LANGUAGES)} languages.")
    print(f"Pages by character: {dict(sorted(Counter(bindings.values()).items()))}")


if __name__ == "__main__":
    main()
