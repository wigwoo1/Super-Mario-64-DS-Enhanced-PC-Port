import tempfile
import unittest
from pathlib import Path

from check_hs_billboard_replay import FILES, verify
from test_moneybags_replay_checker import png_capture


class BillboardCheckerTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.case = Path(temp.name)
        self.lines = []
        for variant, file_id in enumerate(FILES):
            actor = 302 + variant
            self.lines.extend([
                f"[hs billboard init] id={actor} variant={variant} file={file_id}",
                f"[hs billboard fixture] id={actor} uid={100 + variant}",
                f"[hs billboard render] id={actor} variant={variant}",
            ])
        self.lines.append("[native audio] submission output_muted=1 nonzero_samples=0")
        (self.case / "exit-code.txt").write_text("0", encoding="utf-8")
        (self.case / "frame-1.png").write_bytes(png_capture())

    def check(self):
        (self.case / "run.log").write_text("\n".join(self.lines), encoding="utf-8")
        verify(self.case)

    def test_valid(self):
        self.check()

    def test_wrong_model(self):
        self.lines[0] = self.lines[0].replace("1565", "1564")
        with self.assertRaisesRegex(ValueError, "model selection"):
            self.check()

    def test_missing_render(self):
        del self.lines[2]
        with self.assertRaisesRegex(ValueError, "missing"):
            self.check()

    def test_unmuted(self):
        self.lines[-1] = self.lines[-1].replace("output_muted=1", "output_muted=0")
        with self.assertRaisesRegex(ValueError, "muted"):
            self.check()

    def test_bad_capture(self):
        (self.case / "frame-1.png").write_bytes(b"invalid")
        with self.assertRaisesRegex(ValueError, "screenshot"):
            self.check()


if __name__ == "__main__":
    unittest.main()
