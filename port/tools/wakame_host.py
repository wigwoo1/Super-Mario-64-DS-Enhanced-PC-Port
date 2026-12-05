"""Adapt the recovered seaweed actor's static files to native startup order."""
import re


def transform(text):
    for kind in ("WakameModelFilePtr", "WakameAnimationFileHandle"):
        text, count = re.subn(
            rf"{kind}\((?:u32|unsigned int) fileId\)(?:;| \{{ pc_sharedfile_handle_construct\(this, fileId\); \}})",
            f"{kind}(u32 fileId) {{ words[0] = fileId; words[1] = 0; }}", text)
        assert count == 1, kind
        text, count = re.subn(
            rf"~{kind}\(\)(?:;| \{{ pc_sharedfile_handle_destroy\(this\); \}})",
            f"~{kind}() {{}}", text)
        assert count == 1, kind

    anchor = "s32 daObjWakame_c::InitResources()\n{"
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + """
    // DS overlay constructors ran after filesystem startup. Native globals
    // run earlier, so load these two files on the first actor initialization.
    static const bool handlesReady = [] {
        data_ov002_0210e0dc.Construct(1173);
        data_ov002_0210e0d4.Construct(1174);
        return true;
    }();
    (void)handlesReady;""")
    render = "s32 daObjWakame_c::Render()\n{"
    assert text.count(render) == 1
    text = text.replace(render, render + "\n    pc_render_probe::Scope probe(this, 0, &mModelAnim.mat4x3);")
    return '#include "hal/actor_render_probe.h"\n' + text
