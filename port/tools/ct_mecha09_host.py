"""Connect the recovered Tick Tock Clock moving beam to host resources."""
def transform(text):
    for kind in ('Mecha09ModelFilePtr', 'Mecha09ClsnFilePtr'):
        ctor = f'{kind}(unsigned int fileID) {{ pc_sharedfile_handle_construct(this, fileID); }}'
        dtor = f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}'
        assert text.count(ctor) == text.count(dtor) == 1
        text = text.replace(ctor, f'{kind}(u32 fileID) {{ words[0] = fileID; words[1] = 0; }}')
        text = text.replace(dtor, f'~{kind}() {{}}')
    anchor = 'int daObjCtMecha09_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + """
    static const bool ready = [] {
        data_ov065_0211d9d4.Construct(1484);
        data_ov065_0211d9cc.Construct(1485);
        return true;
    }();
    (void)ready;
    auto *surface = static_cast<CLPS_Block *>(pc_level_overlay_address(27, 0x02112118));
    if (!surface) return 0;""")
    old = '&data_ov035_02112118'
    assert text.count(old) == 1
    text = text.replace(old, 'surface')
    old = 'data_ov065_0211d520[setting]'
    assert text.count(old) == 1
    text = text.replace(old, '(setting < 4 ? pc_beam_speeds[setting] : 0)')
    anchor = 'extern CLPS_Block data_ov035_02112118;'
    assert text.count(anchor) == 1
    text = text.replace(anchor, 'static const s32 pc_beam_speeds[4] = {0x6000, 0xa000, 0x6000, 0};')
    return '#include "hal/level_overlay.h"\n' + text
