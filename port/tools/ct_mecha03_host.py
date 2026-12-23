"""Defer the pendulum's original file handles until filesystem startup."""


def transform(text):
    for kind in ('Mecha03ModelFilePtr', 'Mecha03ClsnFilePtr'):
        ctor = f'{kind}(unsigned int fileID) {{ pc_sharedfile_handle_construct(this, fileID); }}'
        dtor = f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}'
        assert text.count(ctor) == text.count(dtor) == 1
        text = text.replace(ctor, f'{kind}(u32 fileID) {{ words[0] = fileID; words[1] = 0; }}')
        text = text.replace(dtor, f'~{kind}() {{}}')
    anchor = 'int daObjCtMecha03_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + """
    static const bool handlesReady = [] {
        data_ov065_0211d88c.Construct(1468);
        data_ov065_0211d894.Construct(1469);
        return true;
    }();
    (void)handlesReady;
    // Optional replay fixture: exercise each original clock setting.
    if (const char *mode = std::getenv("SM64DS_PC_TEST_CLOCK_MODE")) {
        if (mode[0] >= '0' && mode[0] <= '3' && mode[1] == 0)
            data_0209f2c0 = mode[0] - '0';
    }""")
    # The original offset describes the DS layout, not the host base class.
    assert text.count('I16(0x322) += mSwingSpeed;') == 1
    text = text.replace('I16(0x322) += mSwingSpeed;', 'mSwingAngle += mSwingSpeed;')
    behavior = 'int daObjCtMecha03_c::Behavior()\n{'
    assert text.count(behavior) == 1
    text = text.replace(behavior, behavior + """
    if (std::getenv("SM64DS_PC_ACTOR_RENDER_PROBE") && ntr::rt_frame()%60==0) {
        std::fprintf(stderr, "[native pendulum] tick=%llu uid=%u mode=%u angle=%d speed=%d pause=%d\\n",
            static_cast<unsigned long long>(ntr::rt_frame()), unsigned(uniqueID),
            unsigned(data_0209f2c0), int(mSwingAngle), int(mSwingSpeed), int(mPauseTimer));
    }""")
    render = '    mModel.Render(0);'
    assert text.count(render) == 1
    text = text.replace(render, '    { pc_render_probe::Scope probe(this,0,&mModel.mat4x3); mModel.Render(0); }')
    return '#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n#include "hal/actor_render_probe.h"\n' + text
