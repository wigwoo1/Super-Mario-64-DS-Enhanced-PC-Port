"""Verify a muted character attack and five-coin Moneybags payout on both visits."""
import argparse
import csv
import hashlib
import json
import re
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify(case, character="0", require_stomp=False):
    config = json.loads((case / "test-config.json").read_text(encoding="utf-8"))
    log = (case / "run.log").read_text(encoding="utf-8", errors="replace")
    require(config.get("expected_level") == 19 and config.get("menu_mission") == 6,
            "expected Snowman's Land mission 6")
    require(config.get("moneybags_combat") is True and config.get("lifecycle_course_level") == 19,
            "combat and course re-entry must be enabled")
    require(config.get("development_menu") is False and config.get("mission_select_override") is False,
            "original castle entry was bypassed")
    require("[native mission selection] confirmed mission=6 level=19" in log
            and "[native mission test override]" not in log,
            "original mission selection was not confirmed")
    with (case / "sm64ds_pc.exe").open("rb") as executable:
        require(hashlib.file_digest(executable, "sha256").hexdigest() == config.get("exe_sha256", "").lower(),
                "replay executable does not match the recorded build")
    require((case / "exit-code.txt").read_text().strip() == "0", "runtime failed")
    require("[native audio] submission output_muted=1 nonzero_samples=0" in log,
            "muted output not confirmed")
    require(bool(re.search(r"\[native audio\] shutdown [^\n]*\berrors=0\b", log)),
            "audio shutdown reported errors")
    require("press-egg-attack" not in log, "non-Yoshi replay used the egg attack")
    require("reset after course re-entry" in log, "course re-entry not confirmed")
    exit_event = re.search(r"exit-request tick=(\d+) level=19", log)
    castle_event = re.search(r"castle-return tick=(\d+) level=2", log)
    reentry = re.search(r"original-course-reentry tick=(\d+) level=19", log)
    require(exit_event and castle_event and reentry and
            int(exit_event[1]) < int(castle_event[1]) < int(reentry[1]),
            "original course exit and re-entry were not completed in order")
    with (case / "moneybags.csv").open(newline="", encoding="utf-8-sig") as f:
        events = list(csv.DictReader(f))
    spawns = {r["uid"]: r for r in events if r["event"] == "spawn"}
    payouts = [r for r in events if r["event"] == "coins"]
    require(len(payouts) == 2 and payouts[0]["uid"] != payouts[1]["uid"],
            "expected two distinct native Moneybags coin payouts")
    require(int(payouts[0]["tick"]) < int(reentry[1]) < int(payouts[1]["tick"]),
            "payouts must occur on opposite sides of course re-entry")
    if require_stomp:
        stomps = [r for r in events if r["event"] == "stomp"]
        require(len(stomps) == 2 and {r["uid"] for r in stomps} ==
                {r["uid"] for r in payouts}, "both payouts must follow native stomps")
        stomp_ticks = {r["uid"]: int(r["tick"]) for r in stomps}
        require(all(stomp_ticks[r["uid"]] <= int(r["tick"]) for r in payouts),
                "a payout preceded its stomp")
    for payout in payouts:
        require(payout["uid"] in spawns, "payout lacks a native spawn")
    for field in ("x", "y", "z", "state", "phase", "amount", "timer"):
        require(spawns[payouts[0]["uid"]][field] == spawns[payouts[1]["uid"]][field],
                "Moneybags did not reset " + field)
    with (case / "state.csv").open(newline="", encoding="utf-8-sig") as f:
        states = list(csv.DictReader(f))
    require(states and states[-1]["level"] == "19" and
            states[-1]["player_character"] == character and
            states[-1]["player_state"] == "St_Wait_Main" and
            states[-1]["player_no_control"] == "0" and states[-1]["player_disabled"] == "0",
            "normal character control was not restored")
    seed = Path(config["save_seed"])
    for name in ("slot1.sav", "slot1.sav.bak", "minigames.sav", "minigames.sav.bak"):
        with (seed / name).open("rb") as original, (case / "saves" / name).open("rb") as saved:
            require(hashlib.file_digest(original, "sha256").digest() ==
                    hashlib.file_digest(saved, "sha256").digest(),
                    "unexpected save change: " + name)
    for payout in payouts:
        tick = int(payout["tick"])
        nearby = [r for r in states if 0 <= tick - int(r["tick"]) <= 5]
        require(nearby and all(r["level"] == "19" and r["player_character"] == character
                               for r in nearby), "payout did not occur with selected character")
    # Stream the large actor trace, retaining only coins born after either payout.
    coins = [dict() for _ in payouts]
    with (case / "rewards.csv").open(newline="", encoding="utf-8-sig") as f:
        for row in csv.DictReader(f):
            if row["kind"] != "288" or row["param"] != "2":
                continue
            tick = int(row["tick"])
            for i, payout in enumerate(payouts):
                start = int(payout["tick"]) + 1
                if tick == start:
                    if all(row[axis] == payout[axis] for axis in ("x", "y", "z")):
                        coins[i][row["id"]] = row
                elif row["id"] in coins[i]:
                    coins[i][row["id"]] = row
    require(not (set(coins[0]) & set(coins[1])), "coin identities reused across visits")
    for visit in coins:
        require(len(visit) == 5, "expected five native coin actors per payout")
        require(all(r["alive"] == "2" and r["coin_timer"] == "0" for r in visit.values()),
                "a payout coin was not collected")
        # A route may collect unrelated coins before or between these pickups.
        # Require a distinct increasing counter value for each native reward.
        ordered = sorted(visit.values(), key=lambda r: int(r["tick"]))
        counts = [int(r["course_coins"]) for r in ordered]
        require(all(a < b for a, b in zip(counts, counts[1:])) and counts[-1] >= 5,
                "coin counter did not advance for all five pickups")
    print(f"PASS: character {character} defeated two Moneybags and collected five coins each, muted.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", type=Path)
    parser.add_argument("--character", choices=("0", "1", "2"), default="0",
                        help="0 Mario, 1 Luigi, 2 Wario")
    parser.add_argument("--require-stomp", action="store_true",
                        help="require native stomp events for both payouts")
    args = parser.parse_args()
    try:
        verify(args.case, args.character, args.require_stomp)
    except (OSError, KeyError, ValueError) as exc:
        parser.exit(1, f"FAIL: {exc}\n")
