"""Host resource binding for the original Hazy Maze Cave four-platform lift."""
import struct


def transform(root, text):
    image = (root / 'extracted/overlays/overlay_0021.bin').read_bytes()
    base = 0x021111a0
    assert struct.unpack_from('<IHHIiiii', image, 0x02114768-base) == (
        0x02112168, 68, 139, 6, 0, 0x2a8000, 0x1900000, 0x1900000)
    assert struct.unpack_from('<4H', image, 0x02114740-base) == (0, 32768, 16384, 49152)
    surfaces = []
    for addr in (0x02113a60, 0x02113a80):
        magic, size, count = struct.unpack_from('<4sHH', image, addr-base)
        assert magic == b'CLPS' and size == 8 and 0 < count < 32
        surfaces.append(image[addr-base:addr-base+8+size*count])
    init = (root / 'src/unnamed/ov021/__sinit_ov021_02113500.c').read_text()
    for addr, file_id in (('149a0', 0x5d7), ('149a8', 0x5d8),
                          ('149b0', 0x5d5), ('149b8', 0x5d6)):
        assert f'data_ov021_021{addr}, 0x{file_id:x}' in init
    start = text.index('struct NewsLiftFile {')
    end = text.index('extern "C" {', start)
    text = text[:start] + """
struct NewsLiftFile : SharedFilePtr { u32 words[2]; };
extern NewsLiftFile data_ov021_021149a0, data_ov021_021149a8;
extern NewsLiftFile data_ov021_021149b0, data_ov021_021149b8;
static const Vector3 data_ov021_02114a20[4] = {
    {0,0x32000,0xc8000}, {0,0x32000,-0xc8000},
    {0xc8000,0x32000,0}, {-0xc8000,0x32000,0}
};
static const u16 data_ov021_02114740[4] = {0,32768,16384,49152};
static s32 data_02092768[4] = {0,0,0,4096};
""" + text[end:]
    text = text.replace('extern s32 data_02092768[];', '')
    text = text.replace('extern const Vector3 data_ov021_02114a20[4];', '')
    text = text.replace('extern const u16 data_ov021_02114740[];', '')
    text = text.replace('void AddVec3(const Vector3 *a, const Vector3 *b, Vector3 *dst);',
                        'void Vec3_Add(Vector3 *dst, const Vector3 *a, const Vector3 *b);')
    text = text.replace('AddVec3(from, (Vector3 *)&mPosX, from);',
                        'Vec3_Add(from, from, (Vector3 *)&mPosX);')
    text = text.replace('AddVec3(to, (Vector3 *)&mPosX, to);',
                        'Vec3_Add(to, to, (Vector3 *)&mPosX);')
    # LoadFile prepares model offsets and textures. Keep its returned pointer;
    # calling SharedFilePtr::Load again would read an unprepared second copy.
    loads = """    Model::LoadFile(*(SharedFilePtr *)&data_ov021_021149a0);
    dBgW_Kc::LoadFile(*(SharedFilePtr *)&data_ov021_021149a8);
    Model::LoadFile(*(SharedFilePtr *)&data_ov021_021149b0);
    dBgW_Kc::LoadFile(*(SharedFilePtr *)&data_ov021_021149b8);"""
    assert text.count(loads) == 1
    text = text.replace(loads, """    auto *main_model = Model::LoadFile(data_ov021_021149a0);
    auto *main_clsn = dBgW_Kc::LoadFile(data_ov021_021149a8);
    auto *platform_model = Model::LoadFile(data_ov021_021149b0);
    auto *platform_clsn = dBgW_Kc::LoadFile(data_ov021_021149b8);
    if (!main_model || !main_clsn || !platform_model || !platform_clsn) return 0;""")
    for suffix, name in (('149a0','main_model'), ('149a8','main_clsn'),
                         ('149b0','platform_model'), ('149b8','platform_clsn')):
        text = text.replace(f'data_ov021_021{suffix}.filePtr', name)
    text = text.replace('extern CLPS_Block data_ov021_02113a60;', '')
    text = text.replace('extern CLPS_Block data_ov021_02113a80;', '')
    text = text.replace('&data_ov021_02113a60', 'reinterpret_cast<CLPS_Block *>(pc_news_main_surface)')
    text = text.replace('&data_ov021_02113a80', 'reinterpret_cast<CLPS_Block *>(pc_news_platform_surface)')
    anchor = 's32 daObjCvNewsLift_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + """
    static const bool ready = [] {
        data_ov021_021149a0.Construct(1495);
        data_ov021_021149a8.Construct(1496);
        data_ov021_021149b0.Construct(1493);
        data_ov021_021149b8.Construct(1494);
        return true;
    }();
    (void)ready;
    for (int j=0;j<4;++j) mRotation[j]=mTargetRotation[j]=data_02092768[j];
    mResetTimer=300; mWobbleTimer=0; mWobblePhase=0;
    mBumped=0; mPlayerOnMesh=0; mTiltHoldTimer=0; mPrevLoweredPlatform=-1;
