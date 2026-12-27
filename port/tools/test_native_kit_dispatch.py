"""Ensure every native-kit actor adapter receives its expected arguments."""
import importlib
import inspect
from pathlib import Path
import unittest

from native_kit_data import ROM_ACTOR_SOURCES, actor_transform_args


class ActorDispatchTests(unittest.TestCase):
    def test_all_adapter_signatures(self):
        root = Path(".")
        for relative, module, function in ROM_ACTOR_SOURCES:
            with self.subTest(source=relative, adapter=module):
                adapter = importlib.import_module(module)
                name = "transform" if module == "bullet_bill_host" else function
                args = actor_transform_args(root, relative, module, function, "source")
                inspect.signature(getattr(adapter, name)).bind(*args)

    def test_tiny_huge_class_names(self):
        expected = {"d_a_obj_td_futa.cpp": "daObjTdFuta_c",
                    "daObjTtFuta_c.cpp": "daObjTtFuta_c",
                    "d_a_obj_td_water.cpp": "daObjTdWater_c",
                    "daObjTtWater_c.cpp": "daObjTtWater_c"}
        for relative, module, function in ROM_ACTOR_SOURCES:
            if module == "tiny_huge_host":
                with self.subTest(source=relative):
                    args = actor_transform_args(Path("."), relative, module, function, "source")
                    self.assertEqual(args, ("source", expected[Path(relative).name]))


if __name__ == "__main__":
    unittest.main()
