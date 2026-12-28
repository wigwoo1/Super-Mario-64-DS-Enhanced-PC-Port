"""Verify both Moneybags egg payouts in an isolated muted replay."""
import argparse
import csv
import re
from pathlib import Path

from check_replay_motion import find_loops, route_progress_ticks


def payout_batch_ids(coins, egg, window):
    """Include late allocations at the same egg while its payout flag is set."""
    # The native egg spawns coins 40 world units above its position.
    # Other actors can drop coins at the same X/Z on the ground that tick.
    spawn_y = int(egg["y"]) + 0x28000
    return {uid for uid, (first, last) in coins.items()
            if int(first["tick"]) in window and first["x"] == egg["x"]
            and first["z"] == egg["z"] and int(first["y"]) == spawn_y}


def yoshi_swallowed(states, tick):
    return any(r["level"] == "19" and r["player_character"] == "3"
               and r["player_state"] == "St_Swallow_Main"
               and abs(int(r["tick"]) - tick) <= 5 for r in states)


def reward_counter_advanced(batch, baseline):
    """Samples can contain multiple pickups between consecutive records."""
    counts = [int(last["course_coins"]) for _, last in
              sorted(batch, key=lambda pair: int(pair[1]["tick"]))]
    return (len(counts) == 5 and min(counts) > baseline and
            max(counts) >= baseline + 5 and counts == sorted(counts))


def verify(root):
    def rows(name):
        with (root / name).open(encoding="utf-8-sig", newline="") as stream:
            yield from csv.DictReader(stream)

    def require(condition, message):
        if not condition:
            raise ValueError(message)

    log = (root / "run.log").read_text(errors="replace")
    require((root / "exit-code.txt").read_text().strip() == "0", "unclean exit")
    require("output_muted=1 nonzero_samples=0" in log, "output was not muted")
    require("[native replay motion] stalled" not in log, "test pilot stalled in a circle")
    require("confirmed mission=6 level=19" in log, "mission 6 was not confirmed")
    require("exit-request tick=" in log and "castle-return tick=" in log,
            "original course exit was not observed")
    entry = re.search(r"original-course-reentry tick=(\d+) level=19", log)
    events = list(rows("moneybags.csv"))
    swallows = [r for r in events if r["event"] == "egg"]
    spawns = {r["uid"]: r for r in events if r["event"] == "spawn"}
    attacks = [int(t) for t in re.findall(r"release-egg-attack tick=(\d+)", log)]
    require(entry and len(swallows) == len(attacks) == 2, "missing visits or attacks")
    require(swallows[0]["uid"] != swallows[1]["uid"] and
            int(swallows[0]["tick"]) < int(entry[1]) < int(swallows[1]["tick"]),
            "swallows did not straddle re-entry")
    require(all(spawns[swallows[0]["uid"]][key] == spawns[swallows[1]["uid"]][key]
                for key in ("x", "y", "z", "state", "phase", "amount", "timer")),
            "Moneybags spawn state did not reset")
    # An egg event alone does not prove the selected character or swallow
    # animation. State samples are recorded every few simulation ticks.
    states = list(rows("state.csv"))
    for swallow in swallows:
        tick = int(swallow["tick"])
        require(yoshi_swallowed(states, tick),
                "Yoshi's swallow state was not observed at the Moneybags event")

    eggs, coins, payout_windows = {}, {}, {}
    for row in rows("rewards.csv"):
        if row["kind"] == "9" and row["param"] == "336" and row["payload"] == "21":
            if int(row["payout_bits"]) & 1:
                eggs.setdefault(row["id"], row)
                payout_windows.setdefault(row["id"], set()).add(int(row["tick"]))
        if row["kind"] == "288" and row["param"] == "2":
            if row["id"] not in coins:
                coins[row["id"]] = [row, row]
            else:
                coins[row["id"]][1] = row
    payouts = sorted(eggs.values(), key=lambda row: int(row["tick"]))
    require(len(payouts) == 2, "expected two distinct payout eggs")
    collected_ids = set()
    for swallow, attack, egg in zip(swallows, attacks, payouts):
        tick = int(egg["tick"])
        require(int(swallow["tick"]) < attack <= tick < attack + 120,
                "payout did not follow its attack")
        batch_ids = payout_batch_ids(coins, egg, payout_windows[egg["id"]])
        require(not collected_ids.intersection(batch_ids), "reward coin IDs reused")
        collected_ids.update(batch_ids)
        batch = [coins[uid] for uid in batch_ids]
        require(len(batch) == 5, "expected five coins at the egg")
        require(all(int(first["tick"]) == tick and
                    first["course_coins"] == egg["course_coins"] for first, _ in batch),
                "coins were not spawned together at the payout")
        require(all(last["alive"] == "2" and last["coin_timer"] == "0"
                    and last["coin_grounded"] == "1" for _, last in batch),
                "a reward coin was not collected")
        # Each coin is independently marked collected above. Samples can skip
        # individual increments when several pickups occur between records.
        baseline = int(egg["course_coins"])
        require(reward_counter_advanced(batch, baseline),
                "coin counter did not advance for all five reward coins")
    require(not list(find_loops(states, route_progress_ticks(log))), "sustained running loop detected")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", type=Path)
    args = parser.parse_args()
    try:
        verify(args.case)
    except (OSError, KeyError, ValueError) as error:
        parser.exit(1, f"FAIL: {error}\n")
    print("PASS: both Moneybags visits produced five collected coins.")
