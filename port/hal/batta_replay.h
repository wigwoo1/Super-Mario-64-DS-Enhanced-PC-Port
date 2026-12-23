#pragma once
#include "daBttBk_c.h"

// QA only. Supply ordinary stick and attack input to a nearby native block.
static bool pc_replay_batta_eat(Player *player) {
    const char *enabled=std::getenv("SM64DS_PC_TEST_BATTA_EAT");
    if(!enabled || std::strcmp(enabled,"1") ||
       !std::getenv("SM64DS_PC_AUTOMATION_ONLY") || !player || player->aliveState!=1)
        return false;
    static unsigned target=0, attempts=0;
    static uint64_t pressed=0, captured=0;
    static bool finished=false;
    if(finished)return false;
    daBttBk_c *block=nullptr;
    for(auto *a=dActor_c::FindWithActorID(193,nullptr);a;a=dActor_c::FindWithActorID(193,a)) {
        if(a->aliveState!=1 || (target && a->uniqueID!=target))continue;
        if(!target && std::hypot(double(a->mPosX)-player->mPosX,double(a->mPosZ)-player->mPosZ)>400*4096.0)continue;
        block=static_cast<daBttBk_c *>(a);break;
    }
    if(!block) {
        if(target) {
            if(captured)std::fprintf(stderr,"[batta eat pilot] target removed uid=%u\n",target);
            finished=true;
        }
        return false;
    }
    if(!target)target=block->uniqueID;
    const uint64_t tick=ntr::rt_frame();
    if(player->mObjInMouth==reinterpret_cast<std::intptr_t>(block)) {
        if(!captured) {
            captured=tick;
            std::fprintf(stderr,"[batta eat pilot] captured uid=%u\n",target);
        }
    }
    if(captured) {
        // Observe the native interaction without assuming it converts to an egg.
        if(tick-captured>180) {
            std::fprintf(stderr,"[batta eat pilot] capture observation ended uid=%u\n",target);
            finished=true;return false;
        }
        ntr::input_test_controls(true,0,0,0);return true;
    }
    const double dx=double(block->mPosX)-player->mPosX,dz=double(block->mPosZ)-player->mPosZ;
    const double distance=std::hypot(dx,dz)/4096.0;
    const double angle=std::atan2(dx,dz);
    const int error=std::abs(int(static_cast<int16_t>(int(angle*65536.0/6.283185307179586)-player->mAngleY)));
    const char *state=pc_player_state_name(player);
    const bool ready=!std::strcmp(state,"St_Walk_Main") || !std::strcmp(state,"St_Wait_Main");
    uint16_t buttons=0;
    // The live collision trace puts the closest standing distance near 130.
    // Start the tongue before the two collision cylinders prevent approach.
    if(ready && !player->mIsAirborne && distance<150 && error<6000 && (!pressed || tick-pressed>60) && attempts<3) {
        pressed=tick;++attempts;
        std::fprintf(stderr,"[batta eat pilot] attack uid=%u distance=%.1f error=%d\n",target,distance,error);
    }
    if(pressed && tick-pressed<8)buttons=1;
    const double relative=angle-GetAngleToCamera(0)*6.283185307179586/65536.0;
    const double magnitude=distance>130?22000:(distance>75?12000:0);
    ntr::input_test_controls(true,buttons,static_cast<int16_t>(std::sin(relative)*magnitude),
        static_cast<int16_t>(-std::cos(relative)*magnitude));
    return true;
}
