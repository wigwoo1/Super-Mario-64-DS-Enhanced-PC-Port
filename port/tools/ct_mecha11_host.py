"""Defer the recovered Tick Tock Clock spinning-platform file handles."""


def transform(text):
    for kind in ('Mecha11ModelFilePtr', 'Mecha11ClsnFilePtr'):
        ctor = f'{kind}(unsigned int fileID) {{ pc_sharedfile_handle_construct(this, fileID); }}'
        dtor = f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}'
        assert text.count(ctor) == text.count(dtor) == 1, kind
        text = text.replace(ctor, f'{kind}(u32 fileID) {{ words[0] = fileID; words[1] = 0; }}')
        text = text.replace(dtor, f'~{kind}() {{}}')
    anchor = 'int daObjCtMecha11_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + """
    // Native globals construct before filesystem startup. Resolve these
    // original resource IDs once the first actor initializes.
    static const bool handlesReady = [] {
        RotatingClockHand_ModelFile.Construct(1488);
        RotatingClockHand_ClsnFile.Construct(1489);
        return true;
    }();
    (void)handlesReady;""")
    return text
