"""Verify authored clock-cog placement, motion and rendering in a muted replay."""
import argparse
from collections import Counter
import csv
import json
from pathlib import Path
import re

IDS = {119, 121, 122}
CENSUS = re.compile(r'\[native actor census\] tick=(\d+) id=(\d+) unique=(\d+) alive=(\d+) param=([\da-fA-F]+) area=(\d+) pos=(-?\d+),(-?\d+),(-?\d+)')


def verify(case, inventory):
    if (case/'exit-code.txt').read_text().strip() != '0':
        raise ValueError('game did not exit cleanly')
    log=(case/'run.log').read_text(encoding='utf-8',errors='replace')
    if '[cap requests init] level=27 ' not in log or '[clock cog fixture]' in log:
        raise ValueError('expected original clock course without fixture spawns')
    if '[native audio] submission output_muted=1 nonzero_samples=0' not in log:
        raise ValueError('audio was not confirmed muted')
    expected=Counter((a['actor_id'],a['area'],a['param'],*(int(v)*4096 for v in a['position']))
                     for a in inventory if a['level_index']==27 and a['actor_id'] in IDS)
    if not all(any(k[0]==actor for k in expected) for actor in IDS):
        raise ValueError('inventory lacks a cog variant')
    census={}
    for tick,actor,uid,alive,param,area,x,y,z in CENSUS.findall(log):
        if int(actor) in IDS and int(alive)==1:
            census.setdefault(int(tick),{})[int(uid)]=(int(actor),int(area),int(param,16),int(x),int(y),int(z))
    if not any(Counter(rows.values())==expected for rows in census.values()):
        raise ValueError('original cog positions or parameters differ from inventory')
    with (case/'clock-cog.csv').open(newline='') as f:
        motion=list(csv.reader(f))
    with (case/'actor-render.csv').open(newline='') as f:
        renders=list(csv.DictReader(f))
    for actor in IDS:
        if not any(int(r['actor'])==actor and int(r['clipped_triangles'])>0 for r in renders):
            raise ValueError(f'{actor}: no visible geometry')
        rows=[r for r in motion if len(r)==6 and int(r[2])==actor]
        if len({r[4] for r in rows})<3:
            raise ValueError(f'{actor}: no observed rotation')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('case',type=Path)
    p.add_argument('inventory',type=Path,help='local scene-actors.json')
    a=p.parse_args()
    verify(a.case,json.loads(a.inventory.read_text(encoding='utf-8')))
    print('PASS: original clock-cog placements, rotation and visible geometry verified muted')
