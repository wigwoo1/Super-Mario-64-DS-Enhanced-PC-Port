"""Host resource setup for the original Rainbow Ride platforms."""
import re
import struct


def transform(root, text, name):
    raw = (root / 'extracted/overlays/overlay_0036.bin').read_bytes()
    base = 0x021111a0
    if name == 'd_a_obj_rc_guruguru.cpp':
        assert struct.unpack_from('<3I', raw, 0x02113d78-base) == (
            0x021140ac, 0x021140b4, 0x02112ac8)
        assert struct.unpack_from('<4sHH', raw, 0x02112ac8-base) == (b'CLPS', 8, 2)
        kinds = ('RcGuruguruModelFilePtr', 'RcGuruguruCollisionFilePtr')
        handles = [('data_ov036_021140ac', 0x6a4), ('data_ov036_021140b4', 0x6a5)]
        anchor = 's32 daObjRc_Guruguru_c::InitResources()\n{'
        # The cartridge source declares these globals after the methods.
        text = text.replace(anchor, 'extern RcGuruguruModelFilePtr data_ov036_021140ac;\n'
                            'extern RcGuruguruCollisionFilePtr data_ov036_021140b4;\n'+anchor)
        setup = '''
    auto *surface=pc_level_overlay_address(28,0x02112ac8);
    if(!surface)return 0;
    static bool ready=false;
    if(!ready){data_ov036_021140ac.Construct(0x6a4);
        data_ov036_021140b4.Construct(0x6a5);ready=true;}
    data_ov036_02113d78[0]=&data_ov036_021140ac;
    data_ov036_02113d78[1]=&data_ov036_021140b4;
    data_ov036_02113d78[2]=surface;
'''
        tail = '\nextern "C" void *data_ov036_02113d78[3] = {};\n'
    else:
        assert name == 'd_a_obj_rc_dorifu.cpp'
        kinds = ('RcDorifuModelFilePtr', 'RcDorifuCollisionFilePtr')
        handles = []
        surfaces = []
        for i in range(5):
            model, collision, surface = struct.unpack_from('<3I', raw, 0x02113e88-base+i*12)
            assert struct.unpack_from('<4sHH', raw, surface-base) == (b'CLPS', 8, 2)
            handles.extend([(f'data_ov036_{model:08x}', 0x69a+i*2),
                            (f'data_ov036_{collision:08x}', 0x69b+i*2)])
            surfaces.append(surface)
        anchor = 's32 daObjRc_Dorifu_c::InitResources()\n{'
        setup = '\n    void *surfaces[5];\n'
        for i, surface in enumerate(surfaces):
            setup += f'    surfaces[{i}]=pc_level_overlay_address(28,0x{surface:08x});\n'
            setup += f'    if(!surfaces[{i}])return 0;\n'
        setup += '    static bool ready=false;\n    if(!ready){\n'
        for handle, file_id in handles:
            setup += f'        {handle}.Construct(0x{file_id:x});\n'
        setup += '        ready=true;}\n'
        for i, surface in enumerate(surfaces):
            setup += f'    data_ov036_02113e88[{i}].clps=static_cast<CLPS_Block *>(surfaces[{i}]);\n'
        tail = ''
        text = re.sub(r'^extern CLPS_Block data_ov036_\w+;\n', '', text, flags=re.M)
        # The table below is host-owned and its surface pointers are resolved
        # from the active level image during initialization.
        text = re.sub(r'\{&(data_ov036_\w+), &(data_ov036_\w+), &data_ov036_\w+\}',
                      r'{&\1, &\2, nullptr}', text)
    for kind in kinds:
        pattern = rf'{kind}\((?:unsigned int|u32) (\w+)\) \{{ pc_sharedfile_handle_construct\(this, \1\); \}}'
        text, n = re.subn(pattern, f'{kind}() {{words[0]=words[1]=0;}}', text)
        assert n == 1, kind
        old = f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}'
        assert text.count(old) == 1
        text = text.replace(old, f'~{kind}() {{}}')
        text = re.sub(rf'^{kind} (data_ov036_\w+)\(0x\w+\);',
                      rf'{kind} \1;', text, flags=re.M)
    if name == 'd_a_obj_rc_guruguru.cpp':
        # This source puts its handle types after the methods using them.
        for kind in kinds:
            pattern = rf'struct {kind} : SharedFilePtr \{{[^}}]*\}};'
            match = re.search(pattern, text)
            # Constructors contain their own braces.
            if not match:
                pattern = rf'struct {kind} : SharedFilePtr \{{.*?\n\}};'
                match = re.search(pattern, text, re.S)
            assert match, kind
            declaration = match.group()
            text = text[:match.start()] + text[match.end():]
            first_use = 'extern RcGuruguruModelFilePtr data_ov036_021140ac;'
            assert first_use in text
            text = text.replace(first_use, declaration+'\n'+first_use, 1)
        behavior = 's32 daObjRc_Guruguru_c::Behavior()\n{'
        assert text.count(behavior) == 1
        text = text.replace(behavior, behavior + r'''
    if(const char *path=std::getenv("SM64DS_PC_DORIFU_TRACE")) {
        static FILE *file=nullptr;
        if(!file){char name[2048];std::snprintf(name,sizeof(name),"%s.rotation.csv",path);
            file=std::fopen(name,"w");if(file)std::fputs("tick,uid,yaw,step,collision\n",file);}
        if(file && ntr::rt_frame()%5==0){
            std::fprintf(file,"%llu,%u,%d,%d,%d\n",
                static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),
                int(mAngleY),int(mAngVelY),int(mMeshCollider.IsEnabled()));
            std::fflush(file);
        }
    }
''')
        text = '#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n'+text
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor+setup)
    return '#include "hal/level_overlay.h"\n'+text+tail
