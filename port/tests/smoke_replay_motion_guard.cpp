#include "hal/replay_motion_guard.h"
#include <cmath>
#include <cstdio>

int main() {
    ReplayMotionGuard circle, straight, progress, transition, brief_turn;
    bool detected=false;
    for(unsigned i=1;i<=50;++i) {
        const double angle=(i-1)*3.141592653589793/12;
        const double x=100*std::cos(angle),z=100*std::sin(angle);
        detected |= circle.observe(i*5,19,45,x,0,z,true);
        if(brief_turn.observe(i*5,19,i<35?45:46,x,0,z,true) && i<35)return 5;
        if(straight.observe(i*5,19,45,i*40,0,0,true))return 1;
        if(progress.observe(i*5,19,i/8,x,0,z,true))return 2;
        if(transition.observe(i*5,19,45,x,0,z,i!=13))return 3;
    }
    if(!detected)return 4;
    ReplayMotionGuard slow, climb, slow_progress, stopped, interrupted;
    bool slow_detected=false;
    for(unsigned i=1;i<=180;++i) {
        const double angle=(i-1)*3.141592653589793/30;
        const double x=100*std::cos(angle),z=100*std::sin(angle);
        if(slow.observe(i*5,8,54,x,10*std::sin(angle),z,true)) {
            if(i<150)return 6;
            slow_detected=true;
        }
        if(climb.observe(i*5,8,54,x,i*10,z,true))return 7;
        if(slow_progress.observe(i*5,8,i<135?54:55,x,0,z,true))return 8;
        if(stopped.observe(i*5,8,54,100,0,100,true))return 9;
        if(interrupted.observe(i*5,8,54,x,0,z,i!=135))return 10;
    }
    if(!slow_detected)return 11;
    std::puts("PASS: replay guard detects fast and confined slow orbits, preserves progress, vertical travel, stationary waits and transitions");
    return 0;
}
