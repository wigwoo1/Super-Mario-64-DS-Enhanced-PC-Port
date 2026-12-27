"""Opt-in diagnostics for original clock-hand actor scheduling."""

def transform(text):
    anchor = 'int dActor_c::BeforeBehavior()\n{'
    assert text.count(anchor) == 1
    code = r'''
    if ((actorID == 292 || actorID == 293 || actorID == 348) &&
        std::getenv("SM64DS_PC_ACTOR_RENDER_PROBE")) {
        static unsigned samples = 0;
        if (samples++ < 16 || samples % 300 == 0) {
            std::fprintf(stderr, "[native clock gate] tick=%llu id=%u uid=%u area=%d shown=%d flags=%08x base=%d pause=%u,%u,%u mask=%08x\n",
                static_cast<unsigned long long>(ntr::rt_frame()), unsigned(actorID),
                unsigned(uniqueID), int(mAreaId), mAreaId < 0 ? 1 : int(IsAreaShowing(mAreaId)),
                unsigned(mFlags), int(fBase_c::BeforeBehavior()), unsigned(data_0209f2c4),
                unsigned(data_0209f20c), unsigned(data_0209f294), unsigned(data_0209b464));
        }
    }
'''

    code += r'''
    if (actorID==74 && std::getenv("SM64DS_PC_TEST_FL_BLOCK_RIDE") &&
        ntr::rt_frame()>=2200 && ntr::rt_frame()<=2700 && ntr::rt_frame()%25==0) {
        std::fprintf(stderr,"[native fl gate] tick=%llu uid=%u flags=%08x base=%d area=%d shown=%d pause=%u,%u,%u mask=%08x radius=%d distance=%d\n",
            static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),
            unsigned(mFlags),int(fBase_c::BeforeBehavior()),int(mAreaId),
            mAreaId<0 ? 1 : int(IsAreaShowing(mAreaId)),unsigned(data_0209f2c4),
            unsigned(data_0209f20c),unsigned(data_0209f294),unsigned(data_0209b464),
            mClipRadius,mClipDistance);
    }
'''
    text = text.replace(anchor, anchor + code, 1)
    # Observe the actual scheduling decision for Cheep Cheep without changing
    # the original clip, pause, or force-think rules.
    start = text.index(anchor)
    end = text.index('void dActor_c::AfterBehavior', start)
    gate = text[start:end]
    # QA-only: allow the two Docks fish to advance after leaving the camera
    # frustum so the recovered swim/pause transitions can be tested in a
    # deterministic replay. Normal gameplay retains the original gate.
    condition = '(f & 9) != 9 && (data_0209b464 == 0 || (f & data_0209b464) != 0)'
    assert gate.count(condition) == 1
    gate = gate.replace(condition,
        '((f & 9) != 9 || (actorID == 227 && std::getenv("SM64DS_PC_TEST_PUKU_CYCLE")))'
        ' && (data_0209b464 == 0 || (f & data_0209b464) != 0)')
    observe = r'''
    auto pc_puku_gate = [this](int result, int line) {
        if (actorID == 227 && std::getenv("SM64DS_PC_PUKU_GATE") &&
            ntr::rt_frame() >= 2200 && ntr::rt_frame() <= 3200 && ntr::rt_frame()%10 == 0) {
            std::fprintf(stderr,"[native puku gate] tick=%llu uid=%u result=%d line=%d flags=%08x area=%d pause=%u,%u,%u mask=%08x force=%u radius=%d distance=%d\n",
                static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),result,line,
                unsigned(mFlags),int(mAreaId),unsigned(data_0209f2c4),unsigned(data_0209f20c),
                unsigned(data_0209f294),unsigned(data_0209b464),unsigned(data_0209fc68),mClipRadius,mClipDistance);
        }
        return result;
    };
'''
    gate = gate.replace(anchor, anchor + observe, 1)
    gate = gate.replace('return 0;', 'return pc_puku_gate(0,__LINE__);')
    gate = gate.replace('return 1;', 'return pc_puku_gate(1,__LINE__);')
    text = text[:start] + gate + text[end:]
    return '#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n' + text
