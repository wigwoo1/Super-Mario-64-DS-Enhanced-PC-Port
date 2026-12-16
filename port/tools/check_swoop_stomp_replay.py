#!/usr/bin/env python3
"""Check the isolated native Swoop stomp replay without treating despawn as a stomp."""
import argparse
import json
import re
import sys
from pathlib import Path


def verify(log: str, config: dict, exit_code: str) -> None:
    def require(condition, message):
        if not condition:
            raise ValueError(message)

    require(exit_code.strip() == "0", "runtime did not exit cleanly")
    require(config.get("expected_level") == 13, "not a Hazy Maze Cave replay")
    require(config.get("output_muted") is True and
            "[native audio] submission output_muted=1 nonzero_samples=0" in log,
            "muted output was not confirmed")
    fixture = re.search(r"\[swoop fixture\] uid=(\d+)", log)
    require(fixture is not None, "isolated Swoop fixture was not spawned")
    uid = fixture.group(1)
    position = 0
    for state in ("perch", "drop", "chase"):
        match = re.search(rf"\[swoop state\] uid={uid} state={state}\b", log[position:])
        require(match, f"fixture {uid} did not reach {state} in order")
        position += match.end()
    require(re.search(rf"\[swoop stomp native\] uid={uid}\b", log[position:]),
            f"fixture {uid} never entered the original stomp branch")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", type=Path)
    args = parser.parse_args()
    try:
        verify((args.case / "run.log").read_text(encoding="utf-8", errors="replace"),
               json.loads((args.case / "test-config.json").read_text(encoding="utf-8")),
               (args.case / "exit-code.txt").read_text(encoding="utf-8"))
    except (OSError, ValueError, KeyError) as exc:
        print(f"FAIL: {exc}", file=sys.stderr)
        return 1
    print("PASS: isolated Swoop entered the original stomp branch with audio muted.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
