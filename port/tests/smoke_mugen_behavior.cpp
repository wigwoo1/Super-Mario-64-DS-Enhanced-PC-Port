#include <cstdint>
#include <cstdio>

using s16=std::int16_t;
using u16=std::uint16_t;
using s64=std::int64_t;
using u32=std::uint32_t;

// The rotation stub supplies local coordinates so this test isolates the
// recovered behavior's boundary decisions from the game's matrix math.
static int local[3], stars, angle_diff, allow_restart, sound_result;
static int fog_calls, fog_depth, fog_color, sound_calls, sound_id, sound_volume, sound_flag;
static int data_0208e434;
static u32 data_0209f250;
alignas(4) static char player_data[0x200], camera_data[0x200], *data_0209f394[]={player_data};
static char *data_0209f318=camera_data;
static unsigned char data_0209caa0[0x50];
static int data_020a0ebc[16];
static void *data_ov002_02110af8=reinterpret_cast<void *>(1);
static void Vec3_Sub(int *out, int *, int *) { out[0]=out[1]=out[2]=0; }
static void Vec3_RotateYAndTranslate(int *out,int *,short,int *) {
    for(int i=0;i<3;++i) out[i]=local[i];
}
static u32 NumStars() { return stars; }
static int AngleDiff(int,int) { return angle_diff; }
static int func_ov100_02144f84() { return allow_restart; }
static void _ZN3Fog4InitEt5Fix12IiES1_(void *,u16,u16 depth,int color) {
    ++fog_calls; fog_depth=depth; fog_color=color;
}
static int _ZN5Sound7PlaySubEjjj5Fix12IiEb(u32 id,u32 volume,u32 flag,int,int) {
    ++sound_calls; sound_id=id; sound_volume=volume; sound_flag=flag; return sound_result;
}
struct daMugenBGM_c {
    int param1, mPosX, mPosY, mPosZ;
    s16 mAngleY;
    int mHorzSpeed;
    int Behavior();
};
#include "mugen_behavior.h"

int main() {
    daMugenBGM_c actor{};
    actor.param1=1;
    data_0208e434=9;
    local[0]=0; local[1]=0; local[2]=-0x40000;
    if(actor.Behavior()!=1 || data_0208e434!=2 || fog_calls || sound_calls) return 1;
    local[2]=0x40000;
    actor.Behavior();
    if(data_0208e434!=-1) return 2;
    // Each limit is strict, including both sides of the horizontal window.
    for(int test=0;test<6;++test) {
        local[0]=local[1]=0; local[2]=0x40000;
        if(test==0) local[0]=0x320000;
        if(test==1) local[0]=-0x320000;
        if(test==2) local[1]=-0x12c000;
        if(test==3) local[1]=0x5dc000;
        if(test==4) local[2]=0x32000;
        if(test==5) local[2]=-0xc8000;
        data_0208e434=9; actor.Behavior();
        if(data_0208e434!=9) return 3+test;
    }
    actor.param1=0; actor.mHorzSpeed=0; stars=79; data_0209caa0[0x41]=0;
    local[0]=0; local[1]=0; local[2]=-0x40000; angle_diff=0x2000;
    allow_restart=1; sound_result=1;
    actor.Behavior();
    if(fog_calls!=1 || fog_color!=0xd00 || fog_depth!=0xefff ||
       sound_calls!=1 || sound_id!=0x2e || sound_volume!=0 || sound_flag!=0x7f ||
       actor.mHorzSpeed!=1) return 10;
    stars=80; actor.Behavior();
    if(fog_depth!=0xffff || fog_color!=0xffff || sound_volume!=0x7f ||
       sound_flag!=0 || actor.mHorzSpeed!=0) return 11;
    data_0209caa0[0x41]=1; actor.mHorzSpeed=0; allow_restart=0;
    int previous_sound_calls=sound_calls;
    actor.Behavior();
    if(fog_color!=0xd00 || sound_calls!=previous_sound_calls || actor.mHorzSpeed!=0) return 12;
    allow_restart=1; sound_result=0; actor.Behavior();
    if(actor.mHorzSpeed!=1 || sound_calls!=previous_sound_calls+1) return 13;
    local[0]=0x200000; actor.Behavior();
    if(sound_volume!=0x7f || sound_flag!=0 || actor.mHorzSpeed!=1) return 14;
    std::puts("MugenBGM boundary, star gate and sound requests passed");
    return 0;
}

