"""Host resource handles and pointer tables for the original Koopa Troopa."""
import re


def transform(text):
    render = 'int daNknk_c::Render()\n{'
    behavior = 'int daNknk_c::Behavior()\n{'
    if text.count(render) != 1 or text.count(behavior) != 1:
        raise ValueError('Koopa render or behavior entry changed')
    text = '#include "hal/actor_render_probe.h"\n#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n' + text.replace(
        render, render + '\n    pc_render_probe::Scope probe(this,0,&mModelAnim.mat4x3);', 1)
    text = text.replace(behavior, behavior + '''
    if (const char *path=std::getenv("SM64DS_PC_NKNK_TRACE")) {
        static FILE *file=nullptr;
        if (!file) file=std::fopen(path,"a");
        if (file && ntr::rt_frame()%10==0) {
            std::fprintf(file,"%llu,%u,%u,%d,%d,%d,%d,%d,%d\\n",
                static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),unsigned(actorID),
                mState,mKoopaVariant,mPosX,mPosY,mPosZ,int(mFlags));
            std::fflush(file);
        }
    }
''', 1)
    shell = 'void daNknk_c::func_ov062_02117bf4(){'
    if text.count(shell) != 1:
        raise ValueError('Koopa shell release entry changed')
    text = text.replace(shell, shell + '''
    if (std::getenv("SM64DS_PC_NKNK_TRACE"))
        std::fprintf(stderr,"[native Koopa shell release] uid=%u tick=%llu variant=%d\\n",
            unsigned(uniqueID),static_cast<unsigned long long>(ntr::rt_frame()),mKoopaVariant);
''', 1)
    # Call the native namespace function directly. The recovered C spelling
    # would otherwise depend on a linker alternate name in this C++ unit.
    text = text.replace('_ZN8Particle19SetSelfDestructFlagEj(', 'Particle::SetSelfDestructFlag(')
    text = '#include "types.h"\nnamespace Particle { void SetSelfDestructFlag(u32); }\n' + text
    for kind in ('NknkModelFilePtr', 'NknkAnimationFileHandle'):
        text, count = re.subn(rf'{kind}\(unsigned int fileID\) \{{ pc_sharedfile_handle_construct\(this, fileID\); \}}',
            f'{kind}(unsigned int fileID) {{ words[0]=fileID; words[1]=0; }}', text)
        if count != 1:
            raise ValueError(kind + ' constructor changed')
        text = text.replace(f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}', f'~{kind}() {{}}')
    handles = re.findall(r'Nknk(?:ModelFilePtr|AnimationFileHandle) (data_ov062_[0-9a-f]+)\((0x[0-9a-f]+)\);', text)
    if len(handles) != 11:
        raise ValueError('Koopa resource handles changed')
    text += '''
extern "C" {
extern SharedFilePtr data_ov002_0210da18, data_ov002_0210da20;
SharedFilePtr *data_ov062_0211ced8[2] = {&data_ov062_0211df40, &data_ov062_0211df48};
SharedFilePtr *data_ov062_0211cee0[2] = {&data_ov002_0210da18, &data_ov002_0210da20};
Entry *data_ov062_0211cee8[9] = {
    (Entry*)&data_ov062_0211df70, (Entry*)&data_ov062_0211df38,
    (Entry*)&data_ov062_0211df50, (Entry*)&data_ov062_0211df60,
    (Entry*)&data_ov062_0211df78, (Entry*)&data_ov062_0211df68,
    (Entry*)&data_ov062_0211df28, (Entry*)&data_ov062_0211df30,
    (Entry*)&data_ov062_0211df58};
int data_ov062_0211cf0c[9] = {0x40000000,0,0x40000000,0,0,0,0x40000000,0x40000000,0x40000000};
void pc_nknk_init_resources() {
    static bool ready=false;
    if (ready) return;
    ready=true;
'''
    for name, resource in handles:
        text += f'    {name}.Construct({resource});\n'
    text += '''
    if (!*reinterpret_cast<unsigned*>(&data_ov002_0210da18)) data_ov002_0210da18.Construct(0x3c7);
    if (!*reinterpret_cast<unsigned*>(&data_ov002_0210da20)) data_ov002_0210da20.Construct(0x3c8);
}
}
static_assert(sizeof(daNknk_c)==0x3d0,"native Koopa layout");
'''
    return text
