"""Validate original snowman profiles and callback order before native adaptation."""
import pathlib
import re
import struct

BODY_RECORDS=(0x02122750,0x02122728,0x02122720,0x02122730,0x02122748,0x02122738,
              0x02122740,0x02122778,0x02122770,0x02122758,0x02122768,0x02122760)
BODY_TARGETS=(0x0211fb7c,0x0211fb14,0x0211faf0,0x0211fa08,0x0211f9c4,0x0211f81c,
              0x0211f804,0x0211f65c,0x0211f63c,0x0211f598,0x0211f578,0x0211f48c)
HEAD_RECORDS=(0x02122874,0x02122854,0x0212286c,0x02122864,
              0x0212285c,0x02122844,0x0212284c,0x0212283c)
HEAD_TARGETS=(0x02120514,0x02120450,0x02120430,0x02120358,
              0x02120308,0x021201d4,0x02120180,0x0212001c)
PROFILES=((0x0212279c,(0x0211fedc,274,133,2,0x82000,0x82000,0x1000000,0x1000000)),
          (0x02122898,(0x021207d4,273,132,3,0x96000,0x96000,0x1194000,0xbb8000)),
          (0x02122954,(0x02120c00,272,131,3,1,0x12c000,0x1000000,0x1000)))

def verify_original(root):
    meta=(root/'config/arm9/overlays/ov072/delinks.txt').read_text()
    base=int(re.search(r'\.text\s+start:0x([\da-f]+)',meta)[1],16)
    data=(root/'extracted/overlays/overlay_0072.bin').read_bytes()
    for address,expected in PROFILES:
        actual=struct.unpack_from('<IHHIiiii',data,address-base)
        if actual!=expected: raise ValueError(f'Snowman profile mismatch at {address:08x}: {actual}')
    for records,targets in ((BODY_RECORDS,BODY_TARGETS),(HEAD_RECORDS,HEAD_TARGETS)):
        for address,target in zip(records,targets):
            if struct.unpack_from('<II',data,address-base)!=(target,0):
                raise ValueError(f'Snowman callback mismatch at {address:08x}')
    pointers=struct.unpack_from('<2I',data,0x02121ffc-base)
    if set(pointers)!={0x02122bcc,0x02122bd4}:
        raise ValueError(f'Head texture pointer table mismatch: {pointers}')
    return pointers

if __name__=='__main__':
    root=pathlib.Path(__file__).resolve().parents[2]
    pointers=verify_original(root)
    print('PASS: three original snowman profiles, twenty callback records, head texture table')
    print('Head texture order:', ', '.join(f'{v:08x}' for v in pointers))

def owned_names():
    return [f'data_ov072_{a:08x}' for a in (0x02122b20,0x02122b40,0x02122b58,0x02122b64,0x02122bc4,0x02122bcc,0x02122bd4,0x02122c00,0x02121ffc)]

