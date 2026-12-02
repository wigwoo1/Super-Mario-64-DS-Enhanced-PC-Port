"""Original regular Piranha Plant: native callbacks and canonical resources."""
import re
import struct

HANDLES=((0x02130dfc,0x3d3),(0x02130e14,0x3cf),(0x02130e24,0x3d0),
         (0x02130e0c,0x3d4),(0x02130df4,0x3d5),(0x02130e04,0x3d1),(0x02130e1c,0x3d2))
STATES=(('StateWait',0x02130bb4),('StateSleep',0x02130ba4),('StateBite',0x02130bbc),
        ('StateWake',0x02130bac),('StateDoze',0x02130bc4),('StateDie',0x02130bcc),
        ('StateShrink',0x02130bdc),('StateGone',0x02130bd4),('StateRegrow',0x02130be4))
TABLE=(0x02130e14,0x02130e24,0x02130e0c,0x02130df4,0x02130e04,0x02130e1c)
OWNED=tuple(f'data_ov084_{a:08x}' for a,_ in HANDLES)+('data_ov084_021302f4','data_ov084_02130e80')

def audit_native(root,args,named,pe_bytes):
    verify_original(root)
    for address,file_id in HANDLES:
        actual=struct.unpack('<2I',pe_bytes(args.exe,named(f'data_ov084_{address:08x}'),8))
        if actual!=(file_id,0):
            raise ValueError(f'Piranha resource {address:08x}: wrong original ID or premature pointer')
    native=struct.unpack('<6I',pe_bytes(args.exe,named('data_ov084_021302f4'),24))
    if native!=tuple(named(f'data_ov084_{address:08x}') for address in TABLE):
        raise ValueError('Piranha animation pointer order or canonical handles changed')
    native=struct.unpack('<18I',pe_bytes(args.exe,named('data_ov084_02130e80'),72))
    for i in range(9):
        if native[i*2:i*2+2]!=(named(f'pc_piranha_state_{i}'),0):
            raise ValueError(f'Piranha state{i}: wrong native callback or descriptor stride')
    print('PASS: regular Piranha profile, seven original resource IDs, six canonical animation pointers and nine native state descriptors')

def verify_original(root):
    meta=(root/'config/arm9/overlays/ov084/delinks.txt').read_text()
    base=int(re.search(r'\.text\s+start:0x([\da-f]+)',meta)[1],16)
    image=(root/'extracted/overlays/overlay_0084.bin').read_bytes()
    profile=struct.unpack_from('<IHHIiiii',image,0x02130c04-base)
    assert profile==(0x02130110,250,108,0x10000002,0x64000,0xc8000,0x1000000,0x1000000)
    assert struct.unpack_from('<6I',image,0x021302f4-base)==TABLE
    symbols=(root/'config/arm9/overlays/ov084/symbols.txt').read_text()
    for method,address in STATES:
        target,adjust=struct.unpack_from('<II',image,address-base)
        symbol=f'_ZN7daPkn_c{len(method)}{method}Ev'
        assert re.search(rf'^{symbol} .*addr:0x{target:08x}$',symbols,re.M),symbol
        assert adjust==0
    init=(root/'src/unnamed/ov084/__sinit_ov084_02130654.c').read_text()
    for address,file_id in HANDLES:
        assert re.search(rf'(?:func_02017acc|_ZN13SharedFilePtr9ConstructEj)\(data_ov084_{address:08x}, 0x{file_id:x}\)',init)

