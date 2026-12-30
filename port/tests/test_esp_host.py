import pathlib
import sys
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'port/tools'))
import esp_host


class EspHostTests(unittest.TestCase):
    def test_original_scene_adaptation(self):
        source = (ROOT / 'src/actors/dMg3DEspAnimSet_c.cpp').read_text()
        native = esp_host.transform(source)
        self.assertIn('if (r0 && PP(c0)->b54e', native)
        self.assertIn('if (o && (*((unsigned char *)', native)
        self.assertIn('static_assert(sizeof(dScMg3DEsp_c) == 0x5558', native)
        self.assertNotIn('this->*data_ov006_02141fac', native)
        self.assertIn('data_ov006_02141fac[mPhase](this)', native)
        self.assertIn('[native 3D ESP hit]', native)
        self.assertIn('[native 3D ESP result]', native)
        self.assertIn('[native 3D ESP reward]', native)

    def test_pointer_tables_and_registration(self):
        self.assertEqual(esp_host.POINTER_TABLES, (
            (('ov006', 0x0213c818), 5, 'ov006'),
            (('ov006', 0x02133f24), 5, 'ov006')))
        profiles = (ROOT / 'port/hal/actor_vtables.cpp').read_text()
        self.assertIn('data_020a4bb8_storage[389] = &pc_esp_minigame_profile', profiles)


if __name__ == '__main__':
    unittest.main()
