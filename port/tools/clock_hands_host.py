"""Bind original clock hands and update the native clock-speed selector."""


def transform(text):
    ctor = 'ClockModelFilePtr(unsigned int fileID) { pc_sharedfile_handle_construct(this, fileID); }'
    dtor = '~ClockModelFilePtr() { pc_sharedfile_handle_destroy(this); }'
    assert text.count(ctor) == text.count(dtor) == 1
    text = text.replace(ctor, 'ClockModelFilePtr(u32 fileID) { words[0] = fileID; words[1] = 0; }')
    text = text.replace(dtor, '~ClockModelFilePtr() {}')
    anchor = 'int daObjClock_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + """
    static const bool ready = [] {
        data_ov013_0211229c.Construct(0x5b1);
        data_ov013_02112294.Construct(0x5b2);
        return true;
    }();
    (void)ready;""")
    old = '*data_ov013_021116b0[mHandIndex]'
    assert text.count(old) == 1
    text = text.replace(old, '(mHandIndex == 0 ? data_ov013_0211229c : data_ov013_02112294)')
    old = 'data_ov013_021116b0[mHandIndex]->Release();'
    assert text.count(old) == 1
    text = text.replace(old, '(mHandIndex == 0 ? data_ov013_0211229c : data_ov013_02112294).Release();')
    end = '    func_ov013_02111430();\n    return 1;'
    assert text.count(end) == 2
    behavior = text.index('int daObjClock_c::Behavior()')
    before, after = text[:behavior], text[behavior:]
    assert after.count(end) == 1
    after = after.replace(end, """
    static unsigned calls[2] = {};
    if (std::getenv("SM64DS_PC_ACTOR_RENDER_PROBE") && mHandIndex < 2 &&
        (calls[mHandIndex]++ < 4 || calls[mHandIndex] % 30 == 0)) {
        std::fprintf(stderr, "[native clock hand] tick=%llu uid=%u hand=%u angle=%d mode=%u area=%d\\n",
            static_cast<unsigned long long>(ntr::rt_frame()), unsigned(uniqueID),
            unsigned(mHandIndex), int(mAngleZ), unsigned(data_0209f2c0), int(IsAreaShowing(mAreaId)));
    }
""" + end)
    return '#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n' + before + after
