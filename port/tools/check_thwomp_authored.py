"""Check original lava-course Thwomp placement, motion and player contact."""
import argparse
from collections import Counter, defaultdict
import csv
import json
from pathlib import Path
import re

from check_clock_cog_authored import CENSUS


def verify(case, inventory):
    if (case / "exit-code.txt").read_text().strip() != "0":
        raise ValueError("game did not exit cleanly")
    log = (case / "run.log").read_text(encoding="utf-8", errors="replace")
    if "[cap requests init] level=7 " not in log or "[thwomp fixture]" in log:
        raise ValueError("expected original lava course without fixture")
    if "[native audio] submission output_muted=1 nonzero_samples=0" not in log:
        raise ValueError("audio was not muted")
    expected = Counter((a["area"], a["param"], a["position"][0]*4096,
                        a["position"][2]*4096)
                       for a in inventory if a["level_index"] == 7 and a["actor_id"] == 161)
    if not expected:
        raise ValueError("missing original Thwomp inventory")
    census = defaultdict(dict)
    for tick, actor, uid, alive, param, area, x, y, z in CENSUS.findall(log):
        if int(actor) == 161 and int(alive) == 1:
            census[int(tick)][int(uid)] = (int(area), int(param, 16), int(x), int(z))
    matches = [rows for rows in census.values() if Counter(rows.values()) == expected]
    if not matches:
        raise ValueError("authored Thwomp positions or parameters differ")
    ids = set(matches[0])
    with (case / "thwomp.csv").open(newline="") as f:
        motion = list(csv.reader(f))
    with (case / "actor-render.csv").open(newline="") as f:
        rendered = list(csv.DictReader(f))
    for uid in ids:
        rows = [r for r in motion if len(r) == 6 and int(r[1]) == uid]
        if not {0, 1, 2, 3, 4}.issubset({int(r[2]) for r in rows}):
            raise ValueError(f"Thwomp {uid} did not complete its cycle")
        if max(int(r[4]) for r in rows) - min(int(r[4]) for r in rows) < 398*4096:
            raise ValueError(f"Thwomp {uid} did not travel far enough")
        if not any(r["actor"] == "161" and int(r["uid"]) == uid and
                   int(r["clipped_triangles"]) > 0 for r in rendered):
            raise ValueError(f"Thwomp {uid} did not render visibly")
    placed = re.search(r"\[native clock contact QA\] tick=(\d+) id=161 uid=(\d+)", log)
    if not placed or int(placed[2]) not in ids:
        raise ValueError("no authored Thwomp contact placement")
    contact = re.findall(r"\[native clock floor census\] tick=(\d+) grounded=1 owner_id=161 owner_uid=(\d+)", log)
    if not any(int(t) > int(placed[1]) and uid == placed[2] for t, uid in contact):
        raise ValueError("player never grounded on the selected Thwomp")
    return len(ids)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("case", type=Path)
    p.add_argument("inventory", type=Path)
    a = p.parse_args()
    count = verify(a.case, json.loads(a.inventory.read_text(encoding="utf-8")))
    print(f"PASS: {count} authored Thwomps cycled and rendered, player contact confirmed muted")
