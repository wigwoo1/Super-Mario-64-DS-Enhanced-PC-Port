"""Verify Wiggler's original damage, Star release and pickup in a muted replay."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re


def evaluate(log, rows, exit_code, executable_matches):
    states = [(int(t), int(s), int(h)) for t, s, h in re.findall(
        r"\[wiggler state\] tick=(\d+) state=(\d+) health=(\d+)", log)]
    releases = [(int(t), int(i)) for t, i in re.findall(
        r"\[wiggler star release\] tick=(\d+) star_id=(\d+)", log)]
    damage = []
    for tick, state, health in states:
        if state == 5 and (not damage or damage[-1][1] != health):
            damage.append((tick, health))
    dead = next((t for t, s, h in states if s == 7 and h == 1), None)
    release = releases[0] if len(releases) == 1 else None
    candidates = []
    if release:
        tick, star_id = release
        candidates = [r for r in rows if r.get("kind") == "178"
                      and r.get("star_kind") == "4"
                      and r.get("star_id") == str(star_id)
                      and int(r["tick"]) >= tick]
    ids = {r["id"] for r in candidates}
    star = candidates if len(ids) == 1 else []
    pickup = next((int(r["tick"]) for r in star if r["state"] == "5"), None)
    before = [r for r in star if pickup is not None and int(r["tick"]) < pickup]
    after = [r for r in star if pickup is not None and int(r["tick"]) >= pickup]
    bit = 1 << release[1] if release and 0 <= release[1] < 7 else 0
    baseline = int(before[0]["save_star_mask"]) if before else 0
    total = int(before[0]["power_star_total"]) if before else -1
    checks = {
        "clean_exit": exit_code == 0,
        "current_executable": executable_matches,
        "muted": "output_muted=1 nonzero_samples=0" in log,
        "three_health_losses_then_death": [h for _, h in damage] == [3, 2, 1]
            and dead is not None and bool(damage) and damage[-1][0] < dead,
        "one_original_release_after_death": bool(release and dead is not None and release[0] >= dead),
        "unique_matching_star": len(ids) == 1 and bool(star),
        "player_contact_before_pickup": pickup is not None and any(
            int(r["hit"]) & 0x400000 and int(r["other"]) != 0 for r in before),
        "collection_pose": pickup is not None and {"5", "6", "7"} <= {r["state"] for r in star},
        "new_credit_only_on_pickup": bool(bit and before and after and not baseline & bit)
            and all(int(r["save_star_mask"]) == baseline and int(r["power_star_total"]) == total for r in before)
            and all(int(r["save_star_mask"]) == (baseline | bit)
                    and int(r["power_star_total"]) == total + 1 for r in after),
    }
    return {"status": "PASS_TELEMETRY" if all(checks.values()) else "UNVERIFIED",
            "checks": checks, "damage": damage, "release": release, "pickup": pickup,
            "limitations": ["Save persistence and repeat collection require separate checks."]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", type=Path)
    parser.add_argument("--expected-sha", required=True)
    args = parser.parse_args()
    case = args.case
    with (case / "sm64ds_pc.exe").open("rb") as f:
        sha = hashlib.file_digest(f, "sha256").hexdigest()
    config = json.loads((case / "test-config.json").read_text(encoding="utf-8-sig"))
    with (case / "rewards.csv").open(newline="", encoding="utf-8-sig") as f:
        rows = list(csv.DictReader(f))
    report = evaluate((case / "run.log").read_text(encoding="utf-8-sig", errors="replace"),
                      rows, int((case / "exit-code.txt").read_text().strip()),
                      sha == args.expected_sha.lower() == config["exe_sha256"].lower())
    print(json.dumps(report, indent=2))
    raise SystemExit(0 if report["status"] == "PASS_TELEMETRY" else 1)


if __name__ == "__main__":
    main()
