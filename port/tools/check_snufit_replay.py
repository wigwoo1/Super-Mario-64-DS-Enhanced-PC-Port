"""Check native Snufit projectile and repeat-encounter replay evidence."""
import argparse
import csv
import re
from pathlib import Path


def verify(root: Path, cycle: bool, character: int | None = None) -> None:
    log = (root / "run.log").read_text(errors="replace")
    def require(condition, message):
        if not condition:
            raise ValueError(message)

    if cycle:
        # A stopped replay can still contain the decisive failure evidence.
        death = re.search(r"\[native QA health\] tick=(\d+) level=13 health=0\b", log)
        if death:
            reset = re.search(r"native Snufit pilot\] reset after re-entry tick=(\d+)", log)
            phase = "after re-entry" if reset and int(death[1]) > int(reset[1]) else "before the encounter reset"
            raise ValueError(f"player died {phase} at tick {death[1]}")
    require((root / "exit-code.txt").read_text().strip() == "0", "game exited with error")
    require("[native replay motion] stalled" not in log, "test pilot circled without route progress")
    require("submission output_muted=1 nonzero_samples=0" in log, "audio was not muted")
    require("confirmed mission=1 level=13" in log, "wrong mission")
    if not cycle:
        if character is None:
            character = 3
        shots = {int(shot): int(owner) for owner, shot in
                 re.findall(r"native Snufit shot\] owner=(\d+) shot=(\d+)", log)}
        hits = [(int(t), int(uid)) for t, uid in re.findall(
            r"native projectile hit\] tick=(\d+) actor=233 uid=(\d+) target=191 target_uid=4", log)]
        hits = [(t, uid) for t, uid in hits if uid in shots]
        require(hits, "no Snufit-owned shot hit the player")
        with (root / "state.csv").open(newline="") as stream:
            states = list(csv.DictReader(stream))
        for tick, uid in hits:
            before = [s for s in states if tick - 10 <= int(s["tick"]) <= tick
                      and s["player_character"] == str(character) and s["player_state"] != "St_Hurt_Main"]
            after = [s for s in states if tick < int(s["tick"]) <= tick + 15
                     and s["player_character"] == str(character) and s["player_state"] == "St_Hurt_Main"]
            if before and after:
                return
        raise ValueError("no selected character hurt transition after the hit")
    targets = re.findall(r"native Snufit pilot\] target tick=(\d+) uid=(\d+)", log)
    deaths = {int(uid) for uid in re.findall(r"native Snufit death\] uid=(\d+)", log)}
    payouts = [(int(t), int(uid), int(n)) for t, uid, n in re.findall(
        r"native Snufit coins\] collected tick=(\d+) uid=(\d+) count=(\d+)", log)]
    reset = re.search(r"native Snufit pilot\] reset after re-entry tick=(\d+)", log)
    require(reset and len(targets) == 2, "missing second encounter")
    if character is not None:
        with (root / "state.csv").open(newline="") as stream:
            states = list(csv.DictReader(stream))
        for tick, _ in targets:
            require(any(abs(int(s["tick"]) - int(tick)) <= 10 and
                        s["player_character"] == str(character) for s in states),
                    "wrong character at Snufit encounter")
    lifecycle = [
        re.search(r"native lava bridge lifecycle\] " + event + r" tick=(\d+)", log)
        for event in ("exit-request", "castle-return", "original-course-reentry")
    ]
    require(all(lifecycle), "missing original course exit and re-entry")
    exit_tick, castle_tick, entry_tick = (int(match[1]) for match in lifecycle)
    require(int(targets[0][0]) < exit_tick < castle_tick < entry_tick <= int(reset[1])
            < int(targets[1][0]), "encounters did not straddle a course reload")
    require(int(targets[0][0]) < int(reset[1]) < int(targets[1][0]), "incorrect reset order")
    ids = [int(uid) for _, uid in targets]
    require(ids[0] != ids[1] and set(ids) <= deaths, "both Snufits were not defeated")
    require(all(any(uid == i and count >= 2 for _, uid, count in payouts) for i in ids),
            "missing coin collection after defeat")
    # A higher course counter alone can include unrelated nearby coins.
    # Follow the two coins born at each defeated Snufit's position instead.
    inactive = {int(uid): int(tick) for tick, uid in re.findall(
        r"native Snufit pilot\] inactive tick=(\d+) uid=(\d+)", log)}
    require(set(ids) <= inactive.keys(), "missing inactive Snufit")
    positions, coins, seen = {}, {}, set()
    with (root / "rewards.csv").open(newline="") as stream:
        for row in csv.DictReader(stream):
            uid, tick = int(row["id"]), int(row["tick"])
            if row["kind"] == "236" and uid in ids:
                positions[uid] = (row["x"], row["z"])
            if row["kind"] != "288" or row["param"] != "2":
                continue
            if uid in coins:
                coins[uid][1] = row
            elif uid not in seen and any(0 <= tick - inactive[i] < 12 for i in ids):
                coins[uid] = [row, row]
            seen.add(uid)
    for actor in ids:
        require(actor in positions, "missing Snufit position")
        drops = [(first, last) for first, last in coins.values()
                 if 0 <= int(first["tick"]) - inactive[actor] < 12
                 and (first["x"], first["z"]) == positions[actor]]
        require(len(drops) == 2, "could not identify both native coin drops")
        require(all(last["alive"] == "2" and last["coin_timer"] == "0"
                    and last["coin_grounded"] == "1"
                    and int(last["course_coins"]) > int(first["course_coins"])
                    for first, last in drops), "native coin drops were not collected")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", type=Path)
    parser.add_argument("--cycle", action="store_true")
    parser.add_argument("--character", type=int, choices=range(4))
    args = parser.parse_args()
    try:
        verify(args.case, args.cycle, args.character)
    except (OSError, ValueError, KeyError) as error:
        parser.exit(1, f"FAIL: {error}\n")
    print("PASS: Snufit repeat encounter" if args.cycle else "PASS: Snufit shot hit selected character")
