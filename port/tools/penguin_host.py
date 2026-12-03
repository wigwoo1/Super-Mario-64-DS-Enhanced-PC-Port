"""Native ABI adapters for the original baby and mother penguins."""
import re
import struct

BABY_RECORDS=(0x021229fc,0x02122a14,0x02122a4c,0x02122a0c,0x02122a44,0x02122a3c,
              0x02122a34,0x02122a2c,0x02122a04,0x02122a1c,0x021229f4,0x02122a24)
BABY_TARGETS=(0x02121c94,0x02121a84,0x02121a28,0x021218dc,0x02121890,0x021217ac,
              0x02121758,0x02121670,0x02121640,0x021214dc,0x02121368,0x021212c0)
MOTHER_RECORDS=(0x0211394c,0x02113974,0x02113954,0x02113964,0x0211395c,0x0211396c)
MOTHER_TARGETS=(0x021122ec,0x02112234,0x021121dc,0x02111fac,0x02111f1c,0x02111e28)
BABY_HANDLES=((0x02122cb4,0x3ff),(0x02122c9c,0x406),(0x02122cbc,0x408),
              (0x02122c94,0x400),(0x02122cac,0x403),(0x02122ca4,0x405))
MOTHER_HANDLES=((0x02113c00,0x3fb),(0x02113bf0,0x406),(0x02113c08,0x408),
                (0x02113bf8,0x3fd),(0x02113be8,0x407))
MOTHER_TABLES=((0x02112c04,(0x02113bf8,0x02113be8)),
               (0x02112c0c,(0x02113bf0,0x02113c08)))
CARRY=(0x1c000,0,0x1e000,0x1c000,0,0x1e000,0x2b000,0,0x1e000,0x30000,0,0x32000)

def owned_names():
    return ([f'data_ov072_{a:08x}' for a,_ in BABY_HANDLES]+
            [f'data_ov018_{a:08x}' for a,_ in MOTHER_HANDLES]+
            ['data_ov072_02122004','data_ov072_02122d3c','data_ov072_02122d6c',
             'data_ov018_02113c4c']+
            [f'data_ov018_{a:08x}' for a,_ in MOTHER_TABLES])

def verify_original(root):
    for n,address,profile,records,targets in (
        (72,0x02122a6c,(0x02121fac,256,114,0x808282,0x28000,0x28000,0x1000000,0x1000000),BABY_RECORDS,BABY_TARGETS),
        (18,0x02113998,(0x0211267c,257,115,3,0xa0000,0x96000,0x1000000,0xaf0000),MOTHER_RECORDS,MOTHER_TARGETS)):
        meta=(root/f'config/arm9/overlays/ov{n:03d}/delinks.txt').read_text()
        base=int(re.search(r'\.text\s+start:0x([\da-f]+)',meta)[1],16)
        image=(root/f'extracted/overlays/overlay_{n:04d}.bin').read_bytes()
        assert struct.unpack_from('<IHHIiiii',image,address-base)==profile
        for record,target in zip(records,targets):
            assert struct.unpack_from('<II',image,record-base)==(target,0)
        if n==72:
            assert struct.unpack_from('<5I',image,0x02122004-base)==tuple(a for a,_ in BABY_HANDLES[1:])
        else:
            for address,targets in MOTHER_TABLES:
                assert struct.unpack_from('<2I',image,address-base)==targets
    sinit=(root/'src/unnamed/ov072/__sinit_ov072_02122414.c').read_text()
    for a,file_id in BABY_HANDLES:
        assert re.search(rf'\(&data_ov072_{a:08x}, 0x{file_id:x}\)',sinit)

