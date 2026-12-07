"""Verify one original rising-player collision and Klepto's real Star release.

Uses pre-HURT cylinder/player observations and independent reward history.
This does not establish released Star pickup, saving, or duplicate credit.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
from check_klepto_flight_replay import rows


def verify(case, expected_sha):
    config = json.loads((case / 'test-config.json').read_text(encoding='utf-8-sig'))
    log = (case / 'run.log').read_text(encoding='utf-8', errors='replace')
    actors = list(rows(case / 'klepto.csv'))
    starts = [r for r in actors if r['event'] == 'init' and r['actor'] == '239']
    start = starts[0] if len(starts) == 1 else {}
    hurts = [r for r in actors if r['event'] == 'hurt' and r['uid'] == start.get('uid')]
    hurt = hurts[0] if len(hurts) == 1 else {}
    tick = int(hurt.get('tick', -1))
    states = list(rows(case / 'state.csv'))
    before = [r for r in states if tick - 100 <= int(r['tick']) < tick]
    jumps = [r for r in before if int(r['game_pressed']) & 2 and
             r['player_state'] == 'St_Jump_Main' and r['player_airborne'] == '1']
    ready = [r for r in before if r['player_state'] == 'St_Wait_Main' and
             r['player_airborne'] == '0' and r['player_horz_speed'] == '0']
    cargo, drops = [], {}
    for r in rows(case / 'rewards.csv'):
        if r['id'] == start.get('held'):
            cargo.append(r)
        if r['kind'] == '178' and r['param'] == '65':
            drops.setdefault(r['id'], []).append(r)
    drop = next(iter(drops.values())) if len(drops) == 1 else []
    spawn = drop[0] if drop else {}
    behavior_after = [r for r in actors if r['event'] == 'behavior' and
                      r['uid'] == start.get('uid') and int(r['tick']) > tick]
    def number(key):
        return int(hurt.get(key, 0))

    horizontal = sum((number(axis) - number('body_' + axis)) ** 2 for axis in ('x', 'z'))
    radius = number('c1_radius') + number('body_radius')
    bottom = max(number('y'), number('body_y'))
    top = min(number('y') + number('c1_height'), number('body_y') + number('body_height'))
    final = states[-1] if states else {}
    sha = hashlib.sha256((case / 'sm64ds_pc.exe').read_bytes()).hexdigest()
    checks = {
        'exact_reviewed_executable': sha == expected_sha.lower(),
        'clean_process_exit': (case / 'exit-code.txt').read_text(encoding='utf-8-sig').strip() == '0',
        'original_ssl_mission1': bool(re.search(r'confirmed mission=1 level=16\b', log)),
        'one_original_carried_star_bird': len(starts) == 1 and start.get('param') == '4352' and
            start.get('item') == '1' and start.get('silver') == '0',
        'grounded_neutral_before_single_jump': bool(ready) and len(jumps) == 1 and
            int(ready[-1]['tick']) < int(jumps[0]['tick']) < tick,
        'one_real_hurt_entry_with_original_cargo': len(hurts) == 1 and hurt.get('state') == '3' and
            hurt.get('held') == start.get('held') and int(hurt.get('held', 0)) > 0,
        'original_cylinder_attributed_to_same_player': number('c1_owner') > 0 and
            number('c1_owner') == number('player_uid') and bool(number('c1_flags') & 0x400000),
        'ordinary_rising_bump_instead_of_attack_flag': number('player_airborne') == 1 and
            number('player_vert_speed') > 0 and number('player_y') < number('y') and
            not (number('c1_flags') & (0x27f0 | 0x4000)),
        'actual_cylinder_overlap': radius > 0 and horizontal <= radius ** 2 and top >= bottom,
        'old_carried_star_was_real_actor': bool(cargo) and all(
            r['kind'] == '178' and r['param'] == '81' for r in cargo),
        'old_carried_star_destroyed_after_hit': bool(cargo) and
            tick - 4 <= int(cargo[-1]['tick']) <= tick + 8,
        'one_distinct_original_released_star': len(drop) > 0 and
            spawn['id'] != start.get('held') and spawn['star_id'] == '1' and spawn['star_kind'] == '4',
        'released_star_created_at_actual_hit_position': bool(drop) and
            tick <= int(spawn['tick']) <= tick + 4 and
            all(int(spawn[axis]) == number(axis) for axis in ('x', 'y', 'z')),
        'released_star_completes_original_reveal': bool(drop) and
            {'0', '2', '3', '4'}.issubset({r['state'] for r in drop}),
        'bird_releases_held_actor': bool(behavior_after) and all(r['held'] == '0' for r in behavior_after),
        'normal_yoshi_control_returns': final.get('player_character') == '3' and
            final.get('player_state') == 'St_Wait_Main' and final.get('player_no_control') == '0' and
            final.get('player_disabled') == '0' and int(final.get('tick', -1)) >= tick + 200,
        'full_requested_run_observed': bool(states) and int(final['tick']) >= config['frames'],
        'no_death': bool(states) and not any('Dead' in r.get('player_state', '') for r in states),
        'muted_engine_without_audio_errors': config.get('engine_enabled') is True and
            config.get('output_muted') is True and
            '[native audio] submission output_muted=1 nonzero_samples=0' in log and
            bool(re.search(r'\[native audio\] shutdown [^\n]* errors=0 ', log)),
        'no_fatal_error': not re.search(r'unhandled exception|FATAL:', log, re.I),
    }
    return dict(status='PASS_TELEMETRY' if all(checks.values()) else 'UNVERIFIED',
                scope='One ordinary rising jump, original Klepto HURT and released Star only',
                checks=checks, failed=[k for k, passed in checks.items() if not passed],
                exe_sha256=sha, hurt_tick=tick, bird_uid=start.get('uid'),
                original_cargo_uid=start.get('held'), released_star_uid=spawn.get('id'),
                star_spawn_tick=int(spawn['tick']) if spawn else None,
                player_uid=number('player_uid'), collision_flags=number('c1_flags'),
                player_rising_speed=number('player_vert_speed'),
                limitations=['Screenshots need separate visual inspection',
                             'Released Star collection, saving and duplicate credit remain separate checks'])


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
