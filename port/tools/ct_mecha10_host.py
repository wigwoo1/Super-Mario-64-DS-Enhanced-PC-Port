"""Adapt the original Tick Tock Clock cog and decorative gear resources."""


def transform(text):
    start = text.index('struct Mecha10ModelFilePtr :')
    end = text.index('extern "C" {', start)
    text = (text[:start] +
            'struct Mecha10ModelFilePtr : SharedFilePtr { u32 words[2]; };\n'
            'struct Mecha10ClsnFilePtr : SharedFilePtr { u32 words[2]; };\n' + text[end:])
    anchor = 'int daObjCtMecha10_c::InitResources()\n{'
    if text.count(anchor) != 1:
        raise ValueError('clock cog initialization changed')
    text = text.replace(anchor, anchor + """
    static const bool ready = [] {
        reinterpret_cast<SharedFilePtr *>(&data_ov035_02112c78)->Construct(1486);
        reinterpret_cast<SharedFilePtr *>(&data_ov035_02112c68)->Construct(1487);
        reinterpret_cast<SharedFilePtr *>(&data_ov035_02112c70)->Construct(1490);
        reinterpret_cast<SharedFilePtr *>(&data_ov035_02112c60)->Construct(1491);
        return true;
    }();
    (void)ready;""")
    behavior = 'int daObjCtMecha10_c::Behavior()\n{'
    if text.count(behavior) != 1: raise ValueError('clock cog behavior changed')
    text = text.replace(behavior, behavior + """
    if (actorID == 119 && std::getenv("SM64DS_PC_CLOCK_COG_TRACE") && ntr::rt_frame()%60==0) {
        const auto &c = mMeshCollider;
        std::fprintf(stderr, "[native clock collider] tick=%llu uid=%u enabled=%d slot=%u owner_matches=%d mesh=%d radius=%d pos=%d,%d,%d matrix=%d,%d,%d scale=%d\\n",
            static_cast<unsigned long long>(ntr::rt_frame()), unsigned(uniqueID),
            const_cast<dBgW_KcMbg &>(c).IsEnabled(), unsigned(c.slotIdx), c.owner==this,
            c.kclFile!=nullptr, int(mClipRadius), int(mPosX), int(mPosY), int(mPosZ),
            int(c.newScaledMat.t.x), int(c.newScaledMat.t.y), int(c.newScaledMat.t.z), int(c.scale));
    }
    if (const char *path=std::getenv("SM64DS_PC_CLOCK_COG_TRACE")) {
        static FILE *f=std::fopen(path,"w");
        if (f && ntr::rt_frame()%10==0) {
            std::fprintf(f,"%llu,%u,%u,%d,%d,%d\\n",
                static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),
                unsigned(actorID),int(mRotationState),int(mAngleY),int(mTargetAngleY));
            std::fflush(f);
        }
    }""")
    start = text.index('/* Construction order.')
    text = text[:start]
    old = '    mModel.Render(0);'
    if text.count(old) != 1: raise ValueError('clock cog render changed')
    text = '#include "hal/actor_render_probe.h"\n' + text.replace(old, '    { pc_render_probe::Scope probe(this,0,&mModel.mat4x3); mModel.Render(0); }')
    return '#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n' + text + """extern "C" {
Mecha10ModelFilePtr data_ov035_02112c78 = {};
Mecha10ClsnFilePtr data_ov035_02112c68 = {};
Mecha10ModelFilePtr data_ov035_02112c70 = {};
Mecha10ModelFilePtr data_ov035_02112c60 = {};
}
"""
