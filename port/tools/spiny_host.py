"""Connect the recovered Spiny state handlers and shared resources on PC."""
def transform(text):
    a = text.index("/* SharedFilePtr publishes no fields.")
    b = text.index('extern "C" {', a)
    text = text[:a] + """
extern "C" void pc_sharedfile_handle_construct(void *, unsigned int);
struct TgzFile : SharedFilePtr {
    u16 id; u8 refs; void *file;
    void Construct(unsigned int value) { pc_sharedfile_handle_construct(this,value); }
};
static TgzFile tgzStill{}, tgzModel{}, tgzAnim{};
#define TGZ_BCA (tgzAnim.file)
""" + text[b:]
    text = text.replace("data_ov077_02127b48", "tgzStill").replace("data_ov077_02127b38", "tgzModel").replace("data_ov077_02127c14", "tgzAnim")
    a = text.index("typedef void (daTgz_c::*TgzState)();")
    b = text.index("// @symbol _ZN7daTgz_c16CleanupResourcesEv", a)
    states = [
        ("25dd4","25bb4"), ("25b1c","25a54"), ("25a0c","25908"),
        ("258dc","25830"), ("256b4","25550"), ("25480","253a4")]
    decl = "extern \"C\" int func_ov077_02125dd4(daTgz_c *);\n"
    decl = decl.replace('\"','"')
    table = """
struct TgzState { void (*enter)(daTgz_c *); int (*update)(daTgz_c *); };
static const TgzState tgzStates[] = {
"""
    for enter, update in states:
        table += "    {+[](daTgz_c *p){ func_ov077_021" + enter + "(p); }, func_ov077_021" + update + "},\n"
    table += """};
extern "C" void func_ov077_02125e20(daTgz_c *p) {
    static_cast<const TgzState *>(p->mStateDesc)->update(p);
}
extern "C" void func_ov077_02125e5c(daTgz_c *p) {
    static_cast<const TgzState *>(p->mStateDesc)->enter(p);
}
extern "C" void func_ov077_02125e94(daTgz_c *p, int i) {
    if (i < 0 || i >= 6) return;
    p->mStateDesc = const_cast<TgzState *>(&tgzStates[i]);
    func_ov077_02125e5c(p);
}

"""
    text = text[:a] + decl + table + text[b:]
    anchor = "int daTgz_c::InitResources()\n{"
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+"""
    static const bool loaded=[] {
        tgzStill.Construct(0x429); tgzModel.Construct(0x42a); tgzAnim.Construct(0x42b);
        return true;
    }();
    (void)loaded;
""")
    text=text.replace("extern DaJgmModelFile tgzStill;", "").replace("extern DaJgmModelFile tgzModel;", "")
    text=text.replace("int *src = (int *)(int)&carrier->mPosX;", "const int *src = &carrier->mPosX;")
    text=text.replace("return (int *)new daTgz_c;", "return new daTgz_c();").replace('extern "C" int *daTgz_c_classInit(void)', 'extern "C" daTgz_c *daTgz_c_classInit()')
    dispatch = "    p->mStateDesc = const_cast<TgzState *>(&tgzStates[i]);"
    assert text.count(dispatch)==1
    text=text.replace(dispatch, """    if (std::getenv("SM64DS_PC_AUTOMATION_ONLY") && std::getenv("SM64DS_LAKITU_TRACE"))
        std::fprintf(stderr,"[native Spiny state] uid=%u state=%d\\n",unsigned(p->uniqueID),i);
""" + dispatch)
    anchor = "int daTgz_c::Behavior()\n{"
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+"""
    if (std::getenv("SM64DS_PC_AUTOMATION_ONLY") && std::getenv("SM64DS_LAKITU_TRACE") &&
        ntr::rt_frame()%15==0)
        std::fprintf(stderr,"[native Spiny behavior] tick=%llu uid=%u state=%d pos=%d,%d,%d ground=%u\\n",
            static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),mState,
            int(mPosX),int(mPosY),int(mPosZ),unsigned(mWithMeshClsn.IsOnGround()));
""")
    return '#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n' + text + '\nstatic_assert(sizeof(daTgz_c)==0x3ec, "Spiny actor layout");\n'
