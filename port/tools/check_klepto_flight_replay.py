"""Check native Klepto startup, original flight, and model placement telemetry.

This does not prove a hit, cap theft, Star collection, cleanup, or course
re-entry. Screenshots require separate visual inspection.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re


def rows(path):
    with path.open(newline='', encoding='utf-8-sig') as stream:
        yield from csv.DictReader(stream)


def verify(case, expected_sha, *, start_tick=None, end_tick=None):
    config = json.loads((case / 'test-config.json').read_text(encoding='utf-8-sig'))
    log = (case / 'run.log').read_text(encoding='utf-8', errors='replace')
    def in_window(row):
        tick = int(row['tick'])
        return (start_tick is None or tick >= start_tick) and (end_tick is None or tick <= end_tick)

    trace = [r for r in rows(case / 'klepto.csv') if in_window(r)]
    initial = [r for r in trace if r['event'] == 'init' and r['actor'] == '239']
    selected = initial[0] if len(initial) == 1 else {}
    uid = selected.get('uid', '')
    behavior = [r for r in trace if r['event'] == 'behavior' and r['uid'] == uid]
    render = [r for r in rows(case / 'actor-render.csv')
              if in_window(r) and r['actor'] == '239' and r['uid'] == uid]
    all_player = list(rows(case / 'state.csv'))
    player = [r for r in all_player if in_window(r)]
    states = {int(r['state']) for r in behavior}
    placed = [r for r in render if all(int(r['model_' + axis]) == int(r[axis]) >> 3
                                      for axis in ('x', 'y', 'z'))]
    visible = [r for r in placed if int(r['clipped_triangles']) > 0 and
               float(r['right']) > float(r['left']) and
               float(r['bottom']) > float(r['top'])]
    held = selected.get('held', '')
    cargo = [r for r in rows(case / 'rewards.csv') if in_window(r) and r['id'] == held]
    final = player[-1] if player else {}
    seed = Path(config['save_seed'])
    saves = [p for p in seed.iterdir() if p.is_file() and
             (p.name.endswith('.sav') or p.name.endswith('.sav.bak'))]
    sha = hashlib.sha256((case / 'sm64ds_pc.exe').read_bytes()).hexdigest()
    checks = {
        'exact_reviewed_executable': sha == expected_sha.lower(),
        'clean_process_exit': (case / 'exit-code.txt').read_text(encoding='utf-8-sig').strip() == '0',
        'original_ssl_mission1': bool(re.search(r'confirmed mission=1 level=16\b', log)),
        'one_authored_star_carrier': len(initial) == 1 and selected.get('param') == '4352' and
            selected.get('item') == '1' and selected.get('silver') == '0' and int(held or 0) > 0,
        'all_four_model_animation_resources_loaded': bool(behavior) and all(
            r[k] == '1' for r in initial + behavior for k in ('model', 'attack', 'damage', 'fly')),
        'original_circle_and_path_flight_observed': {0, 2}.issubset(states) and -1 not in states,
        'real_flight_positions_change': len({(r['x'], r['y'], r['z']) for r in behavior}) >= 100,
        'original_path_nodes_advance': len({r['node'] for r in behavior}) >= 2,
        'original_held_star_actor_exists': bool(cargo) and all(
            r['kind'] == '178' and r['param'] == '81' and r['alive'] == '1' for r in cargo),
        'held_star_remains_attached': bool(behavior) and all(r['held'] == held for r in behavior),
        'model_matches_actual_actor_position': len(render) >= 100 and len(placed) == len(render),
        'correctly_placed_geometry_reaches_screen': len(visible) >= 10,
        'full_requested_run_observed': bool(all_player) and int(all_player[-1]['tick']) >= config['frames'],
        'final_normal_yoshi_still_in_course': final.get('level') == '16' and
            final.get('player_character') == '3' and final.get('player_no_control') == '0' and
            final.get('player_disabled') == '0',
        'no_death': bool(player) and not any('Dead' in r.get('player_state', '') for r in player),
        'no_unearned_star_credit': bool(cargo) and all(r['power_star_total'] == '32' for r in cargo),
        'muted_engine_without_audio_errors': config.get('engine_enabled') is True and
            config.get('output_muted') is True and
            '[native audio] submission output_muted=1 nonzero_samples=0' in log and
            bool(re.search(r'\[native audio\] shutdown [^\n]* errors=0 ', log)),
        'no_fatal_error': not re.search(r'unhandled exception|FATAL:', log, re.I),
        'four_isolated_saves_unchanged': len(saves) == 4 and all(
            (case / 'saves' / p.name).is_file() and
            (case / 'saves' / p.name).read_bytes() == p.read_bytes() for p in saves),
    }
    return dict(status='PASS_TELEMETRY' if all(checks.values()) else 'UNVERIFIED',
                scope='Authored SSL mission1 Klepto flight and native model placement only',
                exe_sha256=sha, checks=checks,
                failed=[name for name, passed in checks.items() if not passed],
                actor_uid=uid, held_uid=held, behavior_samples=len(behavior),
                observation_window=dict(start_tick=start_tick, end_tick=end_tick),
                flight_states=sorted(states), render_samples=len(render),
                correctly_placed_samples=len(placed), visible_geometry_samples=len(visible),
                visible_ticks=[int(r['tick']) for r in visible],
                limitations=['Screenshots need separate visual inspection',
                             'No hit, cap-theft, Star reward, save progression, or re-entry acceptance'])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('case', type=Path)
    parser.add_argument('--expected-sha', required=True)
    parser.add_argument('--output', type=Path)
    parser.add_argument('--start-tick', type=int)
    parser.add_argument('--end-tick', type=int)
    args = parser.parse_args()
    report = verify(args.case.resolve(), args.expected_sha,
                    start_tick=args.start_tick, end_tick=args.end_tick)
    text = json.dumps(report, indent=2) + '\n'
    if args.output:
        args.output.write_text(text, encoding='utf-8')
    print(text, end='')
    raise SystemExit(0 if report['status'] == 'PASS_TELEMETRY' else 1)


if __name__ == '__main__':
    main()
