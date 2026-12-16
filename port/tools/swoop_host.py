"""Connect original Swoop resources to the host file system."""
import re

def transform(text):
    def replace(old,new):
        nonlocal text
        assert text.count(old)==1, old
        text=text.replace(old,new,1)
    for kind in ('BasabasaModelFilePtr','BasabasaAnimationFileHandle'):
        replace('struct '+kind+' : SharedFilePtr {\n    u32 words[2];',
                'struct '+kind+' : SharedFilePtr {\n    u16 fileId; u8 refs; void *file;')
        replace(kind+'(unsigned int fileID) { pc_sharedfile_handle_construct(this, fileID); }',kind+'(unsigned int fileID) : fileId(fileID), refs(0), file(nullptr) {}')
        replace('~'+kind+'() { pc_sharedfile_handle_destroy(this); }','~'+kind+'() {}')
    replace('#define LOADED_FILE(ptr) ((void *)((int *)&(ptr))[1])','#define LOADED_FILE(ptr) ((ptr).file)')
    anchor='int daBasabasa_c::InitResources()\n{'
    replace(anchor,anchor+"""
    static const bool filesReady=[] {
        data_ov065_0211d698.Construct(0x298);
        data_ov065_0211d6a8.Construct(0x29b);
        data_ov065_0211d690.Construct(0x299);
        data_ov065_0211d6a0.Construct(0x29a);
        return true;
    }();
    (void)filesReady;""")
    anchor='int daBasabasa_c::Render()\n{'
    replace(anchor,anchor+"""
    pc_render_probe::Scope probe(this, false, mIsFlying == 1 ?
        static_cast<void *>(&mModelAnim1.mat4x3) : static_cast<void *>(&mModelAnim2.mat4x3));""")
    anchor='    mCurrentState = state;'
    replace(anchor,anchor+"""
    if (std::getenv("SM64DS_PC_TEST_SWOOP_FIXTURE"))
        std::fprintf(stderr,"[swoop state] uid=%u state=%s pos=%d,%d,%d\\n",
            unsigned(uniqueID), state==&data_ov065_0211d700 ? "perch" :
            state==&data_ov065_0211d710 ? "drop" :
            state==&data_ov065_0211d6e0 ? "chase" : "return",mPosX,mPosY,mPosZ);""")
    return '#include <cstdio>\n#include <cstdlib>\n#include "hal/actor_render_probe.h"\n'+text
