"""Adapt the recovered lake shark's free-function state table to the PC ABI."""
import re


def transform(text):
    hurt = '_ZN6Player4HurtERK7Vector3j5Fix12IiEjjj(hit, &pos, 3, 0xc000, 1, 0, 1);'
    if text.count(hurt) != 1:
        raise ValueError('Shark contact damage changed')
    text = text.replace(hurt, '''const int before = std::getenv("SM64DS_PC_SHARK_TRACE") ?
        ((Player *)hit)->GetHealth() : -1;
    ''' + hurt + '''
    if (std::getenv("SM64DS_PC_SHARK_TRACE"))
        std::fprintf(stderr,"[native shark hurt] uid=%u player=%u before=%d after=%d\\n",
            unsigned(self->uniqueID),unsigned(hit->uniqueID),before,((Player *)hit)->GetHealth());''')
    text = '#include "hal/actor_render_probe.h"\n#include "ntr/rt.h"\n#include <cstdio>\n#include <cstdlib>\n' + text
    render = 'int daShark_c::Render()\n{'
    behavior = 'int daShark_c::Behavior()\n{'
    if text.count(render) != 1 or text.count(behavior) != 1:
        raise ValueError('Shark entry points changed')
    text = text.replace(render, render + '\n    pc_render_probe::Scope probe(this,0,&mModelAnim.mat4x3);', 1)
    text = text.replace(behavior, behavior + '''
    if (const char *path=std::getenv("SM64DS_PC_SHARK_TRACE")) {
        static FILE *file=nullptr;
        if (!file) file=std::fopen(path,"a");
        if (file && ntr::rt_frame()%10==0) {
            std::fprintf(file,"%llu,%u,%d,%d,%d,%d,%d,%d\\n",
                static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),
                mPosX,mPosY,mPosZ,mPathID,mPathNodeIdx,mPathNodeCount);
            std::fflush(file);
        }
    }
''', 1)
    text = text.replace('extern char data_020a0e68[];', 'extern "C" char data_020a0e68[];')
    for kind in ('SharkModelFilePtr', 'SharkAnimationFilePtr'):
        text, count = re.subn(
            rf'{kind}\(unsigned int fileID\) \{{ pc_sharedfile_handle_construct\(this, fileID\); \}}',
            f'{kind}(unsigned int fileID) {{ words[0]=fileID; words[1]=0; }}', text)
        if count != 1:
            raise ValueError(kind + ' constructor changed')
        text = text.replace(f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}', f'~{kind}() {{}}')
    text = text.replace('typedef int (daShark_c::*SharkFn)();',
                        'typedef int (*SharkFn)(daShark_c *);')
    start = text.index('union SharkFreeState')
    end = text.index('extern SharkModelFilePtr data_ov090_021345a4;', start)
    text = text[:start] + '''struct SharkStateTable { SharkFn enter, update; };
''' + text[end:]
    text = text.replace('struct SharkState {\n    SharkFn enter;\n    SharkFn update;\n};',
                        'struct SharkState { SharkFn enter, update; };')
    start = text.index('    SharkFn *enter = (SharkFn *)state;')
    end = text.index('\n}', start)
    text = text[:start] + '''    auto *table = static_cast<SharkStateTable *>(state);
    shark->mState = reinterpret_cast<int>(table);
    return table->enter ? table->enter(shark) : 1;''' + text[end:]
    old = '(this->*(state->update))();'
    if text.count(old) != 1:
        raise ValueError('Shark update dispatch changed')
    text = text.replace(old, 'state->update(this);')
    old = '''SharkFreeState data_ov090_021343a0 = { func_ov090_0213387c };

SharkFreeState data_ov090_021343a8 = { func_ov090_02133830 };

SharkStateTable data_ov090_021345cc;'''
    # Whitespace differs between checkout conventions.
    text, count = re.subn(
        r'SharkFreeState data_ov090_021343a0 = \{ func_ov090_0213387c \};\s*'
        r'SharkFreeState data_ov090_021343a8 = \{ func_ov090_02133830 \};\s*'
        r'SharkStateTable data_ov090_021345cc;', 
        'SharkStateTable data_ov090_021345cc = {func_ov090_0213387c, func_ov090_02133830};', text)
    if count != 1:
        raise ValueError('Shark state table changed')
    text += '''
extern "C" void pc_shark_init_resources() {
    static bool ready=false;
    if (ready) return;
    ready=true;
    data_ov090_021345a4.Construct(0x325);
    data_ov090_021345ac.Construct(0x326);
}
static_assert(sizeof(daShark_c)==0x3a0, "native shark layout");
'''
    return text
