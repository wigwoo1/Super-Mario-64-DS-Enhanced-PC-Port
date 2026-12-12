#pragma once

// QA observations and normal-input decisions only. No SDK objects are owned
// here: the caller reads native fields and applies only controller/cursor output.
#include <array>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <limits>

namespace pc_replay::klepto_pillar {
constexpr std::int64_t unit=4096;
struct Point { std::int64_t x=0,z=0; };
struct Player {
    unsigned uid=0;
    bool live=false,normal=false,control=false,grounded=false,static_floor=false;
    bool wait=false,captured=false,dead=false,neutral_stick=false;
    int x=0,y=0,z=0,ground_y=0,normal_y=0,floor_class=0,surface=0,sink=0,speed=0;
    unsigned held=0,pressed=0;
    bool spin=false,body_valid=false;
    int vy=0,body_y=0,body_height=0;
    unsigned body_flags=0;
    unsigned state_timer=0;
};
struct Bird {
    unsigned uid=0,held=0;
    bool original=false,carries_star=false,circle=false,hurt=false;
    int x=0,y=0,z=0,vx=0,vy=0,vz=0,timer=0,state_timer=0;
    bool cylinders_valid=false;
    int c1_lower_y=0,c2_lower_y=0;
};
struct Tornado {
    unsigned uid=0,flags=0;
    bool geometry_valid=false;
    int state=0,timer=0,trigger=0,chase=0;
    int x=0,y=0,z=0,home_x=0,home_y=0,home_z=0;
    int sx=0,sy=0,sz=0,radius=0,height=0;
};
struct Observation {
    std::uint64_t tick=0;
    bool scope=false,identities=false,cargo_live=false;
    unsigned waypoint=0;
    Player player;
    Bird bird;
    std::array<Tornado,3> tornado{}; // Original home order; relevant Tor2 is [1].
    unsigned released_count=0,released_uid=0;
    bool released_ready=false;
    bool tor_identities=false;
};
enum class Action { Bypass,Recover,Neutral,HoldB,Advance };
enum class Phase { Idle,Recover,Settle,Ready,Jump,Reveal,Complete,Failed };
enum class Failure { None,Scope,Identity,Death,Cargo,UnexpectedHurt,RecoveryTimeout,
                     CueTimeout,HurtTimeout,RevealTimeout,CaptureAfterJump,Envelope,Release };

inline bool exact_one(const char *s) { return s && !std::strcmp(s,"1"); }
inline bool enabled(const char *flag,const char *automation,bool campaign,
                    int level,int mission,bool route) {
    return exact_one(flag) && exact_one(automation) && campaign && level==16 && mission==1 && route;
}
inline bool top(const Player &p) {
    return p.live && p.normal && p.control && p.grounded && p.static_floor &&
        p.floor_class==0 && p.surface==14 && p.sink==0 && p.normal_y>=4090 &&
        p.y>=999*unit && p.y<=1001*unit && p.ground_y>=999*unit && p.ground_y<=1001*unit &&
        p.x>=6757376 && p.x<=7581696 && p.z>=2661376 && p.z<=3485696;
    // Original top X1609.75..1891,Z609.75..891, with40world body margin.
}
inline bool stationary(const Player &p) {
    return top(p) && p.wait && p.speed==0 && p.neutral_stick && !(p.held&2) && !(p.pressed&2);
}
// Only prelaunch off-top recovery. Spin remains an original attack even
// without B; wait for live vertical separation before ordinary route steering.
inline Action prelaunch_recovery(const Observation &o) {
    const auto &p=o.player;const auto &b=o.bird;
    if(!p.control || p.captured)return Action::Neutral;
    if(!p.spin && !(p.body_flags&0x20))return Action::Recover;
    if(!p.body_valid || !b.cylinders_valid || p.body_height<=0 || p.vy>0)
        return Action::Neutral;
    const auto body_top=std::int64_t(p.y>p.body_y?p.y:p.body_y)+p.body_height;
    const auto bird_lower=std::int64_t(b.c1_lower_y<b.c2_lower_y?b.c1_lower_y:b.c2_lower_y);
    return body_top<=bird_lower-50*unit?Action::Recover:Action::Neutral;
}
inline bool own_disabled(const Tornado &t) {
    return t.uid && (t.flags&1)!=0;
}
inline bool dormant_far(const Tornado &t,const Player &p) {
    if(!t.uid || t.state!=0 || t.trigger || t.chase || t.sx || t.sy || t.sz ||
       t.radius!=0 || t.height!=0 || t.x!=t.home_x || t.y!=t.home_y || t.z!=t.home_z)return false;
    const auto dx=std::int64_t(t.x)-p.x,dz=std::int64_t(t.z)-p.z;
    const long double distance=static_cast<long double>(dx)*dx+static_cast<long double>(dz)*dz;
    return distance>static_cast<long double>(1600*unit)*(1600*unit) &&
        std::int64_t(t.y)+t.height<=std::int64_t(p.y)-100*unit;
}
inline bool tornado_safe(const Observation &o) {
    const auto &relevant=o.tornado[1];
    return o.identities && relevant.state==2 && relevant.timer>60 && own_disabled(relevant) &&
        (own_disabled(o.tornado[0]) || dormant_far(o.tornado[0],o.player)) &&
        (own_disabled(o.tornado[2]) || dormant_far(o.tornado[2],o.player));
}
inline void rotate_step(Point &position,Point &velocity) {
    const auto vx=velocity.x,vz=velocity.z;
    velocity.x=(vx*4091-vz*201+2048)>>12;
    velocity.z=(vz*4091+vx*201+2048)>>12;
    position.x+=velocity.x;position.z+=velocity.z;
}
inline Point prediction(const Bird &b) {
    Point p{b.x,b.z},v{b.vx,b.vz};
    for(unsigned i=0;i<6;++i)rotate_step(p,v);
    return p;
}
inline bool cue(const Observation &o) {
    const auto &b=o.bird;
    if(!b.original || !b.carries_star || !b.circle || b.timer || b.state_timer<8 || b.vy ||
       std::int64_t(b.y)-o.player.ground_y<275*unit ||
       std::int64_t(b.y)-o.player.ground_y>305*unit)return false;
    const auto dx=std::int64_t(b.x)-o.player.x,dz=std::int64_t(b.z)-o.player.z;
    // Use wide arithmetic for the sign; prediction itself is exactly fix12.
    if(static_cast<long double>(dx)*b.vx+static_cast<long double>(dz)*b.vz>=0)return false;
    const auto p=prediction(b);
    const auto limit=100*unit;
    const auto px=p.x-o.player.x,pz=p.z-o.player.z;
    if(px< -limit || px>limit || pz< -limit || pz>limit)return false;
    return px*px+pz*pz<=limit*limit;
}

class Gate {
    Phase phase_=Phase::Idle;
    Failure failure_=Failure::None;
    std::uint64_t reserved_=0,actual_top_=0,ready_since_=0,last_=~std::uint64_t(0),launch_=0,hurt_=0;
    unsigned player_=0,bird_=0,cargo_=0,released_=0;
    int ready_tor_state_=0,ready_tor_timer_=0;
    std::array<unsigned,3> tornado_{};
    Point launch_position_{};
    Action last_action_=Action::Bypass;
    Action fail(Failure reason) { failure_=reason;phase_=Phase::Failed;return last_action_=Action::Neutral; }
    bool same_identity(const Observation &o) const {
        if(!o.identities || o.player.uid!=player_ || !o.player.live || !o.player.normal ||
           o.bird.uid!=bird_ || !o.bird.original)return false;
        for(unsigned i=0;i<3;++i)if(o.tornado[i].uid!=tornado_[i])return false;
        return true;
    }
    Action pulse(std::uint64_t tick) const { return tick-launch_<41?Action::HoldB:Action::Neutral; }
public:
    Phase phase() const { return phase_; }
    Failure failure() const { return failure_; }
    bool active() const { return phase_!=Phase::Idle && phase_!=Phase::Complete; }
    bool reserved() const { return phase_!=Phase::Idle; }
    std::uint64_t reserved_tick() const { return reserved_; }
    std::uint64_t actual_top_tick() const { return actual_top_; }
    std::uint64_t launch_tick() const { return launch_; }
    std::uint64_t ready_tick() const { return ready_since_; }
    int ready_tor_state() const { return ready_tor_state_; }
    int ready_tor_timer() const { return ready_tor_timer_; }
    unsigned cargo_uid() const { return cargo_; }
    unsigned released_uid() const { return released_; }
    unsigned player_uid() const { return player_; }
    unsigned tornado_uid(unsigned i) const { return i<3?tornado_[i]:0; }

