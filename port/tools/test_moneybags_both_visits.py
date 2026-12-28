import unittest
from check_moneybags_both_visits import payout_batch_ids, yoshi_swallowed, reward_counter_advanced


class PayoutBatchTests(unittest.TestCase):
    def test_counter_accepts_two_pickups_between_samples(self):
        batch = [({}, {"tick": str(i), "course_coins": str(n)})
                 for i, n in enumerate((1, 3, 3, 4, 5))]
        self.assertTrue(reward_counter_advanced(batch, 0))
        self.assertFalse(reward_counter_advanced(batch[:-1], 0))
        self.assertFalse(reward_counter_advanced(batch, 1))

    def test_swallow_requires_yoshi_and_correct_scene_state(self):
        state = {"tick": "100", "level": "19", "player_character": "3",
                 "player_state": "St_Swallow_Main"}
        self.assertTrue(yoshi_swallowed([state], 105))
        self.assertFalse(yoshi_swallowed([dict(state, player_character="0")], 100))
        self.assertFalse(yoshi_swallowed([dict(state, level="6")], 100))
        self.assertFalse(yoshi_swallowed([dict(state, player_state="St_Walk_Main")], 100))
        self.assertFalse(yoshi_swallowed([state], 106))

    def test_late_duplicate_is_included(self):
        egg = {"x": "10", "y": "100", "z": "20"}
        coins = {str(i): ({"tick": "100", "x": "10", "y": str(100 + 0x28000), "z": "20"}, {})
                 for i in range(5)}
        coins["duplicate"] = ({"tick": "101", "x": "10", "y": str(100 + 0x28000), "z": "20"}, {})
        coins["unrelated"] = ({"tick": "101", "x": "11", "y": str(100 + 0x28000), "z": "20"}, {})
        self.assertEqual(len(payout_batch_ids(coins, egg, {100, 101})), 6)

    def test_later_unrelated_spawn_is_excluded(self):
        coins = {"other": ({"tick": "110", "x": "10", "y": str(0x28000), "z": "20"}, {})}
        self.assertFalse(payout_batch_ids(coins, {"x": "10", "y": "0", "z": "20"}, {100, 101}))

    def test_same_horizontal_position_ground_drop_is_excluded(self):
        coins = {"ground": ({"tick": "100", "x": "10", "y": "0", "z": "20"}, {}),
                 "egg": ({"tick": "100", "x": "10", "y": str(0x28000), "z": "20"}, {})}
        self.assertEqual(payout_batch_ids(coins, {"x": "10", "y": "0", "z": "20"}, {100}), {"egg"})


if __name__ == "__main__":
    unittest.main()
