"""Check a real Pokey backflip/pound, dropped blue coin and five-coin pickup.

Reads independent per-frame actor/reward/input observations. A pilot phase or
an input-request log alone never proves a hit, coin creation, or collection.
This verifies telemetry only; screenshots still need visual inspection.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re


def iter_rows(path):
    if path.is_file():
        with path.open(newline='', encoding='utf-8-sig') as stream:
            yield from csv.DictReader(stream)


def rows(path):
    return list(iter_rows(path))


def integer(row, key, default=-1):
    return int(row.get(key, default))


def distance_squared(a, b, prefix=''):
    return sum((integer(a, prefix + axis) - integer(b, axis)) ** 2
               for axis in ('x', 'y', 'z'))


def verify(case, expected_sha, *, visit=None, start_tick=None, end_tick=None):
    config = json.loads((case / 'test-config.json').read_text(encoding='utf-8-sig'))
    log = (case / 'run.log').read_text(encoding='utf-8', errors='replace')
    def in_window(row):
        tick = integer(row, 'tick')
        return (start_tick is None or tick >= start_tick) and (end_tick is None or tick <= end_tick)

    player = [r for r in iter_rows(case / 'pokey-yoshi.csv') if in_window(r) and
              (visit is None or integer(r, 'visit') == visit)]
    actors = [r for r in iter_rows(case / 'pokey.csv') if in_window(r)]
    states = [r for r in iter_rows(case / 'state.csv') if in_window(r)]
    sha = hashlib.sha256((case / 'sm64ds_pc.exe').read_bytes()).hexdigest()
    targets = re.finditer(r'\[native Pokey Yoshi\] event=target tick=(\d+) uid=(\d+) head=(\d+) count=(\d+)[^\n]* coins=(-?\d+) visit=(\d+)', log)
    selected = next((m for m in targets if visit is None or int(m[6]) == visit), None)
    head = int(selected[3]) if selected else -1
    start = int(selected[1]) if selected else -1
    baseline = int(selected[5]) if selected else -1
    backflips = [r for r in player if integer(r, 'tick') >= start and
                 r.get('backflip') == '1' and r.get('airborne') == '1']
    pounds = [r for r in states if integer(r, 'tick') >= start and
              r.get('player_state') == 'St_GroundPound_Main']
    hits = [r for r in player if integer(r, 'head') == head and
            r.get('head_state') == '2' and r.get('head_hit_player') == '1']
    direct_head = bool(re.search(rf'\[native Pokey egg callback\][^\n]* uid={head} actor=240\b', log))
    coins, timeline = {}, {}
    for row in iter_rows(case / 'rewards.csv'):
        if not in_window(row):
            continue
        timeline[int(row['tick'])] = int(row['course_coins'])
        if row['kind'] == '290':
            coins.setdefault(row['id'], []).append(row)
    matching = []
    for uid, history in coins.items():
        spawn = history[0]
        tick = int(spawn['tick'])
        near_hit = [r for r in hits if abs(integer(r, 'tick') - tick) <= 12 and
                    distance_squared(r, spawn, 'head_') <= (150 * 4096) ** 2]
        sequence = None
        for hit in near_hit:
            for pound in pounds:
                pound_tick = int(pound['tick'])
                flips = [r for r in backflips if int(r['tick']) < pound_tick]
                if flips and tick - 20 <= pound_tick <= min(tick + 2, int(hit['tick']) + 2):
                    sequence = dict(backflip_tick=int(flips[-1]['tick']), pound_tick=pound_tick,
                                    hit_tick=int(hit['tick']))
                    break
            if sequence:
                break
        if (spawn['param'] == '2' and spawn['alive'] == '1' and tick > start and sequence):
            matching.append((uid, history, sequence))
    pickup = None
    if len(matching) == 1:
        uid, history, sequence = matching[0]
        live = [r for r in history if r['alive'] == '1']
        last_live = live[-1] if live else None
        last_tick = int(last_live['tick']) if last_live else -1
        # Expiration also removes a coin. Require the same UID to disappear
        # with exactly +5 at that time and a player within real pickup range.
        for tick in range(last_tick, last_tick + 3):
            if timeline.get(tick, -1000) - timeline.get(tick - 1, -1000) != 5:
                continue
            near = [r for r in states if abs(integer(r, 'tick') - tick) <= 5 and
                    distance_squared(r, last_live, 'player_') <= (250 * 4096) ** 2]
            if near and not any(int(r['tick']) >= tick + 2 for r in history):
                pickup = dict(coin_uid=int(uid), spawn_tick=int(history[0]['tick']),
                              **sequence, pickup_tick=tick,
                              coins_before=timeline[tick - 1], coins_after=timeline[tick])
                break
    final_tick = integer(states[-1], 'tick') if states else -1
    player_ticks = {integer(r, 'tick') for r in player}
    continued_ticks = set(range(pickup['pickup_tick'] + 20, final_tick - 1)) if pickup else set()
    coverage = bool(continued_ticks) and continued_ticks.issubset(player_ticks) and \
        bool(timeline) and min(timeline) < start and max(timeline) >= final_tick - 2
    after = [r for r in player if pickup and integer(r, 'tick') >= pickup['pickup_tick'] + 20]
    stable = bool(after) and all(integer(r, 'coins') == baseline + 5 for r in after)
    tail = [r for r in player if integer(r, 'tick') >= final_tick - 100]
    final = states[-1] if states else {}
    seed = Path(config['save_seed'])
    saves = [p for p in seed.iterdir() if p.is_file() and
             (p.name.endswith('.sav') or p.name.endswith('.sav.bak'))]
    unchanged = len(saves) == 4 and all((case / 'saves' / p.name).is_file() and
                                      (case / 'saves' / p.name).read_bytes() == p.read_bytes()
                                      for p in saves)
    checks = {
        'exact_reviewed_executable': sha == expected_sha.lower(),
        'clean_exit': (case / 'exit-code.txt').read_text(encoding='utf-8-sig').strip() == '0',
        'original_mission1_level16': bool(re.search(r'confirmed mission=1 level=16\b', log)),
        'selected_original_head': head >= 0 and any(r['actor'] == '240' and int(r['uid']) == head for r in actors),
        'actual_backflip': bool(backflips),
        'actual_ground_pound_after_backflip': bool(backflips) and any(
            int(r['tick']) > int(backflips[0]['tick']) for r in pounds),
        'selected_head_hit_by_player': bool(hits) and any(
            r['actor'] == '240' and int(r['uid']) == head and r['state'] == '2' for r in actors),
        'no_head_swallow_credit': not direct_head,
        'one_attributed_new_world_coin_param2': len(matching) == 1,
        'actual_same_coin_pickup_plus5': pickup is not None,
        'continued_200_ticks_after_pickup': bool(pickup) and final_tick >= pickup['pickup_tick'] + 200,
        'complete_player_and_reward_observation': coverage,
        'exact_five_coin_gain_stays_credited': stable,
        'selected_head_stays_inactive': bool(tail) and all(r.get('head_state') == '-1' for r in tail),
        'no_death': not any('Dead' in r.get('player_state', '') for r in states),
        'final_same_course_normal_yoshi': final.get('level') == '16' and final.get('player_character') == '3' and
            final.get('player_state') == 'St_Wait_Main' and final.get('player_airborne') == '0' and
            final.get('player_no_control') == '0' and final.get('player_disabled') == '0',
        'muted_engine_without_audio_errors': config.get('engine_enabled') is True and config.get('output_muted') is True and
            '[native audio] submission output_muted=1 nonzero_samples=0' in log and
            bool(re.search(r'\[native audio\] shutdown [^\n]* errors=0 ', log)),
        'no_fatal_error': not re.search(r'unhandled exception|FATAL:', log, re.I),
        'four_isolated_saves_unchanged': unchanged,
    }
    return dict(status='PASS_TELEMETRY' if all(checks.values()) else 'UNVERIFIED',
                scope='Selected Yoshi backflip/ground-pound Pokey head and real dropped blue-coin pickup',
                checks=checks, failed=[k for k, passed in checks.items() if not passed],
                exe_sha256=sha, head_uid=head, coin_baseline=baseline, pickup=pickup,
                observation_window=dict(visit=visit, start_tick=start_tick, end_tick=end_tick),
                limitations=['Visual screenshots require separate inspection',
                             'No physical controller, full campaign, or other-character acceptance'])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('case', type=Path)
    parser.add_argument('--expected-sha', required=True)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    report = verify(args.case.resolve(), args.expected_sha)
    text = json.dumps(report, indent=2) + '\n'
    if args.output:
        args.output.write_text(text, encoding='utf-8')
    print(text, end='')
    raise SystemExit(0 if report['status'] == 'PASS_TELEMETRY' else 1)


if __name__ == '__main__':
    main()
