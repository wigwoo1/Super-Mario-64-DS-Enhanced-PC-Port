#include "../hal/snowball_replay_pilot.h"
#include <cstdio>

int main() {
    const char *path="smoke_snowball_pilot_route.csv";
    std::FILE *file=std::fopen(path,"w");
    if (!file) return 1;
    std::fputs("# test route\n128,200\n140,160\n148,120\n",file);
    std::fclose(file);
    pc_snowball::Pilot pilot;
    const bool loaded=pilot.load(path);
    std::remove(path);
    if (!loaded) return 2;
    auto first=pilot.update(128,200,0,0);
    if (!first.down || first.x!=128 || first.y!=96) return 3;
    auto next=pilot.update(128,200,0,0);
    if (!next.down || next.y>=first.y) return 4;
    bool lifted=false;
    for (int i=0;i<100;++i) {
        auto sample=pilot.update(128,200,0,0);
        if (sample.x>255 || sample.y>191) return 5;
        if (!sample.down) { lifted=true; break; }
    }
    if (!lifted) return 6;
    auto recentered=pilot.update(128,200,0,0);
    if (!recentered.down || recentered.x!=128 || recentered.y!=96) return 7;
    pilot.reset();
    auto restarted=pilot.update(128,200,0,0);
    if (!restarted.down || restarted.x!=128 || restarted.y!=96) return 8;
    uint16_t tiles[16][0x2e0]{};
    if (!pilot.plan(tiles,200,40)) return 9;
    for (unsigned lane=0;lane<16;++lane) tiles[lane][7]=1;
    if (pilot.plan(tiles,200,40)) return 10;
    return 0;
}
