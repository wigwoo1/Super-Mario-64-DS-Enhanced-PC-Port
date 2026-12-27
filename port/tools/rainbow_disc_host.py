"""Native canonical resources for Rainbow Ride's rotating discs."""
import re
import struct


def transform(root, text, name):
    if name == 'daObjFl_Koma_D_c.cpp':
        return transform_lava_disc(root, text)
    if name == 'daObjKaitendai_c.cpp':
        helper = r'''
static void pc_disc_observe(daObjKaitendai_c *a){
 const char *prefix=std::getenv("SM64DS_PC_UDLIFT_TRACE");if(!prefix||ntr::rt_frame()%5)return;
 static FILE *file=nullptr;
 if(!file){char path[2048];std::snprintf(path,sizeof(path),"%s.discs.csv",prefix);file=std::fopen(path,"w");if(file)std::fputs("tick,uid,actor,x,y,z,angle,step,collider,area,alive\n",file);}
 if(file){std::fprintf(file,"%llu,%u,%u,%d,%d,%d,%d,%d,%d,%d,%u\n",static_cast<unsigned long long>(ntr::rt_frame()),unsigned(a->uniqueID),unsigned(a->actorID),a->mPosX,a->mPosY,a->mPosZ,int(a->mAngleY),int(a->mPrevAngleZ),int(a->mMeshCollider.IsEnabled()),int(a->mAreaId),unsigned(a->aliveState));std::fflush(file);}
}
'''
        anchor='// @symbol _ZN16daObjKaitendai_cD0Ev'
        assert text.count(anchor)==1
        text=text.replace(anchor,helper+anchor)
        anchor='s32 daObjKaitendai_c::Behavior()\n{'
        assert text.count(anchor)==1
        text=text.replace(anchor,anchor+'\n    pc_disc_observe(this);')
        anchor='s32 daObjKaitendai_c::Render()\n{'
        assert text.count(anchor)==1
        text=text.replace(anchor,anchor+'\n    pc_render_probe::Scope probe(this,false,&mModel.mat4x3);')
        return '#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n#include "hal/actor_render_probe.h"\n'+text
    if name == 'd_a_obj_bk_ukisima.cpp':
        return transform_fortress(root, text)
    if name == 'd_a_obj_wc_obj07.cpp':
        return transform_wdw(root, text)
    if name == 'd_a_obj_km3_kaitendai.cpp':
        return transform_sky(root, text)
    raw=(root/'extracted/overlays/overlay_0036.bin').read_bytes()
    base=0x021111a0
    assert struct.unpack_from('<IHHIiiii',raw,0x02113b50-base)==(0x02111544,129,259,2,409600,4096000,29491200,6553600)
    assert struct.unpack_from('<3I',raw,0x02113b2c-base)==(0x02114050,0x02114048,0x02112bc8)
    for kind in ('RcKaitendaiModelFile','RcKaitendaiCollisionFilePtr'):
        pattern=rf'{kind}\((?:unsigned int|u32) (\w+)\) \{{ pc_sharedfile_handle_construct\(this, \1\); \}}'
        text,n=re.subn(pattern,lambda m:f'{kind}(u32 {m[1]}) {{words[0]={m[1]};words[1]=0;}}',text)
        assert n==1,kind
        old=f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}'
        assert text.count(old)==1
        text=text.replace(old,f'~{kind}() {{}}')
    anchor='// @symbol daObjRc_Kaitendai_c_classInit'
    assert text.count(anchor)==1
    text=text.replace(anchor,'extern "C" RcKaitendaiModelFile data_ov036_02114050;\nextern "C" RcKaitendaiCollisionFilePtr data_ov036_02114048;\n'+anchor)
    anchor='s32 daObjRc_Kaitendai_c::InitResources()\n{'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+'\n    static bool ready=false;if(!ready){data_ov036_02114050.Construct(0x6a7);data_ov036_02114048.Construct(0x6a8);ready=true;}')
    text+='''
extern "C" unsigned char data_ov036_02112bc8[];
extern "C" ResourceDescriptor data_ov036_02113b2c={&data_ov036_02114050,&data_ov036_02114048,reinterpret_cast<CLPS_Block *>(data_ov036_02112bc8)};
static_assert(sizeof(daObjRc_Kaitendai_c)==0x320,"native rotating-disc allocation");
'''
    return text


