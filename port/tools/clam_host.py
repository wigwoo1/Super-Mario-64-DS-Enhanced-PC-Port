"""Native startup adapters and opt-in observation for original giant clams."""
import re
import struct
from battlefield_platform_host import lazy_handles


def transform(root, text):
    meta=(root/'config/arm9/overlays/ov064/delinks.txt').read_text()
    base=int(re.search(r'\.text\s+start:0x([\da-f]+)',meta)[1],16)
    image=(root/'extracted/overlays/overlay_0064.bin').read_bytes()
    assert struct.unpack_from('<IHHIiiii',image,0x0211c5a4-base)==(
        0x0211ad70,315,313,3,0x60000,0x100000,0x2000000,0)
    text=lazy_handles(text,('ShellModelFilePtr','ShellAnimationFilePtr'))

    def replace(old,new):
        nonlocal text
        assert text.count(old)==1,old
        text=text.replace(old,new,1)

    anchor='int daObjShell_c::InitResources()\n{'
    replace(anchor,anchor+'''
    static const bool ready=[] {
        data_ov064_0211c9c4.Construct(1164);
        data_ov064_0211c9cc.Construct(1166);
        data_ov064_0211c9bc.Construct(1165);
        return true;
    }();
    (void)ready;
''')
    helper=r'''
static void pc_clam_trace(const char *event,daObjShell_c *a,Player *player=nullptr) {
    const char *path=std::getenv("SM64DS_PC_CLAM_TRACE");if(!path||!*path)return;
    if(event[0]=='t' && ntr::rt_frame()%5)return;
    static FILE *file=nullptr;
    if(!file){file=std::fopen(path,"w");if(file)std::fputs("tick,event,uid,actor,x,y,z,state,timer,shut_timer,frame,flags,hit,other,health,alive\n",file);}
    if(file){std::fprintf(file,"%llu,%s,%u,%u,%d,%d,%d,%u,%u,%u,%d,%u,%u,%u,%d,%u\n",
        static_cast<unsigned long long>(ntr::rt_frame()),event,unsigned(a->uniqueID),unsigned(a->actorID),
        a->mPosX,a->mPosY,a->mPosZ,unsigned(a->mState),unsigned(a->mStateTimer),unsigned(a->mShutTimer),
        int(a->mModelAnim.currFrame),unsigned(a->mdCcAc_c.flags),unsigned(a->mdCcAc_c.hitFlags),
        unsigned(a->mdCcAc_c.otherOwner),player?player->GetHealth():-1,unsigned(a->aliveState));std::fflush(file);}
}
'''
    replace('// @symbol daObjShell_c_classInit',helper+'\n// @symbol daObjShell_c_classInit')
    replace('    mState = STATE_SHUT;\n    return 1;',
            '    mState = STATE_SHUT;\n    pc_clam_trace("ready",this);\n    return 1;')
    anchor='int daObjShell_c::Behavior()\n{'
    replace(anchor,anchor+'\n    pc_clam_trace("tick",this);')
    replace('                mState = STATE_LUNGE;',
            '                mState = STATE_LUNGE;\n                pc_clam_trace("open",this);')
    replace('            mState = STATE_SHUT;',
            '            mState = STATE_SHUT;\n            pc_clam_trace("close",this);')
    replace('            mdCcAc_c.flags &= ~1;',
            '            mdCcAc_c.flags &= ~1;\n            pc_clam_trace("collider-on",this);')
    replace('                if (mModelAnim.WillHitFrame(0xf))\n                    mdCcAc_c.flags |= 1;',
            '                if (mModelAnim.WillHitFrame(0xf)) {\n                    mdCcAc_c.flags |= 1;\n'
            '                    pc_clam_trace("collider-off",this);\n                }')
    damage='''                _ZN6Player4HurtERK7Vector3j5Fix12IiEjjj((char *)touched,
                    u.hurtFrom, 2, 0xc000, 1, 0, 1);'''
    replace(damage,'                pc_clam_trace("before-hurt",this,static_cast<Player *>(touched));\n'+damage+
            '\n                pc_clam_trace("after-hurt",this,static_cast<Player *>(touched));')
    anchor='int daObjShell_c::Render()\n{'
    replace(anchor,anchor+'\n    pc_render_probe::Scope probe(this,0,&mModelAnim.mat4x3);')
    text+='''
static_assert(sizeof(daObjShell_c)==0x174,"original clam allocation");
static_assert(offsetof(daObjShell_c,mModelAnim)==0xd4 && offsetof(daObjShell_c,mdCcAc_c)==0x138 &&
              offsetof(daObjShell_c,mState)==0x16c && offsetof(daObjShell_c,mShutTimer)==0x170,"original clam fields");
static_assert(sizeof(ShellModelFilePtr)==8 && sizeof(ShellAnimationFilePtr)==8,"clam resource handles");
'''
    return '#include <cstddef>\n#include <cstdio>\n#include <cstdlib>\n#include "Player.h"\n#include "ntr/rt.h"\n#include "hal/actor_render_probe.h"\n'+text
