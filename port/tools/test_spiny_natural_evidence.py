"""Regression checks for the input-only Lakitu/Spiny evidence verifier."""
import tempfile
import unittest
from pathlib import Path

from check_spiny_replay import check_natural


class NaturalSpinyEvidenceTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.case = Path(self.temp.name)
        self.log = "\n".join([
            "[carpet reboard] landed-platform tick=100",
            "[native Lakitu throw] uid=8",
            "[native Spiny state] uid=9 state=0",
            "[natural Spiny punch] tick=110 uid=9 distance=160",
            "[native player transition] tick=111 old=St_Walk_Main new=St_PunchKick_Main",
            "[native Spiny state] uid=9 state=2",
            "[native Spiny state] uid=9 state=1",
            "[native audio] submission output_muted=1 nonzero_samples=0",
        ])

    def verify(self, log):
        (self.case / "run.log").write_text(log)
        check_natural(self.case)

    def test_native_throw_and_target_recovery(self):
        self.verify(self.log)

    def test_rejects_missing_throw(self):
        with self.assertRaisesRegex(AssertionError, "no native Lakitu throw"):
            self.verify(self.log.replace("[native Lakitu throw] uid=8", ""))

    def test_rejects_other_spiny_spawn(self):
        with self.assertRaisesRegex(AssertionError, "target Spiny"):
            self.verify(self.log.replace("uid=9 state=0", "uid=10 state=0"))

    def test_rejects_staged_attack(self):
        with self.assertRaisesRegex(AssertionError, "staged encounter"):
            self.verify(self.log + "\n[spiny attack QA]")


if __name__ == "__main__":
    unittest.main()
