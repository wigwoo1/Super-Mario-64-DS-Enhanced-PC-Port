import unittest

from check_moneybags_stomp_replay import verify_stomps


class StompEvidenceTests(unittest.TestCase):
    def setUp(self):
        self.events = [
            {"event": event, "uid": uid, "tick": tick}
            for uid, tick in (("10", "120"), ("20", "320"))
            for event in ("stomp", "coins")
        ]
        self.log = (
            "[native Moneybags replay] input tick=100 uid=10 button=2\n"
            "[native Moneybags replay] input tick=300 uid=20 button=2\n"
        )

    def test_accepts_matching_jumps(self):
        verify_stomps(self.events, self.log)

    def test_rejects_punch(self):
        with self.assertRaises(ValueError):
            verify_stomps(self.events, self.log.replace("button=2", "button=1"))

    def test_rejects_missing_or_mismatched_callback(self):
        with self.assertRaises(ValueError):
            verify_stomps(self.events[1:], self.log)
        self.events[-1]["uid"] = "21"
        with self.assertRaises(ValueError):
            verify_stomps(self.events, self.log)


if __name__ == "__main__":
    unittest.main()
