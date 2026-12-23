import csv
import tempfile
import unittest
from pathlib import Path
from check_grindel_fixture import verify
from test_moneybags_replay_checker import png_capture


class GrindelFixtureTests(unittest.TestCase):
    def setUp(self):
        temp=tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.case=Path(temp.name)
        self.states=[6,5,6,5,6,5,6,5,6,7,6,5,6]
        self.log="[grindel fixture] uid=10\n[native audio] submission output_muted=1 nonzero_samples=0"
        (self.case/"exit-code.txt").write_text("0")
        (self.case/"frame-1.png").write_bytes(png_capture())
        (self.case/"actor-render.csv").write_text("actor,uid,triangles,left,top,right,bottom\n162,10,14,1,1,20,20\n")

    def check(self):
        (self.case/"run.log").write_text(self.log)
        with (self.case/"grindel.csv").open("w",newline="") as stream:
            csv.writer(stream).writerows((i*10,10,state,min(i,18-i),0,0) for i,state in enumerate(self.states))
        verify(self.case)

    def test_valid(self):
        self.check()

    def test_missing_turn(self):
        self.states.remove(7)
        with self.assertRaisesRegex(ValueError,"turn"):
            self.check()

    def test_unmuted(self):
        self.log=self.log.replace("output_muted=1","output_muted=0")
        with self.assertRaisesRegex(ValueError,"muted"):
            self.check()

    def test_missing_render(self):
        (self.case/"actor-render.csv").write_text("actor,uid,triangles,left,top,right,bottom\n")
        with self.assertRaisesRegex(ValueError,"render"):
            self.check()


if __name__=="__main__":
    unittest.main()
