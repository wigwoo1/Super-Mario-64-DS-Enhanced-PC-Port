"""Regression tests for replay walking-loop detection."""
import math
import unittest
from check_replay_motion import find_loops, route_progress_ticks


def sample(tick, x, z, state="St_Walk_Main", level="19"):
    return dict(tick=str(tick), level=level, player_state=state,
                player_x=x * 4096, player_z=z * 4096)


class ReplayMotionTests(unittest.TestCase):
    def test_circle(self):
        rows = [sample(i * 5, 100 * math.cos(i * math.pi / 12),
                       100 * math.sin(i * math.pi / 12)) for i in range(25)]
        self.assertTrue(list(find_loops(rows)))

    def test_straight_path(self):
        self.assertFalse(list(find_loops(sample(i * 5, i * 40, 0) for i in range(50))))

    def test_circle_with_attack_and_hurt(self):
        states = ("St_Walk_Main", "St_YoshiPower_Main", "St_Hurt_Main")
        rows = [sample(i * 5, 100 * math.cos(i * math.pi / 12),
                       100 * math.sin(i * math.pi / 12), states[i % 3]) for i in range(25)]
        self.assertTrue(list(find_loops(rows)))
        self.assertFalse(list(find_loops(rows, route_progress_ticks(
            "[native course route] reached waypoint=4 level=19 target=1,2 tick=60"))))

    def test_stopped_and_level_change(self):
        rows = [sample(i * 5, 0, 0, "St_Wait_Main") for i in range(30)]
        rows += [sample(150 + i * 5, i * 40, 0, level=str(19 + i // 10))
                 for i in range(30)]
        self.assertFalse(list(find_loops(rows)))


if __name__ == "__main__":
    unittest.main()
