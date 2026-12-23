import tempfile
import unittest
from pathlib import Path

from check_batta_motion import verify


class BattaMotionCheckerTests(unittest.TestCase):
    def test_requires_rise_fall_and_contact_for_same_actor(self):
        with tempfile.TemporaryDirectory() as folder:
            case = Path(folder)
            (case / "exit-code.txt").write_text("0")
            base = ("[native audio] submission output_muted=1 nonzero_samples=0\n"
                    "[batta fixture] uid=4\n[batta init] uid=4\n[batta state] uid=4 state=0\n"
                    "[batta motion] uid=4 y=10 speed=3 hit=0\n"
                    "[batta motion] uid=4 y=15 speed=1 hit=0\n"
                    "[batta motion] uid=4 y=12 speed=-3 hit=0\n")
            (case / "run.log").write_text(base + "[batta motion] uid=4 y=10 speed=-4 hit=32\n")
            self.assertEqual(verify(case)["uid"], 4)
            (case / "run.log").write_text(base + "[batta motion] uid=5 y=10 speed=-4 hit=32\n")
            with self.assertRaises(ValueError):
                verify(case)


if __name__ == "__main__":
    unittest.main()
