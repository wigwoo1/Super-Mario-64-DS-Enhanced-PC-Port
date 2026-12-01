#!/usr/bin/env python3
"""Verify the muted Moneybags re-entry/Yoshi five-coin runtime evidence."""

import argparse
import csv
import json
import re
import sys
from pathlib import Path


def read_csv(path: Path):
    with path.open(newline="", encoding="utf-8-sig") as stream:
        return list(csv.DictReader(stream))


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)


def verify(case: Path) -> None:
    config = json.loads((case / "test-config.json").read_text(encoding="utf-8"))
    require(config.get("expected_level") == 19, "replay is not Snowman's Land")
    require(config.get("menu_mission") == 6, "replay did not select Moneybags mission 6")
    require(config.get("moneybags_combat") is True, "Moneybags combat replay was not enabled")
    require(config.get("lifecycle_course_level") == 19, "course re-entry lifecycle was not enabled")
    require(bool(config.get("lifecycle_reentry_route")), "re-entry route is missing")
    require((case / "exit-code.txt").read_text(encoding="utf-8").strip() == "0",
            "runtime did not exit cleanly")

    log = (case / "run.log").read_text(encoding="utf-8", errors="replace")
    reset = re.search(r"reset after course re-entry tick=(\d+)", log)
    require(reset is not None, "Moneybags pilot did not reset after course re-entry")
    require("press-egg-attack" in log and "release-egg-attack" in log,
            "Yoshi did not spit the reward egg with attack input")
    require("[native audio] submission output_muted=1 nonzero_samples=0" in log,
            "audio output was not confirmed muted")

    interactions = read_csv(case / "moneybags.csv")
    egg_events = [row for row in interactions if row["event"] == "egg"]
    require(len(egg_events) >= 2, "two Moneybags swallow interactions were not recorded")
    first_uid = egg_events[0]["uid"]
    second = next((row for row in egg_events if row["uid"] != first_uid), None)
    require(second is not None, "the re-entered Moneybags did not have a new actor ID")
    require(int(second["tick"]) > int(reset.group(1)),
            "second Moneybags interaction occurred before course re-entry")

    actors = read_csv(case / "rewards.csv")
    egg_rows = [row for row in actors
                if row["kind"] == "9" and row["param"] == "336"
                and row["payload"] == "21"
                and int(row["tick"]) >= int(second["tick"])]
    payout = next((row for row in egg_rows if int(row["payout_bits"]) & 1), None)
    require(payout is not None, "the swallowed Moneybags egg did not spawn its five-coin payout")
    payout_tick = int(payout["tick"])
    payout_egg_id = payout["id"]

    # SpawnCoins emits five ordinary yellow coins at the egg's one-time payout.
    spawned_ids = set()
    for row in actors:
        if (row["kind"] == "288" and row["param"] == "2"
                and int(row["tick"]) == payout_tick):
            spawned_ids.add(row["id"])
    require(len(spawned_ids) == 5,
            f"expected five reward coin actors at tick {payout_tick}, found {len(spawned_ids)}")

    coins_by_id = {uid: [] for uid in spawned_ids}
    for row in actors:
        if row["id"] in spawned_ids and int(row["tick"]) >= payout_tick:
            coins_by_id[row["id"]].append(row)
    final_counts = set()
    for uid, rows in coins_by_id.items():
        rows.sort(key=lambda row: int(row["tick"]))
        last = rows[-1]
        require(last["alive"] == "2", f"reward coin {uid} was not collected")
        require(last["coin_grounded"] == "1", f"reward coin {uid} was not collected from the course floor")
        require(last["coin_timer"] == "0", f"reward coin {uid} timed out instead of being collected")
        final_counts.add(int(last["course_coins"]))
    require(final_counts == {1, 2, 3, 4, 5},
            f"coin counter did not advance once per reward coin: {sorted(final_counts)}")

    last_pickup_tick = max(int(rows[-1]["tick"]) for rows in coins_by_id.values())
    player_rows = read_csv(case / "state.csv")
    recovered = [row for row in player_rows
                 if int(row["tick"]) > last_pickup_tick and row["script_active"] == "0"]
    require(len(recovered) >= 20,
            "not enough post-reward gameplay samples to verify control recovery")
    require(all(row["player_disabled"] == "0" and row["player_no_control"] == "0"
                and row["pause_active"] == "0"
                and row["player_state"] in {"St_Wait_Main", "St_Walk_Main"}
                for row in recovered),
            "Yoshi did not return to normal controllable movement after the payout")

    configured_captures = config.get("capture_ticks", "")
    capture_ticks = sorted({int(value) for value in str(configured_captures).split(",")
                            if value.strip().isdigit()})
    screenshot = next((case / f"frame-{tick}.bmp" for tick in capture_ticks
                       if tick >= last_pickup_tick
                       and (case / f"frame-{tick}.bmp").is_file()), None)
    require(screenshot is not None and screenshot.stat().st_size > 54,
            f"no captured screenshot exists after the last coin pickup at tick {last_pickup_tick}")
    print("PASS: Moneybags reset, Yoshi swallowed the second one, and the five-coin egg payout was collected.")
    print(f"  first UID {first_uid}; re-entry UID {second['uid']}; payout egg UID {payout_egg_id}; coins {sorted(coins_by_id)}")
    print(f"  five coin-count increments through tick {last_pickup_tick}; post-pickup screenshot: {screenshot}")
    print(f"  normal control recovered for {len(recovered)} post-reward gameplay samples")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", type=Path, help="muted replay output folder")
    args = parser.parse_args()
    try:
        verify(args.case.resolve())
    except (OSError, KeyError, ValueError, json.JSONDecodeError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
