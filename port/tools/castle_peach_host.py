"""Read-only observation of the native castle painting."""
def transform(text):
    anchor = "int daObjC1Peach_c::Behavior()\n{"
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + r"""
    
    if (std::getenv("CODEX_CASTLE_NATIVE_TRACE") && ntr::rt_frame() % 120 < 2)
        std::fprintf(stderr, "[castle native painting] tick=%llu uid=%u area=%d opacity=%u\n",
            static_cast<unsigned long long>(ntr::rt_frame()), unsigned(uniqueID),
            int(mAreaId), unsigned(mOpacity));
""", 1)
    return '#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n' + text
