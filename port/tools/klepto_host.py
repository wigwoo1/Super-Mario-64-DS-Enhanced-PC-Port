"""Native ABI/resource bridge for the original Klepto implementation."""
import re
from battlefield_platform_host import lazy_handles


def transform(root, text):
    text = lazy_handles(text, ('JangoModelFile', 'JangoAnimationFilePtr'))
    anchor = 'int daJango_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + '''
    static bool ready=false;
    if(!ready){
        pc_sharedfile_handle_construct(&data_ov062_0211e0fc,0x348);
        pc_sharedfile_handle_construct(&data_ov062_0211e114,0x349);
        pc_sharedfile_handle_construct(&data_ov062_0211e10c,0x34a);
        pc_sharedfile_handle_construct(&data_ov062_0211e104,0x34b);
        ready=true;
    }
''', 1)
    # Guest callbacks are {code, adjustment}, not the host compiler's PMF ABI.
    # Keep two-word slots and the original records' stable addresses.
    old = 'typedef int (daJango_c::*JangoPMF)();'
    assert text.count(old) == 1
    text = text.replace(old, 'struct JangoPMF { int (*call)(daJango_c *); int adjustment; };')
    text = text.replace('typedef int (daJango_c::*PMF)();', 'typedef JangoPMF PMF;')
    text = text.replace('if (m->update != 0)\n        (this->*(m->update))();',
                        'if (m->update.call != 0)\n        m->update.call(this);')
    text = text.replace('return (this->*q->enter)();', 'return q->enter.call(this);')
    text, count = re.subn(r'&daJango_c::(func_ov062_[0-9a-f]+)',
        r'{ [](daJango_c *self) { return self->\1(); }, 0 }', text)
    assert count == 9, count
    text = text.replace('update = data_ov062_0211dcd0.pmf;',
        'update = { [](daJango_c *self) { return data_ov062_0211dcd0.fn(reinterpret_cast<char *>(self)); }, 0 };')
    # The SWOOP C helper's explicit member aliases must call native methods.
    text = text.replace('_ZN9daJango_c19func_ov062_0211c658EPv((struct daJango_c *)c, JANGO_STATE_CIRCLE)',
                        'reinterpret_cast<daJango_c *>(c)->func_ov062_0211c658(JANGO_STATE_CIRCLE)')
    text = text.replace('_ZN9daJango_c19func_ov062_0211b51cEv((struct daJango_c *)c)',
                        'reinterpret_cast<daJango_c *>(c)->func_ov062_0211b51c()')
    # The original routine transfers twelve words from the shared scratch matrix.
    # Give this TU its recovered 48-byte extent: the local MSVC /O2 build omits
    # both original copies with the incomplete extern declaration, while [12]
    # emits all stores. Keep the original assignments and matrix calculations.
    old = 'extern int data_020a0e68[];'
    assert text.count(old) == 1
    text = text.replace(old, 'extern int data_020a0e68[12];', 1)
    text = text.replace('int daJango_c::Render()\n{',
        'int daJango_c::Render()\n{\n pc_render_probe::Scope probe(this,0,&mBlendModelAnim.mat4x3);')
    anchor = 'int daJango_c::func_ov062_0211b930()\n{'
    assert text.count(anchor) == 1
    # Observe the original collision attribution before HURT releases cargo
    # and Behavior clears the cylinders. This never applies a hit itself.
    text = text.replace(anchor, anchor + '\n    pc_klepto_trace(this,"hurt");', 1)
    # Read-only diagnostics at original lifecycle/state dispatch boundaries.
    for anchor, event in [('    mdCcAc_c2.Update();', 'behavior'),
                          ('    data_ov062_0211e104.Release();', 'cleanup')]:
        assert text.count(anchor) == 1
        text = text.replace(anchor, anchor + f'\n    pc_klepto_trace(this,"{event}");', 1)
    anchor='    return 1;\n}\n\n// @symbol _ZN9daJango_c8BehaviorEv'
    assert text.count(anchor) == 1
    text=text.replace(anchor,'    pc_klepto_trace(this,"init");\n'+anchor,1)
    prefix='''#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <cstring>
#include "ntr/rt.h"
#include "hal/actor_render_probe.h"
#include "daJango_c.h"
static void pc_klepto_trace(daJango_c *,const char *);
'''
    suffix=r'''
