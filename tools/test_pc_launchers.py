"""Regression checks for locally generated game launchers."""
import tempfile
import unittest
import json
import os
import subprocess
from pathlib import Path

from assemble_pc_build import write_launchers


class LauncherTests(unittest.TestCase):
    @unittest.skipUnless(os.name == "nt", "Windows launcher integration")
    def test_cmd_launchers_forward_paths_and_audio(self):
        with tempfile.TemporaryDirectory(prefix="launcher integration ") as directory:
            root = Path(directory)
            write_launchers(root, root / "default.nds")
            # Exercise the real command files with a harmless helper in place
            # of the game, so this check needs no ROM or game installation.
            (root / "launch-game.ps1").write_text(
                'param([string]$RomPath, [switch]$Audio)\n'
                '$value = @{ path = $RomPath; audio = [bool]$Audio } | ConvertTo-Json\n'
                '[IO.File]::WriteAllText($env:LAUNCHER_TEST_RESULT, $value)\n',
                encoding="utf-8-sig")
            result = root / "result.json"
            env = dict(os.environ, LAUNCHER_TEST_RESULT=str(result))
            rom = root / "日本語 game.nds"
            for name, supplied, audio in (("Play.cmd", False, False),
                                          ("PlayWithAudio.cmd", True, True)):
                command = [str(root / name)] + ([str(rom)] if supplied else [])
                subprocess.run(command, env=env, check=True, capture_output=True)
                data = json.loads(result.read_text(encoding="utf-8-sig"))
                self.assertEqual(data["path"] or "", str(rom) if supplied else "")
                self.assertEqual(data["audio"], audio)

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
