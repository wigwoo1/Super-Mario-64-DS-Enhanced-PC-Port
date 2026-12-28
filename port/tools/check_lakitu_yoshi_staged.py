"""Check the staged Yoshi/Lakitu encounter without claiming a natural route."""
import argparse
import csv
import re
from pathlib import Path

from check_replay_motion import find_loops


def verify(case):
    log = (case / 'run.log').read_text(encoding='utf-8', errors='replace')
    if 'submission output_muted=1 nonzero_samples=0' not in log:
        raise ValueError('Audio was not confirmed muted')
    if (case / 'exit-code.txt').read_text().strip() != '0':
        raise ValueError('Runtime exited unsuccessfully')
    mouths = list(re.finditer(
        r'\[staged Lakitu mouth\] tick=(\d+) uid=(\d+) actor=265 timer=(\d+) step=(\d+) flags=([0-9a-f]+)', log))
    if not mouths:
        raise ValueError('No live Lakitu entered Yoshi’s mouth')
    uid = mouths[0][2]
    if not re.search(r'\[native Lakitu state\] uid=' + uid + r' state=2\b', log):
        raise ValueError('Lakitu did not enter its native Yoshi-mouth state')
    with (case / 'state.csv').open(encoding='utf-8-sig', newline='') as f:
        states = list(csv.DictReader(f))
    if not any(r['level'] == '28' and r['player_character'] == '3' for r in states):
        raise ValueError('Yoshi was not observed in Rainbow Ride')
    capture_tick = int(mouths[0][1])
    # The approach can circle before the first capture. Checking only the
    # post-capture period misses exactly that failure mode.
    pursuit = re.search(r'\[lakitu near QA\] tick=(\d+)', log)
    if not pursuit:
        raise ValueError('No staged Lakitu approach start was recorded')
    approach_tick = int(pursuit[1])
    if not 0 <= capture_tick - approach_tick <= 180:
        raise ValueError('Lakitu capture was outside the bounded approach')
    if '[staged Lakitu pursuit] timed-out' in log:
        raise ValueError('The Lakitu approach timed out')
    approach = [r for r in states if approach_tick <= int(r['tick']) <= capture_tick
                and r['level'] == '28' and r['player_character'] == '3']
    if len(approach) < 2:
        raise ValueError('No sampled Lakitu approach')
    loops = list(find_loops(approach, window_samples=11))
    if loops:
        raise ValueError(f'Yoshi circled while approaching Lakitu: {loops[0]}')
    if not any(r['player_character'] == '3' and r['player_state'] == 'St_YoshiPower_Main'
               and r['player_state_step'] == '4' and 0 <= int(r['tick']) - capture_tick <= 120
               for r in states):
        raise ValueError('Native Yoshi interaction did not reach its release step')
    if not re.search(r'\[native Lakitu state\] uid=' + uid + r' state=3\b', log):
        raise ValueError('Native Lakitu did not enter its spit state')
    # Once the staged target is caught, the pilot must release the stick.
    # Otherwise a successful catch can conceal an endless chase afterward.
    after_capture = [r for r in states if int(r['tick']) >= capture_tick + 5
                     and r['level'] == '28' and r['player_character'] == '3']
    if not after_capture:
        raise ValueError('No movement samples after the catch')
    if any(int(r['stick_x']) or int(r['stick_y']) for r in after_capture):
        raise ValueError('Test pilot continued steering after catching Lakitu')
    loops = list(find_loops(after_capture))
    if loops:
        raise ValueError(f'Yoshi circled after catching Lakitu: {loops[0]}')
    return uid


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('case', type=Path)
    args = parser.parse_args()
    try:
        uid = verify(args.case)
    except (OSError, ValueError, KeyError) as exc:
        parser.exit(1, f'FAIL: {exc}\n')
    print(f'PASS: staged native Lakitu {uid} was caught and released by Yoshi. Natural approach remains unverified.')
