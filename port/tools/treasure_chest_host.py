"""Native chest state/resource ownership and read-only air-bubble diagnostics."""
import re
import struct


def _profile(root, overlay, address, expected):
    meta = (root / f'config/arm9/overlays/ov{overlay:03}/delinks.txt').read_text()
    base = int(re.search(r'\.text\s+start:0x([\da-f]+)', meta)[1], 16)
    image = (root / f'extracted/overlays/overlay_{overlay:04}.bin').read_bytes()
    assert struct.unpack_from('<IHHIiiii', image, address-base) == expected


def transform(root, text, bubble=False):
    def replace(old, new):
        nonlocal text
        assert text.count(old) == 1, old
        text = text.replace(old, new, 1)

    if bubble:
        _profile(root, 2, 0x02108940,
                 (0x020b3568, 291, 161, 0, 0x60000, 0x200000, 0x1000000, 0))
        helper = r'''
static void pc_air_bubble_trace(const char *event, daObjAbuku_c *a, Player *p=nullptr) {
    const char *path=std::getenv("SM64DS_PC_AIR_BUBBLE_TRACE");if(!path||!*path)return;
    if(event[0]=='t' && ntr::rt_frame()%5)return;
    static FILE *file=nullptr;
    if(!file){file=std::fopen(path,"w");if(file)std::fputs("tick,event,uid,x,y,z,life,particle,hit,other,player_health,alive\n",file);}
    if(file){std::fprintf(file,"%llu,%s,%u,%d,%d,%d,%d,%d,%u,%u,%d,%u\n",
        static_cast<unsigned long long>(ntr::rt_frame()),event,unsigned(a->uniqueID),
        a->mPosX,a->mPosY,a->mPosZ,int(a->mLifeTimer),int(a->mParticle),
        unsigned(a->mdCcAc_c.hitFlags),unsigned(a->mdCcAc_c.otherOwner),p?p->GetHealth():-1,
        unsigned(a->aliveState));std::fflush(file);}
}
'''
        replace('struct AbukuSpawnInfo {', helper+'\nstruct AbukuSpawnInfo {')
        replace('int daObjAbuku_c::Behavior()\n{',
                'int daObjAbuku_c::Behavior()\n{\n  pc_air_bubble_trace("tick",this);')
        replace('((Player *)found)->Heal(0x300);',
                'pc_air_bubble_trace("before-heal",this,(Player *)found);\n'
                '                ((Player *)found)->Heal(0x300);\n'
                '                pc_air_bubble_trace("after-heal",this,(Player *)found);')
        replace('void func_ov002_020b330c(daObjAbuku_c *c){',
                'void func_ov002_020b330c(daObjAbuku_c *c){\n  pc_air_bubble_trace("pop",c);')
        text += '\nstatic_assert(sizeof(daObjAbuku_c)==0x114 && offsetof(daObjAbuku_c,mParticle)==0x110,"air bubble native layout");\n'
    else:
        _profile(root, 64, 0x0211c4e8,
                 (0x0211a8f0, 13, 160, 3, 0x64000, 0xc8000, 0x1000000, 0))
        for kind in ('TboxModelFilePtr', 'TboxAnimationFileHandle'):
            replace(f'{kind}(unsigned int fileID) {{ pc_sharedfile_handle_construct(this, fileID); }}',
                    f'{kind}(unsigned int fileID) : id(fileID), ptr(nullptr) {{}}')
            replace(f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}', f'~{kind}() {{}}')
        pair = 'struct PcTreasureStatePair { void (*enter)(daObjTbox_c *); void (*update)(daObjTbox_c *); };\n'
        for n in range(3):
            pair += f'extern "C" void pc_treasure_enter_{n}(daObjTbox_c *a) {{ a->InitState{n}(); }}\n'
            pair += f'extern "C" void pc_treasure_update_{n}(daObjTbox_c *a) {{ a->State{n}(); }}\n'
        replace('extern "C" {\nvoid Matrix4x3_FromRotationY',pair+'\nextern "C" {\nvoid Matrix4x3_FromRotationY')
        replace('extern daObjTbox_c::StateFunc data_ov064_0211c98c[][2];',
                'extern PcTreasureStatePair data_ov064_0211c98c[3];')
        replace('(this->*data_ov064_0211c98c[index][1])();','data_ov064_0211c98c[index].update(this);')
        replace('(this->*data_ov064_0211c98c[index][0])();','data_ov064_0211c98c[index].enter(this);')
        old='daObjTbox_c::StateFunc data_ov064_0211c98c[3][2] = {\n'
        old+=''.join(f'    {{ &daObjTbox_c::InitState{n}, &daObjTbox_c::State{n} }},\n' for n in range(3))+'};'
        new='PcTreasureStatePair data_ov064_0211c98c[3] = {\n'
        new+=''.join(f'    {{ pc_treasure_enter_{n}, pc_treasure_update_{n} }},\n' for n in range(3))+'};'
        replace(old,new)
        helper=r'''
static void pc_treasure_trace(const char *event, daObjTbox_c *a) {
    const char *path=std::getenv("SM64DS_PC_TREASURE_TRACE");if(!path||!*path)return;
    if(event[0]=='t' && ntr::rt_frame()%5)return;
    static FILE *file=nullptr;
    if(!file){file=std::fopen(path,"w");if(file)std::fputs("tick,event,uid,param,x,y,z,yaw,state,order,last,star,tracked,timer,frame,hit,other,flags,alive\n",file);}
    if(file){std::fprintf(file,"%llu,%s,%u,%u,%d,%d,%d,%d,%d,%u,%u,%u,%d,%u,%d,%u,%u,%u,%u\n",
        static_cast<unsigned long long>(ntr::rt_frame()),event,unsigned(a->uniqueID),unsigned(a->param1),
        a->mPosX,a->mPosY,a->mPosZ,int(a->mAngleY),int(a->mState),unsigned(a->mOrder),unsigned(a->mIsLastChest),
        unsigned(a->mStarID),int(a->mTrackedStarID),unsigned(a->mStateTimer),int(a->mModelAnim.currFrame),
        unsigned(a->mCylinder.hitFlags),unsigned(a->mCylinder.otherOwner),unsigned(a->mFlags),unsigned(a->aliveState));
        std::fflush(file);}
}
'''
        replace('// @symbol daObjTbox_c_classInit',helper+'\n// @symbol daObjTbox_c_classInit')
        replace('int daObjTbox_c::InitResources()\n{','''int daObjTbox_c::InitResources()
{
    static const bool ready=[] {
        data_ov064_0211c96c.Construct(0x4a6);
        data_ov064_0211c964.Construct(0x4a7);
        return true;
    }();
    (void)ready;''')
        replace('    return 1;\n}\n\n// 0x0211a7ec',
                '    pc_treasure_trace("ready",this);\n    return 1;\n}\n\n// 0x0211a7ec')
        replace('int daObjTbox_c::Behavior()\n{','int daObjTbox_c::Behavior()\n{\n    pc_treasure_trace("tick",this);')
        replace('int daObjTbox_c::CleanupResources()\n{','int daObjTbox_c::CleanupResources()\n{\n    pc_treasure_trace("cleanup",this);')
        replace('    data_ov064_0211c98c[index].enter(this);','    data_ov064_0211c98c[index].enter(this);\n    pc_treasure_trace("state",this);')
        replace('                mStateTimer = 0x5a;', '                pc_treasure_trace("wrong-order",this);\n                mStateTimer = 0x5a;')
        replace('        UntrackAndSpawnStar(mTrackedStarID, mStarID, spawnPos, 4);',
                '        pc_treasure_trace("reward",this);\n        UntrackAndSpawnStar(mTrackedStarID, mStarID, spawnPos, 4);')
        replace('int daObjTbox_c::Render()\n{','int daObjTbox_c::Render()\n{\n    pc_render_probe::Scope probe(this,0,&mModelAnim.mat4x3);')
        text+='''
static_assert(sizeof(daObjTbox_c)==0x178,"treasure chest native allocation");
static_assert(offsetof(daObjTbox_c,mCylinder)==0x138 && offsetof(daObjTbox_c,mState)==0x16c,"treasure chest native fields");
static_assert(sizeof(TboxModelFilePtr)==8 && sizeof(TboxAnimationFileHandle)==8,"treasure resource handles");
static_assert(sizeof(PcTreasureStatePair)==8,"native chest callback pair");
'''
    return '#include <cstddef>\n#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n#include "hal/actor_render_probe.h"\n'+text
