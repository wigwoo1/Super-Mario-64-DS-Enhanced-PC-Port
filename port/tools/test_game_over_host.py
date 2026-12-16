"""Verify native GAME_OVER binding preserves the original scene and decisions."""
from pathlib import Path
import struct
import re
import unittest
import hostgen
import game_over_host
from test_tornado_host import function

ROOT = Path(__file__).resolve().parents[2]


class GameOverAdapterTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        original = (ROOT / 'src/actors/dScGameOver_c.cpp').read_text(encoding='utf-8')
        cls.before, _ = hostgen.transform(original.removeprefix('//cpp\n'))
        cls.after = game_over_host.transform(ROOT, cls.before)

    def test_original_factory_is_preserved(self):
        sig = 'dScGameOver_c *dScGameOver_c_classInit(void)'
        self.assertEqual(function(self.before, sig), function(self.after, sig))

    def test_original_resource_initialization_is_preserved(self):
        sig = 's32 dScGameOver_c::InitResources()'
        after = function(self.after, sig).replace('    pc_game_over_observe("init",this);\n', '')
        after = after.replace('    ntr::video_set_game_over_active(true);\n', '')
        after = after.replace('    pc_game_over_previous_keys=0;\n', '')
        self.assertEqual(function(self.before, sig), after)

    def test_original_continue_and_quit_state_machine_is_preserved(self):
        sig = 's32 dScGameOver_c::Behavior()'
        after = function(self.after, sig).replace('\n    PcGameOverFrame pc_game_over_frame(this);', '')
        after = after.replace('reinterpret_cast<dFader_c *>(data_0209f5bc)->IsAtStart()',
                              'data_0209f5bc->f05()')
        after = after.replace(game_over_host.UI_FRAME, '')
        self.assertEqual(function(self.before, sig), after)

    def test_host_navigation_uses_original_commit_branches(self):
        hook = game_over_host.UI_FRAME
        self.assertIn('ntr_input_get_ui_keys(&pc_keys)', hook)
        self.assertIn('pc_keys & ~pc_game_over_previous_keys', hook)
        self.assertIn('mIntroPhase>=2 && mCursorState==0', hook)
        self.assertIn('if(mSelection==0) goto left;', hook)
        self.assertIn('if(pc_edges & 0x0002) goto right;', hook)
        self.assertIn('(0x0020|0x0040)', hook)
        self.assertIn('(0x0010|0x0080)', hook)
        self.assertIn('func_ov003_020b0730(0)', hook)

    def test_original_animation_render_and_prompt_palette_are_preserved(self):
        for sig in ('s32 dScGameOver_c::Render()',
                    'void dScGameOver_c::func_ov003_020b060c()',
                    'void dScGameOver_c::func_ov003_020b0730(int arg)'):
            with self.subTest(signature=sig):
                after = function(self.after, sig).replace(
                    '\n    PcGameOverRenderFrame pc_game_over_render_frame(this);', '')
                self.assertEqual(function(self.before, sig), after)

    def test_original_cleanup_is_preserved(self):
        sig = 's32 dScGameOver_c::CleanupResources()'
        after = function(self.after, sig).replace('\n    pc_game_over_observe("cleanup",this);', '')
        after = after.replace('\n    ntr::video_set_game_over_active(false);', '')
        self.assertEqual(function(self.before, sig), after)

    def test_original_fader_anchor_drift_is_rejected(self):
        changed = self.before.replace('data_0209f5bc->f05()', 'data_0209f5bc->f04()')
        with self.assertRaisesRegex(ValueError, 'GAME_OVER source anchor changed'):
            game_over_host.transform(ROOT, changed)

    def test_native_pointer_recipe_keeps_complete_original_table(self):
        import link_data
        specs = game_over_host.pointer_table_specs(ROOT)
        self.assertEqual(specs, ((('ov003', 0x020b1824), 9, 'ov003'),))
        available = link_data.records(ROOT)
        table_row = next(r for r in available
                         if r['module'] == 'ov003' and r['name'] == 'data_ov003_020b1824')
        table = link_data.source_bytes(ROOT, table_row)
        self.assertEqual(len(table), 9 * 4)
        for index, address in enumerate(struct.unpack('<9I', table)):
            with self.subTest(glyph=index):
                matches = [r for r in available if r['module'] == 'ov003'
                           and r['address'] == address]
                self.assertEqual(len(matches), 1)
                self.assertEqual(matches[0]['name'], f'data_ov003_{address:08x}')
                # The first eight records are exactly the original OamAttr
                # descriptors. link_data copies those bytes but emits table
                # entries as their canonical native symbol addresses.
                if index < 8:
                    self.assertEqual(len(link_data.source_bytes(ROOT, matches[0])), 8)

    def test_shared_arrow_draws_keep_original_behavior_and_canonical_binding(self):
        original = (ROOT / 'src/actors/dScStage_c.cpp').read_text(encoding='utf-8')
        before, _ = hostgen.transform(original.removeprefix('//cpp\n'))
        after = game_over_host.transform_arrows(ROOT, before)
        signature = 'void dScStage_c::RenderBouncingArrows()'
        symbols = (ROOT / 'config/arm9/overlays/ov001/symbols.txt').read_text()
        address = int(re.search(r'^_ZN3OAM14BOUNCING_ARROWE kind:data\([^)]*\) addr:0x([\da-f]+)',
                                symbols, re.M)[1], 16)
        binding = f'port_overlay1_address(0x{address:08x}u)'
        body = function(after, signature)
        self.assertEqual(body.count(binding), 5)
        self.assertEqual(function(before, signature),
                         body.replace(binding, '(void*)_ZN3OAM14BOUNCING_ARROWE'))
        # This descriptor is a list, not a pointer object. The canonical
        # owning overlay contains the original terminating OAM entry.
        config = (ROOT / 'config/arm9/overlays/ov001/delinks.txt').read_text()
        base = int(re.search(r'\.text\s+start:0x([\da-f]+)', config)[1], 16)
        image = (ROOT / 'extracted/overlays/overlay_0001.bin').read_bytes()
        records = [struct.unpack_from('<4H', image, address - base + i * 8)
                   for i in range(2)]
        self.assertNotEqual(records[0][3], 0xffff)
        self.assertEqual(records[-1][3], 0xffff)

    def test_shared_arrow_draw_anchor_drift_is_rejected(self):
        original = (ROOT / 'src/actors/dScStage_c.cpp').read_text(encoding='utf-8')
        before, _ = hostgen.transform(original.removeprefix('//cpp\n'))
        changed = before.replace('(void*)_ZN3OAM14BOUNCING_ARROWE', 'nullptr', 1)
        with self.assertRaisesRegex(ValueError, 'Original bouncing-arrow draw calls changed'):
            game_over_host.transform_arrows(ROOT, changed)


if __name__ == '__main__':
    unittest.main()
