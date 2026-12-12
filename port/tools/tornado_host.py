"""Host resource binding and optional observations for the original daTor_c.

The original state machine, cylinder decisions, ONIMASU exclusion and Player
capture helpers remain compiled gameplay code. Course animation data uses the
existing relocated course image, as with the ship's inline texture animation.
"""
import re
import struct


def audit_original(root):
    def overlay(number):
        directory = root / f'config/arm9/overlays/ov{number:03d}'
        metadata = (directory / 'delinks.txt').read_text(encoding='utf-8')
        base = int(re.search(r'\.text\s+start:0x([\da-f]+)', metadata)[1], 16)
        return directory, base, (root / f'extracted/overlays/overlay_{number:04d}.bin').read_bytes()

    arm9 = (root / 'extracted/arm9_dec.bin').read_bytes()
    if struct.unpack_from('<4I', arm9, 0x02016aac-0x02004000) != (
            0xe59fc004, 0xe2800008, 0xe12fff1c, 0x0204605c):
        raise ValueError('Original Tornado model-material tail veneer changed')
    _, base, image = overlay(96)
    profile = struct.unpack_from('<IHHIiiii', image, 0x02137a6c-base)
    if profile != (0x021376bc, 308, 305, 0, 0x64000, 0x64000, 0x1000000, 0x1000000):
        raise ValueError('Original Tornado profile changed')
    directory, base, image = overlay(24)
    if struct.unpack_from('<6I', image, 0x02112968-base) != (
            40, 0x021118b4, 0x021118ac, 0x02111948, 2, 0x021118bc):
        raise ValueError('Original Tornado inline BTA header changed')
    # Include material-name pointers as well as the four header pointers. The
    # course loader rebases these exact same-overlay relocations in one image.
    relocations = (directory / 'relocs.txt').read_text(encoding='utf-8')
    for source, target in ((0x0211296c, 0x021118b4), (0x02112970, 0x021118ac),
                           (0x02112974, 0x02111948), (0x0211297c, 0x021118bc),
                           (0x021118c0, 0x021128b4), (0x021118dc, 0x021128cc)):
        if struct.unpack_from('<I', image, source-base)[0] != target or not re.search(
                rf'^from:0x{source:08x} kind:load to:0x{target:08x} module:overlay\(24\)$',
                relocations, re.M):
            raise ValueError('Original Tornado inline BTA relocation changed')
    return profile


def transform_veneer(root, text):
    audit_original(root)
    # The ROM adjusts only r0 and tail-calls: r1/r2 remain value/index.
    # The recovered one-argument C body loses them under a native C ABI.
    expected = '''void func_0204605c(char* p);

void func_02016aac(char* self)
{
    func_0204605c(self + 8);
}'''
    assert text.strip() == expected, 'Tornado material veneer source changed'
    return '''void func_0204605c(void *self, unsigned int value, int index);

void func_02016aac(void *self, int value, int index)
{
    func_0204605c((char *)self + 8, (unsigned int)value, index);
}
'''


def transform(root, text):
    audit_original(root)
    # SharedFilePtr is an empty interface base here. These original wrappers
    # expose its two actual words as unk0/file, not the words[] spelling used
    # by some other actor TUs. Defer catalog-dependent construction until Init.
    for kind in ('TorModelFilePtr', 'TorAnimationFileHandle'):
        old = f'{kind}(unsigned int id) {{ pc_sharedfile_handle_construct(this, id); }}'
        assert text.count(old) == 1, kind + ' constructor changed'
        text = text.replace(old, f'{kind}(unsigned int id) {{ unk0=id; file=nullptr; }}', 1)
        old = f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}'
        assert text.count(old) == 1, kind + ' destructor changed'
        text = text.replace(old, f'~{kind}() {{}}', 1)
    declaration = 'extern int data_ov024_02112968[];'
    assert text.count(declaration) == 1
    text = text.replace(declaration, '', 1)
    text = text.replace('*(BTA_File *)data_ov024_02112968', '*animation')
    text = text.replace('&mTextureTransformer, data_ov024_02112968,', '&mTextureTransformer, animation,')
    anchor = 'int daTor_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + '''
    auto *animation=static_cast<BTA_File *>(pc_level_overlay_address(16,0x02112968));
    if(!animation)return 0;
    static const bool ready=[] {
        pc_sharedfile_handle_construct(&data_ov096_02137ba8,0x41d);
        pc_sharedfile_handle_construct(&data_ov096_02137bb0,0x41c);
        return true;
    }();
    (void)ready;
