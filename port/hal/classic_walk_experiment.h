#pragma once

#include "classic_ground_motion.h"
#include "classic_slope_motion.h"
#include <algorithm>
#include <cmath>

namespace pc_classic {
// Provisional calibration: the DS normal walking target corresponds to the
// N64 target of 32. This is for an opt-in QA experiment, not final world-unit
// calibration. The DS target includes its character scale.
inline int experimental_walk_speed(int ds_speed, int ds_walk_target,
                                   int stick_magnitude) {
    if (ds_walk_target <= 0 || stick_magnitude <= 0) return ds_speed;
    const float ratio = static_cast<float>(ds_walk_target) / 32.0f;
    WalkingInput input{ds_speed / ratio,
        std::clamp(stick_magnitude / 4096.0f, 0.0f, 1.0f) * 32.0f,
        1.0f, 0.0f, 0, 0, false};
    return static_cast<int>(std::lround(walking_before_slope(input).forward_speed * ratio));
}

inline bool experimental_walk_allowed(unsigned character, bool airborne,
                                      bool underwater, bool mega, bool shell,
                                      unsigned state_flags, int stick) {
    return character == 0 && !airborne && !underwater && !mega && !shell &&
           !(state_flags & 0xc) && stick > 0;
}

// DS CLPS classes 1/2 suppress native slope acceleration, 3 is slippery,
// and 4/5 use the native very-slippery acceleration table.
inline bool experimental_floor_class(int ds_class, FloorClass &out) {
    switch (ds_class) {
    case 0: out=FloorClass::Default; return true;
    case 1: case 2: out=FloorClass::NotSlippery; return true;
    case 3: out=FloorClass::Slippery; return true;
    case 4: case 5: out=FloorClass::VerySlippery; return true;
    default: return false;
    }
}

inline bool experimental_floor_valid(int nx,int ny,int nz,int ds_class) {
    FloorClass floor;
    return ny>0 && ny<=4096 && nx>=-4096 && nx<=4096 && nz>=-4096 && nz<=4096 &&
        experimental_floor_class(ds_class,floor);
}

inline int experimental_walk_slope(int ds_speed, int ds_walk_target, int stick,
                                    int nx, int ny, int nz, int ds_class,
                                    std::uint16_t floor_yaw, std::uint16_t facing_yaw) {
    FloorClass floor;
    if (ds_walk_target<=0 || stick<=0 || !experimental_floor_valid(nx,ny,nz,ds_class) ||
        !experimental_floor_class(ds_class,floor)) return ds_speed;
    const float ratio=static_cast<float>(ds_walk_target)/32.0f;
    const float normal_y=ny/4096.0f;
    WalkingInput input{ds_speed/ratio, std::clamp(stick/4096.0f,0.0f,1.0f)*32.0f,
        normal_y,0.0f,facing_yaw,facing_yaw,false};
    const float speed=walking_before_slope(input).forward_speed;
    return static_cast<int>(std::lround(slope_forward_speed(speed,nx/4096.0f,
        normal_y,nz/4096.0f,floor,false,floor_yaw,facing_yaw,false)*ratio));
}
}
