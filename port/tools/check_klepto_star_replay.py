"""Verify earned Klepto Star collection, original save flow and persisted credit.

Requires the independent real rising-hit/drop check as well as actual Star
collision and collection states. A pilot's phase/completion message is not
evidence of earning, collecting, or saving a reward.
"""
import argparse
import json
from pathlib import Path
import re
from check_klepto_bump_drop_replay import verify as verify_drop
from check_klepto_flight_replay import rows
from check_power_star_replay import save_payload


def entry_context(config, log, states, entry_mode='original-campaign'):
    """Return the declared return level and evidence for its entry path."""
    if entry_mode not in ('original-campaign', 'development-picker'):
        raise ValueError(f'unsupported entry mode: {entry_mode}')
    mission_context = bool(re.search(
        r'\[native mission context\] menu_level=16 save_course=7\b[^\r\n]*', log))
    mission_selection = bool(re.search(
        r'\[native mission selection\] confirmed mission=1 level=16\b', log))
    common_mission = (config.get('expected_level') == 16 and
                      config.get('expected_mission') == 1 and
                      config.get('menu_mission') == 1 and
                      config.get('mission_select_override') is True and
                      mission_context and mission_selection)
    if entry_mode == 'development-picker':
        provenance = (config.get('development_menu') is True and
                      common_mission and
                      config.get('save_after_star') is True and
                      config.get('stay_after_star') is False)
        return dict(expected_return_level=1, provenance=provenance,
                    entry_provenance=(
                        'development picker selected level16 mission1; original fallback return level1; '
                        'raw return byte not observed' if provenance else
                        'development-picker provenance not established'),
                    return_scope='development-picker return only; campaign basement return not verified',
                    campaign_entry_exit_verified=False)

    first_course_tick = min((int(r['tick']) for r in states if r.get('level') == '16'),
                            default=None)
    prior_basement = [r for r in states if int(r.get('tick', -1)) < first_course_tick
                      and r.get('level') == '4'
                      and r.get('player_state') in ('St_Wait_Main', 'St_Walk_Main')
                      and r.get('player_no_control') == '0'
                      and r.get('player_disabled') == '0'
                      and r.get('player_airborne') == '0'] if first_course_tick is not None else []
    provenance = (config.get('development_menu') is False and common_mission and
                  bool(prior_basement))
    return dict(expected_return_level=4, provenance=provenance,
                entry_provenance=(
                    'campaign entry evidenced by controlled level4 before level16 and confirmed mission1'
                    if provenance else 'original campaign entry provenance not established'),
                return_scope='original campaign basement return',
                campaign_entry_exit_verified=False)


