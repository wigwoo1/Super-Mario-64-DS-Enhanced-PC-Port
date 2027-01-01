#pragma once
#include "hal/classic_jump_motion.h"
#include <cmath>
#include <cstdio>
int main() {
    using pc_classic::single_jump_velocity;
    if (single_jump_velocity(0,false,0)!=42 ||
        single_jump_velocity(32,false,0)!=50 ||
        single_jump_velocity(-16,false,0)!=38 ||
        single_jump_velocity(32,true,0)!=25 ||
        single_jump_velocity(32,false,2)!=25 ||
        single_jump_velocity(32,false,1)!=50) return 1;
    using pc_classic::jump_combo_velocity;
    using pc_classic::triple_jump_speed_allowed;
    if (triple_jump_speed_allowed(-1,73720) || triple_jump_speed_allowed(46075,73720) ||
        !triple_jump_speed_allowed(46076,73720) || !triple_jump_speed_allowed(60000,73720) ||
        !triple_jump_speed_allowed(73720,73720) || triple_jump_speed_allowed(1,0)) return 1;
    if (jump_combo_velocity(0,32,false,0)!=50 ||
        jump_combo_velocity(1,0,false,0)!=52 ||
        jump_combo_velocity(1,32,false,0)!=60 ||
        jump_combo_velocity(1,32,true,0)!=25 ||
        jump_combo_velocity(1,32,false,1)!=50 ||
        jump_combo_velocity(2,0,false,0)!=69 ||
        jump_combo_velocity(2,32,false,0)!=69 ||
        jump_combo_velocity(2,32,true,0)!=34.5f ||
        jump_combo_velocity(2,32,false,2)!=34.5f) return 1;
    std::puts("PASS: N64 jump-combo launch velocities and depth thresholds.");
    return 0;
}
