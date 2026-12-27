"""PC resource lifetime and isolated diagnostics for the HMC shutter."""
def transform(text):
    from battlefield_platform_host import lazy_handles
    text = lazy_handles(text, ('CvShutterModelFilePtr', 'CvShutterCollisionFilePtr'))
    old = 'extern ResourceDescriptor data_ov021_021148d0;'
    assert text.count(old) == 1
    text = text.replace(old, 'ResourceDescriptor data_ov021_021148d0;', 1)
    anchor = '    return func_ov002_020bad10(this, &data_ov021_021148d0);'
    assert text.count(anchor) == 1
    text = text.replace(anchor, '    pc_cv_shutter_resources();\n'+anchor, 1)
    anchor = '    return r;'
    assert text.count(anchor) == 1
    text = text.replace(anchor, r'''    if ((std::getenv("SM64DS_CV_SHUTTER_FIXTURE") || std::getenv("SM64DS_CV_SHUTTER_ORIGINAL_FIXTURE")) && std::getenv("SM64DS_PC_AUTOMATION_ONLY")) {
        static unsigned fixture_frames=0;
        if (++fixture_frames==120) _ZN5Event6SetBitEj(mEventBit);
    }
    if (std::getenv("SM64DS_CV_SHUTTER_TRACE") && std::getenv("SM64DS_PC_AUTOMATION_ONLY")) {
        static unsigned samples=0;
        if ((samples++ % 30)==0)
            std::fprintf(stderr,"[native cv shutter] uid=%u timer=%u event=%u angle=%d collision=%u\n",
                unsigned(uniqueID),unsigned(mTimer),unsigned(mEventBit),int(mAngleY),
                unsigned(mMeshCollider.IsEnabled()));
    }
'''+anchor, 1)
    text = r'''#include <cstdio>
#include <cstdlib>
extern "C" void pc_cv_shutter_resources();
extern "C" void _ZN5Event6SetBitEj(unsigned);
'''+text
    text += r'''
extern "C" unsigned char data_ov021_02113a00[];
extern "C" void pc_cv_shutter_resources() {
    static bool ready = false;
    if (ready) return;
    data_ov021_02114a6c.Construct(1497);
    data_ov021_02114a64.Construct(1498);
    data_ov021_021148d0 = {&data_ov021_02114a6c, &data_ov021_02114a64,
        reinterpret_cast<CLPS_Block *>(data_ov021_02113a00)};
    ready = true;
}
'''
    return text
