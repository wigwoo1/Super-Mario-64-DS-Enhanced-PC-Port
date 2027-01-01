"""Regression tests for the Moneybags replay evidence checker."""
import contextlib
import csv
import io
import hashlib
import json
import struct
import tempfile
import unittest
import zlib
from pathlib import Path

import check_moneybags_yoshi_replay as checker


def png_capture():
    def chunk(kind, payload):
        return (struct.pack(">I", len(payload)) + kind + payload
                + struct.pack(">I", zlib.crc32(kind + payload) & 0xffffffff))
    return (b"\x89PNG\r\n\x1a\n"
            + chunk(b"IHDR", struct.pack(">IIBBBBB", 1, 1, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(b"\x00\xff\x00\x00"))
            + chunk(b"IEND", b""))


def bmp_capture():
    return (struct.pack("<2sIHHI", b"BM", 58, 0, 0, 54)
            + struct.pack("<IiiHHIIiiII", 40, 1, 1, 1, 24, 0, 4, 0, 0, 0, 0)
            + b"\x00\x00\xff\x00")


def write_csv(path, rows):
    with path.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=rows[0].keys())
        writer.writeheader()
        writer.writerows(rows)


class MoneybagsEvidenceTests(unittest.TestCase):
    def test_seed_save_changes_are_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            seed, saves = root / "seed", root / "saves"
            seed.mkdir()
            saves.mkdir()
            for name in ("slot1.sav", "slot1.sav.bak", "minigames.sav", "minigames.sav.bak"):
                (seed / name).write_bytes(b"original")
                (saves / name).write_bytes(b"original")
            config = {"save_seed": str(seed)}
            checker.verify_seed_saves(root, config)
            (saves / "slot1.sav").write_bytes(b"changed")
            with self.assertRaisesRegex(ValueError, "changed isolated save"):
                checker.verify_seed_saves(root, config)

    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.case = Path(self.temp.name)
        self.config = dict(expected_level=19, menu_mission=6, moneybags_combat=True,
                           development_menu=False, mission_select_override=False,
                           lifecycle_course_level=19, lifecycle_reentry_route="route",
                           capture_ticks="90")
        self.executable = b"test executable"
        self.config["exe_sha256"] = hashlib.sha256(self.executable).hexdigest()
        self.states = []
        for tick in range(1, 101):
            level = ("0" if tick == 1 else "1" if tick == 2 else
                     "2" if tick in (3,) else "5" if tick == 4 else
                     "19" if tick < 15 or tick >= 35 else "2" if tick < 25 else "5")
            self.states.append(dict(tick=str(tick), level=level, player_character="3",
                                    script_active="0", player_disabled="0", player_no_control="0",
                                    player_airborne="0", pause_active="0", player_state="St_Wait_Main",
                                    player_x="0", player_z="0"))
        self.actors = [dict(tick="45", kind="9", param="336", payload="21", payout_bits="1",
                            id="50", x="100", y="200", z="300", course_coins="0",
                            alive="1", coin_grounded="0", coin_timer="0")]
        for i in range(1, 6):
            coin = dict(tick="45", kind="288", param="2", payload="0", payout_bits="0",
                        id=str(50+i), x="100", y="210", z="300", course_coins="0",
                        alive="1", coin_grounded="0", coin_timer="0")
            self.actors.append(coin)
            self.actors.append(dict(coin, tick=str(45+i), course_coins=str(i),
                                    alive="2", coin_grounded="1"))
        self.actors.append(dict(self.actors[0], tick="70", id="99", course_coins="5", payout_bits="0"))
        self.log = ("[native mission context] menu_level=19 save_course=9 collected_stars=5 visible_plates=6\n"
                    "[native course route] reached waypoint=19 level=5 target=-850,1175,-2600 tick=10\n"
                    "[native course route] reached waypoint=20 level=5 target=-975,1175,-2600 tick=16\n"
                    "[native course route] reached waypoint=17 level=5 target=-850,1175,-2600 tick=25\n"
                    "[native course route] reached waypoint=18 level=5 target=-975,1175,-2600 tick=69\n"
                    "[native mission selection] confirmed mission=6 level=19\n"
                    "reset after course re-entry tick=35\npress-egg-attack\nrelease-egg-attack\n"
                    "[native audio] shutdown rendered=100 errors=0\n"
                    "[native audio] submission output_muted=1 nonzero_samples=0\n")
        common = dict(event="egg", x="100", y="200", z="300", state="6",
                      phase="1", amount="31", timer="0")
        self.swallows = [dict(common, event="spawn", tick="1", uid="1"),
                         dict(common, tick="10", uid="1"),
                         dict(common, event="spawn", tick="35", uid="2"),
                         dict(common, tick="40", uid="2")]
        self.save()

    def save(self):
        (self.case / "sm64ds_pc.exe").write_bytes(self.executable)
        (self.case / "test-config.json").write_text(json.dumps(self.config), encoding="utf-8")
        (self.case / "exit-code.txt").write_text("0", encoding="utf-8")
        (self.case / "run.log").write_text(self.log, encoding="utf-8")
        (self.case / "frame-90.bmp").write_bytes(bmp_capture())
        write_csv(self.case / "moneybags.csv", self.swallows)
        write_csv(self.case / "state.csv", self.states)
        write_csv(self.case / "rewards.csv", self.actors)

    def verify(self):
        self.save()
        with contextlib.redirect_stdout(io.StringIO()):
            checker.verify(self.case)

    def test_valid(self):
        self.verify()

    def test_circling_corner_rejected(self):
        self.log = self.log.replace("tick=16\n", "tick=3890\n")
        with self.assertRaisesRegex(ValueError, "may be circling"):
            self.verify()

    def test_missing_corner_marker_rejected(self):
        self.log = self.log.replace("target=-975,1175,-2600 tick=16", "target=0 tick=16")
        with self.assertRaisesRegex(ValueError, "corner markers"):
            self.verify()

    def test_disabled_explicit_payout(self):
        self.config["moneybags_payout"] = False
        with self.assertRaisesRegex(ValueError, "payout replay was not enabled"):
            self.verify()

    def test_development_entry_rejected(self):
        self.config["development_menu"] = True
        with self.assertRaisesRegex(ValueError, "castle entry was bypassed"):
            self.verify()

    def test_mission_override_rejected(self):
        self.log += "[native mission test override] selected=6 level=19\n"
        with self.assertRaisesRegex(ValueError, "mission selection was not confirmed"):
            self.verify()

    def test_missing_castle_approach_rejected(self):
        self.states[2]["level"] = "19"
        with self.assertRaisesRegex(ValueError, "first entry did not traverse"):
            self.verify()

    def test_wrong_executable(self):
        self.config["exe_sha256"] = "0" * 64
        with self.assertRaisesRegex(ValueError, "build hash"):
            self.verify()

    def test_audio_errors(self):
        self.log = self.log.replace("errors=0", "errors=1")
        with self.assertRaisesRegex(ValueError, "zero errors"):
            self.verify()

    def test_unrelated_coin_allowed(self):
        self.actors.append(dict(self.actors[1], id="999", x="999"))
        self.actors.append(dict(self.actors[-1], tick="80", course_coins="6"))
        self.verify()

    def test_counter_regression_after_reward(self):
        self.actors.append(dict(self.actors[-1], tick="80", course_coins="4"))
        with self.assertRaisesRegex(ValueError, "fell below"):
            self.verify()

    def test_lossless_png_capture_without_bitmap(self):
        self.save()
        (self.case / "frame-90.bmp").unlink()
        (self.case / "frame-90.png").write_bytes(png_capture())
        with contextlib.redirect_stdout(io.StringIO()):
            checker.verify(self.case)

    def test_corrupt_capture(self):
        self.save()
        (self.case / "frame-90.png").write_bytes(png_capture()[:-1])
        with self.assertRaisesRegex(ValueError, "no captured screenshot"):
            checker.verify(self.case)

    def test_missing_capture(self):
        self.save()
        (self.case / "frame-90.bmp").unlink()
        with self.assertRaisesRegex(ValueError, "no captured screenshot"):
            checker.verify(self.case)

    def test_missing_castle(self):
        self.states[24]["level"] = "19"
        with self.assertRaisesRegex(ValueError, "castle grounds"):
            self.verify()

    def test_wrong_character(self):
        self.states[39]["player_character"] = "0"
        with self.assertRaisesRegex(ValueError, "Yoshi"):
            self.verify()

    def test_changed_reset_state(self):
        self.swallows[3]["amount"] = "0"
        with self.assertRaisesRegex(ValueError, "differed at swallow in amount"):
            self.verify()

    def test_changed_reset_position(self):
        self.swallows[3]["x"] = "101"
        with self.assertRaisesRegex(ValueError, "differed at swallow in x"):
            self.verify()

    def test_missing_native_spawn(self):
        del self.swallows[2]
        with self.assertRaisesRegex(ValueError, "initialization"):
            self.verify()

    def test_changed_native_spawn(self):
        self.swallows[2]["y"] = "201"
        with self.assertRaisesRegex(ValueError, "initial y"):
            self.verify()

    def test_displaced_coin(self):
        self.actors[1]["x"] = "101"
        with self.assertRaisesRegex(ValueError, "expected five reward coin actors"):
            self.verify()

    def test_unmuted(self):
        self.log = self.log.replace("output_muted=1", "output_muted=0")
        with self.assertRaisesRegex(ValueError, "muted"):
            self.verify()

    def test_lost_control(self):
        self.states[80]["player_no_control"] = "1"
        with self.assertRaisesRegex(ValueError, "controllable"):
            self.verify()


if __name__ == "__main__":
    unittest.main()
