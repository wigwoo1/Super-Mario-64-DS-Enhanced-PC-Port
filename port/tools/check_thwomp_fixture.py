"""Validate a native Thwomp drop, recovery and second activation."""
import argparse
import csv
from pathlib import Path
import re
import sys

from check_moneybags_yoshi_replay import valid_capture


def verify(case):
    if (case / "exit-code.txt").read_text().strip() != "0":
        raise ValueError("fixture did not exit cleanly")
    log = (case / "run.log").read_text(encoding="utf-8", errors="replace")
    if "[native audio] submission output_muted=1 nonzero_samples=0" not in log:
        raise ValueError("audio was not confirmed muted")
    match = re.search(r"\[thwomp fixture\] uid=(\d+)", log)
    if not match or not int(match[1]):
        raise ValueError("native Thwomp did not spawn")
    uid = match[1]
    rows = []
    with (case / "thwomp.csv").open(encoding="utf-8") as stream:
        for row in csv.reader(stream):
            if len(row) == 6 and row[1] == uid:
                rows.append((int(row[0]), int(row[2]), int(row[4])))
    states = []
    for _, state, _ in rows:
        if not states or state != states[-1]:
            states.append(state)
    if not any(states[i:i+6] == [0, 1, 2, 3, 4, 0] for i in range(len(states)-5)):
        raise ValueError("drop and recovery cycle missing")
    if states[-2:] != [1, 2]:
        raise ValueError("second activation missing")
    if max(y for _, _, y in rows)-min(y for _, _, y in rows) < 0x100000:
        raise ValueError("insufficient vertical movement")
    visible = False
    with (case / "actor-render.csv").open(newline="", encoding="utf-8") as stream:
        for row in csv.DictReader(stream):
            if row["actor"] == "161" and row["uid"] == uid:
                l,t,r,b = (float(row[k]) for k in ("left","top","right","bottom"))
                visible |= int(row["triangles"]) > 0 and r > l and b > t
    if not visible:
        raise ValueError("native Thwomp did not render on screen")
    if not any(valid_capture(p) for p in case.glob("frame-*.png")):
        raise ValueError("no valid PNG screenshot")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", type=Path)
    args = parser.parse_args()
    try:
        verify(args.case)
    except (OSError, ValueError, KeyError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    print("PASS: native Thwomp dropped, recovered, reactivated and rendered muted")
    return 0


if __name__ == "__main__":
    sys.exit(main())