""")
    text = text.replace('    func_020393d4(&mMeshCollider, (void *)&dBgW::UpdatePosWithTransform);',
                        '    mMeshCollider.beforeClsnCallback=pc_news_carry;')
    text = text.replace('        func_020393d4(&mPlatformColliders[i], (void *)&dBgW::UpdatePosWithTransform);',
                        '        mPlatformColliders[i].beforeClsnCallback=pc_news_carry;')
    text = text.replace('        cursor->mPlatformMats[0] = data_020a0e68;',
                        '        mPlatformMats[i] = data_020a0e68;')
    text = text.replace('        cursor = (daObjCvNewsLift_c *)((Matrix4x3 *)cursor + 1);', '')
    text = text.replace('    daObjCvNewsLift_c *cursor;\n', '').replace('    cursor = this;\n', '')
    # The retail stack layout happened to place these locals consecutively.
    # The loop increments its pointer, so the host needs an actual array.
    old_lines = """                dBgCh_Lin l0;
                dBgCh_Lin l1;
                dBgCh_Lin l2;"""
    assert text.count(old_lines) == 1
    text = text.replace(old_lines, '                dBgCh_Lin lines[3];')
    text = text.replace('dBgCh_Lin *line = &l0;', 'dBgCh_Lin *line = &lines[0];')
    text = text.replace('    mPlatformModels[i].Render(0);',
                        '    mPlatformModels[i].Render(0);')
    prefix = """
#include <cstdio>
#include <cstdlib>
#include "daObjCvNewsLift_c.h"
#include "dBgW.h"
#include "ntr/rt.h"
#include "hal/actor_render_probe.h"
static void pc_news_carry(dBgW *mesh,dActor_c *actor,dBgPi *hit,Vector3 *pos,
                          Vector3_16 *motion,Vector3_16 *angles) {
    dBgW::UpdatePosWithTransform(*mesh,actor,*hit,*pos,motion,angles);
}
"""
    for name, surface in zip(('main', 'platform'), surfaces):
        prefix += f'alignas(4) static unsigned char pc_news_{name}_surface[] = {{'
        prefix += ','.join(map(str, surface)) + '};\n'
    anchor = 's32 daObjCvNewsLift_c::Render()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + '\n    pc_render_probe::Scope probe(this,false,&mModel.mat4x3);')
    anchor = 's32 daObjCvNewsLift_c::Behavior()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + r"""
    if (std::getenv("SM64DS_PC_NEWS_LIFT_TRACE") && ntr::rt_frame()%10 < 2)
        std::fprintf(stderr,"[native news lift] tick=%llu uid=%u platform=%d bumped=%u mesh=%u timer=%u home=%d,%d,%d x=%d y=%d z=%d\n",
            static_cast<unsigned long long>(ntr::rt_frame()),uniqueID,int(mLoweredPlatform),
            unsigned(mBumped),unsigned(mMeshCollider.IsEnabled()),unsigned(mResetTimer),mHomePos.x,mHomePos.y,mHomePos.z,mPosX,mPosY,mPosZ);
""")
    for platform in range(4):
        anchor = f'void daObjCvNewsLift_c::OnPlatform{platform}Ride(dActor_c *player)\n{{'
        assert text.count(anchor) == 1
        text = text.replace(anchor, anchor + f"""
    if (mLoweredPlatform!={platform} && std::getenv("SM64DS_PC_NEWS_LIFT_TRACE"))
        std::fprintf(stderr,"[native news rider] tick=%llu uid=%u platform={platform}\\n",
            static_cast<unsigned long long>(ntr::rt_frame()),uniqueID);
""")
    anchor = 'void daObjCvNewsLift_c::OnMainMeshRide(dActor_c *player)\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + r"""
    if (std::getenv("SM64DS_PC_NEWS_LIFT_TRACE") && ntr::rt_frame()%10 < 2)
        std::fprintf(stderr,"[native news rider] tick=%llu uid=%u platform=main\n",
            static_cast<unsigned long long>(ntr::rt_frame()),uniqueID);
""")
    return prefix + text + """
NewsLiftFile data_ov021_021149a0 = {};
NewsLiftFile data_ov021_021149a8 = {};
NewsLiftFile data_ov021_021149b0 = {};
NewsLiftFile data_ov021_021149b8 = {};
"""
