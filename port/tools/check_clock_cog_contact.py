"""Verify passive riding on an authored rotating clock cog in a muted QA replay."""
import argparse
import csv
import math
from pathlib import Path
import re


def verify(case):
    if (case / "exit-code.txt").read_text().strip() != "0":
        raise ValueError("game did not exit cleanly")
    log = (case / "run.log").read_text(encoding="utf-8", errors="replace")
    if "[native audio] submission output_muted=1 nonzero_samples=0" not in log:
        raise ValueError("audio was not muted")
    hit = re.search(r"\[native clock contact QA\] tick=(\d+) id=(\d+) uid=(\d+)", log)
    if not hit or int(hit[2]) != 119:
        raise ValueError("no authored cog placement")
    start, _, uid = map(int, hit.groups())
    floor = [(int(t), int(owner), int(identity)) for t, owner, identity in
             re.findall(r"\[native clock floor census\] tick=(\d+) grounded=1 owner_id=(-?\d+) owner_uid=(-?\d+)", log)
             if int(t) > start]
    samples = sorted({t for t, owner, identity in floor if owner == 119 and identity == uid})
    if len(samples) < 3 or samples[-1] - samples[0] < 60:
        raise ValueError("moving cog did not retain grounded ownership")
    with (case / "state.csv").open(newline="") as f:
        states = {int(r["tick"]): r for r in csv.DictReader(f)}
    with (case / "clock-cog.csv").open(newline="") as f:
        angles = {int(r[0]): int(r[4]) for r in csv.reader(f) if int(r[1]) == uid}
    first, last = samples[0], samples[-1]
    for tick in samples:
        row = states[tick]
        if int(row["stick_x"]) or int(row["stick_y"]):
            raise ValueError("player supplied movement during passive ride")
    def heading(t):
        row = states[t]
        return math.atan2(int(row["player_x"]), int(row["player_z"]))
    delta = math.remainder(heading(last) - heading(first), math.tau)
    expected = math.remainder((angles[last] - angles[first]) * math.tau / 65536, math.tau)
    if abs(expected) < 0.05 or abs(math.remainder(delta - expected, math.tau)) > 0.04:
        raise ValueError(f"player rotation {delta:.3f} did not match cog {expected:.3f}")
    return len(samples), delta, expected


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", type=Path)
    args = parser.parse_args()
    count, delta, expected = verify(args.case)
    print(f"PASS: {count} grounded cog samples, passive rotation {delta:.3f} rad (cog {expected:.3f})")
