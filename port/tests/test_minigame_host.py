import pathlib
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'port/tools'))
import minigame_host
import minigame_data
import snowball_host
from check_minigame_native_data import check_cup_resource_handles


class MinigameHostTests(unittest.TestCase):
    def test_cup_resource_handle_catalog(self):
        # Exercise the verifier against a temporary, synthetic catalog.
        import csv
        import re
        source = (ROOT / 'src/actors/unit020bfec0.cpp').read_text()
        constructor = re.search(
            r'int func_ov006_020c33dc\(char \*t\)\s*\{(.*?)\n\}', source, re.S)[1]
        calls = re.findall(
            r'(func_02017acc|_ZN13SharedFilePtr9ConstructEj|SharedFilePtr_Construct_TexSeq)'
            r'\(t \+ (0x[\da-f]+), (0x[\da-f]+)\)', constructor)
        with tempfile.TemporaryDirectory(dir=ROOT / 'build') as directory:
            root = pathlib.Path(directory)
            (root / 'src/actors').mkdir(parents=True)
            (root / 'build/assets').mkdir(parents=True)
            (root / 'src/actors/unit020bfec0.cpp').write_text(
                'int func_ov006_020c33dc(char *t) {' + constructor + '\n}')
            rows = []
            for name, offset, handle in calls:
                offset = int(offset, 16)
                kind = ('model' if name == 'func_02017acc' else
                        'texture-sequence' if name == 'SharedFilePtr_Construct_TexSeq'
                        else 'animation')
                stem = ('model' if kind == 'model' else
                        f'pair{(offset - (0x140 if kind == "texture-sequence" else 0x100)) // 8}')
                rows.append({'handle': int(handle, 16), 'kind': kind, 'path': stem + '.bin'})
            catalog = root / 'build/assets/handles.tsv'
            def write_catalog():
                with catalog.open('w', newline='') as stream:
                    writer = csv.DictWriter(stream, fieldnames=['handle', 'kind', 'path'], delimiter='\t')
                    writer.writeheader()
                    writer.writerows(rows)
            write_catalog()
            self.assertEqual(check_cup_resource_handles(root), 18)
            rows[0]['kind'] = 'animation'
            write_catalog()
            with self.assertRaisesRegex(ValueError, 'does not resolve to model'):
                check_cup_resource_handles(root)
            rows[0]['kind'] = 'model'
            rows[-1]['path'] = 'wrong.bin'
            write_catalog()
            with self.assertRaisesRegex(ValueError, 'pairs do not match'):
                check_cup_resource_handles(root)

    def test_snowball_host_adapts_model_and_callbacks(self):
        source = (ROOT / 'src/actors/dScMgSnowball_c.cpp').read_text()
        native = snowball_host.transform(source)
        self.assertIn('pc_fs_load_path_decoded((const char *)&data_ov006_021400fc)', native)
        self.assertIn('this->Virtual8C()', native)
        self.assertIn('self->mModel.Render((const Vector3 *)vecArr)', native)
        self.assertIn('::new (t) dScMgSnowball_c', native)
        self.assertNotIn('((InitObject *)c)->query()', native)

    def test_snowball_tile_table_is_complete(self):
        # The scene indexes four halfwords per tile, including decoration 0x20.
        start = 0x0212f3bc
        region = minigame_data.region(6, start)
        self.assertIsNotNone(region)
        self.assertGreaterEqual(region[2], start + 0x21 * 8)
        self.assertEqual(region, minigame_data.region(6, start + 0x21 * 8 - 1))

    def test_shared_controller_frame_covers_original_menu_handlers(self):
        native=minigame_host.transform((ROOT/'src/minigames/d_s_mg_base.cpp').read_text())
        self.assertEqual(native.count('pc_touch_menu::Frame pc_controller_frame(this);'),1)
        self.assertIn('flags = data_020a0e5a[mode * 2] & ~pc_controller_frame.consumed_keys();',native)
        self.assertIn('pc_touch_menu::reset();',native)
        # Keep native transitions and touch processing rather than calling
        # retry/return callbacks directly from the controller adapter.
        self.assertIn('func_ov004_020aeb24((char *)this);',native)
        self.assertIn('if (func_ov004_020b0b1c(2)',minigame_host.transform((ROOT/'src/actors/dMgState_c.cpp').read_text()))

    def test_rec_room_controller_frame_is_scoped_and_idempotent(self):
        original=(ROOT/'src/actors/dScMiniGm_c.cpp').read_text()
        native=minigame_host.transform(original)
        self.assertEqual(native.count('pc_touch_menu::Frame pc_controller_frame(this);'),1)
        self.assertIn('pc_touch_menu::reset();',native)
        self.assertIn('~0x3f3',native)
        self.assertIn('func_ov005_020c0378();',native)
        self.assertEqual(native,minigame_host.transform(native))

    def test_original_callback_inventory(self):
        records = minigame_host.descriptors(ROOT)
        self.assertEqual(len(records), 382)
        self.assertEqual(records['data_ov004_020bc96c'], ('dMgState_c', 'func_ov004_020b853c', False))
        self.assertEqual(records['data_ov006_0213cdd4'], ('dScMgLuigi_c', 'StateSetup', False))
        self.assertEqual(records['data_ov006_0213cd8c'], ('dScMgLuigi_c', 'MovePictureSway', True))
        self.assertEqual(sum(map(len, minigame_host.tables(ROOT).values())), 313)

    def test_real_dispatchers_and_idempotence(self):
        for source in ('src/actors/dMgState_c.cpp', 'src/actors/dScMgLuigi_c.cpp', 'src/minigames/d_s_mg_base.cpp'):
            native = minigame_host.transform((ROOT / source).read_text())
            self.assertEqual(native, minigame_host.transform(native))
            self.assertNotIn('this->*', native)
            self.assertNotIn('data_0209f5bc->m_', native)
            self.assertNotIn('data_ov004_020beb68->f26()', native)
            self.assertNotIn('sl->f68()', native)
            self.assertNotIn('g->m()', native)
            self.assertNotIn('((Obj*)c)->v28()', native)
            self.assertNotIn('extern int func_ov004_020b8f78(', native)
        # A call to the base method in another scene must not trigger its transform.
        other = 'int Other::BeforeBehavior() { return dScMgBase_c::BeforeBehavior(); }'
        self.assertEqual(minigame_host.transform(other), other)
        entry = (ROOT/'src/_ZN10dScEntry_c6RenderEv.cpp').read_text()
        self.assertEqual(minigame_host.transform(entry), entry)
        effects = minigame_host.transform((ROOT/'src/actors/unit020b2c84.cpp').read_text())
        self.assertNotIn('->*', effects)
        self.assertNotIn('static EntryTable data_ov004_020bc6e8', effects)

    def test_pause_extents(self):
        extents=minigame_host.pause_extents(ROOT)
        self.assertEqual(len(extents),17)
        self.assertEqual(extents[0x020bfe9c],(60,16))
        self.assertEqual(extents[0x020bfeb4],(32,16))
        original=(ROOT/'src/actors/dMgPsOpt_c.cpp').read_text()
        native=minigame_host.transform(original)
        self.assertIn('pc_minigame_init_pause_extents();',native)
        self.assertEqual(native,minigame_host.transform(native))

    def test_wanted_settings_consumes_input_before_retail_resume(self):
        native=minigame_host.transform((ROOT/'src/minigames/d_s_mg_base.cpp').read_text())
        behavior=native.split('int dScMgBase_c::BeforeBehavior()\n{',1)[1]
        self.assertLess(behavior.index('pc_wanted_settings_update(this)'),
                        behavior.index('flags = data_020a0e5a'))
        self.assertIn('if (!pc_wanted_settings_open(c)) func_ov004_020b9220(c + 0xf4);',native)
        self.assertIn('pc_wanted_settings_reset();',native)
        self.assertEqual(native,minigame_host.transform(native))

    def test_smartball_hitwing_native_vector(self):
        original=(ROOT/'src/actors/dScMgSmartball_c.cpp').read_text()
        native=minigame_host.transform(original)
        self.assertIn('int v[2] = {src[0], src[1]};',native)
        self.assertIn('::new (storage) dScMgSmartball_c',native)
        self.assertIn('::new (static_cast<void *>(c)) cMgSmartball_ball_c;',native)
        self.assertEqual(native.count('->RestoreInitial();'), 11)
        self.assertEqual(native.count('->SaveSnapshot();'), 11)
        self.assertNotIn('(**(VFunc**)o)(o);', native)
        self.assertIn('[native Smart Ball spring] touch position=%d', native)
        self.assertIn('[native Smart Ball spring] release position=%d', native)
        self.assertIn('[native Smart Ball score] value=%d kind=%d effect=%d', native)
        self.assertIn('[native Smart Ball serve]', native)
        self.assertNotRegex(native, r'\*[^\n]* = \(int\)&_ZTV\d+cMgSmartball_')
        self.assertIn('LoadCompressedFileAt(0x5b, _ZN3G2S12GetBG1ScrPtrEv());\n    return 0;',native)
        self.assertEqual(native,minigame_host.transform(native))
        with self.assertRaises(ValueError):
            minigame_host.transform(original.replace('  struct V2 v;', '  struct Changed v;'))

    def test_cup_draw_trace_is_opt_in(self):
        original=(ROOT/'src/actors/dScMgCup_c.cpp').read_text()
        native=minigame_host.transform(original)
        self.assertIn('std::getenv("CODEX_CUP_DRAW_TRACE")',native)
        self.assertIn('[native Cup draw] calls=%u state=%d',native)
        self.assertEqual(native,minigame_host.transform(native))

    def test_native_tables_generated(self):
        with tempfile.TemporaryDirectory(dir=ROOT / 'build') as directory:
            path = pathlib.Path(minigame_host.write_sources(ROOT, pathlib.Path(directory))[0])
            text = path.read_text()
            self.assertIn('PcMinigameCallback<> data_ov006_02142234[]', text)
            self.assertIn('{pc_mg_dScMgLuigi_c_StateSetup, 0}', text)
            self.assertNotIn('0x020f', text)

    def test_frame_dispatch_and_file_loader(self):
        for name,slot in [('02019390',0),('02019404',1),('02019144',2),('02019100',3)]:
            original=(ROOT/f'src/unnamed/arm9/0201/func_{name}.c').read_text()
            native=minigame_host.transform(original)
            self.assertIn('pc_minigame_graph_dispatch(',native)
            self.assertIn(','+str(slot)+',&',native)
            self.assertEqual(native,minigame_host.transform(native))
        loader=minigame_host.transform((ROOT/'src/unnamed/arm9/0201/func_020182bc.c').read_text())
        self.assertIn('return pc_fs_load_path(path);',loader)

    def test_resource_storage_and_relocations(self):
        labels, relocations = minigame_data.inventory(ROOT)
        self.assertEqual(len(labels), 2292)
        self.assertEqual(len(relocations), 1546)
        self.assertIn('data_ov006_02142c40', labels)
        self.assertIn('data_ov006_0213ef8c', labels)
        self.assertNotIn('data_ov006_0213eef8', labels)  # ARM vtable header.
        self.assertEqual(len(minigame_data.function_targets(ROOT)), 120)
        self.assertEqual(labels['data_ov006_0213ce70'], (6, 0x0213ce70))
        self.assertNotIn('data_ov006_0213cf10', labels)  # ROM vtable is never hosted.
        self.assertNotIn('data_ov004_020beb74', labels)  # Real C++ callback object.
        self.assertFalse(set(labels) & minigame_host.owned_names(ROOT))


if __name__ == '__main__': unittest.main()
