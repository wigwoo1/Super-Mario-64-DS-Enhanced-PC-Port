#!/usr/bin/env python3
"""Check the staged Lethal Lava Land floating block's sinking and recovery."""
import argparse
from pathlib import Path


def verify(case):
    log = (case / 'run.log').read_text(errors='replace')
    if '[native audio] submission output_muted=1 nonzero_samples=0' not in log:
        raise ValueError('audio mute was not confirmed')
    if '[native fl block QA] staged' not in log:
        raise ValueError('staged encounter was not reached')
    rows = []
    for line in (case / 'platforms.csv').read_text().splitlines():
        fields = line.split(',')
        if len(fields) == 15 and fields[2] == '74' and fields[0].isdigit():
            rows.append(tuple(map(int, fields)))
    if not rows:
        raise ValueError('no floating block samples')
    uid = rows[0][1]
    rows = sorted((r for r in rows if r[1] == uid), key=lambda r: r[0])
    baseline = rows[0][9]
    if rows[0][4] != baseline:
        raise ValueError('initial sample is not at spawn height')
    sinking = [r for r in rows if r[8] and baseline - 0xc8000 <= r[4] < baseline]
    if len(sinking) < 2 or min(r[4] for r in sinking) >= max(r[4] for r in sinking):
        raise ValueError('no sustained sinking with collision enabled')
    lowest = min(sinking, key=lambda r: r[4])
    recovered = [r for r in rows if r[0] > lowest[0] and r[4] == baseline]
    if not recovered:
        raise ValueError('block did not return to its spawn height')
    return {'uid': uid, 'lowest_tick': lowest[0], 'drop_raw': baseline - lowest[4],
            'recovered_tick': recovered[0][0]}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('case', type=Path)
    args = parser.parse_args()
    try:
        print('PASS: staged floating block sinking and recovery', verify(args.case))
    except (OSError, ValueError) as error:
        parser.exit(1, f'FAIL: {error}\n')
