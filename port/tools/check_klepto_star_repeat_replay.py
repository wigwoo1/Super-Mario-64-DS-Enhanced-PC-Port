"""Verify real Klepto repeat pickup gives no additional save credit.

Requires a terminal, independently verified first-earned case and a separate
fresh run seeded by exact copies of its four save files. No native replay is
started and no save is modified.
"""
import argparse
import json
from pathlib import Path
import re

from check_klepto_bump_drop_replay import verify as verify_drop
from check_klepto_star_replay import verify as verify_first, entry_context
from check_klepto_flight_replay import rows
from check_power_star_replay import save_payload

LIMITATIONS = [
    'Results apply only to the supplied replay evidence and declared entry mode.',
    'Fresh-process evidence uses separate case/seed paths, startup tick, native primary-load and mission logs; OS process identity is runner evidence.',
    'Released kind4 sets collected-model flag4 before pickup; original transition to state6 clears it. Require flag4 only before pickup. Physical repeat trajectory and save completion require the supplied replay evidence; source behavior alone is not runtime proof.',
    'Screenshots and visual blue/translucent appearance require separate inspection.',
    'Final castle scene story_star_mask is not the SSL course7 mask; persisted credit is checked at fixed save byte0x1b.',
]


def report_limitations(entry_mode, all_checks_passed):
    limitations = list(LIMITATIONS)
    if not all_checks_passed:
        limitations.append('This verification did not establish a positive repeat pickup/save.')
    if entry_mode == 'development-picker':
        limitations.append('Development-picker return does not verify original campaign basement entry or return')
    return limitations


def terminal(case):
    marker = case / 'exit-code.txt'
    if not marker.is_file():
        raise ValueError(f'terminal exit marker missing: {case}; do not inspect live partial case')
    return marker.read_text(encoding='utf-8-sig').strip()


