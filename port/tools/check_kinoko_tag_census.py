"""Verify original Mega Mushroom tag and pile placement in a native replay census."""
import argparse
import re
from pathlib import Path

PATTERN = re.compile(r"\[native actor census\] tick=(\d+) id=(\d+) unique=(\d+) alive=(\d+) param=([0-9a-fA-F]+) area=(-?\d+) pos=(-?\d+),(-?\d+),(-?\d+)")

def verify(log):
    ticks = {}
    for match in PATTERN.finditer(log):
        tick, kind, uid, alive, param, area, x, y, z = match.groups()
        if alive != "1" or int(kind) not in (27, 319, 320):
            continue
        ticks.setdefault(int(tick), []).append(
            (int(kind), int(uid), int(param, 16), int(area), tuple(map(int, (x,y,z)))))
    for tick, actors in ticks.items():
        creators = [a for a in actors if a[0] == 319]
        for tag in (a for a in actors if a[0] == 320):
            if not any((a[2] & 255) == (tag[2] & 255) and a[3] == tag[3] for a in creators):
                continue
            for pile in (a for a in actors if a[0] == 27 and a[3] == tag[3]):
                if sum((x-y)**2 for x,y in zip(pile[4], tag[4])) < (0x96000)**2:
                    return tick, tag[1], pile[1]
    raise ValueError("No live matching mushroom tags and nearby pile found in the same census")

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    args = parser.parse_args()
    tick, tag, pile = verify(args.log.read_text(errors="replace"))
    print(f"PASS: matching native tags and nearby pile at tick {tick}, tag {tag}, pile {pile}")
