"""Adapt gameplay Lakitu state callbacks and resource handles to the PC ABI."""
import re


def transform(text):
    def replace_once(old, new):
        nonlocal text
        if text.count(old) != 1:
            raise ValueError(f"Lakitu source anchor changed: {old[:70]}")
        text = text.replace(old, new, 1)

    replace_once("return new daJgm_c();",
                 """if (std::getenv("SM64DS_PC_AUTOMATION_ONLY") && std::getenv("SM64DS_LAKITU_TRACE"))
        std::fprintf(stderr, "[native Lakitu factory] called\\n");
    return new daJgm_c();""")
    anchor = "s32 daJgm_c::Behavior()\n{"
    replace_once("void daJgm_c::OnTurnIntoEgg(Player &player)\n{", """void daJgm_c::OnTurnIntoEgg(Player &player)
{
    if (std::getenv("SM64DS_PC_AUTOMATION_ONLY") && std::getenv("SM64DS_LAKITU_TRACE"))
        std::fprintf(stderr, "[native Lakitu swallowed] uid=%u character=%u\\n",
                     unsigned(uniqueID), unsigned(player.mCharacter));""")
    replace_once(anchor, anchor + """
    if (std::getenv("SM64DS_PC_AUTOMATION_ONLY") && std::getenv("SM64DS_LAKITU_TRACE")) {
        static unsigned calls = 0;
        if (calls == 0) {
            dActor_c *actor = this;
            const int eat = actor->OnYoshiTryEat();
            const int aim = actor->OnAimedAtWithEgg();
            std::fprintf(stderr, "[native Lakitu interaction probe] uid=%u eat=%d aim=%d\\n",
                         unsigned(uniqueID), eat, aim);
        }
        if (calls++ < 12) {
            std::fprintf(stderr, "[native Lakitu behavior] uid=%u pos=%d,%d,%d\\n",
                         unsigned(uniqueID), int(mPosX), int(mPosY), int(mPosZ));
        }
    }
""")
    replace_once("""if (_ZN8dActor_c22IsTooFarAwayFromPlayerE5Fix12IiE(
            this, v ? 0x1068000 : 0x7d0000))
        return 1;""", """int tooFar = _ZN8dActor_c22IsTooFarAwayFromPlayerE5Fix12IiE(
        this, v ? 0x1068000 : 0x7d0000);
    if (std::getenv("SM64DS_PC_AUTOMATION_ONLY") && std::getenv("SM64DS_LAKITU_TRACE")) {
        static unsigned samples[4096] = {};
        if ((samples[unsigned(uniqueID) % 4096]++ % 150) == 0) {
            Player *p = ClosestPlayer();
            std::fprintf(stderr, "[native Lakitu distance] uid=%u far=%d actor=%d,%d,%d player=%d,%d,%d found=%d\\n",
                unsigned(uniqueID), tooFar, int(mPosX), int(mPosY), int(mPosZ),
                p ? int(p->mPosX) : 0, p ? int(p->mPosY) : 0, p ? int(p->mPosZ) : 0, p != 0);
        }
    }
    if (tooFar) return 1;""")

    replace_once("        dActor_c::Spawn(\n            0x104,", """        if (std::getenv("SM64DS_PC_AUTOMATION_ONLY") && std::getenv("SM64DS_LAKITU_TRACE"))
            std::fprintf(stderr, "[native Lakitu throw] uid=%u\\n", unsigned(uniqueID));
        dActor_c::Spawn(
            0x104,""")

    for name in ("DaJgmModelFile", "DaJgmAnimationFilePtr", "DaJgmTexSequenceFilePtr"):
        pattern = r"struct " + name + r" : SharedFilePtr \{.*?\};"
        replacement = "struct " + name + " : SharedFilePtr { u16 fileId; u8 refs; void *file; };"
        text, count = re.subn(pattern, replacement, text, count=1, flags=re.S)
        if count != 1:
            raise ValueError(f"Missing resource wrapper {name}")

    resources = (
        ("DaJgmModelFile", "02127b50", 0x34c),
        ("DaJgmModelFile", "02127b48", 0x429),
        ("DaJgmModelFile", "02127b38", 0x42a),
        ("DaJgmAnimationFilePtr", "02127b28", 0x34f),
        ("DaJgmAnimationFilePtr", "02127b40", 0x34d),
        ("DaJgmTexSequenceFilePtr", "02127b20", 0x350),
        ("DaJgmTexSequenceFilePtr", "02127b30", 0x34e),
    )
    initialize = []
    for kind, address, file_id in resources:
        replace_once(f"{kind} data_ov077_{address}(0x{file_id:x});",
                     f"{kind} data_ov077_{address}{{}};")
        initialize.append(f"        data_ov077_{address}.Construct(0x{file_id:x});")
    anchor = "s32 daJgm_c::InitResources()\n{"
    replace_once("if (mShadowModel.InitCylinder() == 0)\n        return 0;",
                 """if (mShadowModel.InitCylinder() == 0) {
        if (std::getenv("SM64DS_PC_AUTOMATION_ONLY") && std::getenv("SM64DS_LAKITU_TRACE"))
            std::fprintf(stderr, "[native Lakitu init] shadow initialization failed\\n");
        return 0;
    }""")
    replace_once(anchor, anchor + "\n    if (std::getenv(\"SM64DS_PC_AUTOMATION_ONLY\") && std::getenv(\"SM64DS_LAKITU_TRACE\")) std::fprintf(stderr, \"[native Lakitu init] uid=%u\\n\", unsigned(uniqueID));\n    static const bool handlesReady = [] {\n" +
                 "\n".join(initialize) + "\n        return true;\n    }();\n    (void)handlesReady;")
    replace_once("*(BMD_File *)((int *)&data_ov077_02127b50)[1]",
                 "*(BMD_File *)data_ov077_02127b50.file")
    replace_once("*(BTP_File *)((int *)t)[1]",
                 "*(BTP_File *)static_cast<DaJgmTexSequenceFilePtr *>(t)->file")
    replace_once("~JgmVector3();", "~JgmVector3() {}")
    replace_once("void ApproachLinear2(short &v, short t, short step);",
                 "int ApproachLinear2(short &v, short t, short step);")

    states = ("Hover", "Throw", "YoshiMouth", "Spit", "Fall")
    rows = [f"    {{&daJgm_c::Enter{state}State, &daJgm_c::Update{state}State}}" for state in states]
    text, count = re.subn(r"DaJgmStateHandlers data_ov077_02127bc4\[5\] = \{.*?\};",
                          lambda _: "DaJgmStateHandlers data_ov077_02127bc4[5] = {\n" +
                          ",\n".join(rows) + "\n};", text, count=1, flags=re.S)
    if count != 1:
        raise ValueError("Missing Lakitu state table")
    anchor = "void daJgm_c::SetState(int state)\n{"
    replace_once(anchor, anchor + """
    if (std::getenv("SM64DS_PC_AUTOMATION_ONLY") && std::getenv("SM64DS_LAKITU_TRACE"))
        std::fprintf(stderr, "[native Lakitu state] uid=%u state=%d pos=%d,%d,%d\\n",
            unsigned(uniqueID), state, int(mPosX), int(mPosY), int(mPosZ));
""")
    text += """
SharedFilePtr *data_ov077_02127238[] = {
    &data_ov077_02127b28, &data_ov077_02127b40
};
SharedFilePtr *data_ov077_02127230[] = {
    &data_ov077_02127b20, &data_ov077_02127b30
};
static_assert(sizeof(DaJgmModelFile) == 8, "Lakitu model handle size");
static_assert(sizeof(DaJgmStateHandler) == 4, "Lakitu state callback size");
static_assert(sizeof(daJgm_c) == 0x420, "Lakitu actor layout");
static_assert(offsetof(daJgm_c, mModelAnim) == 0xd4, "Lakitu animation offset");
static_assert(offsetof(daJgm_c, mModel) == 0x138, "Lakitu model offset");
static_assert(offsetof(daJgm_c, mdCcAcPos_c) == 0x1c4, "Lakitu collision offset");
static_assert(offsetof(daJgm_c, mTimer) == 0x41c, "Lakitu timer offset");
"""
    return "#include <cstddef>\n#include <cstdio>\n#include <cstdlib>\n" + text



