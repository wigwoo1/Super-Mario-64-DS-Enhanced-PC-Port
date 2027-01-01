#include "ntr/input.h"
#include "ntr/video.h"
#include "ntr/controller_bindings.h"
#include "ntr/sdl_gamepad.h"
#include "ntr/mmio.h"
#include "../hal/course_replay_clock.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#if defined(_WIN32)
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <Xinput.h>
#endif

namespace ntr {
namespace {

InputState g_state;
uint16_t g_keyinput = 0x0FFF;
uint16_t g_menu_keys = 0;
std::array<bool,256> g_raw_keys{};
bool g_touch = false;
uint16_t g_touch_x = 0, g_touch_y = 0;
unsigned long long g_input_poll_count = 0;
uint64_t g_test_button_schedule_shift = 0;
pc_replay::CourseReplayClock g_test_course_clock;
bool g_auto_confirm_logged = false;
bool g_menu_navigation = true;
bool g_camera_zoom_pending = false;
bool g_camera_mode_pending = false;
bool g_test_controls=false;uint16_t g_test_buttons=0;int16_t g_test_x=0,g_test_y=0;
bool g_test_pointer_pending=false,g_test_pointer_down=false;
uint16_t g_test_pointer_x=0,g_test_pointer_y=0;
bool g_test_touch_hold=false,g_test_touch_down=false;
uint16_t g_test_touch_x=0,g_test_touch_y=0;

using pc_replay::scripted_buttons;
bool original_klepto_entry_enabled() {
    return pc_replay::original_klepto_entry_enabled(std::getenv("SM64DS_PC_AUTOMATION_ONLY"),
        std::getenv("SM64DS_PC_ORIGINAL_MENU"),std::getenv("SM64DS_PC_TEST_KLEPTO_ORIGINAL_ENTRY"),
        std::getenv("SM64DS_PC_TEST_LAVA_BRIDGE_LIFECYCLE"),std::getenv("SM64DS_PC_TEST_LAVA_COURSE_LEVEL"),
        std::getenv("SM64DS_PC_TEST_LIFECYCLE_MISSION"));
}

#if defined(_WIN32)
using XInputGetStateFn = DWORD(WINAPI *)(DWORD, XINPUT_STATE *);
HMODULE g_xinput = nullptr;
XInputGetStateFn g_xinput_get_state = nullptr;

void load_xinput() {
    if (g_xinput_get_state) return;
    const char *dlls[] = {"xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll"};
    for (const char *dll : dlls) {
        // XInput is a Windows component. Do not search the game directory
        // or current working directory for a DLL with the same name.
        g_xinput = LoadLibraryExA(dll, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (g_xinput) {
            g_xinput_get_state = reinterpret_cast<XInputGetStateFn>(
                GetProcAddress(g_xinput, "XInputGetState"));
            if (g_xinput_get_state) break;
            FreeLibrary(g_xinput);
            g_xinput = nullptr;
        }
    }
}

bool key_down(int key) { return (GetAsyncKeyState(key) & 0x8000) != 0; }

void write_touch_latch(bool pressed, uint16_t x, uint16_t y) {
    // ARM9 touch callback reads a 32-bit packed sample from DTCM 0x027FFFAA:
    // 12-bit raw X, 12-bit raw Y, pen-valid, and pressure state.
    const uint32_t raw_x = std::min<uint32_t>(4095, x * 4095u / 255u);
    const uint32_t raw_y = std::min<uint32_t>(4095, y * 4095u / 191u);
    const uint32_t packed = raw_x | (raw_y << 12) |
        (pressed ? (1u << 24) : 0u);
    io_write(0x027FFFAAu, static_cast<uint16_t>(packed), 2);
    io_write(0x027FFFACu, static_cast<uint16_t>(packed >> 16), 2);
}

void apply_test_touch_schedule(const char *tap) {
    while (tap && *tap) {
        char *time_end=nullptr,*x_end=nullptr,*y_end=nullptr;
        const auto start=std::strtoull(tap,&time_end,10);
        if(time_end!=tap && *time_end==':') {
            const auto x=std::strtoul(time_end+1,&x_end,10);
            if(x_end!=time_end+1 && *x_end==':') {
                const auto y=std::strtoul(x_end+1,&y_end,10);
                if(y_end!=x_end+1 && (!*y_end || *y_end==',') && start &&
                  x<=255 && y<=191 && g_input_poll_count>=start && g_input_poll_count-start<5) {
                    if(g_input_poll_count==start && std::getenv("SM64DS_PC_TEST_TOUCH_TRACE"))
                        std::fprintf(stderr,"[native test touch] poll=%llu x=%lu y=%lu\n",
                            static_cast<unsigned long long>(g_input_poll_count),x,y);
                    input_set_touch(true,static_cast<uint16_t>(x),static_cast<uint16_t>(y));
                }
            }
        }
        const char *next=std::strchr(tap,',');tap=next?next+1:nullptr;
    }
}

#endif

}  // namespace

void input_poll() {
#if defined(_WIN32)
    ++g_input_poll_count;
    load_xinput();
    XINPUT_STATE pad{};
    bool xbox=false;
    if(g_xinput_get_state)for(DWORD index=0;index<4 && !xbox;++index)
        xbox=g_xinput_get_state(index,&pad)==ERROR_SUCCESS;
    if (sdl_gamepad_poll(g_state)) {
        // SDL supplies the same normalized state, including native Nintendo
        // HID over Bluetooth. Keep one active pad so translated devices cannot
        // generate duplicate buttons through both SDL and XInput.
    } else if (xbox) {
        g_state.buttons = pad.Gamepad.wButtons;
        g_state.left_x = pad.Gamepad.sThumbLX;
        g_state.left_y = pad.Gamepad.sThumbLY;
        g_state.right_x = pad.Gamepad.sThumbRX;
        g_state.right_y = pad.Gamepad.sThumbRY;
        g_state.left_trigger = pad.Gamepad.bLeftTrigger;
        g_state.right_trigger = pad.Gamepad.bRightTrigger;
    } else {
        g_state.buttons = 0;
        g_state.left_x = g_state.left_y = 0;
        g_state.right_x = g_state.right_y = 0;
        g_state.left_trigger = g_state.right_trigger = 0;
    }

    // Keep the left stick exclusively on the game's virtual joystick path.
    // The Circle Pad patch injects its magnitude and angle into that record;
    // mapping it to D-pad bits as well would mix digital movement with the
    // continuous direction and speed. Keyboard and physical D-pad remain
    // digital controls.
    uint16_t pressed = 0;
    for(unsigned key=0;key<256;++key)g_raw_keys[key]=key_down(key);
    // Optional host-side automation for unattended startup/gameplay tracing.
    // These variables are unset during normal play and do not alter the UI.
    const char *automation_only = std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if (automation_only && automation_only[0] == '1') {
        // Desktop typing, a connected pad, and mouse clicks must not change
        // the route taken by a scripted replay. Synthetic inputs below remain.
        g_state = {};
        g_raw_keys.fill(false);
        pressed = 0;
        g_touch = false;
        g_touch_x = g_touch_y = 0;
        write_touch_latch(false, 0, 0);
        g_state.buttons=scripted_buttons(g_input_poll_count,std::getenv("SM64DS_PC_TEST_PAD_BUTTONS"),0xffff);
        if(g_test_pointer_pending){
            input_set_touch(g_test_pointer_down,g_test_pointer_x,g_test_pointer_y);
            g_test_pointer_pending=false;
        }
        if(g_test_touch_hold)
            input_set_touch(g_test_touch_down,g_test_touch_x,g_test_touch_y);

    }
    // Replay taps use the same hardware latch as mouse input. Restrict this
    // test interface to isolated automation; each valid tap lasts five polls.
    if (automation_only && automation_only[0]=='1') {
        apply_test_touch_schedule(std::getenv("SM64DS_PC_TEST_TOUCH"));
        // An isolated replay can schedule its next input after observing the
        // current game state, without restarting the executable. The file is
        // replaced by the QA driver and contains the same comma-separated taps.
        const char *live_path=std::getenv("SM64DS_PC_TEST_TOUCH_FILE");
        if (live_path && *live_path) {
            if (FILE *file=std::fopen(live_path,"rb")) {
                char schedule[512]{};
                const size_t count=std::fread(schedule,1,sizeof(schedule)-1,file);
                const bool complete=count<sizeof(schedule)-1 && !std::ferror(file);
                std::fclose(file);
                if (complete) apply_test_touch_schedule(schedule);
            }
        }
    }
    const char *when = std::getenv("SM64DS_PC_AUTOCONFIRM_POLL");
    if (when) {
        char *end = nullptr;
        const unsigned long long target = std::strtoull(when, &end, 10);
        const char *repeat_text = std::getenv("SM64DS_PC_AUTOCONFIRM_REPEAT");
        char *repeat_end = nullptr;
        const unsigned long long repeat = repeat_text
            ? std::strtoull(repeat_text, &repeat_end, 10) : 0;
        const unsigned long long elapsed = g_input_poll_count >= target
            ? g_input_poll_count - target : ~0ull;
        const bool valid_repeat = repeat_text && repeat_end != repeat_text && repeat >= 5;
        if (end != when && target != 0 && elapsed != ~0ull &&
            (valid_repeat ? elapsed % repeat < 5 : elapsed < 5)) {
            pressed |= 1u << 0;  // A / confirm
            const char *trace = std::getenv("SM64DS_PC_TRACE");
            if (!g_auto_confirm_logged && trace && trace[0] && trace[0] != '0') {
                std::fprintf(stderr, "[sm64ds] input automation: A held on polls %llu-%llu\n",
                    target, target + 4);
                std::fflush(stderr);
                g_auto_confirm_logged = true;
            }
        }
    }
    const char *down_when = std::getenv("SM64DS_PC_AUTODOWN_POLL");
    if (down_when) {
        char *down_end = nullptr;
        const unsigned long long target = std::strtoull(down_when, &down_end, 10);
        const unsigned long long elapsed = g_input_poll_count >= target
            ? g_input_poll_count - target : ~0ull;
        if (down_end != down_when && target != 0 && elapsed < 5) {
            pressed |= 1u << 7;  // D-pad down
            const char *trace = std::getenv("SM64DS_PC_TRACE");
            if (elapsed == 0 && trace && trace[0] && trace[0] != '0') {
                std::fprintf(stderr, "[sm64ds] input automation: Down held on polls %llu-%llu\n",
                    target, target + 4);
                std::fflush(stderr);
            }
        }
    }
    const char *test_x = std::getenv("SM64DS_PC_TEST_STICK_X");
    const char *test_y = std::getenv("SM64DS_PC_TEST_STICK_Y");
    const char *stick_start_text = std::getenv("SM64DS_PC_TEST_STICK_START_POLL");
    const char *stick_end_text = std::getenv("SM64DS_PC_TEST_STICK_END_POLL");
    const unsigned long long stick_start = stick_start_text
        ? std::strtoull(stick_start_text, nullptr, 10) : 0;
    const unsigned long long stick_end = stick_end_text
        ? std::strtoull(stick_end_text, nullptr, 10) : ~0ull;
    if ((test_x || test_y) && g_input_poll_count >= stick_start &&
        g_input_poll_count < stick_end) {
        char *end_x = nullptr, *end_y = nullptr;
        long x = test_x ? std::strtol(test_x, &end_x, 10) : 0;
        long y = test_y ? std::strtol(test_y, &end_y, 10) : 0;
        if ((!test_x || end_x != test_x) && (!test_y || end_y != test_y)) {
            x = std::max(-32768L, std::min(32767L, x));
            y = std::max(-32768L, std::min(32767L, y));
            g_state.left_x = static_cast<int16_t>(x);
            g_state.left_y = static_cast<int16_t>(y);
        }
    }
    // Optional multi-segment real-stick replay, restricted to isolated tests.
    // Decimal start:end:x:y records; last matching segment wins.
    if (automation_only && automation_only[0]=='1') {
        const char *segment=nullptr;
        // Free-camera QA only: decimal start:end:x:y records for the right
        // stick, isolated behind the same automation opt-in as route replay.
        segment=std::getenv("SM64DS_PC_TEST_RIGHT_STICK_SCHEDULE");
        while(segment && *segment) {
            unsigned long long begin=0,end=0;long x=0,y=0;int consumed=0;
            if(std::sscanf(segment,"%llu:%llu:%ld:%ld%n",&begin,&end,&x,&y,&consumed)==4 &&
               consumed>0 && (!segment[consumed] || segment[consumed]==',') &&
               begin>0 && end>begin && x>=-32768 && x<=32767 && y>=-32768 && y<=32767 &&
               g_input_poll_count>=begin && g_input_poll_count<end) {
                g_state.right_x=static_cast<int16_t>(x);
                g_state.right_y=static_cast<int16_t>(y);
            }
            const char *next=std::strchr(segment,',');segment=next?next+1:nullptr;
        }
        segment=std::getenv("SM64DS_PC_TEST_TRIGGER_SCHEDULE");
        while(segment && *segment) {
            unsigned long long begin=0,end=0;
            unsigned left=0,right=0;
            int consumed=0;
            if(std::sscanf(segment,"%llu:%llu:%u:%u%n",&begin,&end,&left,&right,&consumed)==4 &&
               (!segment[consumed] || segment[consumed]==',') && left<=255 && right<=255 &&
               g_input_poll_count>=begin && g_input_poll_count<end) {
                g_state.left_trigger=static_cast<uint8_t>(left);
                g_state.right_trigger=static_cast<uint8_t>(right);
            }
            const char *next=std::strchr(segment,',');segment=next?next+1:nullptr;
        }
    }
    pressed |= scripted_buttons(g_input_poll_count, std::getenv("SM64DS_PC_TEST_BUTTONS"));
    if (automation_only && std::strcmp(automation_only, "1")==0 && g_test_button_schedule_shift &&
        g_input_poll_count>=g_test_button_schedule_shift) {
        pressed |= scripted_buttons(g_input_poll_count-g_test_button_schedule_shift,
                                    std::getenv("SM64DS_PC_TEST_BUTTONS"));
    }
    const char *bot_controls=std::getenv("SM64DS_PC_TEST_BOSS_BOT");
    uint64_t course_poll=0;
    if(original_klepto_entry_enabled() && g_test_course_clock.sample(g_input_poll_count,course_poll))
        pressed|=scripted_buttons(course_poll,std::getenv("SM64DS_PC_TEST_KLEPTO_COURSE_BUTTONS"));
    const char *route_controls=std::getenv("SM64DS_PC_TEST_COURSE_ROUTE");
    const char *star_controls=std::getenv("SM64DS_PC_TEST_POWER_STAR");
    if(g_test_controls && automation_only && std::strcmp(automation_only,"1")==0 &&
       ((bot_controls && std::strcmp(bot_controls,"1")==0) || (route_controls && *route_controls) ||
        (star_controls && std::strcmp(star_controls,"1")==0))) {
        pressed |= g_test_buttons;g_state.left_x=g_test_x;g_state.left_y=g_test_y;
    }
    // Explicit timed stick segments must win over route-controller input so
    // replays can hand control back to the game between scripted movements.
    if (automation_only && automation_only[0]=='1') {
        const char *cycle=std::getenv("SM64DS_PC_TEST_SCUTTLEBUG_YOSHI_CYCLE");
        const auto schedule_poll=cycle && std::strcmp(cycle,"1")==0 &&
            g_test_button_schedule_shift && g_input_poll_count>=g_test_button_schedule_shift
            ? g_input_poll_count-g_test_button_schedule_shift : g_input_poll_count;
        const char *segment=std::getenv("SM64DS_PC_TEST_STICK_SCHEDULE");
        while(segment && *segment) {
            unsigned long long begin=0,end=0;
            long x=0,y=0;int consumed=0;
            if(std::sscanf(segment,"%llu:%llu:%ld:%ld%n",&begin,&end,&x,&y,&consumed)==4 &&
               consumed>0 && (!segment[consumed] || segment[consumed]==',') &&
               begin>0 && end>begin && x>=-32768 && x<=32767 && y>=-32768 && y<=32767 &&
               schedule_poll>=begin && schedule_poll<end) {
                g_state.left_x=static_cast<int16_t>(x);
                g_state.left_y=static_cast<int16_t>(y);
            }
            const char *next=std::strchr(segment,',');segment=next?next+1:nullptr;
        }
    }
    if(automation_only && automation_only[0]=='1') {
        const unsigned key=scripted_buttons(g_input_poll_count,std::getenv("SM64DS_PC_TEST_HOST_KEYS"),255);
        if(key)g_raw_keys[key]=true;
    }
    const auto settings=video_get_settings();
    const auto &bindings=settings.bindings;
    const uint32_t raw_pad=pad_with_triggers(g_state.buttons,g_state.left_trigger,g_state.right_trigger);
    static bool previous_zoom=false,previous_camera_mode=false;
    bool zoom_down=binding_down(bindings,12,g_raw_keys,raw_pad);
    bool mode_down=binding_down(bindings,13,g_raw_keys,raw_pad);
    if(automation_only && automation_only[0]=='1')
        zoom_down=zoom_down || scripted_buttons(g_input_poll_count,std::getenv("SM64DS_PC_TEST_CAMERA_ZOOM"))!=0;
    if(automation_only && automation_only[0]=='1')
        mode_down=mode_down || scripted_buttons(g_input_poll_count,std::getenv("SM64DS_PC_TEST_CAMERA_MODE"))!=0;
    g_state.camera_zoom_pressed=zoom_down && !previous_zoom;
    g_state.camera_mode_pressed=mode_down && !previous_camera_mode;
    if(g_menu_navigation) { g_camera_zoom_pending=false; g_camera_mode_pending=false; }
    else {
        if(g_state.camera_zoom_pressed) g_camera_zoom_pending=true;
        if(g_state.camera_mode_pressed) g_camera_mode_pending=true;
    }
    previous_zoom=zoom_down;
    previous_camera_mode=mode_down;
    // Menus may ask for input on the first tick of a gameplay/menu change,
    // before the graphics callback updates g_menu_navigation. Keep their
    // A-confirm/B-back view independent of the gameplay jump/attack swap.
    g_menu_keys=static_cast<uint16_t>(pressed | mapped_buttons(ui_bindings(),g_raw_keys,raw_pad));
    pressed |= mapped_buttons(g_menu_navigation?ui_bindings():bindings,g_raw_keys,raw_pad);
    g_state.camera_turn=0;
    g_state.camera_preset_turn=0;
    if(!g_menu_navigation && !video_pause_screen()) {
        if(settings.camera_mode==1) {
            const auto strength=[&](unsigned binding){
                return camera_turn_strength(bindings,binding,g_raw_keys,g_state.buttons,
                                            g_state.left_trigger,g_state.right_trigger);
            };
            g_state.camera_turn=strength(camera_turn_right_binding)-strength(camera_turn_left_binding);
        } else {
            const int deadzone=std::clamp<int>(settings.right_stick_deadzone,0,50)*32767/100;
            g_state.camera_preset_turn=camera_preset_buttons(
                g_state.right_x < -deadzone || binding_down(bindings,camera_turn_left_binding,g_raw_keys,raw_pad),
                g_state.right_x > deadzone || binding_down(bindings,camera_turn_right_binding,g_raw_keys,raw_pad));
        }
    }
    g_keyinput = static_cast<uint16_t>((~pressed) & 0x0FFFu);

    g_state.touch = g_touch;
    g_state.touch_x = g_touch_x;
    g_state.touch_y = g_touch_y;
    if(const char *path=std::getenv("SM64DS_PC_INPUT_TRACE")) {
        static FILE *trace=nullptr;
        static InputState previous{};
        static bool previous_menu=false;
        if(!trace && *path){trace=std::fopen(path,"w");if(trace)std::fputs("poll,menu,pad,game_keys,ui_keys,left_x,left_y,right_x,right_y,zoom_edge,mode_edge,touch,lt,rt,camera_turn,camera_preset_turn\n",trace);}
        if(trace && (g_state.buttons!=previous.buttons || g_state.left_x!=previous.left_x ||
            g_state.left_y!=previous.left_y || g_state.right_x!=previous.right_x ||
            g_state.right_y!=previous.right_y || g_state.left_trigger!=previous.left_trigger ||
            g_state.right_trigger!=previous.right_trigger || g_state.camera_turn!=previous.camera_turn ||
            g_state.camera_preset_turn!=previous.camera_preset_turn ||
            g_menu_navigation!=previous_menu ||
            g_input_poll_count%60==0)) {
            std::fprintf(trace,"%llu,%u,%u,%u,%u,%d,%d,%d,%d,%u,%u,%u,%u,%u,%.5f,%u\n",g_input_poll_count,
                unsigned(g_menu_navigation),unsigned(g_state.buttons),unsigned(pressed),unsigned(g_menu_keys),
                int(g_state.left_x),int(g_state.left_y),int(g_state.right_x),int(g_state.right_y),
                unsigned(g_state.camera_zoom_pressed),unsigned(g_state.camera_mode_pressed),unsigned(g_touch),
                unsigned(g_state.left_trigger),unsigned(g_state.right_trigger),g_state.camera_turn,
                unsigned(g_state.camera_preset_turn));
            std::fflush(trace);
        }
        previous=g_state;previous_menu=g_menu_navigation;
    }
#endif
}

void input_test_button_schedule_shift(uint64_t polls) {
    g_test_button_schedule_shift=polls;
}

bool input_test_course_clock_start(uint64_t reference_poll,uint64_t &actual_poll) {
    if(!original_klepto_entry_enabled() || !g_test_course_clock.bind(g_input_poll_count,reference_poll))return false;
    actual_poll=g_input_poll_count;return true;
}
void input_test_course_clock_stop() {g_test_course_clock.stop();}
bool input_test_course_clock_tick(uint64_t &reference_poll) {
    return original_klepto_entry_enabled() && g_test_course_clock.sample(g_input_poll_count,reference_poll);
}

void input_test_controls(bool enabled,uint16_t buttons,int16_t x,int16_t y) {
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    const char *boss_bot=std::getenv("SM64DS_PC_TEST_BOSS_BOT");
    const char *course_route=std::getenv("SM64DS_PC_TEST_COURSE_ROUTE");
    const char *power_star=std::getenv("SM64DS_PC_TEST_POWER_STAR");
    g_test_controls=enabled && automation && std::strcmp(automation,"1")==0 &&
        ((boss_bot && std::strcmp(boss_bot,"1")==0) || (course_route && *course_route) ||
         (power_star && std::strcmp(power_star,"1")==0));
    g_test_buttons=buttons&0xfff;g_test_x=x;g_test_y=y;
}
InputState input_state() { return g_state; }
uint32_t input_binding_candidate(bool pad) {
    if(pad) {
        const uint32_t value=pad_with_triggers(g_state.buttons,g_state.left_trigger,g_state.right_trigger);
        return value && (value&(value-1))?0xffffffffu:value;
    }
    unsigned result=0;
    for(unsigned key=8;key<255;++key)if(valid_key_binding(key) && g_raw_keys[key]) {
        if(result)return 0xffffffffu;
        result=key;
    }
    return result;
}
bool input_binding_cancel() {return g_raw_keys[27] || (g_state.buttons&0x20)!=0;}

bool input_take_camera_zoom() {
    const bool pending=g_camera_zoom_pending;
    g_camera_zoom_pending=false;
    return pending;
}
bool input_take_camera_mode() {
    const bool pending=g_camera_mode_pending;
    g_camera_mode_pending=false;
    return pending;
}

void input_test_pointer(bool pressed,uint16_t x,uint16_t y) {
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!automation || std::strcmp(automation,"1"))return;
    g_test_pointer_pending=true;g_test_pointer_down=pressed;
    g_test_pointer_x=x;g_test_pointer_y=y;
}
void input_test_touch_hold(bool enabled,bool pressed,uint16_t x,uint16_t y) {
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!automation || std::strcmp(automation,"1"))return;
    g_test_touch_hold=enabled;
    g_test_touch_down=pressed;
    g_test_touch_x=x;
    g_test_touch_y=y;
}
void input_set_touch(bool pressed, uint16_t x, uint16_t y) {
    g_touch = pressed;
    g_touch_x = std::min<uint16_t>(x, 255);
    g_touch_y = std::min<uint16_t>(y, 191);
#if defined(_WIN32)
    if (io_init()) write_touch_latch(g_touch, g_touch_x, g_touch_y);
#endif
    g_state.touch = g_touch;
    g_state.touch_x = g_touch_x;
    g_state.touch_y = g_touch_y;
}

