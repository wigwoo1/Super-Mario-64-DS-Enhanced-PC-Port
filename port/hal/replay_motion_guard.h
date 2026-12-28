#pragma once
#include <cmath>
#include <cstdint>

// Diagnostic input only. Samples are in world units, every five game ticks.
class ReplayMotionGuard {
    struct Point { double x, z; };
    Point points[25]{};
    unsigned count=0, next=0, level=0, waypoint=0, suspicious=0;
    uint64_t last=0;
public:
    bool observe(uint64_t tick, unsigned current_level, unsigned current_waypoint,
                 double x, double z, bool controlled) {
        if (!controlled || current_level!=level || current_waypoint!=waypoint ||
            (last && (tick<last || tick-last>15))) {
            count=next=suspicious=0; last=0;
            level=current_level; waypoint=current_waypoint;
        }
        if (!controlled || (last && tick-last<5)) return false;
        last=tick;
        points[next]={x,z}; next=(next+1)%25;
        if(count<25)++count;
        if(count<25)return false;
        double length=0;
        for(unsigned i=1;i<25;++i) {
            const auto &a=points[(next+i-1)%25], &b=points[(next+i)%25];
            length+=std::hypot(b.x-a.x,b.z-a.z);
        }
        const auto &a=points[next], &b=points[(next+24)%25];
        const bool loop=length>500 && std::hypot(b.x-a.x,b.z-a.z)<length*0.2;
        // A jump or a turn around an obstacle can briefly resemble an orbit.
        // Require another 100 ticks of the same pattern before stopping input.
        suspicious=loop ? suspicious+1 : 0;
        return suspicious>=20;
    }
};
