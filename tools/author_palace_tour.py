"""Verify the soldier-only Imperial Palace tour against the native targets."""
import hashlib
import json
from pathlib import Path

import author_ff6_story_guides as recipes

ROOT = Path(__file__).resolve().parents[1]
TOUR_ID = "imperial_palace_tour"
# The native conversation receipts include four optional soldier battles.
SOLDIERS = (
    (230, 165, 24), (231, 165, 25), (232, 166, 44), (233, 166, 45),
    (234, 166, 46), (235, 166, 47), (236, 168, 15), (237, 168, 14),
    (238, 168, 13), (239, 168, 11), (240, 168, 10), (241, 170, 1),
    (242, 173, 9), (243, 173, 7), (244, 174, 8), (245, 178, 20),
    (246, 178, 19), (247, 178, 18), (248, 178, 17), (249, 178, 15),
    (250, 168, 12), (251, 169, 4), (252, 179, 9), (253, 165, 26),
)


def author():
    proof = json.loads((ROOT / "docs/re/palace_native_20261104.json").read_text(encoding="utf-8"))
    for locator, expected in proof["source_script_hashes"].items():
        room, name = locator.split("/")
        body = recipes.SCRIPTS[room, name]["mnemonics"]
        serialized = json.dumps(body, sort_keys=True, separators=(",", ":"), ensure_ascii=False)
        assert hashlib.sha256(serialized.encode()).hexdigest() == expected, locator

    targets = []
    for receipt, map_id, entity in SOLDIERS:
        row = recipes.target(map_id, entity, "Talk to {0}.")
        assert row["kind"] == "interact", row
        row.update(when=[recipes.flag(receipt)], avoid_other_events=True, allow_scripted_crossings=True)
        targets.append(row)

    return dict(
        id=TOUR_ID,
        maps=list(range(165, 180)),
        introduction="Talk to every soldier before time runs out.",
        select_when=[recipes.flag(229, 1), recipes.flag(255)],
        complete_when=[recipes.flag(receipt, 1) for receipt, _, _ in SOLDIERS],
        rules=[recipes.rule([], *targets)],
        complete="Puzzle guide finished",
        evidence="docs/re/IMPERIAL_PALACE_GUIDE_20261104.md",
    )


if __name__ == "__main__":
    data = json.loads((ROOT / "data/ff6/puzzles.json").read_text(encoding="utf-8"))
    assert [row for row in data["story_guides"] if row["id"] == TOUR_ID] == [author()]
    print("Palace tour: 24 exact contacts, one native receipt each, and timer-bounded selection.")
