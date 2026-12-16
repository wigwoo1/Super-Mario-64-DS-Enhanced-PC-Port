"""Check the native LLL platform ride QA trace (fixed point units)."""
import json
import re
import sys
from pathlib import Path

case = Path(sys.argv[1])
pattern = re.compile(r"tick=(\d+) platform_y=(-?\d+) player_y=(-?\d+) ground_y=(-?\d+) airborne=(\d+)")
rows = [tuple(map(int, m.groups())) for m in pattern.finditer((case / "run.log").read_text(errors="replace"))]
unit = 4096
grounded = [(t, p, y) for t, p, y, g, a in rows
            if not a and abs(g - p - 150 * unit) < unit and abs(y - g) < unit]
assert (case / "exit-code.txt").read_text().strip() == "0"
assert len(grounded) >= 5, "Not enough grounded samples on the platform"
groups = []
for sample in grounded:
    if not groups or sample[0] - groups[-1][-1][0] != 4:
        groups.append([])
    groups[-1].append(sample)
grounded = max(groups, key=len)
assert len(grounded) >= 5, "Not enough continuous grounded samples"
travel = (max(p for _, p, _ in grounded) - min(p for _, p, _ in grounded)) / unit
assert travel > 20, "Platform travel while grounded was too small"
print(json.dumps({"status": "VERIFIED_QA_LANDING_AND_CARRY", "samples": len(rows),
                  "grounded_samples": len(grounded), "platform_travel_units": travel,
                  "first_tick": grounded[0][0], "last_tick": grounded[-1][0],
                  "limitation": "QA places the player above the platform; natural approach is untested."}, indent=2))
