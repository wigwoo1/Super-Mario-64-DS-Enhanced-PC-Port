"""Native file startup and observations for the original Docks Bowser shutter."""
from battlefield_platform_host import lazy_handles


def transform(text):
    text=lazy_handles(text,('KoopaShutterModelFilePtr','KoopaShutterCollisionFilePtr'))
    anchor='s32 daObjWlKoopaShutter_c::InitResources() {'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+'''
  static bool ready=false;
  if(!ready){
      BowserShutter_ModelFile.Construct(0x6d9);
      BowserShutter_ClsnFile.Construct(0x6da);
      ready=true;
  }
  if(std::getenv("SM64DS_PC_BATTLEFIELD_PLATFORM_TRACE"))
      std::fprintf(stderr,"[native Docks shutter init] uid=%u stage_flags=%08x closed=%u\\n",
          unsigned(uniqueID),unsigned(*(unsigned int*)(data_0209caa0+4)),
          unsigned((*(unsigned int*)(data_0209caa0+4)&0x204)==0));
''',1)
    anchor='s32 daObjWlKoopaShutter_c::Render() {'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+'\n    pc_render_probe::Scope probe(this,0,&mModel.mat4x3);',1)
    anchor='s32 daObjWlKoopaShutter_c::Behavior() {'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+'''
    if(std::getenv("SM64DS_PC_BATTLEFIELD_PLATFORM_TRACE") && ntr::rt_frame()%100==0)
        std::fprintf(stderr,"[native Docks shutter] tick=%llu uid=%u collision=%u pos=%d,%d,%d\\n",
            static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),
            unsigned(mMeshCollider.IsEnabled()),mPosX,mPosY,mPosZ);
''',1)
    return ('#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n'
            '#include "hal/actor_render_probe.h"\n'+text)
