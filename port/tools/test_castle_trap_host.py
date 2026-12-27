"""Regression checks for castle trap collider ownership and profiles."""
import unittest
from pathlib import Path
import castle_trap_host
import castle_peach_host

ROOT = Path(__file__).resolve().parents[2]


class CastleTrapTests(unittest.TestCase):
    def test_collider_uses_owning_overlay(self):
        source = (ROOT / "src/game/actors/d_a_obj_c1_trap.cpp").read_text(encoding="utf-8")
        native = castle_trap_host.transform(source)
        self.assertIn("pc_level_overlay_address(2, 0x021122f8)", native)
        self.assertIn("if (!surface) return 0;", native)
        self.assertNotIn("&data_ov010_021122f8", native)

    def test_native_behavior_traces_are_opt_in(self):
        cases = (
            (castle_trap_host, "src/game/actors/d_a_obj_c1_trap.cpp", "[castle native trap]"),
            (castle_peach_host, "src/actors/daObjC1Peach_c.cpp", "[castle native painting]"),
        )
        for adapter, path, label in cases:
            native = adapter.transform((ROOT / path).read_text(encoding="utf-8"))
            self.assertIn('std::getenv("CODEX_CASTLE_NATIVE_TRACE")', native)
            self.assertIn('ntr::rt_frame() % 120 < 2', native)
            self.assertIn(label, native)
    def test_profiles_registered(self):
        source = (ROOT / "port/hal/actor_vtables.cpp").read_text(encoding="utf-8")
        self.assertIn("data_020a4bb8_storage[36] = &g_profile_C1_TRAP", source)
        self.assertIn("data_020a4bb8_storage[38] = &pc_c1_peach_profile", source)


if __name__ == "__main__":
    unittest.main()
