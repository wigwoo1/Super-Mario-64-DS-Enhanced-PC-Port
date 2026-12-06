"""Adapt the recovered cloud actor's model handle for native startup order."""


def transform(text):
    old_ctor = "KumoModelFilePtr(unsigned int fileID) { pc_sharedfile_handle_construct(this, fileID); }"
    old_dtor = "~KumoModelFilePtr() { pc_sharedfile_handle_destroy(this); }"
    anchor = "int daObjKumo_c::InitResources()\n{"
    assert text.count(old_ctor) == text.count(old_dtor) == text.count(anchor) == 1
    text = text.replace(old_ctor, "KumoModelFilePtr(u32 fileID) { words[0] = fileID; words[1] = 0; }")
    text = text.replace(old_dtor, "~KumoModelFilePtr() {}")
    text = text.replace(anchor, anchor + """
    // Overlay static constructors ran after the DS filesystem started.
    // The PC global is constructed earlier, so resolve its file on first use.
    static const bool handleReady = [] {
        data_ov039_021118e4.Construct(1141);
        return true;
    }();
    (void)handleReady;""")
    return text
