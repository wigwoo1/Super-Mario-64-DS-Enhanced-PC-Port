"""Check original pyramid Grindels, including sliding reversals."""
import argparse
from collections import Counter
import csv
import json
from pathlib import Path

from check_clock_cog_authored import CENSUS


def verify(case, inventory):
    if (case / "exit-code.txt").read_text().strip() != "0":
        raise ValueError("game did not exit cleanly")
    log = (case / "run.log").read_text(encoding="utf-8", errors="replace")
    if "[cap requests init] level=17 " not in log or "[grindel fixture]" in log:
        raise ValueError("expected original pyramid without fixture")
    if "[native audio] submission output_muted=1 nonzero_samples=0" not in log:
        raise ValueError("audio was not muted")
    expected = Counter((a["area"], a["param"], a["position"][0]*4096,
                        a["position"][2]*4096)
                       for a in inventory if a["level_index"] == 17 and a["actor_id"] == 162)
    if not expected:
        raise ValueError("missing original Grindel inventory")
    census = {}
    for tick, actor, uid, alive, param, area, x, y, z in CENSUS.findall(log):
        if int(actor) == 162 and int(alive) == 1:
            census.setdefault(int(tick), {})[int(uid)] = (int(area), int(param, 16), int(x), int(z))
    # Sliding Grindels move immediately, so use their initial trace positions.
    with (case / "grindel.csv").open(newline="") as f:
        motion = [tuple(map(int, r)) for r in csv.reader(f) if len(r) == 6]
    ids = set(census[max(census, key=lambda t: len(census[t]))]) if census else set()
    first = {}
    for row in motion:
        first.setdefault(row[1], row)
    actual = Counter()
    params = {}
    for rows in census.values():
        for uid, (_, param, _, _) in rows.items():
            params[uid] = param
    for uid in ids:
        if uid not in first:
            raise ValueError("missing original Grindel trace")
        row = first[uid]
        area = next(rows[uid][0] for rows in census.values() if uid in rows)
        actual[(area, params[uid], row[3], row[5])] += 1
    if actual != expected:
        raise ValueError("original Grindel placements or parameters differ")
    for uid in ids:
        rows = [r for r in motion if r[1] == uid]
        states = [r[2] for r in rows]
        if params[uid] & 1:
            turn = next((i for i, r in enumerate(rows) if r[2] == 7), None)
            if turn is None or turn == 0 or turn == len(rows)-1:
                raise ValueError("sliding Grindel did not turn")
            a, b, c = rows[0], rows[turn], rows[-1]
            if sum((b[k]-a[k])*(c[k]-b[k]) for k in (3, 5)) >= 0:
                raise ValueError("sliding Grindel did not reverse")
        elif not {0, 1, 2, 3, 4}.issubset(states):
            raise ValueError("stationary Grindel did not cycle")
    with (case / "actor-render.csv").open(newline="") as f:
        if not any(r["actor"] == "162" and int(r["uid"]) in ids and
                   int(r["clipped_triangles"]) > 0 for r in csv.DictReader(f)):
            raise ValueError("no authored Grindel visibly rendered")
    return len(ids)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("case", type=Path)
    p.add_argument("inventory", type=Path)
    a = p.parse_args()
    print(f"PASS: {verify(a.case, json.loads(a.inventory.read_text(encoding='utf-8')))} original Grindels verified muted")