''', 1)
    for anchor, addition in (
            ('int daTor_c::Render()\n{', '\n    pc_render_probe::Scope probe(this,0,&mModelAnim.mat4x3);'),
            ('        if (o != 0) {', '\n            pc_tornado_trace(this,"contact");'),
            ('                    mCaughtActor = o;', '\n                pc_tornado_trace(this,"capture-result");'),
            ('    mTextureTransformer.Advance();', '\n    pc_tornado_trace(this,"behavior");'),
            ('    data_ov096_02137bb0.Release();', '\n    pc_tornado_trace(this,"cleanup");'),
            ('    mParticleHandle1 = 0;\n    return 1;', '')):
        assert text.count(anchor) == 1, anchor
        if anchor.startswith('    mParticleHandle1'):
            text = text.replace(anchor, '    mParticleHandle1 = 0;\n    pc_tornado_trace(this,"init");\n    return 1;', 1)
        else:
            text = text.replace(anchor, anchor + addition, 1)
    prefix = '''#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <cstdint>
#include "ntr/rt.h"
#include "hal/level_overlay.h"
#include "hal/actor_render_probe.h"
#include "daTor_c.h"
#include "Player.h"
extern "C" const char *pc_player_state_name(const Player *);
static void pc_tornado_trace(const daTor_c *,const char *);
'''
    suffix = r'''
// Resolve only through the live actor list: diagnostics must not dereference
// a stale attachment/caught pointer or change ClosestPlayer's gameplay cache.
static unsigned pc_tornado_live_uid(const void *address) {
    if(!address)return 0;
    for(auto *a=dActor_c::Next(nullptr);a;a=dActor_c::Next(a))
        if(a==address)return unsigned(a->uniqueID);
    return 0;
}
static void pc_tornado_trace(const daTor_c *s,const char *event) {
    const char *path=std::getenv("SM64DS_PC_TORNADO_TRACE");if(!path || !*path)return;
    static FILE *file=nullptr;
    if(!file){file=std::fopen(path,"a");if(file)std::fputs("event,tick,uid,actor,param,state,state_timer,chase_timer,trigger,spin,home_x,home_y,home_z,x,y,z,scale_x,scale_y,scale_z,hit_flags,other_uid,caught_uid,player_uid,player_state,attached_uid,player_airborne,player_vy,attach_y,model_loaded,animation_loaded,texture_frame\n",file);}
    if(!file)return;
    const auto *p=static_cast<const Player *>(dActor_c::FindWithActorID(191,nullptr));
    std::fprintf(file,"%s,%llu,%u,%u,%u,%d,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%u,%s,%u,%d,%d,%d,%u,%u,%d\n",
        event,static_cast<unsigned long long>(ntr::rt_frame()),unsigned(s->uniqueID),unsigned(s->actorID),unsigned(s->param1),
        s->mState,unsigned(s->mStateTimer),unsigned(s->mChaseTimer),unsigned(s->mTriggerCount),int(s->mSpinPhase),
        s->mHomePosX,s->mHomePosY,s->mHomePosZ,s->mPosX,s->mPosY,s->mPosZ,s->mScaleX,s->mScaleY,s->mScaleZ,
        unsigned(s->mdCcAc_c.hitFlags),unsigned(s->mdCcAc_c.otherOwner),pc_tornado_live_uid(s->mCaughtActor),
        p?unsigned(p->uniqueID):0,p?pc_player_state_name(p):"none",p?pc_tornado_live_uid(reinterpret_cast<const void *>(static_cast<uintptr_t>(p->mAttachedActor))):0,
        p?int(p->mIsAirborne):-1,p?int(p->mVertSpeed):0,p?int(p->mAttachOffsetY):0,
        unsigned(data_ov096_02137ba8.file!=nullptr),unsigned(data_ov096_02137bb0.file!=nullptr),int(s->mTextureTransformer.currFrame));
    std::fflush(file);
}
static_assert(sizeof(TorModelFilePtr)==8 && sizeof(TorAnimationFileHandle)==8,"native Tornado resource handles");
static_assert(sizeof(daTor_c)==0x370,"native Tornado allocation");
static_assert(offsetof(daTor_c,mdCcAc_c)==0xd4 && offsetof(daTor_c,mdCcAc_c)+offsetof(dCc_c,height)==0xdc,"native Tornado Player release height");
static_assert(offsetof(daTor_c,mWithMeshClsn)==0x108 && offsetof(daTor_c,mModelAnim)==0x2c4,"native Tornado subobjects");
static_assert(offsetof(daTor_c,mTextureTransformer)==0x328 && offsetof(daTor_c,mCaughtActor)==0x33c && offsetof(daTor_c,mState)==0x35c,"native Tornado fields");
'''
    return prefix + text + suffix


if __name__ == '__main__':
    import argparse
    from pathlib import Path
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--veneer-out', type=Path, required=True)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    original = (root/'src/unnamed/arm9/0201/func_02016aac.c').read_text(encoding='utf-8')
    args.veneer_out.parent.mkdir(parents=True, exist_ok=True)
    args.veneer_out.write_text(transform_veneer(root, original), encoding='utf-8')
