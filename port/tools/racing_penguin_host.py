"""Native ABI adapter for the recovered racing penguin."""
import re
import struct

HANDLES=((0x02113498,0x3fb),(0x02113470,0x406),(0x021134a0,0x408),
         (0x02113478,0x402),(0x02113460,0x401),(0x02113480,0x400),
         (0x02113488,0x403),(0x02113490,0x405),(0x021134a8,0x3fd),
         (0x021134b0,0x404),(0x02113468,0x407))
RECORDS=(0x021132b8,0x02113280,0x021132a8,0x021132b0,0x02113278,0x02113290,
         0x021132c0,0x021132a0,0x02113288,0x02113298,0x02113270,0x021132c8)
TARGETS=(0x021121f8,0x02112168,0x0211213c,0x02111fec,0x02111f54,0x02111dec,
         0x02111d58,0x0211197c,0x02111904,0x021117a8,0x02111754,0x02111558)
TABLES=((0x0211277c,(0x021134a8,0x021134b0,0x02113468)),
        (0x02112788,(0x02113470,0x021134a0,0x02113478,0x02113460,0x02113480,0x02113488,0x02113490)))
VECTORS=((0x021134e8,(-25962657,-23381572,-26155537)),(0x0211353c,(-19464192,0x600000,0)))

def owned_names():
    return [f'data_ov019_{a:08x}' for a,_ in HANDLES+TABLES+VECTORS]+['data_ov019_0211356c']

def verify_original(root):
    meta=(root/'config/arm9/overlays/ov019/delinks.txt').read_text()
    base=int(re.search(r'\.text\s+start:0x([0-9a-f]+)',meta)[1],16)
    data=(root/'extracted/overlays/overlay_0019.bin').read_bytes()
    assert struct.unpack_from('<IHHIiiii',data,0x021132ec-base)==(0x021125bc,259,117,2,0x96000,0x96000,0x2648000,0x2648000)
    for record,target in zip(RECORDS,TARGETS):assert struct.unpack_from('<2I',data,record-base)==(target,0)
    for address,values in TABLES:assert struct.unpack_from('<'+'I'*len(values),data,address-base)==values
    sinit=(root/'src/unnamed/ov019/__sinit_ov019_021127a4.c').read_text()
    for a,f in HANDLES:assert re.search(rf'\(&data_ov019_{a:08x}, 0x{f:x}\)',sinit)
    for a,values in VECTORS:
        for field,value in zip('xyz',values):
            match=re.search(rf'data_ov019_{a:08x}\.{field} = (-?0x[0-9a-f]+|-?\d+);',sinit)
            assert match and int(match[1],0)==value

