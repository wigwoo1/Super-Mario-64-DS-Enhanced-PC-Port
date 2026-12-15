#pragma once
#include "daChoropu_c.h"
#include "daChoro_Rock_c.h"
#include "ntr/rt.h"
#include <cstdio>
#include <cstdlib>

namespace pc_monty_trace {
inline FILE *output() {
    static FILE *file=[]() -> FILE * {
        const char *path=std::getenv("SM64DS_PC_MONTY_TRACE");
        if(!path || !*path)return nullptr;
        FILE *f=std::fopen(path,"w");
        if(f)std::fputs("tick,stage,actor,uid,state,turn,group,hits,partners,group_hits,small,other_uid,other_actor,cc_flags,hit_flags,anim_frame,x,y,z,horz_speed,vert_speed,gravity,scale\n",f);
        return f;
    }();
    if(const char *range=std::getenv("SM64DS_PC_MONTY_TRACE_RANGE")) {
        unsigned long long first=0,last=0;
        if(std::sscanf(range,"%llu:%llu",&first,&last)!=2 ||
            ntr::rt_frame()<first || ntr::rt_frame()>last)return nullptr;
    }
    return file;
}
inline unsigned group_hits(const daChoropu_c *m) {
    unsigned total=m->mTimesHit;
    for(unsigned i=0;i<m->mNumPartners && i<4;++i) {
        const auto *a=dActor_c::FindWithID(m->mPartnerIDs[i]);
        if(a && a->actorID==310)total+=static_cast<const daChoropu_c *>(a)->mTimesHit;
    }
    return total;
}
inline void record(const char *stage,const dActor_c *a,const dCcAc_c &cc,
                   int state,int turn,int group,int hits,int partners,int total,int small,int frame) {
    FILE *f=output();if(!f)return;
    const auto *other=cc.otherOwner?dActor_c::FindWithID(cc.otherOwner):nullptr;
    std::fprintf(f,"%llu,%s,%u,%u,%d,%d,%d,%d,%d,%d,%d,%u,%d,%08x,%08x,%d,%d,%d,%d,%d,%d,%d,%d\n",
        static_cast<unsigned long long>(ntr::rt_frame()),stage,unsigned(a->actorID),unsigned(a->uniqueID),
        state,turn,group,hits,partners,total,small,unsigned(cc.otherOwner),other?int(other->actorID):-1,
        unsigned(cc.flags),unsigned(cc.hitFlags),frame,a->mPosX,a->mPosY,a->mPosZ,
        a->mHorzSpeed,a->mVertSpeed,a->mVertAccel,a->mScaleX);
}
class Tick {
    const daChoropu_c *mole=nullptr;
    const daChoro_Rock_c *rock=nullptr;
    bool enabled=false;
    void write(const char *stage) const {
        if(!enabled)return;
        if(mole)record(stage,mole,mole->mdCcAc_c,mole->mState,mole->mHasTurn,mole->mGroupId,
            mole->mTimesHit,mole->mNumPartners,group_hits(mole),-1,mole->mModelAnim.currFrame);
        else record(stage,rock,rock->mdCcAc_c,-1,-1,-1,-1,-1,-1,rock->mIsSmall,-1);
    }
public:
    explicit Tick(const daChoropu_c *m):mole(m),enabled(output()!=nullptr){write("before");}
    explicit Tick(const daChoro_Rock_c *r):rock(r),enabled(output()!=nullptr){write("before");}
    ~Tick(){write("after");}
};
}
