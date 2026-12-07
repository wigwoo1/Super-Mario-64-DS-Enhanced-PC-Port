"""Verify two real Pokey blue-coin pickups across original course exit/re-entry.

Each visit must independently pass the attack/pickup evidence checks. Original
scene transitions, fresh actor identities and reset coins are checked separately.
"""
import argparse
import json
from pathlib import Path
import re
from check_pokey_blue_replay import integer, rows, verify


def full_stack(actors, head, target_tick):
    snapshots = {}
    for row in actors:
        tick = int(row['tick'])
        if target_tick - 10 <= tick <= target_tick + 20:
            snapshots.setdefault(tick, {})[int(row['uid'])] = row
    for snapshot in snapshots.values():
        chain = []
        uid, previous = head, 0
        while uid in snapshot and uid not in chain and len(chain) < 8:
            row = snapshot[uid]
            if int(row['prev']) != previous or int(row['scale']) != 4096:
                break
            if int(row['actor']) != (240 if previous == 0 else 241):
                break
            chain.append(uid)
            previous, uid = uid, int(row['next'])
        if len(chain) == 5 and uid == 0:
            return True
    return False


def verify_cycle(case, expected_sha):
    log = (case / 'run.log').read_text(encoding='utf-8', errors='replace')
    target_matches = list(re.finditer(
        r'\[native Pokey Yoshi\] event=target tick=(\d+) uid=(\d+) head=(\d+) count=(\d+)'
        r'[^\n]* coins=(-?\d+) visit=(\d+) root=(-?\d+),(-?\d+)', log))
    targets = {int(m[6]): m for m in target_matches}
    events = {}
    for name in ('exit-request', 'castle-return', 'original-course-reentry', 'done'):
        matches = re.findall(r'\[native lava bridge lifecycle\] ' + name + r' tick=(\d+) level=(\d+)', log)
        if len(matches) == 1:
            events[name] = tuple(map(int, matches[0]))
    checks = {'two_distinct_visit_targets': len(target_matches) == 2 and set(targets) == {1, 2},
              'complete_original_lifecycle': len(events) == 4}
    if not all(checks.values()):
        return dict(status='UNVERIFIED', checks=checks,
                    failed=[name for name, passed in checks.items() if not passed], visits=[])
    exit_tick, exit_level = events['exit-request']
    castle_tick, castle_level = events['castle-return']
    reentry_tick, reentry_level = events['original-course-reentry']
    done_tick, done_level = events['done']
    visits = [verify(case, expected_sha, visit=1, end_tick=exit_tick - 1),
              verify(case, expected_sha, visit=2, start_tick=reentry_tick)]
    player = rows(case / 'pokey-yoshi.csv')
    actors = rows(case / 'pokey.csv')
    states = rows(case / 'state.csv')
    one, two = targets[1], targets[2]
    first_stage = next((int(r['tick']) for r in states if r['level'] == '16'), -1)
    level_order = []
    for row in states:
        if int(row['tick']) < first_stage:
            continue
        level = int(row['level'])
        if not level_order or level_order[-1] != level:
            level_order.append(level)
    players = [{integer(r, 'player_uid') for r in player if integer(r, 'visit') == visit and
                int(m[1]) <= int(r['tick']) <= (exit_tick - 1 if visit == 1 else int(states[-1]['tick']))}
               for visit, m in ((1, one), (2, two))]
    pickups = [v.get('pickup') for v in visits]
    census = {}
    for tick, actor, uid, alive in re.findall(
            r'\[native actor census\] tick=(\d+) id=(\d+) unique=(\d+) alive=(\d+)', log):
        census.setdefault(int(tick), {})[int(uid)] = (int(actor), int(alive))
    final_census_tick = max(census) if census else -1
    final_census = census.get(final_census_tick, {})
    selected = {int(one[3]), int(two[3])}
    while True:
        expanded = selected | {int(r['uid']) for r in actors if int(r['prev']) in selected}
        if expanded == selected:
            break
        selected = expanded
    second_start = [r for r in player if int(r['tick']) >= reentry_tick and int(r['tick']) < int(two[1])]
    checks.update({
        'first_visit_attack_and_real_pickup': visits[0]['status'] == 'PASS_TELEMETRY',
        'second_visit_attack_and_real_pickup': visits[1]['status'] == 'PASS_TELEMETRY',
        'original_lifecycle_order': int(one[1]) < exit_tick < castle_tick < reentry_tick < int(two[1]) < done_tick,
        'original_lifecycle_levels': (exit_level, castle_level, reentry_level, done_level) == (16, 2, 16, 16),
        'original_stage_castle_basement_stage_order': level_order == [16, 2, 4, 16],
        'two_original_mission1_confirmations': len(re.findall(r'confirmed mission=1 level=16\b', log)) == 2,
        'same_original_authored_root': (one[7], one[8]) == (two[7], two[8]),
        'fresh_head_identity': one[3] != two[3],
        'fresh_full_linked_stacks': full_stack(actors, int(one[3]), int(one[1])) and
                                  full_stack(actors, int(two[3]), int(two[1])),
        'fresh_player_identity': all(len(ids) == 1 and min(ids) > 0 for ids in players) and players[0].isdisjoint(players[1]),
        'stage_coin_reset': int(one[5]) == 2 and int(two[5]) == 0 and bool(second_start) and
                            all(integer(r, 'coins') == 0 for r in second_start),
        'two_different_world_coin_ids': all(pickups) and pickups[0]['coin_uid'] != pickups[1]['coin_uid'],
        'two_exact_five_coin_rewards': all(pickups) and
            [(p['coins_before'], p['coins_after']) for p in pickups] == [(2, 7), (0, 5)],
        'completion_after_second_pickup': bool(pickups[1]) and done_tick >= pickups[1]['pickup_tick'],
        'all_selected_head_and_body_ids_removed': bool(final_census) and
            final_census_tick >= done_tick + 200 and selected.isdisjoint(final_census),
        'three_other_fresh_heads_survive': sum(actor == 240 and alive == 1 for actor, alive in final_census.values()) == 3,
        'no_death_during_entire_cycle': not any('Dead' in r.get('player_state', '') for r in states),
        '32_star_total_preserved_after_first_entry': first_stage >= 0 and
            all(integer(r, 'power_star_total') == 32 for r in states if int(r['tick']) >= first_stage),
    })
    return dict(status='PASS_TELEMETRY' if all(checks.values()) else 'UNVERIFIED',
                scope='Two original Yoshi Pokey head attacks and real world blue-coin pickups across course exit/re-entry',
                checks=checks, failed=[name for name, passed in checks.items() if not passed],
                visits=visits, lifecycle=events, level_order=level_order,
                cleaned_selected_ids=sorted(selected), final_census_tick=final_census_tick,
                limits=['Prepared access and Yoshi only', 'Screenshots require separate inspection',
                        'No full campaign, physical-controller or alternate-attack acceptance'])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('case', type=Path)
    parser.add_argument('--expected-sha', required=True)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    result = verify_cycle(args.case.resolve(), args.expected_sha)
    text = json.dumps(result, indent=2) + '\n'
    if args.output:
        args.output.write_text(text, encoding='utf-8')
    print(text, end='')
    raise SystemExit(0 if result['status'] == 'PASS_TELEMETRY' else 1)


if __name__ == '__main__':
    main()