def audit_native(root,args,named,pe_bytes):
    verify_original(root)
    for overlay,handles in ((72,BABY_HANDLES),(18,MOTHER_HANDLES)):
        for a,file_id in handles:
            assert struct.unpack('<2I',pe_bytes(args.exe,named(f'data_ov{overlay:03d}_{a:08x}'),8))==(file_id,0)
    for name,prefix,targets in (('data_ov072_02122d6c','pc_pg_baby_',BABY_TARGETS),
                                ('data_ov018_02113c4c','pc_pg_mother_',MOTHER_TARGETS)):
        words=struct.unpack('<'+'I'*(len(targets)*2),pe_bytes(args.exe,named(name),len(targets)*8))
        for i,target in enumerate(targets):
            assert words[i*2:i*2+2]==(named(prefix+f'{target:08x}'),0)
    assert struct.unpack('<12i',pe_bytes(args.exe,named('data_ov072_02122d3c'),48))==CARRY
    assert struct.unpack('<5I',pe_bytes(args.exe,named('data_ov072_02122004'),20))==tuple(
        named(f'data_ov072_{a:08x}') for a,_ in BABY_HANDLES[1:])
    for address,targets in MOTHER_TABLES:
        assert struct.unpack('<2I',pe_bytes(args.exe,named(f'data_ov018_{address:08x}'),8))==tuple(
            named(f'data_ov018_{target:08x}') for target in targets)
    print('PASS: baby/mother penguin profiles, eleven original resource IDs, eighteen state callbacks and four carry offsets')

