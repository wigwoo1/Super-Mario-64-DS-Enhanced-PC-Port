"""Bind the original Scuttlebug profile, resources and ARM state descriptors."""
import re
import struct

STATES = (
    (0x02122b88, 0x02120200), (0x02122b80, 0x021201b4),
    (0x02122b68, 0x02120130), (0x02122b70, 0x02120028),
    (0x02122b78, 0x0211ff84), (0x02122b60, 0x0211fee4),
    (0x02122be8, 0x0211fe38), (0x02122be0, 0x0211fd58),
    (0x02122bd8, 0x0211fcd4), (0x02122bd0, 0x0211fc60),
    (0x02122bc8, 0x0211fbf4), (0x02122bc0, 0x0211fb24),
    (0x02122bb8, 0x0211fb0c), (0x02122b90, 0x0211fa54),
    (0x02122bb0, 0x0211f8d0), (0x02122ba8, 0x0211f7d4),
    (0x02122ba0, 0x0211f6f8), (0x02122b98, 0x0211f694),
)
HANDLES = ((0x02122f80, 0x425), (0x02122f88, 0x426))


def verify_original(root):
    meta = (root / 'config/arm9/overlays/ov071/delinks.txt').read_text()
    base = int(re.search(r'\.text\s+start:0x([\da-f]+)', meta)[1], 16)
    rom = (root / 'extracted/overlays/overlay_0071.bin').read_bytes()
    symbols = (root / 'config/arm9/overlays/ov071/symbols.txt').read_text()
    assert struct.unpack_from('<IHHIiiii', rom, 0x02122c08-base) == (
        0x02120618, 255, 113, 0x10000007, 0x32000, 0x46000, 0x1000000, 0x7d0000)
    for record, target in STATES:
        assert struct.unpack_from('<II', rom, record-base) == (target, 0)
        method = f'func_ov071_{target:08x}'
        symbol = f'_ZN10Scuttlebug{len(method)}{method}Ev'
        assert re.search(rf'^{symbol} .*addr:0x{target:08x}$', symbols, re.M), symbol
    source = (root / 'src/actors/Scuttlebug.cpp').read_text()
    records = re.search(r'PMF data_ov071_02122fa8\[18\] = \{(.*?)\};', source, re.S)[1]
    assert tuple(int(x, 16) for x in re.findall(r'data_ov071_([0-9a-f]+)', records)) == tuple(r for r, _ in STATES)
    for address, file_id in HANDLES:
        assert re.search(rf'data_ov071_{address:08x}\(0x{file_id:x}\)', source)


def audit_native(root, args, named, pe_bytes):
    verify_original(root)
    for address, file_id in HANDLES:
        actual = struct.unpack('<2I', pe_bytes(args.exe, named(f'data_ov071_{address:08x}'), 8))
        if actual != (file_id, 0):
            raise ValueError(f'Scuttlebug resource {address:08x}: incorrect original ID or pointer')
    words = struct.unpack('<36I', pe_bytes(args.exe, named('data_ov071_02122fa8'), 144))
    for i in range(18):
        if words[2*i:2*i+2] != (named(f'pc_scuttlebug_state_{i}'), 0):
            raise ValueError(f'Scuttlebug descriptor {i}: wrong native target/stride')
    print('PASS: Scuttlebug profile, two original resource IDs and all eighteen original state callbacks bind natively')


