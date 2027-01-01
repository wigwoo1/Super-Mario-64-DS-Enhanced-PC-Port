#pragma once
#include <cstdint>
namespace pc_classic {
// N64 set_jump_from_landing requires forwardVel strictly greater than 20
// for a non-winged triple jump after a double-jump landing. Compare in
// integer space using the provisional DS target corresponding to N64 32.
inline bool triple_jump_speed_allowed(int ds_speed, int ds_target) {
    return ds_target > 0 && std::int64_t(ds_speed) * 32 > std::int64_t(ds_target) * 20;
}

// N64 launch velocities before forward-speed reduction. The caller selects
// the native action and handles special jumps and character/world units.
inline float single_jump_velocity(float forward_speed, bool squished, float quicksand_depth) {
    const float velocity=42.0f + forward_speed*0.25f;
    return squished || quicksand_depth>1.0f ? velocity*0.5f : velocity;
}

inline float jump_combo_velocity(unsigned stage, float forward_speed,
                                 bool squished, float quicksand_depth) {
    if (stage == 1 && !squished && quicksand_depth < 1.0f)
        return 52.0f + forward_speed * 0.25f;
    if (stage == 2)
        return (squished || quicksand_depth > 1.0f) ? 34.5f : 69.0f;
    return single_jump_velocity(forward_speed, squished, quicksand_depth);
}
}
