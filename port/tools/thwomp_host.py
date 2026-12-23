"""Host resource handles for the recovered native Thwomp."""


def transform(text):
    def replace(old, new):
        nonlocal text
        if text.count(old) != 1:
            raise ValueError("Thwomp source changed: " + old[:80])
        text = text.replace(old, new)
    start = text.index("struct DsnModelFilePtr :")
    end = text.index('extern "C" {', start)
    text = text[:start] + """struct DsnModelFilePtr { u32 words[2]; };
struct DsnCollisionFileHandle { u32 words[2]; };
struct DsnTextureSeqFileHandle { u32 words[2]; };

""" + text[end:]
    tail = """DsnModelFilePtr data_ov091_02135620(0x2f4);
DsnCollisionFileHandle data_ov091_02135618(0x2f6);
DsnTextureSeqFileHandle data_ov091_02135610(0x2f5);"""
    replace(tail, """extern "C" {
DsnModelFilePtr data_ov091_02135620={};
DsnCollisionFileHandle data_ov091_02135618={};
DsnTextureSeqFileHandle data_ov091_02135610={};
extern unsigned char data_ov091_02135100[];
}""")
    replace('int daDsn_c::InitResources()\n{', """int daDsn_c::InitResources()
{
    static const bool ready=[] {
        reinterpret_cast<SharedFilePtr *>(&data_ov091_02135620)->Construct(0x2f4);
        reinterpret_cast<SharedFilePtr *>(&data_ov091_02135618)->Construct(0x2f6);
        reinterpret_cast<SharedFilePtr *>(&data_ov091_02135610)->Construct(0x2f5);
        return true;
    }();
    (void)ready;
    static int files[6] = {int(&data_ov091_02135620),int(&data_ov091_02135618),
        int(data_ov091_02135100),int(&data_ov091_02135610),0x140000,0xe6000};""")
    replace('    mFileTable = (int)data_ov091_02135138;', '    mFileTable = (int)files;')
    replace('int daDsn_c::Behavior()\n{', """int daDsn_c::Behavior()
{
    if (std::getenv("SM64DS_PC_THWOMP_TRACE") && ntr::rt_frame()%60==0) {
        auto &c=mMeshCollider;
        std::fprintf(stderr,"[native thwomp registry] tick=%llu uid=%u enabled=%d slot=%u owner=%d mesh=%p\\n",
            static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),
            c.IsEnabled(),unsigned(c.slotIdx),c.owner==this,static_cast<void *>(c.kclFile));
        int lo[3]={2147483647,2147483647,2147483647};
        int hi[3]={-2147483647,-2147483647,-2147483647};
        if (c.kclFile && c.kclFile->positions && c.kclFile->normals) {
            auto *v=c.kclFile->positions;
            auto n=(reinterpret_cast<const char *>(c.kclFile->normals)-reinterpret_cast<const char *>(v))/sizeof(*v);
            if (n>0 && n<100000) {
                for (int i=0;i<n;i++) for(int j=0;j<3;j++) {
                    if(v[i][j]<lo[j]) lo[j]=v[i][j];
                    if(v[i][j]>hi[j]) hi[j]=v[i][j];
                }
                std::fprintf(stderr,"[native thwomp collider] tick=%llu uid=%u enabled=%d slot=%u owner=%d scale=%d pos=%d,%d,%d bounds=%d,%d,%d:%d,%d,%d\\n",
                    static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),
                    c.IsEnabled(),unsigned(c.slotIdx),c.owner==this,int(c.scale),
                    int(mPosX),int(mPosY),int(mPosZ),lo[0],lo[1],lo[2],hi[0],hi[1],hi[2]);
            }
        }
    }
    if (const char *path=std::getenv("SM64DS_PC_THWOMP_TRACE")) {
        static FILE *f=std::fopen(path,"w");
        if (f && ntr::rt_frame()%10==0) {
            std::fprintf(f,"%llu,%u,%d,%d,%d,%d\\n",
                static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),
                int(mState),int(mTriggered),int(mPosY),int(mHoldTimer));
            std::fflush(f);
        }
    }""")
    return 'extern "C" unsigned char data_ov091_02135100[];\n#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n' + text

def transform_base(text):
    old = "    mModel.Render(0);"
    if text.count(old) != 1:
        raise ValueError("Thwomp shared render changed")
    return '#include "hal/actor_render_probe.h"\n' + text.replace(
        old, '    { pc_render_probe::Scope probe(this,0,&mModel.mat4x3); mModel.Render(0); }')
