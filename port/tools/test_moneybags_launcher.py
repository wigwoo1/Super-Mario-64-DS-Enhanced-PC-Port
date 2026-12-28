"""Unit checks for the installed-launcher evidence gate."""
import tempfile
import unittest
from pathlib import Path
from check_moneybags_launcher import digest, verify_install


class LauncherEvidenceTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.launcher = self.root / "Play.cmd"
        self.launcher.write_text(
            'set "SM64DS_PC_SAVE_DIRECTORY=%~dp0saves"\n'
            'set "SM64DS_PC_SETTINGS_FILE=%~dp0settings.ini"\n'
            'set "SM64DS_PC_AUDIO_MUTED=1"\n'
            '"%~dp0sm64ds_pc.exe"\n', encoding="utf-8")
        self.exe = self.root / "sm64ds_pc.exe"
        self.exe.write_bytes(b"test executable identity")
        self.replay = self.root / "replay"
        self.replay.mkdir()
        (self.replay / self.exe.name).write_bytes(self.exe.read_bytes())
        self.rom = self.root / "local-test-input"
        self.rom.write_bytes(b"test input")
        self.config = dict(launch_script=str(self.launcher), output_muted=True,
                           exe_sha256=digest(self.exe), rom=str(self.rom))

    def test_matching_install(self):
        self.assertEqual(verify_install(self.launcher, self.config, self.replay), self.exe)

    def test_changed_executable_rejected(self):
        self.exe.write_bytes(b"changed")
        with self.assertRaisesRegex(ValueError, "differs"):
            verify_install(self.launcher, self.config, self.replay)

    def test_changed_replay_executable_rejected(self):
        (self.replay / self.exe.name).write_bytes(b"other executable")
        with self.assertRaisesRegex(ValueError, "Replay executable"):
            verify_install(self.launcher, self.config, self.replay)

    def test_unmuted_replay_rejected(self):
        self.config["output_muted"] = False
        with self.assertRaisesRegex(ValueError, "muted"):
            verify_install(self.launcher, self.config, self.replay)

    def test_other_launcher_rejected(self):
        other = self.root / "Other.cmd"
        other.write_text("other", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "different launcher"):
            verify_install(other, self.config, self.replay)

    def test_missing_save_isolation_rejected(self):
        self.launcher.write_text("no save isolation", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "Missing launcher setting"):
            verify_install(self.launcher, self.config, self.replay)


if __name__ == "__main__":
    unittest.main()
