"""PC resource initialization for the original Bullet Bill and launcher."""
import struct

def profile(root, actor):
    raw=(root/'extracted/overlays/overlay_0079.bin').read_bytes()
    address, factory = {43:(0x02127f94,0x021271b4),222:(0x02127ec4,0x02126d64)}[actor]
    row=struct.unpack_from('<IHHIiiii',raw,address-0x02123740)
    assert row[0]==factory and row[1]==actor
    return row[1:]

HANDLE = """
struct BillHandle : SharedFilePtr {
    u32 idAndRefs;
    void *file;
};
static_assert(sizeof(BillHandle)==8);
"""

def transform(text, launcher):
    if launcher:
        old="""extern SharedFilePtr data_ov079_02128300;
extern SharedFilePtr data_ov079_021282f0;
extern void *data_ov079_02127f64[];"""
        assert text.count(old)==1
        text=text.replace(old, HANDLE+"""
static BillHandle data_ov079_02128300, data_ov079_021282f0;
static BillHandle launcherModel, launcherCollision;
// Original collision property block: CLPS header and one surface entry.
static const u32 launcherClps[] = {0x53504c43, 0x00010008, 0x01040fc4, 0xff};
static void *data_ov079_02127f64[] = {
    &launcherModel, &launcherCollision, const_cast<u32 *>(launcherClps)
};
""")
        anchor='s32 daObjBkKillerdai_c::InitResources()\n{'
        assert text.count(anchor)==1
        text=text.replace(anchor,anchor+"""
    static const bool ready=[] {
        data_ov079_02128300.Construct(850);
        data_ov079_021282f0.Construct(851);
        launcherModel.Construct(1431);
        launcherCollision.Construct(1432);
        return true;
    }();
    (void)ready;
""")
        old='*(u32 *)((char *)spawned + 0x3dc) = (u32)this;'
        assert text.count(old)==1
        text=text.replace(old,'static_cast<daKlr_c *>(spawned)->mLauncher = this;')
        text='#include "daKlr_c.h"' + chr(10) + text
        anchor='mSpawnedUniqueID = spawned->uniqueID;'
        assert text.count(anchor)==1
        text=text.replace(anchor,"""if (!spawned) return 1;
            if (std::getenv("SM64DS_PC_BILL_TRACE"))
                std::fprintf(stderr,"[native bill launcher] spawned uid=%u\\n",unsigned(spawned->uniqueID));
            """+anchor)
        anchor='s32 daObjBkKillerdai_c::Render()\n{'
        assert text.count(anchor)==1
        text=text.replace(anchor,anchor+'\n    pc_render_probe::Scope probe(this,false,&mModel.mat4x3);')
    else:
        old="""extern SharedFilePtr data_ov079_02128300;
extern SharedFilePtr data_ov079_021282f0;"""
        assert text.count(old)==1
        # Definitions must be outside the extern C block.
        text=text.replace(old, '')
        anchor='struct BMD_File;'
        assert text.count(anchor)==1
        text=text.replace(anchor,anchor+'\n'+HANDLE+'''
static BillHandle data_ov079_02128300, data_ov079_021282f0;
''')
        anchor='s32 daKlr_c::InitResources()\n{'
        assert text.count(anchor)==1
        text=text.replace(anchor,anchor+"""
    static const bool ready=[] {
        data_ov079_02128300.Construct(850);
        data_ov079_021282f0.Construct(851);
        return true;
    }();
    (void)ready;
""")
        anchor='s32 daKlr_c::Render()\n{'
        assert text.count(anchor)==1
        text=text.replace(anchor,anchor+'\n    pc_render_probe::Scope probe(this,mState,&mModel.mat4x3);')
        hit='''                        _ZN6Player4HurtERK7Vector3j5Fix12IiEjjj(
                            (Player *)o, &pos, 3, 0xc000, 1, 0, 1);'''
        assert text.count(hit)==1
        text=text.replace(hit,hit+'''
                        if (std::getenv("SM64DS_PC_BILL_TRACE"))
                            std::fprintf(stderr,"[native bill] player hit uid=%u player=%u\\n",
                                unsigned(uniqueID),unsigned(o->uniqueID));''')
        anchor='u16 timer = this->mStateTimer;'
        assert text.count(anchor)==1
        text=text.replace(anchor,anchor+'''
    if (timer==50 && std::getenv("SM64DS_PC_BILL_TRACE"))
        std::fprintf(stderr,"[native bill] launched uid=%u\\n",unsigned(uniqueID));
''')
    return '#include <cstdio>\n#include <cstdlib>\n#include "hal/actor_render_probe.h"\n'+text.replace(
        'void *_ZN8Particle6System9NewSimple', 'void _ZN8Particle6System9NewSimple',1)
