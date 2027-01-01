import pathlib
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'port/tools'))
import mg_sound_host


class BoomBoxHostTests(unittest.TestCase):
    def test_callback_records(self):
        tables = mg_sound_host.callbacks(ROOT)
        self.assertEqual(len(tables), 15)
        self.assertEqual(sum(map(len, tables.values())), 57)
        self.assertEqual(len(tables['data_ov006_02142e20']), 13)
        self.assertTrue(any(not indexed for rows in tables.values()
                            for _, indexed in rows))

    def test_native_dispatch(self):
        source = (ROOT / 'src/actors/dScMgSound_c.cpp').read_text()
        native = mg_sound_host.transform(source)
        self.assertNotIn('this->*data_ov006_', native)
        self.assertIn('static_assert(sizeof(dScMgSound_c) == 0x562c', native)
        self.assertIn('data_ov006_02142df8[idx].pmf(this, i)', native)
        self.assertIn('[native Boom Box best] loaded=%d', native)
        self.assertIn('func_ov004_020adc1c()', native)
        with tempfile.TemporaryDirectory() as folder:
            output = pathlib.Path(mg_sound_host.write_sources(ROOT, pathlib.Path(folder))[0])
            generated = output.read_text()
            self.assertIn('static_cast<dScMgSound_c *>(p)', generated)
            self.assertIn('data_ov006_02142e20[]', generated)
            self.assertIn('data_ov006_0213f6f0[] = {pop_sprite_0', generated)


if __name__ == '__main__':
    unittest.main()
