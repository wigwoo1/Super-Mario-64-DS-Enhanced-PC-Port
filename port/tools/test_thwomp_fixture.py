import csv
from pathlib import Path
import tempfile
import unittest

from check_thwomp_fixture import verify
from test_moneybags_replay_checker import png_capture


class ThwompFixtureTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.case = Path(temp.name)
        self.states = [0,1,2,3,4,0,1,2]
        self.log = "[thwomp fixture] uid=10\n[native audio] submission output_muted=1 nonzero_samples=0"
        (self.case / "exit-code.txt").write_text("0")
        (self.case / "frame-1.png").write_bytes(png_capture())
        (self.case / "actor-render.csv").write_text(
            "actor,uid,triangles,left,top,right,bottom\n161,10,100,1,1,20,20\n")

    def check(self):
        (self.case / "run.log").write_text(self.log)
        with (self.case / "thwomp.csv").open("w", newline="") as stream:
            csv.writer(stream).writerows((i*10,10,state,0,0x200000 if state in (1,2) else 0,0)
                                         for i,state in enumerate(self.states))
        verify(self.case)

    def test_valid(self):
        self.check()

    def test_no_reactivation(self):
        self.states = self.states[:-2]
        with self.assertRaisesRegex(ValueError, "second activation"):
            self.check()

    def test_no_recovery(self):
        self.states.remove(4)
        with self.assertRaisesRegex(ValueError, "recovery"):
            self.check()

    def test_unmuted(self):
        self.log = self.log.replace("output_muted=1","output_muted=0")
        with self.assertRaisesRegex(ValueError, "muted"):
            self.check()

    def test_no_render(self):
        (self.case / "actor-render.csv").write_text("actor,uid,triangles,left,top,right,bottom\n")
        with self.assertRaisesRegex(ValueError, "render"):
            self.check()


if __name__ == "__main__":
    unittest.main()
