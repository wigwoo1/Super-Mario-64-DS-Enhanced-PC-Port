"""Bind Lethal Lava Land's original floating block on the native host."""
import struct

def transform(root, text):
    image=(root/'extracted/overlays/overlay_0022.bin').read_bytes()
    assert struct.unpack_from('<IHHIiiii',image,0x02113e88-0x021111a0)[1:]==(
        74,282,2,0x80000,0x150000,0x2000000,0x2000000)
    image=(root/'extracted/overlays/overlay_0064.bin').read_bytes()
    offset=0x0211bb0c-0x02115ee0
    magic,size,count=struct.unpack_from('<4sHH',image,offset)
    assert magic==b'CLPS' and size==8 and count==2
    surface=image[offset:offset+8+count*8]
    def replace(old,new):
        nonlocal text
        assert text.count(old)==1, old[:100]
        text=text.replace(old,new,1)
    start=text.index('struct FlBlockModelFilePtr :')
    end=text.index('extern "C" {',start)
    text=text[:start]+"""struct FlBlockModelFilePtr : SharedFilePtr { u32 words[2]; };
struct FlBlockCollisionFilePtr : SharedFilePtr { u32 words[2]; };
"""+text[end:]
    replace('s32 daObjFl_Block_c::InitResources()\n{\n    mModel.SetFile((BMD_File *)Model::LoadFile(data_ov022_02114558), 1, -1);\n    UpdateModelPosAndRotY();\n    UpdateClsnPosAndRot();\n\n    char *kcl = dBgW_Kc::LoadFile(data_ov022_02114550);\n    _ZN10dBgW_KcMbg7SetFileEP8KCL_FileRK9Matrix4x35Fix12IiEsR10CLPS_Block(\n        &mMeshCollider, kcl, &mClsnMat, 0x199, mAngleY, data_ov064_0211bb0c);\n\n    func_020393d4((int *)&mMeshCollider, (int)&dBgW::UpdatePosWithVelocity);\n    func_020393c4((int *)&mMeshCollider, (int)&func_ov022_0211193c);\n\n    mMaxPosY = mPosY;\n    return 1;\n}','int daObjFl_Block_c::InitResources()\n{\n    static const bool ready=[] {\n        data_ov022_02114558.Construct(1521);\n        data_ov022_02114550.Construct(1522);\n        return true;\n    }();\n    (void)ready;\n    mModel.SetFile((BMD_File *)Model::LoadFile(data_ov022_02114558), 1, -1);\n    UpdateModelPosAndRotY();\n    UpdateClsnPosAndRot();\n    char *kcl=dBgW_Kc::LoadFile(data_ov022_02114550);\n    _ZN10dBgW_KcMbg7SetFileEP8KCL_FileRK9Matrix4x35Fix12IiEsR10CLPS_Block(\n        &mMeshCollider,kcl,&mClsnMat,0x199,mAngleY,data_ov064_0211bb0c);\n    mMeshCollider.beforeClsnCallback=[](dBgW *mesh,dActor_c *actor,dBgPi *hit,\n        Vector3 *pos,Vector3_16 *motion,Vector3_16 *ang) {\n        dBgW::UpdatePosWithVelocity(*mesh,actor,*hit,*pos,motion,ang);\n    };\n    // The floor-contact dispatcher reads the separate callback at +0x1c.\n    func_020393c4(reinterpret_cast<int *>(&mMeshCollider),\n        reinterpret_cast<int>(&func_ov022_0211193c));\n    mMaxPosY=mPosY;\n    return 1;\n}')
    text=text.replace('s32 daObjFl_Block_c::','int daObjFl_Block_c::')
    replace('FlBlockModelFilePtr data_ov022_02114558(1521);','')
    replace('FlBlockCollisionFilePtr data_ov022_02114550(1522);','')
    text+='\nextern "C" {\nFlBlockModelFilePtr data_ov022_02114558={};\nFlBlockCollisionFilePtr data_ov022_02114550={};\nalignas(4) char data_ov064_0211bb0c[]={'+','.join(str(v if v < 128 else v-256) for v in surface)+'};\n}\n'
    text+='\nstatic_assert(sizeof(daObjFl_Block_c)==0x328,"native lava block layout");\n'
    helpers=(
        'extern "C" void *data_020a0c80[24];\n'
        'static int pc_fl_used_slots(){int n=0;for(int i=0;i<24;++i)n+=data_020a0c80[i]!=nullptr;return n;}\n'
        'static int pc_fl_player_dy(daObjFl_Block_c *b){auto *p=b->ClosestPlayer();'
        'return p ? (p->mPosY-b->mPosY) : 0x7fffffff;}\n'
    )
    anchor='#include "daObjFl_Block_c.h"'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+'\n#include "Player.h"\n'+helpers,1)
    from battlefield_platform_host import observe
    return observe(text,'daObjFl_Block_c','max_y,contact,clip_radius,clip_offset,used_slots,player_dy',
                   ['mMaxPosY','unsigned(mHadClsn)','mClipRadius','mClipOffsetY','pc_fl_used_slots()','pc_fl_player_dy(this)'])
