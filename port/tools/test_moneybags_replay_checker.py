"""Regression tests for the Moneybags replay evidence checker."""
import contextlib
import csv
import io
import json
import tempfile
import unittest
from pathlib import Path

import check_moneybags_yoshi_replay as checker


def write_csv(path, rows):
    with path.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=rows[0].keys())
        writer.writeheader()
        writer.writerows(rows)


class MoneybagsEvidenceTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.case = Path(self.temp.name)
        self.config = dict(expected_level=19, menu_mission=6, moneybags_combat=True,
                           lifecycle_course_level=19, lifecycle_reentry_route="route",
                           capture_ticks="90")
        self.states = []
        for tick in range(1, 101):
            level = "19" if tick < 15 or tick >= 35 else "2" if tick < 25 else "5"
            self.states.append(dict(tick=str(tick), level=level, player_character="3",
                                    script_active="0", player_disabled="0", player_no_control="0",
                                    pause_active="0", player_state="St_Wait_Main"))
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
        self.log = ("reset after course re-entry tick=35\npress-egg-attack\nrelease-egg-attack\n"
                    "[native audio] submission output_muted=1 nonzero_samples=0\n")
        common = dict(event="egg", x="100", y="200", z="300", state="6",
                      phase="1", amount="31", timer="0")
        self.swallows = [dict(common, event="spawn", tick="1", uid="1"),
                         dict(common, tick="10", uid="1"),
                         dict(common, event="spawn", tick="35", uid="2"),
                         dict(common, tick="40", uid="2")]
        self.save()

    def save(self):
        (self.case / "test-config.json").write_text(json.dumps(self.config), encoding="utf-8")
        (self.case / "exit-code.txt").write_text("0", encoding="utf-8")
        (self.case / "run.log").write_text(self.log, encoding="utf-8")
        (self.case / "frame-90.bmp").write_bytes(bytes(100))
        write_csv(self.case / "moneybags.csv", self.swallows)
        write_csv(self.case / "state.csv", self.states)
        write_csv(self.case / "rewards.csv", self.actors)

    def verify(self):
        self.save()
        with contextlib.redirect_stdout(io.StringIO()):
            checker.verify(self.case)

    def test_valid(self):
        self.verify()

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
        with self.assertRaisesRegex(ValueError, "originate together"):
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
