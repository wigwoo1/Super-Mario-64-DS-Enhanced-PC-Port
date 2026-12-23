"""Bind Grindel's original collision and model to the shared crusher code."""


def transform(text):
    def replace(old, new):
        nonlocal text
        if text.count(old) != 1:
            raise ValueError("Grindel source changed: " + old[:80])
        text = text.replace(old, new)
    start = text.index("struct DkkModelFilePtr :")
    end = text.index("typedef char DkkModelFilePtr", start)
    text = text[:start] + """struct DkkModelFilePtr { unsigned int words[2]; };
struct DkkClsnFileHandler { unsigned int words[2]; };
""" + text[end:]
    replace("""DkkModelFilePtr data_ov025_02113a88(0x2dc);
DkkClsnFileHandler data_ov025_02113a90(0x2dd);""", """extern "C" {
DkkModelFilePtr data_ov025_02113a88={};
DkkClsnFileHandler data_ov025_02113a90={};
}""")
    replace("int daDkk_c::InitResources()\n{", """extern "C" {
extern DkkModelFilePtr data_ov025_02113a88;
extern DkkClsnFileHandler data_ov025_02113a90;
}
int daDkk_c::InitResources()
{
    static const bool ready=[] {
        reinterpret_cast<SharedFilePtr *>(&data_ov025_02113a88)->Construct(0x2dc);
        reinterpret_cast<SharedFilePtr *>(&data_ov025_02113a90)->Construct(0x2dd);
        return true;
    }();
    (void)ready;
    static int files[6]={int(&data_ov025_02113a88),int(&data_ov025_02113a90),
                         int(data_ov025_02112d28),0,0x1a0000,0x170000};""")
    replace("    mFileTable = (s32)data_ov025_02113814;", "    mFileTable = (s32)files;")
    replace("int daDkk_c::Behavior()\n{", """int daDkk_c::Behavior()
{
    if (const char *path=std::getenv("SM64DS_PC_GRINDEL_TRACE")) {
        static FILE *f=std::fopen(path,"w");
        if (f && ntr::rt_frame()%10==0) {
            std::fprintf(f,"%llu,%u,%d,%d,%d,%d\\n",
                static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),
                int(mState),int(mPosX),int(mPosY),int(mPosZ));
            std::fflush(f);
        }
    }""")
    return 'extern "C" unsigned char data_ov025_02112d28[];\n#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n' + text