uint16_t input_keyinput() { return g_keyinput; }

void normalize_stick(int16_t raw_x, int16_t raw_y, float *x, float *y) {
    normalize_stick(raw_x, raw_y, 24.0f, x, y);
}

void normalize_stick(int16_t raw_x, int16_t raw_y, float deadzone_percent, float *x, float *y) {
    const float deadzone = std::clamp(deadzone_percent, 0.0f, 50.0f) / 100.0f;
    float sx = static_cast<float>(raw_x) / 32767.0f;
    float sy = static_cast<float>(raw_y) / 32767.0f;
    const float radius = std::sqrt(sx * sx + sy * sy);
    if (radius <= deadzone || radius <= 0.0f) {
        *x = *y = 0.0f;
        return;
    }

    // A circular deadzone preserves the stick's direction near diagonals.
    // Rescale the remaining travel so full deflection still reaches 1.0.
    const float magnitude = std::min(1.0f, (radius - deadzone) / (1.0f - deadzone));
    const float scale = magnitude / radius;
    *x = sx * scale;
    *y = sy * scale;
}

void input_left_stick(float *x, float *y) {
    normalize_stick(g_state.left_x, g_state.left_y,
        static_cast<float>(video_get_settings().left_stick_deadzone), x, y);
}

}  // namespace ntr

