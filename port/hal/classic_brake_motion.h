#pragma once
#include "classic_slope_motion.h"

namespace pc_classic {
// N64 braking and deceleration speed rules, in N64 units.
// Action transitions, animation, wind and collision are handled separately.
enum class StopAction { Decelerating, Braking };
inline StopAction begin_stop_action(float speed, float floor_normal_y) {
    return speed >= 16.0f && floor_normal_y >= 0.17364818f
        ? StopAction::Braking : StopAction::Decelerating;
}
inline float approach_zero(float speed, float amount) {
    if (speed > 0.0f) return speed > amount ? speed-amount : 0.0f;
    if (speed < 0.0f) return speed < -amount ? speed+amount : 0.0f;
    return 0.0f;
}
struct StopSpeed { float speed; bool stopped; };
inline StopSpeed braking_speed(float speed, float coefficient, FloorClass floor,
    float nx, float ny, float nz, bool slide, std::uint16_t floor_yaw,
    std::uint16_t facing_yaw) {
    float decel=coefficient*2.0f;
    if (floor==FloorClass::VerySlippery) decel=coefficient*0.2f;
    else if (floor==FloorClass::Slippery) decel=coefficient*0.7f;
    else if (floor==FloorClass::NotSlippery) decel=coefficient*3.0f;
    speed=approach_zero(speed,decel);
    bool stopped=speed==0.0f;
    return {slope_forward_speed(speed,nx,ny,nz,floor,slide,floor_yaw,facing_yaw,false),stopped};
}
// Unlike braking_speed, the original decelerating action applies no slope
// acceleration here. Moving sand and wind are applied by the caller.
inline StopSpeed decelerating_speed(float speed) {
    speed=approach_zero(speed,1.0f);
    return {speed,speed==0.0f};
}
}
