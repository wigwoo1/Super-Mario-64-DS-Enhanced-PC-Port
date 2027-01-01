import csv
import hashlib
import json
import tempfile
import unittest
from pathlib import Path

from check_moneybags_character_replay import verify


class CharacterReplayTests(unittest.TestCase):
    def fixture(self, root, missing_coin=False, character="0"):
        executable = b"fixture executable"
        (root / "sm64ds_pc.exe").write_bytes(executable)
        (root / "test-config.json").write_text(json.dumps({
            "expected_level": 19, "menu_mission": 6, "moneybags_combat": True,
            "development_menu": False, "mission_select_override": False,
            "exe_sha256": hashlib.sha256(executable).hexdigest(),
            "lifecycle_course_level": 19}), encoding="utf-8")
        (root / "exit-code.txt").write_text("0")
        (root / "run.log").write_text(
            "reset after course re-entry\n[native mission selection] confirmed mission=6 level=19\n"
            "exit-request tick=11 level=19\ncastle-return tick=12 level=2\n"
            "original-course-reentry tick=14 level=19\n"
            "[native audio] shutdown errors=0\n[native audio] submission output_muted=1 nonzero_samples=0")

        def write(name, fields, rows):
            with (root / name).open("w", newline="", encoding="utf-8") as f:
                out = csv.DictWriter(f, fieldnames=fields)
                out.writeheader()
                out.writerows(rows)

        spawn = dict(x="1", y="2", z="3", state="0", phase="0", amount="1", timer="0")
        write("moneybags.csv", ["event", "uid", "tick", *spawn],
              [dict(event=event, uid=str(uid), tick=str(tick), **spawn)
               for event, uid, tick in (("spawn", 1, 5), ("coins", 1, 10),
                                       ("spawn", 2, 15), ("coins", 2, 20))])
        write("state.csv", ["tick", "level", "player_character", "player_state", "player_no_control", "player_disabled"],
              [dict(tick=str(t), level="19", player_character=character, player_state="St_Wait_Main",
                    player_no_control="0", player_disabled="0") for t in (10, 20)])
        seed = root / "seed"
        seed.mkdir(exist_ok=True)
        (root / "saves").mkdir(exist_ok=True)
        for name in ("slot1.sav", "slot1.sav.bak", "minigames.sav", "minigames.sav.bak"):
            (seed / name).write_bytes(b"fixture save")
            (root / "saves" / name).write_bytes(b"fixture save")
        config_path = root / "test-config.json"
        config = json.loads(config_path.read_text(encoding="utf-8"))
        config["save_seed"] = str(seed)
        config_path.write_text(json.dumps(config), encoding="utf-8")
        write("rewards.csv", ["tick", "kind", "param", "id", "alive", "coin_timer", "course_coins", "x", "y", "z"],
            [dict(tick=str(t + stage), kind="288", param="2", id=str(t * 10 + i),
                    x="1", y="2", z="3",
                    alive="1" if stage == 1 else "2", coin_timer="0", course_coins=str(i))
               for t in (10, 20) for i in range(1, 5 if missing_coin else 6)
               for stage in (1, 2)])

    def test_accepts_two_complete_visits(self):
        with tempfile.TemporaryDirectory() as d:
            self.fixture(Path(d))
            verify(Path(d))

    def test_reward_counters_allow_other_coins_but_must_advance(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            self.fixture(root)
            path = root / "rewards.csv"
            with path.open(newline="", encoding="utf-8") as f:
                reader = csv.DictReader(f)
                fields, rows = reader.fieldnames, list(reader)
            for row in rows:
                row["course_coins"] = str(int(row["course_coins"]) + 7)
            with path.open("w", newline="", encoding="utf-8") as f:
                writer = csv.DictWriter(f, fieldnames=fields)
                writer.writeheader()
                writer.writerows(rows)
            verify(root)
            for row in rows:
                row["course_coins"] = "8"
            with path.open("w", newline="", encoding="utf-8") as f:
                writer = csv.DictWriter(f, fieldnames=fields)
                writer.writeheader()
                writer.writerows(rows)
            with self.assertRaises(ValueError):
                verify(root)

    def test_rejects_missing_coin_or_wrong_character(self):
        for options in ({"missing_coin": True}, {"character": "3"}):
            with self.subTest(**options), tempfile.TemporaryDirectory() as d:
                self.fixture(Path(d), **options)
                with self.assertRaises(ValueError):
                    verify(Path(d))

    def test_rejects_coins_from_another_location(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            self.fixture(root)
            path = root / "rewards.csv"
            with path.open(newline="", encoding="utf-8") as f:
                reader = csv.DictReader(f)
                fields, rows = reader.fieldnames, list(reader)
            rows[0]["x"] = "999"
            with path.open("w", newline="", encoding="utf-8") as f:
                writer = csv.DictWriter(f, fieldnames=fields)
                writer.writeheader()
                writer.writerows(rows)
            with self.assertRaisesRegex(ValueError, "five native coin actors"):
                verify(root)

    def test_rejects_changed_executable_and_audio_errors(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            self.fixture(root)
            (root / "sm64ds_pc.exe").write_bytes(b"changed")
            with self.assertRaisesRegex(ValueError, "recorded build"):
                verify(root)
            self.fixture(root)
            log = root / "run.log"
            log.write_text(log.read_text().replace("errors=0", "errors=1"))
            with self.assertRaisesRegex(ValueError, "audio shutdown"):
                verify(root)

    def test_rejects_mission_override_and_egg_input(self):
        for extra in ("[native mission test override]", "press-egg-attack"):
            with self.subTest(extra=extra), tempfile.TemporaryDirectory() as d:
                root = Path(d)
                self.fixture(root)
                log = root / "run.log"
                log.write_text(log.read_text() + extra)
                with self.assertRaises(ValueError):
                    verify(root)


if __name__ == "__main__":
    unittest.main()

