"""Original manta/ring native callbacks, resource startup and read-only tracing."""
import re
import struct
from battlefield_platform_host import lazy_handles


def transform(root,text,ring=False):
    def replace(old,new,count=1):
        nonlocal text
        assert text.count(old)==count,old
        text=text.replace(old,new)
    overlay,address,profile=(64,0x0211c3fc,(0x0211a1b0,244,102,2,0x64000,0xc8000,0x1000000,0x1000000)) if ring else (90,0x02134218,(0x02132fe8,226,80,3,0x64000,0x3e8000,0x1000000,0x1000000))
    meta=(root/f'config/arm9/overlays/ov{overlay:03}/delinks.txt').read_text()
    base=int(re.search(r'\.text\s+start:0x([\da-f]+)',meta)[1],16)
    image=(root/f'extracted/overlays/overlay_{overlay:04}.bin').read_bytes()
    assert struct.unpack_from('<IHHIiiii',image,address-base)==profile
    if ring:
        # MSVC encodes return types in linker names. Match the recovered
        # integer helper's definition; this actor deliberately ignores it.
        replace('void ApproachLinear(int &value, int target, int step);',
                'int ApproachLinear(int &value, int target, int step);')
        bindings=[(0x0211c3b0,0x02119ea0),(0x0211c3b8,0x02119c60),
                  (0x0211c3c0,0x02119ce4),(0x0211c3c8,0x02119d28)]
        wrappers=''
        for data,target in bindings:
            assert struct.unpack_from('<II',image,data-base)==(target,0)
            method=f'func_ov064_{target:08x}'
            wrappers+=f'static int pc_ring_{target:08x}(daWater_Ring_c *a) {{ return a->{method}(); }}\n'
            replace(f'extern int (daWater_Ring_c::*data_ov064_{data:08x})();',
                    f'daWater_Ring_c::State::Callback data_ov064_{data:08x}={{pc_ring_{target:08x},0}};')
        replace('extern "C" {\n/* The two state tables',wrappers+'\nextern "C" {\n/* The two state tables')
        replace('installed->init == 0','installed->init.call == 0')
        replace('(this->*installed->init)()','installed->init.call(this)')
        replace('if (mState->execute)','if (mState->execute.call)')
        replace('(this->*mState->execute)()','mState->execute.call(this)')
        replace('extern SharedFilePtr data_ov002_0210da10;', 'extern "C" SharedFilePtr data_ov002_0210da10;')
        anchor='int daWater_Ring_c::InitResources()\n{'
        replace(anchor,'''extern "C" void pc_water_ring_resources_init() {
    static const bool ready=[] {data_ov002_0210da10.Construct(0x4aa);return true;}();
    (void)ready;
}
'''+anchor+'\n    pc_water_ring_resources_init();')
        fields='type,opacity,scale,spawner,previous_angle,hit,other'
        cls='daWater_Ring_c';model='mModel'
        replace('    mOpacity = 0x1f;\n    func_ov064_02119ecc(&data_ov064_0211c954);',
                '    mOpacity = 0x1f;\n    func_ov064_02119ecc(&data_ov064_0211c954);\n    pc_aquatic_trace("ready",this);')
        replace('int daWater_Ring_c::func_ov064_02119ce4() {',
                'int daWater_Ring_c::func_ov064_02119ce4() {\n    pc_aquatic_trace("passed",this);')
        # Observe actual original collider contact and the health change at the
        # existing Heal call. Do not invoke angle/range/collision checks again.
        replace('    if (isPlayer == 0) return;',
                '    if (isPlayer == 0) return;\n    pc_ring_contact_trace("contact",this,static_cast<Player *>(other));')
        replace('            ((Player *)other)->Heal(0x100);',
                '''        {
            pc_ring_contact_trace("before-heal",this,static_cast<Player *>(other));
            ((Player *)other)->Heal(0x100);
            pc_ring_contact_trace("after-heal",this,static_cast<Player *>(other));
        }''')
        text+='''
static_assert(sizeof(daWater_Ring_c)==0x390,"original water-ring allocation");
static_assert(sizeof(daWater_Ring_c::State)==16,"original water-ring callback stride");
static_assert(offsetof(daWater_Ring_c,mModel)==0x30c && offsetof(daWater_Ring_c,mState)==0x370 &&
              offsetof(daWater_Ring_c,mSpawner)==0x38c,"original water-ring fields");
'''
    else:
        text=lazy_handles(text,('MantaModelFilePtr','MantaAnimationFilePtr'))
        old='''struct MantaState {
    int (daManta_c::*init)();
    int (daManta_c::*execute)();
};'''
        replace(old,'''struct MantaState {
    struct Callback { int (*call)(daManta_c *); int adjustment; };
    Callback init,execute;
};
static int pc_manta_enter(daManta_c *a) {return a->func_ov090_02132a58();}
static int pc_manta_update(daManta_c *a) {return a->func_ov090_021327e4();}
extern "C" void pc_water_ring_resources_init();''')
        replace('current->init == 0','current->init.call == 0')
        replace('(this->*(current->init))()','current->init.call(this)')
        replace('state->execute != 0','state->execute.call != 0')
        replace('(this->*(state->execute))()','state->execute.call(this)')
        replace('    &daManta_c::func_ov090_02132a58,\n    &daManta_c::func_ov090_021327e4,',
                '    {pc_manta_enter,0},\n    {pc_manta_update,0},')
        replace('int daManta_c::InitResources()\n{','''int daManta_c::InitResources()
{
    pc_water_ring_resources_init();
    static const bool ready=[] {
        data_ov090_02134524.Construct(0x39d);
        data_ov090_0213452c.Construct(0x39e);
        return true;
    }();
    (void)ready;''')
        fields='rings,path_node,path_nodes,star,ring_x,ring_y,ring_z'
        cls='daManta_c';model='mModelAnim'
        replace('    func_ov090_02132ac4((MantaState *)&data_ov090_0213454c);',
                '    func_ov090_02132ac4((MantaState *)&data_ov090_0213454c);\n    pc_aquatic_trace("ready",this);')
        replace('mRingCount += 1;', 'mRingCount += 1;\n                        pc_aquatic_trace("score",this);',2)
        replace('            mRingCount = MANTA_STAR_SPAWNED;',
                '            mRingCount = MANTA_STAR_SPAWNED;\n            pc_aquatic_trace("reward",this);')
        text+='''
static_assert(sizeof(daManta_c)==0x404,"original manta allocation");
static_assert(sizeof(MantaState)==16,"original manta callback stride");
static_assert(offsetof(daManta_c,mModelAnim)==0x30c && offsetof(daManta_c,mState)==0x370 &&
              offsetof(daManta_c,mHitRing)==0x3a8 && offsetof(daManta_c,mRingRead)==0x400,"original manta fields");
'''
    # Keep the individual typed observations in the class's own scope. No
    # original animation/range/collision condition is evaluated an extra time.
    expressions=(['a->mRingType','int(a->mOpacity)','a->mScaleBase',
                  'int(reinterpret_cast<uintptr_t>(a->mSpawner))','int(a->mPrevPlayerAngle)',
                  'int(a->mdCcAcPos_c.hitFlags)','int(a->mdCcAcPos_c.otherOwner)'] if ring else
                 ['a->mRingCount','a->mPathNode','a->mNumNodes','a->mStarID',
                  'a->mRingPos.x','a->mRingPos.y','a->mRingPos.z'])
    helper=f'''
static void pc_aquatic_trace(const char *event,{cls} *a) {{
    const char *path=std::getenv("SM64DS_PC_MANTA_TRACE");if(!path||!*path)return;
    if(event[0]=='t' && ntr::rt_frame()%5)return;
    static FILE *file=nullptr;
    if(!file){{file=std::fopen(path,"a");if(file)std::fputs("# {cls}:tick,event,actor,uid,param,x,y,z,timer,{fields}\\n",file);}}
    if(file){{std::fprintf(file,"%llu,%s,%u,%u,%u,%d,%d,%d,%u,{','.join(['%d']*7)}\\n",
        static_cast<unsigned long long>(ntr::rt_frame()),event,unsigned(a->actorID),unsigned(a->uniqueID),
        unsigned(a->param1),a->mPosX,a->mPosY,a->mPosZ,unsigned(a->mStateTimer),
        {','.join(expressions)});std::fflush(file);}}
}}
'''
    if ring:
        helper+='''
static void pc_ring_contact_trace(const char *event,daWater_Ring_c *a,Player *player) {
    const char *path=std::getenv("SM64DS_PC_MANTA_TRACE");if(!path||!*path)return;
    static FILE *file=nullptr;
    if(!file){char target[4096];std::snprintf(target,sizeof(target),"%s.contacts.csv",path);
        file=std::fopen(target,"w");
        if(file)std::fputs("tick,event,uid,type,ring_x,ring_y,ring_z,angle_x,angle_y,angle_z,previous_angle,player_uid,player_x,player_y,player_z,health,hit,other,timer\\n",file);}
    if(file){std::fprintf(file,"%llu,%s,%u,%d,%d,%d,%d,%d,%d,%d,%d,%u,%d,%d,%d,%d,%u,%u,%u\\n",
        static_cast<unsigned long long>(ntr::rt_frame()),event,unsigned(a->uniqueID),a->mRingType,
        a->mPosX,a->mPosY,a->mPosZ,int(a->mAngleX),int(a->mAngleY),int(a->mAngleZ),
        int(a->mPrevPlayerAngle),unsigned(player->uniqueID),player->mPosX,player->mPosY,player->mPosZ,
        player->GetHealth(),unsigned(a->mdCcAcPos_c.hitFlags),unsigned(a->mdCcAcPos_c.otherOwner),
        unsigned(a->mStateTimer));std::fflush(file);}
}
'''
    anchor=f'// @symbol _ZN{len(cls)}{cls}D1Ev'
    replace(anchor,helper+'\n'+anchor)
    replace(f'int {cls}::Behavior()\n{{',f'int {cls}::Behavior()\n{{\n    pc_aquatic_trace("tick",this);')
    replace(f'int {cls}::CleanupResources()\n{{',f'int {cls}::CleanupResources()\n{{\n    pc_aquatic_trace("cleanup",this);')
    replace(f'int {cls}::Render()\n{{',f'int {cls}::Render()\n{{\n    pc_render_probe::Scope probe(this,0,&{model}.mat4x3);')
    return '#include <cstddef>\n#include <cstdint>\n#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n#include "hal/actor_render_probe.h"\n'+text
