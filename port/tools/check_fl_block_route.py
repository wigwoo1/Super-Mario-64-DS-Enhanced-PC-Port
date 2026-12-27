#!/usr/bin/env python3
"""Verify an input-routed floating block ride and recovery in Lethal Lava Land."""
import argparse
import csv
import hashlib
import json
from pathlib import Path


def verify(case):
    config = json.loads((case / 'test-config.json').read_text(encoding='utf-8-sig'))
    digest = hashlib.sha256((case / 'sm64ds_pc.exe').read_bytes()).hexdigest()
    if digest != config['exe_sha256'].lower():
        raise ValueError('executable hash mismatch')
    log = (case / 'run.log').read_text(errors='replace')
    if '[native audio] submission output_muted=1 nonzero_samples=0' not in log:
        raise ValueError('audio was not muted')
    if '[native fl block QA] staged' in log:
        raise ValueError('staged placement is not a route test')
    blocks = []
    for line in (case / 'platforms.csv').read_text().splitlines():
        fields = line.split(',')
        if len(fields) == 15 and fields[0].isdigit() and fields[2] == '74':
            blocks.append(tuple(map(int, fields)))
    with (case / 'contact.csv').open(newline='') as stream:
        contacts = [r for r in csv.DictReader(stream) if r['level'] == '14'
                    and r['grounded'] == '1' and r['owner_kind'] == '74']
    if len(contacts) < 10:
        raise ValueError('insufficient grounded block contact')
    uid = int(contacts[0]['owner_uid'])
    contacts = [r for r in contacts if int(r['owner_uid']) == uid]
    blocks = [r for r in blocks if r[1] == uid]
    if not blocks or len(contacts) < 10:
        raise ValueError('missing matching block trace')
    baseline = blocks[0][9]
    first, last = int(contacts[0]['tick']), int(contacts[-1]['tick'])
    if last-first < 40:
        raise ValueError('contact was too brief')
    sinking = [r for r in blocks if first <= r[0] <= last and r[8]
               and baseline-0xc8000 <= r[4] < baseline]
    if not sinking:
        raise ValueError('no sinking during contact')
    lowest = min(sinking, key=lambda r:r[4])
    if baseline-lowest[4] < 0x2000*4:
        raise ValueError('insufficient sinking')
    recovery = [r for r in blocks if r[0] > max(last, lowest[0]) and r[4] == baseline]
    if not recovery:
        raise ValueError('block did not recover after departure')
    return dict(uid=uid, contact_samples=len(contacts), first_contact=first,
                last_contact=last, max_sampled_drop_raw=baseline-lowest[4],
                recovered_tick=recovery[0][0], sha256=digest, muted=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('case', type=Path)
    args = parser.parse_args()
    try:
        print(json.dumps(verify(args.case), indent=2))
    except (OSError, ValueError, KeyError) as error:
        parser.exit(1, f'FAIL: {error}\n')
