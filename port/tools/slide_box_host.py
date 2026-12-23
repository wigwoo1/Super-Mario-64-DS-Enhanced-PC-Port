"""Bind the recovered sliding crate to native resource handles and collision."""
import struct


def profile(root):
    raw = (root / "extracted/overlays/overlay_0016.bin").read_bytes()
    row = struct.unpack_from("<IHHIiiii", raw, 0x02114c68 - 0x021111a0)
    assert row[0] == 0x02113510 and row[1] == 313
    return row[1:]


def transform(root, text):
    raw = (root / "extracted/overlays/overlay_0016.bin").read_bytes()
    clps = struct.unpack_from("<4I", raw, 0x02113bac - 0x021111a0)
    assert clps[:2] == (0x53504c43, 0x00010008)
    start = text.index("struct SlideBoxModelFilePtr : SharedFilePtr")
    end = text.index('extern "C" {', start)
    handles = '''
struct SlideBoxHandle : SharedFilePtr { u32 idAndRefs; void *file; };
static_assert(sizeof(SlideBoxHandle)==8);
static SlideBoxHandle data_ov016_02114e74, data_ov016_02114e6c;
'''
    text = text[:start] + handles + text[end:]
    text = text.replace("extern int data_ov016_02113bac[];",
                        "static u32 data_ov016_02113bac[] = {" +
                        ",".join(hex(word) for word in clps) + "};", 1)
    text = text[:text.index("/* Definitions stay after the last .text function")]
    init = "int daSlide_Box_c::InitResources()\n{"
    assert text.count(init) == 1
    text = text.replace(init, init + '''
    static const bool ready=[] {
        data_ov016_02114e74.Construct(1605);
        data_ov016_02114e6c.Construct(1606);
        return true;
    }();
    (void)ready;
''')
    behavior = "int daSlide_Box_c::Behavior()\n{"
    assert text.count(behavior) == 1
    text = text.replace(behavior, behavior + '''
    if (std::getenv("SM64DS_PC_SLIDE_BOX_TRACE")) {
        static unsigned lastId=~0u;
        static unsigned lastState=~0u;
        if (lastId!=uniqueID || lastState!=mState) {
            std::fprintf(stderr,"[native slide box] uid=%u state=%u y=%d\\n",
                         unsigned(uniqueID),unsigned(mState),mPosY);
            lastId=uniqueID; lastState=mState;
        }
        if (mState==2 && ntr::rt_frame()%120==0)
            std::fprintf(stderr,"[native slide box motion] tick=%llu uid=%u x=%d y=%d z=%d angle=%d\\n",
                (unsigned long long)ntr::rt_frame(),unsigned(uniqueID),mPosX,mPosY,mPosZ,int(mAngleX));
    }
''')
    render = "int daSlide_Box_c::Render()\n{"
    assert text.count(render) == 1
    text = text.replace(render, render + '\n    pc_render_probe::Scope probe(this,0,&mModel.mat4x3);', 1)
    return '#include <cstdio>\n#include <cstdlib>\n#include "hal/actor_render_probe.h"\n' + text
