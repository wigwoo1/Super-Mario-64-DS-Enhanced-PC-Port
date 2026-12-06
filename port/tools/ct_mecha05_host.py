"""Adapt the recovered Tick Tock Clock moving bar to native file startup."""


def transform(text):
    for kind in ('Mecha05ModelFile', 'Mecha05CollisionFilePtr'):
        old_ctor = f'{kind}(unsigned int fileID) {{ pc_sharedfile_handle_construct(this, fileID); }}'
        old_dtor = f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}'
        assert text.count(old_ctor) == text.count(old_dtor) == 1
        text = text.replace(old_ctor, f'{kind}(u32 fileID) {{ words[0] = fileID; words[1] = 0; }}')
        text = text.replace(old_dtor, f'~{kind}() {{}}')
    anchor = 'int daObjCtMecha05_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + """
    // DS overlay constructors run after filesystem startup; native globals
    // are initialized earlier, so resolve both files on the first actor use.
    static const bool handlesReady = [] {
        TTC_MovingBar_ModelFile.Construct(0x5c2);
        TTC_MovingBar_ClsnFile.Construct(0x5c3);
        return true;
    }();
    (void)handlesReady;""")
    return text