static void pc_klepto_trace(daJango_c *s,const char *event) {
    const char *path=std::getenv("SM64DS_PC_KLEPTO_TRACE"); if(!path)return;
    static FILE *file=nullptr;
    if(!file){file=std::fopen(path,"a");if(file)std::fputs("event,tick,uid,actor,param,x,y,z,vx,vy,vz,state,path,node,node_x,node_y,node_z,item,silver,held,timer,state_timer,model,attack,damage,fly,c1_flags,c1_owner,c2_flags,c2_owner,player_uid,player_airborne,player_vert_speed,player_x,player_y,player_z,body_x,body_y,body_z,body_radius,body_height,c1_radius,c1_height,c2_radius,c2_height\n",file);}
    if(!file || (event[0]=='b' && ntr::rt_frame()%5))return;
    int state=s->mState==JANGO_STATE_CIRCLE?0:s->mState==JANGO_STATE_SWOOP?1:s->mState==JANGO_STATE_FLY_PATH?2:s->mState==JANGO_STATE_HURT?3:s->mState==JANGO_STATE_RISE?4:-1;
    // Only the rare pre-release collision event needs exact player/body
    // context. FindWithActorID is a read-only actor-list lookup; do not call
    // ClosestPlayer here, which also updates the game's cached player choice.
    const auto *p=event[0]=='h'?static_cast<const Player *>(dActor_c::FindWithActorID(191,nullptr)):nullptr;
    std::fprintf(file,"%s,%llu,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
        event,static_cast<unsigned long long>(ntr::rt_frame()),unsigned(s->uniqueID),unsigned(s->actorID),unsigned(s->param1),
        s->mPosX,s->mPosY,s->mPosZ,s->unk_0a4,s->mVertSpeed,s->unk_0ac,state,s->mPathId,s->mPathNodeIndex,
        s->mPathNodePosX,s->mPathNodePosY,s->mPathNodePosZ,s->mCarriedItem,unsigned(s->mSilverStarFlag),s->mHeldActorID,
        unsigned(s->mTimer),unsigned(s->mStateTimer),unsigned(data_ov062_0211e0fc.words[1]!=0),
        unsigned(data_ov062_0211e114.words[1]!=0),unsigned(data_ov062_0211e10c.words[1]!=0),unsigned(data_ov062_0211e104.words[1]!=0),
        unsigned(s->mdCcAc_c1.hitFlags),unsigned(s->mdCcAc_c1.otherOwner),
        unsigned(s->mdCcAc_c2.hitFlags),unsigned(s->mdCcAc_c2.otherOwner),
        p?unsigned(p->uniqueID):0,p?int(p->mIsAirborne):-1,p?int(p->mVertSpeed):0,
        p?p->mPosX:0,p?p->mPosY:0,p?p->mPosZ:0,
        p?p->mdCcAcPos_c.pos.x:0,p?p->mdCcAcPos_c.pos.y:0,p?p->mdCcAcPos_c.pos.z:0,
        p?int(p->mdCcAcPos_c.radius):0,p?int(p->mdCcAcPos_c.height):0,
        int(s->mdCcAc_c1.radius),int(s->mdCcAc_c1.height),int(s->mdCcAc_c2.radius),int(s->mdCcAc_c2.height));
    std::fflush(file);
}
static_assert(sizeof(data_020a0e68)==48,"native Klepto scratch matrix extent");
static_assert(sizeof(daJango_c)==0x490,"native Klepto allocation");
static_assert(offsetof(daJango_c,mState)==0x42c,"native Klepto state offset");
static_assert(offsetof(daJango_c,mBlendModelAnim)+offsetof(BlendModelAnim,mat4x3)==0x350,"native Klepto model matrix offset");
static_assert(offsetof(daJango_c,mShadowMat)==0x3cc,"native Klepto shadow matrix offset");
static_assert(sizeof(JangoPMF)==8 && sizeof(StateRecord)==16,"native Klepto callback pairs");
static_assert(offsetof(JangoSwoopRec,update)==8 && sizeof(JangoSwoopRec)==20,"native Klepto SWOOP pair and fill");
'''
    return prefix + text + suffix
