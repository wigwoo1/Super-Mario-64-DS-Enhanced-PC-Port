"""Verify an ordinary-input Rainbow Ride Lakitu encounter, without staging."""
import argparse
import csv
import re
from pathlib import Path


def verify(case):
    log = (case / "run.log").read_text(encoding="utf-8", errors="replace")
    if (case / "exit-code.txt").read_text().strip() != "0":
        raise ValueError("Runtime failed")
    if "submission output_muted=1 nonzero_samples=0" not in log:
        raise ValueError("Muted output was not verified")
    if "[lakitu near QA]" in log or "[staged Lakitu" in log:
        raise ValueError("Staged encounter cannot verify a natural route")
    events = ("[rainbow castle entry] original-course-entered",
              "[carpet reboard] reboarded", "[carpet reboard] landed-platform",
              "[carpet reboard] natural-approach")
    cursor = -1
    for event in events:
        cursor = log.find(event, cursor + 1)
        if cursor < 0:
            raise ValueError(f"Missing or out-of-order event: {event}")
    tongue = re.search(r"\[natural Lakitu tongue\] tick=(\d+) uid=(\d+)", log[cursor:])
    if not tongue:
        raise ValueError("No natural tongue attempt")
    tick, uid = map(int, tongue.groups())
    if f"[native Lakitu swallowed] uid={uid} character=3" not in log:
        raise ValueError("Matching native swallow callback missing")
    with (case / "state.csv").open(encoding="utf-8-sig", newline="") as stream:
        states = list(csv.DictReader(stream))
    if not any(r["level"] == "28" and r["player_character"] == "3"
               and r["player_state"] == "St_Swallow_Main"
               and tick <= int(r["tick"]) <= tick + 240 for r in states):
        raise ValueError("Native Yoshi swallow state missing")
    return uid


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", type=Path)
    args = parser.parse_args()
    try:
        uid = verify(args.case)
    except (OSError, KeyError, ValueError) as error:
        parser.exit(1, f"FAIL: {error}\n")
    print(f"PASS: natural Yoshi swallow of Lakitu {uid}")
