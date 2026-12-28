"""Verify a staged, ground-anchored native Lakitu swallow, without claiming a natural route."""
import argparse
import csv
import re
from pathlib import Path


def verify(root):
    log = (root / 'run.log').read_text(encoding='utf-8', errors='replace')
    if (root / 'exit-code.txt').read_text().strip() != '0':
        raise ValueError('Replay did not exit cleanly')
    if 'submission output_muted=1 nonzero_samples=0' not in log:
        raise ValueError('Audio output was not muted')
    catch = re.search(r'\[staged Lakitu mouth\] tick=(\d+) uid=(\d+) actor=265', log)
    anchor = re.search(r'\[staged Lakitu ground hold\] tick=(\d+)', log)
    swallow = re.search(r'\[native player transition\] tick=(\d+).*?new=St_Swallow_Main', log)
    if not (catch and anchor and swallow):
        raise ValueError('Missing staged catch, ground hold or native swallow')
    tick, uid = map(int, catch.groups())
    if int(anchor[1]) != tick or not 60 <= int(swallow[1]) - tick <= 240:
        raise ValueError('Swallow did not follow the held catch within the expected window')
    event = f'[native Lakitu swallowed] uid={uid} character=3'
    if event not in log or log.index(event) < swallow.start():
        raise ValueError('The matching native Lakitu swallow callback was not observed')
    with (root / 'state.csv').open(encoding='utf-8-sig', newline='') as stream:
        states = list(csv.DictReader(stream))
    if not any(r['level'] == '28' and r['player_character'] == '3'
               and r['player_state'] == 'St_Swallow_Main'
               and int(swallow[1]) <= int(r['tick']) <= int(swallow[1]) + 20 for r in states):
        raise ValueError('No sampled Yoshi swallow state')
    if '[staged Lakitu pursuit] timed-out' in log:
        raise ValueError('Staged pursuit timed out')
    return uid


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('case', type=Path)
    args = parser.parse_args()
    try:
        uid = verify(args.case)
    except (OSError, KeyError, ValueError) as error:
        parser.exit(1, f'FAIL: {error}\n')
    print(f'PASS: staged Yoshi swallowed native Lakitu {uid}; reward collection and natural approach unverified.')
