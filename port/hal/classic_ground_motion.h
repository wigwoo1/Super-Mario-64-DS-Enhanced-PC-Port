#pragma once

#include <algorithm>
#include <cstdint>

// N64-space walking calculation, before slope, sand and wind effects.
// Reference: n64decomp/sm64 9921382a68bb0c865e5e45eb594d9c64db59b1af
// src/game/mario_actions_moving.c, update_walking_speed (CC0).
// This is not a DS coordinate conversion or a complete movement action.
namespace pc_classic {
struct WalkingInput {
    float forward_speed;
    float intended_speed;
    float floor_normal_y;
    float quicksand_depth;
    std::uint16_t facing_yaw;
    std::uint16_t intended_yaw;
    bool slow_floor;
};

struct WalkingResult {
    float forward_speed;
    std::uint16_t facing_yaw;
};

inline WalkingResult walking_before_slope(const WalkingInput &in) {
    float target = std::min(in.intended_speed, in.slow_floor ? 24.0f : 32.0f);
    if (in.quicksand_depth > 10.0f)
        target = static_cast<float>(target * (6.25 / in.quicksand_depth));
    float speed = in.forward_speed;
    if (speed <= 0.0f) speed += 1.1f;
    else if (speed <= target) speed += 1.1f - speed / 43.0f;
    else if (in.floor_normal_y >= 0.95f) speed -= 1.0f;
    speed = std::min(speed, 48.0f);

    // Signed shortest difference in the original 16-bit angle space.
    int delta = (int(in.intended_yaw) - int(in.facing_yaw) + 32768) & 65535;
    delta -= 32768;
    delta = std::clamp(delta, -0x800, 0x800);
    return {speed, static_cast<std::uint16_t>(int(in.facing_yaw) + delta)};
}
}
