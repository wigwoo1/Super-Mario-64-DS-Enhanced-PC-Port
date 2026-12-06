"""Native ABI/resource adapter for the original three-part Eyerok actor."""
import re
import struct
from battlefield_platform_host import lazy_handles, observe


def transform(root, text):
    kinds=('EyerokModelFilePtr','EyerokAnimationFilePtr','EyerokTextureSequencePtr','EyerokCollisionFilePtr')
    handles=re.findall(r'(Eyerok\w+(?:FilePtr|SequencePtr)) (data_ov066_[0-9a-f]+)\((0x[0-9a-f]+)\);',text)
    assert len(handles)==22,len(handles)
    text=lazy_handles(text,kinds)
    init='\n    static bool ready=false;\n    if(!ready){\n'
    for _,name,fid in handles:
        init+=f'        pc_sharedfile_handle_construct(&{name},{fid});\n'
    init+='        ready=true;\n    }\n'
    anchor='int Eyerok::InitResources()\n{'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+init,1)
    begin=text.index('    unsigned char *c = (unsigned char *)_ZN7fBase_cnwEj(0x874);')
    end=text.index('\n}',begin)
    text=text[:begin]+'    return new Eyerok();'+text[end:]
    # Preserve the ARM two-word handler slot while using an explicit native
    # receiver. Read original records locally; generated tables stay private.
    text=text.replace('typedef int (Eyerok::*EyerokPMF)();','typedef int (*EyerokPMF)(Eyerok *);')
    text=text.replace('struct EyerokState { EyerokPMF enter; EyerokPMF run; };',
        'struct EyerokState { EyerokPMF enter; unsigned enterAdjust; EyerokPMF run; unsigned runAdjust; };')
    text=text.replace('(this->*q->enter)()','q->enter(this)').replace('(this->*st->run)()','st->run(this)')
    cfg=(root/'config/arm9/overlays/ov066/delinks.txt').read_text()
    base=int(re.search(r'\.text\s+start:0x([\da-f]+)',cfg)[1],16)
    raw=(root/'extracted/overlays/overlay_0066.bin').read_bytes()
    for address in range(0x211abe8,0x211ad18,8):
        fn,adjust=struct.unpack_from('<II',raw,address-base)
        assert adjust==0
        name=f'data_ov066_{address:08x}'
        old=f'extern EyerokPMF {name};'
        assert text.count(old)==1
        text=text.replace(old,f'EyerokPMF {name} = [](Eyerok *self) {{ return self->func_ov066_{fn:08x}(); }};')
    text,n=re.subn(r'(EyerokState data_ov066_[0-9a-f]+ = \{ )(data_ov066_[0-9a-f]+), (data_ov066_[0-9a-f]+)( \};)',r'\1\2, 0, \3, 0\4',text)
    assert n==19,n
    text=re.sub(r'extern [^;\n]*_ZN8dActor_c15HugeLandingDustEb[^;]*;', '',text)
    text=text.replace('_ZN8dActor_c15HugeLandingDustEb(this,', 'HugeLandingDust(').replace('_ZN8dActor_c15HugeLandingDustEb((void *)this,', 'HugeLandingDust(')
    anchor='    if (mHitPoints > 0) {'
    assert text.count(anchor)==1
    text=text.replace(anchor,'''    if(std::getenv("SM64DS_PC_BATTLEFIELD_PLATFORM_TRACE"))
        std::fprintf(stderr,"[native Eyerok hit] tick=%llu uid=%u other=%u flags=%08x hp=%d part=%d\\n",
            static_cast<unsigned long long>(ntr::rt_frame()),uniqueID,mdCcAcPos_c.otherOwner,mdCcAcPos_c.hitFlags,int(mHitPoints),int(mPartIdx));
'''+anchor,1)
    text+='\nEyerok::~Eyerok() {}\n'
    text=observe(text,'Eyerok','part,state,hp,phase,timer,substate,armed,hit,other,eye_x,eye_y,eye_z,frame',
        ['int(mPartIdx)','int(reinterpret_cast<uintptr_t>(mState))','int(mHitPoints)','int(data_ov066_0211ae04)','int(mTimer1)','int(mSubState)','int(mdCcAcPos_c.vulnFlags)','int(mdCcAcPos_c.hitFlags)','int(mdCcAcPos_c.otherOwner)','int(mdCcAcPos_c.pos.x)','int(mdCcAcPos_c.pos.y)','int(mdCcAcPos_c.pos.z)','int(mBlendModelAnim.currFrame)'],model='mModel2')
    return text+\
        '\nstatic_assert(sizeof(Eyerok)==0x874,"native Eyerok layout");\nstatic_assert(sizeof(EyerokState)==16,"native Eyerok state slots");\nstatic_assert(offsetof(Eyerok,mMeshCollider2)==0x674,"native Eyerok mesh");\n'
