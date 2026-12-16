#!/usr/bin/env python3
"""Check original Lethal Lava Land bobbing platforms in a census log."""
import argparse
import collections
import csv
import json
import re
from pathlib import Path


def check(log):
    pattern = (r'\[native actor census\] tick=(\d+) id=82 unique=(\d+) '
               r'alive=1 param=[0-9a-f]+ area=(-?\d+) pos=(-?\d+),(-?\d+),(-?\d+)')
    groups = collections.defaultdict(list)
    for tick, uid, area, x, y, z in re.findall(pattern, log):
        groups[uid].append(tuple(map(int, (tick, area, x, y, z))))
    assert len(groups) >= 3, "Expected at least three original platforms"
    ranges = {}
    for uid, rows in groups.items():
        assert len(rows) >= 5, "Insufficient samples"
        assert len({(a, x, z) for _, a, x, _, z in rows}) == 1, "Horizontal position moved"
        height = max(r[3] for r in rows) - min(r[3] for r in rows)
        assert 40 * 4096 < height <= 60 * 4096, "Unexpected bobbing range"
        ranges[uid] = height / 4096
    return dict(platforms=len(groups), vertical_range_units=ranges)


def check_render(path):
    with path.open(newline="") as f:
        rows = [r for r in csv.DictReader(f) if r["actor"] == "82"]
    assert len(rows) >= 100, "Insufficient visible platform samples"
    assert all(int(r["model_y"]) == int(r["y"]) // 8 for r in rows), "Model alignment differs"
    assert any(int(r["triangles"]) > 0 for r in rows), "No visible geometry"
    height = max(int(r["y"]) for r in rows) - min(int(r["y"]) for r in rows)
    assert 40 * 4096 < height <= 60 * 4096, "Unexpected rendered motion"
    return dict(samples=len(rows), vertical_range_units=height / 4096, model_aligned=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--render", type=Path)
    args = parser.parse_args()
    result = check(args.log.read_text(errors="replace"))
    if args.render:
        result["fixture_render"] = check_render(args.render)
    print(json.dumps(result, indent=2))
