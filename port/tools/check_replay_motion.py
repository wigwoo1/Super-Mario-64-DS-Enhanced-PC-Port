"""Flag sustained running in loops in recorded replay positions (fixed point / 4096)."""
import csv
import math
import sys
import re
from bisect import bisect_right
from collections import deque


def route_progress_ticks(log):
    """Only confirmed route advances break a suspected orbit."""
    patterns = (r"\[native course route\] reached waypoint=.*?tick=(\d+)",
                r"\[native course route\] original transition .*?tick=(\d+)",
                r"\[native Moneybags replay\] no remaining reward actors tick=(\d+)")
    return sorted(int(tick) for pattern in patterns for tick in re.findall(pattern, log))


def find_loops(rows, progress_ticks=(), window_samples=25):
    window = deque(maxlen=window_samples)  # samples normally arrive every five frames
    for row in rows:
        # Attacks and hurt animations interrupt walking during an orbit.
        # Door and scene transitions can move the player without input.
        if row['player_state'] in ('none', 'St_NoControl_Main', 'St_LevelEnter_Main') or not int(row['level']):
            window.clear()
            continue
        tick = int(row['tick'])
        if window and (row['level'] != window[-1][1] or tick - window[-1][0] > 10
                       or bisect_right(progress_ticks, tick) != bisect_right(progress_ticks, window[-1][0])):
            window.clear()
        window.append((tick, row['level'], float(row['player_x']) / 4096,
                       float(row['player_z']) / 4096))
        if len(window) < window.maxlen:
            continue
        points = list(window)
        length = sum(math.hypot(b[2]-a[2], b[3]-a[3]) for a, b in zip(points, points[1:]))
        displacement = math.hypot(points[-1][2]-points[0][2], points[-1][3]-points[0][3])
        if length > 500 and displacement < length * 0.2:
            yield points[0][0], points[-1][0], round(length), round(displacement)


if __name__ == '__main__':
    with open(sys.argv[1], encoding='utf-8-sig', newline='') as stream:
        loops = list(find_loops(csv.DictReader(stream)))
    print('Sustained loop windows:', len(loops), loops[:10])
    raise SystemExit(bool(loops))
