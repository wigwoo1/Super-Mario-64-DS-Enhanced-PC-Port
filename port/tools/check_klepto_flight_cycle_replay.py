"""Check two real Klepto flight visits across original course exit/re-entry.

Lifecycle pilot messages alone are insufficient: require original mission
confirmation, resource cleanup, distinct actors/cargo, and each visit's
independent flight/model-placement observations.
"""
import argparse
import json
from pathlib import Path
import re
from check_klepto_flight_replay import rows, verify


def verify_cycle(case, expected_sha):
    log = (case / 'run.log').read_text(encoding='utf-8', errors='replace')
    trace = list(rows(case / 'klepto.csv'))
    init = [r for r in trace if r['event'] == 'init' and r['actor'] == '239']
    events = {}
    for name in ('exit-request', 'castle-return', 'original-course-reentry', 'done'):
        matches = list(re.finditer(r'\[native lava bridge lifecycle\] ' + name +
                                   r' tick=(\d+) level=(\d+) phase=(\d+)', log))
        if len(matches) == 1:
            events[name] = dict(tick=int(matches[0][1]), level=int(matches[0][2]))
    exit_tick = events.get('exit-request', {}).get('tick', -1)
    castle_tick = events.get('castle-return', {}).get('tick', -1)
    reentry_tick = events.get('original-course-reentry', {}).get('tick', -1)
    done_tick = events.get('done', {}).get('tick', -1)
    second_tick = int(init[1]['tick']) if len(init) == 2 else -1
    visits = []
    if len(init) == 2 and exit_tick > 0:
        visits = [verify(case, expected_sha, end_tick=exit_tick - 1),
                  verify(case, expected_sha, start_tick=second_tick)]
    cleanup = [r for r in trace if init and r['event'] == 'cleanup' and r['uid'] == init[0]['uid']]
    states = list(rows(case / 'state.csv'))
    levels = []
    for r in states:
        if init and int(init[0]['tick']) <= int(r['tick']) <= reentry_tick + 5:
            level = int(r['level'])
            if not levels or level != levels[-1]:
                levels.append(level)
    first_uid = init[0]['uid'] if init else ''
    old_after_return = [r for r in trace if r['uid'] == first_uid and
                        r['event'] == 'behavior' and int(r['tick']) >= castle_tick]
    old_render_after_return = [r for r in rows(case / 'actor-render.csv')
                               if r['actor'] == '239' and r['uid'] == first_uid and
                               int(r['tick']) >= castle_tick]
    old_cargo_after_return = [r for r in rows(case / 'rewards.csv')
                              if init and r['id'] == init[0]['held'] and
                              int(r['tick']) >= castle_tick]
    final = states[-1] if states else {}
    checks = {
        'both_independent_flight_visits_pass': len(visits) == 2 and all(
            v['status'] == 'PASS_TELEMETRY' for v in visits),
        'two_original_mission1_confirmations': len(re.findall(
            r'\[native mission selection\] confirmed mission=1 level=16\b', log)) == 2,
        'original_exit_castle_reentry_order': len(init) == 2 and
            int(init[0]['tick']) < exit_tick < castle_tick < second_tick <= reentry_tick < done_tick,
        'original_scene_order': levels == [16, 2, 4, 16],
        'lifecycle_events_refer_to_correct_levels': all(
            events.get(name, {}).get('level') == level for name, level in
            (('exit-request', 16), ('castle-return', 2), ('original-course-reentry', 16), ('done', 16))),
        'old_actor_resources_cleaned_before_return': len(cleanup) == 1 and
            exit_tick < int(cleanup[0]['tick']) <= castle_tick,
        'old_actor_and_cargo_do_not_survive_castle_return': not old_after_return and
            not old_render_after_return and not old_cargo_after_return,
        'fresh_actor_and_cargo_ids': len(init) == 2 and
            init[0]['uid'] != init[1]['uid'] and init[0]['held'] != init[1]['held'],
        'same_authored_spawn_and_path': len(init) == 2 and all(
            init[0][key] == init[1][key] for key in ('param', 'x', 'y', 'z', 'path', 'node', 'item', 'silver')),
        'continued_200_ticks_after_second_route': done_tick > 0 and
            int(final.get('tick', -1)) >= done_tick + 200,
        'no_lifecycle_timeout': '[native lava bridge lifecycle] timeout' not in log,
    }
    return dict(status='PASS_TELEMETRY' if all(checks.values()) else 'UNVERIFIED',
                scope='Original Klepto flight, cleanup and fresh course re-entry only',
                checks=checks, failed=[k for k, passed in checks.items() if not passed],
                lifecycle=events, scene_order=levels, visits=visits,
                cleanup_ticks=[int(r['tick']) for r in cleanup],
                limitations=['Screenshots require separate visual inspection',
                             'No hit, cap theft, released Star collection, or save progression acceptance'])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('case', type=Path)
    parser.add_argument('--expected-sha', required=True)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    report = verify_cycle(args.case.resolve(), args.expected_sha)
    text = json.dumps(report, indent=2) + '\n'
    if args.output:
        args.output.write_text(text, encoding='utf-8')
    print(text, end='')
    raise SystemExit(0 if report['status'] == 'PASS_TELEMETRY' else 1)


if __name__ == '__main__':
    main()
