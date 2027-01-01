#include "../hal/classic_ground_motion.h"
#include "../hal/classic_walk_experiment.h"
#include "../hal/classic_slope_motion.h"
#include <cmath>

int main() {
    using namespace pc_classic;
    auto near = [](float a, float b) { return std::fabs(a-b) < 0.0001f; };
    WalkingInput in{0,32,1,0,0,0x4000,false};
    auto out = walking_before_slope(in);
    if (!near(out.forward_speed,1.1f) || out.facing_yaw!=0x800) return 1;
    in.forward_speed=10; in.facing_yaw=0xff00; in.intended_yaw=0x0100;
    out=walking_before_slope(in);
    if (!near(out.forward_speed,10+1.1f-10.0f/43.0f) || out.facing_yaw!=0x0100) return 2;
    in.forward_speed=30; in.slow_floor=true;
    out=walking_before_slope(in);
    if (!near(out.forward_speed,29)) return 3;
    in.floor_normal_y=0.9f;
    if (!near(walking_before_slope(in).forward_speed,30)) return 4;
    in.forward_speed=12; in.floor_normal_y=1; in.quicksand_depth=20;
    if (!near(walking_before_slope(in).forward_speed,11)) return 5;
    in.forward_speed=60;
    if (!near(walking_before_slope(in).forward_speed,48)) return 6;
    in.forward_speed=-4; in.facing_yaw=0; in.intended_yaw=0x8000;
    out=walking_before_slope(in);
    if (!near(out.forward_speed,-2.9f) || out.facing_yaw!=0xf800) return 7;
    in={0,32,1,0,0,0,false};
    for(int i=0;i<100;i++) in.forward_speed=walking_before_slope(in).forward_speed;
    if(in.forward_speed<31 || in.forward_speed>33) return 8;
    if (!experimental_walk_allowed(0,false,false,false,false,0,4096)) return 9;
    for (unsigned character=1;character<=3;++character)
        if (experimental_walk_allowed(character,false,false,false,false,0,4096)) return 10;
    if (experimental_walk_allowed(0,true,false,false,false,0,4096) ||
        experimental_walk_allowed(0,false,true,false,false,0,4096) ||
        experimental_walk_allowed(0,false,false,true,false,0,4096) ||
        experimental_walk_allowed(0,false,false,false,true,0,4096) ||
        experimental_walk_allowed(0,false,false,false,false,4,4096) ||
        experimental_walk_allowed(0,false,false,false,false,0,0)) return 11;
    if (experimental_walk_speed(0,81920,4096)!=2816 ||
        experimental_walk_speed(1234,0,4096)!=1234 ||
        experimental_walk_speed(1234,81920,0)!=1234) return 12;
    using F = FloorClass;
    if (floor_is_slope(1.0f,F::Default,false) ||
        !floor_is_slope(0.96f,F::Default,false) ||
        !floor_is_slope(0.99f,F::VerySlippery,false) ||
        floor_is_slope(0.95f,F::NotSlippery,false) ||
        !floor_is_slope(0.999f,F::Default,true)) return 13;
    if (!near(slope_forward_speed(10,0.6f,0.8f,0,F::Default,false,0,0,false),11.02f) ||
        !near(slope_forward_speed(10,0.6f,0.8f,0,F::Default,false,0x4000,0,false),8.98f) ||
        !near(slope_forward_speed(10,0.6f,0.8f,0,F::NotSlippery,false,0,0,false),10) ||
        !near(slope_forward_speed(10,0.6f,0.8f,0,F::VerySlippery,false,0,0,true),11.02f)) return 14;
    F floor;
    if (!experimental_floor_class(0,floor) || floor!=F::Default ||
        !experimental_floor_class(2,floor) || floor!=F::NotSlippery ||
        !experimental_floor_class(3,floor) || floor!=F::Slippery ||
        !experimental_floor_class(5,floor) || floor!=F::VerySlippery ||
        experimental_floor_class(6,floor)) return 15;
    if (experimental_floor_valid(0,0,0,0) || experimental_floor_valid(4097,4096,0,0) ||
        experimental_floor_valid(0,4096,0,6)) return 16;
    if (experimental_walk_slope(0,81920,4096,0,4096,0,0,0,0)!=2816 ||
        experimental_walk_slope(0,81920,4096,2458,3277,0,0,0,0)<=2816 ||
        experimental_walk_slope(0,81920,4096,2458,3277,0,0,0x4000,0)>=2816 ||
        experimental_walk_slope(1234,81920,4096,0,0,0,0,0,0)!=1234) return 17;
    return 0;
}