def _verify(case, expected_sha, earned_case, earned_sha, entry_mode, earned_entry_mode):
    code = terminal(case)
    earned_code = terminal(earned_case)
    # First-earned verification itself enforces original32->33 and0->2 credit.
    earned = verify_first(earned_case, earned_sha, entry_mode=earned_entry_mode) if earned_code == '0' else {
        'status': 'UNVERIFIED', 'reason': 'first-earned process did not exit cleanly'}
    drop = verify_drop(case, expected_sha)
    config = json.loads((case / 'test-config.json').read_text(encoding='utf-8-sig'))
    log = (case / 'run.log').read_text(encoding='utf-8', errors='replace')
    states = list(rows(case / 'state.csv'))
    context = entry_context(config, log, states, entry_mode)
    star = []
    ssl_reward_count = 0
    ssl_credit_stable = True
    first_unstable_ssl_tick = None
    for reward in rows(case / 'rewards.csv'):
        if reward['id'] == drop.get('released_star_uid'):
            star.append(reward)
        if reward['story_course'] == '7':
            ssl_reward_count += 1
            valid_credit = reward['save_star_mask'] == '2' and reward['power_star_total'] == '33'
            if not valid_credit and first_unstable_ssl_tick is None:
                first_unstable_ssl_tick = int(reward['tick'])
            ssl_credit_stable = ssl_credit_stable and valid_credit
    taken = [r for r in star if r['state'] == '5']
    pickup = int(taken[0]['tick']) if taken else -1
    contacts = [r for r in star if pickup - 12 <= int(r['tick']) <= pickup and
                int(r['hit']) & 0x400000 and int(r['other']) == drop['player_uid']]
    prior = [r for r in star if int(r['tick']) < pickup]
    subsequent = [r for r in star if pickup >= 0 and int(r['tick']) >= pickup]
    events = {}
    for name in ('original-clear-screen', 'confirm-original-save-continue',
                 'original-save-running', 'original-save-complete-control-restored'):
        matches = list(re.finditer(r'\[native star save replay\] ' + name +
                                   r' tick=(\d+) level=(\d+)', log))
        if matches:
            events[name] = {'tick': int(matches[0][1]), 'level': int(matches[0][2])}
    seed = Path(config['save_seed']).resolve()
    before = save_payload(seed / 'slot1.sav')
    after = save_payload(case / 'saves/slot1.sav')
    course_rows = [r for r in states if r['level'] == '16']
    first_course_tick = min((int(r['tick']) for r in course_rows), default=10**12)
    loaded_states = [r for r in states if int(r['tick']) >= first_course_tick]
    final = states[-1] if states else {}
    tail = [r for r in states if int(r['tick']) >= int(final.get('tick', 0)) - 200]
    files = ('slot1.sav', 'slot1.sav.bak', 'minigames.sav', 'minigames.sav.bak')
    checks = {
        'independently_verified_first_earned_case': earned.get('status') == 'PASS_TELEMETRY',
        'earned_entry_provenance_matches_declared_mode': earned.get('entry_mode') == earned_entry_mode and
            earned.get('expected_return_level') == (4 if earned_entry_mode == 'original-campaign' else 1),
        'repeat_entry_provenance_matches_declared_mode': context['provenance'],
        'separate_case_and_copied_seed_directory': case != earned_case and
            seed != (earned_case / 'saves').resolve() and seed != (case / 'saves').resolve(),
        'seed_four_files_exactly_match_first_earned_saves': all(
            (seed / name).read_bytes() == (earned_case / 'saves' / name).read_bytes() for name in files),
        'seed_valid_crc_and_already_credited33_mask2': before[0x1b] == 2 and
            sum(v.bit_count() for v in before[0x14:0x32]) == 33,
        'fresh_start_primary_reload_and_original_mission': bool(states) and states[0]['tick'] == '1' and
            '[native save] slot=0 loaded=primary bytes=68' in log and
            '[native save] slot=0 loaded=backup' not in log and
            bool(re.search(r'confirmed mission=1 level=16\b', log)) and
            config.get('expected_level') == 16 and config.get('expected_mission') == 1 and
            config.get('mission_select_override') is True,
        'repeat_case_completed_full_configured40000': code == '0' and config.get('frames') == 40000 and
            bool(states) and int(final.get('tick', -1)) >= 40000,
        'independent_real_rising_bump_and_distinct_drop': drop.get('status') == 'PASS_TELEMETRY',
        'same_dynamic_released_actor_collects': bool(star) and all(
            r['kind'] == '178' and r['param'] == '65' and r['star_id'] == '1' and
            r['star_kind'] == '4' and r['story_course'] == '7' for r in star),
        'released_repeat_star_has_original_collected_model_flag_before_pickup': bool(prior) and
            all(int(r['payload']) & 4 for r in prior),
        'real_contact_attributed_to_current_player': bool(contacts),
        'actual_repeat_pose_progresses5_6_7': bool(taken) and
            {'5', '6', '7'} <= {r['state'] for r in star},
        'repeat_pickup_after_hit_in_original_course': pickup > drop['hurt_tick'] and any(
            abs(int(r['tick']) - pickup) <= 5 and r['player_character'] == '3' for r in course_rows),
        'live_credit_stable_before_during_after_pickup': bool(prior) and bool(subsequent) and
            all(r['save_star_mask'] == '2' and r['power_star_total'] == '33' for r in star),
        'loaded_live_total_stable_full_course_and_return': bool(loaded_states) and
            all(r['power_star_total'] == '33' for r in loaded_states),
        'only_course7_live_mask_is_compared_to2': ssl_reward_count > 0 and ssl_credit_stable,
        'ordered_original_clear_save_control_flow': len(events) == 4 and pickup > 0 and
            pickup < events['original-clear-screen']['tick'] <=
            events['confirm-original-save-continue']['tick'] < events['original-save-running']['tick'] <
            events['original-save-complete-control-restored']['tick'],
        'native_save_commit_without_failure': '[native save] slot=0 write=committed bytes=68' in log and
            'Save failed' not in log,
        'valid_crc_saved_credit_bits_identical_total33_mask2': before[0x14:0x32] == after[0x14:0x32] and
            after[0x1b] == 2 and sum(v.bit_count() for v in after[0x14:0x32]) == 33,
        'saved_yoshi_unchanged': before[0x41] == after[0x41] == 3,
        'backup_is_prior33_primary': (case / 'saves/slot1.sav.bak').read_bytes() ==
            (seed / 'slot1.sav').read_bytes(),
        'minigame_primary_and_backup_unchanged': all(
            (case / 'saves' / name).read_bytes() == (seed / name).read_bytes()
            for name in ('minigames.sav', 'minigames.sav.bak')),
        'original_save_events_in_expected_return_level': len(events) == 4 and
            all(event['level'] == context['expected_return_level'] for event in events.values()),
        ('original_basement_return_normal_control' if entry_mode == 'original-campaign' else
         'original_development_picker_return_normal_control'):
            final.get('level') == str(context['expected_return_level']) and
            final.get('player_character') == '3' and final.get('player_state') == 'St_Wait_Main' and
            final.get('player_airborne') == final.get('player_no_control') == final.get('player_disabled') == '0',
        'stable33_tail_after_finished_save': bool(tail) and all(r['power_star_total'] == '33' for r in tail) and
            events.get('original-save-complete-control-restored', {}).get('tick', 10**12) <
            int(final.get('tick', -1)) - 200,
        'star_collection_finished_before_end': bool(star) and pickup > 0 and
            int(star[-1]['tick']) < int(final.get('tick', -1)) - 200,
    }
    limitations = report_limitations(entry_mode, all(checks.values()))
    return {'status': 'PASS_TELEMETRY' if all(checks.values()) else 'UNVERIFIED',
            'scope': 'Real repeat Klepto pickup without duplicate credit; separate from first earning',
            'entry_mode': entry_mode, 'earned_entry_mode': earned_entry_mode,
            'expected_sha': expected_sha, 'earned_expected_sha': earned_sha,
            'earned_case': str(earned_case),
            'earned_expected_return_level': earned.get('expected_return_level'),
            'earned_entry_provenance': earned.get('entry_provenance'),
            'earned_return_scope': earned.get('return_scope'),
            'earned_campaign_entry_exit_verified': earned.get('campaign_entry_exit_verified', False),
            'first_earned_verification': earned,
            'expected_return_level': context['expected_return_level'],
            'entry_provenance': context['entry_provenance'], 'return_scope': context['return_scope'],
            'campaign_entry_exit_verified': entry_mode == 'original-campaign' and all(checks.values()),
            'checks': checks, 'failed': [k for k, ok in checks.items() if not ok],
            'drop': drop, 'first_earned_status': earned.get('status'), 'pickup_tick': pickup,
            'released_star_uid': drop.get('released_star_uid'), 'contact_ticks': [int(r['tick']) for r in contacts],
            'original_save_events': events, 'saved_course': 7, 'saved_mask_offset': '0x1b',
            'saved_mask_before': before[0x1b], 'saved_mask_after': after[0x1b],
            'ssl_reward_rows_checked': ssl_reward_count,
            'first_unstable_ssl_tick': first_unstable_ssl_tick, 'limitations': limitations}


