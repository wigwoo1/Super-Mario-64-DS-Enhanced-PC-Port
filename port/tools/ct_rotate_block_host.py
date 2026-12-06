"""Bind Tick Tock Clock cube/prism resources after native filesystem startup."""


def transform(text):
    for kind in ('RotateBlockModelFile', 'RotateBlockCollisionFilePtr'):
        ctor = f'{kind}(unsigned int fileID) {{ pc_sharedfile_handle_construct(this, fileID); }}'
        dtor = f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}'
        assert text.count(ctor) == text.count(dtor) == 1, kind
        text = text.replace(ctor, f'{kind}(u32 fileID) {{ words[0] = fileID; words[1] = 0; }}')
        text = text.replace(dtor, f'~{kind}() {{}}')

    anchor = 'int daObjCtRotateBlock_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + """
    // Retail overlay constructors run after FS initialization. Native global
    // constructors run earlier, so resolve the same six IDs on first use.
    static const bool handlesReady = [] {
        data_ov065_0211d814.Construct(0x5b6);
        data_ov065_0211d824.Construct(0x5b9);
        data_ov065_0211d83c.Construct(0x5b8);
        data_ov065_0211d81c.Construct(0x5bb);
        data_ov065_0211d834.Construct(0x5b7);
        data_ov065_0211d82c.Construct(0x5ba);
        return true;
    }();
    (void)handlesReady;""")

    # The retail resource rows overlap three labels at offsets 0, 4 and 8.
    # Retarget all reads to a single live six-pointer array, retaining the
    # original twelve-byte row stride and avoiding a generated ROM pointer copy.
    replacements = {
        'data_ov065_0211cfd0 +': '((char *)pc_ct_rotate_resources) +',
        'data_ov065_0211cfd4 +': '((char *)pc_ct_rotate_resources + 4) +',
        '(char *)data_ov065_0211cfd8 +': '(char *)pc_ct_rotate_resources + 8 +',
    }
    for old, new in replacements.items():
        assert old in text, old
        text = text.replace(old, new)

    marker = '// @symbol _ZN20daObjCtRotateBlock_cD1Ev'
    assert text.count(marker) == 1
    text = text.replace(marker, """
extern RotateBlockModelFile data_ov065_0211d814;
extern RotateBlockModelFile data_ov065_0211d824;
extern RotateBlockModelFile data_ov065_0211d83c;
extern RotateBlockModelFile data_ov065_0211d81c;
extern RotateBlockCollisionFilePtr data_ov065_0211d834;
extern RotateBlockCollisionFilePtr data_ov065_0211d82c;
extern "C" unsigned char data_ov035_02112138[];
extern "C" unsigned char data_ov035_02112178[];

// The pair of rotating submodels is a separate original pointer array.
void *data_ov065_0211c0a8[] = {
    &data_ov065_0211d83c, &data_ov065_0211d81c,
};
void *pc_ct_rotate_resources[] = {
    &data_ov065_0211d814, &data_ov065_0211d834, data_ov035_02112138,
    &data_ov065_0211d824, &data_ov065_0211d82c, data_ov035_02112178,
};

struct CtRotateBlockSpawnInfo {
    daObjCtRotateBlock_c *(*factory)();
    u16 executeOrder, drawOrder;
    u32 actorFlags;
    s32 clipOffsetY, clipRadius, clipDistance, farDistance;
};
typedef char CtRotateBlockSpawnInfo_size_must_be_0x1c[
    sizeof(CtRotateBlockSpawnInfo) == 0x1c ? 1 : -1];
extern "C" daObjCtRotateBlock_c *daObjCtRotateBlock_c_classInit_CT_MECHA01();
extern "C" daObjCtRotateBlock_c *daObjCtRotateBlock_c_classInit_CT_MECHA02();
extern "C" CtRotateBlockSpawnInfo g_profile_CT_MECHA01 = {
    daObjCtRotateBlock_c_classInit_CT_MECHA01,
    108, 231, 0, 0, 0x1c0000, 0x1000000, 0x2000000
};
extern "C" CtRotateBlockSpawnInfo g_profile_CT_MECHA02 = {
    daObjCtRotateBlock_c_classInit_CT_MECHA02,
    109, 232, 0, 0, 0x200000, 0x1000000, 0x2000000
};

""" + marker)
    return text
