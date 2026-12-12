#include "hal/course_replay_clock.h"
#include <cstdio>
#include <limits>

#define CHECK(value) do {if(!(value)) {std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#value);return 1;}} while(0)
int main() {
    using pc_replay::original_klepto_entry_enabled;
    const char *config[]={"1","1","1","1","16","1"};
    const auto enabled=[&](){return original_klepto_entry_enabled(config[0],config[1],config[2],config[3],config[4],config[5]);};
    CHECK(enabled());
    for(unsigned i=0;i<6;++i) {
        const char *saved=config[i];config[i]=nullptr;CHECK(!enabled());
        config[i]="0";CHECK(!enabled());config[i]=saved;
    }
    config[1]="1 ";CHECK(!enabled());config[1]="1";
    config[4]="7";CHECK(!enabled());config[4]="016";CHECK(!enabled());config[4]="16";
    config[5]="2";CHECK(!enabled());config[5]="1";

    pc_replay::OriginalKleptoEntry entry;
    CHECK(entry.in_castle() && !entry.in_course());
    CHECK(!entry.handoff(true)); // A picker-only course cannot establish a basement visit.
    entry.observe_basement(false);CHECK(!entry.handoff(true));
    entry.observe_basement(true);CHECK(!entry.handoff(false));
    CHECK(entry.handoff(true) && entry.in_course() && !entry.in_castle());
    CHECK(!entry.handoff(true));
    CHECK(entry.leave_course() && !entry.in_course() && !entry.in_castle());
    entry.observe_basement(true);CHECK(!entry.handoff(true) && !entry.leave_course());

    pc_replay::CourseReplayClock clock;
    uint64_t tick=999;
    CHECK(!clock.sample(11404,tick) && tick==999); // No pulses during castle/menu travel.
    CHECK(!clock.bind(11404,0));
    CHECK(clock.bind(11404,2503));
    CHECK(clock.sample(11404,tick) && tick==2503);
    CHECK(clock.sample(11405,tick) && tick==2504); // Next input poll, no off-by-one jump.
    CHECK(!clock.sample(11403,tick));
    CHECK(!clock.bind(12000,2503)); // One anchor only.
    const uint64_t first_jump=11404+(4274-2503);
    const char *opening="4274:2,4278:2,4282:2,4286:2,4290:2,4294:2,4298:2,4302:2,4306:2,4310:2";
    CHECK(clock.sample(first_jump-1,tick) && pc_replay::scripted_buttons(tick,opening)==0);
    for(uint64_t poll=first_jump;poll<first_jump+41;++poll) {
        CHECK(clock.sample(poll,tick) && pc_replay::scripted_buttons(tick,opening)==2);
        CHECK(tick<5200); // Opening pulses survive the route's waypoint11 hold.
    }
    CHECK(clock.sample(first_jump+41,tick) && pc_replay::scripted_buttons(tick,opening)==0);
    CHECK(clock.sample(11404+(5199-2503),tick) && tick==5199);
    CHECK(clock.sample(11404+(5200-2503),tick) && tick==5200);
    clock.stop();CHECK(!clock.sample(first_jump,tick));
    CHECK(!clock.bind(20000,2503)); // Returning to basement must not restart the visit.

    pc_replay::CourseReplayClock overflow;
    CHECK(overflow.bind(0,(std::numeric_limits<uint64_t>::max)()-1));
    CHECK(!overflow.sample(2,tick));
    // Existing absolute schedule parser keeps its exact five-poll behavior.
    CHECK(pc_replay::scripted_buttons(449,"450:8,1250:1")==0);
    for(unsigned poll=450;poll<=454;++poll)CHECK(pc_replay::scripted_buttons(poll,"450:8,1250:1")==8);
    CHECK(pc_replay::scripted_buttons(455,"450:8,1250:1")==0);
    CHECK(pc_replay::scripted_buttons(1250,"450:8,1250:1")==1);
    CHECK(pc_replay::scripted_buttons(2503,opening)==0);
    CHECK(pc_replay::scripted_buttons(10,"10:1000,10:2")==2);
    CHECK(pc_replay::scripted_buttons(10,"10:zz,10:2")==2);
    std::puts("PASS original-entry config/provenance gate, single QA handoff, exact poll clock, opening pulses, resume boundaries and legacy schedules");
}
