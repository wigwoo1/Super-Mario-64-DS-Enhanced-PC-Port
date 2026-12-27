"""PC host bindings for original moving bars, profiles 53 and 54."""
def transform(text):
    def once(old,new):
        nonlocal text
        if text.count(old)!=1: raise ValueError("Dossun anchor: "+old[:65])
        text=text.replace(old,new,1)
    once("struct CLPS_Block;", """struct CLPS_Block;
struct BarFile : SharedFilePtr { u32 words[2]; };
extern "C" CLPS_Block data_ov015_021135b4;
extern "C" CLPS_Block data_ov015_02113634;
static BarFile barFiles[4] = {};
static void initBarFiles() {
    static const bool ready=[] {
        for (int i=0;i<4;++i) barFiles[i].Construct(1419+i);
        return true;
    }();
    (void)ready;
}
extern "C" {
void func_ov015_02111ce0(daObjBk_Dossunbar_c *);
void func_ov015_02111d28(daObjBk_Dossunbar_c *);
void func_ov015_02111d4c(daObjBk_Dossunbar_c *);
void func_ov015_02111d8c(daObjBk_Dossunbar_c *);
void func_ov015_02111d98(daObjBk_Dossunbar_c *);
void func_ov015_02111dd4(daObjBk_Dossunbar_c *);
void func_ov015_02111df4(daObjBk_Dossunbar_c *);
void func_ov015_02111e60(daObjBk_Dossunbar_c *);
void func_ov015_02111e80(daObjBk_Dossunbar_c *);
void func_ov015_02111ee0(daObjBk_Dossunbar_c *);
void func_ov015_02111eec(daObjBk_Dossunbar_c *);
void func_ov015_02111f4c(daObjBk_Dossunbar_c *);
void func_ov015_02111f6c(daObjBk_Dossunbar_c *);
void func_ov015_02111fac(daObjBk_Dossunbar_c *);
}
""")
    a=text.index("    int j0 = mVariant * 0xc;")
    b=text.index("    func_020393d4(",a)
    text=text[:a]+"""    initBarFiles();
    int index=mVariant ? 0 : 2;
    mModel.SetFile((BMD_File *)Model::LoadFile(barFiles[index]),1,-1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    void *kclFile=dBgW_Kc::LoadFile(barFiles[index+1]);
    _ZN10dBgW_KcMbg7SetFileEP8KCL_FileRK9Matrix4x35Fix12IiEsR10CLPS_Block(
        &mMeshCollider,(int)kclFile,&mClsnMat,0x1000,mAngleY,
        mVariant ? (void *)&data_ov015_021135b4 : (void *)&data_ov015_02113634);
""" + text[b:]
    once("(this->*(data_ov015_021149ec[mState].handler))();", """switch(mState) {
    case 0: func_ov015_02111f6c(this); break;
    case 1: func_ov015_02111eec(this); break;
    case 2: func_ov015_02111e80(this); break;
    case 3: func_ov015_02111df4(this); break;
    case 4: func_ov015_02111d98(this); break;
    case 5: func_ov015_02111d4c(this); break;
    case 6: func_ov015_02111ce0(this); break;
    }""")
    once("""    (*(SharedFilePtr **)((char *)&data_ov015_02114534 + mVariant * 0xc))->Release();
    (*(SharedFilePtr **)((char *)&data_ov015_02114538 + mVariant * 0xc))->Release();""",
    """    int index=mVariant ? 0 : 2;
    barFiles[index].Release();
    barFiles[index+1].Release();""")
    a=text.index("    VtEntry *e =")
    b=text.index("    self->mState = idx;",a)
    text=text[:a]+"""    switch(idx) {
    case 0: func_ov015_02111fac(self); break;
    case 1: func_ov015_02111f4c(self); break;
    case 2: func_ov015_02111ee0(self); break;
    case 3: func_ov015_02111e60(self); break;
    case 4: func_ov015_02111dd4(self); break;
    case 5: func_ov015_02111d8c(self); break;
    case 6: func_ov015_02111d28(self); break;
    default: return;
    }
""" + text[b:]
    once("s32 daObjBk_Dossunbar_c::Render()\n{", """s32 daObjBk_Dossunbar_c::Render()
{
    pc_render_probe::Scope probe(this,0,&mModel.mat4x3);""")
    return '#include "hal/actor_render_probe.h"\n' + text
