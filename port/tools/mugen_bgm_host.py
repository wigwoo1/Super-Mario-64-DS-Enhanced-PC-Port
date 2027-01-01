"""Optional observation of the original native endless-stairs controller."""
def transform(text):
    for anchor, label in (
        ("int daMugenBGM_c::InitResources()\n{", "init"),
        ("int daMugenBGM_c::Behavior()\n{", "behavior"),
    ):
        assert text.count(anchor) == 1
        text = text.replace(anchor, anchor + """
    if (std::getenv("SM64DS_PC_MUGEN_TRACE")) {
        static bool reported = false;
        if (!reported) {
            std::fprintf(stderr, "[native Mugen lifecycle] %s tick=%%llu param=%%u\\n",
                static_cast<unsigned long long>(ntr::rt_frame()), unsigned(param1));
            reported = true;
        }
    }
""" % (label,))
    anchor = "    if (param1 == 1) {\n        int z = rotated[2];"
    assert text.count(anchor) == 1
    text = text.replace(anchor, """    if (param1 == 1 && std::getenv("SM64DS_PC_MUGEN_TRACE") &&
        (ntr::rt_frame() % 120 == 0)) {
        std::fprintf(stderr, "[native MugenBGM] tick=%llu mode=1 x=%d y=%d z=%d direction=%d\\n",
            static_cast<unsigned long long>(ntr::rt_frame()),
            rotated[0], rotated[1], rotated[2], data_0208e434);
    }
""" + anchor)
    gate = "    if (mHorzSpeed == 0) {"
    assert text.count(gate) == 1
    text = text.replace(gate, """    if (std::getenv(\"SM64DS_PC_MUGEN_TRACE\")) {
        static unsigned samples = 0;
        if (samples++ < 3 || samples % 120 == 0) {
            std::fprintf(stderr, \"[native Mugen audio gate] tick=%llu speed=%d ready=%d depth=%d volume=%d flag=%d\\n\",
                static_cast<unsigned long long>(ntr::rt_frame()), int(mHorzSpeed),
                func_ov100_02144f84(), depth, vol, flag);
        }
    }
""" + gate)
    anchor = "    if (_ZN5Sound7PlaySubEjjj5Fix12IiEb(0x2e, vol, flag, 0x1451, 0) != 0) {"
    assert text.count(anchor) == 1
    text = text.replace(anchor, """    if (std::getenv("SM64DS_PC_MUGEN_TRACE") && ntr::rt_frame() % 120 == 0) {
        std::fprintf(stderr, "[native MugenBGM] tick=%llu mode=0 depth=%d color=%d volume=%d flag=%d x=%d y=%d z=%d yaw=%d\\n",
            static_cast<unsigned long long>(ntr::rt_frame()), depth, color, vol, flag, rotated[0], rotated[1], rotated[2], int(mAngleY));
    }
""" + anchor)
    return '#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n' + text