def transform(root,text):
    verify_original(root)
    def replace(old,new):
        nonlocal text
        assert text.count(old)==1,old[:120]
        text=text.replace(old,new)
    preamble='#include <cstddef>\n#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n#include "daPgRcer_c.h"\n#include "SharedFilePtr.h"\nstruct PcRacerFile { unsigned id; void *file; };\n'
    for address,_ in HANDLES:
        name=f'data_ov019_{address:08x}'
        replace('extern SharedFilePtr '+name+';', 'extern PcRacerFile '+name+';')
    replace('Model::LoadFile(data_ov019_02113498)', 'Model::LoadFile(*reinterpret_cast<SharedFilePtr *>(&data_ov019_02113498))')
    replace('data_ov019_02113498.Release();','reinterpret_cast<SharedFilePtr *>(&data_ov019_02113498)->Release();')
    for address,_ in VECTORS:
        name=f'data_ov019_{address:08x}'
        replace('extern Vector3 '+name+';', 'extern int '+name+'[3];')
        text=text.replace('Vec3_Dist(&'+name+',','Vec3_Dist(reinterpret_cast<Vector3 *>('+name+'),')
    assert text.count('(this->**p)();')==2
    text=text.replace('(this->**p)();','p->call(this);')
    helpers='static void pc_racer_resources_init() { static const bool ready=[] {\n'
    for address,f in HANDLES:helpers+=f' reinterpret_cast<SharedFilePtr *>(&data_ov019_{address:08x})->Construct(0x{f:x});\n'
    helpers+='return true; }(); (void)ready; }\n'
    helpers+=r'''static void pc_racer_trace(daPgRcer_c *a) {
 const char *path=std::getenv("SM64DS_PC_RACING_PENGUIN_TRACE");if(!path||!*path||ntr::rt_frame()%5)return;
 static FILE *f=nullptr;if(!f){f=std::fopen(path,"w");if(f)std::fputs("tick,uid,state,step,x,y,z,node,player_nodes,penguin_nodes,player_finish,penguin_finish,cheat,penguin_won\n",f);}
 if(f){std::fprintf(f,"%llu,%u,%d,%u,%d,%d,%d,%d,%u,%u,%u,%u,%u,%u\n",
 static_cast<unsigned long long>(ntr::rt_frame()),a->uniqueID,a->mAction,unsigned(a->mActionStep),
 a->mPosX,a->mPosY,a->mPosZ,a->mPathNodeIndex,unsigned(a->mPlayerCheckpoints),unsigned(a->mPenguinCheckpoints),
 unsigned(a->mPlayerFinished),unsigned(a->mPenguinFinished),unsigned(a->mPlayerCheated),unsigned(a->mPenguinWon));std::fflush(f);}
}
'''
    replace('// @symbol daPgRcer_c_classInit',helpers+'\n// @symbol daPgRcer_c_classInit')
    replace('int daPgRcer_c::InitResources()\n{','int daPgRcer_c::InitResources()\n{\n    pc_racer_resources_init();')
    replace('int daPgRcer_c::Behavior()\n{','int daPgRcer_c::Behavior()\n{\n    pc_racer_trace(this);')
    wrappers=''
    for target in TARGETS:
        call='a->func_ov019_02112168()' if target==0x02112168 else f'func_ov019_{target:08x}(a)'
        wrappers+=f'extern "C" int pc_racer_{target:08x}(daPgRcer_c *a) {{ return {call}; }}\n'
    defs='extern "C" {\n'
    for address,f in HANDLES:defs+=f'PcRacerFile data_ov019_{address:08x}={{0x{f:x},nullptr}};\n'
    for address,values in TABLES:
        defs+=f'SharedFilePtr *data_ov019_{address:08x}[{len(values)}]={{'+','.join(f'reinterpret_cast<SharedFilePtr *>(&data_ov019_{a:08x})' for a in values)+'};\n'
    for address,values in VECTORS:defs+=f'int data_ov019_{address:08x}[3]={{'+','.join(map(str,values))+'};\n'
    defs+='daPgRcerState data_ov019_0211356c[6]={'+','.join('{{pc_racer_'+f'{TARGETS[i]:08x}'+',0},{pc_racer_'+f'{TARGETS[i+1]:08x}'+',0}}' for i in range(0,12,2))+'};\n}\n'
    checks='static_assert(sizeof(daPgRcer_c)==0x398 && sizeof(daPgRcerState)==16,"racing penguin native layout");\nstatic_assert(offsetof(daPgRcer_c,mStateDesc)==0x370 && offsetof(daPgRcer_c,mAction)==0x374 && offsetof(daPgRcer_c,mPlayerCheated)==0x394,"racing penguin native fields");\n'
    return preamble+text+'\n'+wrappers+defs+checks

def audit_native(root,args,named,pe_bytes):
    verify_original(root)
    for address,f in HANDLES:assert struct.unpack('<2I',pe_bytes(args.exe,named(f'data_ov019_{address:08x}'),8))==(f,0)
    for address,values in TABLES:assert struct.unpack('<'+'I'*len(values),pe_bytes(args.exe,named(f'data_ov019_{address:08x}'),4*len(values)))==tuple(named(f'data_ov019_{a:08x}') for a in values)
    for address,values in VECTORS:assert struct.unpack('<3i',pe_bytes(args.exe,named(f'data_ov019_{address:08x}'),12))==values
    words=struct.unpack('<24I',pe_bytes(args.exe,named('data_ov019_0211356c'),96))
    for i,target in enumerate(TARGETS):assert words[i*2:i*2+2]==(named(f'pc_racer_{target:08x}'),0)
    print('PASS: racing penguin twelve native callbacks, eleven resources, pointer tables and finish/cheat vectors')
