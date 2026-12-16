"""Host resource initialization for the original moving pyramid step."""
import struct

def profile(root):
    raw=(root/'extracted/overlays/overlay_0025.bin').read_bytes()
    row=struct.unpack_from('<IHHIiiii',raw,0x021138f0-0x021111a0)
    assert row[0]==0x021120ac and row[1]==87
    return row[1:]

def transform(text):
    start=text.index('struct BrockModelFilePtr : SharedFilePtr')
    end=text.index('void Matrix4x3_FromRotationY',start)
    text=text[:start]+'''
struct BrockHandle : SharedFilePtr {
    u32 idAndRefs;
    void *file;
};
static_assert(sizeof(BrockHandle)==8);
static BrockHandle data_ov025_02113ab8, data_ov025_02113ab0;
// Original CLPS header and single collision surface.
static const u32 stepClps[] = {0x53504c43,0x00010008,0x00000fc4,0xff};
#define data_ov025_02112ce8 (*reinterpret_cast<CLPS_Block *>(const_cast<u32 *>(stepClps)))
extern "C" {
''' + text[end:]
    text=text[:text.index('/* Source order is construction order:')]
    anchor='int daObjDpBrock_c::InitResources()\n{'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+'''
    static const bool ready=[] {
        data_ov025_02113ab8.Construct(1503);
        data_ov025_02113ab0.Construct(1504);
        return true;
    }();
    (void)ready;
''')
    anchor='int daObjDpBrock_c::Render()\n{'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+'\n    pc_render_probe::Scope probe(this,mState,&mStepModel.mat4x3);')
    anchor='int daObjDpBrock_c::Behavior()\n{'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+'''
    if (std::getenv("SM64DS_PC_STEP_TRACE") && (mStateTimer==0 || mStateTimer==kFramesPerState))
        std::fprintf(stderr,"[native pyramid step] uid=%u state=%u y=%d\\n",
            unsigned(uniqueID),unsigned(mState),mPosY);
''')
    return '#include <cstdio>\n#include <cstdlib>\n#include "hal/actor_render_probe.h"\n'+text
