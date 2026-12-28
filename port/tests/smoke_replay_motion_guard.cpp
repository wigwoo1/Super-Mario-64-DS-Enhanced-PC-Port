#include "hal/replay_motion_guard.h"
#include <cmath>
#include <cstdio>

int main() {
    ReplayMotionGuard circle, straight, progress, transition, brief_turn;
    bool detected=false;
    for(unsigned i=1;i<=50;++i) {
        const double angle=(i-1)*3.141592653589793/12;
        const double x=100*std::cos(angle),z=100*std::sin(angle);
        detected |= circle.observe(i*5,19,45,x,z,true);
        if(brief_turn.observe(i*5,19,i<35?45:46,x,z,true) && i<35)return 5;
        if(straight.observe(i*5,19,45,i*40,0,true))return 1;
        if(progress.observe(i*5,19,i/8,x,z,true))return 2;
        if(transition.observe(i*5,19,45,x,z,i!=13))return 3;
    }
    if(!detected)return 4;
    std::puts("PASS: replay guard detects an orbit and preserves progress and transitions");
    return 0;
}
