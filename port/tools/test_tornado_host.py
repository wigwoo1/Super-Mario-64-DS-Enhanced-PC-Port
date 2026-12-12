"""Exercise the actual native adapter and reject changed ROM/ABI contracts."""
from pathlib import Path
import re
import struct
import unittest
from unittest.mock import patch

import hostgen
import tornado_host

ROOT = Path(__file__).resolve().parents[2]


def function(text, signature):
    match = re.search(re.escape(signature) + r'\s*\{', text)
    if not match:
        raise AssertionError('Missing function: '+signature)
    start = match.start()
    opening = text.index('{', start)
    depth = 0
    for end in range(opening, len(text)):
        if text[end] == '{':
            depth += 1
        elif text[end] == '}':
            depth -= 1
            if depth == 0:
                return text[start:end+1]
    raise AssertionError('Unclosed function')


class TornadoAdapterTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        original = (ROOT/'src/actors/daTor_c.cpp').read_text(encoding='utf-8')
        cls.before, _ = hostgen.transform(original.removeprefix('//cpp\n'))
        cls.after = tornado_host.transform(ROOT, cls.before)

    def test_original_profile_and_complete_texture_relocations(self):
        self.assertEqual(tornado_host.audit_original(ROOT)[1:3], (308,305))

    def test_native_state_machine_and_factory_are_preserved(self):
        for signature in ('void daTor_c::UpdateSpin(s32 scale)',
                          'void daTor_c::State0()', 'void daTor_c::State1()',
                          'void daTor_c::State2()', 'extern "C" daTor_c *daTor_c_classInit()'):
            self.assertEqual(function(self.before, signature), function(self.after, signature))

    def test_contact_exclusion_and_capture_decisions_are_preserved(self):
        body = function(self.after, 'int daTor_c::Behavior()')
        for line in ('            pc_tornado_trace(this,"contact");\n',
                     '                pc_tornado_trace(this,"capture-result");\n',
                     '    pc_tornado_trace(this,"behavior");\n'):
            self.assertEqual(body.count(line), 1)
            body = body.replace(line, '')
        self.assertEqual(body, function(self.before, 'int daTor_c::Behavior()'))

    def test_resource_handles_are_lazy_and_reuse_course_image(self):
        self.assertIn('TorModelFilePtr(unsigned int id) { unk0=id; file=nullptr; }', self.after)
        self.assertIn('TorAnimationFileHandle(unsigned int id) { unk0=id; file=nullptr; }', self.after)
        self.assertNotIn('data_ov024_02112968', self.after)
        init = function(self.after, 'int daTor_c::InitResources()')
        self.assertIn('pc_level_overlay_address(16,0x02112968)', init)
        self.assertIn('TextureTransformer::Prepare(*(BMD_File *)data_ov096_02137ba8.file, *animation)', init)
        self.assertIn('&mTextureTransformer, animation, 0, 0x1000, 0', init)

    def test_trace_has_no_closest_player_cache_or_physical_writes(self):
        trace = function(self.after, 'static void pc_tornado_trace(const daTor_c *s,const char *event)')
        self.assertNotIn('ClosestPlayer(', trace)
        self.assertIn('FindWithActorID(191,nullptr)', trace)
        self.assertNotIn('ChangeState', trace)
        self.assertNotIn('mPosX=', trace)
        self.assertIn('pc_tornado_live_uid(reinterpret_cast<const void *>(static_cast<uintptr_t>(p->mAttachedActor)))', trace)

    def test_changed_resource_wrapper_fails_closed(self):
        with self.assertRaisesRegex(AssertionError, 'constructor changed'):
            tornado_host.transform(ROOT, self.before.replace(
                'TorModelFilePtr(unsigned int id)', 'TorModelFilePtr(unsigned id)'))

    def corrupted_image(self, name, address, value, error):
        read_bytes = Path.read_bytes
        def changed(path):
            raw = read_bytes(path)
            if path.name == name:
                base = 0x02135700 if name == 'overlay_0096.bin' else 0x021111a0
                raw = bytearray(raw)
                struct.pack_into('<I',raw,address-base,value)
            return raw
        with patch.object(Path,'read_bytes',changed), self.assertRaisesRegex(ValueError,error):
            tornado_host.audit_original(ROOT)

    def test_wrong_profile_is_rejected(self):
        self.corrupted_image('overlay_0096.bin',0x02137a70,0x01310135,'profile changed')

    def test_wrong_nested_material_pointer_is_rejected(self):
        self.corrupted_image('overlay_0024.bin',0x021118dc,0x021128b4,'relocation changed')

    def test_material_tail_veneer_preserves_value_and_index(self):
        original = (ROOT/'src/unnamed/arm9/0201/func_02016aac.c').read_text(encoding='utf-8')
        adapted = tornado_host.transform_veneer(ROOT,original)
        self.assertIn('func_0204605c((char *)self + 8, (unsigned int)value, index)',adapted)
        with self.assertRaisesRegex(AssertionError,'veneer source changed'):
            tornado_host.transform_veneer(ROOT,original.replace('self + 8','self + 12'))


if __name__ == '__main__':
    unittest.main()
