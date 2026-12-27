"""Resolve the four slide billboard model handles after filesystem startup."""


def transform(text):
    def replace(old, new):
        nonlocal text
        assert text.count(old) == 1, old
        text = text.replace(old, new, 1)

    replace("    HsBillboardModelFilePtr(unsigned int fileId) { pc_sharedfile_handle_construct(this, fileId); }",
            "    HsBillboardModelFilePtr(unsigned int fileID) { words[0]=words[1]=0; }")
    replace("    ~HsBillboardModelFilePtr() { pc_sharedfile_handle_destroy(this); }",
            "    ~HsBillboardModelFilePtr() {}")
    replace("extern SharedFilePtr *data_ov031_02111424[];", """
extern HsBillboardModelFilePtr data_ov031_02111a08;
extern HsBillboardModelFilePtr data_ov031_02111a00;
extern HsBillboardModelFilePtr data_ov031_02111a10;
extern HsBillboardModelFilePtr data_ov031_02111a18;
extern "C" void pc_sharedfile_handle_construct(void *, unsigned int);
static SharedFilePtr *data_ov031_02111424[] = {
    &data_ov031_02111a08, &data_ov031_02111a00,
    &data_ov031_02111a10, &data_ov031_02111a18
};""")
    anchor = "int daObjHsBillboard_c::InitResources()\n{"
    replace(anchor, anchor + """
    static const bool handlesReady = [] {
        const unsigned ids[] = {1565, 1566, 1569, 1564};
        for (unsigned i=0; i<4; ++i)
            pc_sharedfile_handle_construct(data_ov031_02111424[i], ids[i]);
        return true;
    }();
    (void)handlesReady;""")
    replace("    mModel.SetFile(file, 1, -1);", """    mModel.SetFile(file, 1, -1);
    if (std::getenv("SM64DS_PC_TEST_HS_BILLBOARD_FIXTURE")) {
        const unsigned ids[] = {1565,1566,1569,1564};
        std::fprintf(stderr, "[hs billboard init] id=%u variant=%u file=%u\\n",
            unsigned(actorID), unsigned(mVariant), ids[mVariant]);
    }""")
    replace("int daObjHsBillboard_c::Render()\n{", """int daObjHsBillboard_c::Render()
{
    pc_render_probe::Scope probe(this,0,&mModel.mat4x3);
    if (std::getenv("SM64DS_PC_TEST_HS_BILLBOARD_FIXTURE")) {
        static unsigned seen=0;
        const unsigned bit=1u << mVariant;
        if (!(seen & bit)) {
            seen |= bit;
            std::fprintf(stderr, "[hs billboard render] id=%u variant=%u\\n",
                unsigned(actorID), unsigned(mVariant));
        }
    }""")
    return '#include "hal/actor_render_probe.h"\n' + "#include <cstdio>\n#include <cstdlib>\n" + text
