#!/usr/bin/env python3
"""Verify the muted Moneybags re-entry/Yoshi five-coin runtime evidence."""

import argparse
import bisect
import csv
import hashlib
import json
import itertools
import re
import struct
import sys
import zlib
from pathlib import Path
from check_replay_motion import find_loops, route_progress_ticks
from check_moneybags_both_visits import reward_counter_advanced

CHARACTER_YOSHI = "3"  # Original character ID in d_a_pg_mthr.cpp.

def read_csv(path: Path):
    with path.open(newline="", encoding="utf-8-sig") as stream:
        return list(csv.DictReader(stream))


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)


def verify_seed_saves(case: Path, config: dict) -> None:
    """When a seed is recorded, ensure the replay did not alter its saves."""
    if not config.get("save_seed"):
        return
    seed = Path(config["save_seed"])
    for name in ("slot1.sav", "slot1.sav.bak", "minigames.sav", "minigames.sav.bak"):
        with (seed / name).open("rb") as original, (case / "saves" / name).open("rb") as saved:
            require(hashlib.file_digest(original, "sha256").digest() ==
                    hashlib.file_digest(saved, "sha256").digest(),
                    f"replay changed isolated save {name}")


def verify_castle_corner_progress(log: str) -> None:
    """Reject a replay that circles between the two castle corner markers."""
    markers = re.findall(
        r"\[native course route\] reached waypoint=\d+ level=5 "
        r"target=(-850|-975),1175,-2600 tick=(\d+)", log)
    require(len(markers) == 4, "both castle visits must record the corner markers")
    for start, end in zip(markers[::2], markers[1::2]):
        require(start[0] == "-850" and end[0] == "-975",
                "castle corner markers were recorded out of order")
        elapsed = int(end[1]) - int(start[1])
        require(0 <= elapsed <= 300,
                f"castle corner took {elapsed} ticks; the test may be circling")


