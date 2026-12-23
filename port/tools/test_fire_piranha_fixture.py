import csv
from pathlib import Path
import tempfile
import unittest

from check_fire_piranha_fixture import verify
from test_moneybags_replay_checker import png_capture


class FirePiranhaFixtureTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.case = Path(temp.name)
        self.log = ("[fire piranha fixture] id=251 uid=10\n"
                    "[fire piranha fixture] id=252 uid=11\n"
                    "[fire piranha fixture] id=253 uid=12\n"
                    "[native audio] submission output_muted=1 nonzero_samples=0")
        self.rows = [(251, 10, 100, 1, 1, 20, 20), (252, 11, 100, 2, 2, 30, 30), (253, 12, 100, 3, 3, 40, 40)]
        (self.case / "exit-code.txt").write_text("0")
        (self.case / "frame-1.png").write_bytes(png_capture())

    def check(self):
        (self.case / "run.log").write_text(self.log)
        with (self.case / "actor-render.csv").open("w", newline="") as stream:
            writer = csv.writer(stream)
            writer.writerow(("actor", "uid", "triangles", "left", "top", "right", "bottom"))
            writer.writerows(self.rows)
        verify(self.case)

    def test_valid(self):
        self.check()

    def test_missing_render(self):
        self.rows.pop()
        with self.assertRaisesRegex(ValueError, "render"):
            self.check()

    def test_wrong_uid(self):
        self.rows[0] = (251, 99, 100, 1, 1, 20, 20)
        with self.assertRaisesRegex(ValueError, "render"):
            self.check()

    def test_unmuted(self):
        self.log = self.log.replace("output_muted=1", "output_muted=0")
        with self.assertRaisesRegex(ValueError, "muted"):
            self.check()

    def test_offscreen(self):
        self.rows[0] = (251, 10, 100, 300, 1, 320, 20)
        with self.assertRaisesRegex(ValueError, "render"):
            self.check()


if __name__ == "__main__":
    unittest.main()
