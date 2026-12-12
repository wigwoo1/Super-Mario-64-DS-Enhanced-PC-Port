"""Mock-only provenance regression tests; no native pickup or return is fabricated.

Physical/save verifiers and IO are mocked here. Real replay validation remains
an independent CLI check against terminal evidence.
"""
import inspect
import json
from pathlib import Path
import unittest
from unittest.mock import patch

import check_klepto_star_repeat_replay as checker


class IndependentEntryScope(unittest.TestCase):
    def scenario(self, *, current_mode='original-campaign', earned_mode='development-picker',
                 actual_earned_mode='development-picker', final_level=4,
                 development_menu=False, earned_status='PASS_TELEMETRY',
                 missing_earned_mode=False, wrong_earned_return=False,
                 changed_seed=False, missing_seed_file=False, missing_contact=False):
        # Entirely synthetic in-memory dependency records, never native evidence.
        case=Path('MOCK-current-case').resolve()
        earned=Path('MOCK-earned-case').resolve()
        seed=Path('MOCK-copied-seed').resolve()
        config=dict(save_seed=str(seed), expected_level=16, expected_mission=1,
                    menu_mission=1, mission_select_override=True, frames=40000,
                    development_menu=development_menu, save_after_star=True,
                    stay_after_star=False)
        def state(tick,level):
            return dict(tick=str(tick),level=str(level),player_character='3',
                        player_state='St_Wait_Main',player_airborne='0',
                        player_no_control='0',player_disabled='0',power_star_total='33')
        states=[state(1,1),state(10,4),state(20,16),state(100,16),
                state(39700,final_level),state(39800,final_level),state(40000,final_level)]
        events=('original-clear-screen','confirm-original-save-continue',
                'original-save-running','original-save-complete-control-restored')
        log=('MOCK ONLY\n[native save] slot=0 loaded=primary bytes=68\n'
             '[native mission context] menu_level=16 save_course=7\n'
             '[native mission selection] confirmed mission=1 level=16\n'
             '[native save] slot=0 write=committed bytes=68\n')
        log+=''.join(f'[native star save replay] {name} tick={200+i*100} level={final_level}\n'
                     for i,name in enumerate(events))
        rewards=[]
        for tick,phase in [(80,4),(98,4),(100,5),(110,6),(120,7)]:
            rewards.append(dict(id='MOCK-dynamic-star',tick=str(tick),state=str(phase),
                                hit=str(0 if missing_contact else 0x400000),other='7',
                                kind='178',param='65',star_id='1',star_kind='4',
                                story_course='7',payload='4' if tick<100 else '0',
                                save_star_mask='2',power_star_total='33'))
        payload=bytearray(68)
        payload[0x14:0x18]=b'\xff'*4
        payload[0x1b]=2
        payload[0x41]=3
        first=dict(status=earned_status,entry_mode=actual_earned_mode,
                   expected_return_level=4 if actual_earned_mode=='original-campaign' else 1,
                   entry_provenance='MOCK independent earning provenance',
                   return_scope='MOCK earning return scope',
                   campaign_entry_exit_verified=actual_earned_mode=='original-campaign')
        if missing_earned_mode:first.pop('entry_mode')
        if wrong_earned_return:first['expected_return_level']=99
        drop=dict(status='PASS_TELEMETRY',released_star_uid='MOCK-dynamic-star',player_uid=7,hurt_tick=50)
        def read_text(path,*args,**kwargs):
            if path==case/'test-config.json':return json.dumps(config)
            if path==case/'run.log':return log
            raise FileNotFoundError(path)
        def read_bytes(path):
            if missing_seed_file and path==seed/'slot1.sav.bak':raise FileNotFoundError(path)
            if changed_seed and path==seed/'slot1.sav.bak':return b'MOCK changed seed'
            # Backup after repeat must equal the copied primary, not old backup.
            if path==case/'saves/slot1.sav.bak':return b'MOCK slot1.sav'
            if path.parent in (seed,earned/'saves',case/'saves'):return ('MOCK '+path.name).encode()
            raise FileNotFoundError(path)
        def rows(path):
            return iter(states if path.name=='state.csv' else rewards)
        with patch.object(checker,'terminal',return_value='0'), \
             patch.object(checker,'verify_first',return_value=first) as verify_first, \
             patch.object(checker,'verify_drop',return_value=drop), \
             patch.object(checker,'save_payload',return_value=bytes(payload)), \
             patch.object(checker,'rows',side_effect=rows), \
             patch.object(Path,'read_text',read_text),patch.object(Path,'read_bytes',read_bytes):
            result=checker.verify(case,'MOCK-current-sha',earned,'MOCK-earned-sha',
                                  entry_mode=current_mode,earned_entry_mode=earned_mode)
        return result,verify_first.call_args

    def test_independent_modes_mock_only_original_return(self):
        r,call=self.scenario()
        self.assertEqual(r['status'],'PASS_TELEMETRY')
        self.assertTrue(r['campaign_entry_exit_verified'])
        self.assertFalse(r['earned_campaign_entry_exit_verified'])
        self.assertEqual((r['entry_mode'],r['earned_entry_mode']),
                         ('original-campaign','development-picker'))
        self.assertEqual((r['expected_return_level'],r['earned_expected_return_level']),(4,1))
        self.assertEqual((r['expected_sha'],r['earned_expected_sha']),
                         ('MOCK-current-sha','MOCK-earned-sha'))
        self.assertEqual(call.kwargs,dict(entry_mode='development-picker'))
        self.assertEqual(call.args[1],'MOCK-earned-sha')
        self.assertIn('MOCK',r['first_earned_verification']['entry_provenance'])

    def test_omitted_earned_mode_preserves_same_mode_default(self):
        r,call=self.scenario(earned_mode=None,actual_earned_mode='original-campaign')
        self.assertEqual(r['status'],'PASS_TELEMETRY')
        self.assertEqual(call.kwargs,dict(entry_mode='original-campaign'))

    def test_same_development_modes_remain_valid_mock_only(self):
        r,_=self.scenario(current_mode='development-picker',earned_mode=None,
                          development_menu=True,final_level=1)
        self.assertEqual(r['status'],'PASS_TELEMETRY')
        self.assertFalse(r['campaign_entry_exit_verified'])

    def test_original_repeat_rejects_exterior_return(self):
        r,_=self.scenario(final_level=1)
        self.assertEqual(r['status'],'UNVERIFIED')
        self.assertFalse(r['checks']['original_save_events_in_expected_return_level'])
        self.assertFalse(r['checks']['original_basement_return_normal_control'])
        self.assertTrue(r['checks']['earned_entry_provenance_matches_declared_mode'])

    def test_original_repeat_rejects_development_entry(self):
        r,_=self.scenario(development_menu=True)
        self.assertFalse(r['checks']['repeat_entry_provenance_matches_declared_mode'])

    def test_earned_case_cannot_be_relabelled(self):
        r,_=self.scenario(earned_mode='original-campaign')
        self.assertFalse(r['checks']['earned_entry_provenance_matches_declared_mode'])

    def test_missing_or_wrong_earned_scope_fails(self):
        for kwargs in [dict(missing_earned_mode=True),dict(wrong_earned_return=True)]:
            with self.subTest(kwargs=kwargs):
                r,_=self.scenario(**kwargs)
                self.assertFalse(r['checks']['earned_entry_provenance_matches_declared_mode'])

    def test_unverified_first_earned_still_rejected(self):
        r,_=self.scenario(earned_status='UNVERIFIED')
        self.assertFalse(r['checks']['independently_verified_first_earned_case'])
        self.assertFalse(r['campaign_entry_exit_verified'])

    def test_changed_copied_seed_rejected(self):
        r,_=self.scenario(changed_seed=True)
        self.assertFalse(r['checks']['seed_four_files_exactly_match_first_earned_saves'])

    def test_missing_copied_file_fails_closed(self):
        r,_=self.scenario(missing_seed_file=True)
        self.assertEqual(r['failed'],['required_evidence_missing_or_invalid'])

    def test_mode_split_does_not_bypass_physical_contact(self):
        r,_=self.scenario(missing_contact=True)
        self.assertFalse(r['checks']['real_contact_attributed_to_current_player'])
        self.assertFalse(r['campaign_entry_exit_verified'])

    def test_invalid_earned_mode_before_file_work(self):
        with patch.object(checker,'terminal',side_effect=AssertionError('unexpected IO')) as terminal:
            r=checker.verify(Path('unused'),'x',Path('unused'),'y',earned_entry_mode='4')
        terminal.assert_not_called()
        self.assertEqual(r['status'],'UNVERIFIED')
        self.assertIn('unsupported earned entry mode',r['reason'])

    def test_no_arbitrary_numeric_return_override(self):
        self.assertNotIn('expected_return_level',inspect.signature(checker.verify).parameters)


if __name__=='__main__':
    unittest.main()
