#pragma once

// Test-only stylus controller. The route is supplied by the local QA driver.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

namespace pc_snowball {
struct Point { double x, y; };
struct Sample { bool down; unsigned x, y; };

class Pilot {
    std::vector<Point> route;
    int pen_x=128, pen_y=96;
    bool down=false;

public:
    void reset() { pen_x=128; pen_y=96; down=false; }

    // Plan against the current generated course, including on Play Again.
    // This is QA input planning only. It never changes the game's tile map.
    bool plan(const uint16_t (&tiles)[16][0x2e0], int start, int goal) {
        route.clear(); reset();
        if (goal<0 || start<=goal || start>=0x2e0*16 || start%4 || goal%4)
            return false;
        auto solid=[](unsigned tile,int x,int y) {
            const int xf=x&15,yf=y&15,sum=xf+yf,diff=xf-yf;
            return tile==1 || ((tile==2 || tile==14) && !(xf&8)) ||
                (tile==3 && sum<24) || (tile==4 && sum<8) ||
                (tile==5 && diff<8) || (tile==6 && diff< -8) ||
                ((tile==7 || tile==15) && (xf&8)) ||
                (tile==8 && diff>=8) || (tile==9 && diff>=-8) ||
                (tile==10 && sum>=24) || (tile==11 && sum>=8);
        };
        std::vector<Point> offsets{{0,0}};
        constexpr double tau=6.283185307179586;
        for (int radius=2;radius<=24;radius+=2)
            for (int i=0;i<32;++i)
                offsets.push_back({radius*std::cos(i*tau/32),radius*std::sin(i*tau/32)});
        // Cache clearance checks on the same four-pixel grid used by the route.
        std::vector<int8_t> clearance((start/4+1)*64,-1);
        auto safe=[&](int x,int y) {
            if (x<0 || x>=256 || y<goal || y>start || x%4 || y%4) return false;
            int8_t &cached=clearance[(y/4)*64+x/4];
            if (cached>=0) return cached!=0;
            cached=0;
            for (const Point p:offsets) {
                const int px=int(x+p.x),py=int(y+p.y);
                if (px<0 || px>=256 || py<0 || py>=0x2e0*16 ||
                    solid(tiles[px/16][py/16],px,py)) return false;
            }
            for (int row=std::max(0,(y-32)/16);row<=std::min(0x2df,(y+32)/16);++row)
                for (int lane=std::max(0,(x-40)/16);lane<=std::min(15,(x+40)/16);++lane)
                    if (tiles[lane][row]==12) {
                        const double dx=(x-(lane*16+8))/40.0,dy=(y-(row*16+8))/32.0;
                        if (dx*dx+dy*dy<=1) return false;
                    }
            cached=1; return true;
        };
        if (!safe(128,start)) return false;
        const double infinity=std::numeric_limits<double>::infinity();
        std::vector<std::vector<int>> parents;
        std::vector<double> cost(64,infinity); cost[32]=0;
        int y=start;
        while (y>goal) {
            const int next_y=std::max(goal,y-32),dy=y-next_y;
            std::vector<double> next(64,infinity);
            std::vector<int> parent(64,-1);
            for (int lane=0;lane<64;++lane) if (std::isfinite(cost[lane]))
                for (int delta=-1;delta<=1;++delta) {
                    const int dest=lane+delta,x=lane*4,nx=dest*4;
                    if (dest<0 || dest>=64 || !safe(nx,next_y)) continue;
                    bool clear=true;
                    for (int t=4;t<dy;t+=4) {
                        const int ix=int(std::lround((x+(nx-x)*double(t)/dy)/4))*4;
                        if (!safe(ix,y-t)) {clear=false;break;}
                    }
                    if (!clear) continue;
                    const double candidate=cost[lane]+std::hypot(double(nx-x),double(dy));
                    if (candidate<next[dest]) {next[dest]=candidate;parent[dest]=lane;}
                }
            parents.push_back(std::move(parent)); cost=std::move(next); y=next_y;
        }
        int lane=-1;
        for (int i=0;i<64;++i)
            if (std::isfinite(cost[i]) && (lane<0 || cost[i]<cost[lane])) lane=i;
        if (lane<0) return false;
        y=goal;
        route.push_back({double(lane*4),double(y)});
        for (size_t i=parents.size();i>0;--i) {
            lane=parents[i-1][lane];
            if (lane<0) {route.clear();return false;}
            y=std::min(start,y+((i==parents.size() && (start-goal)%32) ?
                (start-goal)%32 : 32));
            route.push_back({double(lane*4),double(y)});
        }
        std::reverse(route.begin(),route.end());
        return route.size()>1;
    }

    bool load(const char *path) {
        if (!path || !*path) return false;
        std::FILE *file=std::fopen(path,"r");
        if (!file) return false;
        std::vector<Point> points;
        char line[128];
        while (std::fgets(line,sizeof(line),file)) {
            double x,y;
            if (std::sscanf(line,"%lf,%lf",&x,&y)==2) points.push_back({x,y});
        }
        std::fclose(file);
        if (points.size()<2) return false;
        for (size_t i=1;i<points.size();++i)
            if (points[i].y>=points[i-1].y) return false;
        route=std::move(points);
        return true;
    }

    Sample update(double x,double y,double vx,double vy) {
        if (route.empty()) return {false,128,96};
        // Look ahead along the descending course coordinates.
        const double look_y=y-40;
        double target_x=route.back().x;
        if (look_y>=route.front().y) target_x=route.front().x;
        else for (size_t i=1;i<route.size();++i) {
            if (look_y>=route[i].y) {
                const Point a=route[i-1],b=route[i];
                const double t=(a.y-look_y)/(a.y-b.y);
                target_x=a.x+(b.x-a.x)*t;
                break;
            }
        }
        if (!down) {
            pen_x=128; pen_y=96; down=true;
            return {true,128,96};
        }
        // Invert the original velocity-aligned 1x/4x touch acceleration.
        const double desired_x=std::clamp((target_x-x)*0.09,-3.0,3.0);
        const double desired_y=-6.0;
        const double ax=(desired_x-vx)*0.16, ay=(desired_y-vy)*0.16;
        const double speed=std::hypot(vx,vy);
        const double c=speed>0.01?vx/speed:1.0, s=speed>0.01?vy/speed:0.0;
        const double along=c*ax+s*ay;
        const double across=(-s*ax+c*ay)*0.25;
        double dx=(c*along-s*across)*296, dy=(s*along+c*across)*296;
        const double length=std::hypot(dx,dy);
        if (length>60) { dx*=60/length; dy*=60/length; }
        const int nx=pen_x+int(std::lround(dx)), ny=pen_y+int(std::lround(dy));
        // Lift and recenter before the screen edge; a new stroke has no impulse.
        if (nx<4 || nx>251 || ny<4 || ny>187) {
            down=false;
            return {false,unsigned(pen_x),unsigned(pen_y)};
        }
        pen_x=nx; pen_y=ny;
        return {true,unsigned(pen_x),unsigned(pen_y)};
    }
};
}
