"""Test the Swoop evidence checker using synthetic log fragments."""
import unittest
from check_swoop_stomp_replay import verify

LOG = """[swoop state] uid=185 state=perch
[swoop fixture] uid=185
[swoop state] uid=185 state=drop
[swoop state] uid=185 state=chase
[swoop stomp native] uid=185
[native audio] submission output_muted=1 nonzero_samples=0
"""
CONFIG = {"expected_level": 13, "output_muted": True}


class SwoopEvidenceTests(unittest.TestCase):
    def test_native_stomp(self):
        verify(LOG, CONFIG, "0")

    def test_despawn_is_not_stomp(self):
        with self.assertRaisesRegex(ValueError, "original stomp"):
            verify(LOG.replace("[swoop stomp native]", "[swoop stomp QA] target inactive"), CONFIG, "0")

    def test_other_actor_stomp(self):
        with self.assertRaisesRegex(ValueError, "original stomp"):
            verify(LOG.replace("native] uid=185", "native] uid=186"), CONFIG, "0")

    def test_missing_chase(self):
        with self.assertRaisesRegex(ValueError, "chase"):
            verify(LOG.replace("state=chase", "state=return"), CONFIG, "0")

    def test_unmuted(self):
        with self.assertRaisesRegex(ValueError, "muted"):
            verify(LOG.replace("output_muted=1", "output_muted=0"), CONFIG, "0")


if __name__ == "__main__":
    unittest.main()