def transform(root,text):
    verify_original(root)
    def replace(old,new):
        nonlocal text
        assert text.count(old)==1,old
        text=text.replace(old,new)
    replace('typedef void (daPkn_c::*PknStatePMF)();',
            'struct PknStatePMF { void (*call)(daPkn_c *); int adjustment; };')
    replace('(this->*data_ov084_02130e80[old])();','data_ov084_02130e80[old].call(this);')
    for address,_ in HANDLES:
        text=text.replace(f'extern PknSharedFile data_ov084_{address:08x};',f'extern "C" PknSharedFile data_ov084_{address:08x};')
    replace('extern PknSharedFile data_ov002_0210da38;', 'extern "C" PknSharedFile data_ov002_0210da38;')
    replace('extern SharedFilePtr *data_ov084_021302f4[];', 'extern "C" SharedFilePtr *data_ov084_021302f4[];')
    replace('struct PknSharedFile { int id; void *file; };',
            'struct PknSharedFile { int id; void *file; };\nextern "C" PknSharedFile data_ov084_02130e04;\nextern "C" PknSharedFile data_ov084_02130e1c;')
    setup='extern "C" void pc_piranha_resources_init() {\n    static const bool ready=[] {\n'
    for address,file_id in HANDLES:
        setup+=f'        reinterpret_cast<SharedFilePtr *>(&data_ov084_{address:08x})->Construct(0x{file_id:x});\n'
    setup+='        return true;\n    }();\n    (void)ready;\n}\n'
    trace=r'''
static void pc_piranha_trace(const char *event,daPkn_c *a) {
    const char *path=std::getenv("SM64DS_PC_PIRANHA_TRACE");if(!path||!*path)return;
    if(event[0]=='t' && ntr::rt_frame()%5)return;
    static FILE *file=nullptr;
    if(!file){file=std::fopen(path,"w");if(file)std::fputs("tick,event,uid,state,timer,x,y,z,scale,clsn,closest,dist,hit1,hit2,headhit,alive\n",file);}
    if(file){std::fprintf(file,"%llu,%s,%u,%d,%u,%d,%d,%d,%d,%u,%u,%d,%u,%u,%u,%u\n",
        static_cast<unsigned long long>(ntr::rt_frame()),event,a->uniqueID,a->mState,
        unsigned(static_cast<unsigned short>(a->mStateTimer)),a->mPosX,a->mPosY,a->mPosZ,a->mScaleX,
        unsigned(a->mClsnEnabled),a->mClosestPlayer?a->mClosestPlayer->uniqueID:0,a->mPlayerDist,
        unsigned(a->mdCcAc_c1.hitFlags),unsigned(a->mdCcAc_c2.hitFlags),unsigned(a->mdCcAcPos_c.hitFlags),unsigned(a->aliveState));std::fflush(file);}
}
'''
    replace('// @symbol daPkn_c_classInit',setup+trace+'\n// @symbol daPkn_c_classInit')
    replace('int daPkn_c::InitResources()\n{','int daPkn_c::InitResources()\n{\n    pc_piranha_resources_init();')
    replace('    _ZN9ModelAnim7SetAnimEP8BCA_Filei5Fix12IiEj(&mModelAnim, data_ov084_02130df4.file, 0, 0x1000, 0);\n    return 1;',
            '    _ZN9ModelAnim7SetAnimEP8BCA_Filei5Fix12IiEj(&mModelAnim, data_ov084_02130df4.file, 0, 0x1000, 0);\n    pc_piranha_trace("ready",this);\n    return 1;')
    replace('int daPkn_c::Behavior()\n{','int daPkn_c::Behavior()\n{\n    pc_piranha_trace("tick",this);')
    replace('    if (old != cur) {','    if (old != cur) {\n        pc_piranha_trace("state",this);')
    replace('int daPkn_c::CleanupResources()\n{','int daPkn_c::CleanupResources()\n{\n    pc_piranha_trace("cleanup",this);')
    replace('    mModelAnim.Render((Vector3 *)&mScaleX);',
            '    { pc_render_probe::Scope probe(this,0,&mModelAnim.mat4x3); mModelAnim.Render((Vector3 *)&mScaleX); }')
    replace('        mModel.Render(&mBubbleScale);',
            '        { pc_render_probe::Scope probe(this,1,&mModel.mat4x3); mModel.Render(&mBubbleScale); }')
    definitions='\n'
    for i,(method,_) in enumerate(STATES):
        definitions+=f'static void pc_piranha_state_{i}(daPkn_c *a) {{ a->{method}(); }}\n'
    definitions+='extern "C" {\n'
    for address,file_id in HANDLES:
        definitions+=f'PknSharedFile data_ov084_{address:08x}={{0x{file_id:x},nullptr}};\n'
    definitions+='SharedFilePtr *data_ov084_021302f4[6]={'+','.join(f'reinterpret_cast<SharedFilePtr *>(&data_ov084_{a:08x})' for a in TABLE)+'};\n'
    definitions+='PknStatePMF data_ov084_02130e80[9]={'+','.join(f'{{pc_piranha_state_{i},0}}' for i in range(9))+'};\n}\n'
    definitions+='static_assert(sizeof(daPkn_c)==0x47c,"original Piranha allocation");\nstatic_assert(sizeof(PknStatePMF)==8,"original Piranha descriptor stride");\nstatic_assert(offsetof(daPkn_c,mState)==0x458 && offsetof(daPkn_c,mLoopSoundHandle)==0x478,"original Piranha state fields");\n'
    return '#include <cstddef>\n#include <cstdint>\n#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n#include "hal/actor_render_probe.h"\n'+text+definitions
