"""Host callback/resource adapter for original SANBO head and segments."""
import re
import struct
from battlefield_platform_host import lazy_handles


def transform(root, text):
    text = lazy_handles(text, ('SanboModelFilePtr',))
    old='void ApproachLinear(int &dst, int target, int step);'
    assert text.count(old)==1
    text=text.replace(old,'int ApproachLinear(int &dst, int target, int step);',1)

    anchor = 'int daSanbo_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + """
    static bool ready=false;
    if(!ready){
        pc_sharedfile_handle_construct(&data_ov096_02137b20,0x41b);
        pc_sharedfile_handle_construct(&data_ov096_02137b28,0x41a);
        ready=true;
    }
""", 1)
    anchor='void daSanbo_c::OnTurnIntoEgg(Player &player)\n{'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+r'''
    if(std::getenv("SM64DS_PC_POKEY_TRACE"))
        std::fprintf(stderr,"[native Pokey egg callback] tick=%llu uid=%u actor=%u player=%u\n",
            static_cast<unsigned long long>(ntr::rt_frame()),uniqueID,unsigned(actorID),player.uniqueID);
''',1)
    anchor='    flags = mdCcAc_c.hitFlags;'
    assert text.count(anchor)==1
    text=text.replace(anchor,r'''    if(std::getenv("SM64DS_PC_POKEY_TRACE"))
        std::fprintf(stderr,"[native Pokey collision] tick=%llu uid=%u actor=%u other=%u flags=%08x state=%d\n",
            static_cast<unsigned long long>(ntr::rt_frame()),uniqueID,unsigned(actorID),mdCcAc_c.otherOwner,mdCcAc_c.hitFlags,mState);
'''+anchor,1)
    cfg=(root/'config/arm9/overlays/ov096/delinks.txt').read_text()
    base=int(re.search(r'\.text\s+start:0x([0-9a-f]+)',cfg)[1],16)
    raw=(root/'extracted/overlays/overlay_0096.bin').read_bytes()
    for address in range(0x2137920,0x2137980,8):
        fn,adjust=struct.unpack_from('<II',raw,address-base)
        assert adjust==0
        old=f'extern "C" daSanbo_c::StateFunc data_ov096_{address:08x};'
        assert text.count(old)==1
        method=f'func_ov096_{fn:08x}'
        assert f'daSanbo_c::{method}(' in text
        text=text.replace(old,f'extern "C" daSanbo_c::StateFunc data_ov096_{address:08x} = {{ [](daSanbo_c *self) {{ self->{method}(); }}, 0 }};',1)
    assert text.count('(this->**p)();')==2
    text=text.replace('(this->**p)();','p->call(this);')
    anchor='    func_ov096_02135efc();\n    return 1;\n}\n\n// @symbol _ZN9daSanbo_c6RenderEv'
    assert text.count(anchor)==1
    trace="""    func_ov096_02135efc();
    if(const char *path=std::getenv("SM64DS_PC_POKEY_TRACE")) {
        static FILE *file=nullptr;
        if(!file){file=std::fopen(path,"a");if(file)std::fputs("tick,uid,actor,x,y,z,state,timer,prev,next,scale,hit,other\\n",file);}
        if(file && ntr::rt_frame()%5==0){
            std::fprintf(file,"%llu,%u,%u,%d,%d,%d,%d,%u,%u,%u,%d,%u,%u\\n",
                static_cast<unsigned long long>(ntr::rt_frame()),uniqueID,unsigned(actorID),
                mPosX,mPosY,mPosZ,mState,unsigned(mTimer),mPrevSegment?mPrevSegment->uniqueID:0,
                mNextSegment?mNextSegment->uniqueID:0,mScaleX,mdCcAc_c.hitFlags,mdCcAc_c.otherOwner);
            std::fflush(file);
        }
    }
    return 1;
}

// @symbol _ZN9daSanbo_c6RenderEv"""
    text=text.replace(anchor,trace,1)
    text=text.replace('int daSanbo_c::Render()\n{','int daSanbo_c::Render()\n{\n    pc_render_probe::Scope probe(this,0,&mModel.mat4x3);',1)
    return ('#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n#include "hal/actor_render_probe.h"\n'+text+
        '\nstatic_assert(sizeof(daSanbo_c)==0x3b0,"native Pokey layout");\n'
        'static_assert(sizeof(daSanbo_c::StateFunc)==8,"native Pokey callback slot");\n'
        'static_assert(offsetof(daSanbo_c,mStateFunctions)==0x384,"native Pokey state table");\n')