def transform_fortress(root, text):
    from battlefield_platform_host import lazy_handles

    rom = (root / 'extracted/overlays/overlay_0015.bin').read_bytes()
    base = 0x021111a0
    assert struct.unpack_from('<IHHIiiii', rom, 0x021147c4 - base) == (
        0x02112cb8, 50, 203, 2, 0x3e8000, 0x7d0000, 0x2000000, 0xcd0000)
    assert struct.unpack_from('<3I', rom, 0x021147a4 - base) == (
        0x02114aac, 0x02114ab4, 0x02113614)
    assert struct.unpack_from('<h', rom, 0x02114794 - base) == (128,)
    assert struct.unpack_from('<4sHH', rom, 0x02113614 - base) == (b'CLPS', 8, 2)
    text = lazy_handles(text, ('UkisimaModelFilePtr', 'UkisimaClsnFileHandle'))
    declaration = 'extern ResourceDescriptor data_ov015_021147a4;'
    assert text.count(declaration) == 1
    text = text.replace(declaration, declaration + '''
extern UkisimaModelFilePtr data_ov015_02114aac;
extern UkisimaClsnFileHandle data_ov015_02114ab4;''')
    text = text.replace('extern s16 data_ov015_02114794;\n', '')
    anchor = 's32 daObjBk_Ukisima_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + '''
    auto *surface = static_cast<CLPS_Block *>(pc_level_overlay_address(7, 0x02113614));
    if (!surface) return 0;
    static const bool ready = [] {
        data_ov015_02114aac.Construct(1441);
        data_ov015_02114ab4.Construct(1442);
        return true;
    }();
    (void)ready;
    data_ov015_021147a4 = {&data_ov015_02114aac, &data_ov015_02114ab4, surface};
''').replace('data_ov015_02114794);', '128);')
    return ('#include "hal/level_overlay.h"\n' + text +
            '\nextern "C" ResourceDescriptor data_ov015_021147a4 = {};\n')


def transform_wdw(root, text):
    from battlefield_platform_host import lazy_handles

    rom = (root / 'extracted/overlays/overlay_0029.bin').read_bytes()
    base = 0x021111a0
    assert struct.unpack_from('<IHHIiiii', rom, 0x02113ff4 - base) == (
        0x02112168, 94, 270, 2, 0, 0x110000, 0x1c20000, 0x640000)
    assert struct.unpack_from('<3I', rom, 0x02113fd4 - base) == (
        0x021142dc, 0x021142d4, 0x021130ac)
    assert struct.unpack_from('<h', rom, 0x02113fc4 - base) == (0x444,)
    text = lazy_handles(text, ('WcObj07ModelFilePtr', 'WcObj07CollisionFilePtr'))
    text = text.replace('extern s16 data_ov029_02113fc4;\n', '')
    anchor = 's32 daObjWc_Obj07_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + '''
    auto *surface = static_cast<CLPS_Block *>(pc_level_overlay_address(21, 0x021130ac));
    if (!surface) return 0;
    static const bool ready = [surface] {
        data_ov029_021142dc.Construct(1751);
        data_ov029_021142d4.Construct(1752);
        data_ov029_02113fd4 = {&data_ov029_021142dc, &data_ov029_021142d4, surface};
        return true;
    }();
    (void)ready;
