#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ntr {
struct PresetIdleIdentity {
    uintptr_t camera=0,target=0,state=0,support=0;
    unsigned scene=0,character=0,body=0,zoom=0,mode=0;
    bool operator==(const PresetIdleIdentity &other) const {
        return camera==other.camera && target==other.target && state==other.state && support==other.support &&
            scene==other.scene && character==other.character && body==other.body && zoom==other.zoom && mode==other.mode;
    }
};

struct PresetIdleControls {
    // Movement axes and camera turns already passed through configured deadzones.
    float left_x=0,left_y=0,right_x=0,right_y=0,camera_turn=0;
    uint16_t held=0,preset_turn=0;
    int mouse_dx=0,mouse_dy=0;
    bool zoom_pressed=false,mode_pressed=false;
    bool movement_neutral() const {
        // The native Run/Y bit (ntr/input.cpp) does not move a stopped player.
        // Other DS keys include D-pad, actions and L/R/X camera commands.
        return left_x==0 && left_y==0 && (held&0x07ffu)==0;
    }
    bool camera_neutral() const {
        return right_x==0 && right_y==0 && camera_turn==0 && !preset_turn &&
            !mouse_dx && !mouse_dy && !zoom_pressed && !mode_pressed;
    }
};

struct PresetIdleObservation {
    PresetIdleIdentity identity;
    PresetIdleControls controls;
    int32_t player_x=0,player_z=0,horz_speed=0;
    bool gameplay=false;
    bool grounded=false,airborne=false,attached=false,static_support=false;
    // Already accepted by the normal camera solver, including zoom/collision.
    double accepted_radius=0;
};

struct PresetIdleRequest {
    bool active=false,latched=false;
    double radius=0;
};

// Remember a scalar radius only. The caller must collision-check a requested
// recovery before adopting it, or reject() it to rebase on the accepted pose.
class PresetIdleRadius {
    bool active_=false;
    PresetIdleIdentity identity_;
    int32_t player_x_=0,player_z_=0;
    double radius_=0;
public:
    bool active() const {return active_;}
    void reset() {active_=false;radius_=0;}
    PresetIdleRequest request(const PresetIdleObservation &sample) {
        const bool eligible=sample.identity.mode==0 && sample.identity.zoom<4 && sample.gameplay &&
            sample.controls.movement_neutral() && sample.controls.camera_neutral() && sample.grounded && !sample.airborne &&
            sample.horz_speed==0 && !sample.attached && sample.static_support &&
            std::isfinite(sample.accepted_radius) && sample.accepted_radius>0;
        if(!eligible) {reset();return {false,false,sample.accepted_radius};}
        const bool latch=!active_ || !(identity_==sample.identity) ||
            player_x_!=sample.player_x || player_z_!=sample.player_z;
        // The first idle sample latches immediately. Moving-sample positions
        // never delay this until the second idle frame.
        radius_=latch?sample.accepted_radius:std::max(radius_,sample.accepted_radius);
        identity_=sample.identity;player_x_=sample.player_x;player_z_=sample.player_z;active_=true;
        return {true,latch,radius_};
    }
    void reject(double accepted_radius) {
        if(!std::isfinite(accepted_radius) || accepted_radius<=0) {reset();return;}
        if(active_)radius_=accepted_radius;
    }
};
}
