"""Rebind the recovered Tick Tock Clock gear/triangle resources for the PC."""


def transform(text):
    for kind in ('KaitendaiModelFile', 'KaitendaiCollisionFilePtr'):
        ctor = f'{kind}(unsigned int fileID) {{ pc_sharedfile_handle_construct(this, fileID); }}'
        dtor = f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}'
        assert text.count(ctor) == text.count(dtor) == 1, kind
        text = text.replace(ctor, f'{kind}(u32 fileID) {{ words[0] = fileID; words[1] = 0; }}')
        text = text.replace(dtor, f'~{kind}() {{}}')

    anchor = 'int daObjCtKaitendai_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + """
    // DS overlay initialization happens after FS startup. Native globals
    // construct earlier, so resolve the original IDs on first actor use.
    static const bool handlesReady = [] {
        data_ov065_0211d944.Construct(0x5c4);
        data_ov065_0211d934.Construct(0x5c6);
        data_ov065_0211d93c.Construct(0x5c5);
        data_ov065_0211d92c.Construct(0x5c7);
        return true;
    }();
    (void)handlesReady;""")

    marker = '// @symbol daObjCtKaitendai_c_classInit_CT_MECHA06'
    assert text.count(marker) == 1
    text = text.replace(marker, """
// The original two-row resource table contains DS addresses. Keep the
// original file IDs and CLPS bytes, but point at the live host objects.
extern KaitendaiModelFile data_ov065_0211d944;
extern KaitendaiModelFile data_ov065_0211d934;
extern KaitendaiCollisionFilePtr data_ov065_0211d93c;
extern KaitendaiCollisionFilePtr data_ov065_0211d92c;
extern "C" unsigned char data_ov035_021120f8[];
extern "C" unsigned char data_ov035_02112158[];
extern "C" KaitendaiResources data_ov065_0211d35c[] = {
    {&data_ov065_0211d944, &data_ov065_0211d93c,
     (CLPS_Block *)data_ov035_021120f8},
    {&data_ov065_0211d934, &data_ov065_0211d92c,
     (CLPS_Block *)data_ov035_02112158},
};

struct CtKaitendaiSpawnInfo {
    daObjCtKaitendai_c *(*factory)();
    u16 executeOrder, drawOrder;
    u32 actorFlags;
    s32 clipOffsetY, clipRadius, clipDistance, farDistance;
};
typedef char CtKaitendaiSpawnInfo_size_must_be_0x1c[
    sizeof(CtKaitendaiSpawnInfo) == 0x1c ? 1 : -1];
extern "C" daObjCtKaitendai_c *daObjCtKaitendai_c_classInit_CT_MECHA06();
extern "C" daObjCtKaitendai_c *daObjCtKaitendai_c_classInit_CT_MECHA07();
extern "C" CtKaitendaiSpawnInfo g_profile_CT_MECHA06 = {
    daObjCtKaitendai_c_classInit_CT_MECHA06,
    114, 237, 2, 0, 0x180000, 0x1000000, 0x1000000
};
extern "C" CtKaitendaiSpawnInfo g_profile_CT_MECHA07 = {
    daObjCtKaitendai_c_classInit_CT_MECHA07,
    115, 238, 2, 0x60000, 0x300000, 0x1000000, 0x1000000
};

""" + marker)
    return text
