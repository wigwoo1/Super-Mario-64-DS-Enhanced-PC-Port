"""Exercise the real ONIMASU transformation and its original-data contracts."""
from pathlib import Path
import re
import struct
import unittest
from unittest.mock import patch
import hostgen
import onimasu_host as adapter
from test_tornado_host import function

ROOT=Path(__file__).resolve().parents[2]


class OnimasuAdapterTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        original=(ROOT/'src/actors/daOnms_c.cpp').read_text(encoding='utf-8')
        cls.before,_=hostgen.transform(original.removeprefix('//cpp\n'))
        cls.after=adapter.transform(ROOT,cls.before)

    def test_rom_profile_scripts_relocations_and_earthquake_registers(self):
        adapter.audit_original(ROOT)
        self.assertEqual(tuple(length for _,length,_ in adapter.SCRIPT_SPECS),(52,35,36))
        base,image=adapter.audit_original(ROOT)
        for address,length,_ in adapter.SCRIPT_SPECS:
            script=struct.unpack_from('<'+'i'*length,image,address-base)
            self.assertEqual(script[-1],-1)
            self.assertNotIn(-1,script[:-1])

    def test_factory_constructor_and_unadapted_sdk_functions_unchanged(self):
        signatures=('daOnms_c::~daOnms_c()', 'void daOnms_c::StateSink()',
                    'extern "C" void func_ov092_021313b0(void *t)',
                    'void daOnms_c::NextMove()',
                    'void daOnms_c::Roll(s32 stepZ, s32 stepX, s32 pitch, s16 bank)',
                    'void daOnms_c::CheckPlayerHit()',
                    'extern "C" void func_ov092_02131a88(char *c)',
                    'void daOnms_c::UpdateModelMtx()',
                    'extern "C" daOnms_c *daOnms_c_classInit()')
        for signature in signatures:
            self.assertEqual(function(self.before,signature),function(self.after,signature),signature)
        for name in ('StateRollPosX','StateRollNegX','StateRollNegZ','StateRollPosZ'):
            signature='void daOnms_c::'+name+'()'
            self.assertEqual(function(self.before,signature),function(self.after,signature))

    def test_wait_probe_preserves_original_decision(self):
        signature='void daOnms_c::func_ov092_02131578()'
        probe='    if(mdCcAcPos_c.otherOwner) pc_onms_trace(this,"before_hit");\n'
        self.assertEqual(function(self.after,signature).replace(probe,''),
                         function(self.before,signature))

    def test_launch_guard_probe_preserves_original_decision(self):
        signature='void daOnms_c::Launch(dActor_c *player, u32 how)'
        original=function(self.before,signature)
        instrumented=function(self.after,signature)
        anchor='    u8 f = mOrientBits;'
        self.assertIn('std::getenv("SM64DS_PC_ONIMASU_TRACE")',instrumented)
        self.assertIn('pc_onms_trace(this,"launch_attempt")',instrumented)
        self.assertEqual(instrumented[:instrumented.index('{')+1] + '\n' +
                         instrumented[instrumented.index(anchor):],original)

    def test_four_earthquake_sites_change_only_the_called_forwarder(self):
        old='((void (*)(void *, const Vector3 *, int))_ZN8dActor_c10EarthquakeERK7Vector35Fix12IiE)'
        for signature in ('int daOnms_c::StateBounce()', 'void daOnms_c::StateKnocked()',
                          'void daOnms_c::StateLand()'):
            self.assertEqual(function(self.before,signature).replace(old,'pc_onms_earthquake'),
                             function(self.after,signature))
        self.assertEqual(self.after.count('pc_onms_earthquake(\n'),4)

    def test_behavior_preserves_original_range_and_body_processing(self):
        body=function(self.after,'int daOnms_c::Behavior()')
        body=body.replace('    data_ov092_02132568[oldState].state.call(this);',
                          '    (this->*data_ov092_02132568[oldState].state)();')
        body=body.replace('    pc_onms_trace(this,"behavior");\n','')
        self.assertEqual(body,function(self.before,'int daOnms_c::Behavior()'))
        self.assertNotIn('mMeshCollider.Enable(',self.after)

    def test_all_remaining_lifecycle_changes_are_only_bindings_and_observation(self):
        for signature,line in (
                ('int daOnms_c::CleanupResources()', '    pc_onms_trace(this,"cleanup");\n'),
                ('int daOnms_c::Render()', '    pc_render_probe::Scope probe(this,0,&mModel.mat4x3);\n')):
            self.assertEqual(function(self.after,signature).replace(line,''),
                             function(self.before,signature))
        init=function(self.after,'int daOnms_c::InitResources()')
        lazy='''    static const bool ready=[] {
        pc_sharedfile_handle_construct(&data_ov092_02132540,0x3c9);
        pc_sharedfile_handle_construct(&data_ov092_02132548,0x3ca);
        return true;
    }();
    (void)ready;'''
        init=init.replace(lazy,'')
        # The inserted block precedes the original opening newline.
        init=init.replace('{\n\n','{\n',1)
        init=init.replace('pc_onms_scripts[mMoveKind]',
                          '((s32 **)&data_ov092_02132294)[mMoveKind]')
        callback='''    mMeshCollider.beforeClsnCallback=[](dBgW *mesh,dActor_c *actor,dBgPi *hit,
            Vector3 *position,Vector3_16 *motion,Vector3_16 *angles) {
        dBgW::UpdatePosWithTransform(*mesh,actor,*hit,*position,motion,angles);
    };'''
        init=init.replace(callback,
            '    func_020393d4((int *)&mMeshCollider, (int)&dBgW::UpdatePosWithTransform);')
        init=init.replace('    pc_onms_trace(this,"init");\n','')
        self.assertEqual(init,function(self.before,'int daOnms_c::InitResources()'))

    def test_native_callback_dispatch_has_real_int_bounce_no_member_cast(self):
        self.assertIn(adapter.ABI_SOURCE,self.after)
        self.assertIn('(void)self->StateBounce();',adapter.ABI_SOURCE)
        self.assertNotIn('reinterpret_cast<daOnms_cState>',self.after)
        self.assertEqual(adapter.ABI_SOURCE.count('    {{pc_onms_state_'),9)

    def test_resource_initialization_and_typed_mesh_callback(self):
        init=function(self.after,'int daOnms_c::InitResources()')
        self.assertIn('pc_sharedfile_handle_construct(&data_ov092_02132540,0x3c9)',init)
        self.assertIn('pc_sharedfile_handle_construct(&data_ov092_02132548,0x3ca)',init)
        self.assertIn('mMeshCollider.beforeClsnCallback=[](dBgW *mesh,dActor_c *actor,dBgPi *hit,',init)
        self.assertIn('dBgW::UpdatePosWithTransform(*mesh,actor,*hit,*position,motion,angles);',init)
        self.assertIn('mMoveSeq = pc_onms_scripts[mMoveKind];',init)
        self.assertIn('mPosY += 0xfa000;',init)

    def test_trace_is_opt_in_and_does_not_mutate_sdk_caches(self):
        trace=function(self.after,'static void pc_onms_trace(const daOnms_c *s,const char *event)')
        self.assertIn('if(!path || !*path)return;',trace)
        self.assertNotIn('ClosestPlayer(',trace)
        self.assertNotIn('->mPosX=',trace)
        self.assertNotIn('IsEnabled(',trace)
        self.assertIn('unsigned(s->mMeshCollider.slotIdx!=24)',trace)
        self.assertIn('FindWithActorID(191,nullptr)',trace)
        self.assertIn('pc_render_probe::Scope probe(this,0,&mModel.mat4x3);',self.after)
        self.assertTrue(self.after.startswith('#include "daOnms_c.h"\n'))

    def corrupted(self,name,address,value,pattern):
        read=Path.read_bytes
        def changed(path):
            raw=read(path)
            if path.name==name:
                raw=bytearray(raw)
                base=0x02130f00 if name=='overlay_0092.bin' else 0x02004000
                struct.pack_into('<I',raw,address-base,value)
            return raw
        with patch.object(Path,'read_bytes',changed),self.assertRaisesRegex(ValueError,pattern):
            adapter.audit_original(ROOT)

    def test_wrong_profile_rejected(self):
        self.corrupted('overlay_0092.bin',0x021322b0,0x01320136,'profile')

    def test_truncated_script_terminator_rejected(self):
        self.corrupted('overlay_0092.bin',0x0213246c+51*4,0,'complete script')

    def test_nonzero_callback_adjustment_rejected(self):
        self.corrupted('overlay_0092.bin',0x0213227c,4,'callback template')

    def test_earthquake_register_loss_rejected(self):
        self.corrupted('arm9_dec.bin',0x0201016c,0xe1a01000,'tail wrapper')

    def test_changed_source_callsite_rejected(self):
        with self.assertRaisesRegex(ValueError,'four earthquake'):
            adapter.transform(ROOT,self.before.replace(
                '((void (*)(void *, const Vector3 *, int))_ZN8dActor_c10EarthquakeERK7Vector35Fix12IiE)',
                'unexpected_earthquake',1))


if __name__=='__main__':
    unittest.main()