    // Called only at the existing target10 nominal acceptance boundary.
    // Reservation is not actual-top/readiness and never consumes the cursor.
    Action reserve(const Observation &o) {
        if(phase_!=Phase::Idle)return observe(o);
        if(!o.scope || o.waypoint!=10)return Action::Bypass;
        reserved_=o.tick;player_=o.player.uid;bird_=o.bird.uid;cargo_=o.bird.held;
        for(unsigned i=0;i<3;++i)tornado_[i]=o.tornado[i].uid;
        phase_=Phase::Recover;last_=~std::uint64_t(0);
        if(!same_identity(o))return fail(Failure::Identity);
        if(!cargo_ || !o.cargo_live || !o.bird.carries_star || o.released_count)return fail(Failure::Cargo);
        return observe(o);
    }
    Action observe(const Observation &o) {
        if(phase_==Phase::Idle || phase_==Phase::Complete)return Action::Bypass;
        if(phase_==Phase::Failed)return Action::Neutral;
        if(last_==o.tick)return last_action_;
        if(last_!=~std::uint64_t(0) && o.tick<last_)return fail(Failure::Scope);
        last_=o.tick;
        if(!o.scope || o.waypoint!=10)return fail(Failure::Scope);
        if(o.player.dead)return fail(Failure::Death);
        if(!same_identity(o))return fail(Failure::Identity);
        if(o.bird.held && o.bird.held!=cargo_)return fail(Failure::Cargo);

        if(phase_==Phase::Jump || phase_==Phase::Reveal) {
            if(o.player.captured)return fail(Failure::CaptureAfterJump);
            if(!hurt_ && o.tick-launch_>60)return fail(Failure::HurtTimeout);
            if(!hurt_ && o.bird.hurt) {hurt_=o.tick;phase_=Phase::Reveal;}
            if(!hurt_ && o.tick-launch_<=12) {
                if(!tornado_safe(o))return fail(Failure::Envelope);
                const auto dx=std::int64_t(o.player.x)-launch_position_.x;
                const auto dz=std::int64_t(o.player.z)-launch_position_.z;
                const auto limit=100*unit;
                if(dx< -limit || dx>limit || dz< -limit || dz>limit || dx*dx+dz*dz>limit*limit)
                    return fail(Failure::Envelope);
            }
            if(hurt_) {
                if(o.tick-hurt_>1200)return fail(Failure::RevealTimeout);
                if(o.released_count>1)return fail(Failure::Release);
                if(o.released_count==1) {
                    if(o.released_uid==cargo_ || (released_ && released_!=o.released_uid))return fail(Failure::Release);
                    released_=o.released_uid;
                }
                if(released_ && !o.released_count)return fail(Failure::Release);
                const bool released= !o.bird.held && !o.cargo_live && released_ && o.released_ready;
                if(released && top(o.player) && o.tick-launch_>=41) {
                    phase_=Phase::Complete;last_action_=Action::Bypass;return Action::Advance;
                }
                if(released && o.player.control && o.tick-launch_>=41)
                    return last_action_=Action::Recover;
            }
            // One continuous committed B interval, including SDK control locks.
            // A lock never suspends/restarts the interval or creates a new edge.
            return last_action_=pulse(o.tick);
        }

        if(o.bird.hurt)return fail(Failure::UnexpectedHurt);
        if(o.bird.held!=cargo_ || !o.cargo_live || o.released_count)return fail(Failure::Cargo);
        if(o.tick-reserved_>1200)return fail(Failure::CueTimeout);
        if(phase_==Phase::Recover && o.tick-reserved_>1000)return fail(Failure::RecoveryTimeout);
        if(!top(o.player)) {
            ready_since_=0;phase_=Phase::Recover;
            if(o.tick-reserved_>1000)return fail(Failure::RecoveryTimeout);
            return last_action_=prelaunch_recovery(o);
        }
        if(!actual_top_)actual_top_=o.tick;
        phase_=Phase::Settle;
        if(!stationary(o.player) || !tornado_safe(o)) {ready_since_=0;return last_action_=Action::Neutral;}
        if(ready_since_ && (o.tornado[1].state!=ready_tor_state_ || o.tornado[1].timer<ready_tor_timer_))
            ready_since_=0;
        if(!ready_since_) {
            ready_since_=o.tick;ready_tor_state_=o.tornado[1].state;ready_tor_timer_=o.tornado[1].timer;
        }
        if(o.tick-ready_since_<4)return last_action_=Action::Neutral;
        // Tor2's original Behavior advances this state/timer pair on SDK
        // callbacks. Repeated presentation observations cannot prove Wait twice.
        if(o.tornado[1].state==ready_tor_state_ && o.tornado[1].timer==ready_tor_timer_)
            return last_action_=Action::Neutral;
        phase_=Phase::Ready;
        if(!tornado_safe(o) || !cue(o))return last_action_=Action::Neutral;
        launch_=o.tick;launch_position_={o.player.x,o.player.z};phase_=Phase::Jump;
        return last_action_=Action::HoldB;
    }
};

// Post-completion QA is independent of the bird's legitimate actor lifetime.
// Its only outputs are normal input ownership and one real staging12 release.
using ReturnPath=std::array<Point,12>; // Actual parsed targets12 through23.
struct EastInput {
    Observation scene;
    bool scope=false;
    unsigned original_player=0;
    std::array<unsigned,3> original_tornado{};
    ReturnPath path{};
};
enum class EastPhase { Idle,Holding,Returning,Complete,Failed };
enum class EastFailure { None,Scope,Identity,Death,Timeout,Geometry,Clearance,Cursor,Surface,CrossTrack };
inline bool east_enabled(const char *flag,bool pillar_scope,bool complete,bool tail) {
    return exact_one(flag) && pillar_scope && complete && tail;
}
inline long double segment_distance2(Point p,Point a,Point b) {
    const long double dx=static_cast<long double>(b.x)-a.x;
    const long double dz=static_cast<long double>(b.z)-a.z;
    const long double px=static_cast<long double>(p.x)-a.x;
    const long double pz=static_cast<long double>(p.z)-a.z;
    const long double length=dx*dx+dz*dz;
    long double t=length>0?(px*dx+pz*dz)/length:0;
    if(t<0)t=0;
    if(t>1)t=1;
    const auto x=px-t*dx,z=pz-t*dz;
    return x*x+z*z;
}
inline bool valid_path(const ReturnPath &path) {
    for(unsigned i=0;i<path.size();++i) {
        if(path[i].x<(std::numeric_limits<int>::min)() || path[i].x>(std::numeric_limits<int>::max)() ||
           path[i].z<(std::numeric_limits<int>::min)() || path[i].z>(std::numeric_limits<int>::max)())return false;
        if(i && path[i].x==path[i-1].x && path[i].z==path[i-1].z)return false;
    }
    return true;
}
inline long double actor_path_distance2(const ReturnPath &path,Point actor) {
    long double result=(std::numeric_limits<long double>::max)();
    for(unsigned i=1;i<path.size();++i) {
        const auto d=segment_distance2(actor,path[i-1],path[i]);
        if(!std::isfinite(d))return -1;
        if(d<result)result=d;
    }
    return result;
}
inline long double east_clearance2(const ReturnPath &path,const std::array<Tornado,3> &tor) {
    long double result=(std::numeric_limits<long double>::max)();
    for(const auto &t:tor) {
        const auto current=actor_path_distance2(path,{t.x,t.z});
        const auto home=actor_path_distance2(path,{t.home_x,t.home_z});
        if(current<0 || home<0)return -1;
        if(current<result)result=current;
        if(home<result)result=home;
    }
    return result;
}
inline bool east_tornado_safe(const Tornado &t) {
    if(!t.uid || !t.geometry_valid || t.radius<0 || t.height<0)return false;
    const bool zero_shape=!t.sx && !t.sy && !t.sz && !t.radius && !t.height;
    const bool dormant=t.state==0 && !t.trigger && !t.chase && zero_shape;
    // Original State2 disables the cylinder before selecting State0. Behavior
    // clears timer/trigger, while chase survives until the next State0 callback.
    // Current AND possible home-reset positions still need full-path clearance.
    const bool cooldown_bridge=t.state==0 && t.timer==0 && (t.flags&1) && !t.trigger &&
        zero_shape && t.chase>=0 && t.chase<=900;
    return (t.state==2 && t.timer>60 && (t.flags&1)) || dormant || cooldown_bridge;
}
inline bool staging_wait(const Player &p) {
    return p.live && p.normal && p.control && p.grounded && p.static_floor &&
        p.floor_class==0 && p.surface==0 && p.sink==0 && p.normal_y>0xc9b &&
        p.wait && !p.spin && !p.captured && p.speed==0 && p.neutral_stick &&
        p.body_valid && p.body_height>0 && !(p.body_flags&0x20) && !(p.held&2) && !(p.pressed&2);
}
class EastExit {
    EastPhase phase_=EastPhase::Idle;
    EastFailure failure_=EastFailure::None;
    std::uint64_t reserved_=0,last_=~std::uint64_t(0),ready_tick_=0;
    unsigned player_=0,anchor_timer_=0,last_timer_=0,last_waypoint_=12;
    std::array<unsigned,3> tornado_{};
    ReturnPath path_{};
    bool ready_=false;
    Action last_action_=Action::Bypass;
    long double clearance2_=-1,error2_=0,max_error2_=0;
    Action fail(EastFailure f) {phase_=EastPhase::Failed;failure_=f;return last_action_=Action::Neutral;}
    bool identity(const EastInput &i) const {
        const auto &o=i.scene;
        if(!o.tor_identities || !player_ || o.player.uid!=player_ || !o.player.live || !o.player.normal ||
           i.original_player!=player_)return false;
        for(unsigned n=0;n<3;++n)if(!tornado_[n] || o.tornado[n].uid!=tornado_[n] ||
            i.original_tornado[n]!=tornado_[n])return false;
        return true;
    }
    bool circle(const Player &p) const {
        return segment_distance2({p.x,p.z},path_[0],path_[0])<=static_cast<long double>(45*unit)*(45*unit);
    }
public:
    EastPhase phase() const { return phase_; }
    EastFailure failure() const { return failure_; }
    bool active() const { return phase_!=EastPhase::Idle && phase_!=EastPhase::Complete; }
    bool reserved() const { return phase_!=EastPhase::Idle; }
    bool holding() const { return phase_==EastPhase::Holding; }
    std::uint64_t reserved_tick() const { return reserved_; }
    std::uint64_t ready_tick() const { return ready_?ready_tick_:0; }
    unsigned anchor_timer() const { return anchor_timer_; }
    unsigned last_timer() const { return last_timer_; }
    long double clearance2() const { return clearance2_; }
    long double error2() const { return error2_; }
    long double max_error2() const { return max_error2_; }
    Action reserve(const EastInput &i) {
        if(phase_!=EastPhase::Idle)return observe(i);
        if(!i.scope || i.scene.waypoint!=12)return Action::Bypass;
        if(!valid_path(i.path))return fail(EastFailure::Geometry);
        path_=i.path;
        if(!circle(i.scene.player))return Action::Bypass;
        reserved_=i.scene.tick;player_=i.original_player;tornado_=i.original_tornado;
        phase_=EastPhase::Holding;return observe(i);
    }
    Action observe(const EastInput &i) {
        if(phase_==EastPhase::Idle || phase_==EastPhase::Complete)return Action::Bypass;
        if(phase_==EastPhase::Failed)return Action::Neutral;
        const auto &o=i.scene;
        if(o.tick==last_)return last_action_;
        if(last_!=~std::uint64_t(0) && o.tick<last_)return fail(EastFailure::Scope);
        last_=o.tick;
        if(!i.scope)return fail(EastFailure::Scope);
        if(o.player.dead)return fail(EastFailure::Death);
        if(!identity(i))return fail(EastFailure::Identity);
        if(!valid_path(i.path))return fail(EastFailure::Geometry);
        for(unsigned n=0;n<path_.size();++n)if(path_[n].x!=i.path[n].x || path_[n].z!=i.path[n].z)
            return fail(EastFailure::Geometry);
        if(!o.player.body_valid || o.player.body_height<=0)return fail(EastFailure::Geometry);
        bool tor_safe=true;
        for(const auto &t:o.tornado) {
            if(!t.geometry_valid || t.radius<0 || t.height<0)return fail(EastFailure::Geometry);
            if(!east_tornado_safe(t))tor_safe=false;
        }
        clearance2_=east_clearance2(path_,o.tornado);
        if(!std::isfinite(clearance2_) || clearance2_<0)return fail(EastFailure::Geometry);
        const bool clear=clearance2_>static_cast<long double>(1750*unit)*(1750*unit);
        if(phase_==EastPhase::Holding) {
            if(o.waypoint!=12)return fail(EastFailure::Cursor);
            if(o.tick-reserved_>2000)return fail(EastFailure::Timeout);
            if(!circle(o.player)) {ready_=false;return last_action_=o.player.control?Action::Recover:Action::Neutral;}
            if(!staging_wait(o.player) || !tor_safe || !clear) {ready_=false;return last_action_=Action::Neutral;}
            if(!ready_ || o.player.state_timer>last_timer_) {
                ready_=true;ready_tick_=o.tick;anchor_timer_=o.player.state_timer;
            }
            last_timer_=o.player.state_timer;
            if(o.tick-ready_tick_<4 || anchor_timer_-last_timer_<2)return last_action_=Action::Neutral;
            phase_=EastPhase::Returning;last_waypoint_=13;last_action_=Action::Bypass;
            return Action::Advance; // Exactly once; repeated poll bypasses.
        }
        if(!tor_safe || !clear)return fail(EastFailure::Clearance);
        if(o.player.surface==8 || o.player.surface==9)return fail(EastFailure::Surface);
        if(o.waypoint<13 || o.waypoint>24 ||
           (o.waypoint!=last_waypoint_ && o.waypoint!=last_waypoint_+1))return fail(EastFailure::Cursor);
        const unsigned segment=o.waypoint==24?10:o.waypoint-13;
        error2_=segment_distance2({o.player.x,o.player.z},path_[segment],path_[segment+1]);
        if(!std::isfinite(error2_))return fail(EastFailure::Geometry);
        if(error2_>max_error2_)max_error2_=error2_;
        if(error2_>static_cast<long double>(50*unit)*(50*unit))return fail(EastFailure::CrossTrack);
        if(o.waypoint==24) {phase_=EastPhase::Complete;return last_action_=Action::Bypass;}
        last_waypoint_=o.waypoint;
        return last_action_=Action::Bypass;
    }
};
} // namespace pc_replay::klepto_pillar
