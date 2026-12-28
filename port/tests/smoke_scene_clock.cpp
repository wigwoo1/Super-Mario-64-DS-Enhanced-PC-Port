// Exercise the original scene IRQ and main-thread wait together, not just
// host VBlank frequency. Stage delta=2 must produce 30 updates per second.
#include "ntr/rt.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <thread>
namespace IRQ { void VBlankHandler(); }
extern "C" {
volatile int data_0209d514=0;
int data_0208ee44=1,data_0209d500=0,data_0209d4fc=0;
unsigned char data_0209d4f0=1;
alignas(4) char data_023c0000[0x4000]={};
static unsigned wakes=0,timer_ticks=0,updates=0,presentations=0;
void OS_WakeupThread(int *queue) {if(queue==&data_0209d500)++wakes;}
void func_02019144() {++timer_ticks;}
void func_02019100() {}
void func_0201a4bc();
}
static void game() {
    ntr::rt_irq_set_handler(ntr::IRQ_VBLANK,IRQ::VBlankHandler);
    for(;;) {++updates;func_0201a4bc();}
}
static unsigned prepared,first_draws,current_fps;
static uint64_t last_tick;
static float last_phase;
static bool valid;
static bool pacing_fixture=false;
static unsigned recovered_early_draws=0, draws_after_stall=0;
// Opt-in observations distinguish a missed render deadline from an incorrect
// simulation cadence. Keep the timing requirements below unchanged.
static bool diagnostics=false;
static std::chrono::steady_clock::time_point prepare_started,first_prepare;
static double prepare_ms[121]{},first_draw_ms[121]{},tick_ms[121]{};
static unsigned phase_masks[121]{};
static void reset_observations() {
    for(unsigned i=0;i<121;++i) {
        prepare_ms[i]=first_draw_ms[i]=tick_ms[i]=0;
        phase_masks[i]=0;
    }
}
static void report_observations() {
    std::printf("scene-clock diagnostics fps=%u valid=%u prepared=%u first_draws=%u\n",
                current_fps,unsigned(valid),prepared,first_draws);
    for(unsigned tick=1;tick<=120;++tick)
        std::printf("clock-sample tick=%u prepare_ms=%.3f first_draw_ms=%.3f tick_ms=%.3f phases=%x\n",
                    tick,prepare_ms[tick],first_draw_ms[tick],tick_ms[tick],phase_masks[tick]);
}
static void prepare() {
    if(diagnostics) {
        prepare_started=std::chrono::steady_clock::now();
        if(ntr::rt_frame()==1)first_prepare=prepare_started;
    }
    valid = valid && ntr::rt_presentation_phase()==0;
    ++prepared;
    if(pacing_fixture) {
        const auto slot=ntr::rt_frame()%12;
        const auto delay=slot==5?5:slot==9?15:0;
        const auto deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(delay);
        while (std::chrono::steady_clock::now()<deadline) std::this_thread::yield();
    }
    if(diagnostics && ntr::rt_frame()<=120)
        prepare_ms[ntr::rt_frame()]=std::chrono::duration<double,std::milli>(
            std::chrono::steady_clock::now()-prepare_started).count();
}
static bool present(uint64_t) {
    ++presentations;
    const auto tick=ntr::rt_frame();
    const auto phase=ntr::rt_presentation_phase();
    if(diagnostics && tick<=120) {
        phase_masks[tick]|=1u<<unsigned(phase*4);
        if(phase==0) {
            const auto now=std::chrono::steady_clock::now();
            first_draw_ms[tick]=std::chrono::duration<double,std::milli>(now-prepare_started).count();
            tick_ms[tick]=std::chrono::duration<double,std::milli>(prepare_started-first_prepare).count();
        }
    }
    if(tick!=last_tick) {
        valid = valid && tick==last_tick+1 && phase==0;
        ++first_draws;
    } else {
        valid = valid && phase>last_phase && phase<1 &&
            (current_fps==240 || (current_fps==120 && phase==0.5f));
        if(pacing_fixture && tick%12==5 && phase==0.25f)++recovered_early_draws;
        if(pacing_fixture && tick%12==9)++draws_after_stall;
    }
    last_tick=tick;
    last_phase=phase;
    return true;
}
int main() {
    diagnostics=std::getenv("SM64DS_PC_TEST_CLOCK_DIAGNOSTICS")!=nullptr;
    // Initialize host input and the fiber before measuring simulation cadence.
    // Cold SDL/HID startup is outside the emulated scene clock.
    data_0208ee44=1;data_0209d514=0;
    prepared=first_draws=0;last_tick=0;last_phase=0;current_fps=60;valid=true;
    ntr::rt_set_target_fps(60);
    const auto warmup_frames=ntr::rt_run(game,present,1,prepare);
    if(warmup_frames!=1 || !valid || first_draws!=1) {
        std::printf("scene-clock host warmup failed: frames=%llu\n",warmup_frames);
        return 1;
    }
    bool passed=true;
    for(unsigned fps: {60u,120u,240u}) for(int interval: {1,2,3}) {
        data_0208ee44=interval;data_0209d514=0;
        wakes=timer_ticks=updates=presentations=0;
        prepared=first_draws=0;last_tick=0;last_phase=0;current_fps=fps;valid=true;
        reset_observations();
        ntr::rt_set_target_fps(fps);
        const auto start=std::chrono::steady_clock::now();
        const auto frames=ntr::rt_run(game,present,120,prepare);
        const double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
        std::printf("scene-clock fps=%u interval=%d: ticks=%llu updates=%u wakes=%u timers=%u seconds=%.3f presentations=%u\n",
            fps,interval,frames,updates,wakes,timer_ticks,seconds,presentations);
        const bool case_passed=valid && frames==120 && prepared==frames && first_draws==frames &&
           updates==120/interval && wakes==updates && timer_ticks==updates &&
           seconds>=1.90 && seconds<=2.30 && presentations>=fps*18/10 && presentations<=fps*23/10;
        if(diagnostics && fps==240)report_observations();
        if(!case_passed) {
            passed=false;
            if(!diagnostics)return 1;
        }
    }
    pacing_fixture=true;
    data_0208ee44=2;data_0209d514=0;
    wakes=timer_ticks=updates=presentations=0;
    prepared=first_draws=0;last_tick=0;last_phase=0;current_fps=240;valid=true;
    reset_observations();
    ntr::rt_set_target_fps(current_fps);
    const auto start=std::chrono::steady_clock::now();
    const auto frames=ntr::rt_run(game,present,120,prepare);
    const double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    std::printf("scene-clock with delayed first draw: ticks=%llu updates=%u seconds=%.3f recovered=%u draws_after_stall=%u\n",
        frames,updates,seconds,recovered_early_draws,draws_after_stall);
    if(diagnostics)report_observations();
    // Host scheduling may miss some 5 ms recovery opportunities. Require
    // observed recovery and prohibit stale draws after the 15 ms stall;
    // simulation cadence and elapsed-time bounds remain independently checked.
    if(!valid || frames!=120 || prepared!=frames || updates!=60 ||
       seconds<1.90 || seconds>2.30 || recovered_early_draws==0 || draws_after_stall!=0) return 1;
    return passed?0:1;
}
