"""Summarize the optional SM64DS_PC_GPU_PROFILE CSV in milliseconds."""
import argparse
import csv
import json
import statistics
from pathlib import Path


def summarize(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        rows = list(csv.DictReader(stream))
    if not rows or not {"fog_reference", "fog_reference_us", "render_present_us"} <= rows[0].keys():
        raise ValueError("Profile is empty or predates fog reference logging")
    groups = {"all": rows, "reference": [], "native": []}
    for row in rows:
        if row["fog_reference"] not in ("0", "1"):
            raise ValueError("Invalid fog_reference value")
        groups["reference" if row["fog_reference"] == "1" else "native"].append(row)

    def timing(group, key):
        values = sorted(int(row[key]) for row in group)
        if not values:
            return None
        return {"median_ms": round(statistics.median(values) / 1000, 2),
                "p95_ms": round(values[min(len(values) - 1, int(.95 * len(values)))] / 1000, 2)}

    return {name: {"frames": len(group), "render_present": timing(group, "render_present_us"),
                   "fog_reference": timing(group, "fog_reference_us")}
            for name, group in groups.items()}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", type=Path)
    args = parser.parse_args()
    try:
        print(json.dumps(summarize(args.profile), indent=2))
    except (OSError, ValueError, KeyError) as error:
        parser.exit(1, f"FAIL: {error}\n")
