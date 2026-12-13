"""Bind the original Jolly Roger Bay ship and draining water to the host."""
import re
import struct
from battlefield_platform_host import lazy_handles, observe


def transform_moray(root, text):
    config = root / 'config/arm9/overlays/ov016'
    base = int(re.search(r'\.text\s+start:0x([\da-f]+)', (config / 'delinks.txt').read_text())[1], 16)
    image = (root / 'extracted/overlays/overlay_0016.bin').read_bytes()
    assert struct.unpack_from('<IHHIiiii', image, 0x021148e0 - base) == (
        0x02112588, 242, 98, 0, 0, 0x3e8000, 0x1f40000, 0x1f40000)
    targets = (0x02111534, 0x021118b4, 0x02111994, 0x021115c0, 0x021115a4,
               0x02111bac, 0x021119ec, 0x02111718, 0x02111860, 0x02111758)
    for i, target in enumerate(targets):
        assert struct.unpack_from('<II', image, 0x02114878 - base + i * 8) == (target, 0)
    assert struct.unpack_from('<18i', image, 0x02114908 - base) == (
        0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, -1, 0, 0, 0)

    def replace(old, new):
        nonlocal text
        assert text.count(old) == 1, old
        text = text.replace(old, new, 1)

    # These handles have an ID and loaded-file pointer in the native build.
    # Construct them after the runtime has initialized its shared-file table.
    for handle in ('MorayModelFileHandle', 'MorayAnimResFileHandle'):
        text, count = re.subn(
            rf'{handle}\((?:u32|unsigned int) fileID\)(?:;| \{{ pc_sharedfile_handle_construct\(this, fileID\); \}})',
            f'explicit {handle}(u32 id) : fileId(id), file(nullptr) {{}}', text)
        assert count == 1, handle
        text, count = re.subn(
            rf'~{handle}\(\)(?:;| \{{ pc_sharedfile_handle_destroy\(this\); \}})', '', text)
        assert count == 1, handle
    replace('s32 daMoray_c::InitResources()\n{', '''s32 daMoray_c::InitResources()
{
    static const bool initialized = [] {
        data_ov016_02114d38.Construct(0x3b5);
        data_ov016_02114d20.Construct(0x3b6);
        data_ov016_02114d30.Construct(0x3b7);
        data_ov016_02114d28.Construct(0x3b8);
        return true;
    }();
    (void)initialized;''')
    start = text.index('extern "C" daMoray_c *daMoray_c_classInit()\n{')
    end = text.index('\n}', start) + 2
    text = text[:start] + '''extern "C" daMoray_c *daMoray_c_classInit()
{
    return new daMoray_c();
}''' + text[end:]
    replace('extern "C" MorayRenderStep data_ov016_02114908[];', '')
    replace('    MorayRenderStep *step;', '    const MorayRenderStep *step;')
    replace('    step = data_ov016_02114908;', '''    step = static_cast<const MorayRenderStep *>(pc_level_overlay_address(8, 0x02114908));
    if (!step) return 0;''')
    replace('s32 daMoray_c::Render()\n{', '''s32 daMoray_c::Render()
{
    pc_render_probe::Scope probe(this, 0, &mBlendModelAnim.mat4x3);''')
    replace('        path.GetNode(*(Vector3 *)&mPosX, 0);', '        path.GetNode(node, 0);')
    replace('    mdCcAcPos_c1.Clear();', '''    if (const char *path = std::getenv("SM64DS_PC_BATTLEFIELD_PLATFORM_TRACE")) {
        static FILE *file = nullptr;
        if (!file) {
            file = std::fopen(path, "a");
            if (file) std::fputs("# daMoray_c:tick,uid,actor,x,y,z,variant,state,node,timer,contact_uid,star_uid\\n", file);
        }
        if (file && ntr::rt_frame() % 5 == 0) {
            const State *const states[] = {&data_ov016_02114d8c, &data_ov016_02114d9c,
                &data_ov016_02114dac, &data_ov016_02114dbc, &data_ov016_02114d7c};
            int state = 0;
            while (state < 5 && states[state] != mState) ++state;
            std::fprintf(file, "%llu,%u,%u,%d,%d,%d,%d,%d,%d,%d,%u,%u\\n",
                static_cast<unsigned long long>(ntr::rt_frame()), unsigned(uniqueID),
                unsigned(actorID), mPosX, mPosY, mPosZ, mVariant, state, mPathNodeIndex,
                int(mStateTimer), unsigned(mdCcAcPos_c1.otherOwner), unsigned(mStarUniqueID));
            std::fflush(file);
        }
    }
    mdCcAcPos_c1.Clear();''')
    text += '''
static_assert(sizeof(MorayModelFileHandle) == 8 && sizeof(MorayAnimResFileHandle) == 8,
              "Moray shared file ABI");
static_assert(sizeof(MorayBone) == 0x34 && sizeof(MorayRenderStep) == 0x0c,
              "Moray pose ABI");
'''
    return ('#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n'
            '#include "hal/actor_render_probe.h"\n#include "hal/level_overlay.h"\n' + text)


