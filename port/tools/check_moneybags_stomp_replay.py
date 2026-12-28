"""Verify Mario's native Moneybags stomp on both course visits."""
import argparse
import csv
import re
from pathlib import Path

from check_moneybags_character_replay import verify as verify_character


def verify_stomps(events, log):
    stomps = [r for r in events if r["event"] == "stomp"]
    payouts = [r for r in events if r["event"] == "coins"]
    inputs = re.findall(
        r"\[native Moneybags replay\] input tick=(\d+) uid=(\d+) button=(\d+)", log)
    if len(stomps) != 2 or len(payouts) != 2 or len(inputs) != 2:
        raise ValueError("Expected two stomps, payouts and jump inputs")
    for stomp, payout, (tick, uid, button) in zip(stomps, payouts, inputs):
        if (button != "2" or uid != stomp["uid"] or uid != payout["uid"]
                or not 0 < int(stomp["tick"]) - int(tick) <= 120
                or stomp["tick"] != payout["tick"]):
            raise ValueError("Jump input, native stomp and payout did not match")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", type=Path)
    args = parser.parse_args()
    try:
        verify_character(args.case, "0")
        with (args.case / "moneybags.csv").open(encoding="utf-8-sig", newline="") as f:
            events = list(csv.DictReader(f))
        verify_stomps(events, (args.case / "run.log").read_text(errors="replace"))
    except (OSError, KeyError, ValueError) as exc:
        parser.exit(1, f"FAIL: {exc}\n")
    print("PASS: two native stomps produced the matching five-coin payouts")


if __name__ == "__main__":
    main()