def verify(case, expected_sha, earned_case, earned_sha, entry_mode='original-campaign',
           earned_entry_mode=None):
    if earned_entry_mode is None:
        earned_entry_mode = entry_mode
    try:
        if entry_mode not in ('original-campaign', 'development-picker'):
            raise ValueError(f'unsupported entry mode: {entry_mode}')
        if earned_entry_mode not in ('original-campaign', 'development-picker'):
            raise ValueError(f'unsupported earned entry mode: {earned_entry_mode}')
        return _verify(case.resolve(), expected_sha, earned_case.resolve(), earned_sha,
                       entry_mode, earned_entry_mode)
    except (OSError, ValueError, KeyError, AssertionError, IndexError, TypeError) as exc:
        return {'status': 'UNVERIFIED', 'entry_mode': entry_mode,
                'earned_entry_mode': earned_entry_mode,
                'expected_sha': expected_sha, 'earned_expected_sha': earned_sha,
                'campaign_entry_exit_verified': False, 'failed': ['required_evidence_missing_or_invalid'],
                'reason': f'{type(exc).__name__}: {exc}', 'limitations': LIMITATIONS}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('case', type=Path)
    p.add_argument('--expected-sha', required=True)
    p.add_argument('--earned-case', type=Path, required=True)
    p.add_argument('--earned-sha', required=True)
    p.add_argument('--entry-mode', choices=('original-campaign', 'development-picker'),
                   default='original-campaign')
    p.add_argument('--earned-entry-mode', choices=('original-campaign', 'development-picker'),
                   help='first-earned entry mode; defaults to --entry-mode')
    p.add_argument('--output', type=Path)
    a = p.parse_args()
    report = verify(a.case, a.expected_sha, a.earned_case, a.earned_sha, a.entry_mode, a.earned_entry_mode)
    text = json.dumps(report, indent=2) + '\n'
    if a.output:
        a.output.write_text(text, encoding='utf-8')
    print(text, end='')
    raise SystemExit(0 if report['status'] == 'PASS_TELEMETRY' else 1)


if __name__ == '__main__':
    main()
