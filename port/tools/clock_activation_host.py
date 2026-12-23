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
    return '#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n' + text.replace(anchor, anchor + code, 1)
