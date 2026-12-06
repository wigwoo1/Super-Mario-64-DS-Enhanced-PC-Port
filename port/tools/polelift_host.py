"""Native layout/resource adapter for the original conditional WL pole lift."""
from battlefield_platform_host import lazy_handles


def transform(text):
    text = lazy_handles(text, ('PoleliftModelFile',))
    start = text.index('    daObjWlPolelift_c *actor =\n')
    end = text.index('\n}', start)
    assert 'return actor;' in text[start:end]
    text = text[:start] + '    return new daObjWlPolelift_c();' + text[end:]
    start = text.index('    char *t = (char *)actor;')
    end = text.index('\n}', start)
    text = text[:start] + '''    Matrix4x3_FromRotationY(&actor->model.mat4x3, actor->mAngleY);
    actor->model.mat4x3.m[9] = actor->mPosX >> 3;
    actor->model.mat4x3.m[10] = actor->mPosY >> 3;
    actor->model.mat4x3.m[11] = actor->mPosZ >> 3;''' + text[end:]
    start = text.index('    char *c = (char *)actor;')
    end = text.index('\n}', start)
    text = text[:start] + '''    actor->dropShadowMtx = actor->model.mat4x3;
    actor->dropShadowMtx.m[10] = actor->groundY >> 3;
    _ZN8dActor_c18DropShadowScaleXYZER17dExtShadowModel_cR9Matrix4x35Fix12IiES5_S5_j(
        actor, &actor->shadow, &actor->dropShadowMtx, 0x64000, 0xc8000, 0x64000, 0xf);''' + text[end:]
    anchor = 's32 daObjWlPolelift_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + '''
    static bool ready=false;
    if(!ready){data_ov026_02113ea0.Construct(0x6db);ready=true;}
    if(std::getenv("SM64DS_PC_BATTLEFIELD_PLATFORM_TRACE"))
        std::fprintf(stderr,"[native pole lift init] uid=%u stage_flags=%08x allowed=%u path=%u\\n",
            unsigned(uniqueID),unsigned(data_0209caa0[1]),
            unsigned((data_0209caa0[1]&0x204)!=0),unsigned(param1&0xff));''', 1)
    start = text.index('s32 daObjWlPolelift_c::Behavior()')
    end = text.index('// @symbol', start + 1)
    chunk = text[start:end]
    last = chunk.rfind('    return 1;')
    assert last >= 0
    trace = '''    if(const char *pathName=std::getenv("SM64DS_PC_BATTLEFIELD_PLATFORM_TRACE")) {
        static FILE *file=nullptr;
        if(!file){file=std::fopen(pathName,"a");if(file)std::fputs("# polelift:tick,uid,actor,x,y,z,nodes,node,direction,timer,offscreen\\n",file);}
        if(file && ntr::rt_frame()%10==0) {
            std::fprintf(file,"%llu,%u,%u,%d,%d,%d,%d,%d,%d,%d,%u\\n",
                static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),unsigned(actorID),
                mPosX,mPosY,mPosZ,numNodes,curNodeIdx,moveSpeed,int(bounceTimer),unsigned((mFlags&8)!=0));
            std::fflush(file);
        }
    }
'''
    text = text[:start] + chunk[:last] + trace + chunk[last:] + text[end:]
    anchor = 's32 daObjWlPolelift_c::Render()\n{'
    text = text.replace(anchor, anchor + '\n    pc_render_probe::Scope probe(this,0,&model.mat4x3);', 1)
    return ('#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n'
            '#include "hal/actor_render_probe.h"\n' + text)
