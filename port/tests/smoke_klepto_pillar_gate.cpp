#include "hal/klepto_pillar_gate.h"
#include <cstdio>

using namespace pc_replay::klepto_pillar;
#define CHECK(value) do { if(!(value)) { std::fprintf(stderr,"FAIL line%d: %s\n",__LINE__,#value);return false; } } while(false)

// Entirely synthetic observations. These are contract geometry/math inputs,
// not copied replay frames, actor UIDs or recorded game trajectories.
static Observation sample(std::uint64_t tick=100)
{
    Observation o{};o.tick=tick;o.scope=true;o.waypoint=10;o.identities=true;o.cargo_live=true;
    auto &p=o.player;p.uid=1;p.live=p.normal=p.control=p.grounded=p.static_floor=true;
    p.wait=p.neutral_stick=true;p.x=1750*4096;p.y=p.ground_y=1000*4096;p.z=750*4096;
    p.normal_y=4096;p.surface=14;
    auto &b=o.bird;b.uid=2;b.held=3;b.original=b.carries_star=b.circle=true;
    b.state_timer=8;b.x=p.x+210*4096;b.y=1300*4096;b.z=p.z-10*4096;b.vx=-20*4096;
    for(unsigned i=0;i<3;++i) {
        auto &t=o.tornado[i];t.uid=10+i;t.x=t.home_x=p.x+(i==0?2000:-2200)*4096;
        t.y=t.home_y=-200*4096;t.z=t.home_z=p.z;
    }
    o.tornado[1].state=2;o.tornado[1].timer=62;o.tornado[1].flags=1;
    return o;
}
// Advance synthetic SDK observations independently of presentation polling.
static void next(Observation &o,std::uint64_t tick) {
    o.tornado[1].timer+=int((tick-o.tick+1)/2);o.tick=tick;
}
static bool launch(Gate &gate,Observation &o)
{
    o=sample();CHECK(gate.reserve(o)==Action::Neutral);
    next(o,102);CHECK(gate.observe(o)==Action::Neutral);
    next(o,104);CHECK(gate.observe(o)==Action::HoldB);return true;
}
static bool isolation_and_nominal_arrival()
{
    CHECK(enabled("1","1",true,16,1,true));
    CHECK(!enabled(nullptr,"1",true,16,1,true));
    CHECK(!enabled("true","1",true,16,1,true));
    CHECK(!enabled("1","1",false,16,1,true));
    CHECK(!enabled("1","1",true,16,2,true));
    CHECK(!enabled("1","1",true,16,1,false));
    Gate inactive;auto o=sample();o.scope=false;CHECK(inactive.reserve(o)==Action::Bypass);
    CHECK(!inactive.reserved());o.scope=true;o.waypoint=9;CHECK(inactive.reserve(o)==Action::Bypass);
    Gate g;o=sample();o.player.y=o.player.ground_y=950*4096;
    CHECK(g.reserve(o)==Action::Recover);CHECK(g.reserved_tick()==100);CHECK(g.actual_top_tick()==0);
    next(o,104);CHECK(g.observe(o)==Action::Recover);CHECK(!g.launch_tick());
    o=sample(110);o.player.wait=false;o.player.speed=100;
    CHECK(g.observe(o)==Action::Neutral);CHECK(g.actual_top_tick()==110);
    o=sample(112);CHECK(g.observe(o)==Action::Neutral);next(o,116);CHECK(g.observe(o)==Action::HoldB);
    return true;
}
static bool strict_readiness()
{
    for(unsigned kind=0;kind<8;++kind) {
        Gate g;auto o=sample();
        if(kind==0)o.player.wait=false; // Walk, including a zero-speed Walk.
        if(kind==1)o.player.surface=7;
        if(kind==2)o.player.speed=1;
        if(kind==3)o.player.static_floor=false;
        if(kind==4)o.player.held=2;
        if(kind==5)o.player.pressed=2;
        if(kind==6)o.player.neutral_stick=false;
        if(kind==7)o.player.normal_y=4089;
        CHECK(g.reserve(o)!=Action::HoldB);next(o,o.tick+4);CHECK(g.observe(o)!=Action::HoldB);
        CHECK(!g.launch_tick());
    }
    Gate g;auto o=sample();CHECK(g.reserve(o)==Action::Neutral);
    CHECK(g.observe(o)==Action::Neutral);o.tick=103;CHECK(g.observe(o)==Action::Neutral);
    o.tick=104;CHECK(g.observe(o)==Action::Neutral); // No new SDK callback.
    ++o.tornado[1].timer;next(o,106);CHECK(g.observe(o)==Action::HoldB);
    return true;
}
static bool tornado_classifier()
{
    auto o=sample();CHECK(tornado_safe(o));
    o.tornado[1].flags=0;CHECK(!tornado_safe(o)); // Timer/zero size alone are insufficient.
    o=sample();o.tornado[1].state=0;CHECK(!tornado_safe(o));
    o=sample();o.tornado[1].timer=60;CHECK(!tornado_safe(o));
    for(unsigned kind=0;kind<8;++kind) {
        o=sample();auto &t=o.tornado[0];
        if(kind==0)t.state=1;
        if(kind==1)t.trigger=1;
        if(kind==2)t.chase=1;
        if(kind==3)t.radius=-1;
        if(kind==4)t.height=1;
        if(kind==5)t.sx=1;
        if(kind==6)++t.x;
        if(kind==7)t.x=t.home_x=o.player.x+1600*4096;
        CHECK(!tornado_safe(o));
    }
    o=sample();o.tornado[0].y=o.tornado[0].home_y=o.player.y+10*4096;
    CHECK(!tornado_safe(o)); // A zero-height point can still overlap a body.
    o.tornado[0].flags=1;CHECK(tornado_safe(o));
    Gate g;o=sample();CHECK(g.reserve(o)==Action::Neutral);next(o,104);o.tornado[0].state=1;
    CHECK(g.observe(o)==Action::Neutral);next(o,106);o.tornado[0].state=0;CHECK(g.observe(o)==Action::Neutral);
    next(o,110);CHECK(g.observe(o)==Action::HoldB);
    Gate backwards;o=sample();CHECK(backwards.reserve(o)==Action::Neutral);
    next(o,104);o.tornado[1].timer=61;CHECK(backwards.observe(o)==Action::Neutral);
    CHECK(backwards.ready_tick()==104);next(o,108);CHECK(backwards.observe(o)==Action::HoldB);
    return true;
}
static bool predictor()
{
    Point p{10*4096,-3*4096},v{4096,8192};rotate_step(p,v);
    CHECK(v.x==3689 && v.z==8383);CHECK(p.x==10*4096+3689 && p.z==-3*4096+8383);
    Point q{-10*4096,3*4096},w{-4096,-8192};rotate_step(q,w);
    CHECK(p.x==-q.x && p.z==-q.z && v.x==-w.x && v.z==-w.z);
    auto o=sample();CHECK(cue(o));o.bird.circle=false;CHECK(!cue(o));
    o=sample();o.bird.vx=-o.bird.vx;CHECK(!cue(o));
    o=sample();o.bird.z+=1000*4096;CHECK(!cue(o));
    o=sample();o.bird.state_timer=7;CHECK(!cue(o));
    // An exact100-world predicted radius passes; a single fix12 unit beyond fails.
    o=sample();const auto predicted=prediction(o.bird);
    o.player.x=int(predicted.x-100*unit);o.player.z=int(predicted.z);CHECK(cue(o));
    --o.player.x;CHECK(!cue(o));
    return true;
}
static bool one_hold_and_release()
{
    Gate g;Observation o;CHECK(launch(g,o));unsigned polls=1;
    for(std::uint64_t tick=105;tick<145;++tick) {
        next(o,tick);o.player.control=false; // SDK locks midway do not restart B.
        if(tick==110) {o.bird.hurt=true;o.bird.held=0;o.cargo_live=false;}
        CHECK(g.observe(o)==Action::HoldB);++polls;
        CHECK(g.observe(o)==Action::HoldB); // Same poll is idempotent.
    }
    CHECK(polls==41);next(o,145);CHECK(g.observe(o)==Action::Neutral);
    next(o,146);o.released_count=1;o.released_uid=4;CHECK(g.observe(o)==Action::Neutral);
    next(o,148);o.released_ready=true;CHECK(g.observe(o)==Action::Neutral); // Still locked.
    next(o,150);o.player.control=true;o.player.grounded=false;CHECK(g.observe(o)==Action::Recover);
    next(o,152);o.player.grounded=true;CHECK(g.observe(o)==Action::Advance);
    CHECK(g.phase()==Phase::Complete);CHECK(g.released_uid()==4);
    CHECK(g.observe(o)==Action::Bypass);next(o,200);o.scope=false;CHECK(g.observe(o)==Action::Bypass);
    return true;
}
static bool live_spin_recovery()
{
    auto o=sample();o.player.grounded=false;
    CHECK(prelaunch_recovery(o)==Action::Recover); // Existing nonattack recovery.
    o.player.captured=true;CHECK(prelaunch_recovery(o)==Action::Neutral);
    o.player.captured=false;o.player.spin=true;CHECK(prelaunch_recovery(o)==Action::Neutral);
    o.player.body_valid=true;o.player.body_y=o.player.y;o.player.body_height=150*4096;
    o.bird.cylinders_valid=true;o.bird.c1_lower_y=1200*4096;o.bird.c2_lower_y=1300*4096;
    CHECK(prelaunch_recovery(o)==Action::Recover); // Exact50-world clearance.
    --o.bird.c1_lower_y;CHECK(prelaunch_recovery(o)==Action::Neutral);
    ++o.bird.c1_lower_y;--o.bird.c2_lower_y;CHECK(prelaunch_recovery(o)==Action::Recover);
    o.bird.c2_lower_y=1200*4096-1;CHECK(prelaunch_recovery(o)==Action::Neutral);
    o.bird.c2_lower_y=1200*4096;
    o.player.vy=1;CHECK(prelaunch_recovery(o)==Action::Neutral);
    o.player.vy=0;o.player.body_y=1100*4096;CHECK(prelaunch_recovery(o)==Action::Neutral);
    o.player.body_y=900*4096;--o.bird.c1_lower_y;
    CHECK(prelaunch_recovery(o)==Action::Neutral); // max(feet,body), not stale lower body.
    ++o.bird.c1_lower_y;o.player.body_y=o.player.y;
    o.player.body_height=0;CHECK(prelaunch_recovery(o)==Action::Neutral);
    o.player.body_height=-1;CHECK(prelaunch_recovery(o)==Action::Neutral);
    o.player.body_height=150*4096;o.player.body_valid=false;CHECK(prelaunch_recovery(o)==Action::Neutral);
    o.player.body_valid=true;o.bird.cylinders_valid=false;CHECK(prelaunch_recovery(o)==Action::Neutral);
    o.bird.cylinders_valid=true;o.player.control=false;CHECK(prelaunch_recovery(o)==Action::Neutral);
    o.player.control=true;o.player.spin=false;o.player.body_flags=0x20;
    CHECK(prelaunch_recovery(o)==Action::Recover);o.player.vy=1;
    CHECK(prelaunch_recovery(o)==Action::Neutral); // Flag alone also guards attack.
    o.player.body_flags=0;CHECK(prelaunch_recovery(o)==Action::Recover);
    o.player.spin=true;o.player.vy=0;o.player.y=o.player.body_y=0x7fffffff;
    o.player.body_height=0x7fffffff;o.bird.c1_lower_y=o.bird.c2_lower_y=0x7fffffff;
    CHECK(prelaunch_recovery(o)==Action::Neutral); // No signed32 overflow.
    o=sample();o.player.grounded=false;o.player.spin=true;o.player.body_valid=true;
    o.player.body_y=o.player.y;o.player.body_height=150*4096;o.player.vy=1;
    o.bird.cylinders_valid=true;o.bird.c1_lower_y=o.bird.c2_lower_y=1200*4096;
    Gate g;CHECK(g.reserve(o)==Action::Neutral);
    next(o,102);o.player.vy=-1;CHECK(g.observe(o)==Action::Recover);
    next(o,104);--o.bird.c2_lower_y;CHECK(g.observe(o)==Action::Neutral);
    next(o,106);++o.bird.c2_lower_y;CHECK(g.observe(o)==Action::Recover);
    next(o,108);o.player.vy=1;CHECK(g.observe(o)==Action::Neutral);
    next(o,110);o.player.spin=false;o.player.body_valid=false;
    CHECK(g.observe(o)==Action::Recover); // Permission is never latched.
    return true;
}
static bool recovery_failure_and_no_retry()
{
    Gate g;auto o=sample();CHECK(g.reserve(o)==Action::Neutral);
    next(o,102);o.player.captured=true;o.player.grounded=false;CHECK(g.observe(o)==Action::Neutral);
    o=sample(110);CHECK(g.observe(o)==Action::Neutral);next(o,114);CHECK(g.observe(o)==Action::HoldB);
    next(o,116);o.player.captured=true;CHECK(g.observe(o)==Action::Neutral);
    CHECK(g.failure()==Failure::CaptureAfterJump);o=sample(200);CHECK(g.observe(o)==Action::Neutral);
    Gate timeout;CHECK(launch(timeout,o));next(o,165);CHECK(timeout.observe(o)==Action::Neutral);
    CHECK(timeout.failure()==Failure::HurtTimeout);o=sample(170);CHECK(timeout.observe(o)==Action::Neutral);
    Gate recovery;o=sample();o.player.grounded=false;CHECK(recovery.reserve(o)==Action::Recover);
    next(o,1101);CHECK(recovery.observe(o)==Action::Neutral);CHECK(recovery.failure()==Failure::RecoveryTimeout);
    Gate identity;o=sample();CHECK(identity.reserve(o)==Action::Neutral);next(o,104);++o.bird.uid;
    CHECK(identity.observe(o)==Action::Neutral);CHECK(identity.failure()==Failure::Identity);
    Gate late_top;o=sample();o.player.grounded=false;CHECK(late_top.reserve(o)==Action::Recover);
    o=sample(1101);CHECK(late_top.observe(o)==Action::Neutral);
    CHECK(late_top.failure()==Failure::RecoveryTimeout);
    Gate recaptured;o=sample();CHECK(recaptured.reserve(o)==Action::Neutral);
    next(o,104);o.player.grounded=false;CHECK(recaptured.observe(o)==Action::Recover);
    o=sample(1101);CHECK(recaptured.observe(o)==Action::Neutral);
    CHECK(recaptured.failure()==Failure::RecoveryTimeout);
    Gate late_hurt;CHECK(launch(late_hurt,o));next(o,165);o.bird.hurt=true;
    CHECK(late_hurt.observe(o)==Action::Neutral);CHECK(late_hurt.failure()==Failure::HurtTimeout);
    Gate boundary_hurt;CHECK(launch(boundary_hurt,o));next(o,164);o.bird.hurt=true;
    CHECK(boundary_hurt.observe(o)==Action::Neutral);CHECK(boundary_hurt.phase()==Phase::Reveal);
    Gate early_ready;CHECK(launch(early_ready,o));next(o,110);o.bird.hurt=true;o.bird.held=0;
    o.cargo_live=false;o.released_count=1;o.released_uid=4;o.released_ready=true;
    CHECK(early_ready.observe(o)==Action::HoldB);next(o,145);CHECK(early_ready.observe(o)==Action::Advance);
    Gate unexpected;o=sample();CHECK(unexpected.reserve(o)==Action::Neutral);next(o,104);o.bird.hurt=true;
    CHECK(unexpected.observe(o)==Action::Neutral);CHECK(unexpected.failure()==Failure::UnexpectedHurt);
    Gate reveal;CHECK(launch(reveal,o));next(o,110);o.bird.hurt=true;o.bird.held=0;o.cargo_live=false;
    CHECK(reveal.observe(o)==Action::HoldB);next(o,1311);CHECK(reveal.observe(o)==Action::Neutral);
    CHECK(reveal.failure()==Failure::RevealTimeout);
    return true;
}

