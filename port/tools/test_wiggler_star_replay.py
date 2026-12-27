"""Unit tests for the Wiggler replay evidence checker."""
import unittest
from check_wiggler_star_replay import evaluate


def fixture():
    log = """output_muted=1 nonzero_samples=0
[wiggler state] tick=1 state=4 health=4
[wiggler state] tick=10 state=5 health=3
[wiggler state] tick=20 state=5 health=2
[wiggler state] tick=30 state=5 health=1
[wiggler state] tick=40 state=7 health=1
[wiggler star release] tick=45 star_id=2
"""
    rows = []
    for tick, state, hit, mask, total in [(46, 4, 0, 0, 10), (49, 4, 0x400000, 0, 10),
                                         (50, 5, 0, 4, 11), (55, 6, 0, 4, 11),
                                         (60, 7, 0, 4, 11)]:
        rows.append(dict(tick=str(tick), kind="178", star_kind="4", star_id="2", id="123",
                         state=str(state), hit=str(hit), other="1", save_star_mask=str(mask),
                         power_star_total=str(total)))
    return log, rows


class WigglerEvidenceTests(unittest.TestCase):
    def test_complete_evidence(self):
        log, rows = fixture()
        self.assertEqual(evaluate(log, rows, 0, True)["status"], "PASS_TELEMETRY")

    def test_missing_release_or_death(self):
        log, rows = fixture()
        for bad in (log.replace("[wiggler star release]", "[other]"),
                    log.replace("state=7", "state=4"),
                    log.replace("health=2", "health=3")):
            self.assertEqual(evaluate(bad, rows, 0, True)["status"], "UNVERIFIED")

    def test_duplicate_credit_and_wrong_actor(self):
        log, rows = fixture()
        rows[-1]["power_star_total"] = "12"
        self.assertFalse(evaluate(log, rows, 0, True)["checks"]["new_credit_only_on_pickup"])
        for row in rows:
            row["star_id"] = "3"
        self.assertFalse(evaluate(log, rows, 0, True)["checks"]["unique_matching_star"])

    def test_no_unmuted_or_wrong_build_acceptance(self):
        log, rows = fixture()
        self.assertFalse(evaluate(log.replace("output_muted=1", "output_muted=0"), rows, 0, True)["checks"]["muted"])
        self.assertFalse(evaluate(log, rows, 0, False)["checks"]["current_executable"])


if __name__ == "__main__":
    unittest.main()
