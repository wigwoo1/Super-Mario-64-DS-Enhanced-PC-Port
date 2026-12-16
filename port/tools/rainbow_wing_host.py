"""Host initialization for the original Rainbow Ride flapping wing."""
import re, struct

def profile(root):
    config=(root/'config/arm9/overlays/ov036/delinks.txt').read_text()
    base=int(re.search(r'\.text\s+start:0x([0-9a-f]+)',config)[1],16)
    raw=(root/'extracted/overlays/overlay_0036.bin').read_bytes()
    row=struct.unpack_from('<IHHIiiii',raw,0x02113c14-base)
    assert row[0]==0x02111904, 'RC_HANE factory changed'
    return row[1:]

def transform(text):
    kind='RcHaneModelFilePtr'
    pattern=rf'{kind}\((?:unsigned int|u32) (\w+)\) \{{ pc_sharedfile_handle_construct\(this, \1\); \}}'
    text,count=re.subn(pattern,lambda m:f'{kind}(u32 {m[1]}) {{words[0]={m[1]};words[1]=0;}}',text)
    assert count==1, kind
    old=f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}'
    assert text.count(old)==1
    text=text.replace(old,f'~{kind}() {{}}')
    anchor='s32 daObjRc_Hane_c::InitResources()\n{'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+'\n    static bool ready=false;if(!ready){data_ov036_02114070.Construct(1702);ready=true;}')
    anchor='s32 daObjRc_Hane_c::Render()\n{'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+'\n    pc_render_probe::Scope probe(this,false,&mModel.mat4x3);')
    anchor='s32 daObjRc_Hane_c::Behavior()\n{'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+"""
    if (std::getenv("SM64DS_PC_WING_TRACE") && mFrame%8==0)
        std::fprintf(stderr,"[rainbow wing] uid=%u frame=%u x=%d y=%d z=%d ax=%d ay=%d az=%d\\n",
            unsigned(uniqueID),unsigned(mFrame),mPosX,mPosY,mPosZ,int(mAngleX),int(mAngleY),int(mAngleZ));
    """)
    return '#include <cstdio>\n#include <cstdlib>\n#include "hal/actor_render_probe.h"\n'+text
