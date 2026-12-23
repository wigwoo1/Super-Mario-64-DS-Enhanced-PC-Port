"""Check muted native clock-cog fixture rendering and rotation."""
import argparse
import csv
from pathlib import Path
import re
from check_moneybags_yoshi_replay import valid_capture


def verify(case):
    if (case / 'exit-code.txt').read_text().strip() != '0':
        raise ValueError('game did not exit cleanly')
    log = (case / 'run.log').read_text(errors='replace', encoding='utf-8')
    if '[native audio] submission output_muted=1 nonzero_samples=0' not in log:
        raise ValueError('audio was not confirmed muted')
    ids = dict(re.findall(r'\[clock cog fixture\] id=(\d+) uid=(\d+)', log))
    if set(ids) != {'119','121','122'} or len(set(ids.values())) != 3 or '0' in ids.values():
        raise ValueError('missing or duplicate native cogs')
    with (case / 'clock-cog.csv').open(newline='') as f:
        motion = list(csv.reader(f))
    with (case / 'actor-render.csv').open(newline='') as f:
        renders = list(csv.DictReader(f))
    for actor, uid in ids.items():
        rows = [r for r in motion if len(r)==6 and r[1]==uid and r[2]==actor]
        if len({r[4] for r in rows}) < 3 or any(r[3] != ('0' if actor=='119' else '1') for r in rows):
            raise ValueError(f'{actor}: expected rotation and collision variant missing')
        if not any(r['actor']==actor and r['uid']==uid and int(r['clipped_triangles'])>0
                   and float(r['right'])>float(r['left']) and float(r['bottom'])>float(r['top'])
                   for r in renders):
            raise ValueError(f'{actor}: no visible native model submission')
    if not any(valid_capture(p) for p in case.glob('frame-*.png')):
        raise ValueError('no valid screenshot')


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('case',type=Path)
    verify(parser.parse_args().case)
    print('PASS: all three native clock cogs rotate and submit visible geometry, muted')
