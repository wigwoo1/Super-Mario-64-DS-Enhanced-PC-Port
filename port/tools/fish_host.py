"""Adapt the recovered fish-school actor to the native callback and file ABI."""
import re


def transform(text):
    def replace(old, new):
        nonlocal text
        assert text.count(old) == 1, old
        text = text.replace(old, new)

    for kind in ("FishModelFilePtr", "FishAnimationFileHandle"):
        text, count = re.subn(
            rf"{kind}\((?:u32|unsigned int) fileID\)(?:;| \{{ pc_sharedfile_handle_construct\(this, fileID\); \}})",
            f"{kind}(u32 fileID) {{ words[0] = fileID; words[1] = 0; }}", text)
        assert count == 1, kind
        text, count = re.subn(
            rf"~{kind}\(\)(?:;| \{{ pc_sharedfile_handle_destroy\(this\); \}})",
            f"~{kind}() {{}}", text)
        assert count == 1, kind

    callbacks = "struct daFishState {\n    void (*func)(daFish_c *);\n};\n"
    methods = (
        "func_ov100_02146828", "func_ov100_021467e8",
        "func_ov100_021467d4", "func_ov100_02146640",
        "func_ov100_021464f4", "func_ov100_02146468",
        "func_ov100_021463b0",
    )
    callbacks += "\n".join(
        f"static void pc_fish_state_{i}(daFish_c *fish) {{ (void)fish->{method}(); }}"
        for i, method in enumerate(methods)
    ) + "\n"
    replace("struct daFishState {\n    void (daFish_c::*func)();\n};\n", callbacks)
    old_call = "(this->*data_ov100_02148a1c[mState].func)();"
    assert text.count(old_call) == 2
    text = text.replace(old_call, "data_ov100_02148a1c[mState].func(this);")

    anchor = "s32 daFish_c::InitResources()\n{"
    init = """
    // The original overlay's static constructors ran after the filesystem
    // was ready. Native C++ globals run earlier, so resolve the six handles
    // at the first actor initialization instead.
    static const bool handlesReady = [] {
        data_ov100_021489a4.Construct(0x447);
        data_ov100_021489bc.Construct(0x448);
        data_ov100_021489b4.Construct(0x44a);
        data_ov100_021489c4.Construct(0x44b);
        data_ov100_021489cc.Construct(0x44c);
        data_ov100_021489ac.Construct(0x449);
        return true;
    }();
    (void)handlesReady;"""
    replace(anchor, anchor + init)

    start = "daFishState data_ov100_02148a1c[7] = {\n"
    assert text.count(start) == 1
    text = text[:text.index(start)] + start + "".join(
        f"    {{ pc_fish_state_{i} }},\n" for i in range(7)
    ) + "};\n"
    text += """
SharedFilePtr *data_ov100_021473a4[3] = {
    &data_ov100_021489a4, &data_ov100_021489bc, &data_ov100_021489b4
};
SharedFilePtr *data_ov100_021473b0[3] = {
    &data_ov100_021489c4, &data_ov100_021489ac, &data_ov100_021489ac
};
"""
    replace("s32 daFish_c::Render()\n{",
            "s32 daFish_c::Render()\n{\n    pc_render_probe::Scope probe(this, 0, &mModelAnim.mat4x3);")
    return '#include "hal/actor_render_probe.h"\n' + text