def valid_capture(path: Path) -> bool:
    """Reject truncated or placeholder screenshots in replay evidence."""
    data = path.read_bytes()
    if path.suffix.lower() == ".bmp":
        if len(data) < 54 or data[:2] != b"BM":
            return False
        offset = struct.unpack_from("<I", data, 10)[0]
        dib, width, height, planes, depth, compression = struct.unpack_from("<IiiHHI", data, 14)
        if dib < 40 or width <= 0 or height == 0 or planes != 1 or depth not in (24, 32) or compression != 0:
            return False
        stride = ((width * depth + 31) // 32) * 4
        return offset >= 14 + dib and offset + stride * abs(height) <= len(data)
    if not data.startswith(b"\x89PNG\r\n\x1a\n"):
        return False
    pos, has_header, has_data = 8, False, False
    while pos + 12 <= len(data):
        length = struct.unpack_from(">I", data, pos)[0]
        end = pos + 12 + length
        if end > len(data):
            return False
        kind = data[pos + 4:pos + 8]
        payload = data[pos + 8:pos + 8 + length]
        crc = struct.unpack_from(">I", data, pos + 8 + length)[0]
        if zlib.crc32(kind + payload) & 0xffffffff != crc:
            return False
        if not has_header:
            if kind != b"IHDR" or length != 13:
                return False
            width, height = struct.unpack_from(">II", payload)
            if not width or not height:
                return False
            has_header = True
        elif kind == b"IDAT":
            has_data |= length > 0
        elif kind == b"IEND":
            return length == 0 and has_data and end == len(data)
        pos = end
    return False


def verify(case: Path) -> None:
    config = json.loads((case / "test-config.json").read_text(encoding="utf-8"))
    verify_seed_saves(case, config)
    require(config.get("expected_level") == 19, "replay is not Snowman's Land")
    require(config.get("menu_mission") == 6, "replay did not select Moneybags mission 6")
    require(config.get("moneybags_combat") is True, "Moneybags combat replay was not enabled")
    # Older recordings enabled payout through the run name. New recordings
    # record the setting explicitly so a renamed run cannot silently omit it.
    if "moneybags_payout" in config:
        require(config["moneybags_payout"] is True, "Moneybags payout replay was not enabled")
    require(config.get("lifecycle_course_level") == 19, "course re-entry lifecycle was not enabled")
    require(bool(config.get("lifecycle_reentry_route")), "re-entry route is missing")
    require((case / "exit-code.txt").read_text(encoding="utf-8").strip() == "0",
            "runtime did not exit cleanly")

    expected_hash = config.get("exe_sha256", "").lower()
    with (case / "sm64ds_pc.exe").open("rb") as executable:
        actual_hash = hashlib.file_digest(executable, "sha256").hexdigest()
    require(bool(re.fullmatch(r"[0-9a-f]{64}", expected_hash)) and actual_hash == expected_hash,
            "replay executable does not match the recorded build hash")

    log = (case / "run.log").read_text(encoding="utf-8", errors="replace")
    verify_castle_corner_progress(log)
    reset = re.search(r"reset after course re-entry tick=(\d+)", log)
    require(reset is not None, "Moneybags pilot did not reset after course re-entry")
    require("press-egg-attack" in log and "release-egg-attack" in log,
            "Yoshi did not spit the reward egg with attack input")
    require("[native audio] submission output_muted=1 nonzero_samples=0" in log,
            "audio output was not confirmed muted")
    require(bool(re.search(r"\[native audio\] shutdown [^\n]*\berrors=0\b", log)),
            "native audio shutdown did not report zero errors")

    interactions = read_csv(case / "moneybags.csv")
    egg_events = [row for row in interactions if row["event"] == "egg"]
    require(len(egg_events) >= 2, "two Moneybags swallow interactions were not recorded")
    first_uid = egg_events[0]["uid"]
    second = next((row for row in egg_events if row["uid"] != first_uid), None)
    require(second is not None, "the re-entered Moneybags did not have a new actor ID")
    require(int(second["tick"]) > int(reset.group(1)),
            "second Moneybags interaction occurred before course re-entry")
    # This fixed input replay approaches the same authored Moneybags position
    # on both visits. Check its swallow state as well as its new actor ID.
    for field in ("x", "y", "z", "state", "phase", "amount", "timer"):
        require(egg_events[0][field] == second[field],
                f"re-entered Moneybags differed at swallow in {field}")
    spawns = {row["uid"]: row for row in interactions if row["event"] == "spawn"}
    require(first_uid in spawns and second["uid"] in spawns,
            "native initialization was not recorded for both Moneybags")
    initial_spawn, reset_spawn = spawns[first_uid], spawns[second["uid"]]
    require(int(initial_spawn["tick"]) < int(egg_events[0]["tick"]),
            "first Moneybags was not initialized before its swallow")
    require(int(egg_events[0]["tick"]) < int(reset_spawn["tick"]) < int(second["tick"]),
            "re-entered Moneybags was not initialized during the second visit")
    for field in ("x", "y", "z", "state", "phase", "amount", "timer"):
        require(initial_spawn[field] == reset_spawn[field],
                f"Moneybags did not reset its initial {field}")

    player_rows = read_csv(case / "state.csv")
    loop = next(find_loops(player_rows, route_progress_ticks(log)), None)
    require(loop is None, f"Yoshi may be running in a circle: {loop}")
    levels = [(level, list(rows)) for level, rows in
              itertools.groupby(player_rows, key=lambda row: row["level"])]
    # The replay may use a prepared save, but it must walk through the
    # castle and confirm the mission in the original selector.
    require(config.get("development_menu") is False
            and config.get("mission_select_override") is False,
            "original castle entry was bypassed or mission selection overridden")
    require(bool(re.search(r"\[native mission context\] menu_level=19 save_course=9\b", log))
            and bool(re.search(r"\[native mission selection\] confirmed mission=6 level=19\b", log))
            and "[native mission test override]" not in log,
            "original Snowman's Land mission selection was not confirmed")
    first_course = next((i for i, (level, _) in enumerate(levels) if level == "19"), None)
    require(first_course is not None and
            [level for level, _ in levels[:first_course] if level != "0"] == ["1", "2", "5"],
            "first entry did not traverse castle approach and interior")
    for level in ("2", "5"):
        require(any(row["level"] == level
                    and row.get("player_state") in ("St_Wait_Main", "St_Walk_Main")
                    and row.get("player_no_control") == "0"
                    and row.get("player_disabled") == "0"
                    and row.get("player_airborne") == "0"
                    for _, rows in levels[:first_course] for row in rows),
                f"no controlled original entry in castle level {level}")
    first_tick = int(egg_events[0]["tick"])
    second_tick = int(second["tick"])
    between = [level for level, rows in levels
               if int(rows[-1]["tick"]) > first_tick
               and int(rows[0]["tick"]) < second_tick]
    require(between == ["19", "2", "5", "19"],
            f"expected Snowman's Land, castle grounds, castle, Snowman's Land; got {between}")
    sample_ticks = [int(row["tick"]) for row in player_rows]
    for tick in (first_tick, second_tick):
        index = bisect.bisect_right(sample_ticks, tick) - 1
        require(index >= 0 and tick - sample_ticks[index] <= 5,
                f"no nearby player sample for swallow at tick {tick}")
        row = player_rows[index]
        require(row["level"] == "19" and row["player_character"] == CHARACTER_YOSHI,
                f"swallow at tick {tick} did not occur with Yoshi in Snowman's Land")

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
                and int(row["tick"]) == payout_tick
                and row["x"] == payout["x"] and row["z"] == payout["z"]
                and row["course_coins"] == payout["course_coins"]):
            spawned_ids.add(row["id"])
    require(len(spawned_ids) == 5,
            f"expected five reward coin actors at tick {payout_tick}, found {len(spawned_ids)}")

    # The payout flag can remain set for more than one frame. A second
    # allocation batch during that window would duplicate the reward even if
    # the player only collected the first five coins.
    payout_window = {int(row["tick"]) for row in egg_rows
                     if row["id"] == payout_egg_id and int(row["payout_bits"]) & 1}
    first_seen = {}
    for row in actors:
        if row["kind"] == "288" and row["param"] == "2":
            first_seen.setdefault(row["id"], row)
    payout_batches = {row["id"] for row in first_seen.values()
                      if int(row["tick"]) in payout_window
                      and row["x"] == payout["x"] and row["z"] == payout["z"]}

    # A coincident unrelated coin must not satisfy the payout check. The
    # original SpawnCoins creates all five at the egg's horizontal position.
    first_coins = {}
    for row in actors:
        if row["id"] in spawned_ids:
            first_coins.setdefault(row["id"], row)
    require(len(first_coins) == 5, "reward coin identities are incomplete")
    require(all(row["tick"] == str(payout_tick)
                and row["x"] == payout["x"] and row["z"] == payout["z"]
                and row["course_coins"] == payout["course_coins"]
                for row in first_coins.values()),
            "reward coins did not originate together at the payout egg")
    require(payout_batches == spawned_ids,
            "the Moneybags egg allocated additional coins while its payout flag was set")
    require(len({row["y"] for row in first_coins.values()}) == 1,
            "reward coins did not share a spawn height")

    coins_by_id = {uid: [] for uid in spawned_ids}
    for row in actors:
        if row["id"] in spawned_ids and int(row["tick"]) >= payout_tick:
            coins_by_id[row["id"]].append(row)
    collected = []
    for uid, rows in coins_by_id.items():
        rows.sort(key=lambda row: int(row["tick"]))
        last = rows[-1]
        require(last["alive"] == "2", f"reward coin {uid} was not collected")
        require(last["coin_grounded"] == "1", f"reward coin {uid} was not collected from the course floor")
        require(last["coin_timer"] == "0", f"reward coin {uid} timed out instead of being collected")
        collected.append((rows[0], last))
    # The trace samples every few ticks. Multiple pickups can occur between
    # samples, so require five distinct collected actors and a total of five.
    baseline = int(payout["course_coins"])
    require(reward_counter_advanced(collected, baseline),
            "coin counter did not advance for all five reward coins")

    last_pickup_tick = max(int(rows[-1]["tick"]) for rows in coins_by_id.values())
    post_pickup_counts = [int(row["course_coins"]) for row in actors
                          if int(row["tick"]) > last_pickup_tick]
    require(bool(post_pickup_counts) and all(count >= baseline + 5 for count in post_pickup_counts)
            and post_pickup_counts == sorted(post_pickup_counts),
            "coin count fell below the reward total after the final pickup")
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
    # Captures may be kept as lossless PNGs to save disk space after a run.
    screenshot = next((case / f"frame-{tick}.{extension}" for tick in capture_ticks
                       if tick >= last_pickup_tick
                       for extension in ("png", "bmp")
                       if (case / f"frame-{tick}.{extension}").is_file()), None)
    require(screenshot is not None and valid_capture(screenshot),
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