extern "C" void ntr_input_left_stick(float *x, float *y) {
    ntr::input_left_stick(x, y);
}

extern "C" unsigned short ntr_input_run_buttons(unsigned short held, int analog) {
    // The retail touch joystick still controls speed with its magnitude.
    // Supplying the run-held flag also covers movement actions that check it
    // directly instead of consulting the touch-stick mode.
    return static_cast<unsigned short>(held | ((analog || ntr::video_get_settings().always_run) ? 0x800 : 0));
}

extern "C" void ntr_input_movement_stick(float *x, float *y, unsigned mode) {
    ntr::input_left_stick(x, y);
    const float travel = std::sqrt(*x * *x + *y * *y);
    if (travel <= 0.0f) return;
    // The retail touch joystick has a second stationary range, plus integer
    // speed steps. Start above its first nonzero step (1252/1451 in Q12).
    // Leave room for the original radius-105 vector quantization in CheckInput.
    const float minimum = (mode == 2 ? 1536.0f : 1344.0f) / 4096.0f;
    const float magnitude = minimum + (1.0f - minimum) * std::min(1.0f, travel);
    const float scale = magnitude / travel;
    *x *= scale;
    *y *= scale;
}

extern "C" void ntr_input_touch_sample(unsigned short *sample) {
    if(!sample) return;
    const auto input=ntr::input_state();
    sample[0]=input.touch_x;sample[1]=input.touch_y;sample[2]=input.touch?1:0;
}

