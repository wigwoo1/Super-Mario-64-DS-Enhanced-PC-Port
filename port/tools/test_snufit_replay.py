import csv
import tempfile
import unittest
from pathlib import Path

from check_snufit_replay import verify


class SnufitEvidenceTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        (self.root / "exit-code.txt").write_text("0")
        self.log = ("confirmed mission=1 level=13\n"
                    "submission output_muted=1 nonzero_samples=0\n")

    def write_rows(self, name, rows):
        with (self.root / name).open("w", newline="") as stream:
            writer = csv.DictWriter(stream, fieldnames=list(rows[0]))
            writer.writeheader()
            writer.writerows(rows)

    def test_hit_requires_owned_shot_and_yoshi_hurt(self):
        self.log += ("[native Snufit shot] owner=9 shot=20\n"
                     "[native projectile hit] tick=100 actor=233 uid=20 target=191 target_uid=4\n")
        (self.root / "run.log").write_text(self.log)
        states = [{"tick": "95", "player_character": "3", "player_state": "St_Walk_Main"},
                  {"tick": "105", "player_character": "3", "player_state": "St_Hurt_Main"}]
        self.write_rows("state.csv", states)
        verify(self.root, False)
        states[1]["player_character"] = "0"
        self.write_rows("state.csv", states)
        with self.assertRaises(ValueError):
            verify(self.root, False)
        states[1]["player_character"] = "3"
        self.write_rows("state.csv", states)
        (self.root / "run.log").write_text(self.log.replace("shot=20", "shot=21"))
        with self.assertRaises(ValueError):
            verify(self.root, False)

    def test_cycle_requires_original_reload_and_actual_drops(self):
        self.log += ("[native Snufit pilot] target tick=100 uid=9\n"
                     "[native Snufit pilot] inactive tick=110 uid=9\n"
                     "[native Snufit death] uid=9 state=0\n"
                     "[native Snufit coins] collected tick=130 uid=9 count=2\n"
                     "[native lava bridge lifecycle] exit-request tick=140\n"
                     "[native lava bridge lifecycle] castle-return tick=150\n"
                     "[native lava bridge lifecycle] original-course-reentry tick=160\n"
                     "[native Snufit pilot] reset after re-entry tick=160\n"
                     "[native Snufit pilot] target tick=170 uid=19\n"
                     "[native Snufit pilot] inactive tick=180 uid=19\n"
                     "[native Snufit death] uid=19 state=0\n"
                     "[native Snufit coins] collected tick=200 uid=19 count=2\n")
        (self.root / "run.log").write_text(self.log)
        def row(tick, uid, kind, alive="1", x="10", count="0"):
            return dict(tick=str(tick), id=str(uid), kind=str(kind), param="2",
                        x=x, z="20", alive=alive, coin_timer="0",
                        coin_grounded="1", course_coins=count)
        rows = [row(109, 9, 236), row(110, 30, 288), row(110, 31, 288),
                row(120, 30, 288, "2", count="1"), row(130, 31, 288, "2", count="2"),
                row(179, 19, 236), row(180, 40, 288), row(180, 41, 288),
                row(190, 40, 288, "2", count="1"), row(200, 41, 288, "2", count="2")]
        self.write_rows("rewards.csv", rows)
        verify(self.root, True)
        self.write_rows("state.csv", [
            {"tick": "100", "player_character": "3"},
            {"tick": "170", "player_character": "3"}])
        verify(self.root, True, 3)
        with self.assertRaisesRegex(ValueError, "wrong character"):
            verify(self.root, True, 2)
        rows[6]["x"] = "99"
        self.write_rows("rewards.csv", rows)
        with self.assertRaises(ValueError):
            verify(self.root, True)
        (self.root / "run.log").write_text(self.log.replace("original-course-reentry", "other"))
        with self.assertRaises(ValueError):
            verify(self.root, True)

    def test_cycle_reports_death_after_reentry(self):
        (self.root / "run.log").write_text(self.log +
            "[native Snufit pilot] reset after re-entry tick=160\n"
            "[native QA health] tick=210 level=13 health=0 state=St_DeadHit_Main\n")
        with self.assertRaisesRegex(ValueError, "died after re-entry at tick 210"):
            verify(self.root, True)

    def test_stopped_cycle_reports_death_before_reset(self):
        (self.root / "exit-code.txt").write_text("-1")
        (self.root / "run.log").write_text(self.log +
            "[native QA health] tick=9440 level=13 health=0 state=St_DeadHit_Main\n")
        with self.assertRaisesRegex(ValueError, "died before the encounter reset at tick 9440"):
            verify(self.root, True)


if __name__ == "__main__":
    unittest.main()