def transform(root,text,body):
    verify_original(root)
    cls='daBgSnmBdy_c' if body else 'daBgSnmHed_c'
    pre='#include "common.h"\n#include <cstddef>\n#include "'+cls+'.h"\n#include "SharedFilePtr.h"\n'
    defs='extern "C" {\n'
    handles=((0x02122b20,0x2ad),) if body else ((0x02122bc4,0x2af),(0x02122bcc,0x2b0),(0x02122bd4,0x2ae))
    for a,file in handles: defs+=f'int data_ov072_{a:08x}[2]={{0x{file:x},0}};\n'
    if body:
        text=text.replace('extern SharedFilePtr data_ov072_02122b20;','extern int data_ov072_02122b20[2];')
        text=text.replace('Model::LoadFile(data_ov072_02122b20)','Model::LoadFile(*reinterpret_cast<SharedFilePtr *>(data_ov072_02122b20))')
        text=text.replace('data_ov072_02122b20.Release();','reinterpret_cast<SharedFilePtr *>(data_ov072_02122b20)->Release();')
        defs+='Vector3 data_ov072_02122b40;\nVector3 data_ov072_02122b58;\n'
    else:
        defs+='int data_ov072_02121ffc[2]={reinterpret_cast<int>(data_ov072_02122bd4),reinterpret_cast<int>(data_ov072_02122bcc)};\n'
    methods=[f'{prefix}State{i}' for i in range(6 if body else 4) for prefix in ('Init','')]
    callbacks=''
    for method in methods: callbacks+=f'static int pc_{cls}_{method}({cls} *p) {{ return p->{method}(); }}\n'
    table='02122b64' if body else '02122c00'
    defs+=f'{cls}::StateFunc data_ov072_{table}[]={{'+','.join('{pc_'+cls+'_'+m+',0}' for m in methods)+'};\n}\n'
    if text.count('(this->**func)();')!=2: raise ValueError('Snowman callback call sites changed')
    text=text.replace('(this->**func)();','func->call(this);')
    marker=f'int {cls}::InitResources()\n{{'
    if text.count(marker)!=1: raise ValueError('Snowman init marker changed')
    init='\n    static const bool prepared=[] {\n'
    for a,file in handles: init+=f'        reinterpret_cast<SharedFilePtr *>(data_ov072_{a:08x})->Construct(0x{file:x});\n'
    if body:
        init+='        data_ov072_02122b40.x=-0xad0000; data_ov072_02122b40.y=0x290000; data_ov072_02122b40.z=-0x9d0000;\n        data_ov072_02122b58.x=-0x1004000; data_ov072_02122b58.y=-0x591000; data_ov072_02122b58.z=0x6fe000;\n'
    init+='        return true;\n    }();\n    (void)prepared;\n'
    text=text.replace(marker,marker+init)
    pre+='#include <cstdio>\n#include <cstdlib>\n#include <string>\n#include "ntr/rt.h"\n'
    marker=f'int {cls}::Behavior()\n{{'
    trace=r"""
    if (const char *path=std::getenv("SM64DS_PC_BIG_SNOWMAN_TRACE")) {
        static FILE *file=nullptr;
        if(!file) {
            file=std::fopen((std::string(path)+"SUFFIX").c_str(),"w");
            if(file)std::fputs("tick,uid,state,step,timer,x,y,z,node,checkpoint,joined\n",file);
        }
        if(file && ntr::rt_frame()%5==0) {
            std::fprintf(file,"%llu,%u,%d,%u,%u,%d,%d,%d,%u,%u,%u\n",
                static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),
                int(mStateValue),unsigned(mSubstate),unsigned(mStateTimer),
                int(mPosX),int(mPosY),int(mPosZ),NODE,CHECKPOINT,JOINED);
            std::fflush(file);
        }
    }
"""
    trace=trace.replace('SUFFIX','.body.csv' if body else '.head.csv')
    trace=trace.replace('NODE','unsigned(mPathNode)' if body else '0u')
    trace=trace.replace('CHECKPOINT','unsigned(mPlayerReachedPath)' if body else '0u')
    trace=trace.replace('JOINED','0u' if body else 'unsigned(unk_336)')
    if text.count(marker)!=1: raise ValueError('Snowman trace marker changed')
    text=text.replace(marker,marker+trace)
    fields=('offsetof(daBgSnmBdy_c,mPath)==0x380 && offsetof(daBgSnmBdy_c,mStateValue)==0x394 && sizeof(daBgSnmBdy_c)==0x3a8' if body else
            'offsetof(daBgSnmHed_c,mStateFuncs)==0x328 && offsetof(daBgSnmHed_c,unk_336)==0x336 && sizeof(daBgSnmHed_c)==0x338')
    return pre+text+'\n'+callbacks+defs+f'\nstatic_assert(sizeof({cls}::StateFunc)==8,"snowman callback layout");\nstatic_assert({fields},"snowman native layout");\n'


def audit_native(root,args,named,pe_bytes):
    verify_original(root)
    for cls,table,count in (('daBgSnmBdy_c','02122b64',6),('daBgSnmHed_c','02122c00',4)):
        methods=[f'{p}State{i}' for i in range(count) for p in ('Init','')]
        words=struct.unpack('<'+'I'*(count*4),pe_bytes(args.exe,named('data_ov072_'+table),count*16))
        for i,method in enumerate(methods):
            if words[i*2:i*2+2]!=(named('pc_'+cls+'_'+method),0):
                raise ValueError('Native snowman callback mismatch: '+cls+' '+method)
    for address,file in ((0x02122b20,0x2ad),(0x02122bc4,0x2af),(0x02122bcc,0x2b0),(0x02122bd4,0x2ae)):
        if struct.unpack('<2I',pe_bytes(args.exe,named(f'data_ov072_{address:08x}'),8))!=(file,0):
            raise ValueError('Native snowman resource mismatch')
    if struct.unpack('<2I',pe_bytes(args.exe,named('data_ov072_02121ffc'),8))!=tuple(named(f'data_ov072_{v:08x}') for v in (0x02122bd4,0x02122bcc)):
        raise ValueError('Native head texture pointer order mismatch')
    print('PASS: native snowman callback tables, resource IDs and texture pointers')