def transform(root, text):
    verify_original(root)

    def replace(old, new):
        nonlocal text
        assert text.count(old) == 1, old
        text = text.replace(old, new)

    replace('typedef void (Scuttlebug::*PMF)();',
            'struct PMF { void (*call)(Scuttlebug *); int adjustment; };')
    assert text.count('(this->**p)();') == 2
    text = text.replace('(this->**p)();', 'p->call(this);')
    for typename in ('ScuttlebugModelFilePtr', 'ScuttlebugAnimFileHandle'):
        # hostgen runs first and supplies generic wrapper bodies. These handles
        # instead use canonical zero-pointer storage and lazy FS initialization.
        original = f'    {typename}(unsigned int id);\n    ~{typename}();\n'
        host = (f'    {typename}(unsigned int id) {{ pc_sharedfile_handle_construct(this, id); }}\n'
                f'    ~{typename}() {{ pc_sharedfile_handle_destroy(this); }}\n')
        replace(host if host in text else original, '')
    replace('ScuttlebugModelFilePtr   data_ov071_02122f80(0x425);',
            'extern "C" ScuttlebugModelFilePtr data_ov071_02122f80;')
    replace('ScuttlebugAnimFileHandle data_ov071_02122f88(0x426);',
            'extern "C" ScuttlebugAnimFileHandle data_ov071_02122f88;')
    text, count = re.subn(r'PMF data_ov071_02122fa8\[18\] = \{.*?\n\};',
                         'extern "C" PMF data_ov071_02122fa8[18];', text, count=1, flags=re.S)
    assert count == 1
    text, count = re.subn(r'extern "C" int \*daSpd_c_classInit\(void\)\n\{.*?\n\}',
                         'extern "C" Scuttlebug *daSpd_c_classInit(void)\n{\n    return new Scuttlebug();\n}',
                         text, count=1, flags=re.S)
    assert count == 1

    helpers = r'''
static void pc_scuttlebug_resources_init() {
    static const bool ready=[] {
        data_ov071_02122f80.Construct(0x425);
        data_ov071_02122f88.Construct(0x426);
        return true;
    }();
    (void)ready;
}
static void pc_scuttlebug_trace(const char *event,Scuttlebug *a) {
    const char *path=std::getenv("SM64DS_PC_SCUTTLEBUG_TRACE");if(!path||!*path)return;
    if(event[0]=='t' && ntr::rt_frame()%5)return;
    static FILE *file=nullptr;
    if(!file){file=std::fopen(path,"w");if(file)std::fputs("tick,event,uid,param,state,timer,x,y,z,coins,hit,alive\n",file);}
    if(file){std::fprintf(file,"%llu,%s,%u,%u,%d,%u,%d,%d,%d,%u,%u,%u\n",
        static_cast<unsigned long long>(ntr::rt_frame()),event,a->uniqueID,unsigned(a->param1),
        a->mState,unsigned(a->mTimer),a->mPosX,a->mPosY,a->mPosZ,unsigned(a->mCoinCount),
        unsigned(a->mdCcAc_c.hitFlags),unsigned(a->aliveState));std::fflush(file);}
}
'''
    replace('// @symbol daSpd_c_classInit', helpers+'\n// @symbol daSpd_c_classInit')
    replace('int Scuttlebug::InitResources()\n{',
            'int Scuttlebug::InitResources()\n{\n    pc_scuttlebug_resources_init();')
    replace('    *(Matrix4x3 *)mShadowMtx = IDENTITY_MATRIX4X3;\n    func_ov071_0211f524();',
            '    *(Matrix4x3 *)mShadowMtx = IDENTITY_MATRIX4X3;\n    func_ov071_0211f524();\n    pc_scuttlebug_trace("ready",this);')
    replace('int Scuttlebug::Behavior()\n{',
            'int Scuttlebug::Behavior()\n{\n    pc_scuttlebug_trace("tick",this);')
    replace('int Scuttlebug::CleanupResources()\n{',
            'int Scuttlebug::CleanupResources()\n{\n    pc_scuttlebug_trace("cleanup",this);')
    replace('void Scuttlebug::OnTurnIntoEgg(Player &player)\n{',
            'void Scuttlebug::OnTurnIntoEgg(Player &player)\n{\n    pc_scuttlebug_trace("egg",this);')
    replace('    func_ov071_021202b4();',
            '    func_ov071_021202b4();\n    pc_scuttlebug_trace("state",this);')
    replace('    mModelAnim.Render(0);',
            '    { pc_render_probe::Scope probe(this,0,&mModelAnim.mat4x3); mModelAnim.Render(0); }')

    definitions = '\n'
    for i, (_, target) in enumerate(STATES):
        definitions += f'static void pc_scuttlebug_state_{i}(Scuttlebug *a) {{ a->func_ov071_{target:08x}(); }}\n'
    definitions += 'extern "C" {\n'
    definitions += 'ScuttlebugModelFilePtr data_ov071_02122f80={{},0x425,nullptr};\n'
    definitions += 'ScuttlebugAnimFileHandle data_ov071_02122f88={{},0x426,nullptr};\n'
    definitions += 'PMF data_ov071_02122fa8[18]={'+','.join(f'{{pc_scuttlebug_state_{i},0}}' for i in range(18))+'};\n}\n'
    definitions += '''static_assert(sizeof(Scuttlebug)==0x3ac,"original Scuttlebug allocation");
static_assert(sizeof(PMF)==8 && sizeof(ScuttlebugStateRow)==16,"original Scuttlebug state strides");
static_assert(sizeof(ScuttlebugModelFilePtr)==8 && offsetof(ScuttlebugModelFilePtr,file)==4,"Scuttlebug model handle");
static_assert(sizeof(ScuttlebugAnimFileHandle)==8 && offsetof(ScuttlebugAnimFileHandle,file)==4,"Scuttlebug animation handle");
static_assert(offsetof(Scuttlebug,mStateRow)==0x380 && offsetof(Scuttlebug,mState)==0x39c && offsetof(Scuttlebug,mCoinCount)==0x3aa,"original Scuttlebug state fields");
'''
    return '#include <cstddef>\n#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n#include "hal/actor_render_probe.h"\n'+text+definitions
