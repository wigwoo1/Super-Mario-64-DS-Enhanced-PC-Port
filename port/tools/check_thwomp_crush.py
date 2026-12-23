"""Verify an original-course Thwomp damages the player in a muted replay."""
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
    if "[cap requests init] level=7 " not in log or "[thwomp fixture]" in log:
        raise ValueError("expected original course")
    placed = re.search(r"\[native clock contact QA\] tick=(\d+) id=161 uid=(\d+)", log)
    if not placed:
        raise ValueError("no original Thwomp contact placement")
    start, uid = map(int, placed.groups())
    rows = re.findall(r"\[native thwomp crush QA\] tick=(\d+) health=(\d+) state=(\S+) pos=(-?\d+),(-?\d+),(-?\d+) grounded=(\d+)", log)
    samples = {int(r[0]): r for r in rows}
    before = samples.get(start)
    if not before or int(before[1]) != 8:
        raise ValueError("missing full-health baseline")
    with (case / "thwomp.csv").open(newline="") as f:
        motion = {int(r[0]): r for r in csv.reader(f) if len(r) == 6 and int(r[1]) == uid}
    slams = [t for t, r in motion.items() if t > start and int(r[2]) == 3]
    if not slams:
        raise ValueError("selected Thwomp did not slam")
    hurt = [t for t, r in samples.items() if t >= start and int(r[1]) < int(before[1])
            and r[2] == "St_Squish_Main"]
    if not hurt or min(abs(t - min(slams)) for t in hurt) > 15:
        raise ValueError("no health loss and squish near the slam")
    return int(before[1]), int(samples[min(hurt)][1]), min(hurt)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("case", type=Path)
    a = p.parse_args()
    before, after, tick = verify(a.case)
    print(f"PASS: native Thwomp slam reduced health {before} to {after} with squish at tick {tick}")
