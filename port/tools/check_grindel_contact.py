"""Check that Mario rides an original sliding Grindel with neutral input."""
import argparse
import csv
from pathlib import Path
import re


def verify(case):
    if (case / "exit-code.txt").read_text().strip() != "0":
        raise ValueError("game did not exit cleanly")
    log = (case / "run.log").read_text(encoding="utf-8", errors="replace")
    if "[native audio] submission output_muted=1 nonzero_samples=0" not in log:
        raise ValueError("audio was not muted")
    placed = re.search(r"\[native clock contact QA\] tick=(\d+) id=162 uid=(\d+)", log)
    if not placed:
        raise ValueError("no authored Grindel placement")
    start, uid = map(int, placed.groups())
    contacts = {int(t) for t, owner in re.findall(
        r"\[native clock floor census\] tick=(\d+) grounded=1 owner_id=162 owner_uid=(\d+)", log)
        if int(owner) == uid and int(t) > start}
    with (case / "grindel.csv").open(newline="") as f:
        motion = {int(r[0]): tuple(map(int, r)) for r in csv.reader(f)
                  if len(r) == 6 and int(r[1]) == uid}
    with (case / "state.csv").open(newline="") as f:
        states = {int(r["tick"]): r for r in csv.DictReader(f)}
    ticks = sorted(contacts & motion.keys() & states.keys())
    if len(ticks) < 3:
        raise ValueError("not enough grounded samples")
    best = 0
    for a in ticks:
        for b in ticks:
            if b <= a:
                continue
            actor = [motion[b][k]-motion[a][k] for k in (3, 5)]
            player = [int(states[b][k])-int(states[a][k]) for k in ("player_x", "player_z")]
            if max(abs(states[t][k] and int(states[t][k]) or 0)
                   for t in (a, b) for k in ("stick_x", "stick_y")) != 0:
                continue
            if max(abs(actor[k]-player[k]) for k in range(2)) <= 3*4096:
                best = max(best, max(abs(v) for v in actor))
    if best < 100*4096:
        raise ValueError("player did not follow the moving surface with neutral input")
    return len(ticks), best / 4096


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("case", type=Path)
    a = p.parse_args()
    count, distance = verify(a.case)
    print(f"PASS: {count} grounded Grindel samples, passive travel {distance:.0f} units")
