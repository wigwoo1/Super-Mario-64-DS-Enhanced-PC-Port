"""Host resource initialization for the castle grounds' original animated flags."""
import re, struct

def profile(root):
    config=(root/'config/arm9/overlays/ov009/delinks.txt').read_text()
    base=int(re.search(r'\.text\s+start:0x([0-9a-f]+)',config)[1],16)
    raw=(root/'extracted/overlays/overlay_0009.bin').read_bytes()
    row=struct.unpack_from('<IHHIiiii',raw,0x02113b7c-base)
    assert row[0]==0x021121f0, 'Castle flag factory changed'
    return row[1:]

def transform(text):
    for kind in ('McFlagModelFileHandle','McFlagAnimResFileHandle'):
        pattern=rf'{kind}\((?:unsigned int|u32) (\w+)\) \{{ pc_sharedfile_handle_construct\(this, \1\); \}}'
        text,n=re.subn(pattern,lambda m:f'{kind}(u32 {m[1]}) {{words[0]={m[1]};words[1]=0;}}',text)
        assert n==1,kind
        old=f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}'
        assert text.count(old)==1,kind
        text=text.replace(old,f'~{kind}() {{}}')
    anchor='s32 daMcFlag_c::InitResources()\n{'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+'''
    static bool ready=false;
    if (!ready) {
        data_ov009_02113eb8.Construct(0x68d);
        data_ov009_02113eb0.Construct(0x68e);
        ready=true;
    }
''')
    anchor='s32 daMcFlag_c::Behavior()\n{'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+'''
    static unsigned flagTraceCalls=0;
    if (std::getenv("SM64DS_PC_FLAG_TRACE") && (++flagTraceCalls%120)==0)
        std::fprintf(stderr,"[castle flag] uid=%u frame=%d pos=%d,%d,%d\\n",
            unsigned(uniqueID),int(mModelAnim.currFrame),mPosX,mPosY,mPosZ);
''')
    anchor='s32 daMcFlag_c::Render()\n{'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+'\n    pc_render_probe::Scope probe(this,false,&mModelAnim.mat4x3);')
    return '#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n#include "hal/actor_render_probe.h"\n'+text
