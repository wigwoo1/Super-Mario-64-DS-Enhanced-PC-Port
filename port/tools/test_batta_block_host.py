import re
import unittest
from pathlib import Path

import batta_block_host
import hostgen

ROOT = Path(__file__).resolve().parents[2]


class BattaBlockHostTests(unittest.TestCase):
    def test_original_state_pairs_and_typed_dispatch(self):
        source = (ROOT / "src/actors/daBttBk_c.cpp").read_text(encoding="utf-8")
        table = source.split("daBttBk_StateRow data_ov080_0212847c[3] = {", 1)[1].split("};", 1)[0]
        names = re.findall(r"&daBttBk_c::(func_\w+)", table)
        self.assertEqual(names, [name for pair in batta_block_host.STATES for name in pair])
        transformed, _ = hostgen.transform(source.split("\n", 1)[1])
        transformed = batta_block_host.transform(transformed)
        self.assertIn("((daBttBk_StateRow *)mStateRow)->update(this)", transformed)
        self.assertIn("((daBttBk_StateRow *)mStateRow)->enter(this)", transformed)
        self.assertIn("&data_ov080_0212847c[i]", transformed)
        for name in names:
            self.assertIn(f"return self->{name}();", transformed)

    def test_native_profile_registered(self):
        source = (ROOT / "port/hal/actor_vtables.cpp").read_text(encoding="utf-8")
        self.assertIn("data_020a4bb8_storage[193] = &pc_batta_block_profile", source)
        self.assertRegex(source, r"daBttBk_c_classInit,193,123,0x8283,0x32000,0x5a000,0x1000000,0x1000000")


if __name__ == "__main__":
    unittest.main()
