"""Regression checks for native mushroom links and fireball virtual dispatch."""
import unittest
from pathlib import Path

import boo_host
import kinoko_tag_host

ROOT = Path(__file__).resolve().parents[2]


class KinokoFireballHostTests(unittest.TestCase):
    def test_pile_link_uses_host_field(self):
        source = (ROOT / "src/game/actors/d_a_obj_kinoko_tag.cpp").read_text(encoding="utf-8")
        native = kinoko_tag_host.transform(source)
        self.assertIn("static_cast<daObjPile_c *>(other)->mLinkedTag = this;", native)
        self.assertNotIn("((u8 *)other + 0x32c)", native)
        self.assertIn("if (!mushroom) return;", native)
        self.assertLess(native.index("if (!mushroom) return;"),
                        native.index("mushroom->mVertSpeed"))
        layout = (ROOT / "port/tools/chomp_host.py").read_text(encoding="utf-8")
        self.assertIn("offsetof(daObjPile_c,mLinkedTag)", layout.replace(" ", ""))

    def test_fireball_uses_named_virtual_and_respects_configured_range(self):
        source = (ROOT / "src/actors/daFPknBall_c.cpp").read_text(encoding="utf-8")
        native = boo_host.transform_fireball(source, "daFPknBall_c.cpp")
        self.assertIn("static_cast<dActor_c *>(this)->OnAimedAtWithEgg()", native)
        self.assertNotIn("((Obj*)this)->m29()", native)
        self.assertIn("if (!mMaxDistance) mMaxDistance = 0x5dc000;", native)


if __name__ == "__main__":
    unittest.main()

