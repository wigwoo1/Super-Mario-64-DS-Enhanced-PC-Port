"""Verify a muted native Bubba replay; this does not prove a defeat or reward."""
import argparse
import re
from pathlib import Path


def verify(case):
    log = (case / "run.log").read_text(encoding="utf-8", errors="replace")
    if (case / "exit-code.txt").read_text().strip() != "0":
        raise ValueError("game did not exit cleanly")
    if "[native audio] submission output_muted=1 nonzero_samples=0" not in log:
        raise ValueError("audio was not muted")
    initial = set(re.findall(r"\[native bubba init\] uid=(\d+)", log))
    samples = re.findall(
        r"\[native bubba state\] tick=(\d+) uid=(\d+) state=(\w+) pos=(-?\d+),(-?\d+),(-?\d+)", log)
    if len(initial) < 2:
        raise ValueError("both authored Bubba actors did not initialize")
    by_id = {}
    for tick, uid, state, x, y, z in samples:
        if uid not in initial or state == "unknown":
            raise ValueError("unknown actor or state")
        by_id.setdefault(uid, []).append((state, x, y, z))
    if not any(len({s[0] for s in rows}) >= 3 and len({s[1:] for s in rows}) > 1
               for rows in by_id.values()):
        raise ValueError("no moving actor with three observed native states")
    return sorted(initial), {uid: sorted({s[0] for s in rows}) for uid, rows in by_id.items()}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", type=Path)
    args = parser.parse_args()
    try:
        print("PASS:", verify(args.case))
    except (OSError, ValueError) as exc:
        parser.exit(1, f"FAIL: {exc}\n")
