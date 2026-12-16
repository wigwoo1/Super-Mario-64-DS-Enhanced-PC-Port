"""Regression checks for locally generated game launchers."""
import tempfile
import unittest
from pathlib import Path

from assemble_pc_build import write_launchers


class LauncherTests(unittest.TestCase):
    def test_private_path_stays_out_of_launchers(self):
        with tempfile.TemporaryDirectory(prefix="launcher test ") as directory:
            root = Path(directory)
            rom = root / "private rom.nds"
            write_launchers(root, rom)
            self.assertEqual((root / ".local-rom-path.txt").read_text(encoding="utf-8").strip(), str(rom))
            for name in ("Play.cmd", "PlayWithAudio.cmd"):
                script = (root / name).read_text(encoding="utf-8")
                self.assertNotIn(str(rom), script)
                self.assertIn('launch-game.ps1', script)
                self.assertIn('-RomPath "%~1"', script)
            helper = (root / "launch-game.ps1").read_text(encoding="utf-8")
            self.assertIn(".local-rom-path.txt", helper)
            self.assertIn("ReadAllText", helper)
            self.assertIn("Test-Path -LiteralPath", helper)

    def test_audio_is_explicit(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            write_launchers(root, root / "game.nds")
            self.assertNotIn(" -Audio", (root / "Play.cmd").read_text())
            self.assertIn(" -Audio", (root / "PlayWithAudio.cmd").read_text())


if __name__ == "__main__":
    unittest.main()
