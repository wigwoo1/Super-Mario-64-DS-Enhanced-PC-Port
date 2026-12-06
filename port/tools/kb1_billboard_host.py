"""Resolve the recovered orange-ball billboard model after native filesystem startup."""


def transform(text):
    old_ctor = "Kb1BillboardModelFilePtr(unsigned int fileID) { pc_sharedfile_handle_construct(this, fileID); }"
    old_dtor = "~Kb1BillboardModelFilePtr() { pc_sharedfile_handle_destroy(this); }"
    anchor = "int daObjKb1Billboard_c::InitResources()\n{"
    assert text.count(old_ctor) == text.count(old_dtor) == text.count(anchor) == 1
    text = text.replace(old_ctor,
                        "Kb1BillboardModelFilePtr(u32 fileID) { words[0] = fileID; words[1] = 0; }")
    text = text.replace(old_dtor, "~Kb1BillboardModelFilePtr() {}")
    text = text.replace(anchor, anchor + """
    // The original overlay initialized this handle after filesystem startup.
    // Native C++ globals run earlier, so resolve it when the first actor loads.
    static const bool handleReady = [] {
        data_ov044_02111680.Construct(1570);
        return true;
    }();
    (void)handleReady;""")
    return text