static EastInput east_sample(std::uint64_t tick=100)
{
    EastInput i{};i.scope=true;i.scene=sample(tick);i.scene.waypoint=12;
    i.scene.bird={};i.scene.identities=false; // Bird may legitimately cull after Complete.
    i.scene.tor_identities=true;i.original_player=i.scene.player.uid;
    auto &p=i.scene.player;p.x=p.y=p.z=p.ground_y=0;p.surface=0;
    p.body_valid=true;p.body_height=150*4096;p.body_flags=0x400008;p.state_timer=100;
    for(unsigned n=0;n<i.path.size();++n)i.path[n]={std::int64_t(n)*100*unit,0};
    for(unsigned n=0;n<3;++n) {
        auto &t=i.scene.tornado[n];t={};t.uid=10+n;t.geometry_valid=true;
        t.z=t.home_z=(3000+int(n)*500)*4096;t.y=t.home_y=-200*4096;
        i.original_tornado[n]=t.uid;
    }
    return i;
}
static bool east_launch_return(EastExit &g,EastInput &i)
{
    i=east_sample();CHECK(g.reserve(i)==Action::Neutral);
    i.scene.tick=104;i.scene.player.state_timer=98;CHECK(g.observe(i)==Action::Advance);
    CHECK(g.phase()==EastPhase::Returning);CHECK(g.observe(i)==Action::Bypass);
    i.scene.tick=106;i.scene.waypoint=13;CHECK(g.observe(i)==Action::Bypass);return true;
}
static bool east_scope_arrival_and_clock()
{
    CHECK(east_enabled("1",true,true,true));CHECK(!east_enabled(nullptr,true,true,true));
    CHECK(!east_enabled("true",true,true,true));CHECK(!east_enabled("1",false,true,true));
    CHECK(!east_enabled("1",true,false,true));CHECK(!east_enabled("1",true,true,false));
    auto i=east_sample();EastExit inactive;i.scope=false;CHECK(inactive.reserve(i)==Action::Bypass);
    CHECK(!inactive.reserved());i=east_sample();i.scene.player.x=45*4096+1;
    CHECK(inactive.reserve(i)==Action::Bypass);CHECK(!inactive.reserved());
    i.scene.player.x=45*4096;CHECK(inactive.reserve(i)==Action::Neutral);
    i.scene.tick=102;i.scene.player.x++;CHECK(inactive.observe(i)==Action::Recover);
    CHECK(inactive.ready_tick()==0 && inactive.reserved_tick()==100);
    i.scene.tick=104;i.scene.player.x=0;i.scene.player.state_timer=98;
    CHECK(inactive.observe(i)==Action::Neutral);i.scene.tick=108;i.scene.player.state_timer=96;
    CHECK(inactive.observe(i)==Action::Advance);CHECK(inactive.observe(i)==Action::Bypass);
    EastExit init;i=east_sample();i.scene.player.state_timer=0;CHECK(init.reserve(i)==Action::Neutral);
    i.scene.tick=102;i.scene.player.state_timer=1800;CHECK(init.observe(i)==Action::Neutral);
    CHECK(init.ready_tick()==102);i.scene.tick=104;i.scene.player.state_timer=1799;
    CHECK(init.observe(i)==Action::Neutral);i.scene.tick=106;i.scene.player.state_timer=1798;
    CHECK(init.observe(i)==Action::Advance);
    EastExit same;i=east_sample();CHECK(same.reserve(i)==Action::Neutral);
    i.scene.tick=104;CHECK(same.observe(i)==Action::Neutral); // No SDK progress.
    i.scene.tick=106;i.scene.player.state_timer=99;CHECK(same.observe(i)==Action::Neutral);
    i.scene.tick=108;i.scene.player.state_timer=98;CHECK(same.observe(i)==Action::Advance);
    EastExit reversal;i=east_sample();CHECK(reversal.reserve(i)==Action::Neutral);
    i.scene.tick=102;i.scene.player.state_timer=98;CHECK(reversal.observe(i)==Action::Neutral);
    i.scene.tick=104;i.scene.player.state_timer=99;CHECK(reversal.observe(i)==Action::Neutral);
    CHECK(reversal.ready_tick()==104);i.scene.tick=108;i.scene.player.state_timer=97;
    CHECK(reversal.observe(i)==Action::Advance);
    EastExit lost;i=east_sample();CHECK(lost.reserve(i)==Action::Neutral);
    i.scene.tick=104;i.scene.player.wait=false;CHECK(lost.observe(i)==Action::Neutral);
    CHECK(lost.ready_tick()==0);i.scene.tick=106;i.scene.player.wait=true;i.scene.player.state_timer=96;
    CHECK(lost.observe(i)==Action::Neutral);i.scene.tick=110;i.scene.player.state_timer=94;
    CHECK(lost.observe(i)==Action::Advance);
    return true;
}
static bool east_geometry_and_classifier()
{
    auto i=east_sample();CHECK(valid_path(i.path));CHECK(staging_wait(i.scene.player));
    for(unsigned n=0;n<12;++n) {
        auto p=i.scene.player;
        if(n==0)p.surface=7;if(n==1)p.grounded=false;if(n==2)p.static_floor=false;
        if(n==3)p.normal_y=0xc9b;if(n==4)p.speed=1;if(n==5)p.wait=false;
        if(n==6)p.control=false;if(n==7)p.body_flags|=0x20;if(n==8)p.spin=true;
        if(n==9)p.captured=true;if(n==10)p.neutral_stick=false;if(n==11)p.body_valid=false;
        CHECK(!staging_wait(p));
    }
    auto t=i.scene.tornado[0];t.x=t.home_x+100*4096;CHECK(east_tornado_safe(t)); // Displaced dormant.
    t.state=2;t.timer=61;t.flags=1;t.radius=t.height=1;CHECK(east_tornado_safe(t));
    t.timer=60;CHECK(!east_tornado_safe(t));t.timer=61;t.flags=0;CHECK(!east_tornado_safe(t));
    t.flags=1;t.state=1;CHECK(!east_tornado_safe(t));
    for(unsigned n=0;n<6;++n) {
        t=i.scene.tornado[0];
        if(n==0)t.trigger=1;if(n==1)t.chase=1;if(n==2)t.sx=1;
        if(n==3)t.radius=1;if(n==4)t.height=-1;if(n==5)t.geometry_valid=false;
        CHECK(!east_tornado_safe(t));
    }
    const auto limit=static_cast<long double>(1750*unit)*(1750*unit);
    i.scene.tornado[2].x=1100*4096;i.scene.tornado[2].z=1750*4096;
    CHECK(east_clearance2(i.path,i.scene.tornado)==limit); // Last segment/end cap, third actor.
    ++i.scene.tornado[2].z;CHECK(east_clearance2(i.path,i.scene.tornado)>limit);
    i.scene.tornado[2].home_x=1100*4096;i.scene.tornado[2].home_z=1750*4096;
    CHECK(east_clearance2(i.path,i.scene.tornado)==limit); // Home reset independently checked.
    i.scene.tornado[2].state=2;i.scene.tornado[2].timer=61;i.scene.tornado[2].flags=1;
    CHECK(east_tornado_safe(i.scene.tornado[2]));CHECK(east_clearance2(i.path,i.scene.tornado)==limit);
    CHECK(segment_distance2({-10,0},{0,0},{100,0})==100);
    CHECK(segment_distance2({110,0},{0,0},{100,0})==100);
    CHECK(segment_distance2({3,4},{0,0},{0,0})==25);
    const auto huge=segment_distance2({2147483647,-2147483648LL},
        {-2147483648LL,-2147483648LL},{2147483647,2147483647});
    CHECK(std::isfinite(huge) && huge>9e18L); // Squared int64 cross product would overflow.
    EastExit bad;i=east_sample();i.path[1]=i.path[0];CHECK(!valid_path(i.path));
    CHECK(bad.reserve(i)==Action::Neutral && bad.failure()==EastFailure::Geometry);
    EastExit unsafe;i=east_sample();i.scene.tornado[1].z=1750*4096;
    CHECK(unsafe.reserve(i)==Action::Neutral);i.scene.tick=104;i.scene.player.state_timer=98;
    CHECK(unsafe.observe(i)==Action::Neutral);CHECK(unsafe.phase()==EastPhase::Holding);
    ++i.scene.tornado[1].z;i.scene.tick=106;CHECK(unsafe.observe(i)==Action::Neutral);
    i.scene.tick=110;i.scene.player.state_timer=96;CHECK(unsafe.observe(i)==Action::Advance);
    return true;
}
static bool east_cooldown_bridge()
{
    auto i=east_sample();auto bridge=i.scene.tornado[1];
    bridge.state=0;bridge.timer=0;bridge.chase=143;bridge.flags=1;
    CHECK(east_tornado_safe(bridge));bridge.chase=900;CHECK(east_tornado_safe(bridge));
    for(unsigned n=0;n<12;++n) {
        auto t=bridge;
        if(n==0)t.flags=0;if(n==1)t.timer=1;if(n==2)t.trigger=1;
        if(n==3)t.sx=1;if(n==4)t.sy=1;if(n==5)t.sz=1;
        if(n==6)t.radius=1;if(n==7)t.height=1;if(n==8)t.chase=-1;
        if(n==9)t.chase=901;if(n==10)t.geometry_valid=false;if(n==11)t.uid=0;
        CHECK(!east_tornado_safe(t));
    }
    EastExit g;i=east_sample();auto &t=i.scene.tornado[1];
    t.state=2;t.timer=61;t.flags=1;t.chase=143;
    CHECK(g.reserve(i)==Action::Neutral);i.scene.tick=104;i.scene.player.state_timer=98;
    CHECK(g.observe(i)==Action::Advance);i.scene.tick=106;i.scene.waypoint=13;
    t.state=0;t.timer=0;CHECK(g.observe(i)==Action::Bypass); // Real disabled bridge.
    i.scene.tick=108;t.timer=1;t.chase=0;t.flags=0;
    CHECK(g.observe(i)==Action::Bypass); // Next native callback is ordinary dormant.
    for(unsigned home=0;home<2;++home) {
        EastExit unsafe;CHECK(east_launch_return(unsafe,i));i.scene.tick=108;
        auto &u=i.scene.tornado[1];u.state=0;u.timer=0;u.chase=900;u.flags=1;
        if(home)u.home_z=1750*4096;else u.z=1750*4096;
        CHECK(east_tornado_safe(u));CHECK(unsafe.observe(i)==Action::Neutral);
        CHECK(unsafe.failure()==EastFailure::Clearance); // Never bypass current/home safety.
    }
    return true;
}
static bool east_return_and_fail_closed()
{
    EastExit exact;EastInput i;CHECK(east_launch_return(exact,i));
    i.scene.tick=108;i.scene.player.z=50*4096;CHECK(exact.observe(i)==Action::Bypass);
    CHECK(exact.max_error2()==static_cast<long double>(50*unit)*(50*unit));
    i.scene.tick=110;++i.scene.player.z;CHECK(exact.observe(i)==Action::Neutral);
    CHECK(exact.failure()==EastFailure::CrossTrack);i=east_sample(120);
    CHECK(exact.observe(i)==Action::Neutral); // No hidden retry.
    EastExit cap;CHECK(east_launch_return(cap,i));i.scene.tick=108;i.scene.player.x=150*4096;
    CHECK(cap.observe(i)==Action::Bypass);i.scene.tick=110;++i.scene.player.x;
    CHECK(cap.observe(i)==Action::Neutral && cap.failure()==EastFailure::CrossTrack);
    EastExit identity;CHECK(east_launch_return(identity,i));i.scene.tick=108;++i.scene.tornado[0].uid;
    CHECK(identity.observe(i)==Action::Neutral && identity.failure()==EastFailure::Identity);
    EastExit surface;CHECK(east_launch_return(surface,i));i.scene.tick=108;i.scene.player.surface=8;
    CHECK(surface.observe(i)==Action::Neutral && surface.failure()==EastFailure::Surface);
    EastExit live;CHECK(east_launch_return(live,i));i.scene.tick=108;i.scene.tornado[2].state=1;
    CHECK(live.observe(i)==Action::Neutral && live.failure()==EastFailure::Clearance);
    EastExit home;CHECK(east_launch_return(home,i));i.scene.tick=108;i.scene.tornado[0].home_z=1750*4096;
    CHECK(home.observe(i)==Action::Neutral && home.failure()==EastFailure::Clearance);
    EastExit skip;CHECK(east_launch_return(skip,i));i.scene.tick=108;i.scene.waypoint=15;
    CHECK(skip.observe(i)==Action::Neutral && skip.failure()==EastFailure::Cursor);
    EastExit timeout;i=east_sample();i.scene.player.wait=false;CHECK(timeout.reserve(i)==Action::Neutral);
    i.scene.tick=2100;i.scene.player.x=46*4096;CHECK(timeout.observe(i)==Action::Recover);
    i.scene.tick=2101;i.scene.player.x=0;i.scene.player.wait=true;
    CHECK(timeout.observe(i)==Action::Neutral && timeout.failure()==EastFailure::Timeout);
    EastExit unknown;i=east_sample();i.scene.tornado[0].geometry_valid=false;
    CHECK(unknown.reserve(i)==Action::Neutral && unknown.failure()==EastFailure::Geometry);
    EastExit scope;i=east_sample();CHECK(scope.reserve(i)==Action::Neutral);i.scene.tick=102;i.scope=false;
    CHECK(scope.observe(i)==Action::Neutral && scope.failure()==EastFailure::Scope);
    EastExit completed;CHECK(east_launch_return(completed,i));
    for(unsigned wp=13;wp<=23;++wp) {
        i.scene.tick+=2;i.scene.waypoint=wp;i.scene.player.x=int(i.path[wp-12].x);
        CHECK(completed.observe(i)==Action::Bypass);
    }
    i.scene.tick+=2;i.scene.waypoint=24;CHECK(completed.observe(i)==Action::Bypass);
    CHECK(completed.phase()==EastPhase::Complete);
    i.scene.tick+=2;i.scope=false;i.scene.tor_identities=false;
    CHECK(completed.observe(i)==Action::Bypass); // Later24..99/default handlers own input.
    return true;
}
int main()
{
    if(!isolation_and_nominal_arrival() || !strict_readiness() || !tornado_classifier() ||
       !predictor() || !one_hold_and_release() || !live_spin_recovery() || !recovery_failure_and_no_retry() ||
       !east_scope_arrival_and_clock() || !east_geometry_and_classifier() ||
       !east_cooldown_bridge() || !east_return_and_fail_closed())return 1;
    std::puts("PASS: synthetic pillar/one-jump preservation plus physical east staging, native Wait clock and live return clearance");
    return 0;
}
