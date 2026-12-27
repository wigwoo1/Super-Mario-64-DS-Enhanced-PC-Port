"""Connect both original Clock conveyor variants to host resources."""
def transform(text):
    for kind in ('Mecha04ModelFilePtr', 'Mecha04ClsnFilePtr'):
        ctor = f'{kind}(unsigned int fileID) {{ pc_sharedfile_handle_construct(this, fileID); }}'
        dtor = f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}'
        assert text.count(ctor) == text.count(dtor) == 1
        text = text.replace(ctor, f'{kind}(u32 id) {{ words[0]=id; words[1]=0; }}')
        text = text.replace(dtor, f'~{kind}() {{}}')
    start = text.index('int daObjCtMecha04_c::InitResources()')
    end = text.index('// @symbol _ZN16daObjCtMecha04_c8BehaviorEv', start)
    text = text[:start] + """
int daObjCtMecha04_c::InitResources()
{
    static const bool ready = [] {
        data_ov065_0211d8cc.Construct(1472);
        data_ov065_0211d8bc.Construct(1470);
        data_ov065_0211d8b4.Construct(1473);
        data_ov065_0211d8c4.Construct(1471);
        return true;
    }();
    (void)ready;
    mVariant = actorID == ACTOR_CT_MECHA04S ? 1 : 0;
    auto *animation = static_cast<BTA_File *>(pc_level_overlay_address(27, mVariant ? 0x021120a4 : 0x0211208c));
    auto *surface = static_cast<CLPS_Block *>(pc_level_overlay_address(27, mVariant ? 0x021121f8 : 0x021120d8));
    if (!animation || !surface) return 0;
    SharedFilePtr &model = mVariant ? static_cast<SharedFilePtr &>(data_ov065_0211d8bc) : static_cast<SharedFilePtr &>(data_ov065_0211d8cc);
    SharedFilePtr &collision = mVariant ? static_cast<SharedFilePtr &>(data_ov065_0211d8c4) : static_cast<SharedFilePtr &>(data_ov065_0211d8b4);
    auto *bmd = static_cast<BMD_File *>(Model::LoadFile(model));
    if (!bmd) return 0;
    mModel.SetFile(bmd, 1, -1);
    mShadowModel.InitCuboid();
    TextureTransformer::Prepare(*bmd, *animation);
    _ZN18TextureTransformer7SetFileER8BTA_Filei5Fix12IiEj(&mTextureTransformer, *animation, 0, 0x1000, 0);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    auto *kcl = (KCL_File *)dBgW_Kc::LoadFile(collision);
    if (!kcl) return 0;
    _ZN10dBgW_KcMbg7SetFileEP8KCL_FileRK9Matrix4x35Fix12IiEsR10CLPS_Block(
        &mMeshCollider, kcl, mClsnMat, 0x199, mAngleY, *surface);
    mMeshCollider.unk_1c = reinterpret_cast<int>(&daObjCtMecha04_c::AfterClsnCallback);
    unsigned setting = data_0209f2c0;
    mTargetBeltSpeed = setting < 4 ? pc_belt_speeds[setting] : 0;
    mBeltSpeed = mTargetBeltSpeed;
    mTextureTransformer.speed = mBeltSpeed;
    Vector3 position;
    position.x=mPosX; position.y=mPosY-0xa000; position.z=mPosZ;
    dBgCh_Gnd ground;
    ground.SetObjAndPos(position, 0);
    mGroundY = ground.DetectClsn() ? ground.clsnY : position.y;
    return 1;
}

""" + text[end:]
    text = text.replace('data_ov065_0211c0b8[data_0209f2c0]', '(data_0209f2c0 < 4 ? pc_belt_speeds[data_0209f2c0] : 0)')
    text = text.replace('func_020393c4(&mMeshCollider, 0);', 'mMeshCollider.unk_1c = 0;')
    text = text.replace('if (!func_020393bc(&mMeshCollider))', 'if (!mMeshCollider.unk_1c)')
    text = text.replace('func_020393c4(&mMeshCollider,\n                              (void *)&daObjCtMecha04_c::AfterClsnCallback);',
                        'mMeshCollider.unk_1c = reinterpret_cast<int>(&daObjCtMecha04_c::AfterClsnCallback);')
    text = text.replace('data_ov065_0211d194[mVariant][0]->Release();',
                        'if (mVariant) data_ov065_0211d8bc.Release(); else data_ov065_0211d8cc.Release();')
    text = text.replace('data_ov065_0211d198[mVariant][0]->Release();',
                        'if (mVariant) data_ov065_0211d8c4.Release(); else data_ov065_0211d8b4.Release();')
    text = text.replace('extern int data_ov065_0211c0b8[];', 'static const int pc_belt_speeds[4] = {0x1000,0x2000,0,0};')
    start = text.index('/* The ROM\'s initializer')
    text = text[:start] + """
Mecha04ModelFilePtr data_ov065_0211d8cc(1472);
Mecha04ModelFilePtr data_ov065_0211d8bc(1470);
Mecha04ClsnFilePtr data_ov065_0211d8b4(1473);
Mecha04ClsnFilePtr data_ov065_0211d8c4(1471);
"""
    declarations = """
extern Mecha04ModelFilePtr data_ov065_0211d8cc, data_ov065_0211d8bc;
extern Mecha04ClsnFilePtr data_ov065_0211d8b4, data_ov065_0211d8c4;
"""
    text = text.replace('int daObjCtMecha04_c::InitResources()', declarations + 'int daObjCtMecha04_c::InitResources()', 1)
    text = text.replace('mShadowMat.m[9]', 'mShadowMat.t.x')
    text = text.replace('mShadowMat.m[10]', 'mShadowMat.t.y')
    text = text.replace('mShadowMat.m[11]', 'mShadowMat.t.z')
    behavior = 'int daObjCtMecha04_c::Behavior()\n{'
    assert text.count(behavior) == 1
    text = text.replace(behavior, behavior + """
    // Opt-in replay fixture. Ordinary play never moves the player here.
    if (const char *mode = std::getenv("SM64DS_PC_TEST_CLOCK_BELT")) {
        static bool placed = false;
        if (!placed && std::getenv("SM64DS_PC_AUTOMATION_ONLY") &&
            unsigned(actorID) == unsigned(std::atoi(mode)) && ntr::rt_frame() >= 2400) {
            if (auto *player = ClosestPlayer()) {
                player->mPosX=mPosX; player->mPosY=mPosY+100*4096; player->mPosZ=mPosZ;
                player->mVertSpeed=0;
                placed=true;
                std::fprintf(stderr,"[clock belt fixture] placed id=%u uid=%u tick=%llu\\n",
                    unsigned(actorID),unsigned(uniqueID),static_cast<unsigned long long>(ntr::rt_frame()));
            }
        }
    }""")
    callback = 'void daObjCtMecha04_c::AfterClsnCallback(dBgW *collider, dActor_c *owner,\n                                         dActor_c *other)\n{'
    assert text.count(callback) == 1
    text = text.replace(callback, callback + """
    if (std::getenv("SM64DS_PC_TEST_CLOCK_BELT")) {
        static unsigned count=0;
        if (count++ < 30) std::fprintf(stderr,"[clock belt contact] id=%u uid=%u other=%u tick=%llu\\n",
            unsigned(owner->actorID),unsigned(owner->uniqueID),unsigned(other->uniqueID),
            static_cast<unsigned long long>(ntr::rt_frame()));
    }""")
    return '#include <cstdio>\n#include <cstdlib>\n#include "Player.h"\n#include "ntr/rt.h"\n#include "hal/level_overlay.h"\n' + text