extern "C" void ntr_input_get_menu_keys(unsigned short *keys) {
    if (!keys) return;
    *keys = static_cast<unsigned short>((~ntr::input_keyinput()) & 0x0FFFu);
    if (!ntr::g_menu_navigation) return;
    float x = 0.0f, y = 0.0f;
    ntr::input_left_stick(&x, &y);
    if (x >= 0.45f) *keys |= 1u << 4;
    if (x <= -0.45f) *keys |= 1u << 5;
    if (y >= 0.45f) *keys |= 1u << 6;
    if (y <= -0.45f) *keys |= 1u << 7;
}

extern "C" void ntr_input_get_ui_keys(unsigned short *keys) {
    if(!keys)return;
    *keys=ntr::g_menu_keys;
    float x=0.0f,y=0.0f;
    ntr::input_left_stick(&x,&y);
    if(x>=0.45f)*keys|=1u<<4;
    if(x<=-0.45f)*keys|=1u<<5;
    if(y>=0.45f)*keys|=1u<<6;
    if(y<=-0.45f)*keys|=1u<<7;
}

extern "C" void ntr_input_set_menu_navigation(int enabled) {
    ntr::g_menu_navigation = enabled != 0;
}

// The original touch history reads three 16-bit fields from the player record.
// Supply the local record from the host input; remote records remain untouched.
extern "C" int *pc_local_touch_sample() {
    const auto input=ntr::input_state();
    alignas(int) static unsigned short sample[4];
    sample[0]=input.touch_x;
    sample[1]=input.touch_y;
    sample[2]=input.touch ? 1 : 0;
    sample[3]=0;
    return reinterpret_cast<int *>(sample);
}
