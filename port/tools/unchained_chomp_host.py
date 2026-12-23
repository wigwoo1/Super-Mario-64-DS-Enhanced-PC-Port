"""Native bindings for the original path-following, unchained Chomp."""
from battlefield_platform_host import lazy_handles
from chomp_host import unchained_inventory


def transform(root, text):
    profile, callbacks = unchained_inventory(root)
    text = lazy_handles(text, ('Wanwan2ModelFilePtr', 'Wanwan2AnimFileHandle'))
    old = 'typedef int (ChompPmfSelf::*ChompPmf)();'
    assert text.count(old) == 1
    text = text.replace(old, 'struct ChompPmf { int (*call)(daWanwan2_c *); int adjustment; };')
    old = 'return (c->*(q->enter))();'
    assert text.count(old) == 1
    text = text.replace(old, 'return q->enter.call(reinterpret_cast<daWanwan2_c *>(c));')
    text = text.replace('if (q->enter == 0)', 'if (!q->enter.call)')
    old = 'if (q->execute != 0)'
    assert text.count(old) == 1
    text = text.replace(old, 'if (q->execute.call)')
    old = '(((ChompPmfSelf *)this)->*(q->execute))();'
    assert text.count(old) == 1
    text = text.replace(old, 'q->execute.call(this);')
    text = text.replace('_ZN8dActor_c15HugeLandingDustEb(((dActor_c *)this), true);', 'this->HugeLandingDust(true);')
    start = text.index('extern "C" daWanwan2_c *daWanwan2_c_classInit()')
    end = text.index('/* Static-init globals', start)
    text = text[:start] + 'extern "C" daWanwan2_c *daWanwan2_c_classInit() { return new daWanwan2_c(); }\n\n' + text[end:]
    old = 'ChompState data_ov100_021486f4 = {'
    assert text.count(old) == 1
    definitions = """extern "C" int func_ov100_02143ae0(daWanwan2_c *);
extern "C" int func_ov100_02143aa4(daWanwan2_c *);
ChompPmf data_ov100_02148000 = {func_ov100_02143ae0, 0};
ChompPmf data_ov100_02147ff8 = {func_ov100_02143aa4, 0};
"""
    text = text.replace(old, definitions + old)
    suffix = [
        'static_assert(sizeof(ChompPmf)==8 && sizeof(ChompState)==16,"Unchained Chomp callbacks");',
        'static_assert(offsetof(daWanwan2_c,mStatePair)==0x668 && offsetof(daWanwan2_c,mLinkPos)==0x6d8,"Unchained Chomp layout");',
        'struct PcUnchainedProfile { void *factory; unsigned short behaviorPriority, renderPriority; unsigned flags; int clipOffsetY,clipRadius,clipDistance,farDistance; };',
        'extern "C" PcUnchainedProfile g_profile_WANWAN2 = {(void *)&daWanwan2_c_classInit,' + ','.join(map(str,profile)) + '};',
        'extern "C" void pc_unchained_chomp_init_resources() { static bool ready=false; if(ready)return; ready=true; data_ov100_021486bc.Construct(0x9c02); data_ov100_021486a4.Construct(0x9c01); data_ov100_021486ac.Construct(0x9c04); data_ov100_021486b4.Construct(0x9c03); }',
    ]
    behavior = 'int daWanwan2_c::Behavior()\n{'
    assert text.count(behavior) == 1
    text = text.replace(behavior, behavior + '''
    if (std::getenv("SM64DS_PC_AUTOMATION_ONLY") && std::getenv("SM64DS_PC_TEST_UNCHAINED_CHOMP")) {
        static unsigned samples=0;
        if ((samples++ % 30)==0)
            std::fprintf(stderr,"[unchained chomp] uid=%u path=%d node=%d pos=%d,%d,%d halt=%u\\n",
                unsigned(uniqueID),int(mPathID),int(mPathNodeIndex),mPosX,mPosY,mPosZ,unsigned(mHaltTimer));
    }''')
    render = 'int daWanwan2_c::Render()\n{'
    assert text.count(render) == 1
    text = text.replace(render, render + '\n    pc_render_probe::Scope probe(this,0,&mModelAnim.mat4x3);')
    return '#include <cstdio>\n#include <cstdlib>\n#include <stddef.h>\n#include "hal/actor_render_probe.h"\n' + text + '\n' + '\n'.join(suffix) + '\n'

