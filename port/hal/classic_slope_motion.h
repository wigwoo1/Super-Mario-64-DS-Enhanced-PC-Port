#pragma once

#include <cmath>
#include <cstdint>

// Original N64 grounded slope rules. Inputs are in N64 units.
// Source: n64decomp/sm64 9921382a68bb0c865e5e45eb594d9c64db59b1af
// mario.c and mario_actions_moving.c (CC0).
namespace pc_classic {
enum class FloorClass : int { Default=0, VerySlippery=0x13, Slippery=0x14, NotSlippery=0x15 };

inline bool floor_is_slope(float normal_y, FloorClass floor, bool slide_terrain) {
    if (slide_terrain && normal_y < 0.9998477f) return true;
    float threshold = 0.9659258f;
    switch (floor) {
    case FloorClass::VerySlippery: threshold=0.9961947f; break;
    case FloorClass::Slippery: threshold=0.9848077f; break;
    case FloorClass::NotSlippery: threshold=0.9396926f; break;
    default: break;
    }
    return normal_y <= threshold;
}

inline float slope_forward_speed(float speed, float normal_x, float normal_y,
                                  float normal_z, FloorClass floor, bool slide_terrain,
                                  std::uint16_t floor_yaw, std::uint16_t facing_yaw,
                                  bool soft_ground_knockback) {
    if (!floor_is_slope(normal_y, floor, slide_terrain)) return speed;
    if (soft_ground_knockback) floor=FloorClass::Default;
    float accel=1.7f;
    switch (floor) {
    case FloorClass::VerySlippery: accel=5.3f; break;
    case FloorClass::Slippery: accel=2.7f; break;
    case FloorClass::NotSlippery: accel=0.0f; break;
    default: break;
    }
    const float steepness=std::sqrt(normal_x*normal_x+normal_z*normal_z);
    const unsigned wrapped=(unsigned(floor_yaw)-unsigned(facing_yaw)) & 0xffffu;
    const int delta=wrapped>=0x8000u ? int(wrapped)-0x10000 : int(wrapped);
    return speed + ((delta > -0x4000 && delta < 0x4000) ? 1.0f : -1.0f)*accel*steepness;
}
}