''', 1).replace('data_ov029_02113fc4);', '0x444);')
    return ('#include "hal/level_overlay.h"\n' + text.replace(
        anchor,
        'extern WcObj07ModelFilePtr data_ov029_021142dc;\n'
        'extern WcObj07CollisionFilePtr data_ov029_021142d4;\n' + anchor, 1) +
        '\nextern "C" ResourceDescriptor data_ov029_02113fd4 = {};\n')


def transform_sky(root, text):
    from battlefield_platform_host import lazy_handles

    rom = (root / 'extracted/overlays/overlay_0047.bin').read_bytes()
    base = 0x021111a0
    assert struct.unpack_from('<IHHIiiii', rom, 0x02112358 - base) == (
        0x021113bc, 156, 227, 2, 0, 0x380000, 0x2000000, 0)
    assert struct.unpack_from('<3I', rom, 0x02112334 - base) == (
        0x02112610, 0x02112608, 0x02111bf4)
    assert struct.unpack_from('<h2xh', rom, 0x02112320 - base) == (312, 624)
    kinds = ('Km3KaitendaiModelFilePtr', 'Km3KaitendaiClsnFilePtr')
    for kind in kinds:
        text = text.replace(f'{kind}(u32 ', f'{kind}(unsigned int ')
    text = lazy_handles(text, kinds)
    text = text.replace('extern CLPS_Block data_ov047_02111bf4;\n', '')
    text = text.replace('&data_ov047_02111bf4\n', 'nullptr\n')
    text = text.replace('extern s16 data_ov047_02112320;\nextern s16 data_ov047_02112324;\n', '')
    start = '''    s16 angle = data_ov047_02112320;
    if ((param1 & 0xff) == 1)
        angle = data_ov047_02112324;'''
    assert text.count(start) == 1
    text = text.replace(start, '''    auto *surface = static_cast<CLPS_Block *>(pc_level_overlay_address(39, 0x02111bf4));
    if (!surface) return 0;
    static const bool ready = [] {
        data_ov047_02112610.Construct(1661);
        data_ov047_02112608.Construct(1662);
        return true;
    }();
    (void)ready;
    data_ov047_02112334.clps = surface;
    const s16 angle = (param1 & 0xff) == 1 ? 624 : 312;''')
    return '#include "hal/level_overlay.h"\n' + text


def transform_lava_disc(root, text):
    # The leaf uses the shared rotating-platform implementation.
    image = (root / 'extracted/overlays/overlay_0022.bin').read_bytes()
    base = 0x021111a0
    assert struct.unpack_from('<IHHIiiii', image, 0x02113dc4-base) == (
        0x02111688, 80, 288, 2, 0x60000, 0x380000, 0x2000000, 0)
    assert struct.unpack_from('<3I', image, 0x02113da4-base) == (
        0x02114530, 0x02114528, 0x0211bb4c)
    shared = (root / 'extracted/overlays/overlay_0064.bin').read_bytes()
    offset = 0x0211bb4c - 0x02115ee0
    magic, size, count = struct.unpack_from('<4sHH', shared, offset)
    assert magic == b'CLPS' and size == 8 and 0 < count < 32
    surface = shared[offset:offset+8+size*count]
    anchor = 'int daObjFl_Koma_D_c::InitResources()'
    assert text.count(anchor) == 1
    text = '#include "SharedFilePtr.h"\nstatic bool pc_fl_koma_d_resources();\n' + text
    text = text.replace(anchor+'\n{', anchor+'\n{\n    if (!pc_fl_koma_d_resources()) return 0;', 1)
    start = text.rindex('#include "SharedFilePtr.h"')
    text = text[:start]
    text += '''
struct KomaDModelFilePtr : SharedFilePtr { u32 words[2]; };
struct KomaDCollisionFilePtr : SharedFilePtr { u32 words[2]; };
extern "C" KomaDModelFilePtr data_ov022_02114530 = {};
extern "C" KomaDCollisionFilePtr data_ov022_02114528 = {};
alignas(4) static unsigned char pc_fl_koma_d_surface[] = {SURFACE};
extern "C" ResourceDescriptor data_ov022_02113da4 = {};
static bool pc_fl_koma_d_resources() {
    static bool ready = [] {
        data_ov022_02114530.Construct(1525);
        data_ov022_02114528.Construct(1526);
        data_ov022_02113da4 = {&data_ov022_02114530, &data_ov022_02114528,
                              reinterpret_cast<CLPS_Block *>(pc_fl_koma_d_surface)};
        return true;
    }();
    return ready;
}
static_assert(sizeof(daObjFl_Koma_D_c)==0x320, "native lava disc layout");
'''.replace('SURFACE', ','.join(str(v) for v in surface))
    return text