def transform(root,text,baby):
    verify_original(root)
    def replace(old,new):
        nonlocal text
        assert text.count(old)==1,old[:120]
        text=text.replace(old,new)
    cls='daPgBby_c' if baby else 'daPgMthr_c'
    targets=BABY_TARGETS if baby else MOTHER_TARGETS
    overlay=72 if baby else 18
    prefix='pc_pg_baby_' if baby else 'pc_pg_mother_'
    handles=BABY_HANDLES if baby else MOTHER_HANDLES
    preamble='#include <cstddef>\n#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n#include "hal/actor_render_probe.h"\n'
    if baby:
        replace('extern SharedFilePtr data_ov072_02122cb4;',
                'extern PcPenguinFile data_ov072_02122cb4;')
        for a,_ in BABY_HANDLES[1:]:
            name=f'data_ov072_{a:08x}'
            replace(f'extern int {name}[];',f'extern PcPenguinFile {name};')
            text=text.replace(f'{name}[1]',f'(int){name}.file')
        replace('Model::LoadFile(data_ov072_02122cb4)',
                'Model::LoadFile(*reinterpret_cast<SharedFilePtr *>(&data_ov072_02122cb4))')
        replace('data_ov072_02122cb4.Release();',
                'reinterpret_cast<SharedFilePtr *>(&data_ov072_02122cb4)->Release();')
        replace('extern Vector3 data_ov072_02122d3c[];', 'extern int data_ov072_02122d3c[12];')
        replace('UpdateCarry(*mCarrier, data_ov072_02122d3c[idx])',
                'UpdateCarry(*mCarrier, reinterpret_cast<Vector3 *>(data_ov072_02122d3c)[idx])')
        assert text.count('(this->**step)();')==2
        text=text.replace('(this->**step)();','step->call(this);')
        preamble+='''#include "daPgBby_c.h"
#include "SharedFilePtr.h"
struct PcPenguinFile { int id; void *file; };
'''
        defs='extern "C" {\n'
        for a,file_id in handles:defs+=f'PcPenguinFile data_ov072_{a:08x}={{0x{file_id:x},nullptr}};\n'
        defs+='SharedFilePtr *data_ov072_02122004[5]={'+','.join(
            f'reinterpret_cast<SharedFilePtr *>(&data_ov072_{a:08x})' for a,_ in handles[1:])+'};\n'
        defs+='int data_ov072_02122d3c[12]={'+','.join(str(x) for x in CARRY)+'};\n'
        table='daPgBby_c::State data_ov072_02122d6c[6]'
        type_assert='sizeof(daPgBby_c::StateFunc)==8 && sizeof(daPgBby_c::State)==16'
        size=0x370
        fields='offsetof(daPgBby_c,mState)==0x35c && offsetof(daPgBby_c,mCarrier)==0x360 && offsetof(daPgBby_c,mStateId)==0x368'
    else:
        for typename in ('PgMthrModelFileHandle','PgMthrAnimFileResHandle','PgMthrTexSeqFileHandle'):
            original=f'    {typename}(unsigned int fileID);\n    ~{typename}();'
            host=(f'    {typename}(unsigned int fileID) {{ pc_sharedfile_handle_construct(this, fileID); }}\n'
                  f'    ~{typename}() {{ pc_sharedfile_handle_destroy(this); }}')
            replace(host if host in text else original,'')
        replace('''struct PgMthrState {
    int (daPgMthr_c::*enter)();
    int (daPgMthr_c::*update)();
};''','''struct PgMthrState {
    struct Callback { int (*call)(daPgMthr_c *); int adjustment; };
    Callback enter,update;
};''')
        replace('typedef void (daPgMthr_c::*PMF)();','typedef PgMthrState::Callback PMF;')
        replace('(self->* *enter)();','enter->call(self);')
        replace('(self->* *update)();','update->call(self);')
        for a,file_id in handles:
            name=f'data_ov018_{a:08x}'
            typename=('PgMthrModelFileHandle' if a==0x02113c00 else
                      'PgMthrTexSeqFileHandle' if a in (0x02113bf8,0x02113be8) else 'PgMthrAnimFileResHandle')
            replace(f'{typename} {name}(0x{file_id:x});',f'extern "C" {typename} {name};')
        text,count=re.subn(r'PgMthrState data_ov018_02113c4c\[3\] = \{.*?\n\};',
                          'extern "C" PgMthrState data_ov018_02113c4c[3];',text,count=1,flags=re.S)
        assert count==1
        defs='extern "C" {\n'
        for a,file_id in handles:
            typename=('PgMthrModelFileHandle' if a==0x02113c00 else
                      'PgMthrTexSeqFileHandle' if a in (0x02113bf8,0x02113be8) else 'PgMthrAnimFileResHandle')
            defs+=f'{typename} data_ov018_{a:08x}={{{{}},0x{file_id:x},nullptr}};\n'
        # Keep decl_common's original int[] spelling for the BCA table. Each
        # Win32 word is a native handle address, never an untranslated DS pointer.
        defs+='SharedFilePtr *data_ov018_02112c04[2]={'+','.join(
            f'reinterpret_cast<SharedFilePtr *>(&data_ov018_{a:08x})' for a in MOTHER_TABLES[0][1])+'};\n'
        defs+='int data_ov018_02112c0c[2]={'+','.join(
            f'reinterpret_cast<int>(&data_ov018_{a:08x})' for a in MOTHER_TABLES[1][1])+'};\n'
        table='PgMthrState data_ov018_02113c4c[3]'
        type_assert='sizeof(PgMthrState::Callback)==8 && sizeof(PgMthrState)==16'
        size=0x38c
        fields='offsetof(daPgMthr_c,mState)==0x370 && offsetof(daPgMthr_c,mPlayer)==0x374 && offsetof(daPgMthr_c,mGaveStar)==0x386'
    callbacks=''
    for target in targets:
        method=f'func_ov{overlay:03d}_{target:08x}'
        callbacks+=f'static int {prefix}{target:08x}({cls} *a) {{ return a->{method}(); }}\n'
    defs+=table+'={'+','.join('{{'+prefix+f'{targets[i]:08x}'+',0},{'+prefix+f'{targets[i+1]:08x}'+',0}}' for i in range(0,len(targets),2))+'};\n}\n'
    lazy='static void pc_penguin_resources_init() {\n static const bool ready=[] {\n'
    for a,file_id in handles:
        lazy+=f'  reinterpret_cast<SharedFilePtr *>(&data_ov{overlay:03d}_{a:08x})->Construct(0x{file_id:x});\n'
    lazy+='  return true; }(); (void)ready;\n}\n'
    if baby:
        trace='''static void pc_penguin_trace(const char *event,daPgBby_c *a) {
 const char *path=std::getenv("SM64DS_PC_PENGUIN_BABY_TRACE");if(!path||!*path)return;
 static const unsigned interval=[] { const char *v=std::getenv("SM64DS_PC_PENGUIN_TRACE_INTERVAL");
  if(!v||!*v)return 5u;char *end=nullptr;unsigned n=unsigned(std::strtoul(v,&end,10));
  return end&&!*end&&n>=1&&n<=60?n:5u; }();
 if(event[0]=='t' && ntr::rt_frame()%interval)return;
 static FILE *f=nullptr;if(!f){f=std::fopen(path,"w");if(f)std::fputs("tick,event,uid,param,state,step,x,y,z,flags,hit,other,carrier,mother\\n",f);}
 if(f){std::fprintf(f,"%llu,%s,%u,%u,%d,%u,%d,%d,%d,%u,%u,%u,%p,%p\\n",
  static_cast<unsigned long long>(ntr::rt_frame()),event,a->uniqueID,unsigned(a->param1),a->mStateId,
  unsigned(a->mSubState),a->mPosX,a->mPosY,a->mPosZ,unsigned(a->mFlags),unsigned(a->mCylClsn.hitFlags),
  unsigned(a->mCylClsn.otherOwner),static_cast<void *>(a->mCarrier),static_cast<void *>(a->mMother));std::fflush(f);}
}
'''
        signature='s32 daPgBby_c::'
        replace('    func_ov072_021210c4();\n    return 1;','    func_ov072_021210c4();\n    pc_penguin_trace("ready",this);\n    return 1;')
        replace('    mModelAnim.Render((Vector3 *)&mScaleX);','    { pc_render_probe::Scope probe(this,0,&mModelAnim.mat4x3); mModelAnim.Render((Vector3 *)&mScaleX); }')
    else:
        trace='''static void pc_penguin_trace(const char *event,daPgMthr_c *a) {
 const char *path=std::getenv("SM64DS_PC_PENGUIN_MOTHER_TRACE");if(!path||!*path)return;
 static const unsigned interval=[] { const char *v=std::getenv("SM64DS_PC_PENGUIN_TRACE_INTERVAL");
  if(!v||!*v)return 5u;char *end=nullptr;unsigned n=unsigned(std::strtoul(v,&end,10));
  return end&&!*end&&n>=1&&n<=60?n:5u; }();
 if(event[0]=='t' && ntr::rt_frame()%interval)return;
 static FILE *f=nullptr;if(!f){f=std::fopen(path,"w");if(f)std::fputs("tick,event,uid,param,state,x,y,z,flags,hit,other,player,gave_star,holding_baby,message,talk_step,talk_timer\\n",f);}
 if(f){std::fprintf(f,"%llu,%s,%u,%u,%d,%d,%d,%d,%u,%u,%u,%p,%u,%u,%d,%u,%u\\n",
  static_cast<unsigned long long>(ntr::rt_frame()),event,a->uniqueID,unsigned(a->param1),a->unk_37c,
  a->mPosX,a->mPosY,a->mPosZ,unsigned(a->mFlags),unsigned(a->mdCcAc_c.hitFlags),unsigned(a->mdCcAc_c.otherOwner),
  static_cast<void *>(a->mPlayer),unsigned(a->mGaveStar),unsigned(a->mHoldingBaby),int(a->mMessageId),
  unsigned(a->mTalkStep),unsigned(a->mTalkTimer));std::fflush(f);}
}
'''
        signature='int daPgMthr_c::'
        replace('    mPlayer = 0;\n    func_ov018_02111d28();\n    return 1;\n}', '    mPlayer = 0;\n    func_ov018_02111d28();\n    pc_penguin_trace("ready",this);\n    return 1;\n}')
        replace('    mModelAnim.Model::Render(0);','    { pc_render_probe::Scope probe(this,0,&mModelAnim.mat4x3); mModelAnim.Model::Render(0); }')
    # Insert helpers after resource/type declarations and before the typed factory.
    factory='// @symbol '+('daPgBby_c_classInit' if baby else 'daPgMthr_c_classInit')
    replace(factory,lazy+trace+'\n'+factory)
    replace(signature+'InitResources()\n{',signature+'InitResources()\n{\n    pc_penguin_resources_init();')
    replace(signature+'Behavior()\n{',signature+'Behavior()\n{\n    pc_penguin_trace("tick",this);')
    replace(signature+'CleanupResources()\n{',signature+'CleanupResources()\n{\n    pc_penguin_trace("cleanup",this);')
    return (preamble+text+'\n'+callbacks+defs+
            f'\nstatic_assert(sizeof({cls})==0x{size:x},"original penguin allocation");\n'+
            f'static_assert({type_assert},"original penguin state strides");\n'+
            f'static_assert({fields},"original penguin fields");\n')
