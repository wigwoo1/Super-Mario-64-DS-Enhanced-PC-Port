"""Bind Spindel's original model and collision handles lazily on PC."""


def transform(text):
    def once(old, new):
        nonlocal text
        if text.count(old) != 1:
            raise ValueError("Spindel source anchor changed: " + old[:70])
        text = text.replace(old, new, 1)

    start = text.index("struct DgrModelFilePtr :")
    end = text.index("enum {", start)
    text = text[:start] + """struct DgrModelFilePtr : SharedFilePtr { unsigned int words[2]; };
struct DgrCollisionFilePtr : SharedFilePtr { unsigned int words[2]; };

""" + text[end:]
    once("""DgrModelFilePtr data_ov025_02113a68(730);
DgrCollisionFilePtr data_ov025_02113a60(731);""", """extern "C" {
DgrModelFilePtr data_ov025_02113a68={};
DgrCollisionFilePtr data_ov025_02113a60={};
}""")
    once("s32 daDgr_c::InitResources()\n{", """extern "C" {
extern DgrModelFilePtr data_ov025_02113a68;
extern DgrCollisionFilePtr data_ov025_02113a60;
}
s32 daDgr_c::InitResources()
{
    static const bool ready=[] {
        data_ov025_02113a68.Construct(730);
        data_ov025_02113a60.Construct(731);
        return true;
    }();
    (void)ready;""")
    once("s32 daDgr_c::Behavior()\n{", """s32 daDgr_c::Behavior()
{
    if (std::getenv("SM64DS_PC_AUTOMATION_ONLY") && std::getenv("SM64DS_PC_SPINDEL_TRACE")) {
        static unsigned calls=0;
        if ((calls++ % 15)==0)
            std::fprintf(stderr, "[native spindel] uid=%u timer=%u stage=%d pos=%d,%d,%d\\n",
                unsigned(uniqueID), unsigned(mPhaseTimer), int(mRollStage),
                int(mPosX), int(mPosY), int(mPosZ));
    }""")
    once("s32 daDgr_c::Render()\n{", """s32 daDgr_c::Render()
{
    pc_render_probe::Scope probe(this,0,&mModel.mat4x3);""")
    return '#include <cstdio>\n#include <cstdlib>\n#include "hal/actor_render_probe.h"\n' + text
