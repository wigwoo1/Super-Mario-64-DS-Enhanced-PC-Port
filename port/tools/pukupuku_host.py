"""Host resource and state-table adapters for the recovered Cheep Cheep."""
import re


def transform(text):
    render = 'int daPukupuku_c::Render()\n{'
    behavior = 'int daPukupuku_c::Behavior()\n{'
    if text.count(render) != 1 or text.count(behavior) != 1:
        raise ValueError('Cheep Cheep behavior entry changed')
    text = '#include "hal/actor_render_probe.h"\n#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n' + text
    text = text.replace(render, render + '\n    pc_render_probe::Scope probe(this,0,&mModelAnim.mat4x3);', 1)
    text = text.replace(behavior, behavior + '''
    if (const char *path=std::getenv("SM64DS_PC_PUKU_TRACE")) {
        static FILE *file=nullptr;
        if (!file) file=std::fopen(path,"a");
        if (file && ntr::rt_frame()%10==0) {
            auto *row=*reinterpret_cast<void **>(pad_370);
            std::fprintf(file,"%llu,%u,%d,%d,%d,%u,%d,%d,%d\\n",
                static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),
                mPosX,mPosY,mPosZ,unsigned(mStateTimer),mHorzSpeed,
                row==&data_ov090_02134594 ? 1 : row==&data_ov090_02134584 ? 2 : 0,int(mFlags));
            std::fflush(file);
        }
    }
''', 1)
    for kind in ('PukupukuModelFile', 'PukupukuAnimationFilePtr'):
        pattern = rf'{kind}\(unsigned int fileID\) \{{ pc_sharedfile_handle_construct\(this, fileID\); \}}'
        text, count = re.subn(pattern, f'{kind}(unsigned int fileID) {{ words[0]=fileID; words[1]=0; }}', text)
        if count != 1:
            raise ValueError(kind + ' constructor changed')
        text = text.replace(f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}', f'~{kind}() {{}}')
    text = text.replace('typedef void (dEnemyBase_c::*PukuMainPMF)();',
                        'typedef int (*PukuMainPMF)(daPukupuku_c *);')
    text = text.replace('(((dEnemyBase_c *)this)->*(q->main))();', 'q->main(this);')
    hurt = '_ZN6Player4HurtERK7Vector3j5Fix12IiEjjj(a, hv, 1, 0xc000, 1, 0, 1);'
    if text.count(hurt) != 1:
        raise ValueError('Cheep Cheep contact damage changed')
    text = text.replace(hurt, '''const int pc_health_before = std::getenv("SM64DS_PC_PUKU_TRACE") ? a->GetHealth() : -1;
                if (std::getenv("SM64DS_PC_PUKU_TRACE"))
                    std::fprintf(stderr,"[native puku hurt] uid=%u player=%u\\n",
                        unsigned(c->uniqueID),unsigned(a->uniqueID));
                ''' + hurt + '''
                if (std::getenv("SM64DS_PC_PUKU_TRACE"))
                    std::fprintf(stderr,"[native puku health] uid=%u before=%d after=%d pending=%u\\n",
                        unsigned(c->uniqueID),pc_health_before,a->GetHealth(),unsigned(a->mHurtDamage));''')
    start = text.index('int daPukupuku_c::func_ov090_021332e8(PukuStatePMF *p)')
    end = text.index('// @symbol func_ov090_02133290', start)
    text = text[:start] + '''int daPukupuku_c::func_ov090_021332e8(PukuStatePMF *p)
{
    *(PukuStatePMF **)((char *)this + 0x370) = p;
    auto *row = reinterpret_cast<PukuStateRow *>(p);
    return row->enter ? row->enter(this) : 1;
}

''' + text[end:]
    text = text.replace('struct PukuDesc {\n    int w[2];\n};',
                        'struct PukuDesc { int (*fn)(daPukupuku_c *); };')
    text = text.replace('struct PukuStateRow {\n    PukuDesc x, y;\n};',
                        'struct PukuStateRow { int (*enter)(daPukupuku_c *); PukuMainPMF main; };')
    # The main-view's first word is the enter function, and the second is main.
    text = text.replace('char enter[8];', 'int (*enter)(daPukupuku_c *);')
    text = text.replace('PukuStateRow data_ov090_02134594 = {data_ov090_021342c0, data_ov090_021342b8};',
                        'PukuStateRow data_ov090_02134594 = {pc_puku_swim_enter, pc_puku_swim_main};')
    text = text.replace('PukuStateRow data_ov090_02134584 = {data_ov090_021342d0, data_ov090_021342c8};',
                        'PukuStateRow data_ov090_02134584 = {pc_puku_pause_enter, pc_puku_pause_main};')
    anchor = 'PukupukuModelFile data_ov090_02134564(0x418);'
    if text.count(anchor) != 1 or 'q->main(this);' not in text:
        raise ValueError('Cheep Cheep state layout changed')
    wrappers = '''
static int pc_puku_swim_enter(daPukupuku_c *p) { return func_ov090_02133290((char *)p); }
static int pc_puku_swim_main(daPukupuku_c *p) { return p->func_ov090_02133200(); }
static int pc_puku_pause_enter(daPukupuku_c *p) { return func_ov090_021331c4((char *)p); }
static int pc_puku_pause_main(daPukupuku_c *p) { return p->func_ov090_02133190(); }
extern "C" { Vector3 data_ov090_021342d8 = {0,-122880,0}; }
'''
    text = text.replace(anchor, wrappers + anchor, 1)
    text += '''
extern "C" void pc_puku_init_resources() {
    static bool ready=false;
    if (ready) return;
    ready=true;
    data_ov090_02134564.Construct(0x418);
    data_ov090_0213455c.Construct(0x419);
}
static_assert(sizeof(PukuStateRow)==8, "native Cheep Cheep state row");
static_assert(sizeof(daPukupuku_c)==0x388, "native Cheep Cheep layout");
'''
    return text
