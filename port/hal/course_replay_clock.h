#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace pc_replay {
inline bool original_klepto_entry_enabled(const char *automation,const char *original_menu,
    const char *entry,const char *lifecycle,const char *course,const char *mission) {
    const auto is=[](const char *value,const char *expected){return value && std::strcmp(value,expected)==0;};
    return is(automation,"1") && is(original_menu,"1") && is(entry,"1") &&
        is(lifecycle,"1") && is(course,"16") && is(mission,"1");
}

// Same parser used by the legacy absolute input schedules and the isolated
// first-course schedule: decimal poll : hexadecimal DS mask, five polls each.
inline uint16_t scripted_buttons(unsigned long long poll,const char *schedule,unsigned limit=0x0fff) {
    uint16_t result=0;
    while(schedule && *schedule) {
        char *time_end=nullptr,*mask_end=nullptr;
        const auto start=std::strtoull(schedule,&time_end,10);
        if(time_end!=schedule && *time_end==':') {
            const auto mask=std::strtoul(time_end+1,&mask_end,16);
            if(mask_end!=time_end+1 && (*mask_end==',' || !*mask_end) &&
               start!=0 && mask<=limit && poll>=start && poll-start<5)
                result|=static_cast<uint16_t>(mask);
        }
        const char *next=std::strchr(schedule,',');
        schedule=next?next+1:nullptr;
    }
    return result;
}

class CourseReplayClock {
    bool bound_=false,active_=false;
    uint64_t actual_=0,reference_=0;
public:
    bool bind(uint64_t actual,uint64_t reference) {
        if(bound_ || !reference)return false;
        bound_=active_=true;actual_=actual;reference_=reference;return true;
    }
    void stop() {active_=false;}
    bool sample(uint64_t actual,uint64_t &reference) const {
        if(!active_ || actual<actual_)return false;
        const auto elapsed=actual-actual_;
        if(elapsed>(std::numeric_limits<uint64_t>::max)()-reference_)return false;
        reference=reference_+elapsed;return true;
    }
};

// QA ownership only. The game itself owns every scene transition and reward.
class OriginalKleptoEntry {
    enum class Phase {Castle,Course,Finished};
    Phase phase_=Phase::Castle;
    bool basement_seen_=false;
public:
    bool in_castle() const {return phase_==Phase::Castle;}
    bool in_course() const {return phase_==Phase::Course;}
    void observe_basement(bool ready) {if(in_castle() && ready)basement_seen_=true;}
    bool handoff(bool ready) {
        if(!in_castle() || !basement_seen_ || !ready)return false;
        phase_=Phase::Course;return true;
    }
    bool leave_course() {
        if(!in_course())return false;
        phase_=Phase::Finished;return true;
    }
};
}
