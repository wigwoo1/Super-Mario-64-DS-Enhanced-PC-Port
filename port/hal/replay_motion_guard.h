#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// Diagnostic input only. Samples are in world units, every five game ticks.
class ReplayMotionGuard {
    struct Point { double x, y, z; };
    static constexpr unsigned short_window=25, long_window=121;
    Point points[long_window]{};
    unsigned count=0, next=0, level=0, waypoint=0, suspicious=0, confined=0;
    uint64_t last=0;
public:
    bool observe(uint64_t tick, unsigned current_level, unsigned current_waypoint,
                 double x, double y, double z, bool controlled) {
        if (!controlled || current_level!=level || current_waypoint!=waypoint ||
            (last && (tick<last || tick-last>15))) {
            count=next=suspicious=confined=0; last=0;
            level=current_level; waypoint=current_waypoint;
        }
        if (!controlled || (last && tick-last<5)) return false;
        last=tick;
        points[next]={x,y,z}; next=(next+1)%long_window;
        if(count<long_window)++count;
        if(count<short_window)return false;
        const unsigned short_start=(next+long_window-short_window)%long_window;
        double length=0;
        for(unsigned i=1;i<short_window;++i) {
            const auto &a=points[(short_start+i-1)%long_window], &b=points[(short_start+i)%long_window];
            length+=std::hypot(b.x-a.x,b.z-a.z);
        }
        const auto &a=points[short_start], &b=points[(next+long_window-1)%long_window];
        const bool loop=length>500 && std::hypot(b.x-a.x,b.z-a.z)<length*0.2;
        // A jump or a turn around an obstacle can briefly resemble an orbit.
        // Require another 100 ticks of the same pattern before stopping input.
        suspicious=loop ? suspicious+1 : 0;
        if(suspicious>=20)return true;
        if(count<long_window)return false;

        // Slower swims and turning retries can stay in a small area for many
        // seconds without completing a short lap. Require 600 ticks of
        // travel within a bounded three-dimensional region, followed by
        // another 150 ticks of the same pattern. Vertical climbing or diving
        // through a route should not count as a horizontal orbit.
        Point minimum=points[next], maximum=minimum;
        length=0;
        for(unsigned i=1;i<long_window;++i) {
            const auto &previous=points[(next+i-1)%long_window];
            const auto &current=points[(next+i)%long_window];
            length+=std::hypot(current.x-previous.x,current.z-previous.z);
            minimum={std::min(minimum.x,current.x),std::min(minimum.y,current.y),std::min(minimum.z,current.z)};
            maximum={std::max(maximum.x,current.x),std::max(maximum.y,current.y),std::max(maximum.z,current.z)};
        }
        const auto &start=points[next];
        const double extent=std::hypot(maximum.x-minimum.x,maximum.y-minimum.y,maximum.z-minimum.z);
        const double displacement=std::hypot(b.x-start.x,b.y-start.y,b.z-start.z);
        const bool confined_loop=length>600 && extent<650 && displacement<length*0.35;
        confined=confined_loop?confined+1:0;
        return confined>=30;
    }
};
