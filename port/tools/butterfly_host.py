"""Host adaptation for the original butterfly state machine."""
import re, struct

def profile(root):
    config=(root/'config/arm9/overlays/ov100/delinks.txt').read_text()
    base=int(re.search(r'\.text\s+start:0x([0-9a-f]+)',config)[1],16)
    raw=(root/'extracted/overlays/overlay_0100.bin').read_bytes()
    row=struct.unpack_from('<IHHIiiii',raw,0x02147e78-base)
    assert row[0]==0x02141ea4, 'Butterfly factory changed'
    return row[1:]

def transform(text):
    def replace(old,new):
        nonlocal text
        assert text.count(old)==1, old
        text=text.replace(old,new,1)
    for kind in ('BtflyModelFilePtr','BtflyAnimationFilePtr'):
        replace(f'{kind}(unsigned int fileID) {{ pc_sharedfile_handle_construct(this, fileID); }}', f'{kind}(unsigned int fileID) {{ words[0]=fileID; words[1]=0; }}')
        replace(f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}',f'~{kind}() {{}}')
    replace('typedef void (daBtfly_c::*ButterflyState)();','typedef void (*ButterflyState)(daBtfly_c *);')
    replace('    (this->*data_ov100_02148628[mState])();',
            '    if (mState < 0 || mState >= 8) return 0;\n    if (std::getenv("SM64DS_PC_TEST_BUTTERFLY_FIXTURE") && std::getenv("SM64DS_PC_AUTOMATION_ONLY") && mState==5 && mKind==1 && mStateTimer==111) {\n        if (auto *p=ClosestPlayer()) { mPosX=p->mPosX; mPosY=p->mPosY; mPosZ=p->mPosZ; }\n    }\n    pc_btf_trace_state(this);\n    data_ov100_02148628[mState](this);')
    for n in range(8):
        replace(f'&daBtfly_c::State{n},',f'pc_btf_state_{n},')
    replace('ButterflyState data_ov100_02148628[8] = {',
        '\n'.join(f'static void pc_btf_state_{n}(daBtfly_c *a) {{ a->State{n}(); }}' for n in range(8))+
        '\nButterflyState data_ov100_02148628[8] = {')
    text=text.replace('data_ov100_02148668','pc_btf_still')
    replace('extern SharedFilePtr pc_btf_still;', 'extern BtflyModelFilePtr pc_btf_still;')
    replace('BtflyModelFilePtr data_ov100_02148608(0x43a);',
            'BtflyModelFilePtr pc_btf_still(0x9c00);\nBtflyModelFilePtr data_ov100_02148608(0x43a);')
    replace('        dActor_c::Spawn(0x114, 0, *(Vector3 *)&mPosX, 0, mAreaId, -1);',
        """        auto *reward=dActor_c::Spawn(0x114, 0, *(Vector3 *)&mPosX, 0, mAreaId, -1);
        if (std::getenv("SM64DS_PC_BTF_TRACE")) pc_btf_reward_id=reward?unsigned(reward->uniqueID):0;
        if (std::getenv("SM64DS_PC_TEST_BUTTERFLY_FIXTURE") || std::getenv("SM64DS_PC_BTF_TRACE"))
            std::fprintf(stderr,"[butterfly QA] reward=%u parent=%u kind=%u\\n",
                reward?unsigned(reward->uniqueID):0,unsigned(uniqueID),unsigned(mKind));""")
    anchor='int daBtfly_c::InitResources()\n{'
    replace(anchor,anchor+"""
    static const bool handlesReady=[] {
        data_ov100_02148608.Construct(0x43a);
        data_ov100_02148600.Construct(0x43b);
        pc_btf_still.Construct(0x9c00);
        if (!*reinterpret_cast<unsigned *>(&data_ov002_0210d9d8))
            data_ov002_0210d9d8.Construct(0x9c0f);
        return true;
    }();
    (void)handlesReady;""")
    anchor='int daBtfly_c::Render()\n{'
    replace(anchor,anchor+"""
    pc_render_probe::Scope probe(this, mState==4,
        mUseAnimModel ? static_cast<void *>(&mModelAnim.mat4x3) : static_cast<void *>(&mModel.mat4x3));""")
    prefix = r'''
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include "daBtfly_c.h"
extern "C" { unsigned pc_btf_reward_id=0; }
#include "ntr/rt.h"
static void pc_btf_trace_state(daBtfly_c *a) {
    if (!std::getenv("SM64DS_PC_TEST_BUTTERFLY_FIXTURE") && !std::getenv("SM64DS_PC_BTF_TRACE")) return;
    static int last[65536];
    const unsigned id=unsigned(a->uniqueID)&65535u;
    const int state=a->mState+1;
    if (last[id]==state && (a->mState!=5 || a->mStateTimer%30)) return;
    last[id]=state;
    std::fprintf(stderr,"[butterfly state] uid=%u state=%d kind=%u timer=%d distance=%d pos=%d,%d,%d\n",
        id,a->mState,unsigned(a->mKind),a->mStateTimer,a->DistToCPlayer(),
        a->mPosX,a->mPosY,a->mPosZ);
}
#include "hal/actor_render_probe.h"
'''
    return prefix+text+"""
static_assert(sizeof(daBtfly_c)==0x3f4, "Butterfly native actor size");
static_assert(offsetof(daBtfly_c,mState)==0x3e4, "Butterfly native state");
"""



