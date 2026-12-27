"""Opt-in runtime observation for the native Bubba actor."""


def transform(text):
    anchor = "s32 daBakubaku_c::InitResources()\n{"
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + r"""
    if (std::getenv("CODEX_BUBBA_TRACE"))
        std::fprintf(stderr, "[native bubba init] uid=%u pos=%d,%d,%d\n",
                     unsigned(uniqueID), mPosX, mPosY, mPosZ);
""", 1)
    anchor = "s32 daBakubaku_c::Behavior()\n{"
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + r"""
    if (std::getenv("CODEX_BUBBA_TRACE") && ntr::rt_frame() % 120 == 0) {
        const char *name = mState == &data_ov032_02113a8c ? "wander" :
            mState == &data_ov032_02113a9c ? "pause" :
            mState == &data_ov032_02113aac ? "chase" :
            mState == &data_ov032_02113a7c ? "surface" :
            mState == &data_ov032_02113abc ? "dive" : "unknown";
        std::fprintf(stderr, "[native bubba state] tick=%llu uid=%u state=%s pos=%d,%d,%d\n",
                     static_cast<unsigned long long>(ntr::rt_frame()), unsigned(uniqueID),
                     name, mPosX, mPosY, mPosZ);
    }
""", 1)
    return '#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n' + text
