"""Validate the muted native fire Piranha render fixture."""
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
    spawned = {int(a): int(u) for a, u in re.findall(
        r"\[fire piranha fixture\] id=(\d+) uid=(\d+)", log)}
    if set(spawned) != {251, 252, 253} or len(set(spawned.values())) != 3 or not all(spawned.values()):
        raise ValueError("all three distinct native profiles must spawn")
    rendered = set()
    with (case / "actor-render.csv").open(newline="", encoding="utf-8") as stream:
        for row in csv.DictReader(stream):
            actor = int(row["actor"])
            if actor not in spawned or int(row["uid"]) != spawned[actor]:
                continue
            l, t, r, b = (float(row[k]) for k in ("left", "top", "right", "bottom"))
            if int(row["triangles"]) > 0 and r > l and b > t and r > 0 and b > 0 and l < 256 and t < 192:
                rendered.add(actor)
    if rendered != {251, 252, 253}:
        raise ValueError("missing visible native render for a profile")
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
    print("PASS: all three native Piranha profiles spawned and rendered in muted fixture")
    return 0


if __name__ == "__main__":
    sys.exit(main())
