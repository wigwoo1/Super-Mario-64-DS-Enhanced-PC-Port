#!/usr/bin/env python3
"""Verify an isolated native pyramid-step replay from the render probe."""
import argparse
import csv
import json
from pathlib import Path

def check(case):
    with (case / "actor-render.csv").open(newline="") as f:
        rows = [r for r in csv.DictReader(f) if r["actor"] == "87"]
    assert len(rows) >= 100, "Too few native step samples"
    assert len({r["uid"] for r in rows}) == 1, "Expected one isolated step"
    assert (case / "exit-code.txt").read_text().strip() == "0", "Replay failed"
    assert any(int(r["triangles"]) > 0 for r in rows), "No rendered geometry"
    assert all(int(r["model_y"]) == int(r["y"]) // 8 for r in rows), "Model position differs"
    deltas = [int(b["y"]) - int(a["y"]) for a, b in zip(rows, rows[1:])]
    assert min(deltas) < 0 < max(deltas), "Both motion directions required"
    height = max(int(r["y"]) for r in rows) - min(int(r["y"]) for r in rows)
    assert height == 500 * 4096, "Full travel distance was not observed"
    return dict(samples=len(rows), descending=sum(d < 0 for d in deltas),
                ascending=sum(d > 0 for d in deltas), travel_units=height // 4096,
                model_follows_actor=True, rendered=True)

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", type=Path)
    print(json.dumps(check(parser.parse_args().case), indent=2))
