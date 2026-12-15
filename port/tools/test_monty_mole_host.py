"""Check original Monty behavior preservation and local-only table fidelity."""
from pathlib import Path
import re,struct,unittest
import hostgen,monty_mole_host
from test_tornado_host import function

ROOT=Path(__file__).resolve().parents[2]

class MontyAdapterTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        original=(ROOT/'src/actors/daChoropu_c.cpp').read_text(encoding='utf-8')
        cls.before,_=hostgen.transform(original.removeprefix('//cpp\n'))
        cls.after=monty_mole_host.transform(ROOT,cls.before)

    def test_all_six_state_handlers_and_combat_helpers_are_unchanged(self):
        for suffix in ('02123860','02123924','02123a34','02123c24','02123ecc',
                       '02123fcc','02124088','02124208','021243d8'):
            sig=f'void daChoropu_c::func_ov080_{suffix}()'
            self.assertEqual(function(self.before,sig),function(self.after,sig))
        sig='void *daChoropu_c::func_ov080_02124360()'
        self.assertEqual(function(self.before,sig),function(self.after,sig))

    def test_both_original_behavior_bodies_are_unchanged(self):
        for cls in ('daChoropu_c','daChoro_Rock_c'):
            before=function(self.before,f's32 {cls}::Behavior()').replace('s32 ', 'int ',1)
            after=function(self.after,f'int {cls}::Behavior()')
            self.assertEqual(after.count('\n    pc_monty_trace::Tick trace(this);'),1)
            self.assertEqual(before,after.replace('\n    pc_monty_trace::Tick trace(this);','',1))

    def test_state_dispatch_table_remains_native_typed_source(self):
        pattern=r'ChoropuStateRow data_ov080_02128438\[6\] = \{.*?\n\};'
        self.assertEqual(re.search(pattern,self.before,re.S).group(),
                         re.search(pattern,self.after,re.S).group())

    def test_collision_curves_match_local_rom(self):
        image=(ROOT/'extracted/overlays/overlay_0080.bin').read_bytes()
        for address,count in ((0x0212767c,18),(0x021276c4,20)):
            body=re.search(r'int data_ov080_'+f'{address:08x}'+r'\[\] = \{([^}]+)\}',self.after)[1]
            actual=tuple(map(int,body.split(',')))
            self.assertEqual(actual,struct.unpack_from(f'<{count}i',image,address-0x02123740))

    def test_resource_initialization_is_shared_and_deferred(self):
        self.assertNotIn('pc_sharedfile_handle_construct(this, fileID)',self.after)
        self.assertEqual(self.after.count('static void pc_monty_resources_ready()'),1)
        self.assertEqual(self.after.count('    pc_monty_resources_ready();'),2)

if __name__=='__main__':unittest.main()
