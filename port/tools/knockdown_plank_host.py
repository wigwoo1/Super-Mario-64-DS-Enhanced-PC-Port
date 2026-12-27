"""Initialize the original knock-down plank's resource handles on PC."""


def transform(text):
    def once(old, new):
        nonlocal text
        if text.count(old) != 1:
            raise ValueError("Knock-down plank source anchor changed: " + old[:70])
        text = text.replace(old, new, 1)

    start = text.index("struct BkBotaosiModelFilePtr :")
    end = text.index('extern "C" {', start)
    text = text[:start] + """struct BkBotaosiModelFilePtr : SharedFilePtr { u32 words[2]; };
struct BkBotaosiCollisionFilePtr : SharedFilePtr { u32 words[2]; };

""" + text[end:]
    once("BkBotaosiModelFilePtr data_ov015_0211497c(1417);\nBkBotaosiCollisionFilePtr data_ov015_02114974(1418);",
         """extern "C" {
BkBotaosiModelFilePtr data_ov015_0211497c={};
BkBotaosiCollisionFilePtr data_ov015_02114974={};
}""")
    anchor = "int daObjBk_Botaosi_c::InitResources()"
    if anchor not in text:
        anchor = "s32 daObjBk_Botaosi_c::InitResources()"
    once(anchor, """extern "C" {
extern BkBotaosiModelFilePtr data_ov015_0211497c;
extern BkBotaosiCollisionFilePtr data_ov015_02114974;
}
""" + anchor)
    once(anchor + "\n{", anchor + """
{
    static const bool ready=[] {
        data_ov015_0211497c.Construct(1417);
        data_ov015_02114974.Construct(1418);
        return true;
    }();
    (void)ready;""")
    once("int daObjBk_Botaosi_c::Render()\n{", """int daObjBk_Botaosi_c::Render()
{
    pc_render_probe::Scope probe(this,0,&mModel.mat4x3);""")
    once("int daObjBk_Botaosi_c::Behavior()\n{", """int daObjBk_Botaosi_c::Behavior()
{
    if (std::getenv(\"SM64DS_PC_AUTOMATION_ONLY\") && std::getenv(\"SM64DS_PC_PLANK_TRACE\")) {
        static int last=-1;
        if (last != mState) {
            last=mState;
            std::fprintf(stderr, \"[native plank] uid=%u state=%u angle=%d timer=%d\\n\", unsigned(uniqueID), unsigned(mState), int(mAngleX), int(mWobbleTimer));
        }
    }""")
    for method in ("OnKicked", "OnAttacked2"):
        anchor = "daObjBk_Botaosi_c::" + method + "(dActor_c &other)\n{"
        once(anchor, anchor + """
    if (std::getenv(\"SM64DS_PC_AUTOMATION_ONLY\") && std::getenv(\"SM64DS_PC_PLANK_TRACE\")) {
        std::fprintf(stderr, \"[native plank event] method=""" + method + """ uid=%u state=%u dy=%d timer=%d\\n\",
            unsigned(uniqueID), unsigned(mState), int(other.mPosY-mPosY), int(mWobbleTimer));
    }""")
    return '#include <cstdio>\n#include <cstdlib>\n#include "hal/actor_render_probe.h"\n' + text
