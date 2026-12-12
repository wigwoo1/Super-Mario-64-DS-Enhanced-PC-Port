#include "ntr/camera_idle_radius.h"
#include "ntr/camera_controls.h"
#include <cstdio>
#include <limits>

static ntr::PresetIdleObservation idle(double radius) {
    ntr::PresetIdleObservation sample;
    sample.identity={1,2,3,4,516,3,3,0,0};
    sample.player_x=100;sample.player_z=200;
    sample.gameplay=true;
    sample.grounded=sample.static_support=true;sample.accepted_radius=radius;
    return sample;
}
#define CHECK(value) do {if(!(value)) {std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#value);return 1;}} while(0)

int main() {
    ntr::PresetIdleRadius policy;
    auto sample=idle(507.478752);
    // A preceding moving sample at another location cannot suppress the first
    // true idle latch or import its larger requested/accepted radius.
    auto moving=sample;moving.horz_speed=100;moving.player_x=-500;moving.accepted_radius=900;
    CHECK(!policy.request(moving).active);
    CHECK(policy.request(sample).latched);
    sample.accepted_radius=500.355002;
    auto request=policy.request(sample);
    CHECK(request.active && !request.latched && request.radius==507.478752);
    // A failed physical guard rebases immediately; no stale outward recovery.
    policy.reject(sample.accepted_radius);
    CHECK(policy.request(sample).radius==500.355002);
    sample.accepted_radius=499;CHECK(policy.request(sample).radius==500.355002);
    sample.accepted_radius=515;
    CHECK(policy.request(sample).radius==515); // Preserve wider authored view.
    sample.player_x++;
    sample.accepted_radius=490;
    CHECK(policy.request(sample).latched && policy.request(sample).radius==490);
    sample.player_z++;sample.accepted_radius=480;CHECK(policy.request(sample).latched);
    policy.reset();sample=idle(507);sample.controls.held=0x0800;
    CHECK(policy.request(sample).latched); // Always Run/Sprint can remain held.
    sample.accepted_radius=500;CHECK(policy.request(sample).radius==507);
    sample.controls.held=0;CHECK(policy.request(sample).radius==507); // Release Run alone is not motion.
    for(uint16_t held:{uint16_t(0x10),uint16_t(0x100),uint16_t(0x200),uint16_t(0x400),uint16_t(1)}) {
        sample.controls.held=held;CHECK(!policy.request(sample).active);
    }
    ntr::VideoSettings settings;settings.right_stick_deadzone=30;
    ntr::FreeCameraResponse response;
    const auto noise=response.update(9000,9000,settings,1.0/60.0);
    CHECK(noise.yaw==0 && noise.pitch==0); // Both axes inside actual camera deadzone.
    policy.reset();sample=idle(600);
    sample.controls.right_x=static_cast<float>(noise.yaw);sample.controls.right_y=static_cast<float>(noise.pitch);
    CHECK(policy.request(sample).latched);
    const auto turn=response.update(16000,0,settings,1.0/60.0);
    sample.controls.right_x=static_cast<float>(turn.yaw);CHECK(!policy.request(sample).active);

    // Each independent eligibility failure ends an idle session. Re-entry
    // captures that frame, not an old cap or a delayed second sample.
    for(unsigned guard=0;guard<9;++guard) {
        policy.reset();sample=idle(600);CHECK(policy.request(sample).latched);
        auto changed=sample;
        switch(guard) {
            case 0:changed.gameplay=false;break;
            case 1:changed.controls.left_x=1;break;
            case 2:changed.controls.right_x=1;break;
            case 3:changed.grounded=false;break;
            case 4:changed.airborne=true;break;
            case 5:changed.horz_speed=1;break;
            case 6:changed.attached=true;break;
            case 7:changed.static_support=false;break;
            case 8:changed.identity.mode=1;break;
        }
        CHECK(!policy.request(changed).active);
        sample.accepted_radius=480;
        request=policy.request(sample);CHECK(request.latched && request.radius==480);
    }
    // No raw stick values enter the policy: dead-zoned right noise is zero,
    // while any effective camera turn/axis, click or preset command resets.
    for(unsigned intent=0;intent<7;++intent) {
        policy.reset();sample=idle(600);policy.request(sample);
        switch(intent) {
            case 0:sample.controls.right_y=0.01f;break;
            case 1:sample.controls.camera_turn=0.5f;break;
            case 2:sample.controls.preset_turn=0x100;break;
            case 3:sample.controls.mouse_dx=1;break;
            case 4:sample.controls.mouse_dy=1;break;
            case 5:sample.controls.zoom_pressed=true;break;
            case 6:sample.controls.mode_pressed=true;break;
        }
        CHECK(!policy.request(sample).active);
    }
    for(unsigned field=0;field<8;++field) {
        policy.reset();sample=idle(600);policy.request(sample);
        switch(field) {
            case 0:sample.identity.camera++;break;
            case 1:sample.identity.target++;break;
            case 2:sample.identity.state++;break;
            case 3:sample.identity.support++;break;
            case 4:sample.identity.scene++;break;
            case 5:sample.identity.character++;break;
            case 6:sample.identity.body++;break;
            case 7:sample.identity.zoom++;break;
        }
        sample.accepted_radius=450;request=policy.request(sample);
        CHECK(request.latched && request.radius==450);
    }
    for(unsigned zoom=0;zoom<4;++zoom) {
        policy.reset();sample=idle(700.0*(zoom+1));sample.identity.zoom=zoom;
        const double already_zoomed=sample.accepted_radius;
        CHECK(policy.request(sample).radius==already_zoomed);
        sample.accepted_radius-=7;
        CHECK(policy.request(sample).radius==already_zoomed); // No second zoom factor.
    }
    sample=idle(std::numeric_limits<double>::infinity());CHECK(!policy.request(sample).active);
    sample=idle(500);sample.identity.zoom=4;CHECK(!policy.request(sample).active);
    sample=idle(0);CHECK(!policy.request(sample).active);
    policy.request(idle(500));policy.reset();CHECK(!policy.active());
    std::puts("PASS preset idle first-frame latch, Run-held neutrality, effective camera intents, motion/support/identity resets, collision rebase, wider views and all zoom radii");
}
