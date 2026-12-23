import pathlib
import sys
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "port/tools"))
from chomp_host import unchained_inventory


class UnchainedChompProfileTest(unittest.TestCase):
    def test_original_profile_and_walking_callbacks(self):
        profile, callbacks = unchained_inventory(ROOT)
        self.assertEqual(profile, (337, 337, 0x10000002, 0x190000, 0x190000,
                                   0x1f40000, 0x1f40000))
        self.assertEqual(callbacks, ((0x02143ae0, 0), (0x02143aa4, 0)))


if __name__ == "__main__":
    unittest.main()