def transform_hull(root, text):
    meta = (root / 'config/arm9/overlays/ov016/delinks.txt').read_text()
    base = int(re.search(r'\.text\s+start:0x([\da-f]+)', meta)[1], 16)
    image = (root / 'extracted/overlays/overlay_0016.bin').read_bytes()
    for profile, factory, actor in ((0x021149fc, 0x021129d0, 56),
                                    (0x02114a18, 0x021129a0, 57)):
        assert struct.unpack_from('<IHHIiiii', image, profile - base) == (
            factory, actor, actor + 124, 2, 0x600000, 0x1500000, 0x3000000, 0)
    for address, targets in ((0x021136dc, (0x02114ddc, 0x02114dcc)),
                             (0x021136e4, (0x02114dd4, 0x02114de4)),
                             (0x021149d4, (0x02113c6c, 0x02113c4c))):
        assert struct.unpack_from('<II', image, address - base) == targets
    for address in (0x02113c6c, 0x02113c4c):
        assert struct.unpack_from('<4sHH', image, address - base) == (b'CLPS', 8, 1)

    text = lazy_handles(text, ('KiFuneModelFilePtr', 'KiFuneClsnFileHandle'))
    anchor = 'int daObjKi_Fune_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, '''extern KiFuneModelFilePtr data_ov016_02114dd4, data_ov016_02114de4;
extern KiFuneClsnFileHandle data_ov016_02114ddc, data_ov016_02114dcc;
static SharedFilePtr *const hullModels[] = {&data_ov016_02114dd4, &data_ov016_02114de4};
static SharedFilePtr *const hullCollision[] = {&data_ov016_02114ddc, &data_ov016_02114dcc};
''' + anchor + '''
    auto *surface = static_cast<CLPS_Block *>(pc_level_overlay_address(
        8, actorID == 57 ? 0x02113c6c : 0x02113c4c));
    if (!surface) return 0;
    static const bool ready = [] {
        data_ov016_02114dd4.Construct(1595);
        data_ov016_02114de4.Construct(1593);
        data_ov016_02114ddc.Construct(1596);
        data_ov016_02114dcc.Construct(1594);
        return true;
    }();
    (void)ready;
''', 1)
    for old, new in (
        ('    void* clpsBlocks[2];\n', ''),
        ('    clpsBlocks[0] = data_ov016_021149d4[0];\n', ''),
        ('    clpsBlocks[1] = data_ov016_021149d4[1];\n', ''),
        ('0x1000, mAngleY, clpsBlocks[idx]);', '0x1000, mAngleY, surface);'),
        ('        func_020393d4((int*)&mMeshCollider, (int)&dBgW::UpdatePosWithTransform);',
         '''        mMeshCollider.beforeClsnCallback = [](dBgW *mesh, dActor_c *actor, dBgPi *hit,
            Vector3 *position, Vector3_16 *motion, Vector3_16 *angles) {
            dBgW::UpdatePosWithTransform(*mesh, actor, *hit, *position, motion, angles);
        };'''),
    ):
        assert text.count(old) == 1, old
        text = text.replace(old, new, 1)
    assert text.count('data_ov016_021136e4[') == text.count('data_ov016_021136dc[') == 2
    text = text.replace('data_ov016_021136e4[', 'hullModels[')
    text = text.replace('data_ov016_021136dc[', 'hullCollision[')
    return '#include "hal/level_overlay.h"\n' + observe(
        text, 'daObjKi_Fune_c', 'variant,bob_angle,sound',
        ['int(mModelIndex)', 'int(mBobAngle)', 'mSoundHandle'])


def transform(root, text):
    meta=(root/'config/arm9/overlays/ov017/delinks.txt').read_text()
    base=int(re.search(r'\.text\s+start:0x([\da-f]+)',meta)[1],16)
    image=(root/'extracted/overlays/overlay_0017.bin').read_bytes()
    assert struct.unpack_from('<IHHIiiii',image,0x02111bd4-base)==(
        0x02111480,62,186,0,0,0xa000,0,0)
    assert struct.unpack_from('<4sHH',image,0x02111a94-base)==(b'CLPS',8,1)
    relocs=(root/'config/arm9/overlays/ov017/relocs.txt').read_text()
    for source,target in ((0x02111a64,0x021114bc),(0x02111a68,0x021114b8),
                          (0x02111a6c,0x021114dc),(0x02111a74,0x021114c0)):
        assert struct.unpack_from('<I',image,source-base)[0]==target
        assert f'from:0x{source:08x} kind:load to:0x{target:08x} module:overlay(17)' in relocs
    text=lazy_handles(text,('KsWaterModelFilePtr','KsWaterClsnFileHandle'))
    for declaration in ('extern BTA_File      data_ov017_02111a60;',
                        'extern CLPS_Block    data_ov017_02111a94;'):
        assert text.count(declaration)==1
        text=text.replace(declaration,'')
    text=text.replace('data_ov017_02111a60','*animation')
    text=text.replace('&data_ov017_02111a94','surface')
    anchor='int daObjKsWater_c::InitResources()\n{'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+'''
    // Use the owning course's relocated inline animation and water surface.
    auto *animation=static_cast<BTA_File *>(pc_level_overlay_address(9,0x02111a60));
    auto *surface=static_cast<CLPS_Block *>(pc_level_overlay_address(9,0x02111a94));
    if(!animation || !surface)return 0;
    static const bool ready=[] {
        data_ov017_02111c88.Construct(0x689);
        data_ov017_02111c80.Construct(0x68a);
        return true;
    }();
    (void)ready;
''',1)
    text+='''
static_assert(sizeof(daObjKsWater_c)==0x340,"ship water allocation");
static_assert(offsetof(daObjKsWater_c,mTextureTransformer)==0x320 &&
              offsetof(daObjKsWater_c,mOriginalPosY)==0x334 &&
              offsetof(daObjKsWater_c,mChestsOpen)==0x338,"ship water fields");
'''
    return '#include <cstddef>\n#include "hal/level_overlay.h"\n'+observe(
        text,'daObjKsWater_c','original_y,chests_open,sound,animation_frame',
        ['mOriginalPosY','int(mChestsOpen)','mSoundID','int(mTextureTransformer.currFrame)'])
