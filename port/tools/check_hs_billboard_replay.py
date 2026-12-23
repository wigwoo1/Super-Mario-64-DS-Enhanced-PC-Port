"""Check the isolated, muted slide-billboard initialization/render fixture."""
import argparse
from pathlib import Path
import re
import sys

from check_moneybags_yoshi_replay import valid_capture

FILES = (1565, 1566, 1569, 1564)


def verify(case):
    if (case / "exit-code.txt").read_text(encoding="utf-8").strip() != "0":
        raise ValueError("fixture did not exit cleanly")
    log = (case / "run.log").read_text(encoding="utf-8", errors="replace")
    if "[native audio] submission output_muted=1 nonzero_samples=0" not in log:
        raise ValueError("audio was not confirmed muted")
    initialized, spawned, rendered = {}, {}, set()
    for line in log.splitlines():
        match = re.fullmatch(r"\[hs billboard init\] id=(\d+) variant=(\d+) file=(\d+)", line)
        if match:
            actor, variant, file_id = map(int, match.groups())
            if actor != 302 + variant or variant not in range(4) or file_id != FILES[variant]:
                raise ValueError("incorrect billboard model selection")
            initialized[actor] = variant
        match = re.fullmatch(r"\[hs billboard fixture\] id=(\d+) uid=(\d+)", line)
        if match:
            actor, uid = map(int, match.groups())
            if actor not in initialized or not uid:
                raise ValueError("fixture spawned without successful initialization")
            spawned[actor] = uid
        match = re.fullmatch(r"\[hs billboard render\] id=(\d+) variant=(\d+)", line)
        if match:
            actor, variant = map(int, match.groups())
            if initialized.get(actor) != variant or actor not in spawned:
                raise ValueError("render did not follow the matching spawn")
            rendered.add(actor)
    expected = set(range(302, 306))
    if set(spawned) != expected or rendered != expected or len(set(spawned.values())) != 4:
        raise ValueError("missing or duplicate billboard initialization/render")
    if not any(valid_capture(p) for p in case.glob("frame-*.png")):
        raise ValueError("no valid PNG screenshot")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", type=Path)
    args = parser.parse_args()
    try:
        verify(args.case)
    except (OSError, ValueError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    print("PASS: four slide billboard models initialized and rendered in muted fixture")
    return 0


if __name__ == "__main__":
    sys.exit(main())