def verify(case, expected_sha, entry_mode='original-campaign'):
    if entry_mode not in ('original-campaign', 'development-picker'):
        raise ValueError(f'unsupported entry mode: {entry_mode}')
    drop = verify_drop(case, expected_sha)
    config = json.loads((case / 'test-config.json').read_text(encoding='utf-8-sig'))
    log = (case / 'run.log').read_text(encoding='utf-8', errors='replace')
    star = [r for r in rows(case / 'rewards.csv') if r['id'] == drop['released_star_uid']]
    states = list(rows(case / 'state.csv'))
    context = entry_context(config, log, states, entry_mode)
    taken = [r for r in star if r['state'] == '5']
    pickup = int(taken[0]['tick']) if taken else -1
    contacts = [r for r in star if pickup - 12 <= int(r['tick']) <= pickup and
                int(r['hit']) & 0x400000 and int(r['other']) == drop['player_uid']]
    before_pickup = [r for r in star if int(r['tick']) < pickup]
    after_pickup = [r for r in star if pickup >= 0 and int(r['tick']) >= pickup]
    events = {}
    for name in ('original-clear-screen', 'confirm-original-save-continue',
                 'original-save-running', 'original-save-complete-control-restored'):
        matches = list(re.finditer(r'\[native star save replay\] ' + name +
                                   r' tick=(\d+) level=(\d+)', log))
        if matches:
            events[name] = dict(tick=int(matches[0][1]), level=int(matches[0][2]))
    seed = Path(config['save_seed'])
    before = save_payload(seed / 'slot1.sav')
    after = save_payload(case / 'saves/slot1.sav')
    # The original save stores one byte per story course, not a uint16.
    course = 7
    offset = 0x14 + course
    bit = 1 << 1
    unchanged_masks = before[0x14:offset] == after[0x14:offset] and \
        before[offset + 1:0x32] == after[offset + 1:0x32]
    final = states[-1] if states else {}
    tail = [r for r in states if int(r['tick']) >= int(final.get('tick', 0)) - 200]
    checks = {
        'actual_original_bump_and_star_release_pass': drop['status'] == 'PASS_TELEMETRY',
        'same_released_star_actor_collects': bool(star) and all(
            r['kind'] == '178' and r['param'] == '65' and r['star_id'] == '1' and
            r['star_kind'] == '4' and r['story_course'] == str(course) for r in star),
        'real_player_collision_before_pickup': bool(contacts),
        'actual_collection_pose_progresses': bool(taken) and
            {'5', '6', '7'}.issubset({r['state'] for r in star}),
        'credit_starts_only_at_actual_pickup': bool(before_pickup) and bool(after_pickup) and
            all(r['save_star_mask'] == '0' and r['power_star_total'] == '32' for r in before_pickup) and
            all(r['save_star_mask'] == str(bit) and r['power_star_total'] == '33' for r in after_pickup),
        'pickup_occurs_in_original_course': pickup > drop['hurt_tick'] and any(
            abs(int(r['tick']) - pickup) <= 5 and r['level'] == '16' and
            r['player_character'] == '3' for r in states),
        'original_clear_save_and_return_order': len(events) == 4 and pickup > 0 and
            pickup < events['original-clear-screen']['tick'] <=
            events['confirm-original-save-continue']['tick'] <
            events['original-save-running']['tick'] <
            events['original-save-complete-control-restored']['tick'],
        'native_save_commit_reported': '[native save] slot=0 write=committed bytes=68' in log and
            '[native save] Save failed' not in log,
        'correct_story_star_bit_persisted_with_valid_crc': before[offset] == 0 and after[offset] == bit,
        'all_other_saved_star_masks_unchanged': unchanged_masks,
        'saved_yoshi_character_unchanged': before[0x41] == after[0x41] == 3,
        'previous_primary_preserved_as_backup': (case / 'saves/slot1.sav.bak').read_bytes() ==
            (seed / 'slot1.sav').read_bytes(),
        'unrelated_minigame_saves_unchanged': all(
            (case / 'saves' / name).read_bytes() == (seed / name).read_bytes()
            for name in ('minigames.sav', 'minigames.sav.bak')),
        'entry_provenance_matches_declared_mode': context['provenance'],
        'original_save_events_in_expected_return_level': len(events) == 4 and
            all(event['level'] == context['expected_return_level'] for event in events.values()),
        ('original_basement_return_and_normal_control' if entry_mode == 'original-campaign' else
         'original_development_picker_return_and_normal_control'):
            final.get('level') == str(context['expected_return_level']) and
            final.get('player_character') == '3' and final.get('player_state') == 'St_Wait_Main' and
            final.get('player_airborne') == '0' and final.get('player_no_control') == '0' and
            final.get('player_disabled') == '0',
        'single_credit_stable_after_return': bool(tail) and all(r['power_star_total'] == '33' for r in tail),
        'star_collection_and_save_finished_before_end': bool(star) and pickup > 0 and
            int(star[-1]['tick']) < int(final.get('tick', -1)) - 200 and
            events.get('original-save-complete-control-restored', {}).get('tick', 10**12) <
            int(final.get('tick', -1)) - 200,
    }
    campaign_verified=(entry_mode == 'original-campaign' and context['provenance'] and
                       checks['original_basement_return_and_normal_control'])
    limitations=['Screenshots require separate inspection',
                 'Fresh process reload and repeated collection without duplicate credit remain separate tests',
                 'Cap theft, silver-star variant, other attacks and characters are not covered']
    if entry_mode == 'development-picker':
        limitations.append('Development-picker return does not verify original campaign basement entry or return')
    return dict(status='PASS_TELEMETRY' if all(checks.values()) else 'UNVERIFIED',
                scope='Original Klepto rising hit, released Star pickup, course clear and saved credit',
                entry_mode=entry_mode, expected_return_level=context['expected_return_level'],
                entry_provenance=context['entry_provenance'], return_scope=context['return_scope'],
                campaign_entry_exit_verified=campaign_verified,
                checks=checks, failed=[k for k, passed in checks.items() if not passed],
                drop=drop, pickup_tick=pickup, player_contact_ticks=[int(r['tick']) for r in contacts],
                original_save_events=events, saved_course=course, saved_mask_byte=offset,
                saved_mask_before=before[offset], saved_mask_after=after[offset],
                limitations=limitations)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('case', type=Path)
    parser.add_argument('--expected-sha', required=True)
    parser.add_argument('--entry-mode', choices=('original-campaign', 'development-picker'),
                        default='original-campaign')
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    report = verify(args.case.resolve(), args.expected_sha, args.entry_mode)
    text = json.dumps(report, indent=2) + '\n'
    if args.output:
        args.output.write_text(text, encoding='utf-8')
    print(text, end='')
    raise SystemExit(0 if report['status'] == 'PASS_TELEMETRY' else 1)


if __name__ == '__main__':
    main()
