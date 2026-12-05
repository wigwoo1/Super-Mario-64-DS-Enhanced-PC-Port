// Native entrypoint: preserve the cartridge's initialization and scene loop.
#include "ntr/mmio.h"
#include "ntr/rt.h"
#include "ntr/video.h"
#include "ntr/fs.h"
#include "ntr/audio.h"
#include "ntr/input.h"
#include "dFader_c.h"
#include "dActor_c.h"
#include "Player.h"
#include "daTrs_c.h"
#include "dBgPi.h"
#include "dBgCh_Gnd.h"
#include "daObjFm_Battan_c.h"
#include "daObjFlamethrower_c.h"
#include "daKrb_c.h"
#include "daKuriKing_c.h"
#include "daBombking_c.h"
#include "daBDonketu_c.h"
#include "daKing_Donketu_c.h"
#include "daDonketu_c.h"
#include "daObjFl_Ukiyuka_c.h"
#include "daObjFl_Puzzle_c.h"
#include "daObj_volcanoCannon_c.h"
#include "daKpa_c.h"
#include "daKpaTail_c.h"
#include "daKirai_c.h"
#include "daObjKey_c.h"
#include "daObjBk_Rotebar_c.h"
#include "daBmb_c.h"
#include "daBtn_c.h"
#include "daHolhei_c.h"
#include "daOwl_c.h"
#include "hal/pc_session.h"
#include "daObjSwitch_c.h"
#include "daObjBC_Switch_c.h"
#include "daIbl_c.h"
#include "daYegg_c.h"
#include "daGmch_c.h"
#include "daCoin_c.h"
#include "daObjIceBlock_c.h"
#include "daStar_c.h"
#include "daObjWc_Mizu_c.h"
#include "daStarBase_c.h"
#include "daObjMarioCap_c.h"
#include "daPropeller_Heyho_c.h"
#include "daSnowman_c.h"
#include "daBgSnmBdy_c.h"
#include "PathPtr.h"
#include "daC_Jugem_c.h"
#include "daDoor_c.h"
#include "daBook_c.h"
#include "daPiano_c.h"
#include "daChair_c.h"
#include "daUdlift_c.h"
#include "daObjRcCarpet_c.h"
#include "daObjRc_Tikuwa_c.h"
#include "daEykn_c.h"
#include "daTrsTrap_c.h"
#include "daStarGate_c.h"
#include "daMip_c.h"
#include "daObj_Mip_Key_c.h"
#include "daRedBombhei_c.h"
#include "daObjCannonShutter_c.h"
#include "daCnn_c.h"
#include "daWbm_c.h"
#include "daMenbo_c.h"
#include "daKrpa_c.h"
#include "daWanwan_c.h"
#include "daObjPile_c.h"
#include "daObjWanwanShutter_c.h"
#include "daKinopio_c.h"
#include "SaveData.h"
#include "Message.h"
#include "Timer.h"
#include "Event.h"
#include "daObjC0_Switch_c.h"
#include "daObjC0Water_c.h"
#include "daObjHatenaBlock_c.h"
#include "daObjHatenaSwitch_c.h"
#include "daObjC1Hikari_c.h"
#include "dCamera_c.h"
#include "hal/stage_graph_state.h"
#include "hal/replay_path.h"
#include "hal/replay_motion.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <limits>
#include <cstring>
#include <cstddef>
#include <cmath>
#include <algorithm>

static_assert(offsetof(dActor_c,mPosX)==0x5c,"Position telemetry must read the native actor position");
static_assert(offsetof(Player,mState)==0x370,"Player state telemetry offset");
static_assert(offsetof(Player,mIsControlDisabled)==0x6f6,"Player control telemetry offset");

extern "C" Player::State data_ov002_0211052c; // Original crouch-jump/backflip descriptor; shares SideFlip main.
extern "C" Player::State data_ov002_02110034; // Native Yoshi power/fire state, used only by the opt-in CCM interaction fixture below.
extern "C" void func_0201a054(void);
extern "C" void func_020197b8(void);
extern "C" void func_02048fd4(int);
extern "C" volatile unsigned data_02099fa8,data_02099fac;
extern "C" void _ZN4Heap18InitializeRootHeapEv(void);
extern "C" void _ZN4Heap9SetNodeIDEj(void *heap, unsigned int id);
extern "C" void *data_020a0e9c;
extern "C" void *data_0209fc48;
extern "C" unsigned short data_0209b274;
extern "C" dFader_c *data_0209f5bc;
extern "C" signed char data_02092110;
extern "C" signed char data_0209f2f8;
// Native model-cache storage belongs to the HAL, not a shared game header.
extern "C" int data_0209cef8[1];
extern "C" void *data_0209f394[];
extern "C" unsigned char data_0209caa0[];
extern "C" unsigned char data_0209d4c8[];
extern "C" unsigned char data_ov002_02111184[];
extern "C" unsigned char data_02092128[];
extern "C" unsigned char data_0209f498[];
extern "C" unsigned char data_0209f49c[],data_0209f49e[],data_0209f4a0[],data_0209f4a6[],data_0209f4ae[];
extern "C" unsigned char data_0209f2d8;
extern "C" int pc_lakitu_state_id(const void *object);
extern "C" int pc_lakitu_timer(const void *object);
extern "C" int pc_rabbit_state_id(const void *object);
extern "C" dCamera_c *data_0209f318;
extern "C" int pc_camera_state_id(const void *object);
extern "C" unsigned char data_0209f2c4, data_0209f248, data_0209f1ec, data_0209f2e0;
extern "C" unsigned short data_0209f300;
extern "C" int pc_pause_settings_page();
extern "C" int pc_pause_settings_row();
extern "C" int pc_pause_save_status();
extern "C" const char *pc_player_state_name(const Player *player);
extern "C" short data_0209f358[];
extern "C" signed char data_0209f310[];
extern "C" unsigned char data_0209f208;
extern "C" unsigned char *data_0209f344;
extern "C" unsigned int data_ov002_020ff480[0xc2 * 4];
static constexpr unsigned player_animation_entries = sizeof(data_ov002_020ff480) / sizeof(unsigned int);
// local extern: original data tables; structured actor/save headers do not
// expose the global course mapping or message-state observations.
extern "C" signed char SUBLEVEL_LEVEL_TABLE[];
extern "C" unsigned char data_0209d660, data_0209d684;
extern "C" unsigned char data_0209d68c, data_0209d6bc;
extern "C" short data_0209d6d4;
extern "C" void func_0201f32c(int message);
extern "C" int data_0209b490, data_0209b49c;
// Local extern: verify the historic exported sound ABI through the integer
// signature used by original door/message callers, rather than its C++ wrapper.
extern "C" int _ZN5Sound7PlaySubEjjj5Fix12IiEb(unsigned,unsigned,unsigned,int,int);
extern "C" unsigned short data_ov100_02148708[];
extern "C" unsigned char data_0209f2bc,data_0209f2fc,data_0209f20c,data_0209f2d4;
extern "C" unsigned char data_ov002_02111178;
extern "C" signed char data_02092124;

static int observed_story_course() {
    const int level=data_0209f2f8;
    return level>=0 && level<52 ? SUBLEVEL_LEVEL_TABLE[level] : -1;
}
static unsigned observed_power_star_total() {
    unsigned total=0;
    for(unsigned course=0;course<30;++course)
        for(unsigned mask=data_0209caa0[0x14+course];mask;mask>>=1)total+=mask&1;
    return total;
}

// Read-only native completion telemetry: distinguish a pending original save
// choice from a stalled player-entry callback without changing either state.
static void trace_star_completion() {
    const char *path=std::getenv("SM64DS_PC_STAR_FLOW_TRACE");
    if(!path || !*path)return;
    static FILE *file=nullptr;static uint64_t last=~uint64_t(0);
    const auto tick=ntr::rt_frame();
    auto *p=static_cast<Player *>(data_0209f394[0]);
    if(!file) {file=std::fopen(path,"w");if(file)std::fputs("tick,level,player_state,step,work,timer,wait_timer,no_control,disabled,entry_mode,countdown,clear_active,clear_step,hud_step,pause_state,pause_step,message,answer,stars,previous_level\n",file);}
    if(file && p && p->aliveState==1 && tick!=last && tick%5==0) {
        last=tick;
        std::fprintf(file,"%llu,%d,%s,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%d\n",
            static_cast<unsigned long long>(tick),int(data_0209f2f8),pc_player_state_name(p),
            unsigned(p->mStateStep),unsigned(p->mStateWork),unsigned(p->mStateTimer),unsigned(p->mStateWaitTimer),
            unsigned(p->mIsNoControl),unsigned(p->mIsControlDisabled),unsigned(data_0209f2fc),unsigned(data_0209f2bc),
            unsigned(data_0209f20c),unsigned(data_0209f2d4),unsigned(data_ov002_02111178),
            unsigned(data_0209f2c4),unsigned(data_0209f1ec),unsigned(data_0209d660),unsigned(data_0209d684),
            observed_power_star_total(),int(data_02092124));
        std::fflush(file);
    }
}


// Local externs: native boss callback storage has no public runtime header.
extern "C" {
extern int data_ov078_0212710c[];
extern int data_ov078_0212700c[];
extern int data_ov078_0212701c[];
extern int data_ov078_0212703c[];
extern int data_ov078_0212704c[];
extern int data_ov078_0212707c[];
extern int data_ov078_0212708c[];
extern int data_ov078_021270ac[];
extern int data_ov078_021270bc[];
extern int data_ov078_021270dc[];
extern int data_ov078_021270ec[];
extern int data_ov078_02126ffc[];
extern int data_ov078_0212702c[];
extern int data_ov078_0212706c[];
extern int data_ov078_0212709c[];
extern int data_ov078_021270cc[];
extern int data_ov078_021270fc[];
extern int data_ov078_0212705c[];
}
static unsigned observed_boss_state(const daBombking_c *boss) {
    if(reinterpret_cast<const void *>(boss->mState)==data_ov078_0212710c) return 0x0212710cu;
    if(reinterpret_cast<const void *>(boss->mState)==data_ov078_0212700c) return 0x0212700cu;
    if(reinterpret_cast<const void *>(boss->mState)==data_ov078_0212701c) return 0x0212701cu;
    if(reinterpret_cast<const void *>(boss->mState)==data_ov078_0212703c) return 0x0212703cu;
    if(reinterpret_cast<const void *>(boss->mState)==data_ov078_0212704c) return 0x0212704cu;
    if(reinterpret_cast<const void *>(boss->mState)==data_ov078_0212707c) return 0x0212707cu;
    if(reinterpret_cast<const void *>(boss->mState)==data_ov078_0212708c) return 0x0212708cu;
    if(reinterpret_cast<const void *>(boss->mState)==data_ov078_021270ac) return 0x021270acu;
    if(reinterpret_cast<const void *>(boss->mState)==data_ov078_021270bc) return 0x021270bcu;
    if(reinterpret_cast<const void *>(boss->mState)==data_ov078_021270dc) return 0x021270dcu;
    if(reinterpret_cast<const void *>(boss->mState)==data_ov078_021270ec) return 0x021270ecu;
    if(reinterpret_cast<const void *>(boss->mState)==data_ov078_02126ffc) return 0x02126ffcu;
    if(reinterpret_cast<const void *>(boss->mState)==data_ov078_0212702c) return 0x0212702cu;
    if(reinterpret_cast<const void *>(boss->mState)==data_ov078_0212706c) return 0x0212706cu;
    if(reinterpret_cast<const void *>(boss->mState)==data_ov078_0212709c) return 0x0212709cu;
    if(reinterpret_cast<const void *>(boss->mState)==data_ov078_021270cc) return 0x021270ccu;
    if(reinterpret_cast<const void *>(boss->mState)==data_ov078_021270fc) return 0x021270fcu;
    if(reinterpret_cast<const void *>(boss->mState)==data_ov078_0212705c) return 0x0212705cu;
    return 0;
}

// Local extern: the camera-relative joystick uses this original angle helper.
extern "C" short GetAngleToCamera(int player);
extern "C" unsigned char data_0209f2d4;
extern "C" int func_02029408(void);
extern "C" int pc_star_select_status(unsigned *,unsigned *,unsigned *,unsigned *,unsigned *);
// Input-only course-route QA: decimal level:x:z:radius waypoints in world
// units, with optional :1 to jump near the waypoint. Never writes player
// positions, save flags, actors or scene state.
#include "hal/warp_probe.h"
#include "hal/warp_replay.h"
#include "hal/koopa_replay.h"
#include "hal/healing_heart_replay.h"
#include "hal/lift_replay.h"
#include "hal/signpost_replay.h"
#include "hal/crate_replay.h"
static bool pc_ironball_player_hurt_pending=false;
extern "C" void pc_ironball_report_player_hurt() {
    const char *enabled=std::getenv("SM64DS_PC_TEST_IRONBALL_RECOVER");
    if(enabled && !std::strcmp(enabled,"1"))pc_ironball_player_hurt_pending=true;
}
extern "C" bool pc_ironball_consume_player_hurt() {
    const bool pending=pc_ironball_player_hurt_pending;
    pc_ironball_player_hurt_pending=false;
    return pending;
}
static bool replay_lava_bridge_reentered;
static uint64_t replay_lava_mesh_clock_shift;
static uint64_t replay_blizzard_route_clock_shift;
#include "hal/ironball_replay.h"
#include "hal/ironball_encounter_state.h"
static bool replay_course_route_complete;
static bool replay_courtyard_boo(Player *player);
static bool replay_dark_world_extending_cross_settled;
static bool replay_book_puzzle_complete;
static bool replay_udlift_return_complete;
static bool replay_rainbow_lift_return_complete;
static uint64_t replay_rainbow_course_ready;
// Preserve the accepted picker replay's timing, relative to normal player
// control at course entry. This clock is used only by the opt-in entry replay.
static uint64_t replay_rainbow_course_tick() {
    return replay_rainbow_course_ready ? ntr::rt_frame()-replay_rainbow_course_ready+1683 : ntr::rt_frame();
}
static bool replay_furniture_complete;
static unsigned replay_course_route_waypoint=0;
// Observes original contact/state and supplies normal input only. Never
// changes actor state, position, save flags or dialogue results.
extern "C" bool pc_toad_contact_recent(unsigned id,unsigned player);
static bool replay_toad_controls() {
    const char *mode=std::getenv("SM64DS_PC_TEST_TOAD_TALK");
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!mode || (std::strcmp(mode,"1") && std::strcmp(mode,"cycle")) || !automation || std::strcmp(automation,"1"))return false;
    const bool cycle=!std::strcmp(mode,"cycle");
    int wanted_level=2,wanted_star=-1;
    if(const char *value=std::getenv("SM64DS_PC_TEST_TOAD_LEVEL")) {
        char *end=nullptr;const long parsed=std::strtol(value,&end,10);
        if(end==value || *end || (parsed!=2 && parsed!=4 && parsed!=5))return false;
        wanted_level=static_cast<int>(parsed);
    }
    if(const char *value=std::getenv("SM64DS_PC_TEST_TOAD_STAR")) {
        char *end=nullptr;const long parsed=std::strtol(value,&end,10);
        if(end==value || *end || parsed<0 || parsed>7)return false;
        wanted_star=static_cast<int>(parsed);
    }
    if(cycle && wanted_level!=2)return false;
    static unsigned target=0;static bool talking=false,done=false,pressed=false;
    static unsigned visit=1,completed=0;
    static bool awaiting_return=false,retreat=false;
    static uint64_t began=0;
    if(done)return false;
    if(data_0209f2f8!=wanted_level) {
        if(cycle && visit==1 && completed==2 && data_0209f2f8==1) {
            awaiting_return=true;target=0;talking=false;pressed=false;retreat=false;
        }
        return false;
    }
    if(cycle && visit==1 && completed==2) {
        if(!awaiting_return)return false;
        visit=2;completed=0;awaiting_return=false;
    }
    auto *p=static_cast<Player *>(data_0209f394[0]);
    if(!p || p->aliveState!=1)return false;
    daKinopio_c *toad=nullptr;double distance=1e100;
    for(auto *a=dActor_c::FindWithActorID(185,nullptr);a;a=dActor_c::FindWithActorID(185,a)) {
        if(a->aliveState!=1 || (target && a->uniqueID!=target))continue;
        if(wanted_star>=0 && static_cast<daKinopio_c *>(a)->mStarID!=wanted_star)continue;
        // The Hazy Maze room has overlapping walkways. A horizontal approach
        // must not seize input while the player is still on the floor above.
        if(std::abs(double(a->mPosY)-p->mPosY)>120*4096.0)continue;
        const auto d=std::hypot(double(a->mPosX)-p->mPosX,double(a->mPosZ)-p->mPosZ);
        if(d<distance){distance=d;toad=static_cast<daKinopio_c *>(a);}
    }
    if(!toad)return false;
    if(retreat) {if(distance>400*4096.0)retreat=false;return false;}
    if(!target && distance>120*4096.0)return false;
    const auto tick=ntr::rt_frame();
    auto event=[&](const char *name){std::fprintf(stderr,
        "[native Toad replay] %s tick=%llu id=%u player=%u speed=%d state=%s contact=%u visit=%u interaction=%u\n",
        name,static_cast<unsigned long long>(tick),toad->uniqueID,p->uniqueID,p->mHorzSpeed,
        pc_player_state_name(p),unsigned(pc_toad_contact_recent(toad->uniqueID,p->uniqueID)),visit,completed+1);};
    if(!target){target=toad->uniqueID;began=tick;event("approach");}
    if(toad->mState==1 && !talking){talking=true;event("talking");}
    const bool ready=!p->mIsNoControl && !p->mIsControlDisabled;
    if(talking && toad->mState==0 && ready) {
        event("complete");++completed;
        if(!cycle || visit==2)done=true;
        else {target=0;talking=false;pressed=false;retreat=completed<2;}
        return false;
    }
    if(tick-began>1800){done=true;event("timeout");return false;}
    uint16_t buttons=0;
    if(talking) {if(data_0209d660 && tick%45<3)buttons=1;}
    else if(ready && p->mHorzSpeed<0x8000 &&
            (!std::strcmp(pc_player_state_name(p),"St_Wait_Main") || !std::strcmp(pc_player_state_name(p),"St_Walk_Main")) &&
            pc_toad_contact_recent(target,p->uniqueID)) {
        buttons=1;if(!pressed){pressed=true;event("press-A");}
    }
    if(tick%120==0)event("observe");
    ntr::input_test_controls(true,buttons,0,0);return true;
}
// Opt-in isolated save-flow replay after basement drainage or key-door unlock.
// This presses the same Start/D-pad/A/shoulder inputs a player uses; it never
// calls SaveCurrentFile directly and never edits the save flags.
static bool replay_drain_save_controls() {
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    const char *enabled=std::getenv("SM64DS_PC_TEST_DRAIN_SAVE");
    const char *door_mode=std::getenv("SM64DS_PC_TEST_BASEMENT_DOOR_SAVE");
    const bool upper_door_save=std::getenv("SM64DS_PC_TEST_UPPER_CASTLE_DOOR_SAVE")!=nullptr;
    const bool door_save=upper_door_save || (door_mode && !std::strcmp(door_mode,"1"));
    if(!automation || std::strcmp(automation,"1") ||
       (!door_save && (!enabled || std::strcmp(enabled,"1"))))return false;
    static unsigned phase=0;
    static uint64_t pulse_until=0,next_action=0;
    const auto tick=ntr::rt_frame();
    auto *player=static_cast<Player *>(data_0209f394[0]);
    uint16_t buttons=0;
    auto event=[&](const char *name) {
        std::fprintf(stderr,"[native drain save] %s tick=%llu phase=%u level=%d pause=%u state=%u selection=%u page=%d row=%d status=%d flags2=%08x\n",
            name,static_cast<unsigned long long>(tick),phase,int(data_0209f2f8),unsigned(data_0209f2c4),
            unsigned(data_0209f1ec),unsigned(data_0209f2e0),pc_pause_settings_page(),pc_pause_settings_row(),
            pc_pause_save_status(),unsigned(reinterpret_cast<const SaveData *>(data_0209caa0)->flags2));
    };
    if(phase==0) {
        if(data_0209f2f8!=(upper_door_save?5:4) || !player || player->aliveState!=1 || player->mIsAirborne ||
           std::strcmp(pc_player_state_name(player),"St_Wait_Main") ||
           (door_save ? (!replay_course_route_complete ||
                         !(reinterpret_cast<const SaveData *>(data_0209caa0)->flags1&(upper_door_save?0x200u:0x100u))) :
                        !(reinterpret_cast<const SaveData *>(data_0209caa0)->flags2&0x80000u)))return false;
        bool first=false,second=false;
        for(auto *a=dActor_c::FindWithActorID(34,nullptr);a;a=dActor_c::FindWithActorID(34,a)) {
            auto *pillar=static_cast<daObjC0_Switch_c *>(a);
            if(a->aliveState!=1 || !pillar->mPressed)continue;
            if(a->mPosZ < -500*4096)first=true;else second=true;
        }
        if(!door_save && (!first || !second))return false;
        phase=1;pulse_until=tick+3;buttons=8;event("open-pause");
        ntr::input_test_controls(true,buttons,0,0);return true;
    }
    if(phase==1) {
        if(data_0209f2c4==1 && data_0209f1ec==1) {phase=2;next_action=tick+30;event("pause-ready");}
    } else if(phase==2) {
        if(data_0209f2c4==1 && data_0209f1ec==1 && data_0209f2e0>=2) {phase=4;next_action=tick+30;event("options-selected");}
        else if(tick>=next_action) {phase=3;pulse_until=tick+3;buttons=0x80;event("select-options-down");}
    } else if(phase==3) {
        if(tick>=pulse_until) {phase=2;next_action=tick+30;}
    } else if(phase==4) {
        if(tick>=next_action) {phase=5;pulse_until=tick+3;buttons=1;event("open-pc-settings");}
    } else if(phase==5) {
        if(data_0209f1ec==10 && pc_pause_settings_page()==1) {phase=6;next_action=tick+30;event("settings-root-ready");}
    } else if(phase==6) {
        if(tick>=next_action) {phase=7;pulse_until=tick+3;buttons=1;event("enter-display-settings");}
    } else if(phase==7) {
        if(pc_pause_settings_page()==2) {phase=8;next_action=tick+30;event("display-page-ready");}
    } else if(phase==8) {
        if(pc_pause_settings_page()==7) {phase=10;next_action=tick+30;event("save-page-ready");}
        else if(tick>=next_action) {phase=9;pulse_until=tick+3;buttons=0x100;event("cycle-settings-page");}
    } else if(phase==9) {
        if(tick>=pulse_until) {phase=8;next_action=tick+30;}
    } else if(phase==10) {
        if(tick>=next_action) {phase=11;pulse_until=tick+3;buttons=1;event("confirm-save-progress");}
    } else if(phase==11) {
        if(pc_pause_save_status()!=0) {phase=12;event(pc_pause_save_status()>0?"save-success":"save-failed");}
    }
    if(phase==1 && tick>=pulse_until) {phase=2;next_action=tick+30;}
    if(phase==12 && tick%60==0)event("saved-waiting");
    if(tick<pulse_until) {
        if(phase==1)buttons=8;
        else if(phase==3)buttons=0x80;
        else if(phase==5 || phase==7 || phase==11)buttons=1;
        else if(phase==9)buttons=0x100;
    }
    ntr::input_test_controls(true,buttons,0,0);return true;
}
// Select the original post-course Save & Continue choice using ordinary pad
// confirmation. Player control returns only after this screen finishes.
static bool replay_star_save_controls() {
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!automation || std::strcmp(automation,"1"))return false;
    const char *dialogue_fixture=std::getenv("SM64DS_PC_TEST_SAVE_DIALOGUE");
    if(dialogue_fixture && !std::strcmp(dialogue_fixture,"1") && data_0209f2f8==1 && !data_0209d660) {
        // Short native rendering fixture. The runner supplies disposable saves.
        const auto tick=ntr::rt_frame();
        if(tick==1700)func_0201f32c(0x187);
        if(tick==2210)Message::DisplaySaving(0x295);
    }
    const char *decline=std::getenv("SM64DS_PC_TEST_DECLINE_STAR_SAVE");
    if(decline && !std::strcmp(decline,"1") && data_0209d660 && data_0209d6d4==0x187 &&
       (data_0209d6bc==4 || data_0209d6bc==5) && !data_0209d684) {
        // Use the original choice cursor, waiting for the actual prompt to accept
        // input before sending a direction or confirming the highlighted answer.
        const uint16_t direction=data_0209d6bc==4?0x10:0x80;
        const uint16_t buttons=data_0209d68c==1?1:direction;
        ntr::input_test_controls(true,buttons,0,0);
        return true;
    }
    const char *enabled=std::getenv("SM64DS_PC_TEST_STAR_SAVE");
    if(!enabled || std::strcmp(enabled,"1"))return false;
    static bool started=false,saving=false,done=false;
    const auto tick=ntr::rt_frame();
    auto event=[&](const char *name) {
        std::fprintf(stderr,"[native star save replay] %s tick=%llu level=%d clear_active=%u clear_step=%u selected=%u stars=%u\n",
            name,static_cast<unsigned long long>(tick),int(data_0209f2f8),unsigned(data_0209f20c),
            unsigned(data_0209f2d4),unsigned(data_0209f2e0),observed_power_star_total());
    };
    if(!started) {
        // The original course-clear screen is hosted on different level IDs
        // depending on the course. The active clear flag identifies it; do
        // not restrict the save replay to one course's level ID.
        if(!data_0209f20c)return false;
        started=true;event("original-clear-screen");
    }
    uint16_t buttons=0;
    if(!done && data_0209f20c && data_0209f2d4==3 && tick%45<3) {
        buttons=1;event("confirm-original-save-continue");
    }
    if(!saving && data_0209f20c && data_0209f2d4==5) {
        saving=true;event("original-save-running");
    }
    auto *p=static_cast<Player *>(data_0209f394[0]);
    // A newly reached Star threshold can show a castle message after saving.
    // Dismiss it with ordinary confirmation before checking restored control.
    if(!done && saving && !data_0209f20c && p &&
       !std::strcmp(pc_player_state_name(p),"St_Talk_Main") && tick%45<3)
        buttons=1;
    if(!done && saving && !data_0209f20c && p && p->aliveState==1 &&
       !p->mIsNoControl && !p->mIsControlDisabled) {
        done=true;event("original-save-complete-control-restored");
    }
    if(done && std::getenv("SM64DS_PC_TEST_CONTINUE_AFTER_STAR_SAVE"))
        return false;
    ntr::input_test_controls(true,buttons,0,0);return true;
}
static bool replay_wdw_hundred_coin_star() {
    if(data_0209f2f8!=21 || !std::getenv("SM64DS_PC_TEST_WDW_HUNDRED_COIN_STAR"))return false;
    auto *player=static_cast<Player *>(data_0209f394[0]);
    if(!player || player->aliveState!=1 || data_0209f358[0]<100)return false;
    const auto tick=ntr::rt_frame();
    const dActor_c *target=nullptr;
    for(auto *actor=dActor_c::FindWithActorID(178,nullptr);actor;
        actor=dActor_c::FindWithActorID(178,actor)) {
        if(actor->param1==0x20 && actor->aliveState==1) {
            target=actor;
            break;
        }
    }
    static unsigned observed=0;
    if(target && target->uniqueID!=observed) {
        observed=target->uniqueID;
        std::fprintf(stderr,"[native WDW hundred-coin Star] observed uid=%u tick=%llu coins=%d\n",
            observed,static_cast<unsigned long long>(tick),int(data_0209f358[0]));
    }
    if(!target && !observed)return false;
    if(data_0209d660 || player->mIsNoControl || player->mIsControlDisabled) {
        ntr::input_test_controls(true,data_0209d660 && tick%45<3 ? 1 : 0,0,0);
        return true;
    }
    if(!target) {
        // Take an ordinary upward stroke after the in-course save. Neutral
        // input here lets the swimmer sink back down and run out of air.
        static bool surfaced=false;
        if(!surfaced && player->mPosY>=-690*4096) {
            surfaced=true;
            std::fprintf(stderr,"[native WDW hundred-coin Star] post-save surface tick=%llu y=%d\n",
                static_cast<unsigned long long>(tick),player->mPosY);
        }
        const uint16_t keys=std::strcmp(pc_player_state_name(player),"St_Swim_Main") ? 0 :
            !surfaced ? 0x80 | (tick%24<12 ? 2 : 0) : player->mPosY< -665*4096 ? 0x80 : 0;
        ntr::input_test_controls(true,keys,0,0);
        return true;
    }
    const double dx=double(target->mPosX)-player->mPosX;
    const double dz=double(target->mPosZ)-player->mPosZ;
    const double dy=double(target->mPosY)-player->mPosY;
    const double horizontal=std::hypot(dx,dz);
    const double radians=std::atan2(dx,dz);
    uint16_t buttons=0;
    int16_t stickX=0,stickY=0;
    if(!std::strcmp(pc_player_state_name(player),"St_Swim_Main")) {
        const auto yaw=static_cast<int16_t>(radians*65536.0/6.283185307179586);
        const auto delta=static_cast<int16_t>(yaw-player->mAngleY);
        const int steer=int(delta)-int(player->mAngleYSpeed)*6;
        if(horizontal>35*4096.0)buttons=steer>768 ? 0x20 : steer< -768 ? 0x10 : 0;
        const double pitch=std::abs(dy)<35*4096.0 ? 0 :
            std::atan2(-dy,(std::max)(horizontal,80*4096.0))*65536.0/6.283185307179586;
        const double error=pitch/(pitch<0 ? 0.6 : 1.25)-player->mPrevAngleX;
        if(error>1536)buttons|=0x40;
        if(error< -1536)buttons|=0x80;
        if((horizontal<35*4096.0 || std::abs(int(delta))<0x2000) && tick%24<12)buttons|=2;
    } else if(horizontal>65*4096.0) {
        const double angle=radians-GetAngleToCamera(0)*6.283185307179586/65536.0;
        stickX=static_cast<int16_t>(std::sin(angle)*16000);
        stickY=static_cast<int16_t>(-std::cos(angle)*16000);
    } else if(dy>95*4096.0 && tick%65<12) {
        buttons=2;
    }
    ntr::input_test_controls(true,buttons,stickX,stickY);
    return true;
}

static bool replay_pillar_controls() {
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!automation || std::strcmp(automation,"1") || data_0209d660)return false;
    auto *player=static_cast<Player *>(data_0209f394[0]);
    if(!player || player->aliveState!=1 || player->mIsNoControl || player->mIsControlDisabled)return false;
    const int level=data_0209f2f8;const auto tick=ntr::rt_frame();
    const char *state=pc_player_state_name(player);
        const char *pillar_test=std::getenv("SM64DS_PC_TEST_DRAIN_PILLARS");
        if(level==4 && pillar_test && !std::strcmp(pillar_test,"1")) {
            static unsigned target=0;static uint64_t began=0,jump_until=0;
            static bool jumped=false;daObjC0_Switch_c *pillar=nullptr;
            for(auto *a=dActor_c::FindWithActorID(34,nullptr);a;a=dActor_c::FindWithActorID(34,a)) {
                auto *candidate=static_cast<daObjC0_Switch_c *>(a);
                if(a->aliveState!=1)continue;
                if(target) {if(a->uniqueID==target)pillar=candidate;continue;}
                if(candidate->mPressed || player->mIsAirborne ||
                   (std::strcmp(state,"St_Wait_Main") && std::strcmp(state,"St_Walk_Main")))continue;
                if(std::abs(double(a->mPosY)-player->mPosY)<80*4096.0 &&
                   std::hypot(double(a->mPosX)-player->mPosX,double(a->mPosZ)-player->mPosZ)<60*4096.0)
                    pillar=candidate;
            }
            if(pillar && pillar->mPressed) {
                std::fprintf(stderr,"[native pillar replay] pressed tick=%llu id=%u\n",static_cast<unsigned long long>(tick),target);
                target=0;pillar=nullptr;jumped=false;
            }
            if(pillar) {
                if(!target){target=pillar->uniqueID;began=tick;jumped=false;std::fprintf(stderr,"[native pillar replay] settle tick=%llu id=%u\n",static_cast<unsigned long long>(tick),target);}
                uint16_t keys=0;
                if(!jumped && tick>=began+100 && !player->mIsAirborne) {keys=2;jumped=true;jump_until=tick+8;}
                else if(jumped && player->mIsAirborne && !std::strcmp(state,"St_Jump_Main"))keys=0x100;
                else if(jumped && !player->mIsAirborne && tick<jump_until)keys=2;
                if(keys)std::fprintf(stderr,"[native pillar replay] tick=%llu id=%u state=%s buttons=%x\n",static_cast<unsigned long long>(tick),target,state,unsigned(keys));
                ntr::input_test_controls(true,keys,0,0);return true;
            }
        }
    return false;
}
static bool replay_big_snowman_following=false;
static uint16_t replay_route_window_buttons(unsigned waypoint,bool settling=false) {
    if(replay_big_snowman_following && data_0209f2f8==10)return 0;
    // A castle return route can reuse the course's waypoint numbers. Keep
    // explicitly scoped QA button windows in their intended level only.
    if(const char *text=std::getenv("SM64DS_PC_TEST_ROUTE_BUTTON_LEVEL")) {
        char *end=nullptr;
        const long level=std::strtol(text,&end,10);
        if(end==text || *end || level<0 || level>=52 || data_0209f2f8!=level)return 0;
    }
    // HMC's pole-release pulses belong to its course route. Castle return
    // waypoints reuse these indices and must retain their authored controls.
    if(std::getenv("SM64DS_PC_TEST_HMC_LIFT_RETURN") && data_0209f2f8!=13)return 0;
    uint16_t buttons=0;
    // Opt-in QA clocks repeat a combat input phase on each visit, regardless
    // of time spent in original menus, doors and course transitions. Existing
    // replays retain their absolute-frame timing unless explicitly configured.
    struct WindowClock {uint64_t began=0;bool active=false;};
    static std::vector<WindowClock> clocks;
    unsigned index=0;long phase_offset=-1;
    if(const char *value=std::getenv("SM64DS_PC_TEST_ROUTE_WINDOW_PHASE")) {
        char *end=nullptr;const long parsed=std::strtol(value,&end,10);
        if(end && !*end && parsed>=0 && parsed<600)phase_offset=parsed;
    }
    const char *windows=std::getenv("SM64DS_PC_TEST_ROUTE_BUTTON_WINDOWS");
    if(replay_lava_bridge_reentered) {
        if(const char *second=std::getenv("SM64DS_PC_TEST_REENTRY_BUTTON_WINDOWS"))windows=second;
    }
    for(const char *s=windows;s && *s;) {
        unsigned first=0,last=0,mask=0,period=0,hold=0,include_settle=0,delay=0;int used=0;
        // Optional delay schedules an ordinary button edge after entering a
        // route window. Existing five/six-field replay records are unchanged.
        if(std::sscanf(s,"%u:%u:%x:%u:%u:%u:%u%n",&first,&last,&mask,&period,&hold,&include_settle,&delay,&used)!=7) {
            used=0;delay=0;
            if(std::sscanf(s,"%u:%u:%x:%u:%u:%u%n",&first,&last,&mask,&period,&hold,&include_settle,&used)!=6) {
                used=0;include_settle=0;
                std::sscanf(s,"%u:%u:%x:%u:%u%n",&first,&last,&mask,&period,&hold,&used);
            }
        }
        const bool active=used>0 && (!s[used] || s[used]==',') && first<last && mask<=0xfff &&
            include_settle<=1 && delay<=600 && period>0 && period<=600 && hold>0 && hold<period &&
            waypoint>=first && waypoint<last;
        uint64_t phase=ntr::rt_frame()-replay_lava_mesh_clock_shift;
        const bool lava_combat_window=active && first>=194 && first<=196 &&
            data_0209f2f8==14 && std::getenv("SM64DS_PC_TEST_LAVA_PLATFORM_JUMPS");
        if(phase_offset>=0 || lava_combat_window) {
            // Align the starting phase of each encounter with the verified run.
            constexpr uint64_t lava_combat_phase[]={16769,17033,17475};
            const auto offset=lava_combat_window ? lava_combat_phase[first-194] :
                static_cast<uint64_t>(phase_offset);
            if(clocks.size()<=index)clocks.resize(index+1);
            auto &clock=clocks[index];
            if(active && !clock.active) {
                clock.began=phase;
                std::fprintf(stderr,"[native route window] tick=%llu level=%d waypoint=%u phase=%llu period=%u\n",
                    static_cast<unsigned long long>(phase),int(data_0209f2f8),waypoint,
                    static_cast<unsigned long long>(offset),period);
            }
            clock.active=active;
            phase=phase-clock.began+offset;
        }
        if(active && (!settling || include_settle) && phase>=delay && (phase-delay)%period<hold)
            buttons|=static_cast<uint16_t>(mask);
        ++index;
        const char *next=std::strchr(s,',');s=next?next+1:nullptr;
    }
    return buttons;
}
static uint16_t chomp_replay_button(unsigned action);
static bool replay_haunt_rear_boos(Player *player) {
    if(!std::getenv("SM64DS_PC_TEST_HAUNT_REAR_BOOS") || data_0209f2f8!=12 || !player)return false;
    const bool east_enabled=std::getenv("SM64DS_PC_TEST_HAUNT_EAST_BOO")!=nullptr;
    const bool back_enabled=std::getenv("SM64DS_PC_TEST_HAUNT_BACK_BOO")!=nullptr;
    const bool final_enabled=std::getenv("SM64DS_PC_TEST_HAUNT_FINAL_BOO")!=nullptr;
    struct Bounds {
        int min_x,max_x,min_z,max_z;
        bool Contains(int x,int z) const {return x>=min_x && x<=max_x && z>=min_z && z<=max_z;}
    };
    struct Room {int area,exit_gate;Bounds entry,retreat,coins;int center_x;};
    constexpr Room rooms[]={
        {6,2,{-2050,-1050,-1340,-700},{-1940,-1120,-1325,-790},{-2150,-1000,-1460,-680},-1525},
        {2,3,{2620,2940,1670,2240},{2460,2820,1720,2360},{2280,3000,1600,2490},2640},
        {5,4,{-400,130,-850,-220},{-290,155,-730,-275},{-430,230,-870,-175},-90},
        {2,5,{2810,3150,200,660},{2775,3210,175,665},{2725,3260,120,755},3000},
    };
    static size_t room_index=0;
    if(room_index==std::size(rooms))return false;
    const auto &room=rooms[room_index];
    static bool engaged=false;
    if(!engaged) {
        const int x=player->mPosX/4096,z=player->mPosZ/4096;
        if(std::abs(player->mPosY)>20*4096)return false;
        if(!room.entry.Contains(x,z))return false;
        engaged=true;
    }
    const auto tick=ntr::rt_frame();
    auto input=[](uint16_t buttons=0,int16_t x=0,int16_t y=0) {
        ntr::input_test_controls(true,buttons,x,y);
        return true;
    };
    if(data_0209d660)return input(tick%42<5?1:0);
    if(player->mIsNoControl || player->mIsControlDisabled)return input();

    auto steer=[&](double dx,double dz,int magnitude) {
        const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        return input(0,static_cast<int16_t>(std::sin(angle)*magnitude),
                       static_cast<int16_t>(-std::cos(angle)*magnitude));
    };
    static unsigned target_id=0;
    static uint64_t jump_at=0,pound_at=0;
    static int previous_gate=-1;
    for(auto *a=dActor_c::FindWithActorID(210,nullptr);a;a=dActor_c::FindWithActorID(210,a)) {
        const auto *boss=static_cast<const daTrs_c *>(a);
        if(boss->unk_5cf!=14 || boss->mTimer180==previous_gate)continue;
        previous_gate=boss->mTimer180;
        std::fprintf(stderr,"[native rear Boo replay] tick=%llu boss=%u gate=%d\n",
                     static_cast<unsigned long long>(tick),boss->uniqueID,previous_gate);
    }
    const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
    const char *state=pc_player_state_name(player);
    const bool ready=grounded && (!std::strcmp(state,"St_Wait_Main") ||
                                  !std::strcmp(state,"St_Walk_Main"));
    if(jump_at && ready && tick-jump_at>30) {
        target_id=0;
        jump_at=pound_at=0;
    }
    const size_t last_room=final_enabled?3:back_enabled?2:east_enabled?1:0;
    if((room_index<last_room || final_enabled) && previous_gate==room.exit_gate && ready && !jump_at) {
        ++room_index;
        engaged=false;
        return false;
    }
    daTrs_c *target=nullptr;
    double distance=1e100;
    for(auto *a=dActor_c::FindWithActorID(209,nullptr);a;a=dActor_c::FindWithActorID(209,a)) {
        auto *boo=static_cast<daTrs_c *>(a);
        if(boo->mAreaIdx!=room.area || boo->unk_5cf!=2 || boo->aliveState!=1 || boo->unk_5cc!=1 ||
           (target_id && boo->uniqueID!=target_id))continue;
        if(room.exit_gate==5 && (boo->mHomePosX!=3000*4096 || boo->mHomePosZ!=400*4096))continue;
        const double dx=double(boo->mdCcAcPos_c.pos.x)-player->mPosX;
        const double dz=double(boo->mdCcAcPos_c.pos.z)-player->mPosZ;
        const double d=std::hypot(dx,dz)/4096.0;
        if(d<distance){target=boo;distance=d;}
    }
    if(ready && !jump_at && distance>240) {
        for(auto *coin=dActor_c::FindWithActorID(290,nullptr);coin;coin=dActor_c::FindWithActorID(290,coin)) {
            const int x=coin->mPosX/4096,z=coin->mPosZ/4096;
            if(coin->aliveState!=1 || std::abs(coin->mPosY-player->mPosY)>90*4096 ||
               !room.coins.Contains(x,z))continue;
            const double dx=double(coin->mPosX)-player->mPosX,dz=double(coin->mPosZ)-player->mPosZ;
            if(std::hypot(dx,dz)>16*4096.0)return steer(dx,dz,14500);
        }
    }
    if(pound_at)return input(tick-pound_at<8?chomp_replay_button(0x400):0);
    if(jump_at) {
        if(target && player->mIsAirborne && player->mPosY>target->mPosY+70*4096 &&
           target->mOpacity==255 && distance<175) {
            pound_at=tick;
            std::fprintf(stderr,"[native rear Boo replay] pound tick=%llu target=%u distance=%.1f\n",
                         static_cast<unsigned long long>(tick),target->uniqueID,distance);
            return input(chomp_replay_button(0x400));
        }
        return input(tick-jump_at<19?chomp_replay_button(2):0);
    }
    if(!target || !ready)return input();

    const double dx=double(target->mdCcAcPos_c.pos.x)-player->mPosX;
    const double dz=double(target->mdCcAcPos_c.pos.z)-player->mPosZ;
    const double contact=(double(target->mdCcAcPos_c.radius)+player->mdCcAcPos_c.radius)/4096.0;
    if(target->mOpacity==255 && distance<contact+60) {
        target_id=target->uniqueID;
        jump_at=tick;
        std::fprintf(stderr,"[native rear Boo replay] jump tick=%llu target=%u distance=%.1f contact=%.1f\n",
                     static_cast<unsigned long long>(tick),target_id,distance,contact);
        return input(chomp_replay_button(2));
    }
    const double heading=uint16_t(player->mAngleY)*6.283185307179586/65536.0;
    if((std::sin(heading)*dx+std::cos(heading)*dz)>0 ||
       (target->mOpacity<200 && distance<225)) {
        const double x=player->mPosX/4096.0,z=player->mPosZ/4096.0;
        const double retreat_x=std::clamp(x-dx/4096.0,double(room.retreat.min_x),double(room.retreat.max_x))-x;
        const double retreat_z=std::clamp(z-dz/4096.0,double(room.retreat.min_z),double(room.retreat.max_z))-z;
        if(std::hypot(retreat_x,retreat_z)>25)return steer(retreat_x,retreat_z,17500);
        return steer(x<room.center_x?1:-1,0,15000);
    }
    return input();
}
static bool replay_big_boo_combat(bool at_campaign_hall=false) {
    if(!std::getenv("SM64DS_PC_TEST_BIG_BOO_COMBAT") || data_0209f2f8!=12)return false;
    const bool campaign=std::getenv("SM64DS_PC_TEST_HAUNT_FINAL_BOO")!=nullptr;
    if(campaign ? !at_campaign_hall : replay_course_route_waypoint<530)return false;
    auto *p=static_cast<Player *>(data_0209f394[0]);if(!p || p->aliveState!=1)return false;
    daTrs_c *boss=nullptr;
    for(auto *a=dActor_c::FindWithActorID(210,nullptr);a;a=dActor_c::FindWithActorID(210,a)) {
        auto *b=static_cast<daTrs_c *>(a);if(b->unk_5cf==14 && b->mTimer180>=5){boss=b;break;}
    }
    if(!boss)return false;
    const auto tick=ntr::rt_frame();const char *state=pc_player_state_name(p);
    static uint64_t next_jump=0,jump_until=0,next_attack=0,attack_until=0;
    uint16_t buttons=0;int16_t sx=0,sy=0;
    const double dx=double(boss->mPosX)-p->mPosX,dz=double(boss->mPosZ)-p->mPosZ;
    const double distance=std::hypot(dx,dz)/4096.0;
    if(data_0209d660){if(tick%45<3)buttons=1;}
    else if(!p->mIsNoControl && !p->mIsControlDisabled && boss->mDataIdx==0) {
        // The original death handler waits for the player to approach before
        // releasing the staircase. Walk there normally, then let the route
        // resume once that handler destroys the boss.
        const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        if(distance>350){sx=static_cast<int16_t>(std::sin(angle)*18000);sy=static_cast<int16_t>(-std::cos(angle)*18000);}
    }
    else if(!p->mIsNoControl && !p->mIsControlDisabled && boss->mDataIdx>0) {
        const bool recovering=boss->unk_5cc==3 || boss->unk_5cc==4;
        double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        double magnitude=distance>180?18000:9000;
        if(recovering && distance<600){angle+=3.141592653589793;magnitude=22000;}
        else if(recovering)magnitude=0;
        sx=static_cast<int16_t>(std::sin(angle)*magnitude);sy=static_cast<int16_t>(-std::cos(angle)*magnitude);
        if(!recovering && !p->mIsAirborne && distance<450 && tick>=next_jump &&
           (!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main"))) {
            jump_until=tick+8;next_jump=tick+90;
        }
        if(tick<jump_until)buttons|=2;
        if(!recovering && p->mIsAirborne && distance<350 && tick>=next_attack) {
            attack_until=tick+4;next_attack=tick+30;
        }
        if(tick<attack_until)buttons|=1;
    }
    if(tick%30==0 || buttons)std::fprintf(stderr,"[native Big Boo pilot] tick=%llu hp=%u boss_state=%u opacity=%u distance=%.1f player=%s air=%u buttons=%x\n",static_cast<unsigned long long>(tick),unsigned(boss->mDataIdx),unsigned(boss->unk_5cc),unsigned(boss->mOpacity),distance,state,unsigned(p->mIsAirborne),unsigned(buttons));
    ntr::input_test_controls(true,buttons,sx,sy);return true;
}
// Input-only encounter QA: original piano state starts a retreat through the
// room door; the actor, collision, damage and scene systems remain in charge.
static bool replay_furniture_encounter() {
    if(!std::getenv("SM64DS_PC_TEST_FURNITURE_ENCOUNTER"))return false;
    static unsigned phase=0;
    static unsigned visit=1,first_piano=0,first_chair=0;
    static uint64_t began=0,safe_at=0;
    auto *p=static_cast<Player *>(data_0209f394[0]);
    const auto tick=ntr::rt_frame();
    auto controls=[&](int16_t x=0,int16_t y=0){ntr::input_test_controls(true,0,x,y);return true;};
    const bool cycle=std::getenv("SM64DS_PC_TEST_LAVA_BRIDGE_LIFECYCLE")!=nullptr;
    auto event=[&](const char *name){std::fprintf(stderr,"[furniture encounter] event=%s tick=%llu level=%d phase=%u health=%d player=%s visit=%u\n",name,static_cast<unsigned long long>(tick),int(data_0209f2f8),phase,p?p->GetHealth():-1,pc_player_state_name(p),visit);std::fflush(stderr);};
    if(phase==4 && cycle) {
        if(visit==2)return controls();
        if(!replay_lava_bridge_reentered || data_0209f2f8!=12)return false;
        auto *piano=static_cast<daPiano_c *>(dActor_c::FindWithActorID(249,nullptr));
        auto *chair=static_cast<daChair_c *>(dActor_c::FindWithActorID(326,nullptr));
        if(!piano || !chair || piano->aliveState!=1 || chair->aliveState!=1)return controls();
        std::fprintf(stderr,"[furniture reset] tick=%llu old_piano=%u new_piano=%u state=%d home=%d,%d,%d old_chair=%u new_chair=%u chair_state=%d chair_pos=%d,%d,%d\n",static_cast<unsigned long long>(tick),first_piano,unsigned(piano->uniqueID),piano->mStateIdx,piano->mHomePos.x,piano->mHomePos.y,piano->mHomePos.z,first_chair,unsigned(chair->uniqueID),chair->mState,chair->mPosX,chair->mPosY,chair->mPosZ);
        std::fflush(stderr);phase=0;visit=2;began=0;safe_at=0;
    }
    if(!phase) {
        if(data_0209f2f8!=12 || !p)return false;
        auto *piano=static_cast<daPiano_c *>(dActor_c::FindWithActorID(249,nullptr));
        if(!piano || piano->aliveState!=1 || piano->mStateIdx!=1)return false;
        if(visit==1) {
            first_piano=piano->uniqueID;
            if(auto *chair=dActor_c::FindWithActorID(326,nullptr))first_chair=chair->uniqueID;
        }
        phase=1;began=tick;event("attack-retreat");
    }
    if(data_0209f2f8!=12 || !p || p->aliveState!=1) {
        if(phase!=5){phase=5;event("failed-course-exit");}
        return controls();
    }
    if(tick-began>2000 && phase<3){phase=5;event("retreat-timeout");}
    if(phase>=3) {
        if(phase==3 && tick-safe_at>=360 && !p->mIsAirborne && !p->mIsNoControl && !p->mIsControlDisabled) {
            phase=4;event("recovery-verified");
            if(cycle){replay_furniture_complete=true;replay_course_route_complete=true;}
        }
        return controls();
    }
    if(p->mIsNoControl || p->mIsControlDisabled)return controls();
    const double tx=(phase==1?-600:200)*4096.0,tz=1425*4096.0;
    const double dx=tx-p->mPosX,dz=tz-p->mPosZ;
    if(std::hypot(dx,dz)<70*4096.0 && !p->mIsAirborne) {
        if(phase==1){phase=2;event("room-clear");}
        else {phase=3;safe_at=tick;event("safe-hall");}
        return controls();
    }
    const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
    return controls(static_cast<int16_t>(std::sin(angle)*30000),static_cast<int16_t>(-std::cos(angle)*30000));
}
// Opt-in QA driver: observes the original puzzle and submits normal pad input.
static bool replay_book_puzzle() {
    if(!std::getenv("SM64DS_PC_TEST_BOOK_PUZZLE") || !replay_course_route_complete || data_0209f2f8!=12)return false;
    const char *reward_route=std::getenv("SM64DS_PC_TEST_BOOK_REWARD_ROUTE");
    if(replay_book_puzzle_complete && reward_route && *reward_route)return false;
    auto *p=static_cast<Player *>(data_0209f394[0]);if(!p)return false;
    static unsigned index=0,phase=0;
    static uint64_t began=0,hit_tick=0;
    const auto tick=ntr::rt_frame();if(!began)began=tick;
    auto controls=[&](uint16_t b=0,int16_t x=0,int16_t y=0){ntr::input_test_controls(true,b,x,y);return true;};
    if(index>=3) {
        auto *shelf=static_cast<daTrsTrap_c *>(dActor_c::FindWithActorID(158,nullptr));
        if(shelf && shelf->aliveState==1)return controls();
        if(!replay_book_puzzle_complete) {
            replay_book_puzzle_complete=true;
            std::fprintf(stderr,"[book puzzle replay] complete tick=%llu shelf=removed\n",static_cast<unsigned long long>(tick));
            std::fflush(stderr);
            if(reward_route && *reward_route) {
                replay_course_route_waypoint=0;
                replay_course_route_complete=false;
                return false;
            }
        }
        return controls();
    }
    if(tick-began>1800)return controls();
    daBook_c *book=nullptr;
    for(auto *a=dActor_c::FindWithActorID(213,nullptr);a;a=dActor_c::FindWithActorID(213,a))
        if(a->aliveState==1 && a->param1==index)book=static_cast<daBook_c *>(a);
    if(!book)return controls();
    if(phase==1 && (book->mState==9 || book->mState==10)) {
        phase=2;hit_tick=tick;
        std::fprintf(stderr,"[book puzzle replay] hit index=%u tick=%llu state=%d\n",index,static_cast<unsigned long long>(tick),book->mState);
    }
    if(phase==2) {
        if(tick-hit_tick>80 && !p->mIsAirborne){++index;phase=0;}
        return controls();
    }
    double tx=book->mPosX,tz=(phase==0?-180:-20)*4096.0;
    const double dx=tx-p->mPosX,dz=tz-p->mPosZ,dist=std::hypot(dx,dz);
    if(phase==0 && dist<25*4096.0 && !p->mIsAirborne){phase=1;return controls();}
    const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
    const double mag=dist<20*4096.0?0:12000;
    uint16_t buttons=0;
    if(phase==1) {
        if(book->mPosY-p->mPosY>110*4096 && !p->mIsAirborne && tick%100<10)buttons|=2;
        if(tick%40<8)buttons|=1;
    }
    return controls(buttons,static_cast<int16_t>(std::sin(angle)*mag),static_cast<int16_t>(-std::cos(angle)*mag));
}
// Opt-in input-only lift QA. Observe native stops/rider rearming; never move
// actors or force a lift state to make the round trip pass.
// Opt-in input-only orbit: native enemy behavior decides defeat and rewards.
static bool replay_big_mri_approach() {
    if(!std::getenv("SM64DS_PC_TEST_BIG_MRI_APPROACH") || !std::getenv("SM64DS_PC_AUTOMATION_ONLY") || !replay_course_route_complete)return false;
    auto *p=static_cast<Player *>(data_0209f394[0]);
    if(!p || data_0209f2f8!=12)return false;
    static unsigned phase=0;static uint64_t began=0,kick=0;
    const auto tick=ntr::rt_frame();const char *state=pc_player_state_name(p);
    if(data_0209d660) {if(phase==0)began=0;ntr::input_test_controls(true,tick%45<3?1:0,0,0);return true;}
    static bool flower_ready=false;
    static uint64_t flower_jump=0,flower_next=0;
    if(p->param1==1 && !flower_ready) {
        if(p->mIsVanish) {flower_ready=true;std::fprintf(stderr,"[big mri approach] flower acquired tick=%llu\n",static_cast<unsigned long long>(tick));}
        else {
            if(!p->mIsAirborne && tick>=flower_next && (!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main"))) {flower_jump=tick+20;flower_next=tick+100;}
            ntr::input_test_controls(true,tick<flower_jump?2:0,0,0);return true;
        }
    }
    if(!began)began=tick;
    // Luigi's native air-wall handler rebounds instead of entering Mario's
    // wall slide. Use his ordinary crouch/backflip input to reach the ledge.
    if(phase==0 && p->param1==1) {
        if(p->mIsAirborne) {phase=1;kick=tick;}
        else {
            uint16_t held=0x100; // Physical DS R; the game maps it to crouch.
            if(!std::strcmp(state,"St_Crouch_Main"))held|=2;
            ntr::input_test_controls(true,held,0,0);return true;
        }
    }
    if(phase==0 && !std::strcmp(state,"St_WallSlide_Main")){phase=1;kick=tick;}
    if(phase==1 && !p->mIsAirborne && p->mPosY>1600*4096){phase=2;}
    if(phase==2 && p->mAreaId==4 && p->mPosY>1600*4096){phase=3;}
    if(phase==3 && std::getenv("SM64DS_PC_TEST_KING_BOO_PAINTING")) {
        auto *painting=dActor_c::FindWithActorID(307,nullptr);
        if(!painting || painting->mAreaId!=4 || p->mIsNoControl || p->mIsControlDisabled) {
            ntr::input_test_controls(true,0,0,0);
            return true;
        }
        const double dx=double(painting->mPosX)-p->mPosX;
        const double dz=double(painting->mPosZ)+80*4096-p->mPosZ;
        const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        static uint64_t jump_at=0;
        if(!jump_at && !p->mIsAirborne && std::hypot(dx,dz)<260*4096.0) {
            jump_at=tick;
            std::fprintf(stderr,"[native King Boo painting] jump tick=%llu uid=%u\n",
                         static_cast<unsigned long long>(tick),painting->uniqueID);
        }
        ntr::input_test_controls(true,jump_at && tick-jump_at<48?chomp_replay_button(2):0,
                                 static_cast<int16_t>(std::sin(angle)*24000),
                                 static_cast<int16_t>(-std::cos(angle)*24000));
        return true;
    }
    if(phase==3 && p->mPosX < 20*4096){phase=4;}
    if(phase==4 && p->mPosZ < -200*4096){phase=5;}
    if(phase==5 && p->mPosX > 1000*4096){phase=6;}
    if(!std::strcmp(state,"St_DeadHit_Main")) {
        ntr::input_test_controls(true,0,0,0);
        return true;
    }
    double tx=3600,tz=250;
    uint16_t buttons=2048;
    if(phase==0 && tick-began>=6 && tick-began<14)buttons|=2;
    if(phase==1){tx=2500;tz=350;if(tick-kick<40)buttons|=2;}
    if(phase==2){tx=1900;tz=475;}
    if(phase==3){tx=-100;tz=475;}
    if(phase==4){tx=-100;tz=-300;}
    if(phase==5){tx=1300;tz=-350;}
    if(phase==6) {
        auto *eye=static_cast<daEykn_c *>(dActor_c::FindWithActorID(263,nullptr));
        if(!eye || eye->mAreaId!=p->mAreaId) {
            ntr::input_test_controls(true,0,0,0);
            return true;
        }
        if(eye->mStateID==2) {
            phase=7;
            std::fprintf(stderr,"[big mri combat] confirmed defeat tick=%llu uid=%u\n",tick,eye->uniqueID);
        } else if(p->mIsVanish || eye->mStateID==0) {
            // The original eye does not track an invisible player. Brake at
            // the room entrance, clear of its body, until normal tracking.
            const double dx=985*4096.0-p->mPosX,dz=-350*4096.0-p->mPosZ;
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            const double magnitude=std::hypot(dx,dz)>35*4096.0?13000:0;
            if(tick%120==0)std::fprintf(stderr,"[big mri combat] waiting tick=%llu vanish=%u state=%u\n",
                                       tick,unsigned(p->mIsVanish),unsigned(eye->mStateID));
            ntr::input_test_controls(true,0,static_cast<int16_t>(std::sin(angle)*magnitude),
                                     static_cast<int16_t>(-std::cos(angle)*magnitude));
            return true;
        } else {
            const double angle=std::atan2(double(p->mPosX-eye->mPosX),double(p->mPosZ-eye->mPosZ))+0.45;
            tx=eye->mPosX/4096.0+300*std::sin(angle);
            tz=eye->mPosZ/4096.0+300*std::cos(angle);
        }
    }
    if(phase==7) {
        int16_t sx=0,sy=0;uint16_t held=0;
        static uint64_t jump_end=0,next_jump=0;
        for(auto *a=dActor_c::FindWithActorID(178,nullptr);a;a=dActor_c::FindWithActorID(178,a)) {
            auto *star=static_cast<daStar_c *>(a);
            if(a->aliveState!=1 || (a->param1&15)!=6 || a->mAreaId!=4 || star->mState!=4)continue;
            const double dx=double(a->mPosX)-p->mPosX,dz=double(a->mPosZ)-p->mPosZ;
            const double distance=std::hypot(dx,dz)/4096.0;
            if(distance>25) {
                const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                sx=static_cast<int16_t>(std::sin(angle)*18000);sy=static_cast<int16_t>(-std::cos(angle)*18000);
            }
            if(distance<220 && !p->mIsAirborne && tick>=next_jump && !p->mIsNoControl) {jump_end=tick+40;next_jump=tick+100;}
            if(tick<jump_end)held|=2;
            if(tick%30==0)std::fprintf(stderr,"[big mri pickup] tick=%llu star=%u distance=%.1f state=%s\n",static_cast<unsigned long long>(tick),a->uniqueID,distance,state);
            break;
        }
        ntr::input_test_controls(true,held,sx,sy);return true;
    }
    int16_t sx=0,sy=0;
    if(phase<7 && tick-began<5000){
        const double a=std::atan2(tx*4096-p->mPosX,tz*4096-p->mPosZ)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        sx=static_cast<int16_t>(std::sin(a)*32767);sy=static_cast<int16_t>(-std::cos(a)*32767);
    }else buttons=0;
    if(tick%30==0 || (buttons&2))std::fprintf(stderr,"[big mri approach] tick=%llu phase=%u area=%d player=%s pos=%d,%d,%d air=%d buttons=%x\n",static_cast<unsigned long long>(tick),phase,int(p->mAreaId),state,p->mPosX,p->mPosY,p->mPosZ,int(p->mIsAirborne),unsigned(buttons));
    ntr::input_test_controls(true,buttons,sx,sy);return true;
}
static bool replay_mri_circle() {
    if(!std::getenv("SM64DS_PC_TEST_MRI_CIRCLE") || !std::getenv("SM64DS_PC_AUTOMATION_ONLY") || !replay_course_route_complete)return false;
    auto *p=static_cast<Player *>(data_0209f394[0]);
    if(!p || data_0209f2f8!=12)return false;
    static uint64_t began=0;static bool dying=false,wasReentered=false,firstRewardRemoved=false,reentryRewardRemoved=false;static int rewardX=0,rewardZ=0;static unsigned rewardID=0;
    if(replay_lava_bridge_reentered && !wasReentered){began=0;dying=false;rewardX=rewardZ=0;rewardID=0;wasReentered=true;std::fprintf(stderr,"[mri orbit] reset after course reentry\n");}
    if((wasReentered && reentryRewardRemoved) || (!wasReentered && firstRewardRemoved))return false;
    auto tick=ntr::rt_frame();
    if(!began){began=tick;std::fprintf(stderr,"[mri orbit] start tick=%llu\n",static_cast<unsigned long long>(tick));}
    auto *eye=static_cast<daEykn_c *>(dActor_c::FindWithActorID(262,nullptr));
    while(eye && (eye->mAreaId!=p->mAreaId || eye->aliveState!=1))eye=static_cast<daEykn_c *>(dActor_c::FindWithActorID(262,eye));
    if(eye && eye->mStateID==2 && !dying){dying=true;rewardX=eye->mPosX;rewardZ=eye->mPosZ;std::fprintf(stderr,"[mri orbit] dying tick=%llu circle=%d\n",static_cast<unsigned long long>(tick),eye->mCircleAngle);}
    double dx=0,dz=0;
    if(eye && !dying && tick-began<1800){
        const double angle=std::atan2(double(p->mPosX-eye->mPosX),double(p->mPosZ-eye->mPosZ))+0.55;
        dx=eye->mPosX+160*4096.0*std::sin(angle)-p->mPosX;
        dz=eye->mPosZ+160*4096.0*std::cos(angle)-p->mPosZ;
    }else if(!eye && dying){
        if(rewardID && !dActor_c::FindWithID(rewardID)){
            auto &finished=wasReentered?reentryRewardRemoved:firstRewardRemoved;
            finished=true;
            std::fprintf(stderr,"[mri orbit] reward-removed tick=%llu visit=%u uid=%u\n",static_cast<unsigned long long>(tick),wasReentered?2u:1u,rewardID);
            std::fflush(stderr);
            return false;
        }
        auto *coin=dActor_c::FindWithActorID(290,nullptr);
        // Coins can change to the shared area (-1) after initialization.
        // Retain the selected reward identity rather than rejecting that move.
        while(coin && (coin->aliveState!=1 || (coin->mAreaId>=0 && coin->mAreaId!=p->mAreaId) || (coin->param1&255)!=2 ||
              std::hypot(double(coin->mPosX-rewardX),double(coin->mPosZ-rewardZ))>400*4096.0 ||
              (rewardID && coin->uniqueID!=rewardID)))coin=dActor_c::FindWithActorID(290,coin);
        if(coin && !rewardID){rewardID=coin->uniqueID;std::fprintf(stderr,"[mri orbit] reward tick=%llu uid=%u\n",static_cast<unsigned long long>(tick),rewardID);}
        if(coin){dx=coin->mPosX-p->mPosX;dz=coin->mPosZ-p->mPosZ;}
    }
    int16_t sx=0,sy=0;
    if(std::hypot(dx,dz)>20*4096.0){const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;sx=static_cast<int16_t>(std::sin(a)*32767);sy=static_cast<int16_t>(-std::cos(a)*32767);}
    if(dying && tick%10==0){auto *r=rewardID?dActor_c::FindWithID(rewardID):nullptr;std::fprintf(stderr,"[mri pickup probe] tick=%llu eye=%u area=%d reward=%u alive=%d area=%d param=%u dx=%.0f dz=%.0f stick=%d,%d\n",static_cast<unsigned long long>(tick),eye?unsigned(eye->uniqueID):0,int(p->mAreaId),rewardID,r?int(r->aliveState):-1,r?int(r->mAreaId):-1,r?unsigned(r->param1):0,dx,dz,int(sx),int(sy));}
    ntr::input_test_controls(true,sx||sy?2048:0,sx,sy);return true;
}

// Test the original cap recovery using only camera-relative stick input.
static bool replay_blizzard_cap() {
    const char *automation = std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    const char *mode = std::getenv("SM64DS_PC_TEST_BLIZZARD_CAP");
    if (!automation || std::strcmp(automation, "1") ||
        !mode || data_0209f2f8 != 19 || !replay_course_route_complete)
        return false;

    auto *player = static_cast<Player *>(data_0209f394[0]);
    if (!player || player->aliveState != 1) return false;
    static uint64_t began = 0;
    static unsigned cap_id = 0;
    static bool released = false;
    static bool second_visit = false;
    const auto tick = ntr::rt_frame();
    if (*mode == '2' && replay_lava_bridge_reentered && !second_visit) {
        began = 0;
        cap_id = 0;
        released = false;
        second_visit = true;
    }
    if (!SaveData::HasPlayerLostCap()) {
        if (began && !released) return false;
        if (began) {
            std::fprintf(stderr, "[native Blizzard cap replay] recovered tick=%llu cap=%u\n",
                         static_cast<unsigned long long>(tick), cap_id);
            released = false;
        }
        return false;
    }
    if (!began) began = tick;
    if (tick - began > 3000) return false;

    auto *carrier = static_cast<daSnowman_c *>(dActor_c::FindWithActorID(223, nullptr));
    while (carrier && (carrier->aliveState != 1 || carrier->mType != 2))
        carrier = static_cast<daSnowman_c *>(dActor_c::FindWithActorID(223, carrier));
    if (!cap_id && carrier) cap_id = carrier->mCapUniqueID;
    if (!released && cap_id && (!carrier || !carrier->mCapUniqueID)) {
        released = true;
        std::fprintf(stderr, "[native Blizzard cap replay] released tick=%llu cap=%u\n",
                     static_cast<unsigned long long>(tick), cap_id);
    }
    const auto *cap = cap_id ? dActor_c::FindWithID(cap_id) : nullptr;
    double dx = 0, dz = 0;
    if (!released && carrier) {
        const double bearing = std::atan2(double(player->mPosX - carrier->mPosX),
                                         double(player->mPosZ - carrier->mPosZ)) + 0.55;
        dx = carrier->mPosX - player->mPosX + 185 * 4096.0 * std::sin(bearing);
        dz = carrier->mPosZ - player->mPosZ + 185 * 4096.0 * std::cos(bearing);
    } else if (released && cap && cap->aliveState == 1) {
        dx = cap->mPosX - player->mPosX;
        dz = cap->mPosZ - player->mPosZ;
    }
    if (tick % 15 == 0)
        std::fprintf(stderr, "[native Blizzard cap replay] sample tick=%llu cap=%u released=%d lean=%d timer=%d\n",
                     static_cast<unsigned long long>(tick), cap_id, int(released),
                     carrier ? carrier->mInitAngleY : 0, carrier ? carrier->mTimer : 0);
    int16_t x = 0, y = 0;
    if (std::hypot(dx, dz) > 18 * 4096.0) {
        const double angle = std::atan2(dx, dz) - GetAngleToCamera(0) * 6.283185307179586 / 65536.0;
        const double magnitude = released ? 17000 : 32767;
        x = static_cast<int16_t>(std::sin(angle) * magnitude);
        y = static_cast<int16_t>(-std::cos(angle) * magnitude);
    }
    ntr::input_test_controls(true, x || y ? 2048 : 0, x, y);
    return true;
}

extern "C" bool pc_camera_on_vertical_lift(const Player *rider) {
    auto *player=static_cast<Player *>(data_0209f394[0]);
    if(!player || player!=rider || player->mIsAirborne || !player->mMeshClsn.IsOnGround())return false;
    const auto *floor=static_cast<dBgPi *>(player->mMeshClsn.GetFloorResult());
    const auto *owner=floor && floor->colliderIdx<24 ? floor->owner : nullptr;
    return owner && (owner->actorID==32 || owner->actorID==33 || owner->actorID==131);
}

extern "C" void pc_camera_clear_firesea_floor(int32_t *view) {
    const auto clampAboveFloor = [](int32_t *point, int32_t clearance) {
        // Start above the eye or target so this also finds the moving deck
        // when the uncorrected camera pose has already dipped through it.
        const Vector3 origin{point[0], point[1] + 1200 * 4096, point[2]};
        dBgCh_Gnd probe;
        probe.SetObjAndPos(origin, nullptr);
        probe.mProbeHeight = 1400 * 4096;
        if (!probe.DetectClsn() || !probe.owner || probe.owner->actorID != 166)
            return INT32_MIN;
        const int32_t height = probe.clsnY;
        point[1] = (std::max)(point[1], height + clearance);
        return height;
    };

    // Resolve the view after both preset and free camera adjustments. Probe
    // the authored surface at the two X/Z positions, including its outer rim.
    // Keeping the aim point above the floor avoids looking through the slope.
    const int32_t originalEyeY = view[4], originalTargetY = view[1];
    const int32_t eyeFloorY = clampAboveFloor(view + 3, 160 * 4096);
    const int32_t targetFloorY = clampAboveFloor(view, 100 * 4096);
    if (std::getenv("SM64DS_PC_CAMERA_ZOOM_TRACE")) {
        const auto tick = ntr::rt_frame();
        static uint64_t lastLogged = UINT64_MAX;
        if (tick % 5 == 0 && tick != lastLogged) {
            lastLogged = tick;
            std::fprintf(stderr,
                "[firesea camera floor] tick=%llu eye=%d,%d,%d base_y=%d floor_y=%d "
                "target=%d,%d,%d base_target_y=%d target_floor_y=%d\n",
                static_cast<unsigned long long>(tick), view[3], view[4], view[5],
                originalEyeY, eyeFloorY, view[0], view[1], view[2], originalTargetY, targetFloorY);
        }
    }
}

static bool replay_udlift_return() {
    static unsigned first_uid=0,visit=1;
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!automation || !*automation || *automation=='0' ||
       !std::getenv("SM64DS_PC_TEST_UDLIFT_RETURN") || !replay_course_route_complete)return false;
    static unsigned phase=0;
    static uint64_t began=0,off_at=0,reboard_at=0;
    const auto tick=ntr::rt_frame();
    auto *p=static_cast<Player *>(data_0209f394[0]);
    const bool hmc=std::getenv("SM64DS_PC_TEST_HMC_LIFT_RETURN")!=nullptr;
    auto *lift=static_cast<daUdlift_c *>(dActor_c::FindWithActorID(hmc?33:32,nullptr));
    auto controls=[&](int16_t x=0,int16_t y=0,uint16_t buttons=0){ntr::input_test_controls(true,buttons,x,y);return true;};
    auto event=[&](const char *name){
        std::fprintf(stderr,"[udlift return] event=%s tick=%llu phase=%u lift=%u state=%d bottom=%u armed=%u rider=%u player=%s pos=%d,%d,%d\n",
            name,static_cast<unsigned long long>(tick),phase,lift?unsigned(lift->uniqueID):0,lift?lift->mState:-1,
            lift?unsigned(lift->mIsAtBottom):0,lift?unsigned(lift->mIsArmed):0,
            lift&&lift->mRider?unsigned(lift->mRider->uniqueID):0,pc_player_state_name(p),
            p?p->mPosX:0,p?p->mPosY:0,p?p->mPosZ:0);std::fflush(stderr);
    };
    if(lift && lift->aliveState==1 && data_0209f2f8==(hmc?13:12)) {
        if(!first_uid)first_uid=lift->uniqueID;
        else if(visit==1 && lift->uniqueID!=first_uid && replay_lava_bridge_reentered) {
            visit=2;phase=0;began=0;off_at=0;reboard_at=0;
            replay_udlift_return_complete=false;event("fresh-lift-reentry");
        }
    }
    if(!began){began=tick;event("wait-bottom");}
    if(phase==5 && visit==1 && std::getenv("SM64DS_PC_TEST_LAVA_BRIDGE_LIFECYCLE"))return false;
    if(phase>=5)return controls();
    if(data_0209f2f8!=(hmc?13:12) || !p || !lift || p->aliveState!=1 || lift->aliveState!=1){
        phase=6;event("failed-actor-or-course");return controls();
    }
    if(tick-began>2400){phase=6;event("failed-timeout");return controls();}
    if(p->mIsNoControl || p->mIsControlDisabled)return controls();
    if(phase==0) {
        if((hmc?!lift->mIsAtBottom:lift->mIsAtBottom) && lift->mState==3 && lift->mRider==p && !p->mIsAirborne){phase=1;event(hmc?"top-arrived":"bottom-arrived");}
        else return controls();
    }
    if(phase==1 && !p->mIsAirborne && !lift->mRider && lift->mIsArmed &&
       (hmc || p->mPosY<lift->mBottomY-30*4096)) {
        phase=2;off_at=tick;event("dismounted-rearmed");return controls();
    }
    if(phase==2) {
        if(tick-off_at<45)return controls();
        phase=3;reboard_at=tick;event("reboard");
    }
    if(phase==3 && (hmc?lift->mState==2:lift->mState==1) && lift->mRider==p){phase=4;event(hmc?"downward-started":"upward-started");}
    if(phase==4) {
        if((hmc?lift->mIsAtBottom:!lift->mIsAtBottom) && lift->mState==3 && (hmc || lift->mPosY==lift->mTopY) &&
           lift->mRider==p && !p->mIsAirborne){phase=5;replay_udlift_return_complete=true;event(hmc?"bottom-arrived":"top-arrived");}
        return controls();
    }
    const double tx=phase==1?(hmc?-2800:-2925):lift->mPosX/4096.0;
    const double tz=phase==1?(hmc?1358:5000):lift->mPosZ/4096.0;
    const double dx=tx-p->mPosX/4096.0,dz=tz-p->mPosZ/4096.0,dist=std::hypot(dx,dz);
    if(dist<18)return controls();
    const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
    const double mag=dist<80?14000:24000;
    return controls(static_cast<int16_t>(std::sin(angle)*mag),static_cast<int16_t>(-std::cos(angle)*mag),
        phase==3 && tick-reboard_at>=6 && tick-reboard_at<14?2:0);
}
// Input-only Rainbow Ride QA: use the native crouch/long-jump sequence to
// catch the moving carpet after climbing the authored stone obstacle.
static bool replay_carpet_reboard() {
    if(!std::getenv("SM64DS_PC_AUTOMATION_ONLY") || !std::getenv("SM64DS_PC_TEST_CARPET_REBOARD") ||
       !replay_course_route_complete || data_0209f2f8!=28)return false;
    const auto courseTick=replay_rainbow_course_tick();
    if(courseTick<2400){
        if(!replay_rainbow_course_ready)return false;
        // Retain the accepted ordinary jump edges onto the stone obstacle.
        const bool jump=courseTick==2290 || (courseTick>=2350 && courseTick<=2375 && courseTick%5==0);
        ntr::input_test_controls(true,jump?2:0,0,0);return true;
    }
    auto *p=static_cast<Player *>(data_0209f394[0]);
    daObjRcCarpet_c *carpet=nullptr;
    for(auto *a=dActor_c::FindWithActorID(130,nullptr);a;a=dActor_c::FindWithActorID(130,a))
        if(a->param1==1536){carpet=static_cast<daObjRcCarpet_c *>(a);break;}
    if(!p || !carpet)return false;
    static unsigned phase=0;static uint64_t began=0,launch=0;
    static unsigned carpetUid=0;
    if(carpetUid!=carpet->uniqueID){carpetUid=carpet->uniqueID;phase=0;began=launch=0;}
    const auto tick=ntr::rt_frame();const char *state=pc_player_state_name(p);
    if(!began)began=tick;
    uint16_t buttons=0;int16_t sx=0,sy=0;
    auto event=[&](const char *name){std::fprintf(stderr,"[carpet reboard] %s tick=%llu phase=%u player=%s pos=%d,%d,%d speed=%d carpet=%d,%d,%d node=%d ridden=%u\n",name,static_cast<unsigned long long>(tick),phase,state,p->mPosX,p->mPosY,p->mPosZ,p->mHorzSpeed,carpet->mPosX,carpet->mPosY,carpet->mPosZ,carpet->mCurrPathNode,unsigned(carpet->mAfterClsnRan));};
    if(phase<4 && tick-began>600){phase=5;event("timeout");}
    if(phase==0 && !p->mIsAirborne && !std::strcmp(state,"St_Wait_Main")){phase=1;event("runway");}
    if(phase==1 && !p->mIsAirborne && p->mPosX>6050*4096 && p->mHorzSpeed>0xa000){phase=2;launch=tick;event("crouch");}
    if(phase==2){
        if(!std::strcmp(state,"St_Walk_Main"))buttons=0x100;
        else if(!std::strcmp(state,"St_Crouch_Main"))buttons=0x102;
        if(!std::strcmp(state,"St_LongJump_Main")){phase=3;event("long-jump");}
        else if(tick-launch>24){phase=5;event("failed-launch");}
    }
    if(phase==3 && !p->mIsAirborne && carpet->mAfterClsnRan){phase=4;event("reboarded");}
    if(phase==4 && carpet->mCurrPathNode==12 && carpet->mPosX<4600*4096){phase=6;event("exit-runway");}
    if(phase==6 && !p->mIsAirborne && p->mPosX-carpet->mPosX< -100*4096 && p->mHorzSpeed>0xa000){phase=7;launch=tick;event("exit-crouch");}
    if(phase==7){
        if(!std::strcmp(state,"St_Walk_Main"))buttons=0x100;
        else if(!std::strcmp(state,"St_Crouch_Main"))buttons=0x102;
        if(!std::strcmp(state,"St_LongJump_Main")){phase=8;event("exit-long-jump");}
        else if(tick-launch>24){phase=5;event("failed-exit-launch");}
    }
    if(phase==8 && !p->mIsAirborne && p->mPosY< -1000*4096 && std::abs(p->mPosX-3100*4096)<350*4096){phase=9;event("landed-platform");}
    if(phase>=1 && phase<=3 || phase>=6 && phase<=8){
        // Wario retains westward speed longer on this transfer. Aim farther
        // inside the bank so ordinary air steering brakes before its far edge.
        const double exitX=p->mCharacter==2?3300:3100;
        const double dx=phase>=6?exitX-p->mPosX/4096.0:(phase==1?1000:carpet->mPosX/4096.0-p->mPosX/4096.0);
        const double dz=phase>=6?-36-p->mPosZ/4096.0:(phase==1?0:carpet->mPosZ/4096.0-p->mPosZ/4096.0);
        const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        sx=static_cast<int16_t>(std::sin(angle)*32700);sy=static_cast<int16_t>(-std::cos(angle)*32700);
    }
    if(tick%20==0)event("sample");
    ntr::input_test_controls(true,buttons,sx,sy);return true;
}
// Ordinary-input QA for the original upper-castle course entrance.
static bool replay_rainbow_castle_entry() {
    if(!std::getenv("SM64DS_PC_AUTOMATION_ONLY") || !std::getenv("SM64DS_PC_TEST_RAINBOW_CASTLE_ENTRY"))return false;
    auto *p=static_cast<Player *>(data_0209f394[0]);
    static unsigned phase=0;static uint64_t began=0,launch=0,rimJump=0;
    const auto tick=ntr::rt_frame();const char *state=p?pc_player_state_name(p):"none";
    auto event=[&](const char *name){std::fprintf(stderr,"[rainbow castle entry] %s tick=%llu phase=%u level=%d player=%s pos=%d,%d,%d\n",name,static_cast<unsigned long long>(tick),phase,int(data_0209f2f8),state,p->mPosX,p->mPosY,p->mPosZ);};
    uint16_t buttons=0;int16_t sx=0,sy=0;
    auto controls=[&](){ntr::input_test_controls(true,buttons,sx,sy);return true;};
    unsigned selected=0,selectionPhase=0,mode=0,confirmed=0,ready=0;
    if(phase && pc_star_select_status(&selected,&selectionPhase,&mode,&confirmed,&ready)){
        static bool seen=false;if(!seen){seen=true;std::fprintf(stderr,"[rainbow castle entry] original-selector tick=%llu\n",static_cast<unsigned long long>(tick));}
        if(ready && !confirmed && tick%20<3)buttons=selected==0 && (selectionPhase==2 || mode==2)?1:0x20;
        return controls();
    }
    if(!p)return false;
    if(phase && data_0209f2f8==28){
        const char *courseRoute=std::getenv("SM64DS_PC_TEST_RAINBOW_ENTRY_COURSE_ROUTE");
        if(phase!=3 && !p->mIsNoControl && !p->mIsControlDisabled){
            phase=3;event("original-course-entered");
            if(courseRoute && *courseRoute){
                replay_rainbow_course_ready=tick;
                replay_course_route_waypoint=0;replay_course_route_complete=false;
            }
        }
        return phase==3 && courseRoute && *courseRoute ? false : controls();
    }
    if(data_0209f2f8!=5 || !replay_course_route_complete)return false;
    if(phase==3){phase=0;began=launch=rimJump=0;} // Fresh original entrance after Exit Course.
    if(!began){began=tick;event("approach-ready");}
    auto aim=[&](double x,double z,int magnitude){const double a=std::atan2(x-p->mPosX/4096.0,z-p->mPosZ/4096.0)-GetAngleToCamera(0)*6.283185307179586/65536.0;sx=static_cast<int16_t>(std::sin(a)*magnitude);sy=static_cast<int16_t>(-std::cos(a)*magnitude);};
    // Wario cannot use Luigi's higher backflip. This opt-in pilot uses only
    // ordinary jump edges and steering; the retail combo rules decide the move.
    if(phase==0 && p->mCharacter==2 && std::getenv("SM64DS_PC_TEST_RAINBOW_WARIO_TRIPLE")){
        phase=10;event("wario-combo-ready");
    }
    auto warioEvent=[&](const char *name){event(name);std::fprintf(stderr,
        "[wario jump input] tick=%llu phase=%u combo=%u timer=%u speed=%d vertical=%d airborne=%u\n",
        static_cast<unsigned long long>(tick),phase,unsigned(p->mJumpComboStage),
        unsigned(p->mJumpComboTimer),p->mHorzSpeed,p->mVertSpeed,unsigned(p->mIsAirborne));};
    // Trigger phases keep the button held until the original Player reports
    // airborne. A render frame is not proof that a game input tick consumed it.
    if(phase==10 && !p->mIsAirborne){
        const int heading=static_cast<int>(std::atan2(-2800-p->mPosX/4096.0,1850-p->mPosZ/4096.0)*65536.0/6.283185307179586);
        if(std::abs(static_cast<int16_t>(p->mAngleY-heading))>800)aim(-2800,1850,9000);
        else if(p->mHorzSpeed==0){phase=11;launch=tick;warioEvent("wario-first-request");}
    }
    if(phase==11){
        buttons=2;
        if(p->mIsAirborne){phase=12;launch=tick;warioEvent("wario-first-airborne");}
    }else if(phase==12){
        buttons=p->mVertSpeed>=0?2:0;
        if(!p->mIsAirborne){phase=13;launch=tick;buttons=0;warioEvent("wario-first-land");}
    }else if(phase==13){
        aim(-2800,1850,30000);buttons=tick-launch>=4?2:0;
        if(p->mIsAirborne){phase=14;launch=tick;warioEvent("wario-second-airborne");}
    }else if(phase==14){
        // Keep running toward the ledge through the whole second jump. The
        // previous midair reversal discarded the speed required for stage 2.
        aim(-2800,1850,30000);buttons=p->mVertSpeed>=0?2:0;
        if(!p->mIsAirborne){phase=15;launch=tick;buttons=0;warioEvent("wario-second-land");}
    }else if(phase==15){
        aim(-2800,1850,30000);buttons=tick-launch>=4?2:0;
        if(p->mIsAirborne){
            phase=p->mJumpComboStage==2?16:4;launch=tick;
            warioEvent(phase==16?"wario-triple-jump":"wario-combo-rejected");
        }
    }else if(phase==16){
        buttons=p->mVertSpeed>=0?2:0;
        if(std::hypot(-2800-p->mPosX/4096.0,1850-p->mPosZ/4096.0)>35)aim(-2800,1850,30000);
        const bool ledge=!std::strcmp(state,"St_LedgeGrab_Main") || !std::strcmp(state,"St_LedgeHang_Main");
        if(!p->mIsAirborne && !ledge){
            phase=p->mGroundY>2800*4096?2:4;buttons=0;sx=sy=0;
            warioEvent(phase==2?"wario-ledge-landed":"wario-ledge-missed");
        }
    }
    if(phase==0){
        const double dx=p->mPosX/4096.0+2800,dz=p->mPosZ/4096.0-1850;
        const int heading=static_cast<int>(std::atan2(dx,dz)*65536.0/6.283185307179586);
        if(std::abs(static_cast<int16_t>(p->mAngleY-heading))>800)aim(p->mPosX/4096.0+dx,p->mPosZ/4096.0+dz,9000);
        else if(!p->mIsAirborne && p->mHorzSpeed==0)buttons=!std::strcmp(state,"St_Crouch_Main")?0x102:0x100;
        if(p->mState==&data_ov002_0211052c){phase=1;launch=tick;event("ledge-backflip");}
    }
    if(phase==1){buttons=2;if(std::hypot(-2800-p->mPosX/4096.0,1850-p->mPosZ/4096.0)>35)aim(-2800,1850,26000);
        if(tick-launch>20 && !p->mIsAirborne){phase=p->mGroundY>2800*4096?2:4;buttons=0;sx=sy=0;event(phase==2?"ledge-landed":"ledge-missed");}}
    if(phase==2){aim(-3350,1850,16000);
        if(!std::strcmp(state,"St_OnWall_Main") && std::hypot(-3350-p->mPosX/4096.0,1850-p->mPosZ/4096.0)<300){phase=5;sx=sy=0;event("rim-braking");}}
    if(phase==5 && !std::strcmp(state,"St_Wait_Main") && p->mHorzSpeed==0){phase=6;rimJump=tick;event("rim-jump");}
    // The EXIT placement lies on the rim; original KCL's pit floor is
    // inside it at x=-3300,z=1700, two hundred units below the rim.
    if(phase==6){if(tick-rimJump<40)buttons=2;if(p->mIsAirborne)aim(-3300,1700,16000);}
    if(tick-began>1500 && phase!=3 && phase!=4){phase=4;buttons=0;sx=sy=0;event("timeout");}
    return controls();
}
// Ordinary-input QA for the disc adjacent to the accepted carpet landing.
static bool replay_rainbow_disc() {
    if(!std::getenv("SM64DS_PC_AUTOMATION_ONLY") || !std::getenv("SM64DS_PC_TEST_RAINBOW_DISC") ||
       data_0209f2f8!=28 || replay_rainbow_course_tick()<3600 || !replay_course_route_complete)return false;
    auto *p=static_cast<Player *>(data_0209f394[0]);dActor_c *disc=nullptr;
    for(auto *a=dActor_c::FindWithActorID(129,nullptr);a;a=dActor_c::FindWithActorID(129,a))
        if(a->mPosX>1500*4096 && a->mPosX<2000*4096 && std::abs(a->mPosZ)<100*4096){disc=a;break;}
    if(!p || !disc)return false;
    struct ReplayState { unsigned uid=0; unsigned phase=0; bool westTransfer=false; uint64_t began=0; uint64_t launch=0; uint64_t transfer=0; uint64_t poleJump=0; uint64_t poleAttach=0; uint64_t fenceJump=0; bool reported=false; uint64_t donutReturnStart=0; uint64_t donutReturnFlip=0; bool shelfFacing=false; int tier3Leg=0; uint64_t nextShelfLaunch=0; bool shelfScanDone=false; uint64_t upperRampLaunch=0; uint64_t mazeTopLaunch=0; uint64_t bottomReady=0; uint64_t offJump=0; unsigned bankBrake=0; uint64_t bankReady=0; uint64_t backJump=0; };
    static ReplayState replay;
    if(replay.uid!=disc->uniqueID){replay=ReplayState{};replay.uid=disc->uniqueID;replay_rainbow_lift_return_complete=false;}
    auto &phase=replay.phase;
    auto &westTransfer=replay.westTransfer;
    auto &began=replay.began;
    auto &launch=replay.launch;
    auto &transfer=replay.transfer;
    auto &poleJump=replay.poleJump;
    auto &poleAttach=replay.poleAttach;
    auto &fenceJump=replay.fenceJump;
    auto &reported=replay.reported;
    auto &donutReturnStart=replay.donutReturnStart;
    auto &donutReturnFlip=replay.donutReturnFlip;
    auto &shelfFacing=replay.shelfFacing;
    auto &tier3Leg=replay.tier3Leg;
    auto &nextShelfLaunch=replay.nextShelfLaunch;
    auto &shelfScanDone=replay.shelfScanDone;
    auto &upperRampLaunch=replay.upperRampLaunch;
    auto &mazeTopLaunch=replay.mazeTopLaunch;
    auto &bottomReady=replay.bottomReady;
    auto &offJump=replay.offJump;
    auto &bankReady=replay.bankReady;
    auto &backJump=replay.backJump;
    dActor_c *nextDisc=nullptr;
    const bool southRoute=std::getenv("SM64DS_PC_TEST_RAINBOW_DISC_SOUTH")!=nullptr;
    if(southRoute)
        for(auto *a=dActor_c::FindWithActorID(129,nullptr);a;a=dActor_c::FindWithActorID(129,a))
            if(a->mPosZ>1000*4096 && a->mPosX>0 && a->mPosX<1000*4096){nextDisc=a;break;}
    if(std::getenv("SM64DS_PC_TEST_RAINBOW_DISC_CHAIN"))
        for(auto *a=dActor_c::FindWithActorID(129,nullptr);a;a=dActor_c::FindWithActorID(129,a))
            if(a->mPosZ< -1000*4096 && a->mPosX>0 && a->mPosX<1000*4096){nextDisc=a;break;}
    
    if(westTransfer) for(auto *a=dActor_c::FindWithActorID(129,nullptr);a;a=dActor_c::FindWithActorID(129,a))
        if(a->mPosX<0 && std::abs(a->mPosZ)<100*4096){nextDisc=a;break;}
    const auto tick=ntr::rt_frame(),courseTick=replay_rainbow_course_tick();const char *state=pc_player_state_name(p);
    if(!began)began=tick;
    uint16_t buttons=0;int16_t sx=0,sy=0;
    auto event=[&](const char *name){std::fprintf(stderr,"[rainbow disc] %s tick=%llu phase=%u uid=%u player=%s pos=%d,%d,%d speed=%d\n",name,static_cast<unsigned long long>(tick),phase,disc->uniqueID,state,p->mPosX,p->mPosY,p->mPosZ,p->mHorzSpeed);};
    if(phase<5 && tick-began>650){phase=6;event("timeout");}
    if(phase==0 && p->mPosX>3000*4096){phase=1;event("brake");}
    if(phase==1 && p->mHorzSpeed==0 && !p->mIsAirborne){phase=2;event("runway");}
    if(phase==2 && p->mPosX<2850*4096 && p->mHorzSpeed>0xa000 && !p->mIsAirborne){phase=3;launch=tick;event("crouch");}
    if(phase==3){
        if(!std::strcmp(state,"St_Walk_Main"))buttons=0x100;
        else if(!std::strcmp(state,"St_Crouch_Main"))buttons=0x102;
        if(!std::strcmp(state,"St_LongJump_Main")){phase=4;event("long-jump");}
        else if(tick-launch>24){phase=6;event("failed-launch");}
    }
    if(phase==4 && !p->mIsAirborne && p->mPosX<2200*4096){phase=5;event("landed-candidate");}
    if(phase==5 && nextDisc && courseTick>=4200){phase=7;transfer=tick;event("transfer-runway");}
    if(phase==10 && !westTransfer && courseTick>=5000 && std::getenv("SM64DS_PC_TEST_RAINBOW_DISC_WEST")){
        westTransfer=true;phase=7;transfer=tick;event("west-transfer-runway");
        for(auto *a=dActor_c::FindWithActorID(129,nullptr);a;a=dActor_c::FindWithActorID(129,a))
            if(a->mPosX<0 && std::abs(a->mPosZ)<100*4096){nextDisc=a;break;}
    }
    if(phase>=7 && phase<=9 && tick-transfer>600){phase=6;event("transfer-timeout");}
    const double transferDistance=nextDisc?std::hypot(double(nextDisc->mPosX)-p->mPosX,double(nextDisc->mPosZ)-p->mPosZ)/4096.0:0;
    if(phase==7 && transferDistance<1250 && p->mHorzSpeed>0xa000 && !p->mIsAirborne){phase=8;launch=tick;event("transfer-crouch");}
    if(phase==8){
        if(!std::strcmp(state,"St_Walk_Main"))buttons=0x100;
        else if(!std::strcmp(state,"St_Crouch_Main"))buttons=0x102;
        if(!std::strcmp(state,"St_LongJump_Main")){phase=9;event("transfer-long-jump");}
        else if(tick-launch>24){phase=6;event("failed-transfer-launch");}
    }
    if(phase==9 && !p->mIsAirborne && transferDistance<650){phase=10;event("transfer-landed-candidate");}
    if(phase==10 && southRoute && nextDisc){
        const double dx=nextDisc->mPosX/4096.0-p->mPosX/4096.0,dz=nextDisc->mPosZ/4096.0-p->mPosZ/4096.0;
        if(std::hypot(dx,dz)>80){const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;sx=static_cast<int16_t>(std::sin(a)*12000);sy=static_cast<int16_t>(-std::cos(a)*12000);}
    }
    if(phase==10 && southRoute && courseTick>=5000){phase=37;transfer=tick;event("south-bank-runway");}
    if(phase>=37 && phase<=39){
        const double a=std::atan2(650-p->mPosX/4096.0,2400-p->mPosZ/4096.0)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        sx=static_cast<int16_t>(std::sin(a)*32700);sy=static_cast<int16_t>(-std::cos(a)*32700);
        if(phase==37 && p->mPosZ>1450*4096 && p->mHorzSpeed>0xa000 && !p->mIsAirborne){phase=38;launch=tick;event("south-bank-crouch");}
        if(phase==38){
            if(!std::strcmp(state,"St_Walk_Main"))buttons=0x100;
            else if(!std::strcmp(state,"St_Crouch_Main"))buttons=0x102;
            if(!std::strcmp(state,"St_LongJump_Main")){phase=39;event("south-bank-longjump");}
        }
        if(phase==39 && !p->mIsAirborne && p->mPosZ>2000*4096 && std::abs(p->mPosY+1091*4096)<40*4096){phase=40;buttons=0;sx=sy=0;event("south-bank-landed");}
        if(tick-transfer>700){phase=40;buttons=0;sx=sy=0;event("south-bank-timeout");}
    }
    if(phase==40 && southRoute && courseTick>=6000 && std::getenv("SM64DS_PC_TEST_RAINBOW_POLE")){
        phase=56;transfer=tick;event("pole-approach");
    }
    if(phase>=56 && phase<=59){
        
        if(phase==56){
            const double dx=599-p->mPosX/4096.0,dz=3585-p->mPosZ/4096.0;
            const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            sx=static_cast<int16_t>(std::sin(a)*16000);sy=static_cast<int16_t>(-std::cos(a)*16000);
            if(!poleJump && p->mPosZ>3100*4096 && !p->mIsAirborne){poleJump=tick;event("pole-fence-jump");}
            if(poleJump && tick-poleJump<40)buttons=2;
            if(!std::strcmp(state,"St_Climb_Main")){phase=57;poleAttach=tick;buttons=0;sx=sy=0;event("pole-attached");}
        }
        if(phase==57){sx=0;sy=tick-poleAttach<250?32767:0;
            if(tick-poleAttach==200)event("pole-climb-sample");
            if(tick-poleAttach>=300){phase=58;launch=tick;event("pole-release");}
        }
        if(phase==58){
            if(tick-launch<12)buttons=2;
            const double dx=650-p->mPosX/4096.0,dz=2900-p->mPosZ/4096.0;
            const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            if(std::hypot(dx,dz)>60){sx=static_cast<int16_t>(std::sin(a)*26000);sy=static_cast<int16_t>(-std::cos(a)*26000);}
            if(tick-launch>30 && !p->mIsAirborne && p->mPosZ<3300*4096 && p->mPosY> -1200*4096){phase=59;buttons=0;sx=sy=0;event("pole-landed-bank");}
        }
        if(phase==59){buttons=0;sx=sy=0;if(!p->mIsAirborne && p->mHorzSpeed==0){phase=60;event("pole-recovered-bank");}}
        if(tick-transfer>1600){phase=60;buttons=0;sx=sy=0;event("pole-timeout");}
    }
    if(phase==40 && southRoute && courseTick>=6000 && std::getenv("SM64DS_PC_TEST_RAINBOW_SOUTH_DESCENT")){
        phase=41;transfer=tick;event("south-descent-start");
    }
    if(phase==41){
        
        const double x=p->mPosX/4096.0,z=p->mPosZ/4096.0;
        if(!fenceJump && !p->mIsAirborne && z>3100){fenceJump=tick;event("south-fence-jump");}
        if(fenceJump && tick-fenceJump<40)buttons=2;
        // The south-bank descent uses the narrow pole opening. Aim for the
        // pole itself before dropping through it; steering all the way to the
        // lower-bank waypoint first can put Luigi on the outside railing.
        const double targetX=599;
        const double targetZ=3585;
        const double dx=targetX-x,dz=targetZ-z;
        const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        if(std::hypot(dx,dz)>50){sx=static_cast<int16_t>(std::sin(a)*16000);sy=static_cast<int16_t>(-std::cos(a)*16000);}
        if(!p->mIsAirborne && p->mGroundY< -2500*4096 && z>3300){phase=42;buttons=0;sx=sy=0;event("south-descent-landed");}
        if(!fenceJump && z>3400){phase=60;buttons=0;sx=sy=0;event("south-gap-missed");}
        // Climb down through the deck opening. Jumping from the upper part
        // of this cylinder puts the player back on the surrounding railing.
        if(!std::strcmp(state,"St_Climb_Main")){
            if(!reported){reported=true;event("south-pole-descend");}
            buttons=0;sx=0;sy=-32767;
        }
        if(tick-transfer>1800){phase=60;buttons=0;sx=sy=0;event("south-descent-timeout");}
    }
    if(phase==42 && southRoute && courseTick>=7000 && std::getenv("SM64DS_PC_TEST_RAINBOW_SEESAW")){
        phase=43;transfer=tick;event("seesaw-approach");
    }
    const bool marioShelf = p->mCharacter==0 && std::getenv("SM64DS_PC_TEST_RAINBOW_DONUT_APPROACH");
    if(phase>=43 && phase<=51){
        double tx=650,tz=6410;
        if(phase==46)tx=1100;
        if(phase==47)tx=100;
        if(phase==48)tx=599;
        if(phase>=49)tz=5650;
        if(phase==43 && p->mPosZ>5800*4096 && !p->mIsAirborne){phase=44;launch=tick;event("seesaw-jump");}
        if(phase==49 && p->mPosZ<6250*4096 && !p->mIsAirborne){phase=50;launch=tick;event("seesaw-return-jump");}
        if((phase==44 || phase==50) && tick-launch<40)buttons=2;
        if(phase==44 && tick-launch>30 && !p->mIsAirborne && p->mPosZ>6200*4096){phase=45;transfer=tick;event("seesaw-landed-candidate");}
        if(phase==45 && marioShelf){phase=47;transfer=tick;}
        if(phase==47 && marioShelf){
            tx=-340;
            if(p->mPosX < -65*4096){phase=53;transfer=tick;}
        }
        if(phase==45 && tick-transfer>200){phase=46;transfer=tick;event("seesaw-east-walk");}
        const double dx=tx-p->mPosX/4096.0,dz=tz-p->mPosZ/4096.0;
        if(phase!=45 && phase!=53){
            if(std::hypot(dx,dz)>50){const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;sx=static_cast<int16_t>(std::sin(a)*(marioShelf && phase==47 ? 26000 : 14000));sy=static_cast<int16_t>(-std::cos(a)*(marioShelf && phase==47 ? 26000 : 14000));}
            else if(!p->mIsAirborne && p->mHorzSpeed==0){
                if(phase==46){phase=47;event("seesaw-west-walk");}
                else if(phase==47){phase=std::getenv("SM64DS_PC_TEST_RAINBOW_DONUT_APPROACH")?53:48;transfer=tick;event(phase==53?"seesaw-left-shelf-facing":"seesaw-center-walk");}
                else if(phase==48){phase=49;event("seesaw-return-approach");}
                else if(phase==50){phase=52;event("seesaw-returned-bank");}
            }
        }
        if(tick-transfer>2200){phase=52;buttons=0;sx=sy=0;event("seesaw-timeout");}
    }
    if(phase==53){
        const auto *floor = p->mMeshClsn.IsOnGround() ? static_cast<dBgPi *>(p->mMeshClsn.GetFloorResult()) : nullptr;
        const bool supported = floor && floor->colliderIdx<24 && floor->owner && floor->owner->actorID==128;
        const int diff=static_cast<int16_t>(p->mAngleY-16384);
        if(std::abs(diff)>800){const double a=1.5707963267948966-GetAngleToCamera(0)*6.283185307179586/65536.0;sx=static_cast<int16_t>(std::sin(a)*9000);sy=static_cast<int16_t>(-std::cos(a)*9000);}
        else if(!p->mIsAirborne && p->mHorzSpeed==0 && tick-transfer>30 && (!marioShelf || supported)){buttons=!std::strcmp(state,"St_Crouch_Main")?0x102:0x100;}
        if(p->mState==&data_ov002_0211052c){phase=54;launch=tick;event("seesaw-left-shelf-backflip");}
    }
    if(phase==54){
        const double dx=-500-p->mPosX/4096.0,dz=6410-p->mPosZ/4096.0;
        const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        if(std::hypot(dx,dz)>60){sx=static_cast<int16_t>(std::sin(a)*26000);sy=static_cast<int16_t>(-std::cos(a)*26000);}
        if(tick-launch<100)buttons=2;
        if(!p->mIsAirborne && tick-launch>20){phase=55;buttons=0;sx=sy=0;event(p->mPosX< -350*4096 && p->mPosY> -3000*4096?"seesaw-left-shelf-landed":"seesaw-left-shelf-missed");}
    }
    if((phase==53 || phase==54) && tick-transfer>700){phase=55;buttons=0;sx=sy=0;event("seesaw-left-shelf-timeout");}
    if(phase==55 && courseTick>=8400 && std::getenv("SM64DS_PC_TEST_RAINBOW_SWING_APPROACH")){
        phase=61;transfer=tick;event("swing-wait-window");
    }
    if(phase>=61 && phase<=64){
        dActor_c *swing=nullptr;
        for(auto *a=dActor_c::FindWithActorID(127,nullptr);a;a=dActor_c::FindWithActorID(127,a))if(a->mPosZ>5500*4096){swing=a;break;}
        if(swing){
            const double angle=swing->mAngleZ*6.283185307179586/65536.0;
            const double tx=swing->mPosX/4096.0+900*std::sin(angle),tz=swing->mPosZ/4096.0+275;
            if(phase==61 && swing->mAngleZ>7000){phase=62;event("swing-runway");}
            if(phase==62 && p->mPosX< -850*4096 && p->mHorzSpeed>0xa000 && !p->mIsAirborne){phase=63;launch=tick;event("swing-crouch");}
            if(phase==63){
                if(!std::strcmp(state,"St_Walk_Main"))buttons=0x100;
                else if(!std::strcmp(state,"St_Crouch_Main"))buttons=0x102;
                if(!std::strcmp(state,"St_LongJump_Main")){phase=64;event("swing-longjump");}
            }
            if(phase>=62){
                const double dx=tx-p->mPosX/4096.0,dz=tz-p->mPosZ/4096.0;
                if(std::hypot(dx,dz)>120){const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;sx=static_cast<int16_t>(std::sin(a)*26000);sy=static_cast<int16_t>(-std::cos(a)*26000);}
            }
            if(phase==64 && tick-launch>30 && !p->mIsAirborne){phase=65;buttons=0;sx=sy=0;event(p->mPosX< -1300*4096 && p->mPosY> -3700*4096?"swing-landed-candidate":"swing-missed");}
        }
        if(tick-transfer>1100){phase=65;buttons=0;sx=sy=0;event("swing-timeout");}
    }
    if(phase==65 && courseTick>=9000 && std::getenv("SM64DS_PC_TEST_RAINBOW_SWING_DISMOUNT")){
        phase=66;transfer=tick;event("swing-exit-facing");
    }
    if(phase==66){
        const int diff=static_cast<int16_t>(p->mAngleY-16384);
        if(std::abs(diff)>800){const double a=1.5707963267948966-GetAngleToCamera(0)*6.283185307179586/65536.0;sx=static_cast<int16_t>(std::sin(a)*9000);sy=static_cast<int16_t>(-std::cos(a)*9000);}
        else if(!p->mIsAirborne && p->mHorzSpeed==0){
            buttons=0x100;
            if(p->mPosX< -2750*4096 && p->mPosY> -3200*4096 && !std::strcmp(state,"St_Crouch_Main"))buttons=0x102;
        }
        if(p->mState==&data_ov002_0211052c){phase=67;launch=tick;event("swing-exit-backflip");}
    }
    if(phase==67){
        const double dx=-3450-p->mPosX/4096.0,dz=6385-p->mPosZ/4096.0;
        if(std::hypot(dx,dz)>60){const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;sx=static_cast<int16_t>(std::sin(a)*26000);sy=static_cast<int16_t>(-std::cos(a)*26000);}
        if(tick-launch<100)buttons=2;
        if(p->mPosX< -3300*4096 && p->mGroundY> -3000*4096){phase=68;buttons=0;sx=sy=0;event("swing-exit-coast");}
    }
    if(phase==68){buttons=0;sx=sy=0;if(!p->mIsAirborne && p->mHorzSpeed==0){phase=69;event("swing-exit-landed");}}
    if(phase>=66 && phase<=68 && tick-transfer>1300){phase=69;buttons=0;sx=sy=0;event("swing-exit-timeout");}
    if(phase==69 && courseTick>=9500 && std::getenv("SM64DS_PC_TEST_RAINBOW_DONUT_FALL")){
        phase=70;transfer=tick;event("donut-runway");
    }
    if(phase==70 || phase==71){
        const double dx=-4373-p->mPosX/4096.0,dz=6410-p->mPosZ/4096.0;
        const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        if(std::hypot(dx,dz)>60){sx=static_cast<int16_t>(std::sin(a)*26000);sy=static_cast<int16_t>(-std::cos(a)*26000);}
        if(phase==70 && p->mPosX< (marioShelf ? -3750 : -3880)*4096 && !p->mIsAirborne && p->mHorzSpeed>0xa000){phase=71;launch=tick;event("donut-jump");}
        if(phase==71 && tick-launch<40)buttons=2;
        if(phase==71 && tick-launch>30 && !p->mIsAirborne){phase=72;buttons=0;sx=sy=0;event(p->mPosX< -4200*4096 && p->mPosY> -2800*4096?"donut-landed-candidate":"donut-missed");}
        if(tick-transfer>800){phase=72;buttons=0;sx=sy=0;event("donut-timeout");}
    }
    // Repeat the native block through ordinary controls. Phases 81..85 are
    // distinct from the upper-maze pilot (76..79). Leave when the first fall
    // commits, regain the bank, and walk outside the native 1000-unit reset
    // radius before repeating the original jump.
    
    daObjRc_Tikuwa_c *repeatBlock=nullptr;
    if(std::getenv("SM64DS_PC_TEST_RAINBOW_DONUT_REARM")){
        for(auto *a=dActor_c::FindWithActorID(126,nullptr);a;a=dActor_c::FindWithActorID(126,a))
            if(a->uniqueID==32){repeatBlock=static_cast<daObjRc_Tikuwa_c *>(a);break;}
        if(phase==72 && repeatBlock && repeatBlock->mState==1 && !p->mIsAirborne){
            phase=81;donutReturnStart=tick;event("donut-return-jump");
        }
    }
    if(phase>=81 && phase<=85){
        buttons=0;sx=sy=0;
        auto aim=[&](double tx,double tz,double magnitude){
            const double dx=tx-p->mPosX/4096.0,dz=tz-p->mPosZ/4096.0;
            if(std::hypot(dx,dz)>45){
                const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                sx=static_cast<int16_t>(std::sin(a)*magnitude);sy=static_cast<int16_t>(-std::cos(a)*magnitude);
            }
        };
        if(phase==81){
            if(!donutReturnFlip){
                buttons=!std::strcmp(state,"St_Crouch_Main")?0x102:0x100;
                if(p->mState==&data_ov002_0211052c){donutReturnFlip=tick;event("donut-return-backflip");}
            }else{
                aim(-3800,6410,26000);
                if(tick-donutReturnFlip<100)buttons=2;
            }
            if(tick-donutReturnStart>20 && !p->mIsAirborne && p->mPosX> -4000*4096 && p->mPosY> -3000*4096){
                phase=82;buttons=0;event("donut-return-ledged");
            }else if(tick-donutReturnStart>250){phase=85;sx=sy=0;event("donut-return-missed");}
        }
        if(phase==82){
            aim(-3450,6410,14000);
            if(repeatBlock && repeatBlock->mState==0 && repeatBlock->mClsnTimer==0 &&
               repeatBlock->mPosY==repeatBlock->mHomePosY && !p->mIsAirborne && p->mHorzSpeed==0 &&
               p->mPosX> -3550*4096){
                phase=83;transfer=tick;event("donut-reset-bank-ready");
            }
        }
        if(phase==83){
            aim(-4373,6410,26000);
            if(p->mPosX< -3880*4096 && !p->mIsAirborne && p->mHorzSpeed>0xa000){
                phase=84;launch=tick;event("donut-second-jump");
            }
        }
        if(phase==84){
            if(tick-launch<40)buttons=2;
            if(p->mIsAirborne)aim(-4373,6410,26000);
            if(repeatBlock && repeatBlock->mState==1){phase=85;buttons=0;sx=sy=0;event("donut-second-fall");}
            else if(tick-launch>240){phase=85;buttons=0;sx=sy=0;event("donut-second-fall-missed");}
        }
        if(tick%10==0)event("donut-repeat-sample");
        ntr::input_test_controls(true,buttons,sx,sy);return true;
    }
    // Input-only approach to the authored static bank west of the discs.
    if(phase==10 && westTransfer && courseTick>=5800 && std::getenv("SM64DS_PC_TEST_RAINBOW_MAZE_APPROACH")){phase=11;transfer=tick;event("maze-runway");}
    if(phase>=11 && phase<=13 && tick-transfer>600){phase=6;event("maze-timeout");}
    if(phase==11 && p->mPosX< -700*4096 && p->mHorzSpeed>0xa000 && !p->mIsAirborne){phase=12;launch=tick;event("maze-crouch");}
    if(phase==12){
        if(!std::strcmp(state,"St_Walk_Main"))buttons=0x100;
        else if(!std::strcmp(state,"St_Crouch_Main"))buttons=0x102;
        if(!std::strcmp(state,"St_LongJump_Main")){phase=13;event("maze-long-jump");}
        else if(tick-launch>24){phase=6;event("maze-failed-launch");}
    }
    if(phase==13 && !p->mIsAirborne && p->mPosX< -1422*4096 && p->mPosX> -1822*4096 && std::abs(p->mPosY+1091*4096)<40*4096 && p->mPosZ> -336*4096 && p->mPosZ<264*4096){phase=14;event("maze-bank-landed");}
    if(phase>=11 && phase<=13){
        const double angle=std::atan2(-1300*4096.0-p->mPosX,-35*4096.0-p->mPosZ)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        sx=static_cast<int16_t>(std::sin(angle)*32700);sy=static_cast<int16_t>(-std::cos(angle)*32700);
    }
    if(phase==14 && courseTick>=6300 && std::getenv("SM64DS_PC_TEST_RAINBOW_MAZE_FLOOR")){phase=15;transfer=tick;event("maze-floor-approach");}
    const bool warioMaze=p->mCharacter==2 && std::getenv("SM64DS_PC_TEST_RAINBOW_WARIO_TRIPLE");
    if(phase==16 && warioMaze){phase=160;launch=tick;event("wario-maze-runway");}
    if(phase>=15 && phase<=18){
        const double tx=-3300, tz=phase<=16?600:0;
        const double distance=std::hypot(tx-p->mPosX/4096.0,tz-p->mPosZ/4096.0);
        if(phase==15 && distance<45 && !p->mIsAirborne && std::abs(p->mPosY+1741*4096)<40*4096){phase=16;launch=tick;event("maze-floor-reached");}
        const bool shelfBackflip=std::getenv("SM64DS_PC_TEST_RAINBOW_MAZE_BACKFLIP")!=nullptr;
        
        if(phase==16 && shelfBackflip && !shelfFacing){
            if(std::abs(int(static_cast<int16_t>(p->mAngleY)))<800)shelfFacing=true;
            else {const double a=-GetAngleToCamera(0)*6.283185307179586/65536.0;sx=static_cast<int16_t>(std::sin(a)*11000);sy=static_cast<int16_t>(-std::cos(a)*11000);}
        }
        if(phase==16 && (!shelfBackflip || shelfFacing) && tick-launch>30 && !p->mIsAirborne && p->mHorzSpeed==0){
            if(shelfBackflip){buttons=!std::strcmp(state,"St_Crouch_Main")?0x102:0x100;}
            else {phase=17;launch=tick;event("maze-shelf-jump");}
        }
        if(phase==16 && shelfBackflip && p->mState==&data_ov002_0211052c){phase=17;launch=tick;event("maze-shelf-backflip");}
        if(phase==17 && tick-launch<100)buttons=2;
        if(phase==17 && !p->mIsAirborne && tick-launch>15 && std::abs(p->mPosY+1091*4096)<40*4096){phase=18;event("maze-shelf-landed");}
        if(phase==18 && p->mHorzSpeed==0 && !p->mIsAirborne){phase=19;event("maze-shelf-done");}
        if(phase==15 || phase==17){
            const double angle=std::atan2(tx-p->mPosX/4096.0,tz-p->mPosZ/4096.0)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            const double magnitude=distance<35?0:22000;
            sx=static_cast<int16_t>(std::sin(angle)*magnitude);sy=static_cast<int16_t>(-std::cos(angle)*magnitude);
        }
        if(tick-transfer>1400 && phase!=19){phase=6;buttons=0;sx=sy=0;event("maze-floor-timeout");}
    }
    if(phase>=160 && phase<=169){
        auto aimMaze=[&](double x,double z,int magnitude){
            const double a=std::atan2(x-p->mPosX/4096.0,z-p->mPosZ/4096.0)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            sx=static_cast<int16_t>(std::sin(a)*magnitude);sy=static_cast<int16_t>(-std::cos(a)*magnitude);
        };
        if(phase==160){
            const double distance=std::hypot(-3800-p->mPosX/4096.0,650-p->mPosZ/4096.0);
            if(distance>60)aimMaze(-3800,650,9000);
            else if(p->mHorzSpeed!=0){sx=sy=0;}
            else if(distance>25)aimMaze(-3800,650,9000);
            else {phase=161;event("wario-maze-positioned");}
        }else if(phase==161){
            if(std::abs(int(static_cast<int16_t>(p->mAngleY-0x4000)))>800)aimMaze(p->mPosX/4096.0+500,650,9000);
            else if(p->mHorzSpeed==0){phase=162;buttons=2;event("wario-maze-first-request");}
        }else if(phase==162){
            buttons=2;
            if(p->mIsAirborne){phase=163;event("wario-maze-first-airborne");}
        }else if(phase==163){
            buttons=p->mVertSpeed>=0?2:0;
            if(!p->mIsAirborne){phase=164;launch=tick;buttons=0;event("wario-maze-first-land");}
        }else if(phase==164){
            aimMaze(-2800,650,30000);buttons=tick-launch>=4?2:0;
            if(p->mIsAirborne){phase=165;event("wario-maze-second-airborne");}
        }else if(phase==165){
            // Turn during jump two; native air yaw is capped at 256 units per update.
            aimMaze(-3400,-500,30000);buttons=p->mVertSpeed>=0?2:0;
            if(!p->mIsAirborne){phase=166;launch=tick;buttons=0;event("wario-maze-second-land");}
        }else if(phase==166){
            aimMaze(-3400,-500,30000);buttons=tick-launch>=4?2:0;
            if(p->mIsAirborne){phase=p->mJumpComboStage==2?167:169;event(phase==167?"wario-maze-triple":"wario-maze-combo-rejected");}
        }else if(phase==167){
            aimMaze(-3400,-500,30000);buttons=p->mVertSpeed>=0?2:0;
            const bool ledge=!std::strcmp(state,"St_LedgeGrab_Main") || !std::strcmp(state,"St_LedgeHang_Main");
            if(!p->mIsAirborne && !ledge){phase=std::abs(p->mPosY+1091*4096)<40*4096?18:169;buttons=0;sx=sy=0;event(phase==18?"wario-maze-shelf-landed":"wario-maze-shelf-missed");}
        }
        if(tick-transfer>1400 && phase>=160 && phase<169){phase=169;buttons=0;sx=sy=0;event("wario-maze-timeout");}
    }
    if(phase==19 && courseTick>=7100 && std::getenv("SM64DS_PC_TEST_RAINBOW_MAZE_CLIMB")){phase=20;transfer=tick;event("maze-tier2-facing");}
    if(phase>=20 && phase<=23){
        const double cameraAngle=GetAngleToCamera(0)*6.283185307179586/65536.0;
        if(phase==20){
            if(std::abs(int(static_cast<int16_t>(p->mAngleY-0x4000)))<800){phase=21;launch=tick;}
            else {sx=static_cast<int16_t>(std::sin(1.5707963267948966-cameraAngle)*10000);sy=static_cast<int16_t>(-std::cos(1.5707963267948966-cameraAngle)*10000);}
        }
        if(phase==21 && p->mHorzSpeed==0 && !p->mIsAirborne && tick-launch>20)buttons=!std::strcmp(state,"St_Crouch_Main")?0x102:0x100;
        if(phase==21 && p->mState==&data_ov002_0211052c){phase=22;launch=tick;event("maze-tier2-backflip");}
        if(phase==22){
            const double dx=-3670-p->mPosX/4096.0,dz=-p->mPosZ/4096.0;
            const double a=std::atan2(dx,dz)-cameraAngle,mag=std::hypot(dx,dz)<30?0:22000;
            sx=static_cast<int16_t>(std::sin(a)*mag);sy=static_cast<int16_t>(-std::cos(a)*mag);
            if(tick-launch<100)buttons=2;
            if(!p->mIsAirborne && (!std::strcmp(state,"St_Walk_Main") || !std::strcmp(state,"St_Wait_Main")) && tick-launch>15 && std::abs(p->mPosY+691*4096)<40*4096 && p->mPosX> -3822*4096 && p->mPosX< -3522*4096){phase=23;buttons=0;sx=sy=0;event("maze-tier2-landed");}
        }
        if(phase==23 && !p->mIsAirborne && p->mHorzSpeed==0 && (!std::strcmp(state,"St_Walk_Main") || !std::strcmp(state,"St_Wait_Main"))){phase=24;event("maze-tier2-done");}
        if(tick-transfer>900 && phase!=24){phase=6;buttons=0;sx=sy=0;event("maze-tier2-timeout");}
    }
    
    if(phase==24 && courseTick>=8000 && std::getenv("SM64DS_PC_TEST_RAINBOW_MAZE_TIER3")){phase=25;transfer=tick;event("maze-tier3-corner");}
    // Wario uses the eastern 400-unit step instead of Luigi's western detour.
    if(phase==25 && warioMaze){phase=170;event("wario-east-step-approach");}
    if(phase>=170 && phase<=184){
        auto aim=[&](double x,double z,int mag){const double a=std::atan2(x-p->mPosX/4096.0,z-p->mPosZ/4096.0)-GetAngleToCamera(0)*6.283185307179586/65536.0;sx=static_cast<int16_t>(std::sin(a)*mag);sy=static_cast<int16_t>(-std::cos(a)*mag);};
        if(phase==170){
            const double d=std::hypot(-3610-p->mPosX/4096.0,170-p->mPosZ/4096.0);
            if(d>60)aim(-3610,170,9000);
            else if(p->mHorzSpeed!=0){sx=sy=0;}
            else if(d>15)aim(-3610,170,9000);
            else {phase=171;event("wario-east-step-positioned");}
        }else if(phase==171){
            if(std::abs(int(static_cast<int16_t>(p->mAngleY-0xc000)))>800)aim(p->mPosX/4096.0-500,170,9000);
            else if(p->mHorzSpeed==0){phase=172;launch=tick;}
        }else if(phase==172){
            if(!p->mIsAirborne && p->mHorzSpeed==0 && tick-launch>20)buttons=!std::strcmp(state,"St_Crouch_Main")?0x102:0x100;
            if(p->mState==&data_ov002_0211052c){phase=173;launch=tick;event("wario-east-step-backflip");}
        }else if(phase==173){
            aim(-3380,170,22000);if(tick-launch<100)buttons=2;
            if(!p->mIsAirborne && (!std::strcmp(state,"St_Walk_Main") || !std::strcmp(state,"St_Wait_Main"))
                && std::abs(p->mPosY+291*4096)<40*4096 && p->mPosX>-3522*4096 && p->mPosX<-3222*4096){
                phase=174;launch=tick;buttons=0;sx=sy=0;event("wario-east-step-landed");
            }
        }else if(phase==174 && std::getenv("SM64DS_PC_TEST_RAINBOW_MAZE_NEXT_SHELF") && tick-launch>90){
            phase=175;transfer=tick;event("wario-east-upper-facing");
        }else if(phase==175){
            if(std::abs(int(static_cast<int16_t>(p->mAngleY-0xc000)))>800)aim(p->mPosX/4096.0-500,170,9000);
            else if(p->mHorzSpeed==0){phase=176;launch=tick;}
        }else if(phase==176){
            if(!p->mIsAirborne && p->mHorzSpeed==0 && tick-launch>20)buttons=!std::strcmp(state,"St_Crouch_Main")?0x102:0x100;
            if(p->mState==&data_ov002_0211052c){phase=177;launch=tick;event("wario-east-upper-backflip");}
        }else if(phase==177){
            aim(-3120,170,22000);if(tick-launch<100)buttons=2;
            if(!p->mIsAirborne && (!std::strcmp(state,"St_Walk_Main") || !std::strcmp(state,"St_Wait_Main"))
                && std::abs(p->mPosY-309*4096)<40*4096 && p->mPosX>-3222*4096 && p->mPosX<-3022*4096){
                phase=178;launch=tick;buttons=0;sx=sy=0;event("wario-east-upper-landed");
            }
        }else if(phase==178 && std::getenv("SM64DS_PC_TEST_RAINBOW_MAZE_UPPER_RAMP") && tick-launch>90){
            phase=179;transfer=tick;event("wario-central-facing");
        }else if(phase==179){
            if(std::abs(int(static_cast<int16_t>(p->mAngleY-0x4000)))>800)aim(p->mPosX/4096.0+500,170,9000);
            else if(p->mHorzSpeed==0){phase=180;launch=tick;}
        }else if(phase==180){
            if(!p->mIsAirborne && p->mHorzSpeed==0 && tick-launch>20)buttons=!std::strcmp(state,"St_Crouch_Main")?0x102:0x100;
            if(p->mState==&data_ov002_0211052c){phase=181;launch=tick;event("wario-central-backflip");}
        }else if(phase==181){
            aim(-3620,170,22000);if(tick-launch<100)buttons=2;
            if(p->mPosX<=-3450*4096){phase=182;buttons=0;sx=sy=0;event("wario-central-coast");}
        }else if(phase==182){
            if(!p->mIsAirborne && (!std::strcmp(state,"St_Walk_Main") || !std::strcmp(state,"St_Wait_Main"))){
                const bool landed=std::abs(p->mPosY-109*4096)<40*4096 && p->mPosX<-3522*4096;
                phase=landed?184:183;launch=tick;event(landed?"wario-central-landed":"wario-central-missed");
            }
        }else if(phase==184 && tick-launch>90 && std::getenv("SM64DS_PC_TEST_RAINBOW_MAZE_UPPER_RAMP")){
            phase=86;transfer=tick;event("wario-central-ramp-connect");
        }
        if(tick-transfer>1200 && phase<174){phase=183;buttons=0;sx=sy=0;event("wario-east-step-timeout");}
        if(tick-transfer>900 && phase>=175 && phase<178){phase=183;buttons=0;sx=sy=0;event("wario-east-upper-timeout");}
        if(tick-transfer>900 && phase>=179 && phase<183){phase=183;buttons=0;sx=sy=0;event("wario-central-timeout");}
    }
    if(phase>=25 && phase<=29){
        const double ca=GetAngleToCamera(0)*6.283185307179586/65536.0;
        auto aim=[&](double x,double z,double magnitude){const double a=std::atan2(x-p->mPosX/4096.0,z-p->mPosZ/4096.0)-ca;sx=static_cast<int16_t>(std::sin(a)*magnitude);sy=static_cast<int16_t>(-std::cos(a)*magnitude);};
        if(phase==25){
            const double d=std::hypot(-3718-p->mPosX/4096.0,225-p->mPosZ/4096.0);
            if(d>20)aim(-3718,225,10000);
            else if(!p->mIsAirborne && p->mHorzSpeed==0){phase=26;launch=tick;event("maze-tier3-facing");}
        }
        if(phase==26){
            if(std::abs(int(static_cast<int16_t>(p->mAngleY-0x8000)))<800){phase=27;launch=tick;}
            else {sx=static_cast<int16_t>(std::sin(3.141592653589793-ca)*10000);sy=static_cast<int16_t>(-std::cos(3.141592653589793-ca)*10000);}
        }
        if(phase==27 && p->mHorzSpeed==0 && !p->mIsAirborne && tick-launch>20)buttons=!std::strcmp(state,"St_Crouch_Main")?0x102:0x100;
        if(phase==27 && p->mState==&data_ov002_0211052c){phase=28;launch=tick;event("maze-tier3-backflip");}
        if(phase==28){
            const double x=p->mPosX/4096.0,z=p->mPosZ/4096.0;
            // Reverse stick brakes much faster than a sideways turn. Finish
            // with neutral so the next direction starts at zero speed.
            const double speed=p->mHorzSpeed/4096.0;
            if(tier3Leg==0){aim(-3718,400,32700);if(z>=320){tier3Leg=1;event("maze-tier3-brake-out");}}
            if(tier3Leg==1){if(speed>3)aim(x,z-1000,32700);else if(speed==0){tier3Leg=2;event("maze-tier3-west");}}
            if(tier3Leg==2){aim(-4110,z,32700);if(x<=-4055){tier3Leg=3;event("maze-tier3-brake-west");}}
            if(tier3Leg==3){if(speed>3)aim(x+1000,z,32700);else if(speed==0){tier3Leg=4;event("maze-tier3-north");}}
            if(tier3Leg==4){aim(-4110,150,32700);}
            if(tick-launch<100)buttons=2;
            if(!p->mIsAirborne && tick-launch>15 && std::abs(p->mPosY+141*4096)<40*4096 && x> -4222 && x< -4022 && z<264 && z> -336){phase=29;buttons=0;sx=sy=0;event("maze-tier3-landed");}
        }
        if(phase==29 && !p->mIsAirborne && p->mHorzSpeed==0){phase=30;event("maze-tier3-done");}
        if(tick-transfer>1200 && phase!=30){phase=6;buttons=0;sx=sy=0;event("maze-tier3-timeout");}
    }
    if(phase==30 && courseTick>=8600){phase=31;transfer=tick;event("maze-tier3-recovery-walk");}
    if(phase==31){
        const double dx=-4110-p->mPosX/4096.0,dz=100-p->mPosZ/4096.0;
        const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        if(std::hypot(dx,dz)>20){sx=static_cast<int16_t>(std::sin(a)*10000);sy=static_cast<int16_t>(-std::cos(a)*10000);}
        else if(!p->mIsAirborne && p->mHorzSpeed==0){phase=32;event("maze-tier3-recovered");}
        if(tick-transfer>400 && phase!=32){phase=6;event("maze-tier3-recovery-timeout");}
    }
    // Diagnostic extension: use a backflip to reach the next upper Rainbow
    // Ride shelf.  The player must face away from the destination before
    // launch; once airborne, steer camera-relative input toward its top.
    
    if(phase==32 && courseTick>=9000 && std::getenv("SM64DS_PC_TEST_RAINBOW_MAZE_NEXT_SHELF")){
        phase=33;transfer=tick;event("maze-next-shelf-facing");
    }
    
    if(phase==32 && courseTick>=8800 && !shelfScanDone && std::getenv("SM64DS_PC_TEST_RAINBOW_SHELF_SCAN")){
        shelfScanDone=true;
        unsigned hits=0;
        for(int x=-4200;x<=-3820;x+=20)for(int z=-100;z<=200;z+=20){
            Vector3 probe;probe.x=x*4096;probe.y=p->mPosY+500*4096;probe.z=z*4096;
            dBgCh_Gnd ray;ray.SetObjAndPos(probe,nullptr);
            if(!ray.DetectClsn() || ray.clsnY<=p->mPosY+50*4096)continue;
            const auto *hit=static_cast<const dBgPi *>(&ray);
            std::fprintf(stderr,"[rainbow shelf scan] x=%d z=%d floor_y=%.2f triangle=%u collider=%u owner=%d\n",
                x,z,ray.clsnY/4096.0,unsigned(hit->triangleID),unsigned(hit->colliderIdx),hit->owner?int(hit->owner->actorID):-1);
            ++hits;
        }
        std::fprintf(stderr,"[rainbow shelf scan] complete elevated_hits=%u\n",hits);
    }
    if(phase>=33 && phase<=36){
        constexpr double targetX=-3950.0,targetZ=-60.0;
        auto aim=[&](double x,double z,double magnitude){const double a=std::atan2(x-p->mPosX/4096.0,z-p->mPosZ/4096.0)-GetAngleToCamera(0)*6.283185307179586/65536.0;sx=static_cast<int16_t>(std::sin(a)*magnitude);sy=static_cast<int16_t>(-std::cos(a)*magnitude);};
        if(phase==33){
            // Backflips travel opposite Luigi's facing.  Point the stick away
            // from the destination while stationary, then launch only once
            // the turn has settled.
            const double awayX=p->mPosX/4096.0-targetX,awayZ=p->mPosZ/4096.0-targetZ;
            const double a=std::atan2(awayX,awayZ)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int desired=static_cast<int16_t>(std::atan2(awayX,awayZ)*65536.0/(2.0*3.141592653589793));
            const int diff=static_cast<int16_t>(p->mAngleY-desired);
            if(std::abs(diff)<800){
                if(!p->mIsAirborne && p->mHorzSpeed==0 && tick-transfer>20){
                    buttons=!std::strcmp(state,"St_Crouch_Main")?0x102:0x100;
                }
                // Stop steering once facing is correct. Continuing to hold
                // this vector walks Luigi off the narrow launch shelf.
                sx=sy=0;
            }else{sx=static_cast<int16_t>(std::sin(a)*9000);sy=static_cast<int16_t>(-std::cos(a)*9000);}
            // The backflip state starts after the button update, so observe
            // it outside the grounded-only launch condition above.
            if(p->mState==&data_ov002_0211052c){phase=34;nextShelfLaunch=tick;event("maze-next-shelf-backflip");}
        }
        if(phase==34){
            const double x=p->mPosX/4096.0,z=p->mPosZ/4096.0;
            const bool overShelf=x>=-4020 && x<=-3820 && z>=-100 && z<=200 && p->mGroundY> -100*4096;
            if(overShelf){phase=35;buttons=0;sx=sy=0;event("maze-next-shelf-coast");}
            else{aim(targetX,targetZ,26000);if(tick-nextShelfLaunch<100)buttons=2;}
            if(phase==34 && !p->mIsAirborne && tick-nextShelfLaunch>15){
                if(p->mGroundY> -100*4096){phase=36;buttons=0;sx=sy=0;event("maze-next-shelf-landed");}
                else if(p->mGroundY<=-140*4096){phase=36;buttons=0;sx=sy=0;event("maze-next-shelf-missed");}
            }
        }
        if(phase==35){
            // Once the ground ray confirms a point over the raised shelf,
            // coast with neutral controls instead of steering back out of it.
            buttons=0;sx=sy=0;
            if(!p->mIsAirborne && tick-nextShelfLaunch>15){phase=36;buttons=0;sx=sy=0;
                // The shelf is a narrow static collision surface. Treat the
                // actual grounded contact height as authoritative: Luigi can
                // safely settle just beyond the coarse scan grid's edge.
                event(p->mGroundY> -100*4096?"maze-next-shelf-landed":"maze-next-shelf-missed");}
        }
        if(tick-transfer>900 && phase!=36){phase=36;buttons=0;sx=sy=0;event("maze-next-shelf-timeout");}
    }
    // Continue the measured backflip route from the fourth shelf to the
    // adjacent sloped static ledge. This remains an opt-in input-only pilot:
    // the destination is derived from original KCL, and landing is accepted
    // only when the native ground result confirms the elevated ramp.
    
    if(phase==36 && courseTick>=9300 && std::getenv("SM64DS_PC_TEST_RAINBOW_MAZE_UPPER_RAMP")){
        phase=86;transfer=tick;event("maze-upper-ramp-edge-approach");
    }
    if(phase==86){
        const double dx=-3555.0-p->mPosX/4096.0,dz=(warioMaze?170.0:-60.0)-p->mPosZ/4096.0;
        const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        if(std::hypot(dx,dz)>25){sx=static_cast<int16_t>(std::sin(a)*14000);sy=static_cast<int16_t>(-std::cos(a)*14000);}
        else{sx=sy=0;if(!p->mIsAirborne && p->mHorzSpeed==0){phase=warioMaze?185:76;transfer=tick;event("maze-upper-ramp-edge-ready");}}
    }
    if(warioMaze && phase>=185 && phase<=191){
        buttons=0;sx=sy=0;
        auto aimRamp=[&](double x,double z,int magnitude){
            const double a=std::atan2(x-p->mPosX/4096.0,z-p->mPosZ/4096.0)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            sx=static_cast<int16_t>(std::sin(a)*magnitude);sy=static_cast<int16_t>(-std::cos(a)*magnitude);
        };
        if(phase==185){
            if(std::abs(int(static_cast<int16_t>(p->mAngleY-0x8000)))>800)aimRamp(p->mPosX/4096.0,-1000,9000);
            else if(p->mHorzSpeed==0){phase=186;buttons=2;event("wario-ramp-first-request");}
        }else if(phase==186){
            buttons=2;
            if(p->mIsAirborne){phase=187;event("wario-ramp-first-airborne");}
        }else if(phase==187){
            buttons=p->mVertSpeed>=0?2:0;
            if(!p->mIsAirborne){phase=188;launch=tick;buttons=0;event("wario-ramp-first-land");}
        }else if(phase==188){
            aimRamp(p->mPosX/4096.0,-1000,30000);buttons=tick-launch>=4?2:0;
            if(p->mIsAirborne){phase=189;event("wario-ramp-second-airborne");}
        }else if(phase==189){
            // Preserve the exposed eastern runway through jump two. Turning west
            // in the air moved the third takeoff beneath the ramp's low underside.
            aimRamp(-3555,-1000,30000);buttons=p->mVertSpeed>=0?2:0;
            if(!p->mIsAirborne){phase=190;launch=tick;buttons=0;event("wario-ramp-second-land");}
        }else if(phase==190){
            aimRamp(-4500,-200,30000);
            // Land accepts buffered jumps before ordinary ground steering. Wait
            // for an observed westward travel heading, within the original combo window.
            const bool walking=!std::strcmp(state,"St_Walk_Main") || !std::strcmp(state,"St_Wait_Main");
            const bool westward=std::abs(int(static_cast<int16_t>(p->mPrevAngleY-0xc000)))<0x2000;
            if(tick-launch>=4 && walking && westward && p->mJumpComboTimer>1)buttons=2;
            if(p->mIsAirborne){phase=p->mJumpComboStage==2?191:183;upperRampLaunch=tick;event(phase==191?"wario-ramp-triple":"wario-ramp-combo-rejected");}
            else if(tick-launch>4 && p->mJumpComboTimer<=1){phase=183;buttons=0;sx=sy=0;event("wario-ramp-turn-window-expired");}
        }else if(phase==191){
            aimRamp(-4220,-200,30000);buttons=p->mVertSpeed>=0?2:0;
            const bool ledge=!std::strcmp(state,"St_LedgeGrab_Main") || !std::strcmp(state,"St_LedgeHang_Main");
            if(!p->mIsAirborne && !ledge){
                const bool ramp=p->mGroundY>500*4096 && p->mPosX>=-4322*4096 && p->mPosX<=-3721*4096;
                phase=ramp?78:183;buttons=0;sx=sy=0;event(ramp?"wario-ramp-forward-contact":"wario-ramp-triple-missed");
            }
        }
        if(phase>=188 && phase<=191 && tick%2==0)
            std::fprintf(stderr,"[wario ramp trajectory] tick=%llu phase=%u x=%d y=%d z=%d vy=%d speed=%d facing=%d sphere=%u combo=%u travel=%d combo_timer=%u state=%s\n",
                static_cast<unsigned long long>(tick),phase,p->mPosX,p->mPosY,p->mPosZ,p->mVertSpeed,p->mHorzSpeed,int(p->mAngleY),
                unsigned(p->mMeshClsn.mSphereClsn.flags),unsigned(p->mJumpComboStage),int(p->mPrevAngleY),unsigned(p->mJumpComboTimer),state);
        if(tick-transfer>900 && phase>=185 && phase<=191){phase=183;buttons=0;sx=sy=0;event("wario-ramp-combo-timeout");}
    }
    if(phase==76){
        constexpr double tx=-4080.0,tz=-60.0;
        const double awayX=p->mPosX/4096.0-tx,awayZ=p->mPosZ/4096.0-tz;
        const double a=std::atan2(awayX,awayZ)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        const int desired=static_cast<int>(std::atan2(awayX,awayZ)*65536.0/(2.0*3.141592653589793));
        if(std::abs(static_cast<int16_t>(p->mAngleY-desired))<800){
            sx=sy=0;
            if(!p->mIsAirborne && p->mHorzSpeed==0 && tick-transfer>20)
                buttons=!std::strcmp(state,"St_Crouch_Main")?0x102:0x100;
        }else{
            sx=static_cast<int16_t>(std::sin(a)*9000);
            sy=static_cast<int16_t>(-std::cos(a)*9000);
        }
        if(p->mState==&data_ov002_0211052c){phase=77;upperRampLaunch=tick;event("maze-upper-ramp-backflip");}
    }
    if(phase==77){
        constexpr double tx=-4080.0,tz=-60.0;
        const double dx=tx-p->mPosX/4096.0,dz=tz-p->mPosZ/4096.0;
        const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        if(std::hypot(dx,dz)>30){sx=static_cast<int16_t>(std::sin(a)*26000);sy=static_cast<int16_t>(-std::cos(a)*26000);}
        else sx=sy=0;
        if(tick-upperRampLaunch<100)buttons=2;
        if(!p->mIsAirborne && tick-upperRampLaunch>15 &&
           (!warioMaze || (std::strcmp(state,"St_LedgeGrab_Main") && std::strcmp(state,"St_LedgeHang_Main")))){
            const double x=p->mPosX/4096.0,z=p->mPosZ/4096.0;
            if(p->mGroundY>500*4096 && x>=-4322 && x<=-3721 && z>=-337 && z<=265){
                phase=78;buttons=0;sx=sy=0;event("maze-upper-ramp-landed");
            }else{
                phase=79;buttons=0;sx=sy=0;event("maze-upper-ramp-missed");
            }
        }
        if(tick-transfer>700 && phase==77){phase=79;buttons=0;sx=sy=0;event("maze-upper-ramp-timeout");}
    }
    if(phase==78){
        // The authored ramp rises west to the flat y959 shelf. Keep normal
        // uphill stick input through landing instead of letting slope gravity
        // reverse speed while Luigi is still facing east after his backflip.
        buttons=0;
        // data_0209f49e is the pressed-edge word, not held keys. Release during
        // the six-update landing lock so a fresh edge reaches ButtSlide after it.
        if(warioMaze && ((!std::strcmp(state,"St_ButtSlide_Main") && p->mStateWaitTimer==0) || !std::strcmp(state,"St_Jump_Main")))buttons=2;
        if(warioMaze && !std::strcmp(state,"St_ButtSlide_Main") && tick%2==0)
            std::fprintf(stderr,"[wario ramp jump gate] tick=%llu wait=%u phase=%u airborne=%u request=%u\n",
                static_cast<unsigned long long>(tick),unsigned(p->mStateWaitTimer),unsigned(p->mStatePhase),unsigned(p->mIsAirborne),unsigned(buttons));
        const double dx=-4220.0-p->mPosX/4096.0,dz=-60.0-p->mPosZ/4096.0;
        const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        const bool warioOnTop=warioMaze && !p->mIsAirborne && p->mGroundY>950*4096 &&
            p->mPosX>=-4322*4096 && p->mPosX<=-4120*4096;
        // The flat top is the destination. Release controls on first confirmed
        // contact so running speed cannot circle the small point target forever.
        if(warioOnTop){
            sx=sy=0;buttons=0;
            if(p->mHorzSpeed==0 && !std::strcmp(state,"St_Wait_Main")){phase=79;event("maze-upper-ramp-stable");}
        }else if(std::hypot(dx,dz)>25){sx=static_cast<int16_t>(std::sin(a)*26000);sy=static_cast<int16_t>(-std::cos(a)*26000);}
        else{sx=sy=0;if(!p->mIsAirborne && p->mHorzSpeed==0 && !std::strcmp(state,"St_Wait_Main") && p->mGroundY>950*4096){phase=79;event("maze-upper-ramp-stable");}}
        if(warioMaze && (p->mPosY<450*4096 || tick-upperRampLaunch>900)){
            phase=183;buttons=0;sx=sy=0;event("wario-ramp-recovery-failed");
        }
    }
    
    if(phase==79 && courseTick>=10600 && std::getenv("SM64DS_PC_TEST_RAINBOW_MAZE_TOP") &&
       (!warioMaze || (!p->mIsAirborne && p->mGroundY>950*4096 && !std::strcmp(state,"St_Wait_Main")))){
        phase=90;event("maze-top-front-approach");
    }
    if(phase>=90 && phase<=94){
        auto aimTop=[&](double x,double z,double mag){const double a=std::atan2(x-p->mPosX/4096.0,z-p->mPosZ/4096.0)-GetAngleToCamera(0)*6.283185307179586/65536.0;sx=static_cast<int16_t>(std::sin(a)*mag);sy=static_cast<int16_t>(-std::cos(a)*mag);};
        buttons=0;
        if(phase==90){
            if(std::hypot(-4220-p->mPosX/4096.0,240-p->mPosZ/4096.0)>10)aimTop(-4220,240,10000);
            else{sx=sy=0;if(!p->mIsAirborne && p->mHorzSpeed==0){phase=91;transfer=tick;event("maze-top-facing");}}
        }
        if(phase==91){
            const int delta=static_cast<int16_t>(p->mAngleY-32768);
            if(std::abs(delta)>800)aimTop(p->mPosX/4096.0,p->mPosZ/4096.0-100,9000);
            else{sx=sy=0;if(!p->mIsAirborne && p->mHorzSpeed==0 && tick-transfer>20)buttons=!std::strcmp(state,"St_Crouch_Main")?0x102:0x100;}
            if(p->mState==&data_ov002_0211052c){phase=92;mazeTopLaunch=tick;event("maze-top-backflip");}
        }
        if(phase==92){aimTop(-4220,700,26000);buttons=2;if(tick-mazeTopLaunch>=(warioMaze?0u:18u)){phase=93;event("maze-top-braking");}}
        if(phase==93){aimTop(-4220,-300,32700);buttons=2;if(p->mHorzSpeed<=0){phase=94;event("maze-top-return");}}
        if(phase==94){
            aimTop(-4220,170,26000);
            const bool ledge=!std::strcmp(state,"St_LedgeGrab_Main") || !std::strcmp(state,"St_LedgeHang_Main");
            if(warioMaze && ledge)buttons=0; // Keep inward stick for the native climb.
            if(!p->mIsAirborne && tick-mazeTopLaunch>25 && (!warioMaze || !ledge)){
                const bool landed=p->mGroundY>1600*4096 && (!warioMaze || !std::strcmp(state,"St_Walk_Main") || !std::strcmp(state,"St_Wait_Main"));
                phase=(!warioMaze || landed)?95:183;sx=sy=0;buttons=0;event(landed?"maze-top-landed":"maze-top-missed");
            }
        }
        if(tick-transfer>900 && phase>=91 && phase<=94){phase=warioMaze?183:95;sx=sy=0;buttons=0;event("maze-top-timeout");}
    }
    if(phase==95 && courseTick>=12000 && std::getenv("SM64DS_PC_TEST_RAINBOW_LIFT_RIDE")){phase=96;event("rainbow-lift-approach");}
    if(phase==96){
        auto *lift=static_cast<daUdlift_c *>(dActor_c::FindWithActorID(131,nullptr));
        buttons=0;
        if(lift){
            const double a=std::atan2(lift->mPosX/4096.0-p->mPosX/4096.0,lift->mPosZ/4096.0-p->mPosZ/4096.0)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            sx=static_cast<int16_t>(std::sin(a)*22000);sy=static_cast<int16_t>(-std::cos(a)*22000);
            if(lift->mRider==p && lift->mState==2){phase=97;sx=sy=0;event("rainbow-lift-boarded");}
        }
    }
    if(phase==97){
        buttons=0;sx=sy=0;
        auto *lift=static_cast<daUdlift_c *>(dActor_c::FindWithActorID(131,nullptr));
        if(lift && lift->mState==4 && !p->mIsAirborne){phase=98;event("rainbow-lift-bottom");}
    }
    if(phase>=98 && phase<=102 && std::getenv("SM64DS_PC_TEST_RAINBOW_LIFT_RETURN")){
        
        auto *lift=static_cast<daUdlift_c *>(dActor_c::FindWithActorID(131,nullptr));
        buttons=0;sx=sy=0;
        auto aim=[&](double x,double z){
            const double dx=x-p->mPosX/4096.0,dz=z-p->mPosZ/4096.0;
            const double distance=std::hypot(dx,dz);
            if(distance<20)return;
            const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            const double magnitude=distance>120?32700:10000;
            sx=static_cast<int16_t>(std::sin(a)*magnitude);sy=static_cast<int16_t>(-std::cos(a)*magnitude);
        };
        if(lift && phase==98){
            // Normalize the launch point with ordinary walking. A small
            // incoming rider offset shifts the later bank jump into the
            // static wall at its apex, cancelling horizontal velocity.
            if(!bottomReady){
                // One walking pulse, then let native friction fully stop us.
                // Continuous steering circles a target smaller than the turn radius.
                if(p->mHorzSpeed!=0){ntr::input_test_controls(true,0,0,0);return true;}
                const double dx=-2663.6-p->mPosX/4096.0,dz=-32.1-p->mPosZ/4096.0;
                if(std::hypot(dx,dz)>3){
                    const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                    sx=static_cast<int16_t>(std::sin(a)*9000);sy=static_cast<int16_t>(-std::cos(a)*9000);
                    ntr::input_test_controls(true,0,sx,sy);return true;
                }
                if(p->mHorzSpeed!=0){ntr::input_test_controls(true,0,0,0);return true;}
                bottomReady=tick;
            }
            if(!offJump && tick-bottomReady>=30){
                if(warioMaze){
                    // The tall backflip hits the static overhang at y=709.
                    // Run west and use the original low-arc long jump underneath it.
                    aim(-3140,-35);
                    if(!std::strcmp(state,"St_Crouch_Main"))buttons=0x102;
                    else if(!std::strcmp(state,"St_Walk_Main") && p->mPosX< -2700*4096 && p->mHorzSpeed>0xa000)buttons=0x100;
                    if(!std::strcmp(state,"St_LongJump_Main")){offJump=tick;event("rainbow-lift-jump-off");}
                }else{offJump=tick;event("rainbow-lift-jump-off");}
            }
            // Give Wait a neutral jump edge before applying air steering.
            if(offJump && tick-offJump<80)buttons=2;
            const bool bankLedge=!std::strcmp(state,"St_LedgeHang_Main") || !std::strcmp(state,"St_LedgeGrab_Main");
            if(offJump && (p->mIsAirborne || (warioMaze && bankLedge && p->mPosX< -3000*4096)))aim(-3140,-35);
            if(warioMaze && offJump && !std::strcmp(state,"St_LongJump_Main")){
                // Original long-jump opposite-stick deceleration is 1.5 units/update.
                // Brake before the narrow bank, then release before reversing.
                const double v=p->mHorzSpeed/4096.0;
                // Combined crouch+jump permits returning from the nearer verified landing.
                const double remaining=p->mPosX/4096.0+3120.0;
                if(!replay.bankBrake && remaining<=v*v/3.0+v){replay.bankBrake=1;event("rainbow-lift-bank-brake");}
                if(replay.bankBrake==1 && v<=1.5){replay.bankBrake=2;event("rainbow-lift-bank-coast");}
                if(replay.bankBrake==1)aim(p->mPosX/4096.0+500,p->mPosZ/4096.0);
                if(replay.bankBrake==2)sx=sy=0;
            }
            if(warioMaze && bankLedge && p->mPosX< -3000*4096)buttons=0; // Let the original inward-stick climb finish.
            const bool bankStanding=!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main") ||
                (!std::strcmp(state,"St_Land_Main") && p->mStateTimer==0);
            if(offJump && tick-offJump>20 && !p->mIsAirborne && (!warioMaze || bankStanding) && !lift->mRider && lift->mIsArmed && p->mPosX< -3000*4096 && std::abs(p->mPosY-309*4096)<20*4096){phase=99;bankReady=tick;buttons=0;sx=sy=0;event("rainbow-lift-rearmed");}
        }
        if(lift && phase==99){
            if(warioMaze){
                // Check travel yaw: the visible body turns later than ground movement.
                // Crouch Init accepts a simultaneous jump before resetting travel yaw to body yaw.
                aim(lift->mPosX/4096.0,lift->mPosZ/4096.0);
                if(!std::strcmp(state,"St_Walk_Main") && p->mHorzSpeed>0xa000 &&
                   std::abs(int(static_cast<int16_t>(p->mPrevAngleY-0x4000)))<0x2000 && !p->mIsAirborne)buttons=0x102;
                else if(!std::strcmp(state,"St_Crouch_Main"))buttons=0x102;
                if(!std::strcmp(state,"St_LongJump_Main")){phase=100;backJump=tick;event("rainbow-lift-jump-back");}
            }else if(tick-bankReady>=6 &&
                (!std::strcmp(state,"St_Wait_Main") || (!std::strcmp(state,"St_Land_Main") && p->mStateTimer==0))){phase=100;backJump=tick;event("rainbow-lift-jump-back");}
        }
        const bool standing=lift && lift->mRider==p && pc_camera_on_vertical_lift(p) &&
            (!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main") || !std::strcmp(state,"St_Land_Main"));
        if(lift && phase==100){
            if(p->mIsAirborne || !std::strcmp(state,"St_LedgeHang_Main") || !std::strcmp(state,"St_LedgeGrab_Main"))aim(lift->mPosX/4096.0,lift->mPosZ/4096.0);if(tick-backJump<80)buttons=2;
            if(standing && lift->mState==1){phase=101;buttons=0;sx=sy=0;event("rainbow-lift-reboarded-up");}
        }
        if(lift && phase==101 && !standing){phase=100;event("rainbow-lift-support-lost");}
        if(lift && phase==101 && standing && lift->mState==3 && std::abs(p->mPosY-lift->mTopY-100*4096)<4*4096){phase=102;replay_rainbow_lift_return_complete=true;event("rainbow-lift-returned-top");}
        if(offJump && tick-offJump>1000 && phase<102){phase=103;buttons=0;sx=sy=0;event("rainbow-lift-return-timeout");}
    }
    if(phase==0 || phase>=2 && phase<=4 || phase>=7 && phase<=9){
        // Aim before the destination center to account for measured long-jump
        // braking distance; this changes only ordinary QA stick input.
        const double dx=phase>=7?nextDisc->mPosX/4096.0+170-p->mPosX/4096.0:(phase==0?1000:disc->mPosX/4096.0+250-p->mPosX/4096.0);
        const double dz=phase>=7?nextDisc->mPosZ/4096.0+((westTransfer||southRoute)?-184:184)-p->mPosZ/4096.0:(phase==0?0:disc->mPosZ/4096.0-p->mPosZ/4096.0);
        const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        const double mag=phase==0?20000:32700;
        sx=static_cast<int16_t>(std::sin(angle)*mag);sy=static_cast<int16_t>(-std::cos(angle)*mag);
    }
    if(tick%20==0)event("sample");
    ntr::input_test_controls(true,buttons,sx,sy);return true;
}
// Input-only course-reentry acceptance. Check threats before waypoint settling:
// the ordinary route can otherwise wait beside a pursuing enemy. Retail Wait
// accepts a neutral jump edge reliably; Walk may consume it while braking.
static uint64_t replay_reentry_goomba_run_until;
static uint64_t replay_reentry_jump_held_until;
static bool replay_reentry_goomba_dodge(Player *player,int targetX,int targetZ) {
    const char *enabled=std::getenv("SM64DS_PC_TEST_REENTRY_GOOMBA_DODGE");
    if(!enabled || std::strcmp(enabled,"1") || !replay_lava_bridge_reentered ||
       !player || player->aliveState!=1 || player->mIsNoControl ||
       player->mIsControlDisabled || data_0209d660)return false;
    static uint64_t jump_until=0,next_jump=0;
    static bool braking=false;
    const auto tick=ntr::rt_frame();
    const double dx=targetX*4096.0-player->mPosX;
    const double dz=targetZ*4096.0-player->mPosZ;
    const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
    const auto steerX=static_cast<int16_t>(std::sin(angle)*32767);
    const auto steerY=static_cast<int16_t>(-std::cos(angle)*32767);
    if(player->mIsAirborne) {
        if(jump_until) {
            std::fprintf(stderr,"[native reentry goomba dodge] airborne tick=%llu\n",
                static_cast<unsigned long long>(tick));
            jump_until=0;
        }
        braking=false;
        return false;
    }
    if(tick<jump_until) {ntr::input_test_controls(true,2,steerX,steerY);return true;}
    if(tick<next_jump)return false;
    const char *state=pc_player_state_name(player);
    if(std::strcmp(state,"St_Wait_Main") && std::strcmp(state,"St_Walk_Main") &&
       std::strcmp(state,"St_OnWall_Main"))return false;
    dActor_c *threat=nullptr;
    double nearest=450*4096.0;
    for(unsigned kind:{200u,201u,202u,206u})
        for(auto *a=dActor_c::FindWithActorID(kind,nullptr);a;a=dActor_c::FindWithActorID(kind,a)) {
            if(a->aliveState!=1)continue;
            int threatHeight=0;
            if(kind==206) {
                // Bob-omb 301 was recorded within 80 units during the hit;
                // use its original 60x80 cylinder to ignore only lower bombs.
                const auto *bomb=static_cast<const daBmb_c *>(a);
                threatHeight=int(bomb->mdCc_c.height);
            } else {
                const auto *goomba=static_cast<const daKrb_c *>(a);
                threatHeight=int(goomba->mdCcAc_c.height);
            }
            if(std::abs(a->mPosY-player->mPosY)>=200*4096)continue;
            // Ignore enemies below a rider whose feet already clear their
            // native cylinder, while keeping threats on the same floor active.
            if(player->mPosY>a->mPosY+threatHeight+40*4096)continue;
            const double distance=std::hypot(double(a->mPosX)-player->mPosX,
                double(a->mPosZ)-player->mPosZ);
            if(distance<nearest){nearest=distance;threat=a;}
        }
    if(!threat){braking=false;return false;}
    const char *early_jump=std::getenv("SM64DS_PC_TEST_REENTRY_EARLY_JUMP");
    if(early_jump && !std::strcmp(early_jump,"1") && !std::strcmp(state,"St_Walk_Main")) {
        // Input-only comparison: begin the held jump while still walking so
        // the route does not neutral-brake on the class-3 slope beside a bomb.
        // This branch is private QA only; retail behavior is untouched.
        jump_until=tick+30;next_jump=tick+180;braking=false;
        replay_reentry_goomba_run_until=tick+180;
        replay_reentry_jump_held_until=jump_until;
        std::fprintf(stderr,"[native reentry goomba dodge] early-jump tick=%llu uid=%u distance=%.1f\n",
            static_cast<unsigned long long>(tick),threat->uniqueID,nearest/4096.0);
        ntr::input_test_controls(true,2,steerX,steerY);
        return true;
    }
    if(!std::strcmp(state,"St_Wait_Main")) {
        // Preserve a full jump through takeoff. A short press only cleared the
        // first few frames of the Goomba and left the pilot vulnerable again.
        jump_until=tick+30;next_jump=tick+180;braking=false;
        replay_reentry_goomba_run_until=tick+180;
        replay_reentry_jump_held_until=jump_until;
        std::fprintf(stderr,"[native reentry goomba dodge] jump tick=%llu uid=%u distance=%.1f\n",
            static_cast<unsigned long long>(tick),threat->uniqueID,nearest/4096.0);
        ntr::input_test_controls(true,2,0,0);
    } else {
        if(!braking)std::fprintf(stderr,"[native reentry goomba dodge] brake tick=%llu uid=%u distance=%.1f\n",
            static_cast<unsigned long long>(tick),threat->uniqueID,nearest/4096.0);
        braking=true;
        ntr::input_test_controls(true,0,0,0);
    }
    return true;
}

static bool fortress_red_coin_present(int x,int z);
static bool replay_fortress_island_exit=false;

static bool replay_fortress_island_transfer(Player *player, uint64_t tick) {
    if(!std::getenv("SM64DS_PC_TEST_FORTRESS_ISLAND_TRANSFER"))return false;
    auto controls=[](uint16_t buttons=0,int16_t x=0,int16_t y=0) {
        ntr::input_test_controls(true,buttons,x,y);
        return true;
    };
    struct Stop {int x,y,z;};
    constexpr Stop stops[]={{4750,3500,-2150},{4275,3250,-3050},{3400,3500,-3550},
                            {2420,3500,-3780},{3400,3500,-3550},{4275,3250,-3050},
                            {4750,3500,-2150},{3325,2987,-1475}};
    static unsigned leg=0;
    static uint64_t launch=0;
    const bool grounded=!player->mIsAirborne && player->mMeshClsn.IsOnGround();
    if(player->mIsNoControl || player->mIsControlDisabled)return controls();
    const bool walk_to_terrace_coin=leg==3 && fortress_red_coin_present(2420,-3780);
    const bool east_coin=leg==6;
    if(east_coin && !fortress_red_coin_present(3325,-1475))return controls();
    const Stop &from=stops[leg],&target=stops[walk_to_terrace_coin?leg:leg+1];
    const double x=player->mPosX/4096.0,y=player->mPosY/4096.0,z=player->mPosZ/4096.0;
    const double dx=target.x-x,dz=target.z-z;
    const double remaining=std::hypot(dx,dz);
    if(!east_coin && launch && grounded && tick>launch+8 && remaining<470 && std::abs(y-target.y)<25) {
        std::fprintf(stderr,"[native fortress island transfer] landed leg=%u tick=%llu pos=%d,%d,%d\n",
                     leg+1,static_cast<unsigned long long>(tick),int(x),int(y),int(z));
        ++leg;
        launch=0;
        return controls();
    }
    if(grounded && y<from.y-400)return controls();
    const double length=std::hypot(double(target.x-from.x),double(target.z-from.z));
    const double advance=length?((x-from.x)*(target.x-from.x)+(z-from.z)*(target.z-from.z))/length:0;
    const int takeoff=leg==3?140:east_coin?365:280;
    if(!walk_to_terrace_coin && !launch && grounded && std::abs(y-from.y)<25 && advance>=takeoff &&
       player->mHorzSpeed>(east_coin?29:20)*4096) {
        launch=tick;
        std::fprintf(stderr,"[native fortress island transfer] jump leg=%u tick=%llu pos=%d,%d,%d speed=%d\n",
                     leg+1,static_cast<unsigned long long>(tick),int(x),int(y),int(z),
                     player->mHorzSpeed);
    }
    const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
    const double magnitude=remaining<(walk_to_terrace_coin?12:75)?0:remaining<200?13000:32767;
    return controls(launch && tick<launch+(east_coin?65:52)?2:0,
                    static_cast<int16_t>(std::sin(angle)*magnitude),
                    static_cast<int16_t>(-std::cos(angle)*magnitude));
}

static bool replay_owl_ride(Player *p) {
    const char *enabled=std::getenv("SM64DS_PC_TEST_OWL_RIDE");
    int expected_level=7;
    if(const char *configured=std::getenv("SM64DS_PC_TEST_OWL_LEVEL")) {
        char *end=nullptr;const long parsed=std::strtol(configured,&end,10);
        if(end && *end==0 && parsed>=1 && parsed<=51)expected_level=static_cast<int>(parsed);
    }
    if(!enabled || std::strcmp(enabled,"1") || data_0209f2f8!=expected_level)return false;
    auto *owl=static_cast<daOwl_c *>(dActor_c::FindWithActorID(234,nullptr));
    if(!owl)return false;
    const auto tick=ntr::rt_frame();
    struct Pilot {
        uint64_t began=0,ride=0,jump_until=0,next_jump=0,recovered=0,flight=0,pound_until=0;
        uint64_t brick_attack_until=0,brick_next_action=0;
        int recovered_x=0,recovered_z=0;
        bool moved=false,released=false,done=false,landing_braked=false;
        unsigned uid=0,flight_index=0,cap_brick_waypoint=0;
    };
    static Pilot pilot;
    if(pilot.uid!=owl->uniqueID){pilot=Pilot{};pilot.uid=owl->uniqueID;}
    auto &began=pilot.began,&ride=pilot.ride,&jump_until=pilot.jump_until,&next_jump=pilot.next_jump,&recovered=pilot.recovered,&flight=pilot.flight;
    auto &recovered_x=pilot.recovered_x,&recovered_z=pilot.recovered_z;
    auto &moved=pilot.moved,&released=pilot.released,&done=pilot.done;
    if(owl->mTalkState!=2)return false;
    if(!began)began=tick;
    const char *state=pc_player_state_name(p);
    const bool riding=!std::strcmp(state,"St_Owl_Main");
    auto controls=[](uint16_t buttons=0,int16_t x=0,int16_t y=0){ntr::input_test_controls(true,buttons,x,y);return true;};
    int flight_target_x=2500,flight_target_z=4500;
    if(const char *requested=std::getenv("SM64DS_PC_TEST_OWL_TARGET")) {
        int x=0,z=0;
        if(std::sscanf(requested,"%d:%d",&x,&z)==2 &&
           x>=-20000 && x<=20000 && z>=-20000 && z<=20000) {
            flight_target_x=x;flight_target_z=z;
        }
    }
    struct ReboardTarget { unsigned return_after; int next_x,next_z; };
    ReboardTarget targets[5]{};
    unsigned target_count=0;
    int landing_x=0,landing_z=0;
    const char *reboard=std::getenv("SM64DS_PC_TEST_OWL_REBOARD");
    const char *landing=std::getenv("SM64DS_PC_TEST_OWL_LANDING_TARGET");
    auto read_landing=[](const char *value,int &x,int &z) {
        int parsed_x=0,parsed_z=0;
        if(!value || std::sscanf(value,"%d:%d",&parsed_x,&parsed_z)!=2 ||
           parsed_x < -20000 || parsed_x > 20000 ||
           parsed_z < -20000 || parsed_z > 20000)return false;
        x=parsed_x;
        z=parsed_z;
        return true;
    };
    bool has_landing=read_landing(landing,landing_x,landing_z);
    if(has_landing) {
        // Each entry gives the return time for this ride and the aim point for the next.
        while(reboard && *reboard && target_count<sizeof(targets)/sizeof(targets[0])) {
            auto &target=targets[target_count];
            int chars=0;
            if(std::sscanf(reboard,"%u:%d:%d%n",&target.return_after,&target.next_x,&target.next_z,&chars)!=3 ||
               !target.return_after || target.next_x < -20000 || target.next_x > 20000 ||
               target.next_z < -20000 || target.next_z > 20000 ||
               (reboard[chars] && reboard[chars]!=',')) {
                target_count=0;
                break;
            }
            ++target_count;
            reboard+=chars;
            if(*reboard==',')++reboard;
        }
    }
    const bool has_next_ride=pilot.flight_index<target_count;
    const bool final_landing=target_count && !has_next_ride &&
        read_landing(std::getenv("SM64DS_PC_TEST_OWL_FINAL_LANDING"),landing_x,landing_z);
    has_landing|=final_landing;
    if(pilot.flight_index && pilot.flight_index<=target_count) {
        const auto &target=targets[pilot.flight_index-1];
        flight_target_x=target.next_x;
        flight_target_z=target.next_z;
    }
    if(std::getenv("SM64DS_PC_TEST_OWL_NATURAL_RELEASE")) {
        static unsigned prev_rider=0,prev_held=0;
        static bool prev_riding=false,prev_wall=false,trace_started=false;
        const unsigned rider_id=owl->mRider?owl->mRider->uniqueID:0;
        const unsigned held=static_cast<unsigned>(p->mHeldObj);
        const bool wall=owl->mWithMeshClsn.IsOnWall()!=0;
        if(!trace_started || rider_id!=prev_rider || held!=prev_held || riding!=prev_riding || wall!=prev_wall) {
            std::fprintf(stderr,"[native owl transition] tick=%llu rider=%u held=%u riding=%u wall=%u contact=%u hit=%u owl_timer=%u player_step=%u player_timer=%u state=%s pos=%d,%d,%d\n",
                static_cast<unsigned long long>(tick),rider_id,held,riding?1u:0u,wall?1u:0u,
                owl->mdCcAcPos_c.otherOwner,owl->mdCcAcPos_c.hitFlags,
                static_cast<unsigned short>(owl->mStateTimer),static_cast<unsigned>(p->mStateStep),
                static_cast<unsigned>(p->mStateTimer),state,p->mPosX,p->mPosY,p->mPosZ);
            prev_rider=rider_id;prev_held=held;prev_riding=riding;prev_wall=wall;trace_started=true;
        }
    }
    if(tick%30==0)std::fprintf(stderr,"[native owl ride] tick=%llu state=%s player=%d,%d,%d owl=%d,%d,%d rider=%u contact=%u hit=%u\n",
        static_cast<unsigned long long>(tick),state,p->mPosX,p->mPosY,p->mPosZ,owl->mPosX,owl->mPosY,owl->mPosZ,
        owl->mRider?owl->mRider->uniqueID:0,owl->mdCcAcPos_c.otherOwner,owl->mdCcAcPos_c.hitFlags);
    if(std::getenv("SM64DS_PC_TEST_OWL_NATURAL_RELEASE") && tick%30==0)
        std::fprintf(stderr,"[native owl natural] tick=%llu owl_timer=%u wall=%u rider=%u held=%u player_timer=%u step=%u state=%s\n",
            static_cast<unsigned long long>(tick),static_cast<unsigned short>(owl->mStateTimer),
            owl->mWithMeshClsn.IsOnWall()?1u:0u,owl->mRider?owl->mRider->uniqueID:0u,
            static_cast<unsigned>(p->mHeldObj),static_cast<unsigned>(p->mStateTimer),
            static_cast<unsigned>(p->mStateStep),state);
    const bool observe_natural=std::getenv("SM64DS_PC_TEST_OWL_NATURAL_RELEASE")!=nullptr;
    if(riding && !ride){ride=tick;std::fprintf(stderr,"[native owl ride] attached tick=%llu\n",static_cast<unsigned long long>(tick));}
    if(ride){
        const char *full=std::getenv("SM64DS_PC_TEST_OWL_FLIGHT");
        const bool full_flight=full && !std::strcmp(full,"1");
        uint64_t flight_hold_frames=60;
        uint64_t flight_steer_frames=60;
        if(const char *requested=std::getenv("SM64DS_PC_TEST_OWL_HOLD_FRAMES")) {
            char *end=nullptr;
            const unsigned long value=std::strtoul(requested,&end,10);
            if(end && *end==0 && value>=60 && value<=700)flight_hold_frames=value;
        }
        if(const char *requested=std::getenv("SM64DS_PC_TEST_OWL_STEER_FRAMES")) {
            char *end=nullptr;
            const unsigned long value=std::strtoul(requested,&end,10);
            if(end && *end==0 && value>=60 && value<=700)flight_steer_frames=value;
        }
        if(full_flight && riding && !flight && p->mStateStep==1){
            flight=tick;std::fprintf(stderr,"[native owl ride] flight-ready tick=%llu pos=%d,%d,%d\n",static_cast<unsigned long long>(tick),p->mPosX,p->mPosY,p->mPosZ);
            std::fprintf(stderr,"[native owl ride] requested-hold-frames=%llu\n",static_cast<unsigned long long>(flight_hold_frames));
            std::fprintf(stderr,"[native owl ride] requested-steer-frames=%llu target=%d:%d\n",static_cast<unsigned long long>(flight_steer_frames),flight_target_x,flight_target_z);
        }
        if(full_flight && riding && !released && flight &&
           (final_landing || (has_next_ride && tick-flight>=targets[pilot.flight_index].return_after))) {
            const double dx=landing_x*4096.0-p->mPosX,dz=landing_z*4096.0-p->mPosZ;
            if(std::hypot(dx,dz)<=(final_landing?100:280)*4096.0) {
                released=true;
                std::fprintf(stderr,"[native owl %s] release near landing target tick=%llu\n",
                             final_landing?"final flight":"reboard",static_cast<unsigned long long>(tick));
                return controls();
            }
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            return controls(2,static_cast<int16_t>(std::sin(angle)*18000),
                            static_cast<int16_t>(-std::cos(angle)*18000));
        }
        if(full_flight && riding && observe_natural && tick<ride+4000 && !released){
            // Keep the carry input active while steering toward the configured
            // aim point so character-specific routes can be tested against
            // known safe floor locations.
            const char *change=std::getenv("SM64DS_PC_TEST_OWL_AIM_SWITCH");
            while(change && *change) {
                unsigned ride_index=0,after=0;
                int x=0,z=0,chars=0;
                if(std::sscanf(change,"%u:%u:%d:%d%n",&ride_index,&after,&x,&z,&chars)!=4 ||
                   (change[chars] && change[chars]!=','))break;
                if(pilot.flight_index==ride_index && flight && tick-flight>=after &&
                   x>=-20000 && x<=20000 && z>=-20000 && z<=20000) {
                    flight_target_x=x;
                    flight_target_z=z;
                }
                change+=chars;
                if(*change==',')++change;
            }
            const double dx=flight_target_x*4096.0-p->mPosX,dz=flight_target_z*4096.0-p->mPosZ;
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            return controls(2,static_cast<int16_t>(std::sin(angle)*18000),static_cast<int16_t>(-std::cos(angle)*18000));
        }
        if(full_flight && riding && tick<ride+1000 && !released){
            if(!flight)return controls(2);
            if(tick<flight+flight_hold_frames){
                // The optional landing target starts redirecting the final
                // 180 frames before release so the rider reaches the drop
                // point above the platform instead of correcting too late.
                if(const char *target=std::getenv("SM64DS_PC_TEST_OWL_LANDING_TARGET")){
                    int x=0,z=0;
                    if(tick+180>=flight+flight_hold_frames &&
                       std::sscanf(target,"%d:%d",&x,&z)==2 &&
                       x>=-20000 && x<=20000 && z>=-20000 && z<=20000){
                        const double angle=std::atan2(x*4096.0-p->mPosX,z*4096.0-p->mPosZ)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                        return controls(2,static_cast<int16_t>(std::sin(angle)*18000),static_cast<int16_t>(-std::cos(angle)*18000));
                    }
                }
                if(tick<flight+flight_steer_frames){
                    const double angle=std::atan2(flight_target_x*4096.0-p->mPosX,flight_target_z*4096.0-p->mPosZ)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                    return controls(2,static_cast<int16_t>(std::sin(angle)*18000),static_cast<int16_t>(-std::cos(angle)*18000));
                }
                return controls(2);
            }
        }
        if(!full_flight && tick<ride+80)return controls(2,tick>=ride+40 && tick<ride+70?12000:0);
        if(!released){released=true;std::fprintf(stderr,"[native owl ride] release-input tick=%llu\n",static_cast<unsigned long long>(tick));}
        if(has_next_ride && pilot.flight_index && released && !riding &&
           p->mIsAirborne && !std::strcmp(state,"St_Fall_Main")) {
            if(const char *below=std::getenv("SM64DS_PC_TEST_OWL_REBOARD_POUND_Y")) {
                char *end=nullptr;
                const long height=std::strtol(below,&end,10);
                if(!pilot.pound_until && end!=below && !*end && height>=-20000 && height<=20000 &&
                   p->mPosY<=height*4096 && std::hypot(double(p->mPosX)-landing_x*4096.0,
                                                       double(p->mPosZ)-landing_z*4096.0)<500*4096.0) {
                    pilot.pound_until=tick+6;
                    std::fprintf(stderr,"[native owl reboard] ground-pound input tick=%llu y=%d\n",
                                 static_cast<unsigned long long>(tick),p->mPosY);
                }
                if(tick<pilot.pound_until)return controls(0x100);
            }
        }
        if(!riding && std::getenv("SM64DS_PC_TEST_OWL_LANDING_TARGET") &&
           !std::strcmp(state,"St_LedgeHang_Main")){
            // Original ledge controls require a fresh Jump press to climb.
            // Pulse the button after the catch animation reaches its wait step.
            const bool climb=p->mStateStep==1 && tick%30<2;
            if(climb)std::fprintf(stderr,"[native owl ride] ledge-climb-input tick=%llu\n",static_cast<unsigned long long>(tick));
            return controls(climb?2:0);
        }
        // Optional input-only landing approach. Neutral air input otherwise
        // brakes outside the platform after an extended flight orbit.
        if(has_landing && !riding && p->mIsAirborne && !std::strcmp(state,"St_Fall_Main")){
            // Stop the inherited flight momentum before steering toward a
            // nearby landing point to avoid circling it.
            if(!pilot.landing_braked){
                if(p->mHorzSpeed!=0)return controls();
                pilot.landing_braked=true;
                std::fprintf(stderr,"[native owl ride] landing-braked tick=%llu\n",static_cast<unsigned long long>(tick));
            }
            const double dx=landing_x*4096.0-p->mPosX,dz=landing_z*4096.0-p->mPosZ;
            const double speed=p->mHorzSpeed/4096.0;
            const double stopping_distance=speed*speed+40.0; // neutral deceleration is 0.5 units/frame
            if(std::hypot(dx,dz)>stopping_distance*4096.0){
                const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                return controls(0,static_cast<int16_t>(std::sin(angle)*18000),static_cast<int16_t>(-std::cos(angle)*18000));
            }
        }
        if(!riding && !p->mIsAirborne && !p->mIsControlDisabled && !p->mIsNoControl && !done && !std::strcmp(state,"St_Wait_Main")){
            done=true;recovered=tick;recovered_x=p->mPosX;recovered_z=p->mPosZ;
            std::fprintf(stderr,"[native owl ride] landed tick=%llu state=%s\n",static_cast<unsigned long long>(tick),state);
        }
        const bool cap_approach = std::getenv("SM64DS_PC_TEST_OWL_CAP_APPROACH");
        const bool brick_star = std::getenv("SM64DS_PC_TEST_OWL_BRICK_STAR");
        const bool wearing_wario_cap = p->mCharacter == 0 && p->mHatCharacter == 2 && p->param1 == 2;
        const bool cap_brick_route = cap_approach && brick_star && wearing_wario_cap;
        if(recovered && has_landing && data_0209f2f8==22 && cap_approach && !cap_brick_route) {
            if(p->param1==2 || p->mIsAirborne || p->mIsControlDisabled || p->mIsNoControl)
                return controls();
            const double dx=landing_x*4096.0-p->mPosX,dz=landing_z*4096.0-p->mPosZ;
            if(std::hypot(dx,dz)<=20*4096.0)return controls();
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            return controls(0,static_cast<int16_t>(std::sin(angle)*12000),
                            static_cast<int16_t>(-std::cos(angle)*12000));
        }
        if (recovered && data_0209f2f8 == 22 && brick_star && (p->mCharacter == 2 || cap_brick_route)) {
            if (cap_brick_route) {
                // Drop onto the lower shelf and approach the face clear of the brick's corner.
                constexpr int route[][2] = {{2330, -1400}, {2620, -750}, {2700, 830},
                                            {2580, 1010}, {2350, 1180}, {1910, 1240}};
                const auto waypoint_count = sizeof(route) / sizeof(route[0]);
                if (p->mIsControlDisabled || p->mIsNoControl) return controls();
                while (pilot.cap_brick_waypoint < waypoint_count) {
                    const auto &target = route[pilot.cap_brick_waypoint];
                    const double dx = target[0] - p->mPosX / 4096.0;
                    const double dz = target[1] - p->mPosZ / 4096.0;
                    const double distance = std::hypot(dx, dz);
                    const double radius = pilot.cap_brick_waypoint + 1 == waypoint_count ? 22 : 55;
                    if (distance > radius) {
                        const double angle = std::atan2(dx, dz) - GetAngleToCamera(0) * 6.283185307179586 / 65536.0;
                        const double stick = distance < 140 ? 13000 : 19000;
                        return controls(0, static_cast<int16_t>(std::sin(angle) * stick),
                                        static_cast<int16_t>(-std::cos(angle) * stick));
                    }
                    ++pilot.cap_brick_waypoint;
                    std::fprintf(stderr, "[native cap brick replay] waypoint=%u tick=%llu y=%d\n",
                                 pilot.cap_brick_waypoint, static_cast<unsigned long long>(tick), p->mPosY);
                }
            }
            if (p->mIsControlDisabled || p->mIsNoControl ||
                std::abs(double(p->mPosY) - 1050 * 4096.0) > 150 * 4096.0)
                return controls();
            constexpr double angle_unit = 6.283185307179586 / 65536.0;
            const bool on_foot = !p->mIsAirborne &&
                (!std::strcmp(state, "St_Wait_Main") || !std::strcmp(state, "St_Walk_Main"));
            for (unsigned id : {17u, 178u}) {
                for (auto *actor = dActor_c::FindWithActorID(id, nullptr); actor;
                     actor = dActor_c::FindWithActorID(id, actor)) {
                    if (actor->aliveState != 1 || (actor->param1 & 0x1f) != 7 ||
                        std::abs(double(actor->mPosY) - p->mPosY) > 350 * 4096.0)
                        continue;
                    const double dx = (double(actor->mPosX) - p->mPosX) / 4096.0;
                    const double dz = (double(actor->mPosZ) - p->mPosZ) / 4096.0;
                    const double distance = std::hypot(dx, dz);
                    const double bearing = std::atan2(dx, dz);
                    const int desired = static_cast<int>(bearing / angle_unit);
                    const bool facing = std::abs(int(static_cast<s16>(desired - p->mAngleY))) < 0x1100;
                    const bool brick = id == 17;
                    const double stop = brick ? 150 : 24;
                    if (brick && on_foot && facing && distance < 206 &&
                        !p->mPunchKickCooldown && tick >= pilot.brick_next_action) {
                        pilot.brick_attack_until = tick + 6;
                        pilot.brick_next_action = tick + 90;
                        std::fprintf(stderr, "[native Wario brick replay] punch tick=%llu uid=%u distance=%.1f\n",
                                     static_cast<unsigned long long>(tick), actor->uniqueID, distance);
                    }
                    if (brick && tick < pilot.brick_attack_until) return controls(1);
                    if (!brick && tick < jump_until) return controls(2);
                    if (distance > stop) {
                        const double heading = bearing - GetAngleToCamera(0) * angle_unit;
                        return controls(0, static_cast<int16_t>(std::sin(heading) * 13000),
                                        static_cast<int16_t>(-std::cos(heading) * 13000));
                    }
                    if (!brick && on_foot && !p->mHorzSpeed && tick >= next_jump) {
                        jump_until = tick + 14;
                        next_jump = tick + 100;
                        return controls(2);
                    }
                    return controls();
                }
            }
            return controls();
        }
        if(recovered && final_landing && data_0209f2f8==22) {
            // Mission 6's summit reward floats above the landing surface.
            // Approach its live position on foot and send the ordinary jump.
            if(p->mIsControlDisabled || p->mIsNoControl)return controls();
            if(tick<jump_until)return controls(2);
            if(p->mIsAirborne)return controls();
            for(auto *actor=dActor_c::FindWithActorID(178,nullptr);actor;
                actor=dActor_c::FindWithActorID(178,actor)) {
                if(actor->aliveState!=1 || actor->param1!=0x46 ||
                   std::abs(double(actor->mPosY)-p->mPosY)>600*4096.0)continue;
                const double dx=double(actor->mPosX)-p->mPosX;
                const double dz=double(actor->mPosZ)-p->mPosZ;
                if(std::hypot(dx,dz)>45*4096.0) {
                    const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                    return controls(0,static_cast<int16_t>(std::sin(angle)*10000),
                                    static_cast<int16_t>(-std::cos(angle)*10000));
                }
                if(!p->mHorzSpeed && tick>=next_jump && !std::strcmp(state,"St_Wait_Main")) {
                    jump_until=tick+24;
                    next_jump=tick+150;
                    std::fprintf(stderr,"[native owl final flight] summit jump tick=%llu target=%u\n",
                                 static_cast<unsigned long long>(tick),actor->uniqueID);
                    return controls(2);
                }
                return controls();
            }
            return controls();
        }
        if(recovered && data_0209f2f8==7 && replay_fortress_island_transfer(p,tick))return true;
        if(recovered && data_0209f2f8==7 && std::getenv("SM64DS_PC_TEST_OWL_CAGE_STAR")) {
            static bool at_entrance=false;
            if(p->mIsAirborne || p->mIsControlDisabled || p->mIsNoControl ||
               std::abs(p->mPosY-4100*4096)>15*4096)return controls();
            const double dx=4460*4096.0-p->mPosX;
            const double dz=(at_entrance?-150:245)*4096.0-p->mPosZ;
            if(std::hypot(dx,dz)<30*4096.0) {
                at_entrance=true;
                return controls();
            }
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            return controls(0,static_cast<int16_t>(std::sin(angle)*14500),static_cast<int16_t>(-std::cos(angle)*14500));
        }
        if(recovered && tick<recovered+24){
            if(full_flight){
                const double angle=std::atan2(3100*4096.0-p->mPosX,4400*4096.0-p->mPosZ)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                return controls(0,static_cast<int16_t>(std::sin(angle)*18000),static_cast<int16_t>(-std::cos(angle)*18000));
            }
            return controls(0,12000);
        }
        if(recovered && !moved && std::hypot(double(p->mPosX)-recovered_x,double(p->mPosZ)-recovered_z)>20*4096.0){
            moved=true;std::fprintf(stderr,"[native owl ride] movement-recovered tick=%llu state=%s\n",static_cast<unsigned long long>(tick),state);
            if(has_next_ride) {
                // Restart only the input pilot; the owl must return and accept a fresh grab.
                const unsigned next_flight=pilot.flight_index+1;
                pilot=Pilot{};
                pilot.uid=owl->uniqueID;
                pilot.flight_index=next_flight;
                std::fprintf(stderr,"[native owl reboard] approach tick=%llu uid=%u\n",
                             static_cast<unsigned long long>(tick),owl->uniqueID);
            }
            if(std::getenv("SM64DS_PC_TEST_OWL_CYCLE"))replay_course_route_complete=true;
        }
        return controls();
    }
    if(tick-began>1000)return controls();
    const double dx=double(owl->mPosX)-p->mPosX,dz=double(owl->mPosZ)-p->mPosZ;
    const double distance=std::hypot(dx,dz);
    if(!p->mIsAirborne && tick>=next_jump && distance<220*4096.0 &&
       (!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main"))){jump_until=tick+50;next_jump=tick+90;}
    const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
    const double magnitude=distance>35*4096.0?18000:0;
    return controls(tick<jump_until?2:0,static_cast<int16_t>(std::sin(angle)*magnitude),static_cast<int16_t>(-std::cos(angle)*magnitude));
}
static bool replay_fortress_sliding_crossed;

static bool replay_king_whomp_encounter(Player *player) {
    if(!std::getenv("SM64DS_PC_TEST_KING_WHOMP"))return false;
    const auto tick=ntr::rt_frame();
    auto *king=static_cast<daBtn_c *>(dActor_c::FindWithActorID(165,nullptr));
    auto controls=[](uint16_t keys=0,int16_t x=0,int16_t y=0) {
        ntr::input_test_controls(true,keys,x,y);
        return true;
    };
    static int last_state=-1,last_phase=-1,last_hp=-1;
    static uint64_t mount=0,jump=0,pound=0;
    if(king && king->aliveState==1 &&
       (last_state!=king->mState || last_phase!=king->mSubState || last_hp!=king->mHitPoints)) {
        std::fprintf(stderr,"[native King Whomp] tick=%llu uid=%u state=%d phase=%u hp=%u pitch=%d yaw=%d player=%d,%d,%d boss=%d,%d,%d\n",
                     static_cast<unsigned long long>(tick),king->uniqueID,king->mState,
                     unsigned(king->mSubState),unsigned(king->mHitPoints),int(king->mAngleX),int(king->mAngleY),
                     player->mPosX,player->mPosY,player->mPosZ,king->mPosX,king->mPosY,king->mPosZ);
        if(last_hp!=king->mHitPoints || king->mState!=6)mount=jump=pound=0;
        last_state=king->mState;
        last_phase=king->mSubState;
        last_hp=king->mHitPoints;
    }
    if(data_0209d660)return controls(tick%42<5?1:0);
    if(player->mIsNoControl || player->mIsControlDisabled || player->mPosY<3400*4096)return controls();
    auto aim=[&](double x,double z,uint16_t keys=0) {
        const double dx=x-player->mPosX,dz=z-player->mPosZ;
        const double distance=std::hypot(dx,dz)/4096.0;
        if(distance<40)return controls(keys);
        const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        const double speed=std::clamp(distance*145.0,12000.0,28500.0);
        return controls(keys,static_cast<int16_t>(std::sin(angle)*speed),
                        static_cast<int16_t>(-std::cos(angle)*speed));
    };
    if(!king || king->aliveState!=1) {
        if(last_hp==0) {
            for(auto *actor=dActor_c::FindWithActorID(178,nullptr);actor;actor=dActor_c::FindWithActorID(178,actor)) {
                auto *star=static_cast<daStar_c *>(actor);
                if(star->aliveState!=1 || star->param1!=0x41 || star->mState!=4)continue;
                const bool within_jump_range=std::hypot(double(star->mPosX)-player->mPosX,
                                                        double(star->mPosZ)-player->mPosZ)<190*4096.0;
                const auto jump_key=within_jump_range && star->mPosY>player->mPosY+90*4096 && tick%75<35
                    ? chomp_replay_button(2) : 0;
                return aim(star->mPosX,star->mPosZ,jump_key);
            }
        }
        return controls();
    }
    const double direction=uint16_t(king->mAngleY)*6.283185307179586/65536.0;
    const double x=king->mPosX,z=king->mPosZ;
    if((king->mState==0 && king->mSubState==0) || king->mState==1 || king->mState==2) {
        if(std::hypot(x-player->mPosX,z-player->mPosZ)>310*4096.0)return aim(x,z);
    } else if((king->mState>=3 && king->mState<=5) ||
              (king->mState==6 && king->mSubState>0 && king->mHitPoints>0)) {
        // Move across the facing direction while the original slam winds up.
        const double side=std::cos(direction)<0?-1.0:1.0;
        const double forward_x=x+std::sin(direction)*340*4096;
        const double forward_z=z+std::cos(direction)*340*4096;
        const double right_x=side*std::cos(direction)*420*4096;
        const double right_z=-side*std::sin(direction)*420*4096;
        if(king->mHitPoints==3)return aim(forward_x+right_x,forward_z+right_z);
        // Choose the side with more room inside the summit's floor.
        const auto outside=[](double x,double z) {
            return std::hypot(x-std::clamp(x,-350*4096.0,1200*4096.0),
                              z-std::clamp(z,-200*4096.0,1250*4096.0));
        };
        const double sign=outside(forward_x+right_x,forward_z+right_z)<=
                          outside(forward_x-right_x,forward_z-right_z)?1.0:-1.0;
        return aim(std::clamp(forward_x+sign*right_x,-350*4096.0,1200*4096.0),
                   std::clamp(forward_z+sign*right_z,-200*4096.0,1250*4096.0));
    } else if(king->mState==6 && king->mSubState==0) {
        const auto target=king->OnAimedAtWithEggReturnVec();
        const auto distance=std::hypot(double(target.x)-player->mPosX,double(target.z)-player->mPosZ);
        const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
        const auto *floor=grounded?static_cast<dBgPi *>(player->mMeshClsn.GetFloorResult()):nullptr;
        const bool on_back=floor && floor->colliderIdx<24 && floor->owner==king;
        if(!mount && grounded && distance<400*4096.0)mount=tick;
        if(!jump && on_back && distance<145*4096.0 &&
           (std::strcmp(pc_player_state_name(player),"St_Walk_Main")==0 ||
            std::strcmp(pc_player_state_name(player),"St_Wait_Main")==0)) {
            jump=tick;
            std::fprintf(stderr,"[native King Whomp] back jump tick=%llu uid=%u\n",
                         static_cast<unsigned long long>(tick),king->uniqueID);
        }
        if(jump && !pound && tick-jump>=16 && distance<95*4096.0 &&
           player->mIsAirborne && std::strcmp(pc_player_state_name(player),"St_Jump_Main")==0) {
            pound=tick;
            std::fprintf(stderr,"[native King Whomp] ground pound tick=%llu\n",
                         static_cast<unsigned long long>(tick));
        }
        if(pound)return controls(tick-pound<8?chomp_replay_button(0x400):0);
        const auto takeoff=jump?jump:mount;
        return aim(target.x,target.z,takeoff && tick-takeoff<40?chomp_replay_button(2):0);
    }
    return controls();
}

static bool replay_fortress_buddy_lane() {
    if(data_0209f2f8!=7 || !std::getenv("SM64DS_PC_TEST_FORTRESS_BUDDY_LANE"))return false;
    auto *p=static_cast<Player *>(data_0209f394[0]);
    if(!p || p->aliveState!=1)return false;
    static bool jumped=false, reached_lane=false;
    static size_t waypoint=0;
    const auto tick=ntr::rt_frame();
    const bool grounded=p->mMeshClsn.IsOnGround() && !p->mIsAirborne;
    auto input=[](uint16_t keys=0,int16_t sx=0,int16_t sy=0) {
        ntr::input_test_controls(true,keys,sx,sy);
        return true;
    };
    auto aim=[&](int x,int z,int speed,uint16_t keys=0) {
        const auto angle=std::atan2(x*4096.0-p->mPosX,z*4096.0-p->mPosZ)
                         -GetAngleToCamera(0)*6.283185307179586/65536.0;
        return input(keys,static_cast<int16_t>(std::sin(angle)*speed),
                          static_cast<int16_t>(-std::cos(angle)*speed));
    };
    if(data_0209d660)return input(tick%42<4?1:0);
    const auto *mode=std::getenv("SM64DS_PC_TEST_CANNON");
    const bool wild_blue=mode && !std::strcmp(mode,"whomp-wild-blue");
    static uint64_t aligned_since=0;
    static uint64_t fire_at=0;
    static bool landed=false, on_deck=false, pole_attached=false;
    if(wild_blue && p->mStateStep==1 &&
       !std::strcmp(pc_player_state_name(p),"St_Cannon_Main") && data_0209f318) {
        if(fire_at)return input(tick-fire_at<12?1:0);
        constexpr double turns=65536.0/6.283185307179586;
        const auto yaw=static_cast<int16_t>(std::atan2(-675.0,-3489.0)*turns);
        const auto yaw_error=static_cast<int16_t>(GetAngleToCamera(0)+0x8000-yaw);
        short pitch=0;
        std::memcpy(&pitch,reinterpret_cast<const char *>(data_0209f318)+0x17e,2);
        const int pitch_error=int(pitch)-4400;
        auto axis=[](int error) -> int16_t {
            if(std::abs(error)<=165)return 0;
            const int size=std::clamp(std::abs(error)*8,12000,24000);
            return static_cast<int16_t>(error>0?size:-size);
        };
        const auto sx=axis(yaw_error),sy=axis(pitch_error);
        if(sx || sy) {
            aligned_since=0;
            return input(0,sx,sy);
        }
        if(!aligned_since)aligned_since=tick;
        if(tick-aligned_since<60)return input();
        fire_at=tick;
        std::fprintf(stderr,"[native fortress cannon] fire tick=%llu yaw=%d pitch=%d pos=(%d,%d,%d)\n",
                     static_cast<unsigned long long>(tick),int(yaw)+yaw_error,int(pitch),
                     p->mPosX/4096,p->mPosY/4096,p->mPosZ/4096);
        return input(1);
    }
    if(p->mIsNoControl || p->mIsControlDisabled)return input();
    if(fire_at) {
        const char *state=pc_player_state_name(p);
        if(!landed && grounded && std::strcmp(state,"St_Cannon_Main")) {
            landed=true;
            std::fprintf(stderr,"[native fortress cannon] landed tick=%llu pos=(%d,%d,%d)\n",
                         static_cast<unsigned long long>(tick),p->mPosX/4096,p->mPosY/4096,p->mPosZ/4096);
        }
        if(grounded && p->mPosY>=1740*4096 && p->mPosY<=1760*4096 &&
           p->mPosZ<320*4096 && p->mPosZ>-780*4096)
            on_deck=true;
        if(on_deck) {
            if(!std::strcmp(state,"St_Climb_Main")) {
                if(!pole_attached) {
                    pole_attached=true;
                    std::fprintf(stderr,"[native fortress cannon] pole attached tick=%llu y=%d\n",
                                 static_cast<unsigned long long>(tick),p->mPosY/4096);
                }
                return input(0,0,-27000);
            }
            if(grounded && p->mPosY>1700*4096)
                return aim(-2437,-250,14500);
            if(grounded && p->mPosY>=1290*4096 && p->mPosY<=1310*4096 &&
               std::hypot(-2451*4096.0-p->mPosX,-687*4096.0-p->mPosZ)>15*4096.0)
                return aim(-2451,-687,14500);
        }
        return input();
    }
    const auto jump=chomp_replay_button(2);
    if(!reached_lane) {
        if(p->mState==&data_ov002_0211052c && !jumped) {
            jumped=true;
            std::fprintf(stderr,"[native fortress Buddy] lane jump tick=%llu pos=(%d,%d,%d) yaw=%u\n",
                         static_cast<unsigned long long>(tick),p->mPosX/4096,p->mPosY/4096,
                         p->mPosZ/4096,unsigned(uint16_t(p->mAngleY)));
        }
        if(jumped) {
            if(!grounded) {
                if(p->mPosX<3025*4096)return input(jump);
                return aim(3025,3850,18000,jump);
            }
            if(p->mPosY<900*4096 || p->mPosX>3150*4096)return input();
            reached_lane=true;
            std::fprintf(stderr,"[native fortress Buddy] lane landed tick=%llu pos=(%d,%d,%d)\n",
                         static_cast<unsigned long long>(tick),p->mPosX/4096,p->mPosY/4096,p->mPosZ/4096);
        } else {
            if(!grounded || p->mHorzSpeed!=0)return input();
            const auto crouch=chomp_replay_button(0x400);
            const bool crouching=!std::strcmp(pc_player_state_name(p),"St_Crouch_Main");
            return input(crouching?crouch|jump:crouch);
        }
    }
    constexpr int lane[][2]={{2900,3630},{1000,3630},{-770,3630},{-1500,3500}};
    if(waypoint<std::size(lane)) {
        const int x=lane[waypoint][0],z=lane[waypoint][1];
        if(std::hypot(x*4096.0-p->mPosX,z*4096.0-p->mPosZ)>45*4096.0)return aim(x,z,23000);
        ++waypoint;
        return input();
    }
    auto *buddy=static_cast<daRedBombhei_c *>(dActor_c::FindWithActorID(181,nullptr));
    if(!buddy)return input();
    if(buddy->mCannonOpened) {
        if(wild_blue && std::hypot(-1800*4096.0-p->mPosX,3800*4096.0-p->mPosZ)>12*4096.0)
            return aim(-1800,3800,14500);
        return input();
    }
    const auto keys=tick%42<4?1:0;
    if(std::hypot(double(buddy->mPosX)-p->mPosX,double(buddy->mPosZ)-p->mPosZ)<105*4096.0)
        return input(keys);
    return aim(buddy->mPosX/4096,buddy->mPosZ/4096,14000,keys);
}

static bool replay_fortress_red_coin_collected=false;

static bool fortress_red_coin_present(int x,int z) {
    for(auto *coin=dActor_c::FindWithActorID(289,nullptr);coin;coin=dActor_c::FindWithActorID(289,coin))
        if(coin->aliveState==1 && std::abs(coin->mPosX-x*4096)<20*4096 &&
           std::abs(coin->mPosZ-z*4096)<20*4096)
            return true;
    return false;
}

static bool replay_fortress_summit_lift() {
    if(data_0209f2f8!=7 || !std::getenv("SM64DS_PC_TEST_FORTRESS_SUMMIT_LIFT"))return false;
    auto *player=static_cast<Player *>(data_0209f394[0]);
    if(!player || player->aliveState!=1)return false;

    enum Phase { Waiting, Boarding, Riding, Transferring, Finished };
    static Phase phase=Waiting;
    static unsigned lift_uid=0;
    static uint64_t began=0;
    const auto tick=ntr::rt_frame();
    const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
    const auto *floor=grounded?static_cast<dBgPi *>(player->mMeshClsn.GetFloorResult()):nullptr;
    const auto *owner=floor && floor->colliderIdx<24?floor->owner:nullptr;
    auto controls=[](uint16_t keys=0,int16_t x=0,int16_t y=0) {
        ntr::input_test_controls(true,keys,x,y);
        return true;
    };
    auto aim=[&](int x,int z,uint16_t keys,int limit) {
        const double dx=double(x)-player->mPosX, dz=double(z)-player->mPosZ;
        const double distance=std::hypot(dx,dz)/4096.0;
        if(distance<14)return controls(keys);
        const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        const double speed=std::clamp(distance*145.0,12000.0,double(limit));
        return controls(keys,static_cast<int16_t>(std::sin(angle)*speed),
                        static_cast<int16_t>(-std::cos(angle)*speed));
    };
    if(phase==Finished && replay_king_whomp_encounter(player))return true;
    if(player->mIsNoControl || player->mIsControlDisabled)return controls();
    if(phase==Finished && std::getenv("SM64DS_PC_TEST_FORTRESS_RED_TERRACE")) {
        static unsigned point=0;
        constexpr int route[][2]={{1591,-108},{1775,500},{1775,900},{1600,1000},{1480,1120},{1299,1266},
                                  {1100,1480},{900,1530},{725,1600},{650,1650},{650,2000},{650,2250},{540,2250}};
        if(point>=std::size(route)) {
            auto *bar=static_cast<daObjBk_Rotebar_c *>(dActor_c::FindWithActorID(51,nullptr));
            if(!bar || !fortress_red_coin_present(-247,2754))return controls();
            static bool boarding=false, supported=false, positioned=false;
            if(owner==bar && !supported) {
                supported=true;
                std::fprintf(stderr,"[native fortress rotating bar] boarded tick=%llu uid=%u\n",
                             static_cast<unsigned long long>(tick),bar->uniqueID);
            }
            if(!boarding && grounded && bar->mAngleY==0 && bar->mPauseTimer>=34) {
                boarding=true;
                std::fprintf(stderr,"[native fortress rotating bar] approach tick=%llu pause=%d\n",
                             static_cast<unsigned long long>(tick),int(bar->mPauseTimer));
            }
            if(boarding && !positioned) {
                if(owner==bar && player->mPosX<=-140*4096) {
                    positioned=true;
                    return controls();
                }
                return aim(-185*4096,2250*4096,0,bar->mPauseTimer>10?25000:18000);
            }
            if(positioned && owner==bar && uint16_t(bar->mAngleY)>=0x9000) {
                const double heading=uint16_t(bar->mAngleY)*6.283185307179586/65536.0;
                const int x=bar->mPosX+static_cast<int>(500*4096*std::cos(heading));
                const int z=bar->mPosZ-static_cast<int>(500*4096*std::sin(heading));
                return aim(x,z,0,22000);
            }
            return controls();
        }
        const int x=route[point][0],z=route[point][1];
        const bool coin=point==0 || point==5;
        const double distance=std::hypot(double(x)*4096-player->mPosX,double(z)*4096-player->mPosZ);
        if(grounded && std::abs(player->mPosY-2500*4096)<30*4096 &&
           (coin?!fortress_red_coin_present(x,z):distance<45*4096.0)) {
            std::fprintf(stderr,"[native fortress red terrace] reached tick=%llu point=%u coin=%u\n",
                         static_cast<unsigned long long>(tick),point,unsigned(coin));
            ++point;
            return controls();
        }
        return aim(x*4096,z*4096,0,point==0?20000:16000);
    }

    if(phase==Finished && std::getenv("SM64DS_PC_TEST_FORTRESS_TOWER_FIRST_STEP")) {
        static unsigned waypoint=0;
        static bool launched=false;
        constexpr int route[][2]={{875,950},{475,1080},{0,1100},{0,995}};
        if(std::getenv("SM64DS_PC_TEST_FORTRESS_TOWER_CORNER")) {
            static bool positioned=false;
            static uint64_t run=0, transfer=0;
            const auto jump=chomp_replay_button(2);
            if(transfer) {
                static uint64_t east_run=0, east_jump=0;
                if(east_jump) {
                    static bool east_arrived=false;
                    if(!east_arrived) {
                        if(!grounded || tick-east_jump<=5)return aim(690*4096,90*4096,jump,31000);
                        if(!owner || owner->actorID!=52 || owner->param1!=0xffff ||
                           owner->mPosY!=3900*4096)return controls();
                        east_arrived=true;
                    }
                    if(!std::getenv("SM64DS_PC_TEST_FORTRESS_TOWER_UPPER"))return controls();
                    struct Transfer {
                        int from_y, to_y, from_param, to_param;
                        int setup_x, setup_z, target_x, target_z;
                    };
                    constexpr Transfer upper[]={
                        {3900,4000,0xffff,0xff01, 640,-135, 490,-490},
                        {4000,4100,0xff01,0xffff, 10,-210, 90,-690},
                        {4100,4200,0xffff,0xff01, -135,-640, -490,-490},
                        {4200,4300,0xff01,0xffff, -210,-10, -690,-90},
                        {4300,4400,0xffff,0xff02, -640,135, -490,490},
                    };
                    static size_t leg=0;
                    static bool staged=false;
                    static uint64_t approach=0, launch=0;
                    if(leg==std::size(upper)) {
                        if(!std::getenv("SM64DS_PC_TEST_FORTRESS_TOWER_REWARD"))return controls();
                        static bool aligned=false, roof_jump=false, roof_landed=false;
                        static size_t roof_point=0;
                        constexpr int roof_route[][2]={{-265,290},{0,300},{285,260},{385,85}};
                        if(!roof_landed) {
                            if(roof_jump) {
                                if(owner && owner->actorID==49) {
                                    roof_landed=true;
                                    std::fprintf(stderr,"[native fortress tower] roof landing tick=%llu y=%d\n",
                                                 static_cast<unsigned long long>(tick),player->mPosY/4096);
                                    return controls();
                                }
                                return grounded?controls():aim(-285*4096,285*4096,jump,22000);
                            }
                            if(player->mState==&data_ov002_0211052c) {
                                roof_jump=true;
                                std::fprintf(stderr,"[native fortress tower] roof jump tick=%llu\n",
                                             static_cast<unsigned long long>(tick));
                                return aim(-285*4096,285*4096,jump,22000);
                            }
                            if(!owner || owner->actorID!=52 || owner->param1!=0xff02 ||
                               owner->mPosY<4900*4096)return controls();
                            if(!aligned) {
                                if(std::abs(int(static_cast<int16_t>(player->mAngleY-0x6000)))>600)
                                    return aim(-315*4096,315*4096,0,12000);
                                aligned=true;
                            }
                            if(player->mHorzSpeed!=0)return controls();
                            const auto crouch=chomp_replay_button(0x400);
                            const bool crouching=!std::strcmp(pc_player_state_name(player),"St_Crouch_Main");
                            return controls(crouching?crouch|jump:crouch);
                        }
                        if(roof_point<std::size(roof_route)) {
                            const int x=roof_route[roof_point][0]*4096,z=roof_route[roof_point][1]*4096;
                            if(std::hypot(double(x)-player->mPosX,double(z)-player->mPosZ)>24*4096)
                                return aim(x,z,0,14500);
                            ++roof_point;
                            return controls();
                        }
                        for(auto *actor=dActor_c::FindWithActorID(178,nullptr);actor;actor=dActor_c::FindWithActorID(178,actor)) {
                            const auto *star=static_cast<const daStar_c *>(actor);
                            if(star->aliveState==1 && star->param1==2 && star->mState==4)
                                return aim(star->mPosX,star->mPosZ,(!grounded || tick%75<35)?jump:0,14000);
                        }
                        return controls();
                    }
                    const auto &next=upper[leg];
                    if(launch) {
                        if(tick-launch<=5 || !grounded)
                            return aim(next.target_x*4096,next.target_z*4096,jump,31000);
                        if(owner && owner->actorID==52 && owner->param1==next.to_param &&
                           (next.to_param==0xff02 || owner->mPosY==next.to_y*4096)) {
                            std::fprintf(stderr,"[native fortress tower] upper landing tick=%llu leg=%zu uid=%u\n",
                                         static_cast<unsigned long long>(tick),leg+1,owner->uniqueID);
                            ++leg;
                            staged=false;
                            approach=launch=0;
                        }
                        return controls();
                    }
                    if(!owner || owner->actorID!=52 || owner->param1!=next.from_param ||
                       owner->mPosY!=next.from_y*4096)return controls();
                    const bool moving=next.from_param==0xff01;
                    if(!staged) {
                        const int x=next.setup_x*4096+(moving?owner->mPosX:0);
                        const int z=next.setup_z*4096+(moving?owner->mPosZ:0);
                        if(std::hypot(double(x)-player->mPosX,double(z)-player->mPosZ)>25*4096)
                            return aim(x,z,0,moving?18000:14000);
                        staged=true;
                    }
                    if(!approach && next.to_param==0xff01) {
                        for(auto *step=dActor_c::FindWithActorID(52,nullptr);step;step=dActor_c::FindWithActorID(52,step)) {
                            if(step->param1==next.to_param && step->mPosY==next.to_y*4096 &&
                               std::abs(step->mPosX)>=450*4096) {
                                approach=tick;
                                break;
                            }
                        }
                        if(!approach)return controls();
                    }
                    if(!approach)approach=tick;
                    if(tick-approach<8)return aim(next.target_x*4096,next.target_z*4096,0,31000);
                    launch=tick;
                    std::fprintf(stderr,"[native fortress tower] upper jump tick=%llu leg=%zu pos=(%d,%d,%d)\n",
                                 static_cast<unsigned long long>(tick),leg+1,player->mPosX/4096,
                                 player->mPosY/4096,player->mPosZ/4096);
                    return aim(next.target_x*4096,next.target_z*4096,jump,31000);
                }
                if(grounded && tick-transfer>5) {
                    if(std::getenv("SM64DS_PC_TEST_FORTRESS_TOWER_EAST") &&
                       owner && owner->actorID==52 && owner->param1==0xff01 &&
                       owner->mPosY==3800*4096) {
                        const int x=owner->mPosX+210*4096,z=owner->mPosZ+10*4096;
                        if(!east_run) {
                            if(std::hypot(double(x)-player->mPosX,double(z)-player->mPosZ)>25*4096)
                                return aim(x,z,0,18000);
                            east_run=tick;
                        }
                        if(tick-east_run<8)return aim(690*4096,90*4096,0,31000);
                        east_jump=tick;
                        std::fprintf(stderr,"[native fortress tower] east jump tick=%llu pos=(%d,%d,%d)\n",
                                     static_cast<unsigned long long>(tick),player->mPosX/4096,
                                     player->mPosY/4096,player->mPosZ/4096);
                        return aim(690*4096,90*4096,jump,31000);
                    }
                    return controls();
                }
                return aim(490*4096,490*4096,jump,31000);
            }
            if(owner && owner->actorID==52 && owner->param1==0xffff &&
               owner->mPosZ==700*4096) {
                if(!positioned) {
                    if(std::hypot(135.0-player->mPosX/4096.0,640.0-player->mPosZ/4096.0)>25)
                        return aim(135*4096,640*4096,0,14000);
                    positioned=true;
                }
                if(!run) {
                    for(auto *step=dActor_c::FindWithActorID(52,nullptr);step;step=dActor_c::FindWithActorID(52,step)) {
                        if(step->param1==0xff01 && step->mPosY==3800*4096 && step->mPosX>=450*4096) {
                            run=tick;
                            break;
                        }
                    }
                    if(!run)return controls();
                }
                if(tick-run<8)return aim(490*4096,490*4096,0,31000);
                transfer=tick;
                std::fprintf(stderr,"[native fortress tower] corner jump tick=%llu pos=(%d,%d,%d)\n",
                             static_cast<unsigned long long>(tick),player->mPosX/4096,player->mPosY/4096,
                             player->mPosZ/4096);
                return aim(490*4096,490*4096,jump,31000);
            }
        }
        if(owner && owner->actorID==52)return controls();
        if(waypoint<std::size(route)) {
            const int x=route[waypoint][0]*4096,z=route[waypoint][1]*4096;
            const bool final=waypoint+1==std::size(route);
            if(std::hypot(double(x)-player->mPosX,double(z)-player->mPosZ)>(final?25:42)*4096.0)
                return aim(x,z,0,final?12000:18000);
            ++waypoint;
            return controls();
        }
        if(!launched && player->mState==&data_ov002_0211052c) {
            launched=true;
            std::fprintf(stderr,"[native fortress tower] first backflip tick=%llu pos=(%d,%d,%d) yaw=%u\n",
                         static_cast<unsigned long long>(tick),player->mPosX/4096,player->mPosY/4096,
                         player->mPosZ/4096,unsigned(uint16_t(player->mAngleY)));
        }
        if(launched)return grounded?controls():aim(0,710*4096,chomp_replay_button(2),22000);
        if(!grounded || player->mHorzSpeed!=0)return controls();
        const auto crouch=chomp_replay_button(0x400);
        const bool crouching=!std::strcmp(pc_player_state_name(player),"St_Crouch_Main");
        return controls(crouching?crouch|chomp_replay_button(2):crouch);
    }
    if(phase==Waiting && grounded) {
        for(auto *actor=dActor_c::FindWithActorID(29,nullptr);actor;actor=dActor_c::FindWithActorID(29,actor)) {
            if(actor->aliveState!=1 || (actor->param1!=2 && actor->param1!=7) ||
               actor->mPosY>2660*4096 ||
               std::hypot(double(actor->mPosX)-player->mPosX,double(actor->mPosZ)-player->mPosZ)>260*4096.0)continue;
            lift_uid=actor->uniqueID;
            began=tick;
            phase=Boarding;
            std::fprintf(stderr,"[native fortress lift] boarding tick=%llu uid=%u\n",
                         static_cast<unsigned long long>(tick),lift_uid);
            break;
        }
    }
    if(phase==Boarding) {
        if(owner && owner->uniqueID==lift_uid) {
            phase=Riding;
            std::fprintf(stderr,"[native fortress lift] supported tick=%llu uid=%u y=%d\n",
                         static_cast<unsigned long long>(tick),lift_uid,player->mPosY);
        } else if(auto *lift=dActor_c::FindWithID(lift_uid)) {
            const auto jump=tick-began<46?chomp_replay_button(2):0;
            if(tick-began<10)return controls(jump);
            return aim(lift->mPosX,lift->mPosZ,jump,22000);
        }
    }
    if(phase==Riding && grounded && owner && owner->uniqueID==lift_uid && player->mPosY>=3550*4096) {
        began=tick;
        phase=Transferring;
        std::fprintf(stderr,"[native fortress lift] dismount tick=%llu uid=%u y=%d\n",
                     static_cast<unsigned long long>(tick),lift_uid,player->mPosY);
    }
    if(phase==Transferring) {
        if(grounded && (!owner || owner->actorID!=29) && player->mPosY>=3495*4096 &&
           player->mPosZ>=-550*4096) {
            phase=Finished;
            std::fprintf(stderr,"[native fortress lift] summit tick=%llu x=%d y=%d z=%d\n",
                         static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
        } else {
            return aim(850*4096,-420*4096,tick-began<55?chomp_replay_button(2):0,28500);
        }
    }
    return controls();
}

static bool replay_fortress_sliding_crossing(bool northbound=true) {
    if(data_0209f2f8!=7 || !std::getenv("SM64DS_PC_TEST_FORTRESS_SLIDING_CROSS"))return false;
    auto *player=static_cast<Player *>(data_0209f394[0]);
    if(!player || player->aliveState!=1)return false;
    auto controls=[](int16_t x=0,int16_t y=0) {
        ntr::input_test_controls(true,0,x,y);
        return true;
    };

    // Sample the original moving platforms and drive the stick. All
    // movement and support come from the same collision path as manual play.
    struct Crossing {unsigned index=0;bool moving=false;};
    static Crossing north,south;
    Crossing &progress=northbound?north:south;
    auto &crossing=progress.index;
    auto &underway=progress.moving;
    constexpr int north_platforms[]={-750,-1750,-2750},north_banks[]={-1180,-2180,-3200};
    constexpr int south_platforms[]={-1750,-750},south_banks[]={-1180,-360};
    const int *platform_z=northbound?north_platforms:south_platforms;
    const int *far_bank=northbound?north_banks:south_banks;
    if(crossing==(northbound?3u:2u) || player->mIsNoControl || player->mIsControlDisabled)return controls();
    if(player->mPosY<1000*4096)return controls();
    const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
    const bool reached=northbound?player->mPosZ<=far_bank[crossing]*4096:
                                  player->mPosZ>=far_bank[crossing]*4096;
    if(underway && grounded && reached) {
        std::fprintf(stderr,"[native fortress crossing] bank=%u tick=%llu x=%d z=%d\n",
                     crossing+1,static_cast<unsigned long long>(ntr::rt_frame()),
                     player->mPosX,player->mPosZ);
        ++crossing;
        if(northbound)replay_fortress_sliding_crossed=crossing==3;
        underway=false;
        return controls();
    }
    if(!underway) {
        for(auto *actor=dActor_c::FindWithActorID(55,nullptr);actor;actor=dActor_c::FindWithActorID(55,actor)) {
            if(actor->aliveState==1 && actor->mPosZ==platform_z[crossing]*4096 &&
               actor->mPosX>=3630*4096 && actor->mPrevAngleY==0x4000 && grounded) {
                underway=true;
                std::fprintf(stderr,"[native fortress crossing] depart=%u uid=%u tick=%llu\n",
                             crossing+1,actor->uniqueID,static_cast<unsigned long long>(ntr::rt_frame()));
                break;
            }
        }
        if(!underway)return controls();
    }
    const double dx=3750*4096.0-player->mPosX;
    const double dz=far_bank[crossing]*4096.0-player->mPosZ;
    const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
    return controls(static_cast<int16_t>(std::sin(angle)*26000),
                    static_cast<int16_t>(-std::cos(angle)*26000));
}

// The island route starts only after the original cap changes the active body.
static bool replay_dorrie_island(Player *player, uint64_t tick) {
    if (player->param1!=2 || player->mIsNoControl || player->mIsControlDisabled) return false;
    auto *rock=dActor_c::FindWithActorID(221,nullptr);
    while (rock && (rock->mAreaId!=5 || rock->param1!=0x104 || rock->aliveState!=1))
        rock=dActor_c::FindWithActorID(221,rock);
    const dActor_c *target=rock;
    if (!target) {
        for (auto *star=dActor_c::FindWithActorID(178,nullptr);star;star=dActor_c::FindWithActorID(178,star))
            if (star->mAreaId==5 && (star->param1&0xf)==1 && star->aliveState==1) {target=star;break;}
    }
    if (!target) return false;

    const double dx=double(target->mPosX)-player->mPosX;
    const double dz=double(target->mPosZ)-player->mPosZ;
    const double distance=std::hypot(dx,dz)/4096.0;
    const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
    const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
    const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
    const bool riding=floor && floor->colliderIdx<24 && floor->owner && floor->owner->actorID==168;
    static uint64_t launch=0, on_head=0;
    if (!on_head) {
        // Continue the ordinary climb after the cap pickup until Dorrie's
        // original lift animation has put Wario on her elevated head.
        if (!riding || player->mPosY<=-4250*4096) return false;
        on_head=tick;
        std::fprintf(stderr,"[native Dorrie island] head ready tick=%llu\n",
            static_cast<unsigned long long>(tick));
    }
    if (riding && !launch && (distance<2100 || tick-on_head>900) && player->mPosY>-4250*4096) {
        launch=tick;
        std::fprintf(stderr,"[native Dorrie island] launch tick=%llu distance=%.0f height=%d\n",
            static_cast<unsigned long long>(tick),distance,player->mPosY/4096);
    }
    if (tick%120==0) {
        std::fprintf(stderr,"[native Dorrie island] tick=%llu riding=%u distance=%.0f height=%d\n",
            static_cast<unsigned long long>(tick),unsigned(riding),distance,player->mPosY/4096);
    }
    const bool island=grounded && !riding && player->mPosY>=-4610*4096 && distance<1150;
    if (launch && !riding && !island && !std::strcmp(pc_player_state_name(player),"St_Swim_Main")) {
        // Follow the same button-driven yaw and upward stroke as a manual swim.
        const auto yaw=static_cast<int16_t>(std::atan2(dx,dz)*65536.0/6.283185307179586);
        const auto delta=static_cast<int16_t>(yaw-player->mAngleY);
        const int steer=int(delta)-int(player->mAngleYSpeed)*6;
        uint16_t buttons=(steer>768 ? 0x20 : steer< -768 ? 0x10 : 0)|0x80;
        if (std::abs(int(delta))<0x2000 && tick%24<12) buttons|=2;
        ntr::input_test_controls(true,buttons,0,0);
        return true;
    }
    const bool jumping=launch && tick-launch<42;
    const bool attack=island && rock && distance<315;
    const bool underneath_star=!rock && distance<65;
    const bool jump_for_star=underneath_star && target->mPosY-player->mPosY>55*4096 && tick%70<36;
    const auto desired_yaw=static_cast<int16_t>(std::atan2(dx,dz)*65536.0/6.283185307179586);
    const bool turn_on_head=!launch && riding && (tick-on_head)%90<6 &&
        std::abs(int(static_cast<int16_t>(desired_yaw-player->mAngleY)))>0x1500;
    const int magnitude=jumping ? 32767 : turn_on_head ? 10000 :
                        attack || underneath_star || (!launch && riding) ? 0 : distance<90 ? 9000 : 17000;
    ntr::input_test_controls(true,jumping || jump_for_star ? 2 : attack && tick%36<4 ? 1 : 0,
        static_cast<int16_t>(std::sin(angle)*magnitude),static_cast<int16_t>(-std::cos(angle)*magnitude));
    return true;
}

// Opt-in HMC replay. Observe original collision and move through normal input.
static bool replay_dorrie_cap(Player *player, uint64_t tick) {
    if (!std::getenv("SM64DS_PC_TEST_DORRIE_CAP") || data_0209f2f8!=13 ||
        player->mAreaId!=5 || player->mPosZ<0) return false;
    if (replay_dorrie_island(player,tick)) return true;
    const auto *cap=dActor_c::FindWithActorID(169,nullptr);
    if (!cap || cap->aliveState!=1 || cap->mAreaId!=5) return false;
    static uint64_t pound_started=0;
    if (pound_started && tick-pound_started<50) {
        const auto elapsed=tick-pound_started;
        const uint16_t buttons=elapsed<12 ? 2 : elapsed<32 && player->mIsAirborne ? 0x100 : 0;
        ntr::input_test_controls(true,buttons,0,0);
        return true;
    }
    const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
    const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
    const auto *dorrie=floor && floor->colliderIdx<24 ? floor->owner : nullptr;
    if (!dorrie || dorrie->actorID!=168) return false;

    const bool head_high=cap->mPosY-player->mPosY>240*4096;
    const auto *target=head_high ? dorrie : cap;
    const double dx=double(target->mPosX)-player->mPosX;
    const double dz=double(target->mPosZ)-player->mPosZ;
    const double distance=std::hypot(dx,dz)/4096.0;
    if (head_high && distance<45 && !pound_started) {
        pound_started=tick;
        std::fprintf(stderr,"[native Dorrie cap replay] ground pound begins tick=%llu\n",
            static_cast<unsigned long long>(tick));
        ntr::input_test_controls(true,2,0,0);
        return true;
    }
    const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
    const int magnitude=distance<35 ? 0 : distance<170 ? 10000 : 17000;
    if (tick%30==0) {
        std::fprintf(stderr,"[native Dorrie cap replay] tick=%llu dorrie=%u cap=%u head_high=%u distance=%.0f height=%d\n",
            static_cast<unsigned long long>(tick),unsigned(dorrie->uniqueID),unsigned(cap->uniqueID),
            unsigned(head_high),distance,(cap->mPosY-player->mPosY)/4096);
    }
    ntr::input_test_controls(true,0,static_cast<int16_t>(std::sin(angle)*magnitude),
                             static_cast<int16_t>(-std::cos(angle)*magnitude));
    return true;
}

static bool replay_direct_bully_arena_reached = false;

static bool replay_direct_bully_reward(Player *player)
{
    if (!std::getenv("SM64DS_PC_TEST_DIRECT_BULLY_REWARD"))
        return false;
    const daStar_c *reward = nullptr;
    for (auto *actor = dActor_c::FindWithActorID(178, nullptr); actor;
         actor = dActor_c::FindWithActorID(178, actor)) {
        const auto *star = static_cast<const daStar_c *>(actor);
        if (star->aliveState == 1 && star->mStarID == 1 && star->mKind == daStar_c::KIND_4 &&
            star->mState == daStar_c::STATE_IDLE && star->mPosZ < -6100 * 4096) {
            reward = star;
            break;
        }
    }
    if (!reward)
        return false;

    static bool aligned = false;
    static uint64_t jumps[3]{}, reward_jump = 0;
    const auto tick = ntr::rt_frame();
    const double x = player->mPosX / 4096.0, z = player->mPosZ / 4096.0;
    const bool grounded = player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
    const auto *floor = grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
    const auto *owner = floor && floor->colliderIdx < 24 ? floor->owner : nullptr;
    const bool on_bridge = owner && owner->actorID == 83;
    if (!aligned && grounded && std::abs(x) < 60 && std::abs(z + 4550) < 85) {
        aligned = true;
        std::fprintf(stderr, "[native direct Bully reward] bridge approach tick=%llu star=%u\n",
                     static_cast<unsigned long long>(tick), reward->uniqueID);
    }
    // Each set of three original blocks raises the walking surface by 150.
    // Start each jump while the player still has support from the lower row.
    constexpr int heights[] = {300, 450, 600};
    constexpr int takeoffs[] = {-5200, -5520, -5910};
    constexpr int landings[] = {-5460, -5815, -6300};
    const bool walking = !std::strcmp(pc_player_state_name(player), "St_Walk_Main");
    double target_z = aligned ? reward->mPosZ / 4096.0 : -4550.0;
    uint16_t buttons = 0;
    for (unsigned step = 0; step < 3; ++step) {
        if (aligned && on_bridge && !jumps[step] && z <= takeoffs[step] &&
            std::abs(player->mPosY / 4096 - heights[step]) <= 30 &&
            walking) {
            jumps[step] = tick;
            std::fprintf(stderr, "[native direct Bully reward] ramp jump=%u tick=%llu block=%u z=%.1f\n",
                         step + 1, static_cast<unsigned long long>(tick), owner->uniqueID, z);
        }
        if (jumps[step] && tick - jumps[step] < 30)
            buttons = 2;
        // Brake into the middle of each landing. Continuing at full speed
        // reaches the following wall before the landing animation ends.
        if (jumps[step] && tick - jumps[step] < 75 && !grounded)
            target_z = landings[step];
    }
    if (aligned && grounded && !owner && walking && !reward_jump &&
        player->mPosY >= 745 * 4096 && z <= -6510) {
        reward_jump = tick;
        std::fprintf(stderr, "[native direct Bully reward] Star jump tick=%llu z=%.1f\n",
                     static_cast<unsigned long long>(tick), z);
    }
    if (reward_jump && tick - reward_jump < 32)
        buttons = 2;
    const double distance = std::hypot(x, target_z - z);
    const double magnitude = distance < 35 ? 0 : std::clamp(distance * 90, 11000.0, 28000.0);
    constexpr double turn = 6.283185307179586 / 65536.0;
    const double heading = std::atan2(-x, target_z - z) - GetAngleToCamera(0) * turn;
    ntr::input_test_controls(true, buttons, static_cast<int16_t>(std::sin(heading) * magnitude),
                             static_cast<int16_t>(-std::cos(heading) * magnitude));
    return true;
}

// Drive the existing encounters through ordinary controller input for QA.
static bool replay_big_bully_combat() {
    const bool direct = std::getenv("SM64DS_PC_TEST_DIRECT_BULLY_COMBAT") != nullptr;
    const bool fight_small_bullies = !direct && std::getenv("SM64DS_PC_TEST_SMALL_BULLY_COMBAT");
    const bool interior_dodges = fight_small_bullies &&
        std::getenv("SM64DS_PC_TEST_EARNED_BULLY_MISSION");
    const bool enabled = direct ? replay_direct_bully_arena_reached :
        replay_course_route_waypoint >= (fight_small_bullies ? 193u : 197u) &&
        std::getenv("SM64DS_PC_TEST_BIG_BULLY_COMBAT");
    if (data_0209f2f8 != 14 || !enabled)
        return false;
    auto *player = static_cast<Player *>(data_0209f394[0]);
    if (!player || player->aliveState != 1 || player->mIsControlDisabled || player->mIsNoControl)
        return false;

    static unsigned boss_uid = 0;
    static uint64_t dodge_until = 0, jump_until = 0, attack_until = 0, next_attack = 0;
    static double dodge_heading = 0;
    const auto tick = ntr::rt_frame();
    if (fight_small_bullies && !boss_uid &&
        (player->mPosZ > -5150 * 4096 || player->mPosY < 295 * 4096 ||
         !player->mMeshClsn.IsOnGround() || player->mIsAirborne))
        return false;
    auto *boss = static_cast<daBDonketu_c *>(boss_uid ? dActor_c::FindWithID(boss_uid) : nullptr);
    if (!boss_uid) {
        for (auto *actor = dActor_c::FindWithActorID(216, nullptr); actor;
             actor = dActor_c::FindWithActorID(216, actor)) {
            auto *candidate = static_cast<daBDonketu_c *>(actor);
            const bool target_boss = direct ? candidate->param1 == 0xff01 : (fight_small_bullies ?
                candidate->mNumBulliesKilled <= 4 : candidate->mNumBulliesKilled == 4) &&
                candidate->mPosX > 2500 * 4096 && candidate->mPosZ < -4400 * 4096;
            if (candidate->aliveState == 1 && target_boss) {
                boss = candidate;
                boss_uid = candidate->uniqueID;
                break;
            }
        }
    }
    if (!boss_uid)
        return false;

    uint16_t buttons = 0;
    double heading = 0, magnitude = 0;
    const double x = player->mPosX / 4096.0, z = player->mPosZ / 4096.0;
    const char *state = pc_player_state_name(player);
    const bool ready = !player->mIsAirborne &&
        (!std::strcmp(state, "St_Walk_Main") || !std::strcmp(state, "St_Wait_Main") ||
         !std::strcmp(state, "St_Land_Main"));
    constexpr double angle_unit = 6.283185307179586 / 65536.0;
    const double center_x = direct ? 0 : 3750, center_z = direct ? -4245 : -5500;
    const auto is_charging = [](daOts_c &candidate, int bearing) {
        return candidate.tail().mState == daOts_c::STATE_CHASE &&
            candidate.mHorzSpeed >= 12 * 4096 &&
            std::abs(int(static_cast<s16>(bearing + 0x8000 - candidate.mPrevAngleY))) < 0x2400;
    };
    const bool waiting_for_boss = fight_small_bullies && boss && boss->mNumBulliesKilled < 4;
    daOts_c *enemy = waiting_for_boss ? nullptr : boss;
    daOts_c *charge_threat = nullptr;
    if (waiting_for_boss) {
        double nearest = 2000;
        double nearest_charge = 250;
        for (auto *actor = dActor_c::FindWithActorID(215, nullptr); actor;
             actor = dActor_c::FindWithActorID(215, actor)) {
            auto *candidate = static_cast<daDonketu_c *>(actor);
            if (candidate->aliveState != 1 || unsigned(candidate->mBigBullyID) != boss_uid ||
                candidate->tail().mState >= daOts_c::STATE_DYING)
                continue;
            const double dx = candidate->mPosX / 4096.0 - x;
            const double dz = candidate->mPosZ / 4096.0 - z;
            const double distance = std::hypot(dx, dz);
            if (distance < nearest) {
                nearest = distance;
                enemy = candidate;
            }
            // The closer Bully can still be stunned while the other charges.
            if (boss->mNumBulliesKilled == 1 && distance < nearest_charge &&
                is_charging(*candidate, static_cast<int>(std::atan2(dx, dz) / angle_unit))) {
                nearest_charge = distance;
                charge_threat = candidate;
            }
        }
        if (charge_threat) enemy = charge_threat;
    }
    const bool small = waiting_for_boss && enemy;
    if (enemy && enemy->aliveState == 1 && enemy->tail().mState < daOts_c::STATE_DYING) {
        const double bx = enemy->mPosX / 4096.0, bz = enemy->mPosZ / 4096.0;
        const double dx = bx - x, dz = bz - z;
        const double distance = std::hypot(dx, dz);
        const double bearing = std::atan2(dx, dz);
        const double center_distance = std::hypot(center_x - x, center_z - z);
        const auto desired = static_cast<int>(bearing / angle_unit);
        const bool facing = std::abs(int(static_cast<s16>(desired - player->mAngleY))) < 0x1000;
        const bool charging = is_charging(*enemy, desired);
        const bool attack_ready = ready && facing && !player->mPunchKickCooldown &&
            tick >= next_attack && enemy->tail().mState != daOts_c::STATE_KNOCKED_BACK;
        const double strike_range = small ? (charging ? 325 : 225) : (charging ? 365 : 250);
        if (ready && tick >= dodge_until && tick >= attack_until &&
            charging && distance < (small ? 310 : 430) &&
            (charge_threat || center_distance > 660 || !facing || distance < (small ? 135 : 200))) {
            const double side = (center_x - x) * std::cos(bearing) - (center_z - z) * std::sin(bearing);
            dodge_heading = bearing + (side >= 0 ? 1.570796326794897 : -1.570796326794897);
            const double dodge_x = x + 380 * std::sin(dodge_heading);
            const double dodge_z = z + 380 * std::cos(dodge_heading);
            if (interior_dodges &&
                (dodge_x < 3100 || dodge_x > 4530 || dodge_z < -5830 || dodge_z > -5010)) {
                dodge_heading = std::atan2(center_x - x, center_z - z);
                std::fprintf(stderr, "[native Big Bully replay] inward dodge tick=%llu\n",
                             static_cast<unsigned long long>(tick));
            }
            dodge_until = tick + 34;
            jump_until = tick + 27;
            std::fprintf(stderr, "[native Big Bully replay] dodge tick=%llu enemy=%u distance=%.1f\n",
                         static_cast<unsigned long long>(tick), unsigned(enemy->uniqueID), distance);
        }
        if (tick < dodge_until) {
            heading = dodge_heading;
            magnitude = 25500;
            if (tick < jump_until) buttons = 2;
        } else if (tick < attack_until) {
            heading = bearing;
            magnitude = 10000;
            buttons = 1;
        } else if (attack_ready && distance < strike_range) {
            heading = bearing;
            magnitude = 10000;
            buttons = 1;
            // The game samples input less often than the renderer. Keep the
            // press long enough for the next gameplay update to see its edge.
            attack_until = tick + 6;
            next_attack = tick + 12;
            std::fprintf(stderr, "[native Big Bully replay] attack tick=%llu enemy=%u distance=%.1f\n",
                         static_cast<unsigned long long>(tick), unsigned(enemy->uniqueID), distance);
        } else {
            heading = bearing;
            magnitude = distance > 345 ? 24500 : 14000;
            const double enemy_radius = std::hypot(bx - center_x, bz - center_z);
            if (small && interior_dodges &&
                (x < 3090 || x > 4570 || z < -5860 || z > -4970)) {
                heading = std::atan2(center_x - x, center_z - z);
                magnitude = 25000;
            } else if (small && distance > 270 && center_distance > enemy_radius + 100) {
                heading = std::atan2(center_x - x, center_z - z);
                magnitude = 25000;
            } else if (direct && enemy->tail().mState == daOts_c::STATE_LEDGE_TURN && distance > strike_range) {
                // Close from the stone side even when the boss straddles two
                // edges. The usual circular limit cannot reach those corners.
                const double aim_x = std::clamp(bx * 0.82, -660.0, 660.0);
                const double aim_z = std::clamp(center_z + (bz - center_z) * 0.82, -4820.0, -3700.0);
                heading = std::atan2(aim_x - x, aim_z - z);
                magnitude = 18500;
            } else if (center_distance > (direct ? 620 : 690) && distance > 360) {
                heading = std::atan2(center_x - x, center_z - z);
                magnitude = 25000;
            }
        }
    } else if (direct) {
        if (replay_direct_bully_reward(player))
            return true;
        const double dx = center_x - x, dz = center_z - z;
        heading = std::atan2(dx, dz);
        magnitude = std::hypot(dx, dz) > 135 ? 14500 : 0;
    } else if (!waiting_for_boss) {
        for (auto *star = dActor_c::FindWithActorID(178, nullptr); star;
             star = dActor_c::FindWithActorID(178, star)) {
            if (star->aliveState != 1 || star->mPosX < 2500 * 4096 ||
                star->mPosZ > -4400 * 4096)
                continue;
            const double dx = star->mPosX / 4096.0 - x, dz = star->mPosZ / 4096.0 - z;
            const double distance = std::hypot(dx, dz);
            heading = std::atan2(dx, dz);
            magnitude = distance > 180 ? 20000 : distance > 45 ? 11000 : 0;
            if (ready && distance < 260 && star->mPosY - player->mPosY > 100 * 4096 &&
                tick >= dodge_until) {
                jump_until = tick + 35;
                dodge_until = tick + 85;
            }
            if (tick < jump_until) buttons = 2;
            break;
        }
    }
    heading -= GetAngleToCamera(0) * angle_unit;
    ntr::input_test_controls(true, buttons, static_cast<int16_t>(std::sin(heading) * magnitude),
                             static_cast<int16_t>(-std::cos(heading) * magnitude));
    return true;
}

// Follow Snowman's Land's authored Bully and reward with ordinary controller input.
static bool replay_chill_bully_combat() {
    const char *enabled = std::getenv("SM64DS_PC_TEST_CHILL_BULLY_COMBAT");
    if (!enabled || std::strcmp(enabled, "1") || data_0209f2f8 != 19 ||
        replay_course_route_waypoint < 62)
        return false;
    auto *player = static_cast<Player *>(data_0209f394[0]);
    if (!player || player->aliveState != 1 || player->mIsControlDisabled || player->mIsNoControl ||
        player->mPosY < 1300 * 4096)
        return false;

    constexpr double angle_unit = 6.283185307179586 / 65536.0;
    const double x = player->mPosX / 4096.0, z = player->mPosZ / 4096.0;
    const char *state = pc_player_state_name(player);
    const bool ready = !player->mIsAirborne &&
        (!std::strcmp(state, "St_Walk_Main") || !std::strcmp(state, "St_Wait_Main") ||
         !std::strcmp(state, "St_Land_Main"));
    const auto steer = [&](double aim_x, double aim_z, double magnitude, uint16_t buttons) {
        const double angle = std::atan2(aim_x - x, aim_z - z) - GetAngleToCamera(0) * angle_unit;
        ntr::input_test_controls(true, buttons, static_cast<int16_t>(std::sin(angle) * magnitude),
                                 static_cast<int16_t>(-std::cos(angle) * magnitude));
    };

    static uint64_t attack_until = 0, next_attack = 0, jump_until = 0, next_jump = 0;
    static unsigned observed_uid = 0;
    static unsigned strong_hits = 0;
    static int observed_state = -1;
    static bool flank = false;
    const auto tick = ntr::rt_frame();
    for (auto *actor = dActor_c::FindWithActorID(217, nullptr); actor;
         actor = dActor_c::FindWithActorID(217, actor)) {
        if (actor->aliveState != 1 || actor->param1 != 0xff02)
            continue;
        auto &bully = *static_cast<daOts_c *>(actor);
        const int bully_state = bully.tail().mState;
        const double bx = bully.mPosX / 4096.0, bz = bully.mPosZ / 4096.0;
        const double distance = std::hypot(bx - x, bz - z);
        if (observed_uid != actor->uniqueID || observed_state != bully_state) {
            if (observed_uid != actor->uniqueID) {
                flank = false;
                strong_hits = 0;
            }
            if (bully_state == daOts_c::STATE_KNOCKED_BACK && bully.mHorzSpeed > 30 * 4096) {
                flank = true;
                ++strong_hits;
            }
            observed_uid = actor->uniqueID;
            observed_state = bully_state;
            std::fprintf(stderr, "[native Chill Bully replay] tick=%llu uid=%u state=%d speed=%.1f x=%.1f z=%.1f player_x=%.1f player_z=%.1f\n",
                         static_cast<unsigned long long>(tick), observed_uid, bully_state,
                         bully.mHorzSpeed / 4096.0, bx, bz, x, z);
        }
        if (bully_state >= daOts_c::STATE_DYING)
            break;
        const auto bearing = static_cast<int>(std::atan2(bx - x, bz - z) / angle_unit);
        const bool facing = std::abs(int(static_cast<s16>(bearing - player->mAngleY))) < 0x1000;
        const bool west_finish = strong_hits >= 3 && bx < -135 && bz > -4480;
        const bool facing_west = std::abs(int(static_cast<s16>(0xc000 - player->mAngleY))) < 0x8c0;
        const bool west_line = x > bx && std::abs(bz - z) < 65 && facing_west;
        const bool charging = bully_state == daOts_c::STATE_CHASE && bully.mHorzSpeed >= 12 * 4096 &&
            std::abs(int(static_cast<s16>(bearing + 0x8000 - bully.mPrevAngleY))) < 0x2400;
        // The first two hits establish the westward line. On the later
        // wind-ups Mario needs to start the punch before stepping closer.
        const double strike_range = charging ? 295 : strong_hits >= 2 ? 245 : flank ? 200 : 170;
        const bool strike = ready && facing && !player->mPunchKickCooldown && tick >= next_attack &&
            bully_state != daOts_c::STATE_KNOCKED_BACK && distance < strike_range &&
            (!west_finish || west_line);
        if (strike) {
            attack_until = tick + 6;
            next_attack = tick + 20;
            std::fprintf(stderr, "[native Chill Bully replay] attack tick=%llu distance=%.1f\n",
                         static_cast<unsigned long long>(tick), distance);
        }
        if (tick < attack_until)
            steer(west_finish ? x - 200 : bx, west_finish ? z : bz, 12000, 1);
        else if (west_finish) {
            // Aim along the west rim's open water. A northwestern punch
            // reaches the sloped bank below the arena, where the Bully survives.
            const double aim_x = -45;
            const double aim_z = -4045;
            const double separation = std::hypot(aim_x - x, aim_z - z);
            if (separation > 55 && !west_line)
                steer(aim_x, aim_z, separation > 140 ? 28500 : 15000, 0);
            else
                steer(x - 200, z, facing_west ? 0 : 12000, 0);
        }
        else if (flank && bully_state == daOts_c::STATE_KNOCKED_BACK && bx < 395) {
            // Brake southeast of the stunned Bully and face across the arena
            // before it recovers. Running all the way to its latitude left
            // Mario turning through its attack range.
            const double aim_x = bx + 195;
            const double aim_z = bz - 75;
            const double separation = std::hypot(aim_x - x, aim_z - z);
            if (separation > 100)
                steer(aim_x, aim_z, separation > 165 ? 24500 : 15000, 0);
            else
                steer(bx, bz, facing ? 0 : 12000, 0);
        } else if (bully_state == daOts_c::STATE_KNOCKED_BACK || x > 645 || x < -200 || z < -4990 || z > -3900)
            steer(245, -4530, std::hypot(x - 245, z + 4530) > 110 ? 23000 : 0, 0);
        else
            steer(bx, bz, distance > 240 ? 23000 : 14000, 0);
        return true;
    }

    for (auto *star = dActor_c::FindWithActorID(178, nullptr); star;
         star = dActor_c::FindWithActorID(178, star)) {
        if (star->aliveState != 1 || star->param1 != 0x42 || star->mPosY < 1320 * 4096)
            continue;
        const double sx = star->mPosX / 4096.0, sz = star->mPosZ / 4096.0;
        const double distance = std::hypot(sx - x, sz - z);
        if (ready && distance < 175 && star->mPosY > player->mPosY + 75 * 4096 && tick >= next_jump) {
            jump_until = tick + 18;
            next_jump = tick + 85;
        }
        steer(sx, sz, distance > 135 ? 19000 : distance > 42 ? 11000 : 0, tick < jump_until ? 2 : 0);
        return true;
    }
    steer(245, -4530, std::hypot(x - 245, z + 4530) > 110 ? 17500 : 0, 0);
    return true;
}

// Replay the rim knockbacks and retreats using ordinary controller input.
static bool replay_chief_chilly_counter() {
    if (data_0209f2f8 != 49 || !std::getenv("SM64DS_PC_AUTOMATION_ONLY") ||
        !std::getenv("SM64DS_PC_TEST_CHIEF_CHILLY_COUNTER"))
        return false;
    auto *player = static_cast<Player *>(data_0209f394[0]);
    if (!player || player->aliveState != 1)
        return false;
    const auto tick = ntr::rt_frame();
    const double x = player->mPosX / 4096.0, z = player->mPosZ / 4096.0;
    constexpr double angle_unit = 6.283185307179586 / 65536.0;
    const auto steer = [&](double aim_x, double aim_z, double magnitude, uint16_t buttons) {
        const double heading = std::atan2(aim_x - x, aim_z - z) - GetAngleToCamera(0) * angle_unit;
        ntr::input_test_controls(true, buttons, static_cast<int16_t>(std::sin(heading) * magnitude),
                                 static_cast<int16_t>(-std::cos(heading) * magnitude));
    };
    if (std::getenv("SM64DS_PC_TEST_CHIEF_CHILLY_KEY")) {
        auto *key = static_cast<daObjKey_c *>(dActor_c::FindWithActorID(282, nullptr));
        if (key && key->aliveState == 1 && key->mState == 4) {
            const double kx = key->mPosX / 4096.0, kz = key->mPosZ / 4096.0;
            const double distance = std::hypot(kx - x, kz - z);
            const bool ready = key->mStep == 2 && !key->mPlayer &&
                !player->mIsControlDisabled && !player->mIsNoControl;
            steer(kx, kz, ready && distance > 65 ? (distance > 250 ? 23000 : 14000) : 0, 0);
            return true;
        }
    }
    auto *boss = static_cast<daKing_Donketu_c *>(dActor_c::FindWithActorID(218, nullptr));
    if (!boss || boss->aliveState != 1)
        return false;
    extern daKing_Donketu_c::State data_ov073_02123360;
    extern daKing_Donketu_c::State data_ov073_02123390;
    extern daKing_Donketu_c::State data_ov073_021233a0;
    extern daKing_Donketu_c::State data_ov073_021233d0;
    extern daKing_Donketu_c::State data_ov073_02123410;
    enum class Approach { Bait, Side, Inward, Attack };
    static Approach approach = Approach::Bait;
    static unsigned boss_uid = 0;
    static uint64_t attack_until = 0;
    static uint64_t side_jump_until = 0;
    static uint64_t defeat_talk_tick = 0;
    static bool reached_center = false;
    static bool second_started = false;
    static bool final_started = false;
    if (boss_uid != unsigned(boss->uniqueID)) {
        boss_uid = unsigned(boss->uniqueID);
        approach = Approach::Bait;
        attack_until = 0;
        side_jump_until = 0;
        defeat_talk_tick = 0;
        reached_center = false;
        second_started = false;
        final_started = false;
    }
    if (final_started && boss->mState == &data_ov073_02123410) {
        if (!defeat_talk_tick) {
            defeat_talk_tick = tick;
            std::fprintf(stderr, "[native Chief Chilly replay] defeat dialogue tick=%llu\n",
                         static_cast<unsigned long long>(tick));
        }
        const auto elapsed = tick - defeat_talk_tick;
        ntr::input_test_controls(true, elapsed >= 140 && elapsed % 40 < 6 ? 1 : 0, 0, 0);
        return true;
    }
    if (player->mIsControlDisabled || player->mIsNoControl)
        return false;
    if (final_started && boss->mState == &data_ov073_021233d0) {
        const double bx = boss->mPosX / 4096.0, bz = boss->mPosZ / 4096.0;
        const double distance = std::hypot(bx - x, bz - z);
        const int desired = static_cast<int>(std::atan2(bx - x, bz - z) / angle_unit);
        const bool facing = std::abs(int(static_cast<s16>(desired - player->mAngleY))) < 0x1100;
        const char *state = pc_player_state_name(player);
        const bool ready = !player->mIsAirborne &&
            (!std::strcmp(state, "St_Walk_Main") || !std::strcmp(state, "St_Wait_Main"));
        if (ready && facing && distance <= 335 && !player->mPunchKickCooldown && tick >= attack_until) {
            attack_until = tick + 6;
            std::fprintf(stderr, "[native Chief Chilly replay] finisher tick=%llu distance=%.1f\n",
                         static_cast<unsigned long long>(tick), distance);
        }
        steer(bx, bz, distance > 300 ? 14000 : 0, tick < attack_until ? 1 : 0);
        return true;
    }
    const bool chase = boss->mState == &data_ov073_02123360 ||
                       boss->mState == &data_ov073_02123390 ||
                       boss->mState == &data_ov073_021233a0;
    const bool second = boss->mHitsRemaining == 2;
    if (second && reached_center && !second_started && chase) {
        second_started = true;
        approach = Approach::Bait;
        attack_until = 0;
        std::fprintf(stderr, "[native Chief Chilly replay] second bait tick=%llu\n",
                     static_cast<unsigned long long>(tick));
    }
    if (second && !second_started) {
        if (!reached_center && z >= -1060 && std::abs(x) < 850) {
            reached_center = true;
            std::fprintf(stderr, "[native Chief Chilly replay] center tick=%llu player=%.1f,%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
        steer(570, -930, reached_center ? 0 : 24000, 0);
        return true;
    }
    const bool final = boss->mHitsRemaining == 1 && second_started;
    if (final && !final_started && chase) {
        final_started = true;
        approach = Approach::Bait;
        attack_until = 0;
        side_jump_until = 0;
        std::fprintf(stderr, "[native Chief Chilly replay] final bait tick=%llu\n",
                     static_cast<unsigned long long>(tick));
    }
    if (final && !final_started) {
        const double radius = std::hypot(x, z);
        steer(0, 0, radius > 950 ? 24000 : 0, 0);
        return true;
    }
    if ((!second && !final && boss->mHitsRemaining != 3) || !chase)
        return false;
    const double bx = boss->mPosX / 4096.0, bz = boss->mPosZ / 4096.0;
    const double dx = bx - x, dz = bz - z;
    const double distance = std::hypot(dx, dz);
    // Keep the phase-two bait on Luigi's side of the rink, away from
    // the charge along the west half, then cut inside from the east.
    const auto previous = approach;
    const double bait_z = final ? -1070 : second ? -1540 : -1750;
    const double bait_distance = final ? 570 : second ? 625 : 680;
    if (approach == Approach::Bait && z < bait_z &&
        (distance < bait_distance || bz < -1520))
        approach = Approach::Side;
    if (approach == Approach::Side && x > (final ? 630 : second ? 800 : 430))
        approach = Approach::Inward;
    if (approach == Approach::Inward && z > bz + 275)
        approach = Approach::Attack;
    if (previous != approach)
        std::fprintf(stderr, "[native Chief Chilly replay] tick=%llu approach=%d player=%.1f,%.1f boss=%.1f,%.1f\n",
                     static_cast<unsigned long long>(tick), int(approach), x, z, bx, bz);

    double aim_x = final ? 350 : second ? 550 : 0;
    double aim_z = final ? -1260 : second ? -1870 : -2120;
    double magnitude = final ? 22500 : 26000;
    uint16_t buttons = 0;
    if (approach == Approach::Side) {
        aim_x = final ? 800 : second ? 990 : 650;
        aim_z = final ? -1030 : second ? -1570 : -1950;
    } else if (approach == Approach::Inward) {
        aim_x = final ? 800 : second ? 990 : 650;
        aim_z = bz + 450;
    } else if (approach == Approach::Attack) {
        const double radius = (std::max)(1.0, std::hypot(bx, bz));
        const double outward = (dx * bx + dz * bz) / radius;
        const double attack_bearing = std::atan2(dx, dz);
        const int desired = static_cast<int>(attack_bearing / angle_unit);
        const bool facing = std::abs(int(static_cast<s16>(desired - player->mAngleY))) < 0x1100;
        const char *state = pc_player_state_name(player);
        const bool ready = !player->mIsAirborne &&
            (!std::strcmp(state, "St_Walk_Main") || !std::strcmp(state, "St_Wait_Main"));
        // The second phase's surviving southeast ice supports the boss out
        // to about 2320 units. Leave room for the original punch to connect
        // while the boss is still outside the previous 1515-unit contact.
        constexpr double diagonal = 0.7071067811865475;
        const double face = (std::max)({std::abs(bx), std::abs(bz), (std::abs(bx) + std::abs(bz)) * diagonal});
        const bool at_rim = final ? face > 1100 && distance < 375 :
            !second || ((bx - bz) * diagonal > 1850 && distance < 335);
        if (ready && !player->mPunchKickCooldown && facing && distance < 425 && at_rim &&
            outward > distance * 0.72 && tick >= attack_until && boss->mState != &data_ov073_021233a0) {
            attack_until = tick + 6;
            std::fprintf(stderr, "[native Chief Chilly replay] attack tick=%llu distance=%.1f outward=%.1f boss=%.1f,%.1f\n",
                         static_cast<unsigned long long>(tick), distance, outward, bx, bz);
        }
        if (tick < attack_until || outward > distance * 0.72) {
            aim_x = bx;
            aim_z = bz;
            magnitude = distance > 440 ? 22000 : 11500;
            if (tick < attack_until) buttons = 1;
        } else {
            aim_x = bx * (radius - 360) / radius;
            aim_z = bz * (radius - 360) / radius;
            magnitude = 21000;
        }
    }
    if (approach == Approach::Bait && std::hypot(x - aim_x, z - aim_z) < 140)
        magnitude = 0;
    if ((second || final) && approach == Approach::Side && !side_jump_until &&
        !player->mIsAirborne && distance < 590) {
        side_jump_until = tick + 10;
        std::fprintf(stderr, "[native Chief Chilly replay] side jump tick=%llu distance=%.1f\n",
                     static_cast<unsigned long long>(tick), distance);
    }
    if ((second || final) && tick < side_jump_until)
        buttons |= 2;
    steer(aim_x, aim_z, magnitude, buttons);
    return true;
}

// Use the contact and takeoff positions observed in the successful route.
// Platform phase continues to affect the real player and collider.
static uint16_t replay_lava_platform_jump(Player *player, unsigned waypoint) {
    const bool arena = waypoint == 193;
    const bool east_mesh_takeoff = (waypoint == 167 || waypoint == 172) &&
        std::getenv("SM64DS_PC_TEST_LAVA_MESH_LIFT_ROUTE");
    const bool guarded_island = east_mesh_takeoff && waypoint == 172;
    if (data_0209f2f8 != 14 || (!arena && !guarded_island && (waypoint < 160 || waypoint > 167)) ||
        (!east_mesh_takeoff && !std::getenv("SM64DS_PC_TEST_LAVA_PLATFORM_JUMPS")))
        return 0;
    struct Takeoff {
        unsigned actor;
        bool use_x;
        int coordinate;
        int direction;
        unsigned hold;
        int minimum_y = 0;
    };
    constexpr Takeoff takeoffs[] = {
        {0, false, 2920, -1, 48, 145},
        {72, false, 2320, -1, 48}, {72, true, 1465, -1, 48},
        {72, false, 1850, -1, 58}, {71, false, -620, 1, 58},
        {72, true, 2180, 1, 60}, {76, true, 3045, 1, 60},
        {76, false, 1120, -1, 60},
        {75, false, -3960, -1, 70}, {0, false, -4760, -1, 55, 295},
        {0, true, 5950, 1, 52, 295},
    };
    static unsigned jumped_waypoint = 0;
    static unsigned last_takeoff = 0;
    static uint64_t hold_until = 0;
    const auto tick = ntr::rt_frame();
    const bool already_jumped = jumped_waypoint == waypoint;
    if (already_jumped && tick < hold_until) {
        // The original menu can shift arrival at this platform when a Star
        // is already recorded. Time the airborne kick from the real takeoff.
        const bool ledge_kick = arena && last_takeoff == 8 &&
            std::getenv("SM64DS_PC_TEST_DIRECT_BULLY_LIFT") &&
            tick >= hold_until - 40 && tick < hold_until - 34;
        return 2 | (ledge_kick ? 1 : 0);
    }
    if (already_jumped && (!arena || last_takeoff == 9))
        return 0;

    const unsigned index = guarded_island ? 10 : arena ? (already_jumped ? 9 : 8) : waypoint - 160;
    const auto &takeoff = takeoffs[index];
    const int coordinate = takeoff.use_x ? int(player->mPosX) : int(player->mPosZ);
    if (!player->mMeshClsn.IsOnGround() || player->mIsAirborne ||
        std::strcmp(pc_player_state_name(player), "St_Walk_Main") ||
        (guarded_island && player->mHorzSpeed < 16 * 4096) ||
        takeoff.direction * (coordinate - takeoff.coordinate * 4096) < 0)
        return 0;
    const auto *floor = static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult());
    if (!floor)
        return 0;
    const auto *owner = floor->colliderIdx < 24 ? floor->owner : nullptr;
    if ((takeoff.actor && (!owner || owner->actorID != takeoff.actor)) ||
        (!takeoff.actor && (owner || player->mPosY < takeoff.minimum_y * 4096)))
        return 0;

    jumped_waypoint = waypoint;
    last_takeoff = index;
    hold_until = tick + takeoff.hold;
    std::fprintf(stderr, "[native lava platform jump] tick=%llu waypoint=%u actor=%u pos=%d,%d,%d speed=%d\n",
                 static_cast<unsigned long long>(tick), waypoint, takeoff.actor,
                 int(player->mPosX), int(player->mPosY), int(player->mPosZ), int(player->mHorzSpeed));
    return 2;
}

static const dActor_c *find_direct_bully_lift()
{
    for (auto *actor = dActor_c::FindWithActorID(69, nullptr); actor;
         actor = dActor_c::FindWithActorID(69, actor)) {
        if (actor->aliveState == 1 && actor->param1 == 0x100 && actor->mPosZ == -4500 * 4096)
            return actor;
    }
    return nullptr;
}

static void replay_direct_bully_lift(Player *player)
{
    enum class Phase { Approach, Board, Ride, Dismount, Done };
    static Phase phase = Phase::Approach;
    static uint64_t jump_at = 0, boarded_at = 0, dismount_at = 0;
    const auto tick = ntr::rt_frame();
    const double px = player->mPosX / 4096.0, pz = player->mPosZ / 4096.0;
    const bool grounded = player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
    const auto *floor = grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
    const auto *owner = floor && floor->colliderIdx < 24 ? floor->owner : nullptr;
    const char *state = pc_player_state_name(player);
    const bool waiting = !std::strcmp(state, "St_Wait_Main");
    const bool walking = !std::strcmp(state, "St_Walk_Main");
    const auto *lift = find_direct_bully_lift();
    const bool on_lift = lift && owner == lift;
    const double lift_x = lift ? lift->mPosX / 4096.0 : 0.0;
    const bool early = std::getenv("SM64DS_PC_TEST_DIRECT_BULLY_REPEAT") != nullptr;
    uint16_t buttons = 0;
    int16_t sx = 0, sy = 0;
    auto steer = [&](double x, double z, double upper_magnitude) {
        const double distance = std::hypot(x - px, z - pz);
        if (distance < 55) return;
        constexpr double turn = 6.283185307179586 / 65536.0;
        const double heading = std::atan2(x - px, z - pz) - GetAngleToCamera(0) * turn;
        const double magnitude = std::clamp(distance * 95, 10000.0, upper_magnitude);
        sx = static_cast<int16_t>(std::sin(heading) * magnitude);
        sy = static_cast<int16_t>(-std::cos(heading) * magnitude);
    };

    if (phase == Phase::Approach && grounded && !owner && player->mPosY >= 295 * 4096) {
        // Start the jump while the lift approaches. Waiting at the edge until
        // the turn lets the small Bullies catch up before takeoff.
        const double board_x = early ? 2990 : 3200;
        const double board_z = early ? -4980 : -4930;
        steer(board_x, board_z, early ? 25500 : 18500);
        const bool ready = early ? walking : (waiting || walking);
        if (lift_x >= (early ? 2280 : 2760) &&
            std::hypot(px - board_x, pz - board_z) < 86 && ready) {
            phase = Phase::Board;
            jump_at = tick;
            std::fprintf(stderr, "[native direct Bully replay] board jump tick=%llu x=%.1f z=%.1f lift_x=%.1f\n",
                         static_cast<unsigned long long>(tick), px, pz, lift_x);
        }
    }
    if (phase == Phase::Board && lift) {
        if (on_lift) {
            phase = Phase::Ride;
            boarded_at = tick;
            std::fprintf(stderr, "[native direct Bully replay] boarded tick=%llu uid=%u x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), lift->uniqueID, px, pz);
        } else if (tick - jump_at < 110) {
            buttons = tick - jump_at < 38 ? 2 : 0;
            // Lead the deck toward the eastern turnaround during the rise,
            // then aim at its live position on descent. Keep the early jump
            // steerable instead of committing to the kick's fixed heading.
            const double lead = (std::max)(0.0, (early ? 395.0 : 185.0) - 4.5 * (tick - jump_at));
            steer((std::min)(lift_x + lead, 3050.0), -4500, 28000);
        }
    }
    if (phase == Phase::Ride && on_lift && lift_x <= 1250 && tick - boarded_at > 80) {
        // A jump pressed while entering Walk from Wait can be consumed before
        // the jump check. Build speed on the deck, then send a new press.
        steer(540, -4600, 28000);
        if (walking && px <= 1090 && player->mHorzSpeed >= 12 * 4096) {
            phase = Phase::Dismount;
            dismount_at = tick;
            std::fprintf(stderr, "[native direct Bully replay] west jump tick=%llu x=%.1f z=%.1f lift_x=%.1f\n",
                         static_cast<unsigned long long>(tick), px, pz, lift_x);
        }
    }
    if (phase == Phase::Dismount) {
        if (grounded && !owner && px < 725 && player->mPosY >= 295 * 4096) {
            phase = Phase::Done;
            replay_direct_bully_arena_reached = true;
            std::fprintf(stderr, "[native direct Bully replay] central arena landing tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), px, pz);
        } else if (tick - dismount_at < 100) {
            buttons = tick - dismount_at < 42 ? 2 : 0;
            steer(540, -4600, 28000);
        }
    }
    ntr::input_test_controls(true, buttons, sx, sy);
}

static void replay_volcano_slab_contact(Player *player)
{
    enum class Phase { Approach, WaitForFlat, Jump, Dismount, Done };
    static Phase phase = Phase::Approach;
    static uint64_t jump_at = 0, departure_at = 0;
    static double takeoff_z = 0;
    static bool brake = false;
    auto *slab = static_cast<daObjFm_Battan_c *>(dActor_c::FindWithActorID(84, nullptr));
    const bool grounded = player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
    const auto *floor = grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
    const bool on_slab = slab && floor && floor->owner == slab;
    const double px = player->mPosX / 4096.0;
    const double py = player->mPosY / 4096.0;
    const double pz = player->mPosZ / 4096.0;
    const auto tick = ntr::rt_frame();
    const bool bank = grounded && !on_slab && py >= 1165 && py <= 1185;
    const bool waiting = !std::strcmp(pc_player_state_name(player), "St_Wait_Main");
    uint16_t keys = 0;
    int16_t sx = 0, sy = 0;
    auto steer = [&](double x, double z, int magnitude) {
        constexpr double turn = 6.283185307179586 / 65536.0;
        const double heading = std::atan2(x - px, z - pz) - GetAngleToCamera(0) * turn;
        sx = static_cast<int16_t>(std::sin(heading) * magnitude);
        sy = static_cast<int16_t>(-std::cos(heading) * magnitude);
    };
    if (phase == Phase::Approach && bank) {
        if (px >= -140 && px <= 40 && pz >= 2318 && pz <= 2364) {
            if (waiting && player->mHorzSpeed == 0) phase = Phase::WaitForFlat;
        } else {
            // The flat slab's exposed face slopes down toward this end.
            steer(-90, 2348, pz > 2430 ? 17000 : 10500);
        }
    }
    if (phase == Phase::WaitForFlat && slab && bank && waiting && slab->mState == 2 &&
        slab->mAngleX == -0x4000 && slab->mStateTimer <= 10) {
        Vector3 origin;
        origin.x = -295 * 4096;
        origin.y = 2100 * 4096;
        origin.z = player->mPosZ;
        dBgCh_Gnd ray;
        ray.SetObjAndPos(origin, nullptr);
        const bool hit = ray.DetectClsn() != 0;
        const auto *surface = static_cast<const dBgPi *>(&ray);
        std::fprintf(stderr, "[native volcano slab contact] jump tick=%llu x=%.1f z=%.1f ray_height=%.1f ray_owner=%u timer=%u\n",
            static_cast<unsigned long long>(tick), px, pz, hit ? ray.clsnY / 4096.0 : 0.0,
            hit && surface->owner ? surface->owner->actorID : 0, unsigned(slab->mStateTimer));
        jump_at = tick;
        takeoff_z = pz;
        phase = Phase::Jump;
    }
    if (phase == Phase::Jump) {
        if (on_slab) {
            phase = Phase::Dismount;
            departure_at = tick;
            std::fprintf(stderr, "[native volcano slab contact] supported tick=%llu uid=%u x=%.1f y=%.1f z=%.1f state=%u\n",
                static_cast<unsigned long long>(tick), slab->uniqueID, px, py, pz, unsigned(slab->mState));
        } else if (tick - jump_at < 85) {
            keys = tick - jump_at < 40 ? 2 : 0;
            // A neutral press from Wait starts the native jump before steering.
            if (player->mIsAirborne) {
                if (!brake && px <= -155) brake = true;
                if (!brake) steer(-330, takeoff_z, 28500);
                else if (px < -175 || player->mHorzSpeed > 2 * 4096)
                    steer(35, takeoff_z, 32767);
            }
        }
    }
    if (phase == Phase::Dismount) {
        if (bank && px >= -140) {
            phase = Phase::Done;
            std::fprintf(stderr, "[native volcano slab contact] returned tick=%llu x=%.1f y=%.1f z=%.1f\n",
                static_cast<unsigned long long>(tick), px, py, pz);
        } else {
            if (tick - departure_at < 9) keys = 2;
            if (px < -70) steer(20, 2400, 32767);
        }
    }
    ntr::input_test_controls(true, keys, sx, sy);
}

// Observe collection before replay controllers can claim the frame during
// the celebration. The final route waypoint may begin after this actor dies.
static bool replay_igloo_reward_collected() {
    static unsigned uid=0;
    static bool collected=false;
    if(data_0209f2f8!=20 || !std::getenv("SM64DS_PC_TEST_SNOW_IGLOO_ROUTE")) {
        uid=0;collected=false;return false;
    }
    for(auto *a=dActor_c::FindWithActorID(178,nullptr);a;a=dActor_c::FindWithActorID(178,a)) {
        auto *s=static_cast<daStar_c *>(a);
        if(s->mStarID!=7 || !(s->mStarFlags&0x1000))continue;
        if(uid!=s->uniqueID) {uid=s->uniqueID;collected=false;}
        if(!collected && s->mState>=5 && s->mState<=7) {
            collected=true;
            std::fprintf(stderr,"[native igloo reward] collected tick=%llu uid=%u state=%u waypoint=%u\n",
                static_cast<unsigned long long>(ntr::rt_frame()),uid,unsigned(s->mState),replay_course_route_waypoint);
        }
    }
    return collected;
}

// QA only: observe cylinders in rt_frame units and compare bridge-aligned actions.
static bool replay_penguin_snowman_avoidance(const char *route) {
    if(!std::getenv("SM64DS_PC_TEST_PENGUIN_SNOWMAN_WAIT"))return false;
    using pc_replay::Position;
    using pc_replay::MotionEstimate;
    const auto tick=ntr::rt_frame();
    auto *player=static_cast<Player *>(data_0209f394[0]);
    struct Track { unsigned uid; uint64_t seen=0; pc_replay::MotionHistory history; };
    struct Body { daSnowman_c *actor; Position position,node; MotionEstimate motion; double radius,height; bool has_node; };
    static std::vector<Track> tracks;
    static pc_replay::MotionHistory player_history;
    static double last_forward_x=0,last_forward_z=0;
    static int previous=0;
    static uint64_t clear_since=0,controller_player=0,last_tick=0;
    const uint64_t player_key=player?(uint64_t(player->uniqueID)<<32)^reinterpret_cast<uintptr_t>(player):0;
    if(controller_player!=player_key || tick<last_tick || tick-last_tick>32) {
        tracks.clear();player_history=pc_replay::MotionHistory{};
        last_forward_x=last_forward_z=0;previous=0;clear_since=0;
    }
    controller_player=player_key;last_tick=tick;
    std::vector<Body> bodies;
    tracks.erase(std::remove_if(tracks.begin(),tracks.end(),[&](const Track &t){return tick<t.seen || tick-t.seen>32;}),tracks.end());
    // Always observe all bodies before returning a control decision. Otherwise
    // waiting for the first snowman would starve the next actor's history.
    for(auto *a=dActor_c::FindWithActorID(223,nullptr);a;a=dActor_c::FindWithActorID(223,a)) {
        if(a->aliveState!=1)continue;
        auto *snowman=static_cast<daSnowman_c *>(a);
        if(snowman->mType==3)continue;
        auto found=std::find_if(tracks.begin(),tracks.end(),[&](const Track &t){return t.uid==a->uniqueID;});
        if(found==tracks.end()) {tracks.push_back({a->uniqueID});found=tracks.end()-1;}
        const auto &c=snowman->mdCcAcPos_c;
        Position position{c.pos.x/4096.0,c.pos.y/4096.0,c.pos.z/4096.0};
        found->history.observe((uint64_t(a->uniqueID)<<32)^reinterpret_cast<uintptr_t>(a),tick,position);
        found->seen=tick;
        Position node{};
        const bool has_node=snowman->mType==0 && snowman->mPathNodeIndex>=0 &&
                            snowman->mPathNodeIndex<snowman->mPathNodeCount;
        if(has_node) {
            PathPtr path;path.FromID(snowman->mPathId);
            Vector3 target;path.GetNode(target,snowman->mPathNodeIndex);
            node={(target.x+c.pos.x-a->mPosX)/4096.0,
                  (target.y+c.pos.y-a->mPosY)/4096.0,
                  (target.z+c.pos.z-a->mPosZ)/4096.0};
        }
        bodies.push_back({snowman,position,node,found->history.estimate(),c.radius/4096.0,c.height/4096.0,has_node});
    }
    if(!player)return false;
    const auto &c=player->mdCcAcPos_c;
    const Position current{c.pos.x/4096.0,c.pos.y/4096.0,c.pos.z/4096.0};
    player_history.observe((uint64_t(player->uniqueID)<<32)^reinterpret_cast<uintptr_t>(player),tick,current);
    const auto pm=player_history.estimate();
    if(tick<=4700 || !player->mHeldObj || player->mIsAirborne ||
       player->mIsNoControl || player->mIsControlDisabled)return false;
    const char *segment=route;
    for(unsigned i=0;i<replay_course_route_waypoint && segment;++i) {
        const char *next=std::strchr(segment,',');segment=next?next+1:nullptr;
    }
    int level=0,tx=0,ty=0,tz=0;
    if(!segment || std::sscanf(segment,"%d:%d:%d:%d",&level,&tx,&ty,&tz)!=4)return false;
    double fx=tx-current.x,fz=tz-current.z;
    const double length=std::hypot(fx,fz);
    if(length<1)return false;
    fx/=length;fz/=length;
    const double actual_speed=std::hypot(pm.velocity.x,pm.velocity.z);
    if(pm.valid && actual_speed>1 && (pm.velocity.x*fx+pm.velocity.z*fz)/actual_speed>.5) {
        last_forward_x=pm.velocity.x/actual_speed;
        last_forward_z=pm.velocity.z/actual_speed;
    }
    if(std::hypot(last_forward_x,last_forward_z)<.5) {last_forward_x=fx;last_forward_z=fz;}
    // HoldLight approaches its speed by one world unit per actor update.
    // S41/S61 both measure two rt ticks per update, including the coast after
    // stick release. Use current native speed rather than the lagged fit when
    // deciding whether a reverse input can safely turn from a full stop.
    const double current_speed=(std::max)(0.0,player->mHorzSpeed/8192.0);
    // Native position integration uses movement yaw (+0x94), while the
    // visible model yaw follows it with separate smoothing during turns.
    const double heading=player->mPrevAngleY*6.283185307179586/65536.0;
    const double hx=std::sin(heading),hz=std::cos(heading);
    constexpr double carry_speed=6.0;
    struct Risk {double clearance=1e6;int time=-1;unsigned uid=0;};
    auto assess=[&](int action) {
        Risk risk;
        Position predicted=current;
        const double dx=action==0?fx:-last_forward_x;
        const double dz=action==0?fz:-last_forward_z;
        double velocity=current_speed;
        bool turn_braking=action!=1 && hx*dx+hz*dz<.5 && velocity>0;
        for(int t=2;t<=32;t+=2) {
            if(action==1 || turn_braking) {
                // Conservative discrete coast: include the whole old speed
                // before the next 1-unit/game-update decrement takes effect.
                predicted.x+=2*velocity*hx;predicted.z+=2*velocity*hz;
                velocity=(std::max)(0.0,velocity-.5);
                if(velocity==0)turn_braking=false;
            } else {
                velocity+=std::clamp(carry_speed-velocity,-.5,.5);
                predicted.x+=2*velocity*dx;predicted.z+=2*velocity*dz;
            }
            predicted.y=current.y+std::clamp(pm.velocity.y,-1.0,1.0)*t;
            for(const auto &body:bodies) {
                if(std::hypot(body.position.x-current.x,body.position.z-current.z)>1000)continue;
                const auto &m=body.motion;
                const bool ballistic=m.quadratic && m.vertical_acceleration<=.1;
                const double floor=body.has_node?body.node.y:(std::min)(body.position.y,current.y);
                double travel_time=t;
                // The matched path actor pauses on landing. Its world path
                // node bounds X/Z too; it must not be predicted through Mario
                // while actually stationary at a node.
                const double period=m.vertical_period_ticks>0?m.vertical_period_ticks:1;
                const auto elapsed=[&](int future) {
                    return std::floor((m.vertical_age_ticks+future)/period)*period;
                };
                if(ballistic)for(int k=0;k<=t;++k) {
                    const double kt=elapsed(k);
                    const double y=body.position.y+m.velocity.y*kt+.5*m.vertical_acceleration*kt*kt;
                    if(y<=floor+2 && m.velocity.y+m.vertical_acceleration*kt<=0) {travel_time=k;break;}
                }
                double bx=body.position.x+m.velocity.x*travel_time;
                double bz=body.position.z+m.velocity.z*travel_time;
                if(body.has_node) {
                    const double nx=body.node.x-body.position.x,nz=body.node.z-body.position.z;
                    if((bx-body.position.x)*nx+(bz-body.position.z)*nz>nx*nx+nz*nz) {bx=body.node.x;bz=body.node.z;}
                }
                const double yt=ballistic?elapsed(t):t;
                double by=body.position.y+m.velocity.y*yt;
                if(ballistic)by+=.5*m.vertical_acceleration*yt*yt;
                by=(std::max)(by,floor);
                const double margin=24+std::clamp(m.vertical_residual,0.0,24.0);
                const bool uncertain=!m.valid || (!ballistic && t>8);
                const bool overlap=uncertain ||
                    (by<predicted.y+c.height/4096.0+margin && by+body.height>predicted.y-margin);
                if(!overlap)continue;
                const double clearance=std::hypot(bx-predicted.x,bz-predicted.z)-body.radius-c.radius/4096.0-35;
                if(clearance<risk.clearance)risk={clearance,t,body.actor->uniqueID};
            }
        }
        return risk;
    };
    const Risk forward=assess(0),waiting=assess(1),back=assess(2);
    int action=0;
    if(forward.clearance<0) {
        clear_since=0;
        action=waiting.clearance>=0?1:back.clearance>waiting.clearance?2:1;
    } else if(previous!=0 && waiting.clearance>=0) {
        if(!clear_since)clear_since=tick;
        if(tick-clear_since<8)action=1;
    } else clear_since=0;
    const bool changed=action!=previous;
    previous=action;
    if(changed || (tick%10==0 && forward.clearance<500)) {
        std::fprintf(stderr,"[native penguin avoidance] tick=%llu action=%d forward=%.1f/%d/%u wait=%.1f/%d/%u back=%.1f/%d/%u held=%d\n",
            static_cast<unsigned long long>(tick),action,forward.clearance,forward.time,forward.uid,
            waiting.clearance,waiting.time,waiting.uid,back.clearance,back.time,back.uid,int(player->mHeldObj!=0));
        for(const auto &body:bodies)if(std::hypot(body.position.x-current.x,body.position.z-current.z)<1000)
            std::fprintf(stderr,"[native penguin motion] tick=%llu uid=%u pos=%.2f,%.2f,%.2f velocity=%.3f,%.3f,%.3f ay=%.3f fit=%d residual=%.2f valid=%d age=%.0f period=%.0f\n",
                static_cast<unsigned long long>(tick),body.actor->uniqueID,body.position.x,body.position.y,body.position.z,
                body.motion.velocity.x,body.motion.velocity.y,body.motion.velocity.z,body.motion.vertical_acceleration,
                int(body.motion.quadratic),body.motion.vertical_residual,int(body.motion.valid),
                body.motion.vertical_age_ticks,body.motion.vertical_period_ticks);
    }
    const double desired_x=action==0?fx:-last_forward_x;
    const double desired_z=action==0?fz:-last_forward_z;
    // Reverse stick while moving creates a wide native turning arc. Brake
    // completely before changing direction on the narrow bridge; ordinary
    // input then lets HoldLight snap its desired angle from rest.
    const bool brake_turn=action!=1 && current_speed>0 && hx*desired_x+hz*desired_z<.5;
    if(action==0 && !brake_turn)return false;
    int16_t sx=0,sy=0;
    if(action==2 && !brake_turn) {
        const double angle=std::atan2(-last_forward_x,-last_forward_z)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        sx=static_cast<int16_t>(std::sin(angle)*22000);
        sy=static_cast<int16_t>(-std::cos(angle)*22000);
    }
    ntr::input_test_controls(true,0,sx,sy);
    return true;
}

// Opt-in input-only pilot for the ice slide. Follow a forward path target,
// rather than turning back toward a waypoint missed at sliding speed.
// Preserve the original indoor slide pilot separately from outdoor ice interactions.
static bool replay_ccm_indoor_slide_path(Player *p, const char *route) {
    if(data_0209f2f8!=11 || !std::getenv("SM64DS_PC_TEST_CCM_SLIDE_PATH") ||
       !p || !route || std::strcmp(pc_player_state_name(p),"St_ButtSlide_Main"))return false;
    struct Point {double x,y,z,d; unsigned waypoint;};
    std::vector<Point> points;
    unsigned route_index=0;
    for(const char *text=route;text && *text;++route_index) {
        int level,x,y,z,r,j;
        if(std::sscanf(text,"%d:%d:%d:%d:%d:%d",&level,&x,&y,&z,&r,&j)==6 && level==11) {
            double d=points.empty()?0:points.back().d+std::hypot(x-points.back().x,z-points.back().z);
            points.push_back({double(x),double(y),double(z),d,route_index});
        }
        text=std::strchr(text,',');if(text)++text;
    }
    if(points.size()<2)return false;
    const auto tick=ntr::rt_frame();
    static uint64_t last_tick=0;
    static double progress=0;
    if(!last_tick || tick>last_tick+30 || tick<last_tick)progress=0;
    last_tick=tick;
    const double px=p->mPosX/4096.0,py=p->mPosY/4096.0,pz=p->mPosZ/4096.0;
    double best=1e100,projected=progress;
    unsigned next_waypoint=replay_course_route_waypoint;
    for(size_t i=1;i<points.size();++i) {
        const auto &a=points[i-1], &b=points[i];
        if(b.d<progress || a.d>progress+2200)continue;
        const double length=b.d-a.d;if(length<1)continue;
        double t=std::clamp(((px-a.x)*(b.x-a.x)+(pz-a.z)*(b.z-a.z))/(length*length),0.0,1.0);
        const double d=a.d+t*length;
        if(d+1<progress)continue;
        const double dx=px-(a.x+t*(b.x-a.x)),dz=pz-(a.z+t*(b.z-a.z));
        const double dy=py-(a.y+t*(b.y-a.y));
        const double score=dx*dx+dz*dz+dy*dy;
        if(score<best){best=score;projected=d;next_waypoint=b.waypoint;}
    }
    // Reject wrong-floor/falling projections; never skip to a lower track.
    if(best>800*800)return false;
    progress=(std::max)(progress,projected);
    // Only the QA cursor advances: hand normal walking back the next nearby
    // route point if the original player leaves the sliding state.
    replay_course_route_waypoint=(std::max)(replay_course_route_waypoint,next_waypoint);
    const double speed=std::abs(p->mHorzSpeed)/4096.0;
    const double target_d=(std::min)(points.back().d,progress+std::clamp(speed*12.0,300.0,1200.0));
    Point target=points.back();
    for(size_t i=1;i<points.size();++i)if(points[i].d>=target_d) {
        const auto &a=points[i-1], &b=points[i];
        const double t=(target_d-a.d)/(std::max)(1.0,b.d-a.d);
        target={a.x+t*(b.x-a.x),a.y+t*(b.y-a.y),a.z+t*(b.z-a.z),target_d,b.waypoint};break;
    }
    const double unit=6.283185307179586/65536.0;
    const double desired=std::atan2(target.x-px,target.z-pz);
    const double movement=p->mPrevAngleY*unit;
    const double error=std::atan2(std::sin(desired-movement),std::cos(desired-movement));
    // Original sliding steering scales angular input by sine(error). Lead
    // that input into turns; opposite longitudinal input provides braking.
    const double command=movement+std::clamp(error*3.0,-2.6,2.6);
    const double input=command-GetAngleToCamera(0)*unit;
    ntr::input_test_controls(true,0,int16_t(std::sin(input)*32767),int16_t(-std::cos(input)*32767));
    static uint64_t logged=0;
    if(tick>=logged+20) {
        logged=tick;
        std::fprintf(stderr,"[native CCM slide path] tick=%llu progress=%.1f target=%.1f speed=%.1f error=%.3f pos=%.1f,%.1f,%.1f air=%u\n",
            static_cast<unsigned long long>(tick),progress,target_d,speed,error,px,py,pz,unsigned(p->mIsAirborne));
    }
    return true;
}

// Opt-in replay landing handoff. Its explicit waypoint window keeps earlier
// fire/ice interactions and fixed lift timing on the verified input route.
// No player state, position, collision, reward or slide cursor is modified.
static bool replay_ccm_landing_handoff(Player *p, const char *route) {
    const char *window=std::getenv("SM64DS_PC_TEST_CCM_LANDING_HANDOFF");
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!window || !automation || std::strcmp(automation,"1") ||
       !std::getenv("SM64DS_PC_TEST_CCM_SLIDE_PATH") || data_0209f2f8!=10 ||
       !p || p->mCharacter!=3 || !route || p->mIsAirborne ||
       !p->mMeshClsn.IsOnGround())return false;
    unsigned first=0,last=0;char extra=0;
    if(std::sscanf(window,"%u:%u%c",&first,&last,&extra)!=2 || first>=last ||
       replay_course_route_waypoint<first || replay_course_route_waypoint>=last)return false;
    const char *state=pc_player_state_name(p);
    if(std::strcmp(state,"St_Walk_Main") && std::strcmp(state,"St_Wait_Main") &&
       std::strcmp(state,"St_Jump_Main"))return false;
    struct Point {int level,x,y,z,radius;};
    std::vector<Point> points;
    for(const char *text=route;text && *text;) {
        Point point;int jump;
        if(std::sscanf(text,"%d:%d:%d:%d:%d:%d",&point.level,&point.x,&point.y,
                       &point.z,&point.radius,&jump)!=6)return false;
        points.push_back(point);
        text=std::strchr(text,',');if(text)++text;
    }
    const size_t index=replay_course_route_waypoint;
    if(!index || index+1>=points.size())return false;
    const auto &b=points[index];size_t previous=index;
    while(previous>0 && points[previous-1].level==10 &&
          std::hypot(double(b.x)-points[previous-1].x,double(b.z)-points[previous-1].z)<1)--previous;
    if(!previous || b.level!=10 || points[previous-1].level!=10)return false;
    const auto &a=points[previous-1];
    const double dx=double(b.x)-a.x,dz=double(b.z)-a.z,length=std::hypot(dx,dz);
    const double px=p->mPosX/4096.0,py=p->mPosY/4096.0,pz=p->mPosZ/4096.0;
    const double beyond=((px-b.x)*dx+(pz-b.z)*dz)/length;
    const double lateral=std::abs((px-b.x)*dz-(pz-b.z)*dx)/length;
    const bool crossed=beyond>=0 && beyond<=600 && lateral<=(std::max)(160,b.radius) &&
                       std::abs(py-b.y)<=200;
    // A flutter can carry the rider around a corner onto the successor's
    // floor. Accept that actual grounded arrival as well, without treating
    // an in-air projection as completion or changing the slide cursor.
    const auto &next=points[index+1];
    const bool reached_next=next.level==10 && next.radius>0 && next.radius<=160 &&
        std::hypot(px-next.x,pz-next.z)<=(std::max)(80,next.radius) &&
        std::abs(py-next.y)<=100;
    if(!crossed && !reached_next)return false;
    ++replay_course_route_waypoint;
    std::fprintf(stderr,"[native CCM landing handoff] tick=%llu waypoint=%u next=%u beyond=%.1f lateral=%.1f height=%.1f successor=%u\n",
        static_cast<unsigned long long>(ntr::rt_frame()),unsigned(index),
        replay_course_route_waypoint,beyond,lateral,std::abs(py-b.y),unsigned(reached_next));
    ntr::input_test_controls(true,0,0,0);
    return true;
}

static bool replay_ccm_slide_path(Player *p, const char *route) {
    const char *player_state=p ? pc_player_state_name(p) : "";
    // Tree attachment also sets the airborne flag. Let the dedicated climb
    // pilot handle it instead of applying downhill steering to the trunk.
    if(!std::strcmp(player_state,"St_Climb_Main") ||
       !std::strcmp(player_state,"St_Headstand_Main"))return false;
    const bool lower_route_state=p &&
        (!std::strcmp(player_state,"St_ButtSlide_Main") ||
         !std::strcmp(player_state,"St_Hurt_Main") ||
         !std::strcmp(player_state,"St_StomachSlide_Main") ||
         !std::strcmp(player_state,"St_OnWall_Main"));
    if(data_0209f2f8!=10 || !std::getenv("SM64DS_PC_TEST_CCM_SLIDE_PATH") ||
       !p || p->mCharacter!=3 || !route || replay_course_route_waypoint<32 ||
       (!p->mIsAirborne && !lower_route_state))return false;
    struct Point {double x,y,z,d; unsigned waypoint; int radius;};
    std::vector<Point> points;
    unsigned route_index=0;
    for(const char *text=route;text && *text;++route_index) {
        int level,x,y,z,r,j;
        // Both the live guard and these route points use outdoor CCM (10).
        // The separate indoor slide pilot handles stage 11.
        if(std::sscanf(text,"%d:%d:%d:%d:%d:%d",&level,&x,&y,&z,&r,&j)==6 && level==10) {
            double d=points.empty()?0:points.back().d+std::hypot(x-points.back().x,z-points.back().z);
            points.push_back({double(x),double(y),double(z),d,route_index,r});
        }
        text=std::strchr(text,',');if(text)++text;
    }
    if(points.size()<2)return false;
    const auto tick=ntr::rt_frame();
    static uint64_t last_tick=0;
    static double progress=0;
    if(!last_tick || tick>last_tick+30 || tick<last_tick) {
        progress=0;
        const unsigned completed_waypoint=replay_course_route_waypoint-1;
        for(const auto &point:points)
            if(point.waypoint<=completed_waypoint)progress=point.d;
    }
    last_tick=tick;
    const double px=p->mPosX/4096.0,py=p->mPosY/4096.0,pz=p->mPosZ/4096.0;
    double best=1e100,projected=progress;
    const unsigned current_waypoint=replay_course_route_waypoint;
    unsigned next_waypoint=current_waypoint;
    // The airborne projection is useful for steering down the drop, but a
    // closest point far ahead must never consume several lower interactions.
    // Inspect only the current target and its immediate successor.
    const unsigned projection_limit=current_waypoint+1;
    for(size_t i=1;i<points.size();++i) {
        const auto &a=points[i-1], &b=points[i];
        if(b.waypoint>projection_limit || b.d<progress || a.d>progress+2200)continue;
        const double length=b.d-a.d;if(length<1)continue;
        double t=std::clamp(((px-a.x)*(b.x-a.x)+(pz-a.z)*(b.z-a.z))/(length*length),0.0,1.0);
        const double d=a.d+t*length;
        if(d+1<progress)continue;
        const double dx=px-(a.x+t*(b.x-a.x)),dz=pz-(a.z+t*(b.z-a.z));
        const double dy=py-(a.y+t*(b.y-a.y));
        // During a jump, vertical separation from the downhill route is
        // expected; weighting it can snap the cursor backward to a high
        // waypoint. Keep projection horizontal in air, and retain floor-height
        // disambiguation while grounded on the slide.
        const double score=dx*dx+dz*dz+(p->mIsAirborne?0.0:dy*dy);
        if(score<best){best=score;projected=d;next_waypoint=b.waypoint;}
    }
    // Reject wrong-floor/falling projections; never skip to a lower track.
    if(best>800*800)return false;
    progress=(std::max)(progress,projected);
    // Lower route targets deliberately wait for native events: the nearby
    // campfire must be swallowed before moving to the ice, and the lower ice
    // must enter its original melt timer before the red-coin waypoint starts.
    bool lower_ice_melted=false;
    for(auto *actor=dActor_c::FindWithActorID(18,nullptr);actor;
        actor=dActor_c::FindWithActorID(18,actor)) {
        auto *block=static_cast<daObjIceBlock_c *>(actor);
        if(block->aliveState==1 && std::abs(block->mPosX-(-919*4096))<160*4096 &&
           std::abs(block->mPosZ-2146*4096)<160*4096 && block->mMeltTimer>0) {
            lower_ice_melted=true;break;
        }
    }
    // The S246 mesh-following test route has many floor waypoints between
    // the landing and the lower fire. Find its interaction markers by their
    // authored coordinates instead of assuming the fire/block are points 34/35.
    unsigned lower_fire_waypoint=34,lower_ice_waypoint=35;
    for(const auto &point:points) {
        if(std::abs(point.x+250)<1 && std::abs(point.z-2350)<1)
            lower_fire_waypoint=point.waypoint;
        if(std::abs(point.x+650)<1 && std::abs(point.z-2250)<1)
            lower_ice_waypoint=point.waypoint;
    }
    const bool interaction_ready=!(current_waypoint==lower_fire_waypoint && !p->unk_6f4) &&
                                 !(current_waypoint==lower_ice_waypoint && !lower_ice_melted);
    // A falling player can land past a descent marker. Requiring proximity
    // to its successor sends the pilot back uphill, especially when two
    // adjacent route points share a position. Accept one crossed marker only
    // after real ground contact at its height, within the incoming lane.
    if(current_waypoint>lower_ice_waypoint+1 && !p->mIsAirborne &&
       p->mMeshClsn.IsOnGround()) {
        for(size_t i=1;i+1<points.size();++i)if(points[i].waypoint==current_waypoint) {
            const auto &b=points[i];
            size_t j=i;
            while(j>0 && std::hypot(b.x-points[j-1].x,b.z-points[j-1].z)<1)--j;
            if(!j)break;
            const auto &a=points[j-1];
            const double dx=b.x-a.x,dz=b.z-a.z,length=std::hypot(dx,dz);
            const double beyond=((px-b.x)*dx+(pz-b.z)*dz)/length;
            const double lateral=std::abs((px-b.x)*dz-(pz-b.z)*dx)/length;
            if(beyond>=0 && beyond<=600 && lateral<=(std::max)(160,b.radius) &&
               std::abs(py-b.y)<=200) {
                replay_course_route_waypoint=current_waypoint+1;
                std::fprintf(stderr,"[native CCM grounded marker] tick=%llu waypoint=%u beyond=%.1f lateral=%.1f height=%.1f\n",
                    static_cast<unsigned long long>(tick),current_waypoint,beyond,lateral,std::abs(py-b.y));
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            break;
        }
    }
    // Wall contact near the fire needs the interaction pilot above. Beyond
    // the ice/coin, however, a grounded wall state is ordinary walking:
    // slide yaw amplification can hold the player against a bridge approach
    // indefinitely instead of turning back toward the pending waypoint.
    if(current_waypoint>lower_ice_waypoint+1 && !p->mIsAirborne &&
       !std::strcmp(player_state,"St_OnWall_Main"))return false;
    if(interaction_ready && next_waypoint==current_waypoint+1 &&
       !p->mIsAirborne && p->mMeshClsn.IsOnGround()) {
        for(const auto &point:points)if(point.waypoint==next_waypoint) {
            const double distance=std::hypot(px-point.x,pz-point.z);
            const double height=std::abs(py-point.y);
            const int handoff_radius=point.waypoint==33 ? 650 : point.radius;
            if(distance<=(std::max)(160,handoff_radius) &&
               height<=(std::max)(200,handoff_radius)) {
                replay_course_route_waypoint=next_waypoint;
                std::fprintf(stderr,"[native CCM waypoint handoff] tick=%llu waypoint=%u distance=%.1f height=%.1f charge=%u lower-melt=%u\n",
                    static_cast<unsigned long long>(tick),next_waypoint,distance,height,
                    unsigned(p->unk_6f4),unsigned(lower_ice_melted));
            }
            break;
        }
    }
    const double speed=std::abs(p->mHorzSpeed)/4096.0;
    const double target_d=(std::min)(points.back().d,progress+std::clamp(speed*12.0,300.0,1200.0));
    double target_limit=points.back().d;
    for(const auto &point:points)if(point.waypoint==projection_limit) {
        target_limit=point.d;break;
    }
    const double bounded_target_d=(std::min)(target_limit,target_d);
    Point target=points.back();
    for(size_t i=1;i<points.size();++i)if(points[i].d>=bounded_target_d) {
        const auto &a=points[i-1], &b=points[i];
        const double t=(bounded_target_d-a.d)/(std::max)(1.0,b.d-a.d);
        target={a.x+t*(b.x-a.x),a.y+t*(b.y-a.y),a.z+t*(b.z-a.z),bounded_target_d,b.waypoint,b.radius};break;
    }
    const double unit=6.283185307179586/65536.0;
    const double desired=std::atan2(target.x-px,target.z-pz);
    // Signed speed can reverse travel without reversing the stored yaw.
    // Limit this pilot correction to the explicitly enabled landing test.
    unsigned landing_first=0,landing_last=0;
    const char *landing_window=std::getenv("SM64DS_PC_TEST_CCM_LANDING_HANDOFF");
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    const bool reverse_travel=automation && !std::strcmp(automation,"1") &&
        landing_window && std::sscanf(landing_window,"%u:%u",&landing_first,&landing_last)==2 &&
        current_waypoint>=landing_first && current_waypoint<landing_last && p->mHorzSpeed<0;
    const double movement=(p->mPrevAngleY+(reverse_travel?32768:0))*unit;
    const double error=std::atan2(std::sin(desired-movement),std::cos(desired-movement));
    // Original sliding steering scales angular input by sine(error). Lead
    // that input into turns; opposite longitudinal input provides braking.
    const double command=movement+std::clamp(error*3.0,-2.6,2.6);
    const double input=command-GetAngleToCamera(0)*unit;
    const int16_t stick_x=int16_t(std::sin(input)*32767);
    const int16_t stick_y=int16_t(-std::cos(input)*32767);
    ntr::input_test_controls(true,replay_route_window_buttons(replay_course_route_waypoint),stick_x,stick_y);
    static uint64_t logged=0;
    if(tick>=logged+20) {
        logged=tick;
        std::fprintf(stderr,"[native CCM slide path] tick=%llu progress=%.1f target=%.1f speed=%.1f error=%.3f move_yaw=%d face_yaw=%d command_delta=%.3f stick=%d,%d pos=%.1f,%.1f,%.1f air=%u\n",
            static_cast<unsigned long long>(tick),progress,target_d,speed,error,p->mPrevAngleY,p->mAngleY,
            std::clamp(error*3.0,-2.6,2.6),stick_x,stick_y,px,py,pz,unsigned(p->mIsAirborne));
    }
    return true;
}

// Isolate Yoshi's original fire-to-ice interaction from the long CCM approach.
// This opt-in QA fixture only places the player and supplies the already-held
// fire charge; the original Yoshi state, attack cylinder, ice actor, and red
// coin pickup all run normally. Retail gameplay is untouched unless explicitly
// enabled by a private muted replay.
static bool replay_ccm_ice_interaction(Player *p) {
    const char *fixture=std::getenv("SM64DS_PC_TEST_CCM_ICE_INTERACTION");
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!fixture || std::strcmp(fixture,"1") || !automation ||
       std::strcmp(automation,"1") || data_0209f2f8!=10 || !p ||
       p->aliveState!=1 || p->mCharacter!=3)return false;

    const uint64_t tick=ntr::rt_frame();
    static bool placed=false, attack_sent=false, melt_seen=false, done=false;
    static uint64_t fixture_start=0, last_log=~uint64_t(0);
    static int baseline_red_coins=-1;
    if(done)return false;

    uint64_t requested_start=1500;
    if(const char *text=std::getenv("SM64DS_PC_TEST_CCM_ICE_FIXTURE_TICK")) {
        char *end=nullptr;const auto value=std::strtoull(text,&end,10);
        if(end!=text && !*end && value>=1 && value<=100000)requested_start=value;
    }
    if(!placed) {
        ntr::input_test_controls(true,0,0,0);
        const char *state=pc_player_state_name(p);
        if(tick<requested_start || (std::strcmp(state,"St_Walk_Main") &&
                                     std::strcmp(state,"St_Wait_Main")))return true;
        // This point is on the verified lower-bank floor, south of UID 44.
        p->mPosX=p->mPrevPosX=p->mPreClsnPosX=-919*4096;
        p->mPosY=p->mPrevPosY=p->mPreClsnPosY=-500*4096;
        p->mPosZ=p->mPrevPosZ=p->mPreClsnPosZ=1850*4096;
        p->mAngleY=p->mPrevAngleY=0; // fire toward +Z, into the block face
        p->mHorzSpeed=p->mVertSpeed=0;
        p->unk_6f4=1; // one isolated charge; enter the original state so its Init consumes the charge and starts the fire attack.
        placed=true;fixture_start=tick;
        p->ChangeState(data_ov002_02110034);
        attack_sent=true;
        baseline_red_coins=0;
        for(auto *actor=dActor_c::FindWithActorID(0x121,nullptr);actor;
            actor=dActor_c::FindWithActorID(0x121,actor))
            if(actor->aliveState==1)++baseline_red_coins;
        std::fprintf(stderr,"[native CCM ice fixture] native-fire-state tick=%llu player=%d,%d,%d state=%s step=%u timer=%u charge=%u block_target=-919,-500,2146\n",
            static_cast<unsigned long long>(tick),p->mPosX,p->mPosY,p->mPosZ,pc_player_state_name(p),
            unsigned(p->mStateStep),unsigned(p->mStateTimer),unsigned(p->unk_6f4));
    }

    daObjIceBlock_c *block=nullptr;
    for(auto *actor=dActor_c::FindWithActorID(18,nullptr);actor;
        actor=dActor_c::FindWithActorID(18,actor)) {
        auto *candidate=static_cast<daObjIceBlock_c *>(actor);
        if(candidate->aliveState==1 && std::abs(candidate->mPosX-(-919*4096))<100*4096 &&
           std::abs(candidate->mPosZ-2146*4096)<100*4096) {block=candidate;break;}
    }
    if(block && block->mMeltTimer>0)melt_seen=true;

    uint16_t buttons=0;int16_t stick_x=0,stick_y=0;
    if(attack_sent && !melt_seen && tick>fixture_start+60) {
        done=true;
        std::fprintf(stderr,"[native CCM ice fixture] no-melt timeout tick=%llu block=%u timer=%u hit=%08x other=%u state=%s step=%u charge=%u\n",
            static_cast<unsigned long long>(tick),block?unsigned(block->uniqueID):0,
            block?unsigned(block->mMeltTimer):0,block?unsigned(block->mCollider.hitFlags):0,
            block?unsigned(block->mCollider.otherOwner):0,pc_player_state_name(p),
            unsigned(p->mStateStep),unsigned(p->unk_6f4));
    }

    if(melt_seen && (!block || block->aliveState!=1 || block->mMeltTimer==0)) {
        daCoin_c *coin=nullptr;double closest=1e30;
        for(auto *actor=dActor_c::FindWithActorID(0x121,nullptr);actor;
            actor=dActor_c::FindWithActorID(0x121,actor)) {
            auto *candidate=static_cast<daCoin_c *>(actor);
            if(candidate->aliveState!=1)continue;
            const double distance=std::hypot(double(candidate->mPosX)-p->mPosX,
                                             double(candidate->mPosZ)-p->mPosZ);
            if(distance<closest){closest=distance;coin=candidate;}
        }
        if(coin && closest>16*4096.0) {
            const double angle=std::atan2(double(coin->mPosX)-p->mPosX,
                                          double(coin->mPosZ)-p->mPosZ)-
                               GetAngleToCamera(0)*6.283185307179586/65536.0;
            const double magnitude=closest<100*4096.0?12000.0:22000.0;
            stick_x=static_cast<int16_t>(std::sin(angle)*magnitude);
            stick_y=static_cast<int16_t>(-std::cos(angle)*magnitude);
        }
        if(tick>fixture_start+220 && !done) {
            done=true;
            std::fprintf(stderr,"[native CCM ice fixture] coin-timeout tick=%llu alive=%u distance=%.1f\n",
                static_cast<unsigned long long>(tick),coin?unsigned(coin->aliveState):0,
                coin?closest/4096.0:-1.0);
        }
    }

    int red_coins_alive=0;
    for(auto *actor=dActor_c::FindWithActorID(0x121,nullptr);actor;
        actor=dActor_c::FindWithActorID(0x121,actor))
        if(actor->aliveState==1)++red_coins_alive;
    if(melt_seen && baseline_red_coins>=0 && red_coins_alive<baseline_red_coins) {
        done=true;
        std::fprintf(stderr,"[native CCM ice fixture] red-coin-collected tick=%llu baseline=%d now=%d\n",
            static_cast<unsigned long long>(tick),baseline_red_coins,red_coins_alive);
    }

    if(tick>=last_log+5 || tick==fixture_start) {
        last_log=tick;
        daCoin_c *coin=nullptr;
        for(auto *actor=dActor_c::FindWithActorID(0x121,nullptr);actor;
            actor=dActor_c::FindWithActorID(0x121,actor)) {
            auto *candidate=static_cast<daCoin_c *>(actor);
            if(std::abs(candidate->mPosX-(-915*4096))<160*4096 &&
               std::abs(candidate->mPosZ-2146*4096)<160*4096) {coin=candidate;break;}
        }
        std::fprintf(stderr,"[native CCM ice fixture] tick=%llu state=%s step=%u timer=%u charge=%u pos=%d,%d,%d ice=%u melt=%u hit=%08x other=%u coin=%u coin_alive=%u\n",
            static_cast<unsigned long long>(tick),pc_player_state_name(p),unsigned(p->mStateStep),
            unsigned(p->mStateTimer),unsigned(p->unk_6f4),p->mPosX,p->mPosY,p->mPosZ,
            block?unsigned(block->uniqueID):0,block?unsigned(block->mMeltTimer):0,
            block?unsigned(block->mCollider.hitFlags):0,block?unsigned(block->mCollider.otherOwner):0,
            coin?unsigned(coin->uniqueID):0,coin?unsigned(coin->aliveState):0);
    }
    ntr::input_test_controls(true,buttons,stick_x,stick_y);
    return true;
}

static bool replay_course_route(const char *route_override=nullptr) {
    if(replay_ccm_ice_interaction(static_cast<Player *>(data_0209f394[0])))return true;
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    const char *route=route_override?route_override:std::getenv("SM64DS_PC_TEST_COURSE_ROUTE");
    if(!route_override && replay_book_puzzle_complete && data_0209f2f8==12) {
        if(const char *reward=std::getenv("SM64DS_PC_TEST_BOOK_REWARD_ROUTE");reward && *reward)route=reward;
    }
    if(!route_override && replay_rainbow_course_ready && data_0209f2f8==28)
        route=std::getenv("SM64DS_PC_TEST_RAINBOW_ENTRY_COURSE_ROUTE");
    if(!route_override && replay_lava_bridge_reentered) {
        if(const char *reentry_route=std::getenv("SM64DS_PC_TEST_LAVA_REENTRY_ROUTE"))route=reentry_route;
    }
    if(!automation || std::strcmp(automation,"1") || !route || !*route)return false;
    // Isolated replay handoff: after the scripted course route has reached a
    // selected tick, stop overriding gameplay controls so a scheduled input
    // segment can verify that control returns to the player. This is only
    // enabled in automation runs. Snowman's Land remains the default; an
    // explicit level lets other isolated replays hand back ordinary input.
    static bool test_route_stopped=false;
    static bool test_route_stop_done=false;
    int test_route_stop_level=19;
    if(const char *level=std::getenv("SM64DS_PC_TEST_ROUTE_STOP_LEVEL")) {
        char *end=nullptr;
        const auto parsed=std::strtol(level,&end,10);
        if(end!=level && !*end && parsed>=0 && parsed<=51)
            test_route_stop_level=static_cast<int>(parsed);
    }
    if(!route_override && data_0209f2f8==test_route_stop_level) {
        const char *stop_text=std::getenv("SM64DS_PC_TEST_ROUTE_STOP_TICK");
        if(!test_route_stop_done && stop_text && *stop_text) {
            char *end=nullptr;
            const auto stop_tick=std::strtoull(stop_text,&end,10);
            if(end!=stop_text && !*end && stop_tick>0 && ntr::rt_frame()>=stop_tick) {
                if(!test_route_stopped) {
                    test_route_stopped=true;
                    test_route_stop_done=true;
                    const char *stick_schedule=std::getenv("SM64DS_PC_TEST_STICK_SCHEDULE");
                    std::fprintf(stderr,"[native test route handoff] stopped tick=%llu level=%d waypoint=%u stick_schedule=%s\n",
                        static_cast<unsigned long long>(ntr::rt_frame()),int(data_0209f2f8),replay_course_route_waypoint,
                        stick_schedule?stick_schedule:"(unset)");
                    std::fflush(stderr);
                }
            }
        }
        if(test_route_stopped) {
            const char *resume_text=std::getenv("SM64DS_PC_TEST_ROUTE_RESUME_TICK");
            char *end=nullptr;
            const auto resume_tick=resume_text&&*resume_text ? std::strtoull(resume_text,&end,10) : 0;
            if(resume_tick>0 && end!=resume_text && !*end && ntr::rt_frame()>=resume_tick) {
                test_route_stopped=false;
                std::fprintf(stderr,"[native test route handoff] resumed tick=%llu level=%d waypoint=%u\n",
                    static_cast<unsigned long long>(ntr::rt_frame()),int(data_0209f2f8),replay_course_route_waypoint);
                std::fflush(stderr);
            } else return false;
        }
    }
    static bool fortress_east_walkway=false;
    const char *island_exit_route=std::getenv("SM64DS_PC_TEST_FORTRESS_ISLAND_EXIT_ROUTE");
    if(!route_override && !replay_fortress_island_exit && data_0209f2f8==7 && island_exit_route && *island_exit_route) {
        const auto *player=static_cast<Player *>(data_0209f394[0]);
        // Hoot can be out of range after the third coin, so the route handoff
        // belongs to the player rather than the owl's active behavior.
        if(player && !player->mIsAirborne && !player->mIsNoControl && !player->mIsControlDisabled &&
           player->mMeshClsn.IsOnGround() && player->mPosX>3100*4096 &&
           player->mPosZ<-1800*4096 && player->mPosY>=1300*4096 && player->mPosY<1600*4096 &&
           !fortress_red_coin_present(3325,-1475) && !fortress_red_coin_present(2420,-3780) &&
           !fortress_red_coin_present(4750,-2150)) {
            replay_fortress_island_exit=true;
            replay_course_route_waypoint=0;
            replay_course_route_complete=false;
            std::fprintf(stderr,"[native fortress island transfer] east route begins tick=%llu\n",
                         static_cast<unsigned long long>(ntr::rt_frame()));
        }
    }
    if(!route_override && replay_fortress_island_exit && data_0209f2f8==7 && !replay_fortress_red_coin_collected) {
        if(fortress_east_walkway) {
            auto *player=static_cast<Player *>(data_0209f394[0]);
            if(!player || player->mPosZ<-365*4096)return replay_fortress_sliding_crossing(false);
            route="7:3729:1050:610:20:0";
        } else {
            route=island_exit_route;
        }
    }
    if(!route_override && data_0209f2f8==7 && replay_fortress_red_coin_collected && !replay_fortress_sliding_crossed) {
        if(const char *continuation=std::getenv("SM64DS_PC_TEST_FORTRESS_RED_CONTINUE"))route=continuation;
    }

    const char *fortress_tail=!route_override && data_0209f2f8==7 && replay_fortress_sliding_crossed
        ? std::getenv("SM64DS_PC_TEST_FORTRESS_TAIL_ROUTE") : nullptr;
    if(fortress_tail && *fortress_tail) {
        static bool started=false;
        if(!started) {
            started=true;
            replay_course_route_waypoint=0;
            replay_course_route_complete=false;
        }
        route=fortress_tail;
    }
    static bool fortress_lower_started=false;
    const char *fortress_lower=!route_override && data_0209f2f8==7 && fortress_tail
        ? std::getenv("SM64DS_PC_TEST_FORTRESS_RED_LOWER") : nullptr;
    if(fortress_lower_started && fortress_lower)route=fortress_lower;
    static bool fortress_reward_started=false;
    const char *fortress_reward=fortress_lower_started && fortress_lower
        ? std::getenv("SM64DS_PC_TEST_FORTRESS_RED_REWARD_ROUTE") : nullptr;
    if(fortress_reward && *fortress_reward) {
        if(!fortress_reward_started) {
            for(auto *star=dActor_c::FindWithActorID(178,nullptr);star;star=dActor_c::FindWithActorID(178,star)) {
                if(star->aliveState!=1 || star->param1!=0x44)continue;
                fortress_reward_started=true;
                replay_course_route_waypoint=0;
                replay_course_route_complete=false;
                std::fprintf(stderr,"[native fortress red reward] return begins tick=%llu uid=%u\n",
                             static_cast<unsigned long long>(ntr::rt_frame()),star->uniqueID);
                break;
            }
        }
        if(fortress_reward_started)route=fortress_reward;
    }
    static bool penguin_recovery_done=false;
    const char *penguin_carry_route=std::getenv("SM64DS_PC_TEST_PENGUIN_CARRY_ROUTE");
    if(!route_override && penguin_recovery_done && data_0209f2f8==10 && penguin_carry_route && *penguin_carry_route) {
        route=penguin_carry_route;
        // This firm takeoff must follow the live approach, since reloaded
        // saves can shift the baby pickup and subsequent waypoint timing.
        auto *p=static_cast<Player *>(data_0209f394[0]);
        static unsigned strip_player=0;
        static bool strip_jumped=false;
        static uint64_t strip_jump_until=0;
        if(p && strip_player!=p->uniqueID) {
            strip_player=p->uniqueID;strip_jumped=false;strip_jump_until=0;
        }
        if(p && p->mHeldObj && replay_course_route_waypoint==20 && !strip_jumped &&
           !p->mIsAirborne && !p->mIsNoControl && !p->mIsControlDisabled &&
           p->mPosX>-3290*4096 && p->mPosX<-3250*4096 &&
           p->mPosZ>3600*4096 && p->mPosZ<3660*4096 && p->mPosY>-1502*4096) {
            strip_jumped=true;strip_jump_until=ntr::rt_frame()+12;
            std::fprintf(stderr,"[native penguin strip jump] tick=%llu pos=%d,%d,%d\n",
                static_cast<unsigned long long>(ntr::rt_frame()),p->mPosX,p->mPosY,p->mPosZ);
        }
        if(p && ntr::rt_frame()<strip_jump_until) {
            const double angle=std::atan2(-3100*4096.0-p->mPosX,3800*4096.0-p->mPosZ)
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            ntr::input_test_controls(true,2,static_cast<int16_t>(std::sin(angle)*32767),
                static_cast<int16_t>(-std::cos(angle)*32767));
            return true;
        }
        if(replay_penguin_snowman_avoidance(penguin_carry_route))return true;
    }
    // Input-only continuation once the delivered baby's actual reward has
    // finished flying. Do not mistake the mother's flag for a spawned Star.
    static bool penguin_reward_started=false;
    const char *penguin_reward_route=std::getenv("SM64DS_PC_TEST_PENGUIN_REWARD_ROUTE");
    if(!route_override && penguin_recovery_done && data_0209f2f8==10 &&
       penguin_reward_route && *penguin_reward_route) {
        auto *p=static_cast<Player *>(data_0209f394[0]);
        if(!penguin_reward_started && p && !p->mHeldObj &&
           !p->mIsNoControl && !p->mIsControlDisabled) {
            for(auto *a=dActor_c::FindWithActorID(178,nullptr);a;a=dActor_c::FindWithActorID(178,a)) {
                if(a->aliveState!=1 || a->param1!=0x42 || static_cast<daStar_c *>(a)->mState!=4)continue;
                penguin_reward_started=true;
                replay_course_route_waypoint=0;replay_course_route_complete=false;
                std::fprintf(stderr,"[native penguin reward route] tick=%llu uid=%u\n",
                    static_cast<unsigned long long>(ntr::rt_frame()),a->uniqueID);
                break;
            }
        }
        if(penguin_reward_started)route=penguin_reward_route;
    }

    // Input-only continuation after the racing penguin's real reward lands.
    // Merely reaching the finish or receiving the win message is insufficient.
    static bool racer_reward_started=false;
    const char *racer_reward_route=std::getenv("SM64DS_PC_TEST_RACING_PENGUIN_REWARD_ROUTE");
    if(!route_override && data_0209f2f8==11 && racer_reward_route && *racer_reward_route) {
        auto *p=static_cast<Player *>(data_0209f394[0]);
        if(!racer_reward_started && p && !data_0209d660 &&
           !p->mIsNoControl && !p->mIsControlDisabled) {
            for(auto *a=dActor_c::FindWithActorID(178,nullptr);a;a=dActor_c::FindWithActorID(178,a)) {
                if(a->aliveState!=1 || a->param1!=0x43 || static_cast<daStar_c *>(a)->mState!=4)continue;
                racer_reward_started=true;
                replay_course_route_waypoint=0;replay_course_route_complete=false;
                std::fprintf(stderr,"[native racing penguin reward route] tick=%llu uid=%u\n",
                    static_cast<unsigned long long>(ntr::rt_frame()),a->uniqueID);
                break;
            }
        }
        if(racer_reward_started)route=racer_reward_route;
    }

    // Opt-in pilot continuation after the original body dialogue starts rolling.
    auto &big_snowman_following=replay_big_snowman_following;
    const char *big_snowman_route=std::getenv("SM64DS_PC_TEST_BIG_SNOWMAN_ROUTE");
    if(!route_override && data_0209f2f8==10 && big_snowman_route && *big_snowman_route) {
        auto *body=static_cast<daBgSnmBdy_c *>(dActor_c::FindWithActorID(274,nullptr));
        if(!big_snowman_following && body && body->mStateValue==2) {
            big_snowman_following=true;
            replay_course_route_waypoint=0;
            replay_course_route_complete=false;
            std::fprintf(stderr,"[native big snowman pilot] rolling route begins tick=%llu\n",
                static_cast<unsigned long long>(ntr::rt_frame()));
        }
        if(big_snowman_following)route=big_snowman_route;
    }

    static bool snowman_reward_started=false;
    const char *snowman_reward_route=std::getenv("SM64DS_PC_TEST_BIG_SNOWMAN_REWARD_ROUTE");
    if(!route_override && big_snowman_following && data_0209f2f8==10 && snowman_reward_route && *snowman_reward_route) {
        auto *p=static_cast<Player *>(data_0209f394[0]);
        if(!snowman_reward_started && p && !data_0209d660 && !p->mIsNoControl && !p->mIsControlDisabled) {
            for(auto *a=dActor_c::FindWithActorID(178,nullptr);a;a=dActor_c::FindWithActorID(178,a)) {
                if(a->aliveState!=1 || a->param1!=0x45 || static_cast<daStar_c *>(a)->mState!=4)continue;
                snowman_reward_started=true;
                replay_course_route_waypoint=0;replay_course_route_complete=false;
                std::fprintf(stderr,"[native snowman reward] route begins tick=%llu uid=%u pos=%d,%d,%d\n",
                    static_cast<unsigned long long>(ntr::rt_frame()),a->uniqueID,a->mPosX,a->mPosY,a->mPosZ);
                break;
            }
        }
        if(snowman_reward_started)route=snowman_reward_route;
    }

    static bool penguin_decoy_delivery=false;
    const char *penguin_decoy_route=std::getenv("SM64DS_PC_TEST_PENGUIN_DECOY_ROUTE");
    if(!route_override && penguin_decoy_delivery && data_0209f2f8==10 && penguin_decoy_route && *penguin_decoy_route)
        route=penguin_decoy_route;
    // The optional second pickup starts only after the authored carry route ends.
    auto *penguin_player=static_cast<Player *>(data_0209f394[0]);
    const bool penguin_decoy_recover=penguin_decoy_delivery && replay_course_route_waypoint<=3 &&
        penguin_player && !penguin_player->mHeldObj && penguin_player->mPosY<-4000*4096;
    const bool penguin_decoy_pickup=penguin_recovery_done &&
        ((!penguin_decoy_delivery && replay_course_route_complete) || penguin_decoy_recover) &&
        std::getenv("SM64DS_PC_TEST_PENGUIN_DECOY_PICKUP");
    // Opt-in QA only: chase the live baby using ordinary input after the lower-ledge fall.
    if(!route_override && (!penguin_recovery_done || penguin_decoy_pickup) && data_0209f2f8==10 && ntr::rt_frame()>=3420 &&
       std::getenv("SM64DS_PC_TEST_PENGUIN_RECOVER")) {
        auto *p=static_cast<Player *>(data_0209f394[0]);
        if(p && p->mPosY < 0 && !p->mIsNoControl && !p->mIsControlDisabled) {
            auto *baby=dActor_c::FindWithActorID(256,nullptr);
            const char *target_param=std::getenv("SM64DS_PC_TEST_PENGUIN_TARGET_PARAM");
            // QA target selection only; leave the original actor and pickup rules intact.
            const unsigned wanted_param=penguin_decoy_pickup || (target_param && !std::strcmp(target_param,"1")) ? 1u : 0u;
            while(baby && (baby->param1!=wanted_param || baby->aliveState!=1))
                baby=dActor_c::FindWithActorID(256,baby);
            if(baby) {
                const bool held=static_cast<uint32_t>(p->mHeldObj)==reinterpret_cast<uintptr_t>(baby);
                if(held && penguin_decoy_pickup) {
                    ntr::input_test_controls(true,0,0,0);
                    if(penguin_decoy_route && *penguin_decoy_route) {
                        penguin_decoy_delivery=true;
                        replay_course_route_waypoint=0;
                        replay_course_route_complete=false;
                        std::fprintf(stderr,"[native penguin decoy] delivery begins uid=%u tick=%llu\n",
                            unsigned(baby->uniqueID),static_cast<unsigned long long>(ntr::rt_frame()));
                    }
                    if(ntr::rt_frame()%30==0)
                        std::fprintf(stderr,"[native penguin decoy] held uid=%u param=%u tick=%llu\n",
                            unsigned(baby->uniqueID),unsigned(baby->param1),
                            static_cast<unsigned long long>(ntr::rt_frame()));
                    return true;
                }
                if(held && penguin_carry_route && *penguin_carry_route) {
                    penguin_recovery_done=true;
                    replay_course_route_waypoint=0;
                    replay_course_route_complete=false;
                    ntr::input_test_controls(true,0,0,0);
                    std::fprintf(stderr,"[native penguin recovery] carrying route begins tick=%llu\n",
                        static_cast<unsigned long long>(ntr::rt_frame()));
                    return true;
                }

                const double dx=double(baby->mPosX)-p->mPosX,dz=double(baby->mPosZ)-p->mPosZ;
                const double distance=std::hypot(dx,dz)/4096.0;
                const double a=std::atan2(dx,dz);
                const int error=std::abs(int(static_cast<int16_t>(int(a*65536.0/6.283185307179586)-p->mAngleY)));
                const char *state=pc_player_state_name(p);
                const bool ready=!std::strcmp(state,"St_Walk_Main") || !std::strcmp(state,"St_Wait_Main");
                const double relative=a-GetAngleToCamera(0)*6.283185307179586/65536.0;
                const double magnitude=held || !ready ? 0 : (distance>170?22000:12000);
                static uint64_t grab=0;
                uint16_t buttons=0;
                if(!held && ready && !p->mIsAirborne && distance<150 &&
                   std::abs(double(baby->mPosY)-p->mPosY)<100*4096 && error<6000 &&
                   ntr::rt_frame()>grab+45) {grab=ntr::rt_frame();buttons=1;}
                if(grab && ntr::rt_frame()-grab<6)buttons=1;
                ntr::input_test_controls(true,buttons,static_cast<int16_t>(std::sin(relative)*magnitude),
                                          static_cast<int16_t>(-std::cos(relative)*magnitude));
                if(ntr::rt_frame()%30==0 || buttons)
                    std::fprintf(stderr,"[native penguin recovery] tick=%llu distance=%.1f error=%d held=%d grab=%u\n",
                        static_cast<unsigned long long>(ntr::rt_frame()),distance,error,int(held),unsigned(buttons));
                return true;
            }
        }
    }
    if(!route_override && replay_wdw_hundred_coin_star())return true;
    if(!route_override && replay_big_bully_combat())return true;
    if(!route_override && replay_chill_bully_combat())return true;
    if(!route_override && replay_chief_chilly_counter())return true;
    if(!route_override && replay_haunt_rear_boos(static_cast<Player *>(data_0209f394[0])))return true;
    if(!route_override && replay_big_boo_combat())return true;
    if(!route_override && pc_replay_sign_pound(static_cast<Player *>(data_0209f394[0])))return true;
    if(!route_override && pc_replay_crate_pound(static_cast<Player *>(data_0209f394[0])))return true;
    auto &waypoint=replay_course_route_waypoint;
    // Let isolated replays insert timed controller segments between waypoints.
    // The first entry also bounds the opening chute predictor.
    unsigned resume_waypoint = 0;
    unsigned long long resume_tick = 0;
    const char *resume = std::getenv("SM64DS_PC_TEST_ROUTE_RESUME");
    while (resume && *resume) {
        unsigned hold_waypoint = 0;
        unsigned long long hold_until = 0;
        int consumed = 0;
        if (std::sscanf(resume, "%u:%llu%n", &hold_waypoint, &hold_until, &consumed) != 2) break;
        if (!resume_tick) {
            resume_waypoint = hold_waypoint;
            resume_tick = hold_until;
        }
        if (waypoint == hold_waypoint &&
            ntr::rt_frame() < hold_until + replay_blizzard_route_clock_shift) {
            ntr::input_test_controls(false, 0, 0, 0);
            return false;
        }
        resume += consumed;
        if (*resume != ',') break;
        ++resume;
    }
    const char *segment=route;
    for(unsigned i=0;i<waypoint && segment;++i) {
        const char *next=std::strchr(segment,',');segment=next?next+1:nullptr;
    }
    if(!segment) {
        replay_course_route_complete=true;
        if(replay_fortress_island_exit && data_0209f2f8==7 && !fortress_east_walkway) {
            fortress_east_walkway=true;
            waypoint=0;
            return replay_fortress_sliding_crossing(false);
        }
        if(data_0209f2f8==7 && !replay_fortress_red_coin_collected && std::getenv("SM64DS_PC_TEST_FORTRESS_RED_COIN")) {
            auto *player=static_cast<Player *>(data_0209f394[0]);
            int16_t sx=0,sy=0;
            uint16_t buttons=0;
            static bool launched=false;
            if(player && !player->mIsNoControl && !player->mIsControlDisabled) {
                if(player->mState==&data_ov002_0211052c) {
                    if(!launched)std::fprintf(stderr,"[native fortress red coin] backflip tick=%llu pos=%d,%d,%d\n",
                         static_cast<unsigned long long>(ntr::rt_frame()),player->mPosX,player->mPosY,player->mPosZ);
                    launched=true;
                } else if(launched && !player->mIsAirborne && player->mMeshClsn.IsOnGround() &&
                          !fortress_red_coin_present(3729,444) && std::getenv("SM64DS_PC_TEST_FORTRESS_RED_CONTINUE")) {
                    replay_fortress_red_coin_collected=true;
                    replay_course_route_complete=false;
                    waypoint=0;
                    std::fprintf(stderr,"[native fortress red coin] continue tick=%llu\n",
                                 static_cast<unsigned long long>(ntr::rt_frame()));
                } else if(!launched && !player->mIsAirborne && player->mMeshClsn.IsOnGround()) {
                    if(std::abs(int(player->mAngleY))>900) {
                        const double angle=-GetAngleToCamera(0)*6.283185307179586/65536.0;
                        sx=static_cast<int16_t>(std::sin(angle)*11500);
                        sy=static_cast<int16_t>(-std::cos(angle)*11500);
                    } else if(!std::strcmp(pc_player_state_name(player),"St_Crouch_Main")) {
                        buttons=player->mHorzSpeed==0?0x102:0x100;
                    } else if(player->mHorzSpeed==0) {
                        buttons=0x100;
                    }
                }
            }
            ntr::input_test_controls(true,buttons,sx,sy);
            return true;
        }
        if(data_0209f2f8==47 && std::getenv("SM64DS_PC_TEST_KING_BOO_MAZE")) {
            auto *player=static_cast<Player *>(data_0209f394[0]);
            const auto *boss=static_cast<daTrs_c *>(dActor_c::FindWithActorID(210,nullptr));
            const auto tick=ntr::rt_frame();
            int16_t sx=0,sy=0;
            uint16_t buttons=data_0209d660 && tick%42<5?1:0;
            if(player && boss && !player->mIsNoControl && !player->mIsControlDisabled &&
               !player->mIsAirborne && boss->unk_5cc==7) {
                const double dx=-230*4096.0-player->mPosX,dz=-double(player->mPosZ);
                const double distance=std::hypot(dx,dz)/4096.0;
                if(distance>25) {
                    const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                    const double magnitude=std::clamp(distance*85.0,12000.0,19000.0);
                    sx=static_cast<int16_t>(std::sin(angle)*magnitude);
                    sy=static_cast<int16_t>(-std::cos(angle)*magnitude);
                }
            }
            const bool combat=std::getenv("SM64DS_PC_TEST_KING_BOO_COMBAT")!=nullptr;
            if(combat && player && boss && !data_0209d660 && !player->mIsNoControl &&
               !player->mIsControlDisabled && boss->unk_5cc!=7 && boss->mDataIdx>0) {
                static uint64_t jump=0,pound=0;
                const char *state=pc_player_state_name(player);
                const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
                const bool walking=!std::strcmp(state,"St_Walk_Main");
                const bool finalHit=boss->mDataIdx==1;
                const bool backflip=player->mState==&data_ov002_0211052c;
                const bool jumping=!std::strcmp(state,"St_Jump_Main") || (finalHit && backflip);
                const double dx=double(boss->mdCcAcPos_c.pos.x)-player->mPosX;
                const double dz=double(boss->mdCcAcPos_c.pos.z)-player->mPosZ;
                const double distance=std::hypot(dx,dz)/4096.0;
                const double height=(double(player->mPosY)-boss->mdCcAcPos_c.pos.y)/4096.0;
                const bool vulnerable=boss->unk_5cc==1 && (boss->mOpacity>=220 || boss->mDataIdx<3) &&
                                      boss->mdCcAcPos_c.pos.x<0;
                if(grounded && jump && tick-jump>45)jump=pound=0;
                auto aim=[&](double x,double z,double magnitude) {
                    const double angle=std::atan2(x,z)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                    sx=static_cast<int16_t>(std::sin(angle)*magnitude);
                    sy=static_cast<int16_t>(-std::cos(angle)*magnitude);
                };
                bool evading=false;
                if(boss->mDataIdx<3 && grounded && (walking || !std::strcmp(state,"St_Wait_Main"))) {
                    auto *ball=dActor_c::FindWithActorID(254,nullptr);
                    while(ball) {
                        const double bx=player->mPosX-double(ball->mPosX);
                        const double bz=player->mPosZ-double(ball->mPosZ);
                        if(ball->aliveState==1 && std::hypot(bx,bz)<390*4096.0) {
                            const double side=player->mPosX<-1000*4096?1.0:-1.0;
                            aim(side*std::abs(bz),side*bz>=0?-bx:bx,26500);
                            evading=true;
                            break;
                        }
                        ball=dActor_c::FindWithActorID(254,ball);
                    }
                    if(!evading && (boss->unk_5cc==3 || boss->unk_5cc==6)) {
                        const double rx=-1000*4096.0-player->mPosX,rz=-double(player->mPosZ);
                        if(std::hypot(rx,rz)>100*4096.0)aim(rx,rz,19000);
                        evading=true;
                    }
                }
                if(finalHit && !jump && backflip) {
                    jump=tick;
                    std::fprintf(stderr,"[native King Boo combat] backflip tick=%llu distance=%.1f\n",
                                 static_cast<unsigned long long>(tick),distance);
                }
                const bool crouched=!std::strcmp(state,"St_Crouch_Main");
                if(!evading && !jump && grounded && (walking || !std::strcmp(state,"St_Wait_Main") || (finalHit && crouched))) {
                    const double turnRange=finalHit?535.0:370.0;
                    if(finalHit && ((vulnerable && distance<345) || crouched)) {
                        const int away=static_cast<int>(std::atan2(-dx,-dz)*65536.0/6.283185307179586);
                        const int error=std::abs(int(static_cast<int16_t>(away-player->mAngleY)));
                        if(crouched)buttons=player->mHorzSpeed==0?0x102:0x100;
                        else if(error>3000)aim(-dx,-dz,11500);
                        else if(player->mHorzSpeed<=0x4000)buttons=0x100;
                    } else if(boss->mDataIdx<3 && vulnerable && boss->mOpacity<255 && distance<turnRange) {
                        // Break eye contact so King Boo becomes solid before the attack.
                        aim(-dz,dx,15000);
                    } else if(!finalHit && vulnerable && distance<(boss->mDataIdx==3?490:390) && walking) {
                        jump=tick;
                        std::fprintf(stderr,"[native King Boo combat] jump tick=%llu distance=%.1f\n",
                                     static_cast<unsigned long long>(tick),distance);
                    } else if(vulnerable) {
                        aim(dx,dz,17500);
                    } else {
                        // Turn away from the Boo without running into the mirror plane.
                        aim(-4096.0,-dz*0.2,15000);
                    }
                }
                if(jump && !pound) {
                    if(tick-jump<45)buttons=2;
                    // Leave the stick neutral during the backflip to preserve its facing.
                    if(!finalHit) {
                        if(boss->mDataIdx<3 && distance<180 && boss->mOpacity<220)
                            aim(-dz,dx,14500);
                        else if(distance>100)
                            aim(dx,dz,22000);
                    }
                    if(jumping && boss->unk_5cc==1 && boss->mdCcAcPos_c.pos.x<0 && height>=235 &&
                       distance<(boss->mDataIdx==3?235:160) && (boss->mDataIdx==3 || boss->mOpacity>=220)) {
                        pound=tick;
                        std::fprintf(stderr,"[native King Boo combat] pound tick=%llu distance=%.1f height=%.1f\n",
                                     static_cast<unsigned long long>(tick),distance,height);
                    }
                }
                if(pound && tick-pound<10)buttons=chomp_replay_button(0x400);
                if(tick%30==0)std::fprintf(stderr,"[native King Boo combat] trace tick=%llu state=%u opacity=%u collision=%u distance=%.1f height=%.1f player=%s\n",
                    static_cast<unsigned long long>(tick),unsigned(boss->unk_5cc),unsigned(boss->mOpacity),
                    unsigned(boss->mdCcAcPos_c.hitFlags),distance,height,state);
            }
            if(combat && player && (!boss || boss->mDataIdx==0) &&
               !player->mIsNoControl && !player->mIsControlDisabled && !player->mIsAirborne &&
               !data_0209d660 && std::getenv("SM64DS_PC_TEST_KING_BOO_KEY")) {
                const auto *key=dActor_c::FindWithActorID(282,nullptr);
                if(key && key->aliveState==1 && (key->param1&7)==3 && !(key->mFlags&0x04000000)) {
                    // Clear the curtain before following the arena floor to the key.
                    static bool clearOfCurtain=false;
                    clearOfCurtain |= player->mPosX<=-650*4096;
                    const double dx=(clearOfCurtain?double(key->mPosX):-720*4096.0)-player->mPosX;
                    const double dz=clearOfCurtain?double(key->mPosZ)-player->mPosZ:0.0;
                    const double distance=std::hypot(dx,dz)/4096.0;
                    const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                    const double magnitude=std::clamp(distance*95.0,10000.0,24500.0);
                    sx=static_cast<int16_t>(std::sin(angle)*magnitude);
                    sy=static_cast<int16_t>(-std::cos(angle)*magnitude);
                    if(tick%60==0)
                        std::fprintf(stderr,"[native King Boo key] approach tick=%llu uid=%u distance=%.1f\n",
                                     static_cast<unsigned long long>(tick),key->uniqueID,distance);
                }
            }

            ntr::input_test_controls(true,buttons,sx,sy);
            return true;
        }
        if(data_0209f2f8==46 && std::getenv("SM64DS_PC_TEST_KING_BOO_MAZE")) {
            auto *p=static_cast<Player *>(data_0209f394[0]);
            constexpr int route[][2]={{700,620},{900,0},{2040,0},{3120,0},{3220,-295},{3500,-425},{3500,-2000},
                                      {3500,-3500},{4750,-3500},{5500,-3500},{5530,-3660},
                                      {6870,-4790},{7000,-4960},{7000,-5460},{7000,-9700},{6550,-9635},{6550,-9960},{6550,-10340},{7530,-10700},{7530,-11130},
                                      {7000,-11300},{7000,-12150}};
            static size_t point=0;
            static uint64_t takeoff=0, supported=0, jump_off=0, east_jump=0;
            static bool airborne=false, braked=false, safe_bank=false, east_airborne=false;
            static uint64_t diagonal_jump=0, lift_jump=0, second_lift_jump=0, third_lift_jump=0, deck_jump=0, arena_jump=0;
            static bool diagonal_airborne=false;
            int16_t sx=0,sy=0;
            uint16_t buttons=0;
            if(p && p->aliveState==1 && !p->mIsNoControl && !p->mIsControlDisabled &&
               point<std::size(route) && (point<7 || (point<=9 && p->mAreaId==2) ||
               (point>=9 && point<=13 && p->mAreaId==3) || (point>=13 && p->mAreaId==4))) {
                const double dx=route[point][0]*4096.0-p->mPosX,dz=route[point][1]*4096.0-p->mPosZ;
                const double distance=std::hypot(dx,dz)/4096.0;
                const auto tick=ntr::rt_frame();
                auto steer=[&](double x,double z,double magnitude) {
                    const double yaw=std::atan2(x,z)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                    sx=static_cast<int16_t>(std::sin(yaw)*magnitude);
                    sy=static_cast<int16_t>(-std::cos(yaw)*magnitude);
                };
                if(point==7) {
                    const bool grounded=p->mMeshClsn.IsOnGround() && !p->mIsAirborne;
                    const auto *floor=grounded?static_cast<const dBgPi *>(p->mMeshClsn.GetFloorResult()):nullptr;
                    const auto *owner=floor && floor->colliderIdx<24?floor->owner:nullptr;
                    const char *state=pc_player_state_name(p);
                    if(airborne && owner && owner->actorID==160 && !supported) {
                        supported=tick;
                        std::fprintf(stderr,"[native King Boo maze] trapdoor support tick=%llu uid=%u pos=%d,%d,%d\n",
                                     static_cast<unsigned long long>(tick),owner->uniqueID,p->mPosX,p->mPosY,p->mPosZ);
                    }
                    if(!supported) {
                        if(!takeoff && grounded && p->mPosZ<=-2440*4096 && p->mHorzSpeed>0xa000) {
                            takeoff=tick;
                            std::fprintf(stderr,"[native King Boo maze] trapdoor approach tick=%llu z=%d speed=%d\n",
                                         static_cast<unsigned long long>(tick),p->mPosZ,p->mHorzSpeed);
                        }
                        if(takeoff && !airborne && tick-takeoff<25) {
                            if(!std::strcmp(state,"St_Crouch_Main"))buttons=0x102;
                            else if(!std::strcmp(state,"St_Walk_Main"))buttons=0x100;
                        }
                        if(!airborne && !std::strcmp(state,"St_LongJump_Main")) {
                            airborne=true;
                            std::fprintf(stderr,"[native King Boo maze] trapdoor long jump tick=%llu\n",
                                         static_cast<unsigned long long>(tick));
                        }
                        const double speed=(std::max)(0.0,p->mHorzSpeed/4096.0);
                        if(airborne && -p->mPosZ/4096.0+speed*speed/3.0+speed>=3920.0)braked=true;
                        if(!braked || speed>0)steer(braked?-dx:dx,braked?1.0:-4050*4096.0-p->mPosZ,32767);
                    } else if(!safe_bank) {
                        if(!jump_off && tick>=supported+4 && !std::strcmp(state,"St_Land_Main") &&
                           p->mStateTimer==0) {
                            jump_off=tick;
                            std::fprintf(stderr,"[native King Boo maze] trapdoor dismount tick=%llu\n",
                                         static_cast<unsigned long long>(tick));
                        }
                        if(jump_off && tick>jump_off+12 && grounded && !owner && p->mPosZ<-3790*4096 &&
                           std::abs(p->mPosY)<15*4096) {
                            safe_bank=true;
                            std::fprintf(stderr,"[native King Boo maze] north bank tick=%llu pos=%d,%d,%d\n",
                                         static_cast<unsigned long long>(tick),p->mPosX,p->mPosY,p->mPosZ);
                        } else if(jump_off) {
                            if(tick-jump_off<8)buttons=2;
                            const double bank_dz=-3900*4096.0-p->mPosZ;
                            steer(dx,bank_dz,32767);
                        }
                    } else {
                        const double across_z=-3850*4096.0-p->mPosZ;
                        steer(4700*4096.0-p->mPosX,across_z,32767);
                        if(!east_jump && grounded && p->mPosX>=3990*4096 && p->mHorzSpeed>=0xa000) {
                            east_jump=tick;
                            std::fprintf(stderr,"[native King Boo maze] east gap takeoff tick=%llu x=%d z=%d\n",
                                         static_cast<unsigned long long>(tick),p->mPosX,p->mPosZ);
                        }
                        if(east_jump && tick-east_jump<30)buttons=2;
                        east_airborne=east_airborne || p->mIsAirborne;
                        if(east_airborne && grounded && !owner && p->mPosX>=4450*4096 &&
                           std::abs(p->mPosY)<15*4096) {
                            ++point;
                            std::fprintf(stderr,"[native King Boo maze] east bank tick=%llu x=%d z=%d\n",
                                         static_cast<unsigned long long>(tick),p->mPosX,p->mPosZ);
                        }
                    }
                } else if(point==11) {
                    const bool grounded=p->mMeshClsn.IsOnGround() && !p->mIsAirborne;
                    const char *state=pc_player_state_name(p);
                    if(!diagonal_jump && grounded && p->mPosX>=5810*4096 &&
                       p->mPosZ<=-3860*4096 && p->mHorzSpeed>0xa000) {
                        diagonal_jump=tick;
                        std::fprintf(stderr,"[native King Boo maze] diagonal runway tick=%llu x=%d z=%d\n",
                                     static_cast<unsigned long long>(tick),p->mPosX,p->mPosZ);
                    }
                    if(diagonal_jump && !diagonal_airborne && tick-diagonal_jump<25) {
                        if(!std::strcmp(state,"St_Crouch_Main"))buttons=0x102;
                        else if(!std::strcmp(state,"St_Walk_Main"))buttons=0x100;
                    }
                    if(!diagonal_airborne && !std::strcmp(state,"St_LongJump_Main")) {
                        diagonal_airborne=true;
                        std::fprintf(stderr,"[native King Boo maze] diagonal long jump tick=%llu\n",
                                     static_cast<unsigned long long>(tick));
                    }
                    if(diagonal_airborne && grounded && p->mPosX>=6550*4096 && p->mPosZ<=-4480*4096 &&
                       std::abs(p->mPosY)<15*4096) {
                        ++point;
                        std::fprintf(stderr,"[native King Boo maze] south bank tick=%llu x=%d z=%d\n",
                                     static_cast<unsigned long long>(tick),p->mPosX,p->mPosZ);
                    } else {
                        steer(dx,dz,32767);
                    }
                } else if(point==14) {
                    if(p->mPosZ<=-9570*4096 && p->mMeshClsn.IsOnGround() && !p->mIsAirborne &&
                       std::abs(p->mPosY)<15*4096) {
                        ++point;
                        std::fprintf(stderr,"[native King Boo maze] bridge far bank tick=%llu x=%d z=%d\n",
                                     static_cast<unsigned long long>(tick),p->mPosX,p->mPosZ);
                    }
                    steer(dx,dz,32767);
                } else if(point==16) {
                    const bool grounded=p->mMeshClsn.IsOnGround() && !p->mIsAirborne;
                    const auto *floor=grounded?static_cast<const dBgPi *>(p->mMeshClsn.GetFloorResult()):nullptr;
                    const auto *owner=floor && floor->colliderIdx<24?floor->owner:nullptr;
                    if(owner && owner->actorID==31 && (owner->param1&255)==4) {
                        ++point;
                        std::fprintf(stderr,"[native King Boo maze] first path lift boarded tick=%llu uid=%u\n",
                                     static_cast<unsigned long long>(tick),owner->uniqueID);
                    } else {
                        if(!lift_jump && grounded && distance<385 &&
                           std::abs(static_cast<int16_t>(p->mAngleY-0x8000))<2600 &&
                           !std::strcmp(pc_player_state_name(p),"St_Walk_Main")) {
                            lift_jump=tick;
                            std::fprintf(stderr,"[native King Boo maze] first path lift jump tick=%llu x=%d z=%d\n",
                                         static_cast<unsigned long long>(tick),p->mPosX,p->mPosZ);
                        }
                        if(lift_jump && tick-lift_jump<40)buttons=2;
                        if(distance>55)steer(dx,dz,lift_jump?18500:14500);
                    }
                } else if(point==17) {
                    const bool grounded=p->mMeshClsn.IsOnGround() && !p->mIsAirborne;
                    const auto *floor=grounded?static_cast<const dBgPi *>(p->mMeshClsn.GetFloorResult()):nullptr;
                    const auto *owner=floor && floor->colliderIdx<24?floor->owner:nullptr;
                    const int path=owner && owner->actorID==31?owner->param1&255:-1;
                    if(path==5) {
                        ++point;
                        std::fprintf(stderr,"[native King Boo maze] second path lift boarded tick=%llu uid=%u\n",
                                     static_cast<unsigned long long>(tick),owner->uniqueID);
                    } else if(path==4 && !second_lift_jump && p->mPosY>=450*4096) {
                        if(p->mPosZ>-10000*4096)steer(dx,dz,18000);
                        else if(p->mPosY>=620*4096 &&
                                !std::strcmp(pc_player_state_name(p),"St_Walk_Main")) {
                            second_lift_jump=tick;
                            buttons=2;
                            steer(dx,dz,18000);
                            std::fprintf(stderr,"[native King Boo maze] second path lift jump tick=%llu pos=%d,%d,%d\n",
                                         static_cast<unsigned long long>(tick),p->mPosX,p->mPosY,p->mPosZ);
                        }
                    } else if(second_lift_jump) {
                        if(tick-second_lift_jump<40)buttons=2;
                        if(distance>65)steer(dx,dz,18000);
                    }
                } else if(point==18 || point==19) {
                    const bool grounded=p->mMeshClsn.IsOnGround() && !p->mIsAirborne;
                    const auto *floor=grounded?static_cast<const dBgPi *>(p->mMeshClsn.GetFloorResult()):nullptr;
                    const auto *owner=floor && floor->colliderIdx<24?floor->owner:nullptr;
                    const int path=owner && owner->actorID==31?owner->param1&255:-1;
                    const bool upper_deck=point==19;
                    auto &jump=upper_deck?deck_jump:third_lift_jump;
                    const bool arrived=upper_deck
                        ? jump && grounded && !owner && p->mPosZ<-10900*4096 && p->mPosY>=1195*4096
                        : path==6;
                    if(arrived) {
                        ++point;
                        std::fprintf(stderr,"[native King Boo maze] %s tick=%llu uid=%u pos=%d,%d,%d\n",
                                     upper_deck?"upper deck landed":"third path lift boarded",
                                     static_cast<unsigned long long>(tick),owner?owner->uniqueID:0,
                                     p->mPosX,p->mPosY,p->mPosZ);
                    } else if(jump || (upper_deck?path==6 && p->mPosY>=1120*4096:path==5 && p->mPosX>=7410*4096)) {
                        if(!jump && !std::strcmp(pc_player_state_name(p),"St_Walk_Main")) {
                            jump=tick;
                            std::fprintf(stderr,"[native King Boo maze] %s tick=%llu pos=%d,%d,%d\n",
                                         upper_deck?"upper deck jump":"third path lift jump",
                                         static_cast<unsigned long long>(tick),p->mPosX,p->mPosY,p->mPosZ);
                        }
                        if(jump && tick-jump<40)buttons=2;
                        if(distance>65)steer(dx,dz,18000);
                    }
                } else if(point==21) {
                    if(arena_jump && p->mStateStep!=0 &&
                       !std::strcmp(pc_player_state_name(p),"St_LedgeHang_Main")) {
                        buttons=chomp_replay_button(0x400);
                    } else if(!arena_jump && p->mPosZ>-11950*4096) {
                        steer(dx,dz,16000);
                    } else {
                        if(!arena_jump && !p->mIsAirborne && p->mHorzSpeed==0 &&
                           !std::strcmp(pc_player_state_name(p),"St_Wait_Main")) {
                            arena_jump=tick;
                            std::fprintf(stderr,"[native King Boo maze] arena rim jump tick=%llu pos=%d,%d,%d\n",
                                         static_cast<unsigned long long>(tick),p->mPosX,p->mPosY,p->mPosZ);
                        }
                        if(arena_jump && tick-arena_jump<25)buttons=2;
                        if(arena_jump && p->mPosY>1260*4096 && p->mPosZ>-12115*4096)steer(dx,dz,14500);
                    }
                } else if((point==12 || point==15) && distance<30 && p->mHorzSpeed>=0x4000) {
                    // Let the landing momentum settle before approaching the narrow doorway.
                } else if(distance<(point==10 || point==12 || point==15?30:110) && (point!=9 || p->mAreaId==3) &&
                          (point!=13 || p->mAreaId==4)) {
                    std::fprintf(stderr,"[native King Boo maze] waypoint=%zu tick=%llu area=%d\n",
                                 point,static_cast<unsigned long long>(tick),int(p->mAreaId));
                    ++point;
                } else {
                    steer(dx,dz,std::clamp(distance*60.0,14000.0,23000.0));
                }
            }
            ntr::input_test_controls(true,buttons,sx,sy);
            return true;
        }
        if(fortress_lower) {
            if(fortress_lower_started) {
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            const auto *player=static_cast<Player *>(data_0209f394[0]);
            if(player && !player->mIsAirborne && !player->mIsNoControl && !player->mIsControlDisabled &&
               player->mMeshClsn.IsOnGround() && player->mPosY<1100*4096 && player->mHorzSpeed==0 &&
               !fortress_red_coin_present(-247,2754)) {
                fortress_lower_started=true;
                replay_course_route_complete=false;
                waypoint=0;
                std::fprintf(stderr,"[native fortress lower red] route begins tick=%llu\n",
                             static_cast<unsigned long long>(ntr::rt_frame()));
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
        }
        if(fortress_tail)return replay_fortress_summit_lift();
        if(!route_override && replay_courtyard_boo(static_cast<Player *>(data_0209f394[0])))return true;
        if(replay_fortress_buddy_lane())return true;
        return !route_override && replay_fortress_sliding_crossing();
    }
    int level=0,x=0,y=0,z=0,radius=0,consumed=0,jump=0,jump_consumed=0;
    bool has_y=false;
    // Height-aware route points are level:x:y:z:radius:jump. Keep the old
    // level:x:z:radius[:jump] form for every existing route. Checking the
    // six-field form first avoids treating its coordinates as an old route.
    if(std::sscanf(segment,"%d:%d:%d:%d:%d:%d%n",
                   &level,&x,&y,&z,&radius,&jump,&consumed)==6) {
        has_y=true;
        if(consumed<=0 || (segment[consumed] && segment[consumed]!=',') ||
           (jump<0 || jump>3))return false;
    } else {
        consumed=0;jump=0;
        if(std::sscanf(segment,"%d:%d:%d:%d%n",&level,&x,&z,&radius,&consumed)!=4 ||
           consumed<=0 || (segment[consumed] && segment[consumed]!=',' && segment[consumed]!=':'))return false;
        if(segment[consumed]==':') {
            if(std::sscanf(segment+consumed,":%d%n",&jump,&jump_consumed)!=1 ||
               (jump<1 || jump>3) || (segment[consumed+jump_consumed] && segment[consumed+jump_consumed]!=','))return false;
        }
    }
    if(level<0 || level>=52 || radius<1 || radius>1000 ||
       x< -32768 || x>32767 || z< -32768 || z>32767 ||
       (has_y && (y< -32768 || y>32767)))return false;
    auto *player=static_cast<Player *>(data_0209f394[0]);
    if(!player || player->aliveState!=1)return false;
    if(level==12 && !route_override && replay_courtyard_boo(player))return true;
    // The first staircase waypoint follows the main-hall approach in the
    // campaign replay and waits for the original boss to release the stairs.
    if(!route_override && level==12 && x==950 && y==200 && z==900 &&
       replay_big_boo_combat(true))return true;
    if(fortress_tail && has_y && y>=2500 && player->mPosY<2200*4096) {
        // Let the original warp trigger while Yoshi stands at its source.
        ntr::input_test_controls(true,0,0,0);
        return true;
    }
    if (data_0209f2f8 == 50 && player->mCharacter == 0 &&
        std::getenv("SM64DS_PC_TEST_MARIO_DOOR_RELOAD")) {
        // The character door brings Mario back out automatically. Stop
        // the test's approach input before it sends him back through it.
        ntr::input_test_controls(true, 0, 0, 0);
        return true;
    }
    if(level==50 && data_0209f2f8==50 && x==1946 && z==-3625 && player->mCharacter==0 &&
       std::getenv("SM64DS_PC_TEST_COURTYARD_BOO")) {
        ++waypoint;
        ntr::input_test_controls(true,0,0,0);
        return true;
    }
    if(level==50 && data_0209f2f8==50 && x==1466 && z==-3660 && player->mCharacter==1 &&
       std::getenv("SM64DS_PC_TEST_LUIGI_CAMPAIGN")) {
        // The character switch exits through the same door, so advance the
        // approach waypoint before movement can send Luigi back into it.
        ++waypoint;
        std::fprintf(stderr,"[native Luigi campaign] character selected tick=%llu\n",
                     static_cast<unsigned long long>(ntr::rt_frame()));
        ntr::input_test_controls(true,0,0,0);
        return true;
    }
    if (level == 50 && data_0209f2f8 == 50 && x == 2820 && z == -2754 &&
        player->mCharacter == 2 && std::getenv("SM64DS_PC_TEST_WARIO_DOOR")) {
        // The original door returns Wario to the hall. End the approach
        // here so the held direction cannot send him back through it.
        ++waypoint;
        std::fprintf(stderr, "[native Wario door replay] character selected tick=%llu\n",
                     static_cast<unsigned long long>(ntr::rt_frame()));
        ntr::input_test_controls(true, 0, 0, 0);
        return true;
    }

    const char *cannon_mode=std::getenv("SM64DS_PC_TEST_CANNON");
    const bool silver_reward_cannon=cannon_mode && !std::strcmp(cannon_mode,"wdw-silver-reward");
    const bool blue_switch_warp=std::getenv("SM64DS_PC_TEST_WDW_BLUE_SWITCH") && x==852;
    const bool wdw_cannon_warp=level==21 && data_0209f2f8==21 && y==0 && z==3562 &&
        ((silver_reward_cannon && x==812) || blue_switch_warp);
    if(wdw_cannon_warp && player->mPosY>3100*4096 && player->mPosX< -2400*4096) {
        ++waypoint;
        std::fprintf(stderr,silver_reward_cannon ? "[native WDW silver reward warp] arrived tick=%llu\n" :
            "[native WDW cannon warp] arrived tick=%llu\n",
            static_cast<unsigned long long>(ntr::rt_frame()));
        ntr::input_test_controls(true,0,0,0);
        return true;
    }
    if(level==21 && data_0209f2f8==21 && x==-2625 && y==2770 && z==3125 &&
       cannon_mode && (!std::strcmp(cannon_mode,"wdw-downtown") ||
                       silver_reward_cannon) &&
       player->IsBeingShotOutOfCannon()) {
        ++waypoint;
        ntr::input_test_controls(true,0,0,0);
        return true;
    }
    // The lower approach attracts Heave-Ho, whose throw lands Mario beside
    // the next waypoint. Stop steering toward the lower floor on landing.
    if(level==21 && data_0209f2f8==21 && x==-2600 && y==375 && z==1720 &&
       std::getenv("SM64DS_PC_TEST_WDW_HEAVE_HO_ASCENT") && !player->mIsAirborne &&
       player->mPosY==2250*4096 && player->mPosZ< -525*4096) {
        ++waypoint;
        std::fprintf(stderr,"[native WDW ascent] upper shelf landing tick=%llu\n",
                     static_cast<unsigned long long>(ntr::rt_frame()));
        ntr::input_test_controls(true,0,0,0);
        return true;
    }
    if(data_0209f2f8!=level) {
        const char *next=std::strchr(segment,',');int next_level=-1;
        if(next && std::sscanf(next+1,"%d:",&next_level)==1 && next_level==data_0209f2f8) {
            std::fprintf(stderr,"[native course route] original transition %d -> %d tick=%llu\n",
                level,next_level,static_cast<unsigned long long>(ntr::rt_frame()));
            ++waypoint;
        }
        return false;
    }
    if(std::getenv("SM64DS_PC_TEST_CCM_SLIDE_PATH") && player &&
       !std::strcmp(pc_player_state_name(player),"St_ButtSlide_Main")) {
        static uint64_t last_ccm_slide_call_trace=0;
        const auto tick=ntr::rt_frame();
        if(tick>=last_ccm_slide_call_trace+60) {
            last_ccm_slide_call_trace=tick;
            std::fprintf(stderr,"[native CCM slide call] tick=%llu level=%d waypoint=%u override=%u route=%s\n",
                static_cast<unsigned long long>(tick),int(data_0209f2f8),replay_course_route_waypoint,
                unsigned(route_override!=nullptr),route?"present":"missing");
        }
    }
    if(!route_override && (replay_ccm_landing_handoff(player,route) ||
       replay_ccm_indoor_slide_path(player,route) || replay_ccm_slide_path(player,route)))return true;
    static int logged_level=-1;
    if(logged_level!=level) {
        logged_level=level;
        std::fprintf(stderr,"[native course route] level=%d player=%d,%d,%d flags1=%08x\n",
            level,player->mPosX,player->mPosY,player->mPosZ,
            reinterpret_cast<const SaveData *>(data_0209caa0)->flags1);
        for(auto *a=dActor_c::FindWithActorID(353,nullptr);a;a=dActor_c::FindWithActorID(353,a))
            std::fprintf(stderr,"[native course route] door param=%08x pos=%d,%d,%d heading=%d\n",
                a->param1,a->mPosX,a->mPosY,a->mPosZ,a->mAngleY);
    }
    // A lowering floor switch can make the rider briefly airborne while
    // crossing its center. Accept the actual pressed state, not a missed
    // landing marker. This is read-only, opt-in route automation.
    const char *switch_pass=std::getenv("SM64DS_PC_TEST_REENTRY_SWITCH_PASS");
    if(!route_override && replay_lava_bridge_reentered && level==6 &&
       switch_pass && !std::strcmp(switch_pass,"1") && x==-2250 && z==-3550) {
        for(auto *a=dActor_c::FindWithActorID(11,nullptr);a;a=dActor_c::FindWithActorID(11,a)) {
            auto *sw=static_cast<daObjSwitch_c *>(a);
            if(sw->mState!=2 || a->mPosX!=-2250*4096 || a->mPosZ!=-3550*4096)continue;
            const auto before=waypoint;
            const char *next=segment;
            while(next) {
                int nl,nx,ny,nz,nr,nj;
                if(std::sscanf(next,"%d:%d:%d:%d:%d:%d",&nl,&nx,&ny,&nz,&nr,&nj)!=6 ||
                   nl!=6 || nx!=-2250 || nz!=-3550)break;
                ++waypoint;
                next=std::strchr(next,',');if(next)++next;
            }
            std::fprintf(stderr,"[native reentry switch pass] tick=%llu uid=%u state=%d waypoint=%u->%u\n",
                static_cast<unsigned long long>(ntr::rt_frame()),a->uniqueID,sw->mState,before,waypoint);
            ntr::input_test_controls(true,0,0,0);return true;
        }
    }
    // Repeat the already verified jump/kick against an upper-parent ball
    // at the same lower-track encounter. Trigger from the ball's measured
    // approach position rather than a fixed whole-replay timestamp.
    const char *repeat_kick=std::getenv("SM64DS_PC_TEST_IRONBALL_REPEAT_KICK");
    static IronballEncounterState encounter;
    const double encounter_distance=std::hypot(player->mPosX/4096.0+750,player->mPosZ/4096.0+750);
    if(encounter.owns(!route_override && replay_lava_bridge_reentered && level==6 &&
       repeat_kick && !std::strcmp(repeat_kick,"1") && x==-750 && z==-750,encounter_distance)) {
        using E=IronballEncounterState;
        const auto tick=ntr::rt_frame();
        auto controls=[](uint16_t buttons=0){ntr::input_test_controls(true,buttons,0,0);return true;};
        auto steer=[&](double angle) {
            angle-=GetAngleToCamera(0)*6.283185307179586/65536.0;
            ntr::input_test_controls(true,0,static_cast<int16_t>(std::sin(angle)*11500),
                static_cast<int16_t>(-std::cos(angle)*11500));return true;
        };
        auto phase=[&](E::Phase next) {
            if(encounter.phase!=next)std::fprintf(stderr,"[native repeat encounter] tick=%llu phase=%d->%d position=%d,%d,%d\n",
                static_cast<unsigned long long>(tick),int(encounter.phase),int(next),player->mPosX,player->mPosY,player->mPosZ);
            encounter.phase=next;
        };
        if(player->mIsNoControl || player->mIsControlDisabled || data_0209d660)return controls();
        if(encounter.phase==E::Complete)return controls();
        if(encounter.phase==E::Kick) {
            if(tick<encounter.began+12)return controls(2);
            if(tick>=encounter.began+20 && tick<encounter.began+46)return controls(1);
            if(tick>=encounter.began+80)phase(E::Complete);
            return controls();
        }
        if(tick<encounter.punch_until)return controls(1);
        if(!std::strcmp(pc_player_state_name(player),"St_PunchKick_Main"))return controls();
        daBmb_c *threat=nullptr;double nearest=400*4096.0;
        for(auto *a=dActor_c::FindWithActorID(206,nullptr);a;a=dActor_c::FindWithActorID(206,a)) {
            auto *bomb=static_cast<daBmb_c *>(a);
            if(a->aliveState!=1 || bomb->mState>2 || std::abs(a->mPosY-player->mPosY)>120*4096)continue;
            const double distance=std::hypot(double(a->mPosX)-player->mPosX,double(a->mPosZ)-player->mPosZ);
            if(distance<nearest){nearest=distance;threat=bomb;}
        }
        if(threat)phase(E::Defend);
        else if(encounter.phase==E::Defend)phase(E::Return);
        if(player->mIsAirborne)return controls();
        if(encounter.phase==E::Defend) {
            const double angle=std::atan2(double(threat->mPosX)-player->mPosX,double(threat->mPosZ)-player->mPosZ);
            const int error=static_cast<int16_t>(int(std::lround(angle*65536.0/6.283185307179586))-player->mAngleY);
            if(std::abs(error)>2000)return steer(angle);
            if(nearest<210*4096.0 && tick>=encounter.next_punch) {
                encounter.punch_until=tick+8;encounter.next_punch=tick+50;
                std::fprintf(stderr,"[native repeat bomb punch] tick=%llu bomb=%u distance=%.1f heading=%d\n",
                    static_cast<unsigned long long>(tick),threat->uniqueID,nearest/4096.0,player->mAngleY);
                return controls(1);
            }
            return controls();
        }
        if(encounter.phase==E::Return) {
            if(encounter_distance>35)return steer(std::atan2(-750*4096.0-player->mPosX,-750*4096.0-player->mPosZ));
            phase(E::Align);
        }
        if(encounter.phase==E::Align) {
            if(std::abs(static_cast<int16_t>(7304-player->mAngleY))>1500)return steer(7304*6.283185307179586/65536.0);
            phase(E::Wait);
        }
        if(encounter.phase==E::Wait && encounter_distance>90){phase(E::Return);return controls();}
        if(encounter.phase==E::Wait && !std::strcmp(pc_player_state_name(player),"St_Wait_Main")) {
            for(auto *a=dActor_c::FindWithActorID(220,nullptr);a;a=dActor_c::FindWithActorID(220,a)) {
                auto *ball=static_cast<daIbl_c *>(a);
                if(a->aliveState!=1 || !ball->mDispenser || ball->mDispenser->mPosY<3500*4096 ||
                   ball->mVariant!=2 || a->mPosX< -140*4096 || a->mPosX> -60*4096 ||
                   a->mPosZ< -950*4096 || a->mPosZ> -800*4096 || a->mPosY<350*4096)continue;
                encounter.began=tick;phase(E::Kick);
                std::fprintf(stderr,"[native repeat ironball kick] tick=%llu ball=%u parent=%u player=%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),a->uniqueID,ball->mDispenser->uniqueID,
                    player->mPosX,player->mPosY,player->mPosZ);
                return controls(2);
            }
        }
        return controls();
    }
    if(pc_replay_ironball_approach(player,route,waypoint,has_y,y))return true;
    static uint64_t jump_until=0,next_jump=0;
    static uint64_t settle_until=0;
    const char *settle=std::getenv("SM64DS_PC_TEST_ROUTE_SETTLE");
    const char *slide_route=std::getenv("SM64DS_PC_TEST_SLIDE_ROUTE");
    // Let opt-in slide replays track waypoints while the player is moving.
    // Neutral input at a waypoint does not stop momentum on either chute.
    const bool slide_course=(level==29 || (level==48 && z<=-4000)) &&
        slide_route && !std::strcmp(slide_route,"1");
    if(!route_override && replay_reentry_goomba_dodge(player,x,z))return true;
    // Keep advancing markers during the evasive jump. Stopping at each marker
    // lets the pursuing Goomba catch the player again immediately after landing.
    // Input-only QA: retain the measured Chomp path without marker stops
    // during the re-entry pass. The first lunge on that visit follows a
    // missed attack if the pilot stops at the route markers.
    const char *chomp_pass=std::getenv("SM64DS_PC_TEST_CHOMP_PASS");
    const bool passing_chomp=!route_override && replay_lava_bridge_reentered &&
        level==6 && chomp_pass && !std::strcmp(chomp_pass,"1") &&
        has_y && y==750 && x>=-1750 && x<=1775 && z>=1525 && z<=4150;
    const bool evading=passing_chomp || (!route_override && ntr::rt_frame()<replay_reentry_goomba_run_until);
    // The Downtown switch has a finite retail timer. Keep moving through
    // the timed portion of this input replay after the switch is pressed.
    unsigned continuous_from=0;
    const char *continuous_start=std::getenv("SM64DS_PC_TEST_WDW_CONTINUOUS_FROM");
    const bool wdw_timed_route=level==21 && continuous_start &&
        std::sscanf(continuous_start,"%u",&continuous_from)==1 && waypoint>=continuous_from &&
        (!std::getenv("SM64DS_PC_TEST_WDW_BLUE_SWITCH") || waypoint<continuous_from+6);
    const bool wdw_cage_steps=wdw_timed_route && player->mCharacter==1 && x>=1600 && y<0;
    // Keep moving past the two Bullies after clearing the island lip.
    const bool lava_guarded_island=level==14 && (waypoint==172 || waypoint==173) &&
        std::getenv("SM64DS_PC_TEST_LAVA_MESH_LIFT_ROUTE");
    const bool precise=route_override || (!big_snowman_following && settle && !std::strcmp(settle,"1") && !slide_course && !evading &&
        (!wdw_timed_route || wdw_cage_steps) && !lava_guarded_island &&
        !(replay_rainbow_course_ready && level==28));
    const char *uphill_push=std::getenv("SM64DS_PC_TEST_ROUTE_UPHILL_PUSH");
    const double approach_dx=x*4096.0-player->mPosX;
    const double approach_dz=z*4096.0-player->mPosZ;
    const double approach_dy=has_y ? y*4096.0-player->mPosY : 0.0;
    const double approach_horizontal=std::hypot(approach_dx,approach_dz);
    // Test-only route aid for a verified uphill corner where low precise-route
    // input let retail slope deceleration reverse horizontal speed. Keep input
    // moving through that narrow corridor and do not insert neutral settle
    // frames there; normal gameplay and all other QA routes are unchanged.
    const bool igloo_mound=level==19 && std::getenv("SM64DS_PC_TEST_SNOW_IGLOO_ROUTE") &&
        ((x==975 && y==1704 && z==3000) || (x==1000 && y==1726 && z==2800) ||
         (x==1050 && y==1741 && z==2600) || (x==1100 && y==1742 && z==2500) ||
         (x==1075 && y==1500 && z==2300) || (x==975 && y==1500 && z==2150));
    const bool igloo_outer_traverse=level==19 && std::getenv("SM64DS_PC_TEST_SNOW_IGLOO_ROUTE") &&
        ((x==600 && y==3219 && z==-450) || (x==850 && y==3200 && z==-50) ||
         (x==850 && y==3133 && z==150) || (x==1000 && y==3100 && z==-50) ||
         (x==1000 && y==3008 && z==150));
    const bool maintain_uphill=igloo_mound || igloo_outer_traverse || (uphill_push && !std::strcmp(uphill_push,"1") && precise && has_y &&
        approach_dy>10*4096.0 && approach_horizontal<180*4096.0 &&
        player->mFloorNormalY<0x0f00 && player->mFloorClass>=2 && player->mFloorClass<5);
    const bool fortress_lower_gap=fortress_lower_started && fortress_lower && x==-2075 &&
        (z==-2025 || z==-3650);
    // QA shell-route markers use ordinary riding input without stopping at each turn.
    if (!route_override && level==19 && !std::strcmp(pc_player_state_name(player),"St_Shell_Main")) {
        if (x==-5400 && y==1250 && z==5800 && jump==2 && std::strchr(segment,',')) {
            ++waypoint;
            std::fprintf(stderr,"[native Snowman shell replay] boarded tick=%llu\n",
                         static_cast<unsigned long long>(ntr::rt_frame()));
            ntr::input_test_controls(true,0,0,0);
            return true;
        }
        if (has_y && y==949) {
            bool mission5_route_silver_pending=false;
            int mission5_route_silver_y=0;
            const char *retain_route_silver=std::getenv("SM64DS_PC_TEST_SNOW_MISSION5_RETAIN_ARENA_SILVER");
            const bool mission5_silver_target=(x==300 && z==-4500) ||
                (x==-4400 && z==-5000) || (x==-6700 && z==-5500) ||
                (x==-6300 && z==4800);
            if (level==19 && mission5_silver_target && retain_route_silver &&
                !std::strcmp(retain_route_silver,"1")) {
                for (auto *actor=dActor_c::FindWithActorID(179,nullptr); actor;
                     actor=dActor_c::FindWithActorID(179,actor)) {
                    // Silver Star actors bob and can orbit well away from the
                    // authored waypoint; the route hold must survive that
                    // animation and the arena's separate actor area.
                    if (actor->aliveState==1 && (actor->param1&0x7f)==5 &&
                        std::abs(actor->mPosX-x*4096)<1500*4096 &&
                        std::abs(actor->mPosZ-z*4096)<1500*4096) {
                        mission5_route_silver_pending=true;
                        mission5_route_silver_y=actor->mPosY;
                        break;
                    }
                }
            }
            if (approach_horizontal<420*4096.0 && std::strchr(segment,',') &&
                !mission5_route_silver_pending) {
                ++waypoint;
                std::fprintf(stderr,"[native Snowman shell replay] marker tick=%llu x=%d z=%d\n",
                             static_cast<unsigned long long>(ntr::rt_frame()),x,z);
            }
            constexpr double angle_unit=6.283185307179586/65536.0;
            const double heading=std::atan2(approach_dx,approach_dz)-GetAngleToCamera(0)*angle_unit;
            // Retail riding loses speed on the snow lip. Use its normal jump
            // rather than holding the same uphill steering indefinitely.
            static uint64_t shell_jump_until=0, shell_next_jump=0;
            const uint64_t shell_tick=ntr::rt_frame();
            // Honour an explicit QA jump marker while riding, including a
            // shallow bank exit. The generic walking pilot runs below this block.
            if (jump==1 && approach_horizontal<550*4096.0 &&
                !player->mIsAirborne && shell_tick>=shell_next_jump) {
                shell_jump_until=shell_tick+12;
                shell_next_jump=shell_tick+90;
            }
            if (!player->mIsAirborne && player->mFloorNormalY<0x0f00 &&
                player->mHorzSpeed<10*4096 && shell_tick>=shell_next_jump) {
                shell_jump_until=shell_tick+12;
                shell_next_jump=shell_tick+90;
                std::fprintf(stderr,"[native Snowman shell replay] slope jump tick=%llu speed=%d normal_y=%d\n",
                             static_cast<unsigned long long>(shell_tick),player->mHorzSpeed,player->mFloorNormalY);
            }
            const bool near_route_silver=mission5_route_silver_pending && approach_horizontal<1200*4096.0;
            const int shell_magnitude=near_route_silver?10000:26000;
            if (mission5_route_silver_pending &&
                !(x==300 && z==-4500) &&
                !player->mIsAirborne &&
                approach_horizontal<350*4096.0 &&
                mission5_route_silver_y-player->mPosY>180*4096 && shell_tick>=shell_next_jump) {
                shell_jump_until=shell_tick+12;
                shell_next_jump=shell_tick+90;
                std::fprintf(stderr,"[native Snowman shell replay] Silver hop tick=%llu dy=%d distance=%d\n",
                    static_cast<unsigned long long>(shell_tick),mission5_route_silver_y-player->mPosY,
                    static_cast<int>(approach_horizontal));
            }
            ntr::input_test_controls(true,shell_tick<shell_jump_until?2:0,
                                     static_cast<int16_t>(std::sin(heading)*shell_magnitude),
                                     static_cast<int16_t>(-std::cos(heading)*shell_magnitude));
            return true;
        }
    }
    // Give the original tree warp a chance to activate from Wait before steering west.
    if (!route_override && level==19 && x==5268 && y==1029 && z==-5400) {
        if (player->mPosX<-3000*4096 && !player->mIsNoControl &&
            !std::strcmp(pc_player_state_name(player),"St_Wait_Main")) {
            std::fprintf(stderr,"[native Snowman's Land replay] west tree arrival tick=%llu\n",
                         static_cast<unsigned long long>(ntr::rt_frame()));
            ++waypoint;
            settle_until=ntr::rt_frame()+45;
            ntr::input_test_controls(true,0,0,0);
            return true;
        }
        if (approach_horizontal<25.0*4096.0 || player->mPosX<0) {
            ntr::input_test_controls(true,0,0,0);
            return true;
        }
    }
    // Opt-in two-visit Scuttlebug QA. Preserve the normal approach/punch route
    // while the authored enemy lives; after its actual defeat, follow only new
    // nearby yellow coins with ordinary stick input. Never change game state.
    if (!route_override && level==13 && x==-6250 && y==2000 && z==6480 &&
        std::getenv("SM64DS_PC_TEST_SCUTTLEBUG_PICKUP") &&
        std::getenv("SM64DS_PC_AUTOMATION_ONLY") &&
        !std::strcmp(std::getenv("SM64DS_PC_AUTOMATION_ONLY"),"1")) {
        static unsigned uid=0;
        static std::vector<unsigned> existing_coins;
        static int reward_x=0,reward_y=0,reward_z=0,coin_baseline=0;
        static bool saw_reentry=false;
        const auto now=ntr::rt_frame();
        if(replay_lava_bridge_reentered && !saw_reentry) {
            uid=0;existing_coins.clear();saw_reentry=true;
        }
        auto *enemy=uid?dActor_c::FindWithID(uid):nullptr;
        if(!uid) {
            double best=1000*4096.0;
            for(auto *a=dActor_c::FindWithActorID(255,nullptr);a;
                a=dActor_c::FindWithActorID(255,a)) {
                const double distance=std::hypot(a->mPosX+6250*4096.0,a->mPosZ-6650*4096.0);
                if(a->aliveState==1 && a->param1==0 && distance<best) {enemy=a;best=distance;}
            }
            if(enemy) {
                uid=enemy->uniqueID;coin_baseline=data_0209f358[0];
                for(auto *a=dActor_c::FindWithActorID(288,nullptr);a;
                    a=dActor_c::FindWithActorID(288,a))existing_coins.push_back(a->uniqueID);
                std::fprintf(stderr,"[native Scuttlebug pickup] watch tick=%llu visit=%u uid=%u baseline=%d\n",
                    static_cast<unsigned long long>(now),saw_reentry?2u:1u,uid,coin_baseline);
            }
        }
        if(enemy && enemy->aliveState==1) {
            reward_x=enemy->mPosX;reward_y=enemy->mPosY;reward_z=enemy->mPosZ;
        } else if(uid) {
            if(data_0209f358[0]>=coin_baseline+3) {
                std::fprintf(stderr,"[native Scuttlebug pickup] complete tick=%llu visit=%u uid=%u coins=%d\n",
                    static_cast<unsigned long long>(now),saw_reentry?2u:1u,uid,int(data_0209f358[0]));
                ++waypoint; // Advance only the private input route, after real pickups.
                ntr::input_test_controls(true,0,0,0);return true;
            }
            dActor_c *coin=nullptr;
            double best=std::numeric_limits<double>::infinity();
            for(auto *a=dActor_c::FindWithActorID(288,nullptr);a;
                a=dActor_c::FindWithActorID(288,a)) {
                if(a->aliveState!=1 || a->param1!=2 ||
                   std::find(existing_coins.begin(),existing_coins.end(),a->uniqueID)!=existing_coins.end() ||
                   std::abs(a->mPosY-reward_y)>500*4096 ||
                   std::hypot(a->mPosX-reward_x*1.0,a->mPosZ-reward_z*1.0)>1200*4096.0)continue;
                const double distance=std::hypot(a->mPosX-player->mPosX*1.0,a->mPosZ-player->mPosZ*1.0);
                if(distance<best){best=distance;coin=a;}
            }
            int16_t sx=0,sy=0;
            if(coin) {
                const double angle=std::atan2(double(coin->mPosX)-player->mPosX,
                    double(coin->mPosZ)-player->mPosZ)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                const int strength=best<20*4096.0?0:best<70*4096.0?22000:32767;
                sx=static_cast<int16_t>(std::sin(angle)*strength);
                sy=static_cast<int16_t>(-std::cos(angle)*strength);
            }
            if(now%30==0)std::fprintf(stderr,"[native Scuttlebug pickup] chase tick=%llu visit=%u uid=%u coin=%u coins=%d\n",
                static_cast<unsigned long long>(now),saw_reentry?2u:1u,uid,coin?coin->uniqueID:0u,int(data_0209f358[0]));
            ntr::input_test_controls(true,0,sx,sy);return true;
        }
    }
    // Opt-in QA: pursue the original Moneybags using ordinary controller input.
    // After its real defeat, gather the live nearby coin actors; no state writes.
    if (!route_override && level==19 && x==2100 && y==1000 && z==5600 &&
        std::getenv("SM64DS_PC_TEST_MONEYBAGS_COMBAT")) {
        static unsigned uid=0;
        static std::vector<unsigned> existing_coins;
        static int reward_x=0, reward_y=0, reward_z=0;
        static uint64_t press_until=0, retry_at=0, cleared_at=0;
        static uint64_t moneybags_gone_at=0, egg_attack_until=0;
        static bool egg_attack_started=false, egg_attack_done=false, egg_flight_logged=false;
        static uint16_t press=0;
        const auto now=ntr::rt_frame();
        static bool saw_course_reentry=false;
        if(replay_lava_bridge_reentered && !saw_course_reentry) {
            uid=0;existing_coins.clear();reward_x=reward_y=reward_z=0;
            press_until=retry_at=cleared_at=0;press=0;saw_course_reentry=true;
            moneybags_gone_at=egg_attack_until=0;egg_attack_started=egg_attack_done=egg_flight_logged=false;
            std::fprintf(stderr,"[native Moneybags replay] reset after course re-entry tick=%llu\n",
                static_cast<unsigned long long>(now));
        }
        dActor_c *target=uid ? dActor_c::FindWithID(uid) : nullptr;
        if (!uid) {
            double best=1000*4096.0;
            for (auto *a=dActor_c::FindWithActorID(261,nullptr); a;
                 a=dActor_c::FindWithActorID(261,a)) {
                const double distance=std::hypot(a->mPosX-x*4096.0,a->mPosZ-z*4096.0);
                if (a->aliveState==1 && distance<best) {target=a;best=distance;}
            }
            if (target) {
                uid=target->uniqueID;
                for (auto *a=dActor_c::FindWithActorID(288,nullptr); a;
                     a=dActor_c::FindWithActorID(288,a))existing_coins.push_back(a->uniqueID);
            }
        }
        const bool enemy=target && target->aliveState==1;
        if (enemy) {
            reward_x=target->mPosX;reward_y=target->mPosY;reward_z=target->mPosZ;
        } else if (uid) {
            target=nullptr;
            double best=3000*4096.0;
            for (auto *a=dActor_c::FindWithActorID(288,nullptr); a;
                 a=dActor_c::FindWithActorID(288,a)) {
                if (std::find(existing_coins.begin(),existing_coins.end(),a->uniqueID)!=existing_coins.end())continue;
                if (a->aliveState!=1 || std::abs(a->mPosY-reward_y)>600*4096 ||
                    std::hypot(a->mPosX-reward_x*1.0,a->mPosZ-reward_z*1.0)>2500*4096.0)continue;
                const double distance=std::hypot(a->mPosX-player->mPosX*1.0,a->mPosZ-player->mPosZ*1.0);
                if (distance<best) {target=a;best=distance;}
            }
            if (!target) {
                if (!cleared_at)cleared_at=now;
                const uint64_t clear_delay=(saw_course_reentry &&
                    std::getenv("SM64DS_PC_TEST_MONEYBAGS_PAYOUT")) ? 270 : 90;
                if (now-cleared_at==clear_delay) {
                    std::fprintf(stderr,"[native Moneybags replay] no remaining reward actors tick=%llu uid=%u; advancing route\n",
                        static_cast<unsigned long long>(now),uid);
                    ++waypoint;
                    uid=0;existing_coins.clear();reward_x=reward_y=reward_z=0;
                    press_until=retry_at=cleared_at=0;press=0;
                    return false;
                }
            } else cleared_at=0;
        }
        // Optional follow-up acceptance: use the same ordinary Yoshi attack
        // input as the verified crate egg test to spit the Moneybags reward
        // egg after re-entry. Never write actor, player, reward or save data.
        if (!enemy && saw_course_reentry && uid &&
            std::getenv("SM64DS_PC_TEST_MONEYBAGS_PAYOUT") && !egg_attack_done) {
            if (!moneybags_gone_at) moneybags_gone_at=now;
            auto *reward_egg=static_cast<daYegg_c *>(dActor_c::FindWithActorID(9,nullptr));
            if (!egg_attack_started && now-moneybags_gone_at>=180 &&
                !std::strcmp(pc_player_state_name(player),"St_Wait_Main")) {
                egg_attack_started=true;
                egg_attack_until=now+8;
                std::fprintf(stderr,"[native Moneybags replay] press-egg-attack tick=%llu uid=%u\n",
                    static_cast<unsigned long long>(now),uid);
            }
            if (reward_egg && reward_egg->mPlayer==player && reward_egg->aliveState==1 &&
                (reward_egg->mFlags & daYegg_FLAG_FLYING) && !egg_flight_logged) {
                egg_flight_logged=true;
                std::fprintf(stderr,"[native Moneybags replay] egg-in-flight tick=%llu egg=%u coins=%u target=%u\n",
                    static_cast<unsigned long long>(now),reward_egg->uniqueID,
                    unsigned(reward_egg->func_ov002_020ec640()),reward_egg->mTargetId);
            }
            if (egg_attack_started) {
                if (now<egg_attack_until) {
                    ntr::input_test_controls(true,1,0,0);
                    return true;
                }
                std::fprintf(stderr,"[native Moneybags replay] release-egg-attack tick=%llu uid=%u\n",
                    static_cast<unsigned long long>(now),uid);
                egg_attack_done=true;
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            ntr::input_test_controls(true,0,0,0);
            return true;
        }
        if (!target) {ntr::input_test_controls(true,0,0,0);return true;}
        const double dx=target->mPosX-player->mPosX*1.0,dz=target->mPosZ-player->mPosZ*1.0;
        const double distance=std::hypot(dx,dz)/4096.0;
        constexpr double unit=6.283185307179586/65536.0;
        const double bearing=std::atan2(dx,dz);
        const bool aligned=std::abs(int(static_cast<s16>(int(bearing/unit)-player->mAngleY)))<0x1000;
        const char *state=pc_player_state_name(player);
        const bool ready=!player->mIsAirborne && !player->mIsNoControl &&
            (!std::strcmp(state,"St_Walk_Main") || !std::strcmp(state,"St_Wait_Main"));
        const bool yoshi=player->mCharacter==3;
        const double attack_range=yoshi ? 180.0 : 350.0;
        if (enemy && ready && aligned && now>=retry_at && distance<attack_range) {
            press=yoshi ? 1 : (distance<200 && std::abs(target->mPosY-player->mPosY)<100*4096 ? 1 : 2);
            press_until=now+(yoshi ? 8 : press==2 ? 15 : 1);retry_at=now+45;
            std::fprintf(stderr,"[native Moneybags replay] input tick=%llu uid=%u button=%u distance=%.1f\n",
                static_cast<unsigned long long>(now),uid,unsigned(press),distance);
        }
        const double heading=bearing-GetAngleToCamera(0)*unit;
        // The native input layer's deadzone drops the previous 7000-unit
        // near-target correction to zero (confirmed in game_held at runtime),
        // leaving Yoshi stationary while the payout coins time out. Keep a
        // small but live stick value until the coin is within pickup range.
        const int strength=(player->mIsAirborne && distance<45) || distance<75 ? 0 :
            distance<(yoshi ? 280.0 : 45.0) ? 14000 : 26000;
        ntr::input_test_controls(true,now<press_until?press:0,
            static_cast<int16_t>(std::sin(heading)*strength),static_cast<int16_t>(-std::cos(heading)*strength));
        return true;
    }
    // QA-only approach to either surveyed Spindrift.
    const bool pond_spindrift=level==19 && x==-4100 && y==949 && z==2900;
    const bool snowfield_spindrift=level==19 && x==1500 && y==1000 && z==3300;
    const bool snowfield_luigi_igloo_test=snowfield_spindrift &&
        player->mCharacter==1 && std::getenv("SM64DS_PC_TEST_SNOW_IGLOO_ROUTE");
    if (!route_override && (pond_spindrift || snowfield_spindrift) &&
        (player->mCharacter==3 || snowfield_luigi_igloo_test) &&
        std::getenv("SM64DS_PC_TEST_SPINDRIFT_STOMP")) {
        static unsigned uid=0;
        static uint64_t launch=0, pond_bounce=0;
        static uint64_t payout_collect_tick=0;
        static int payout_coin_baseline=-1;
        static int payout_anchor_x=0, payout_anchor_y=0, payout_anchor_z=0;
        static bool payout_collecting=false;
        static std::vector<unsigned> preexisting_coin_ids, payout_coin_ids;
        const auto now=ntr::rt_frame();
        const char *state=pc_player_state_name(player);
        constexpr double angle_unit=6.283185307179586/65536.0;
        const bool collect_spindrift_coins=std::getenv("SM64DS_PC_TEST_SPINDRIFT_COINS")!=nullptr;
        if(payout_coin_baseline<0) {
            payout_coin_baseline=data_0209f358[player->mPlayerNo];
            for(auto *coin=dActor_c::FindWithActorID(288,nullptr);coin;
                coin=dActor_c::FindWithActorID(288,coin))
                if(coin->aliveState==1 && coin->mAreaId==player->mAreaId &&
                    (coin->param1&0xf)==2) preexisting_coin_ids.push_back(coin->uniqueID);
        }
        if(payout_collecting) {
            for(auto *coin=dActor_c::FindWithActorID(288,nullptr);coin;
                coin=dActor_c::FindWithActorID(288,coin)) {
                if(coin->aliveState!=1 || coin->mAreaId!=player->mAreaId ||
                    (coin->param1&0xf)!=2 ||
                    std::find(preexisting_coin_ids.begin(),preexisting_coin_ids.end(),coin->uniqueID)!=preexisting_coin_ids.end() ||
                    std::find(payout_coin_ids.begin(),payout_coin_ids.end(),coin->uniqueID)!=payout_coin_ids.end()) continue;
                const double from_reward=std::hypot(double(coin->mPosX)-payout_anchor_x,
                    double(coin->mPosZ)-payout_anchor_z)/4096.0;
                if(from_reward<=500.0 && std::abs(coin->mPosY-payout_anchor_y)<=500*4096) {
                    payout_coin_ids.push_back(coin->uniqueID);
                    std::fprintf(stderr,"[native Spindrift payout] coin spawned tick=%llu uid=%u index=%u\n",
                        static_cast<unsigned long long>(now),coin->uniqueID,unsigned(payout_coin_ids.size()));
                }
            }
            if(data_0209f358[player->mPlayerNo]>=payout_coin_baseline+3 && payout_coin_ids.size()==3) {
                std::fprintf(stderr,"[native Spindrift payout] three coins collected tick=%llu before=%d after=%d\n",
                    static_cast<unsigned long long>(now),payout_coin_baseline,int(data_0209f358[player->mPlayerNo]));
                ++waypoint;
                ntr::input_test_controls(true,0,0,0);
                return false;
            }
            daCoin_c *nearest_coin=nullptr;
            double nearest_distance=std::numeric_limits<double>::infinity();
            for(unsigned coin_id:payout_coin_ids) {
                auto *coin=static_cast<daCoin_c *>(dActor_c::FindWithID(coin_id));
                if(!coin || coin->aliveState!=1)continue;
                const double distance=std::hypot(double(coin->mPosX)-player->mPosX,
                    double(coin->mPosZ)-player->mPosZ)/4096.0;
                if(distance<nearest_distance) {nearest_coin=coin;nearest_distance=distance;}
            }
            if(nearest_coin) {
                const double dx=double(nearest_coin->mPosX)-player->mPosX;
                const double dz=double(nearest_coin->mPosZ)-player->mPosZ;
                const double distance=std::hypot(dx,dz)/4096.0;
                const double heading=std::atan2(dx,dz)-GetAngleToCamera(0)*angle_unit;
                const int strength=distance<25.0?0:distance<65.0?20000:32000;
                if(now%20==0)
                    std::fprintf(stderr,"[native Spindrift payout] chase tick=%llu coin=%u distance=%.1f stick=%d player=(%.1f,%.1f)\n",
                        static_cast<unsigned long long>(now),nearest_coin->uniqueID,distance,strength,
                        player->mPosX/4096.0,player->mPosZ/4096.0);
                ntr::input_test_controls(true,0,static_cast<int16_t>(std::sin(heading)*strength),
                    static_cast<int16_t>(-std::cos(heading)*strength));
                return true;
            }
            if(now-payout_collect_tick<=20) {
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            if(now-payout_collect_tick==21)
                std::fprintf(stderr,"[native Spindrift payout] waiting for newly spawned coins; seen=%u\n",
                    unsigned(payout_coin_ids.size()));
            ntr::input_test_controls(true,0,0,0);
            return true;
        }
        if (pond_spindrift && pond_bounce) {
            if (!player->mIsAirborne && player->mMeshClsn.IsOnGround() &&
                player->mPosY>=1300*4096 && player->mPosZ>=4050*4096) {
                std::fprintf(stderr,"[native Spindrift replay] pond shelf landing tick=%llu\n",
                             static_cast<unsigned long long>(now));
                ++waypoint;
                settle_until=now+45;
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            static unsigned second_uid=0;
            static bool second_bounce=false;
            if (!second_uid) {
                double best=540.0*4096.0;
                for (auto *actor=dActor_c::FindWithActorID(312,nullptr); actor;
                     actor=dActor_c::FindWithActorID(312,actor)) {
                    if (actor->aliveState!=1 || actor->uniqueID==uid) continue;
                    const double offset=std::hypot(actor->mPosX+4100*4096.0,actor->mPosZ-3800*4096.0);
                    if (offset<best) {second_uid=actor->uniqueID;best=offset;}
                }
            }
            const auto *second=second_uid ? dActor_c::FindWithID(second_uid) : nullptr;
            const bool tracking=second && second->aliveState==1 && !second_bounce;
            if (second_uid && !tracking && !second_bounce && player->mVertSpeed>20*4096 &&
                !std::strcmp(state,"St_Spin_Main")) {
                second_bounce=true;
                std::fprintf(stderr,"[native Spindrift replay] second pond spin tick=%llu uid=%u\n",
                             static_cast<unsigned long long>(now),second_uid);
            }
            double sx=-4100*4096.0-player->mPosX, sz=4210*4096.0-player->mPosZ;
            if (tracking) {
                sx=double(second->mPosX)-player->mPosX;
                sz=double(second->mPosZ)-player->mPosZ;
            }
            const double distance=std::hypot(sx,sz)/4096.0;
            const double speed=std::abs(double(player->mHorzSpeed))/4096.0;
            const double brake=tracking ? speed*6+35 : 60;
            const int strength=now-pond_bounce<400 && distance>brake ? 30000 : 0;
            const double heading=std::atan2(sx,sz)-GetAngleToCamera(0)*angle_unit;
            const auto buttons=static_cast<uint16_t>(player->mIsAirborne && strength && (!tracking || distance>170) ? 2 : 0);
            if (now%10==0 && tracking && now-pond_bounce<220) {
                std::fprintf(stderr,"[native Spindrift replay] second aim tick=%llu uid=%u distance=%.1f height=%.1f speed=%.1f\n",
                             static_cast<unsigned long long>(now),second_uid,distance,
                             (player->mPosY-second->mPosY)/4096.0,speed);
            }
            ntr::input_test_controls(true,buttons,static_cast<int16_t>(std::sin(heading)*strength),
                                     static_cast<int16_t>(-std::cos(heading)*strength));
            return true;
        }
        if (launch && !std::strcmp(state,"St_Spin_Main")) {
            std::fprintf(stderr,"[native Spindrift replay] spin tick=%llu uid=%u\n",
                         static_cast<unsigned long long>(now),uid);
            if (pond_spindrift) {
                pond_bounce=now;
                ntr::input_test_controls(true,2,0,0);
                return true;
            }
            if(snowfield_spindrift && collect_spindrift_coins) {
                payout_collecting=true;
                payout_collect_tick=now;
                payout_coin_baseline=data_0209f358[player->mPlayerNo];
                for(auto *coin=dActor_c::FindWithActorID(288,nullptr);coin;
                    coin=dActor_c::FindWithActorID(288,coin)) {
                    const double offset=std::hypot(double(coin->mPosX)-payout_anchor_x,
                        double(coin->mPosZ)-payout_anchor_z)/4096.0;
                    if(coin->aliveState==1 && coin->mAreaId==player->mAreaId &&
                        (coin->param1&0xf)==2 && offset<500.0 &&
                        std::find(preexisting_coin_ids.begin(),preexisting_coin_ids.end(),coin->uniqueID)==preexisting_coin_ids.end() &&
                        std::find(payout_coin_ids.begin(),payout_coin_ids.end(),coin->uniqueID)==payout_coin_ids.end())
                        payout_coin_ids.push_back(coin->uniqueID);
                }
                std::fprintf(stderr,"[native Spindrift payout] collect start tick=%llu uid=%u baseline=%d spawned=%u\n",
                    static_cast<unsigned long long>(now),uid,payout_coin_baseline,unsigned(payout_coin_ids.size()));
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            ++waypoint;
            // An igloo-route landing uses the real spin's short high arc to
            // reach the surveyed mound. Steer on the next frame instead of
            // spending that arc stationary above the defeated Spindrift.
            settle_until=std::getenv("SM64DS_PC_TEST_SNOW_IGLOO_ROUTE") ? now : now+75;
            ntr::input_test_controls(true,0,0,0);
            return true;
        }

        dActor_c *target=nullptr;
        double best=(pond_spindrift ? 570.0 : 920.0)*4096.0;
        for (auto *actor=dActor_c::FindWithActorID(312,nullptr); actor;
             actor=dActor_c::FindWithActorID(312,actor)) {
            if (actor->aliveState!=1) continue;
            if (uid) {
                if (actor->uniqueID==uid) {target=actor;break;}
                continue;
            }
            const double offset=std::hypot(actor->mPosX-x*4096.0,actor->mPosZ-z*4096.0);
            if (offset<best) {target=actor;best=offset;}
        }
        if (!target) {
            ntr::input_test_controls(true,0,0,0);
            return true;
        }
        uid=target->uniqueID;
        payout_anchor_x=target->mPosX;payout_anchor_y=target->mPosY;payout_anchor_z=target->mPosZ;
        const double dx=target->mPosX-player->mPosX;
        const double dz=target->mPosZ-player->mPosZ;
        const double distance=std::hypot(dx,dz)/4096.0;
        const double bearing=std::atan2(dx,dz);
        const auto desired=static_cast<int>(bearing/angle_unit);
        const bool aligned=std::abs(int(static_cast<s16>(desired-player->mAngleY)))<0x900;
        if (!launch && !player->mIsAirborne && !player->mIsNoControl &&
            !std::strcmp(state,"St_Walk_Main") && aligned && distance<=390 &&
            player->mHorzSpeed>=6*4096) {
            launch=now;
            std::fprintf(stderr,"[native Spindrift replay] jump tick=%llu uid=%u distance=%.1f speed=%.1f\n",
                         static_cast<unsigned long long>(now),uid,distance,player->mHorzSpeed/4096.0);
        }
        if (now%10==0 && (!launch || now-launch<120)) {
            std::fprintf(stderr,"[native Spindrift replay] aim tick=%llu uid=%u distance=%.1f height=%.1f vz=%.1f dx=%.1f dz=%.1f state=%s\n",
                         static_cast<unsigned long long>(now),uid,distance,
                         (player->mPosY-target->mPosY)/4096.0,player->mVertSpeed/4096.0,
                         dx/4096.0,dz/4096.0,state);
        }
        const int strength=launch ? (now-launch>=120 || distance<47 ? 0 : 22000) : 26000;
        const double stick_angle=bearing-GetAngleToCamera(0)*angle_unit;
        const auto buttons=static_cast<uint16_t>(launch && now-launch<15 ? 2 : 0);
        ntr::input_test_controls(true,buttons,static_cast<int16_t>(std::sin(stick_angle)*strength),
                                 static_cast<int16_t>(-std::cos(stick_angle)*strength));
        return true;
    }
    // Explicit isolated route markers for acquiring a live flame and breathing
    // it toward the Deep Freeze ice. Both use the normal Yoshi attack input.
    const bool snow_flame=level==19 && x==4100 && y==1050 && z==-5797;
    const bool upper_snow_ice=level==19 && x==3700 && y==1800 && z==4700;
    const bool snow_ice=upper_snow_ice || (level==19 && x==4300 && y==1350 && z==4100);
    if((snow_flame || snow_ice) && player->mCharacter==3) {
        static uint64_t press_until=0, retry_at=0, ice_jump_at=0;
        const auto now=ntr::rt_frame();
        const char *state=pc_player_state_name(player);
        const double bearing=std::atan2(approach_dx,approach_dz);
        constexpr double angle_unit=6.283185307179586/65536.0;
        const int desired=static_cast<int>(bearing/angle_unit);
        const bool aligned=std::abs(int(static_cast<s16>(desired-player->mAngleY)))<0x700;
        if((snow_flame && player->unk_6f4) || (snow_ice && !player->unk_6f4 && press_until)) {
            std::fprintf(stderr,"[native Deep Freeze fire replay] %s tick=%llu charge=%u\n",
                         snow_flame ? "flame-acquired" : "breath-consumed",
                         static_cast<unsigned long long>(now),unsigned(player->unk_6f4));
            ++waypoint;
            press_until=retry_at=0;
            ice_jump_at=0;
            settle_until=now+50;
            ntr::input_test_controls(true,0,0,0);
            return true;
        }
        const double distance=approach_horizontal/4096.0;
        const bool ready=!player->mIsAirborne &&
            (!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main"));
        const bool upper_airborne=upper_snow_ice && player->mIsAirborne &&
            player->mPosY>=1730*4096 && player->mPosY<=1980*4096;
        const bool attack_ready=upper_snow_ice ? upper_airborne : ready;
        if(attack_ready && aligned && now>=retry_at &&
           distance<(snow_flame ? 235 : upper_snow_ice ? 370 : 300)) {
            press_until=now+8;
            retry_at=now+65;
            std::fprintf(stderr,"[native Deep Freeze fire replay] %s tick=%llu distance=%.1f\n",
                         snow_flame ? "tongue-input" : "breath-input",
                         static_cast<unsigned long long>(now),distance);
        }
        if(upper_snow_ice && !ice_jump_at && aligned && distance<=500 &&
           player->mPosY>=1490*4096 && player->mPosY<=1510*4096 && !player->mIsAirborne &&
           player->mHorzSpeed>=10*4096 &&
           !std::strcmp(state,"St_Walk_Main")) {
            ice_jump_at=now;
            std::fprintf(stderr,"[native Deep Freeze fire replay] upper-takeoff tick=%llu distance=%.1f\n",
                         static_cast<unsigned long long>(now),distance);
        }
        const double angle=bearing-GetAngleToCamera(0)*angle_unit;
        const int strength=((ready || (upper_snow_ice && player->mIsAirborne)) &&
                            now>=retry_at && (distance>150 || !aligned)) ?
                            (upper_snow_ice ? 32767 : 12000) : 0;
        const uint16_t buttons=now<press_until ? 1 : ice_jump_at && now-ice_jump_at<65 ? 2 : 0;
        ntr::input_test_controls(true,buttons,
                                 static_cast<int16_t>(std::sin(angle)*strength),
                                 static_cast<int16_t>(-std::cos(angle)*strength));
        return true;
    }
    if(precise && ntr::rt_frame()<settle_until && !maintain_uphill && !fortress_lower_gap) {
        ntr::input_test_controls(true,replay_route_window_buttons(waypoint,true),0,0);return true;
    }
    if (level == 14 && x == 2800 && y == 0 && z == -4500 &&
        std::getenv("SM64DS_PC_TEST_DIRECT_BULLY_LIFT")) {
        replay_direct_bully_lift(player);
        return true;
    }
    if (level == 14 && x == 370 && y == 150 && z == 1250 &&
        std::getenv("SM64DS_PC_TEST_LAVA_RING_BOARD_WAIT")) {
        static bool released = false;
        if (!released) {
            const daObjFlamethrower_c *jet = nullptr;
            for (auto *actor = dActor_c::FindWithActorID(318, nullptr); actor;
                 actor = dActor_c::FindWithActorID(318, actor)) {
                if (actor->aliveState == 1 && actor->mPosX == 0 && actor->mPosZ == -1875 * 4096) {
                    jet = static_cast<const daObjFlamethrower_c *>(actor);
                    break;
                }
            }
            // Delay boarding so the rotating floor carries Luigi across the
            // north nozzle in the measured retracted part of its next cycle.
            if (!jet || jet->mState != 0 || jet->mActiveFlames || jet->mTimer < 40 ||
                !player->mMeshClsn.IsOnGround() || player->mIsAirborne) {
                ntr::input_test_controls(true, 0, 0, 0);
                return true;
            }
            released = true;
            std::fprintf(stderr, "[native rolling log replay] ring approach released tick=%llu jet=%u timer=%u\n",
                         static_cast<unsigned long long>(ntr::rt_frame()), jet->uniqueID, unsigned(jet->mTimer));
        }
    }
    // Volcano QA waits on solid ground for each authored jet to retract.
    // The rest of the crossing uses the ordinary waypoint stick inputs.
    const bool west_jet_first = x == -2430 && z == -1150;
    const bool west_jet_second = x == -2120 && z == -1640;
    if (level == 15 && has_y && y == 2215 && jump == 0 &&
        (west_jet_first || west_jet_second) && std::getenv("SM64DS_PC_TEST_VOLCANO_ENTRY")) {
        static unsigned released_waypoint = ~0u;
        if (released_waypoint != waypoint) {
            const int nozzle_x = west_jet_first ? -2689 : -2409;
            const int nozzle_z = west_jet_first ? -1079 : -1564;
            const daObjFlamethrower_c *jet = nullptr;
            for (auto *actor = dActor_c::FindWithActorID(318, nullptr); actor;
                 actor = dActor_c::FindWithActorID(318, actor)) {
                if (actor->aliveState == 1 && actor->mPosX == nozzle_x * 4096 &&
                    actor->mPosZ == nozzle_z * 4096) {
                    jet = static_cast<const daObjFlamethrower_c *>(actor);
                    break;
                }
            }
            const bool grounded = player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            if (!jet || jet->mState != 0 || jet->mActiveFlames != 0 || jet->mTimer < 34 ||
                !grounded || std::abs(player->mPosY - y * 4096) > 12 * 4096) {
                ntr::input_test_controls(true, 0, 0, 0);
                return true;
            }
            released_waypoint = waypoint;
            std::fprintf(stderr, "[native volcano jet replay] cross tick=%llu jet=%u timer=%u x=%d z=%d\n",
                static_cast<unsigned long long>(ntr::rt_frame()), jet->uniqueID,
                unsigned(jet->mTimer), player->mPosX, player->mPosZ);
        }
    }
    // This QA waypoint waits for the eastern lift to reach its far bank.
    // Use the native floor hit to identify the lift, then send a normal jump.
    if(level==14 && has_y && x==6675 && y==150 && z==6920 &&
       std::getenv("SM64DS_PC_TEST_LAVA_MESH_LIFT_ROUTE")) {
        const auto tick=ntr::rt_frame();
        const auto *hit=player->mMeshClsn.IsOnGround() ?
            static_cast<dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
        static bool lift_launched[2]{};
        bool &launched=lift_launched[replay_lava_bridge_reentered];
        if(!launched && hit && hit->colliderIdx<24 && hit->owner && hit->owner->actorID==69 &&
           (hit->owner->param1&15)==1) {
            if(hit->owner->mPosZ<6400*4096) {
                ntr::input_test_controls(true,0,0,0);return true;
            }
            if(approach_horizontal<=490*4096.0) {
                launched=true;
                jump_until=tick+52;
                next_jump=tick+75;
                std::fprintf(stderr,"[native lava mesh lift replay] exit jump tick=%llu lift=%u z=%d\n",
                    static_cast<unsigned long long>(tick),hit->owner->uniqueID,hit->owner->mPosZ);
            }
        }
    }
    // Walk down the rolling log while balancing across its live centerline.
    // Run to the western edge for a normal jump when the raised bank is in reach.
    if (level==14 && has_y && x==4120 && y==550 && z==4770 &&
        std::getenv("SM64DS_PC_TEST_LAVA_MESH_LIFT_ROUTE")) {
        static bool log_run_up[2]{}, log_launched[2]{};
        bool &run_up=log_run_up[replay_lava_bridge_reentered];
        bool &launched=log_launched[replay_lava_bridge_reentered];
        const auto *floor=player->mMeshClsn.IsOnGround() ?
            static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
        const auto *log=floor && floor->colliderIdx<24 ? floor->owner : nullptr;
        if (!launched && log && log->actorID==70 && !player->mIsAirborne) {
            const auto tick=ntr::rt_frame();
            const int offset_x=player->mPosX-log->mPosX;
            if (!run_up && log->mPosX<=4660*4096 && player->mPosZ<=5140*4096) {
                run_up=true;
                std::fprintf(stderr,"[native lava log replay] run-up tick=%llu log=%u x=%d z=%d\n",
                    static_cast<unsigned long long>(tick),log->uniqueID,player->mPosX,player->mPosZ);
            }
            if (run_up && offset_x<=-82*4096 && player->mHorzSpeed>=7*4096 &&
                !std::strcmp(pc_player_state_name(player),"St_Walk_Main")) {
                launched=true;
                jump_until=tick+56;
                next_jump=tick+75;
                std::fprintf(stderr,"[native lava log replay] exit jump tick=%llu log=%u x=%d y=%d z=%d speed=%d\n",
                    static_cast<unsigned long long>(tick),log->uniqueID,player->mPosX,player->mPosY,
                    player->mPosZ,int(player->mHorzSpeed));
            } else {
                const double dx=run_up ? approach_dx : std::clamp((-26*4096.0-offset_x)/(75*4096.0),-1.0,1.0);
                const double dz=run_up ? approach_dz : std::clamp((5070*4096.0-player->mPosZ)/(150*4096.0),-1.0,1.0);
                const double strength=run_up ? 22000.0 : (std::min)(1.0,std::hypot(dx,dz))*22000.0;
                const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                ntr::input_test_controls(true,0,static_cast<int16_t>(std::sin(angle)*strength),
                    static_cast<int16_t>(-std::cos(angle)*strength));
                return true;
            }
        }
    }
    // The puzzle runs before the player reaches it. Start this replay's jump
    // from the stone apron in the observed safe phase of the retail cycle.
    if(level==14 && has_y && x==-4760 && y==100 && z==1720 && jump==3 &&
       std::getenv("SM64DS_PC_TEST_LAVA_PUZZLE_TIMING")) {
        static bool puzzle_launch_ready=false;
        if(!puzzle_launch_ready) {
            for(auto *actor=dActor_c::FindWithActorID(78,nullptr);actor;
                actor=dActor_c::FindWithActorID(78,actor)) {
                const auto *tile=static_cast<const daObjFl_Puzzle_c *>(actor);
                if(tile->aliveState!=1 || tile->mType!=11 || tile->mState!=PIECE_STATE_WAIT ||
                   tile->mPosX!=-4760*4096 || tile->mPosZ!=1720*4096 ||
                   tile->mStepIndex!=10 || tile->mStepTimer!=15)continue;
                puzzle_launch_ready=true;
                std::fprintf(stderr,"[native lava puzzle replay] launch window tick=%llu tile=%u step=%u timer=%u\n",
                    static_cast<unsigned long long>(ntr::rt_frame()),tile->uniqueID,
                    unsigned(tile->mStepIndex),unsigned(tile->mStepTimer));
                break;
            }
            if(!puzzle_launch_ready){ntr::input_test_controls(true,0,0,0);return true;}
        }
    }
    uint16_t buttons=0;int16_t sx=0,sy=0;
    if(data_0209d660) {
        if(ntr::rt_frame()%45<3)buttons=1;
    } else if(!player->mIsNoControl && !player->mIsControlDisabled) {
        const double dx=x*4096.0-player->mPosX,dz=z*4096.0-player->mPosZ;
        const double dy=has_y ? y*4096.0-player->mPosY : 0.0;
        const double horizontal=std::hypot(dx,dz);
        const double vertical_tolerance=(std::max)(120,radius)*4096.0;
        const auto tick=ntr::rt_frame();
        const char *state=pc_player_state_name(player);
        const bool bubble_contact = level == 15 && x == 1088 && y == 80 && z == -1520;
        const bool grate_contact = level == 14 && x == 1375 && y == 300 && z == 3625;
        if ((bubble_contact || grate_contact) &&
            std::getenv("SM64DS_PC_TEST_VOLCANO_ENTRY")) {
            static bool braking = false, trimming = false, staged = false;
            static uint64_t burn_at = 0, recovered_at = 0;
            static int previous_health = 0;
            const bool grounded = player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const bool burning = !std::strcmp(state, "St_BurnFire_Main");
            const bool walking = !std::strcmp(state, "St_Walk_Main");
            const bool waiting = !std::strcmp(state, "St_Wait_Main");
            const char *hazard = grate_contact ? "flamethrower" : "bubble";
            auto steer = [&](double heading, int strength) {
                constexpr double turn = 6.283185307179586 / 65536.0;
                heading -= GetAngleToCamera(0) * turn;
                sx = static_cast<int16_t>(std::sin(heading) * strength);
                sy = static_cast<int16_t>(-std::cos(heading) * strength);
            };
            const int health = player->GetHealth();
            if (grate_contact && !burn_at && !burning && grounded) {
                if (!staged) {
                    staged = true;
                    previous_health = health;
                    std::fprintf(stderr, "[native %s contact replay] ready tick=%llu player=%u health=%d pos=%d,%d,%d\n",
                        hazard, static_cast<unsigned long long>(tick), player->uniqueID, health,
                        player->mPosX, player->mPosY, player->mPosZ);
                }
                if (horizontal > 12 * 4096)
                    steer(std::atan2(dx, dz), horizontal > 110 * 4096 ? 15200 : 10500);
            }
            if (bubble_contact && !staged && grounded) {
                const double px = player->mPosX / 4096.0;
                const double speed = player->mHorzSpeed / 4096.0;
                // Neutral stick decelerates by about one unit per update.
                // Coast in a straight line to the contact position on the shelf.
                if (!braking && px + speed * (speed - 1.0) / 2.0 >= x)
                    braking = true;
                if (braking && player->mHorzSpeed == 0) trimming = true;
                if (trimming && std::abs(dx) <= 8 * 4096 && std::abs(dz) <= 16 * 4096) {
                    staged = true;
                    previous_health = health;
                    std::fprintf(stderr, "[native bubble contact replay] ready tick=%llu player=%u health=%d pos=%d,%d,%d\n",
                        static_cast<unsigned long long>(tick), player->uniqueID, health,
                        player->mPosX, player->mPosY, player->mPosZ);
                } else if (trimming) {
                    steer(std::atan2(dx, dz), 9200);
                } else if (!braking) {
                    steer(std::atan2(1110 * 4096.0 - player->mPosX, dz), 18000);
                }
            }
            if (staged && burning) {
                if (!burn_at) burn_at = tick;
                if (health < previous_health) {
                    std::fprintf(stderr, "[native %s contact replay] damage tick=%llu health=%d state=%s\n",
                        hazard, static_cast<unsigned long long>(tick), health, state);
                    previous_health = health;
                }
                // The original fire state accepts a fresh jump on landing.
                // Hopping limits the forced run on the narrow stone shelf.
                if (grounded && player->mStateStep == 1) buttons = 2;
                steer(-1.5707963267948966, 16000);
            } else if (burn_at && grounded && (walking || waiting)) {
                if (!recovered_at) {
                    recovered_at = tick;
                    std::fprintf(stderr, "[native %s contact replay] recovered tick=%llu health=%d\n",
                        hazard, static_cast<unsigned long long>(tick), health);
                }
                if (grate_contact) {
                    const double retreat_x = 1200 * 4096.0 - player->mPosX;
                    const double retreat_z = 3550 * 4096.0 - player->mPosZ;
                    if (std::hypot(retreat_x, retreat_z) > 34 * 4096)
                        steer(std::atan2(retreat_x, retreat_z), 12000);
                } else if (tick - recovered_at < 24) {
                    steer(-1.5707963267948966, 16000);
                }
            }
            ntr::input_test_controls(true, buttons, sx, sy);
            return true;
        }
        if (level == 15 && x == -250 && y == 900 && z == -1050 && jump == 2 &&
            std::getenv("SM64DS_PC_TEST_VOLCANO_ENTRY")) {
            enum class Phase { Ride, Face, Crouch, Air, Landed };
            static Phase phase = Phase::Ride;
            static bool braking = false;
            const auto *floor = player->mMeshClsn.IsOnGround() && !player->mIsAirborne ?
                static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const auto *owner = floor ? floor->owner : nullptr;
            const dActor_c *destination = nullptr;
            for (auto *lift = dActor_c::FindWithActorID(31, nullptr); lift;
                 lift = dActor_c::FindWithActorID(31, lift)) {
                if (lift->param1 == 0x1501 && lift->aliveState == 1) {
                    destination = lift;
                    break;
                }
            }
            if (!destination) {
                ntr::input_test_controls(true, 0, 0, 0);
                return true;
            }
            constexpr double turn = 6.283185307179586 / 65536.0;
            const double dx = (destination->mPosX - player->mPosX) / 4096.0;
            const double dz = (destination->mPosZ - player->mPosZ) / 4096.0;
            const double toward = std::atan2(dx, dz);
            const auto steer = [&](double direction, int strength) {
                const double heading = direction - GetAngleToCamera(0) * turn;
                sx = static_cast<int16_t>(std::sin(heading) * strength);
                sy = static_cast<int16_t>(-std::cos(heading) * strength);
            };
            if (phase == Phase::Ride && owner && owner->actorID == 31 && owner->param1 == 0x1500 &&
                owner->mPosX >= -655 * 4096 && owner->mPosZ <= -740 * 4096) {
                phase = Phase::Face;
                std::fprintf(stderr, "[native volcano lift transfer] ready tick=%llu from=%u to=%u\n",
                    static_cast<unsigned long long>(tick), owner->uniqueID, destination->uniqueID);
            }
            if (phase == Phase::Face && owner) {
                const auto away = static_cast<int16_t>(static_cast<int>(toward / turn) + 0x8000);
                if (std::abs(int(static_cast<int16_t>(player->mAngleY - away))) > 1400)
                    steer(away * turn, 10000);
                else if (player->mHorzSpeed == 0)
                    phase = Phase::Crouch;
            }
            if (phase == Phase::Crouch) {
                buttons = std::strcmp(state, "St_Crouch_Main") ? 0x100 : 0x102;
                if (player->mState == &data_ov002_0211052c) {
                    phase = Phase::Air;
                    std::fprintf(stderr, "[native volcano lift transfer] backflip tick=%llu x=%d y=%d z=%d\n",
                        static_cast<unsigned long long>(tick), player->mPosX, player->mPosY, player->mPosZ);
                }
            }
            if (phase == Phase::Air) {
                if (owner == destination) {
                    phase = Phase::Landed;
                    buttons = 0;
                    std::fprintf(stderr, "[native volcano lift transfer] landed tick=%llu uid=%u\n",
                        static_cast<unsigned long long>(tick), destination->uniqueID);
                } else {
                    buttons = 2;
                    if (std::hypot(dx, dz) < 155) braking = true;
                    if (!braking) steer(toward, 32767);
                    else if (player->mHorzSpeed > 4 * 4096)
                        steer((player->mPrevAngleY + 0x8000) * turn, 32767);
                }
            }
            if (phase == Phase::Landed && player->mHorzSpeed == 0 && std::strchr(segment, ',')) ++waypoint;
            ntr::input_test_controls(true, buttons, sx, sy);
            return true;
        }
        const bool lower_east_pole = x == 765 && y == 1100 && z == -46;
        const bool upper_east_pole = x == 646 && y == 2100 && z == 690;
        if (level == 15 && (lower_east_pole || upper_east_pole) && (jump == 2 || jump == 3) &&
            std::getenv("SM64DS_PC_TEST_VOLCANO_ENTRY")) {
            struct EastPoleReplay {
                uint64_t launched = 0, dismount = 0;
                bool braking = false, landed = false, reported = false;
            };
            static EastPoleReplay attempts[2];
            auto &[launched, dismount, braking, landed, reported] = attempts[upper_east_pole];
            constexpr double turn = 6.283185307179586 / 65536.0;
            const int ledge_x = upper_east_pole ? 645 : 625;
            const int ledge_y = upper_east_pole ? 3955 : 2100;
            const int ledge_z = upper_east_pole ? 1040 : 420;
            const int climb_height = upper_east_pole ? 1845 : jump == 3 ? 875 : 775;
            const auto steer = [&](double heading, int strength) {
                heading -= GetAngleToCamera(0) * turn;
                sx = static_cast<int16_t>(std::sin(heading) * strength);
                sy = static_cast<int16_t>(-std::cos(heading) * strength);
            };
            const auto *floor = player->mMeshClsn.IsOnGround() && !player->mIsAirborne ?
                static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const bool on_lift = floor && floor->owner && floor->owner->actorID == 31 &&
                floor->owner->param1 == 0x1501 && player->mPosX >= 715 * 4096 &&
                player->mPosZ >= 200 * 4096 && player->mPosZ <= 270 * 4096 &&
                player->mPosY >= 1150 * 4096;
            const bool on_ledge = floor && !floor->owner && std::abs(player->mPosY - 2100 * 4096) < 10 * 4096 &&
                player->mPosX >= 250 * 4096 && player->mPosX <= 800 * 4096 &&
                player->mPosZ >= 300 * 4096 && player->mPosZ <= 640 * 4096;
            const bool ledge_takeoff = on_ledge && player->mPosZ >= 545 * 4096 &&
                !std::strcmp(state, "St_Walk_Main");
            if (!launched && (upper_east_pole ? ledge_takeoff : on_lift)) {
                launched = tick;
                std::fprintf(stderr, "[native volcano %s pole] jump tick=%llu x=%d y=%d z=%d\n",
                    upper_east_pole ? "tall" : "lift", static_cast<unsigned long long>(tick),
                    player->mPosX, player->mPosY, player->mPosZ);
            }
            if (launched && !dismount && !std::strcmp(state, "St_Climb_Main")) {
                dCc_c *attachment = nullptr;
                std::memcpy(&attachment, &player->unk_37c, sizeof(attachment));
                const auto *pole = attachment ? dActor_c::FindWithID(attachment->GetOwnerID()) : nullptr;
                if (pole && pole->actorID == 287 && pole->mPosX == x * 4096 && pole->mPosZ == z * 4096) {
                    if (!reported) {
                        reported = true;
                        std::fprintf(stderr, "[native volcano %s pole] grab tick=%llu uid=%u offset=%d\n",
                            upper_east_pole ? "tall" : "lift", static_cast<unsigned long long>(tick),
                            pole->uniqueID, player->mAttachOffsetY);
                    }
                    if (player->mAttachOffsetY < climb_height * 4096) sy = 32767;
                    else if (jump == 3 && player->mStateStep == 1) {
                        const double away = std::atan2(double(ledge_x - x), double(ledge_z - z)) / turn + 0x8000;
                        const int error = static_cast<int16_t>(static_cast<int>(away) - player->mAngleY);
                        if (std::abs(error) > 650)
                            sx = static_cast<int16_t>(std::clamp(error * 16, -32767, 32767));
                        else {
                            dismount = tick;
                            buttons = 2;
                            std::fprintf(stderr, "[native volcano %s pole] release tick=%llu uid=%u offset=%d yaw=%d\n",
                                upper_east_pole ? "tall" : "lift", static_cast<unsigned long long>(tick), pole->uniqueID,
                                player->mAttachOffsetY, int(player->mAngleY));
                        }
                    }
                }
            } else if (!launched && upper_east_pole && on_ledge) {
                steer(std::atan2(x * 4096.0 - player->mPosX, z * 4096.0 - player->mPosZ), 24000);
            } else if (launched && !dismount) {
                steer(std::atan2(x * 4096.0 - player->mPosX, z * 4096.0 - player->mPosZ), 30000);
                if (tick - launched < 48) buttons = 2;
            } else if (dismount && !landed) {
                const double px = player->mPosX / 4096.0;
                const double py = player->mPosY / 4096.0;
                const double pz = player->mPosZ / 4096.0;
                const bool within_ledge = upper_east_pole ?
                    px >= 425 && px <= 925 && pz >= 900 && pz <= 1225 :
                    px >= 250 && px <= 800 && pz >= 300 && pz <= 700;
                if (floor && !floor->owner && std::abs(py - ledge_y) < 12 && within_ledge) {
                    landed = true;
                    std::fprintf(stderr, "[native volcano %s pole] ledge tick=%llu x=%.1f y=%.1f z=%.1f\n",
                        upper_east_pole ? "tall" : "lift", static_cast<unsigned long long>(tick), px, py, pz);
                } else {
                    if (tick - dismount < 28) buttons = 2;
                    if (std::hypot(ledge_x - px, ledge_z - pz) < 110) braking = true;
                    if (!braking) steer(std::atan2(ledge_x - px, ledge_z - pz), 27500);
                    else if (player->mHorzSpeed > 5 * 4096)
                        steer((player->mPrevAngleY + 0x8000) * turn, 32767);
                }
            }
            if (landed && player->mHorzSpeed == 0 && std::strchr(segment, ',')) ++waypoint;
            ntr::input_test_controls(true, buttons, sx, sy);
            return true;
        }
        const bool upper_coin_shelf = x == 1160 && y == 4090 && z == 1260;
        const bool upper_star_shelf = x == 1650 && y == 4155 && z == 1375;
        if (level == 15 && (upper_coin_shelf || upper_star_shelf) && jump == 2 &&
            std::getenv("SM64DS_PC_TEST_VOLCANO_ENTRY")) {
            struct ShelfJump {
                uint64_t launched = 0;
                bool braking = false, landed = false;
            };
            static ShelfJump jumps[2];
            auto &[launched, braking, landed] = jumps[upper_star_shelf];
            const auto *floor = player->mMeshClsn.IsOnGround() && !player->mIsAirborne ?
                static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const bool static_floor = floor && !floor->owner;
            const double px = player->mPosX / 4096.0, py = player->mPosY / 4096.0, pz = player->mPosZ / 4096.0;
            const double dx = x - px, dz = z - pz;
            constexpr double turn = 6.283185307179586 / 65536.0;
            const auto steer = [&](double heading, int strength) {
                heading -= GetAngleToCamera(0) * turn;
                sx = static_cast<int16_t>(std::sin(heading) * strength);
                sy = static_cast<int16_t>(-std::cos(heading) * strength);
            };
            const int takeoff_x = upper_star_shelf ? 1240 : 815;
            const int takeoff_y = upper_star_shelf ? 4090 : 3955;
            if (!launched && static_floor && std::abs(py - takeoff_y) < 12 &&
                px >= takeoff_x && px <= takeoff_x + 45 && std::abs(dz) < 150 &&
                !std::strcmp(state, "St_Walk_Main")) {
                launched = tick;
                std::fprintf(stderr, "[native volcano summit shelves] jump=%d tick=%llu x=%.1f y=%.1f z=%.1f\n",
                    upper_star_shelf ? 2 : 1, static_cast<unsigned long long>(tick), px, py, pz);
            }
            if (launched && !landed && static_floor && std::abs(py - y) < 12 &&
                std::hypot(dx, dz) <= 110) {
                landed = true;
                std::fprintf(stderr, "[native volcano summit shelves] landed=%d tick=%llu x=%.1f y=%.1f z=%.1f\n",
                    upper_star_shelf ? 2 : 1, static_cast<unsigned long long>(tick), px, py, pz);
            }
            if (landed) {
                if (player->mHorzSpeed == 0 && std::strchr(segment, ',')) ++waypoint;
            } else {
                if (launched && tick - launched < 44) buttons = 2;
                if (launched && std::hypot(dx, dz) < 100) braking = true;
                if (!braking) steer(std::atan2(dx, dz), 27500);
                else if (player->mHorzSpeed > 4 * 4096)
                    steer((player->mPrevAngleY + 0x8000) * turn, 32767);
            }
            ntr::input_test_controls(true, buttons, sx, sy);
            return true;
        }
        if (level == 15 && x == -90 && y == 1175 && z == 2460 &&
            std::getenv("SM64DS_PC_TEST_VOLCANO_ENTRY")) {
            static uint64_t launched = 0;
            static bool crouch_ready = false, bank_logged = false;
            const auto *floor = player->mMeshClsn.IsOnGround() && !player->mIsAirborne ?
                static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const bool lower_lift = floor && floor->owner && floor->owner->actorID == 31 &&
                floor->owner->param1 == 0x1500;
            const double px = player->mPosX / 4096.0;
            const double py = player->mPosY / 4096.0;
            const double pz = player->mPosZ / 4096.0;
            constexpr double turn = 6.283185307179586 / 65536.0;
            auto steer = [&](double direction, int strength) {
                const double heading = direction - GetAngleToCamera(0) * turn;
                sx = static_cast<int16_t>(std::sin(heading) * strength);
                sy = static_cast<int16_t>(-std::cos(heading) * strength);
            };
            const double toward = std::atan2(x - px, z - pz);
            if (!launched && player->mState == &data_ov002_0211052c) {
                launched = tick;
                std::fprintf(stderr, "[native volcano slab replay] backflip tick=%llu x=%.1f y=%.1f z=%.1f yaw=%d\n",
                    static_cast<unsigned long long>(tick), px, py, pz, player->mPrevAngleY);
            }
            if (!launched && lower_lift && py >= 465 && pz >= 1560 && px < 480) {
                const auto away = static_cast<int16_t>(static_cast<int>(toward / turn) + 0x8000);
                const int facing_error = std::abs(static_cast<int16_t>(player->mAngleY - away));
                if (!std::strcmp(state, "St_Crouch_Main") && crouch_ready)
                    buttons = 0x102;
                else if (facing_error > 1800)
                    steer(away * turn, 10000);
                else if (py >= 501 && pz >= 1710 && px < 255 && player->mHorzSpeed == 0) {
                    if (!crouch_ready)
                        std::fprintf(stderr, "[native volcano slab replay] crouch tick=%llu x=%.1f y=%.1f z=%.1f facing=%d\n",
                            static_cast<unsigned long long>(tick), px, py, pz, facing_error);
                    crouch_ready = true;
                    buttons = 0x100;
                }
            }
            if (launched && !bank_logged) {
                if (floor && !lower_lift && py >= 1160 && py <= 1190 &&
                    px >= -700 && px <= 640 && pz >= 2300 && pz <= 2840) {
                    bank_logged = true;
                    std::fprintf(stderr, "[native volcano slab replay] bank tick=%llu x=%.1f y=%.1f z=%.1f\n",
                        static_cast<unsigned long long>(tick), px, py, pz);
                } else if (player->mIsAirborne || tick - launched < 10) {
                    if (pz < 2430) steer(toward, 32767);
                    buttons = 2;
                }
            }
            if (bank_logged && std::getenv("SM64DS_PC_TEST_VOLCANO_SLAB_CONTACT"))
                replay_volcano_slab_contact(player);
            else {
                if (bank_logged && std::strchr(segment, ',')) ++waypoint;
                ntr::input_test_controls(true, buttons, sx, sy);
            }
            return true;
        }
        if (level == 15 && x == -900 && y == 1575 && z == 2415 &&
            std::getenv("SM64DS_PC_TEST_VOLCANO_ENTRY")) {
            enum class Phase { Align, WaitForSlab, Cross, Face, Crouch, Air, Landed };
            static Phase phase = Phase::Align;
            const double px = player->mPosX / 4096.0;
            const double py = player->mPosY / 4096.0;
            const double pz = player->mPosZ / 4096.0;
            const bool grounded = player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor = grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const bool rest = grounded && player->mHorzSpeed == 0;
            const auto *slab = static_cast<daObjFm_Battan_c *>(dActor_c::FindWithActorID(84, nullptr));
            auto steer = [&](double to_x, double to_z, int strength) {
                constexpr double turn = 6.283185307179586 / 65536.0;
                const double heading = std::atan2(to_x - px, to_z - pz) - GetAngleToCamera(0) * turn;
                sx = static_cast<int16_t>(std::sin(heading) * strength);
                sy = static_cast<int16_t>(-std::cos(heading) * strength);
            };
            if (phase == Phase::Align) {
                if (std::abs(pz - 2415) > 21) steer(-95, 2415, 14500);
                else if (rest) phase = Phase::WaitForSlab;
            }
            if (phase == Phase::WaitForSlab && slab && rest &&
                slab->mState == 3 && slab->mAngleX >= -0x1800) {
                phase = Phase::Cross;
                std::fprintf(stderr, "[native volcano shelf] cross tick=%llu slab=%u angle=%d x=%.1f z=%.1f\n",
                    static_cast<unsigned long long>(tick), slab->uniqueID, int(slab->mAngleX), px, pz);
            }
            if (phase == Phase::Cross) {
                if (px > -592) steer(-635, 2415, px > -500 ? 22000 : 12500);
                else if (rest && std::abs(py - 1175) < 18) phase = Phase::Face;
            }
            if (phase == Phase::Face && grounded) {
                const int error = std::abs(int(static_cast<int16_t>(player->mAngleY - 0x4000)));
                if (error > 1700) steer(px + 100, pz, 10000);
                else if (rest) phase = Phase::Crouch;
            }
            if (phase == Phase::Crouch) {
                buttons = std::strcmp(state, "St_Crouch_Main") ? 0x100 : 0x102;
                if (player->mState == &data_ov002_0211052c) {
                    phase = Phase::Air;
                    std::fprintf(stderr, "[native volcano shelf] backflip tick=%llu x=%.1f y=%.1f z=%.1f yaw=%d\n",
                        static_cast<unsigned long long>(tick), px, py, pz, int(player->mPrevAngleY));
                }
            }
            if (phase == Phase::Air) {
                buttons = 2;
                if (floor && !floor->owner && std::abs(py - 1575) < 18 && px < -775) {
                    phase = Phase::Landed;
                    buttons = 0;
                    std::fprintf(stderr, "[native volcano shelf] landed tick=%llu x=%.1f y=%.1f z=%.1f\n",
                        static_cast<unsigned long long>(tick), px, py, pz);
                } else if (px > -885) {
                    steer(x, z, 25500);
                }
            }
            if (phase == Phase::Landed && rest && std::strchr(segment, ',')) ++waypoint;
            ntr::input_test_controls(true, buttons, sx, sy);
            return true;
        }
        const bool first_north_pole = x == 1360 && y == 3245 && z == -1950;
        const bool second_north_pole = x == 1870 && y == 3455 && z == -1665;
        if (level == 15 && (first_north_pole || second_north_pole) && jump == 2 &&
            std::getenv("SM64DS_PC_TEST_VOLCANO_ENTRY")) {
            constexpr double turn = 6.283185307179586 / 65536.0;
            struct PoleReplay {
                bool attempted_grab = false, reported_height = false, landed = false, braking = false;
                unsigned pole_uid = 0;
                uint64_t dismount = 0;
            };
            static PoleReplay attempts[2];
            auto &[attempted_grab, reported_height, landed, braking, pole_uid, dismount] =
                attempts[second_north_pole];
            const int pole_x = second_north_pole ? 1379 : 1053;
            const int pole_z = second_north_pole ? -2139 : -2366;
            const bool grounded = player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto steer = [&](int target_x, int target_z, int strength) {
                const double heading = std::atan2(target_x * 4096.0 - player->mPosX,
                    target_z * 4096.0 - player->mPosZ) - GetAngleToCamera(0) * turn;
                sx = static_cast<int16_t>(std::sin(heading) * strength);
                sy = static_cast<int16_t>(-std::cos(heading) * strength);
            };
            if (!std::strcmp(state, "St_Climb_Main") && !dismount) {
                dCc_c *attachment = nullptr;
                std::memcpy(&attachment, &player->unk_37c, sizeof(attachment));
                const auto *pole = attachment ? dActor_c::FindWithID(attachment->GetOwnerID()) : nullptr;
                if (pole && pole->actorID == 287 && pole->mPosX == pole_x * 4096 && pole->mPosZ == pole_z * 4096) {
                    if (!pole_uid) {
                        pole_uid = pole->uniqueID;
                        std::fprintf(stderr, "[native volcano north pole] grab tick=%llu uid=%u height=%d\n",
                            static_cast<unsigned long long>(tick), pole_uid, int(player->mAttachOffsetY));
                    }
                    if (player->mAttachOffsetY < 790 * 4096) sy = 32767;
                    else {
                        if (!reported_height) {
                            reported_height = true;
                            std::fprintf(stderr, "[native volcano north pole] climbed tick=%llu uid=%u height=%d\n",
                                static_cast<unsigned long long>(tick), pole_uid, int(player->mAttachOffsetY));
                        }
                        // The ordinary pole jump launches away from the facing direction.
                        const auto heading = static_cast<int>(std::atan2(double(x - pole_x), double(z - pole_z)) / turn) + 0x8000;
                        const int error = static_cast<int16_t>(heading - player->mAngleY);
                        if (std::abs(error) > 800) sx = static_cast<int16_t>(std::clamp(error * 16, -32767, 32767));
                        else {
                            dismount = tick;
                            std::fprintf(stderr, "[native volcano north pole] jump tick=%llu uid=%u yaw=%d\n",
                                static_cast<unsigned long long>(tick), pole_uid, int(player->mAngleY));
                        }
                    }
                }
            } else if (!attempted_grab && grounded && player->mHorzSpeed == 0) {
                buttons = 2;
            } else if (!pole_uid && !grounded) {
                attempted_grab = true;
                steer(pole_x, pole_z, 22500);
                buttons = 2;
            }
            if (dismount && !landed) {
                const auto *floor = grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
                if (floor && !floor->owner && std::abs(player->mPosY - y * 4096) < 10 * 4096 &&
                    player->mPosX >= (second_north_pole ? 1700 : 1200) * 4096 &&
                    player->mPosX <= (second_north_pole ? 2220 : 1700) * 4096 &&
                    player->mPosZ >= (second_north_pole ? -1900 : -2200) * 4096 &&
                    player->mPosZ <= (second_north_pole ? -1500 : -1800) * 4096) {
                    landed = true;
                    std::fprintf(stderr, "[native volcano north pole] landed tick=%llu x=%d y=%d z=%d\n",
                        static_cast<unsigned long long>(tick), player->mPosX, player->mPosY, player->mPosZ);
                } else {
                    buttons = tick - dismount < 24 ? 2 : 0;
                    const int braking_distance = second_north_pole ? 130 : 175;
                    if (std::strcmp(state, "St_Climb_Main") && horizontal < braking_distance * 4096.0) braking = true;
                    if (braking && player->mHorzSpeed > 5 * 4096) {
                        const double reverse = (player->mPrevAngleY + 0x8000 - GetAngleToCamera(0)) * turn;
                        sx = static_cast<int16_t>(std::sin(reverse) * 32767);
                        sy = static_cast<int16_t>(-std::cos(reverse) * 32767);
                    } else if (!braking) steer(x, z, 24500);
                }
            }
            if (landed && player->mHorzSpeed == 0 && std::strchr(segment, ',')) ++waypoint;
            ntr::input_test_controls(true, buttons, sx, sy);
            return true;
        }
        if (level == 15 && x == -1380 && z == 1520 && jump == 3 &&
            std::getenv("SM64DS_PC_TEST_VOLCANO_ENTRY")) {
            static bool braking = false;
            const bool long_jump = !std::strcmp(state, "St_LongJump_Main");
            if (!braking && long_jump && player->mPosZ >= 1210 * 4096) {
                braking = true;
                std::fprintf(stderr, "[native volcano interior replay] third gap brake tick=%llu z=%d speed=%d\n",
                    static_cast<unsigned long long>(tick), player->mPosZ, player->mHorzSpeed);
            }
            // Luigi's full reverse stick brakes by three units per game tick
            // during a long jump. Neutral input sheds speed much more slowly.
            if (braking && long_jump && player->mIsAirborne) {
                constexpr double angle_units = 6.283185307179586 / 65536.0;
                const double heading = (player->mPrevAngleY + 0x8000 - GetAngleToCamera(0)) * angle_units;
                const int strength = player->mHorzSpeed > 3 * 4096 ? 32767 : 0;
                ntr::input_test_controls(true, 0, static_cast<int16_t>(std::sin(heading) * strength),
                    static_cast<int16_t>(-std::cos(heading) * strength));
                return true;
            }
            if (braking && player->mMeshClsn.IsOnGround() && !player->mIsAirborne &&
                player->mPosY >= 90 * 4096 && player->mPosY <= 108 * 4096 &&
                player->mPosX >= -1580 * 4096 && player->mPosX <= -1160 * 4096 &&
                player->mPosZ >= 1475 * 4096 && player->mPosZ <= 1740 * 4096) {
                std::fprintf(stderr, "[native volcano interior replay] third gap landed tick=%llu pos=%d,%d,%d\n",
                    static_cast<unsigned long long>(tick), player->mPosX, player->mPosY, player->mPosZ);
                ++waypoint;
                ntr::input_test_controls(true, 0, 0, 0);
                return true;
            }
        }
        if (level == 14 && x == 0 && y == 150 && z == 1320 &&
            std::getenv("SM64DS_PC_TEST_VOLCANO_FLAME_DAMAGE")) {
            static int initial_health = 0;
            static bool damaged = false;
            static unsigned last_target = 0;
            constexpr double turn = 6.283185307179586 / 65536.0;
            const auto *floor = player->mMeshClsn.IsOnGround() ?
                static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const auto *ring = floor && floor->owner && floor->owner->actorID == 71 ?
                static_cast<const dActor_c *>(floor->owner) : nullptr;
            if (ring && !initial_health) {
                initial_health = player->GetHealth();
                std::fprintf(stderr, "[native volcano damage replay] ready tick=%llu player=%u ring=%u health=%d\n",
                    static_cast<unsigned long long>(tick), player->uniqueID, ring->uniqueID, initial_health);
            }
            if (initial_health && !damaged && player->GetHealth() < initial_health) {
                damaged = true;
                std::fprintf(stderr, "[native volcano damage replay] damage tick=%llu health=%d floor=%u state=%s\n",
                    static_cast<unsigned long long>(tick), player->GetHealth(),
                    ring ? ring->uniqueID : 0, state);
            }
            if (ring && !damaged && std::strcmp(state, "St_BurnFire_Main")) {
                double best_score = 20.0;
                double aim_x = 0, aim_z = 0;
                unsigned target = 0;
                // Seek a descending cylinder over the solid portion of the ring.
                // Convert each intercept to the ring's current heading.
                for (auto *actor = dActor_c::FindWithActorID(243, nullptr); actor;
                     actor = dActor_c::FindWithActorID(243, actor)) {
                    const auto *flame = static_cast<const daObj_volcanoCannon_c *>(actor);
                    if (flame->aliveState != 1 || flame->mSpawnerId != ring->uniqueID) continue;
                    const double angle = flame->mPrevAngleY * turn;
                    const double vx = flame->mHorzSpeed * std::sin(angle);
                    const double vz = flame->mHorzSpeed * std::cos(angle);
                    int height = flame->mPosY;
                    int speed = flame->mVertSpeed;
                    for (int step = 1; step < flame->mKillTimer; ++step) {
                        speed = (std::max)(speed + flame->mVertAccel, flame->mTerminalVelocity);
                        height += speed;
                        if (height < player->mPosY - flame->mCylinderClsn.height) break;
                        if (speed >= 0 || height > player->mPosY + player->mdCcAcPos_c.height - 8 * 4096)
                            continue;
                        const double future_x = flame->mPosX + step * vx - ring->mPosX;
                        const double future_z = flame->mPosZ + step * vz - ring->mPosZ;
                        const double radius = std::hypot(future_x, future_z) / 4096.0;
                        if (radius < 1010 || radius > 1450) continue;
                        const double rotation = step * ring->mPrevAngleZ * turn;
                        const double local_x = future_x * std::cos(rotation) - future_z * std::sin(rotation);
                        const double local_z = future_x * std::sin(rotation) + future_z * std::cos(rotation);
                        const double dx = ring->mPosX + local_x - player->mPosX;
                        const double dz = ring->mPosZ + local_z - player->mPosZ;
                        const double score = std::hypot(dx, dz) / (4096.0 * (step + 3)) -
                            (flame->uniqueID == last_target ? 3.0 : 0.0);
                        if (score >= best_score) continue;
                        best_score = score;
                        aim_x = dx;
                        aim_z = dz;
                        target = flame->uniqueID;
                    }
                }
                if (target && target != last_target) {
                    std::fprintf(stderr, "[native volcano damage replay] aim tick=%llu uid=%u distance=%.1f\n",
                        static_cast<unsigned long long>(tick), target, std::hypot(aim_x, aim_z) / 4096.0);
                }
                last_target = target;
                if (target && std::hypot(aim_x, aim_z) > 23 * 4096.0) {
                    const double heading = std::atan2(aim_x, aim_z) - GetAngleToCamera(0) * turn;
                    const double magnitude = std::hypot(aim_x, aim_z) > 100 * 4096.0 ? 25500 : 15700;
                    sx = static_cast<int16_t>(std::sin(heading) * magnitude);
                    sy = static_cast<int16_t>(-std::cos(heading) * magnitude);
                }
            }
            if (ring && damaged && std::getenv("SM64DS_PC_TEST_VOLCANO_FLAME_RECOVERY")) {
                static int direction = 0;
                static uint64_t recovered = 0;
                const double radial_x = double(player->mPosX) - ring->mPosX;
                const double radial_z = double(player->mPosZ) - ring->mPosZ;
                const double radial_distance = std::hypot(radial_x, radial_z);
                const bool burning = !std::strcmp(state, "St_BurnFire_Main");
                const bool normal = !std::strcmp(state, "St_Wait_Main") ||
                    !std::strcmp(state, "St_Walk_Main");
                if (burning && radial_distance > 0 && !direction) {
                    const double yaw = player->mAngleY * turn;
                    direction = std::sin(yaw) * radial_z - std::cos(yaw) * radial_x >= 0 ? 1 : -1;
                    std::fprintf(stderr, "[native volcano recovery] steer tick=%llu radius=%.1f\n",
                        static_cast<unsigned long long>(tick), radial_distance / 4096.0);
                }
                if (direction && normal && !recovered) {
                    recovered = tick;
                    std::fprintf(stderr, "[native volcano recovery] control tick=%llu ring=%u health=%d\n",
                        static_cast<unsigned long long>(tick), ring->uniqueID, player->GetHealth());
                }
                // Follow the stone walkway during the native forced run. After
                // recovery, a short deliberate pulse confirms normal movement.
                if (direction && radial_distance > 0 && (burning || (recovered && tick - recovered < 20))) {
                    const double radial_weight = std::clamp((1260.0 - radial_distance / 4096.0) / 100.0,
                                                            -1.2, 1.2);
                    const double walk_x = direction * radial_z + radial_weight * radial_x;
                    const double walk_z = -direction * radial_x + radial_weight * radial_z;
                    const double heading = std::atan2(walk_x, walk_z) - GetAngleToCamera(0) * turn;
                    sx = static_cast<int16_t>(std::sin(heading) * 23000);
                    sy = static_cast<int16_t>(-std::cos(heading) * 23000);
                }
            }
            ntr::input_test_controls(true, 0, sx, sy);
            return true;
        }
        if (level == 14 && x == 0 && y == 100 && z == 60 &&
            std::getenv("SM64DS_PC_TEST_VOLCANO_ENTRY")) {
            static bool approach = false;
            static uint64_t gap_jump = 0, lip_jump = 0;
            const auto *floor = player->mMeshClsn.IsOnGround() ?
                static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const bool on_ring = floor && floor->owner && floor->owner->actorID == 71;
            const double world_x = player->mPosX / 4096.0;
            const double world_z = player->mPosZ / 4096.0;
            if (!approach && on_ring && std::abs(world_x) < 90 && world_z > 1180) {
                approach = true;
                std::fprintf(stderr, "[native volcano entry replay] approach tick=%llu x=%.1f z=%.1f\n",
                    static_cast<unsigned long long>(tick), world_x, world_z);
            }
            if (approach) {
                const bool walking = !std::strcmp(state, "St_Walk_Main");
                if (!gap_jump && on_ring && walking && world_z <= 1010 &&
                    player->mHorzSpeed >= 14 * 4096) {
                    gap_jump = tick;
                    std::fprintf(stderr, "[native volcano entry replay] gap jump tick=%llu x=%.1f z=%.1f speed=%d\n",
                        static_cast<unsigned long long>(tick), world_x, world_z, player->mHorzSpeed);
                }
                if (gap_jump && !lip_jump && floor && !on_ring && !player->mIsAirborne &&
                    player->mPosY > 115 * 4096 && world_z > 212 && world_z < 570 &&
                    tick - gap_jump > 35) {
                    lip_jump = tick;
                    std::fprintf(stderr, "[native volcano entry replay] lip jump tick=%llu x=%.1f z=%.1f y=%d state=%s\n",
                        static_cast<unsigned long long>(tick), world_x, world_z, player->mPosY, state);
                }
                const bool jumping = (gap_jump && tick - gap_jump < 26) ||
                    (lip_jump && tick - lip_jump < 22);
                buttons = jumping ? 2 : 0;
                if (std::hypot(world_x, world_z - 60) > 75) {
                    constexpr double turn = 6.283185307179586 / 65536.0;
                    const double heading = std::atan2(-world_x, 60 - world_z) - GetAngleToCamera(0) * turn;
                    sx = static_cast<int16_t>(std::sin(heading) * 30000);
                    sy = static_cast<int16_t>(-std::cos(heading) * 30000);
                }
            }
            ntr::input_test_controls(true, buttons, sx, sy);
            return true;
        }
        if (!route_override && level == 14 && waypoint == 191 &&
            std::getenv("SM64DS_PC_TEST_LAVA_PLATFORM_JUMPS")) {
            static bool runway_open = false;
            if (!runway_open) {
                const auto *platform = static_cast<daObjFl_Ukiyuka_c *>(
                    dActor_c::FindWithActorID(75, nullptr));
                const auto phase = platform ? static_cast<u16>(platform->mBobPhase) : 0;
                // Leave enough time for the measured run-up before takeoff.
                if (phase < 48384 || phase >= 48896) {
                    ntr::input_test_controls(true, 0, 0, 0);
                    return true;
                }
                runway_open = true;
                std::fprintf(stderr, "[native lava float runway] tick=%llu phase=%u\n",
                             static_cast<unsigned long long>(tick), unsigned(phase));
            }
        }
        const bool north_ring_exit = x == 0 && y == 300 && z == -2000;
        const bool east_ring_exit = x == 2050 && y == 150 && z == -300;
        if (level == 14 && has_y && (north_ring_exit || east_ring_exit) &&
            std::getenv("SM64DS_PC_TEST_LAVA_RING_EXIT")) {
            static bool aligned_by_visit[2]{};
            bool &aligned=aligned_by_visit[replay_lava_bridge_reentered];
            if (!aligned) {
                const auto *floor = player->mMeshClsn.IsOnGround() ?
                    static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
                const bool in_sector = east_ring_exit ?
                    player->mPosX > 500 * 4096 && player->mPosZ < -1000 * 4096 :
                    player->mPosZ < -990 * 4096 && player->mPosX > -920 * 4096 && player->mPosX < 0;
                aligned = floor && floor->colliderIdx < 24 && floor->owner &&
                    floor->owner->actorID == 71 && in_sector;
                if (!aligned) {
                    ntr::input_test_controls(true, 0, 0, 0);
                    return true;
                }
                std::fprintf(stderr, "[native lava ring exit] aligned tick=%llu\n",
                             static_cast<unsigned long long>(tick));
            }
        }
        // Input-only Whomp replay. Evade the fall, then use the flat
        // interval to climb back onto the ledge and ground-pound its back.
        if(level==39 && x==-4240 && z==-775 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_POUND")) {
            auto *whomp=static_cast<const daBtn_c *>(dActor_c::FindWithActorID(164,nullptr));
            static uint64_t fall_began=0,jump_began=0,recover_began=0;
            static uint64_t back_jump_began=0,pound_began=0;
            if(!whomp && pound_began && std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS") &&
               !std::strcmp(state,"St_Wait_Main") && player->mMeshClsn.IsOnGround()) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky Whomp gap] approach tick=%llu\n",
                    static_cast<unsigned long long>(tick));
            }
            if(whomp && whomp->aliveState==1) {
                if(whomp->mState==4 && !fall_began)fall_began=tick;
                if(fall_began && tick-fall_began>=8 && !jump_began &&
                   !player->mIsAirborne && whomp->mState==4) {
                    jump_began=tick;
                    std::fprintf(stderr,"[native Sky Whomp replay] dodge jump tick=%llu player=%d,%d,%d\n",
                        static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
                }
                if(whomp->mState==6 && jump_began && tick-jump_began>=50 &&
                   !recover_began && !std::strcmp(state,"St_LedgeHang_Main")) {
                    recover_began=tick;
                    std::fprintf(stderr,"[native Sky Whomp replay] ledge climb tick=%llu\n",
                        static_cast<unsigned long long>(tick));
                }
                if(whomp->mState==6 && jump_began && tick-jump_began>=50 && !pound_began) {
                    const double target_dx=double(whomp->mPosX)+165*4096.0-player->mPosX;
                    const double target_dz=double(whomp->mPosZ)-player->mPosZ;
                    const double distance=std::hypot(target_dx,target_dz);
                    if(distance>28*4096.0) {
                        const double heading=std::atan2(target_dx,target_dz)
                            -GetAngleToCamera(0)*6.283185307179586/65536.0;
                        const int stick=distance>80*4096.0 ? 23000 : 14500;
                        sx=static_cast<int16_t>(std::sin(heading)*stick);
                        sy=static_cast<int16_t>(-std::cos(heading)*stick);
                    }
                    if(!back_jump_began && distance<60*4096.0 &&
                       !player->mIsAirborne && player->mMeshClsn.IsOnGround() &&
                       (!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main"))) {
                        back_jump_began=tick;
                        std::fprintf(stderr,"[native Sky Whomp replay] back jump tick=%llu player=%d,%d,%d\n",
                            static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
                    }
                    if(back_jump_began && tick-back_jump_began>=16 && distance<85*4096.0 &&
                       player->mIsAirborne && !std::strcmp(state,"St_Jump_Main")) {
                        pound_began=tick;
                        sx=sy=0;
                        std::fprintf(stderr,"[native Sky Whomp replay] pound tick=%llu player=%d,%d,%d\n",
                            static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
                    }
                }
                if(pound_began && tick-pound_began<8)buttons=chomp_replay_button(0x400);
                else if((back_jump_began && tick-back_jump_began<24) ||
                        (recover_began && tick-recover_began<12) ||
                        (jump_began && tick-jump_began<40))buttons=2;
            }
            ntr::input_test_controls(true,buttons,sx,sy);
            return true;
        }
        // Keep the run-up on the 600-unit Whomp deck. The original west
        // platform begins across a 200-unit gap at the same height.
        if(level==39 && x==-4810 && y==-1300 && z==-775 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static uint64_t launch=0;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            if(launch && floor && !floor->owner && player->mPosX<-4645*4096 &&
               std::abs(player->mPosY-y*4096)<20*4096) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky Whomp gap] landed tick=%llu x=%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX);
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            if(!launch && grounded && player->mPosX<=-4300*4096 &&
               player->mPosX>-4380*4096 && player->mHorzSpeed>=0x14000 &&
               std::abs(static_cast<int16_t>(player->mPrevAngleY-0xc000))<3000) {
                launch=tick;
                std::fprintf(stderr,"[native Sky Whomp gap] jump tick=%llu x=%d speed=%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX,player->mHorzSpeed);
            }
            const double angle=std::atan2(-450.0*4096.0,std::clamp(dz,-75.0*4096.0,75.0*4096.0))
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=player->mPosX>-4800*4096 ? 32767 : 0;
            ntr::input_test_controls(true,launch && tick-launch<28 ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // Replay the west bank's 400-unit rise with a normal backflip.
        if(level==39 && x==-6205 && y==-900 && z==-775 && jump==2 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static bool stopped=false,faced_east=false,launched=false;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            auto steer=[&](double world_angle,int magnitude) {
                const double angle=world_angle-GetAngleToCamera(0)*6.283185307179586/65536.0;
                sx=static_cast<int16_t>(std::sin(angle)*magnitude);
                sy=static_cast<int16_t>(-std::cos(angle)*magnitude);
            };
            if(launched && floor && !floor->owner && player->mPosX<-6045*4096 &&
               std::abs(player->mPosY-y*4096)<20*4096) {
                ++waypoint;
                settle_until=tick+20;
                std::fprintf(stderr,"[native Sky west ledge] landed tick=%llu player=%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
            } else if(!std::strcmp(state,"St_LedgeHang_Main")) {
                buttons=tick%12<6 ? 2 : 0;
            } else if(player->mState==&data_ov002_0211052c) {
                if(!launched) {
                    launched=true;
                    std::fprintf(stderr,"[native Sky west ledge] backflip tick=%llu player=%d,%d,%d\n",
                        static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
                }
                if(player->mPosY>-1100*4096 && player->mPosX>-6160*4096)
                    steer(std::atan2(dx,dz),22000);
            } else if(!launched && grounded && std::abs(player->mPosY+1300*4096)<12*4096) {
                if(player->mHorzSpeed==0)stopped=true;
                if(stopped && !faced_east) {
                    faced_east=std::abs(static_cast<int16_t>(player->mAngleY-0x4000))<1800;
                    if(!faced_east)steer(1.5707963267948966,9000);
                }
                if(faced_east && player->mHorzSpeed==0)
                    buttons=!std::strcmp(state,"St_Crouch_Main") ? 0x102 : 0x100;
            }
            ntr::input_test_controls(true,buttons,sx,sy);
            return true;
        }
        // Jump east from the west ledge and brake over the narrow green step.
        if(level==39 && x==-5538 && y==-700 && z==-775 && (jump==0 || jump==2) &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static uint64_t launch=0,landed=0;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const double xpos=player->mPosX/4096.0;
            if(!landed && launch && floor && !floor->owner && xpos>-5638 && xpos<-5438 &&
               std::abs(player->mPosY-y*4096)<12*4096) {
                landed=tick;
                std::fprintf(stderr,"[native Sky green step] landed tick=%llu player=%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
            }
            if(landed && jump==2) {
                ++waypoint;
                const double angle=1.5707963267948966-GetAngleToCamera(0)*6.283185307179586/65536.0;
                ntr::input_test_controls(true,0,static_cast<int16_t>(std::sin(angle)*32767),
                    static_cast<int16_t>(-std::cos(angle)*32767));
                return true;
            }
            if(landed && floor && std::abs(player->mPosY-y*4096)<12*4096 &&
               xpos>-5618 && xpos<-5458 && std::abs(player->mHorzSpeed)<0x2000) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky green step] stopped tick=%llu x=%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX);
            } else {
                if(!launch && floor && std::abs(player->mPosY+900*4096)<12*4096 &&
                   xpos>=-6060 && xpos<-5995 && player->mHorzSpeed>=0x10000 &&
                   std::abs(static_cast<int16_t>(player->mPrevAngleY-0x4000))<3000) {
                    launch=tick;
                    std::fprintf(stderr,"[native Sky green step] jump tick=%llu x=%d speed=%d\n",
                        static_cast<unsigned long long>(tick),player->mPosX,player->mHorzSpeed);
                }
                const bool brake=launch && xpos>-5590 &&
                    std::abs(static_cast<int16_t>(player->mPrevAngleY-0x4000))<5000;
                const double angle=std::atan2((brake ? -450.0 : 450.0)*4096.0,
                    std::clamp(dz,-75.0*4096.0,75.0*4096.0))
                        -GetAngleToCamera(0)*6.283185307179586/65536.0;
                const int stick=brake && player->mHorzSpeed<0x2000 ? 0 : 32767;
                sx=static_cast<int16_t>(std::sin(angle)*stick);
                sy=static_cast<int16_t>(-std::cos(angle)*stick);
                buttons=launch && tick-launch<28 ? 2 : 0;
            }
            ntr::input_test_controls(true,buttons,sx,sy);
            return true;
        }
        // Preserve the green-step landing's east momentum for the next jump.
        if(level==39 && x==-4610 && y==-400 && z==-775 && jump==2 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static uint64_t request=0,launch=0;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            if(launch && floor && !floor->owner && player->mPosX>-4860*4096 &&
               std::abs(player->mPosY-y*4096)<15*4096) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky Chuckya bank] landed tick=%llu player=%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            if(!request && floor && player->mPosX>=-5555*4096 && player->mPosX<-5438*4096 &&
               player->mHorzSpeed>=0x12000 && std::abs(player->mPosY+700*4096)<15*4096) {
                request=tick;
                std::fprintf(stderr,"[native Sky Chuckya bank] request tick=%llu x=%d combo=%u timer=%u\n",
                    static_cast<unsigned long long>(tick),player->mPosX,
                    unsigned(player->mJumpComboStage),unsigned(player->mJumpComboTimer));
            }
            if(request && !launch && player->mIsAirborne) {
                launch=tick;
                std::fprintf(stderr,"[native Sky Chuckya bank] launch tick=%llu state=%s x=%d speed=%d vy=%d combo=%u\n",
                    static_cast<unsigned long long>(tick),state,player->mPosX,
                    player->mHorzSpeed,player->mVertSpeed,unsigned(player->mJumpComboStage));
            }
            const double angle=std::atan2(450.0*4096.0,std::clamp(dz,-75.0*4096.0,75.0*4096.0))
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=player->mPosX<-4590*4096 ? 32767 : 0;
            buttons=(request && tick-request<40) ||
                (!std::strcmp(state,"St_LedgeHang_Main") && tick%12<6) ? 2 : 0;
            ntr::input_test_controls(true,buttons,static_cast<int16_t>(std::sin(angle)*stick),
                static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // Approach Chuckya from the wide side of the bank and follow
        // its turning until the original behind-the-body pickup is available.
        if(level==39 && x==-3764 && y==-400 && z==-1002 && (jump==2 || jump==3) &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            const auto *chuckya=static_cast<const daHolhei_c *>(dActor_c::FindWithActorID(190,nullptr));
            static uint64_t flank=0,behind=0,next_attack=0,picked_up=0,throw_at=0;
            auto aim=[&](double gx,double gz,int stick) {
                const double angle=std::atan2(gx-player->mPosX/4096.0,gz-player->mPosZ/4096.0)
                    -GetAngleToCamera(0)*6.283185307179586/65536.0;
                sx=static_cast<int16_t>(std::sin(angle)*stick);
                sy=static_cast<int16_t>(-std::cos(angle)*stick);
            };
            if(chuckya && chuckya->aliveState==1) {
                const double px=player->mPosX/4096.0,pz=player->mPosZ/4096.0;
                const double cx=chuckya->mPosX/4096.0,cz=chuckya->mPosZ/4096.0;
                const int toward=static_cast<int>(std::lround(std::atan2(cx-px,cz-pz)*65536.0/6.283185307179586));
                const int rear=std::abs(static_cast<int16_t>(toward+0x8000-chuckya->mAngleY));
                const double distance=std::hypot(cx-px,cz-pz);
                const bool holding=static_cast<uint32_t>(player->mHeldObj)==reinterpret_cast<uintptr_t>(chuckya);
                if(holding && !picked_up) {
                    picked_up=tick;
                    std::fprintf(stderr,"[native Sky Chuckya] pickup tick=%llu uid=%u\n",
                        static_cast<unsigned long long>(tick),unsigned(chuckya->uniqueID));
                }
                if(holding && !throw_at && tick-picked_up>=28) {
                    if(std::abs(static_cast<int16_t>(player->mAngleY-0x4000))<2600) {
                        throw_at=tick;
                        std::fprintf(stderr,"[native Sky Chuckya] throw input tick=%llu\n",
                            static_cast<unsigned long long>(tick));
                    } else aim(px+500,pz,14000);
                }
                if(throw_at && tick-throw_at<8)buttons=1;
                if(!picked_up && !player->mIsAirborne &&
                   std::strcmp(state,"St_Grabbed_Main") && std::strcmp(state,"St_Thrown_Main")) {
                    if(!flank && pz<-1185) {
                        flank=tick;
                        std::fprintf(stderr,"[native Sky Chuckya] side lane tick=%llu uid=%u distance=%.1f\n",
                            static_cast<unsigned long long>(tick),unsigned(chuckya->uniqueID),distance);
                    }
                    const double heading=chuckya->mAngleY*6.283185307179586/65536.0;
                    if(!flank) {
                        aim(-4470,-1270,32767);
                    } else if(rear>0x3000 && distance<410) {
                        if(!behind) {
                            behind=tick;
                            std::fprintf(stderr,"[native Sky Chuckya] behind tick=%llu distance=%.1f rear=%d\n",
                                static_cast<unsigned long long>(tick),distance,rear);
                        }
                        aim(cx,cz,distance>240 ? 25000 : 15000);
                        if(distance<260 && tick>=next_attack &&
                           std::abs(static_cast<int16_t>(toward-player->mAngleY))<5000) {
                            next_attack=tick+30;
                            std::fprintf(stderr,"[native Sky Chuckya] grab input tick=%llu distance=%.1f rear=%d hit=%x\n",
                                static_cast<unsigned long long>(tick),distance,rear,unsigned(chuckya->mdCc_c.hitFlags));
                        }
                    } else {
                        const double gx=std::clamp(cx-std::sin(heading)*310,-4710.0,-3480.0);
                        const double gz=std::clamp(cz-std::cos(heading)*310,-1430.0,-665.0);
                        if(pz<-1030 && px<cx-65)aim(cx+220,-1300,28000);
                        else aim(gx,gz,28000);
                    }
                    if(next_attack && tick<next_attack-22)buttons=1;
                    if(tick%10==0)
                        std::fprintf(stderr,"[native Sky Chuckya trace] tick=%llu p=%.1f,%.1f c=%.1f,%.1f step=%d rear=%d hit=%x state=%s\n",
                            static_cast<unsigned long long>(tick),px,pz,cx,cz,chuckya->mChargeStep,rear,
                            unsigned(chuckya->mdCc_c.hitFlags),state);
                }
            } else if(picked_up && throw_at && jump==3 &&
                      !std::strcmp(state,"St_Wait_Main") && player->mMeshClsn.IsOnGround()) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky Chuckya] exit ready tick=%llu\n",
                    static_cast<unsigned long long>(tick));
            }
            ntr::input_test_controls(true,buttons,sx,sy);
            return true;
        }
        // The walkway ends at a 400-unit gap before the isolated launch pad.
        if(level==39 && x==580 && y==-229 && z==-875 && jump==2 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static uint64_t launch=0,landed=0;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const double xpos=player->mPosX/4096.0;
            if(!landed && launch && floor && (!floor->owner || floor->owner->actorID==153) &&
               xpos>428 && xpos<728 &&
               std::abs(player->mPosY-y*4096)<12*4096) {
                landed=tick;
                std::fprintf(stderr,"[native Sky launch pad] landed tick=%llu x=%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX);
            }
            if(landed && floor && xpos>453 && xpos<708 && std::abs(player->mHorzSpeed)<0x2000 &&
               std::abs(player->mPosY-y*4096)<12*4096) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky launch pad] stopped tick=%llu x=%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX);
            } else {
                if(!launch && floor && std::abs(player->mPosY-y*4096)<12*4096 &&
                   xpos>=-48 && xpos<12 && player->mHorzSpeed>=0x13000 &&
                   std::abs(static_cast<int16_t>(player->mPrevAngleY-0x4000))<3000) {
                    launch=tick;
                    std::fprintf(stderr,"[native Sky launch pad] jump tick=%llu x=%d speed=%d\n",
                        static_cast<unsigned long long>(tick),player->mPosX,player->mHorzSpeed);
                }
                const bool brake=launch && xpos>360 &&
                    std::abs(static_cast<int16_t>(player->mPrevAngleY-0x4000))<5000;
                const double angle=std::atan2((brake ? -450.0 : 450.0)*4096.0,
                    std::clamp(dz,-75.0*4096.0,75.0*4096.0))
                        -GetAngleToCamera(0)*6.283185307179586/65536.0;
                const int stick=brake && player->mHorzSpeed<0x2000 ? 0 : 32767;
                sx=static_cast<int16_t>(std::sin(angle)*stick);
                sy=static_cast<int16_t>(-std::cos(angle)*stick);
                buttons=launch && tick-launch<28 ? 2 : 0;
            }
            ntr::input_test_controls(true,buttons,sx,sy);
            return true;
        }
        // Use the original running jumps on consecutive timed stair treads.
        // Accept only support from the live staircase at the requested height.
        if(level==39 && x>=1165 && x<=2365 && (x-1165)%300==0 && z==-875 && jump==2 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static unsigned stair_waypoint=~0u;
            static uint64_t launch=0;
            if(stair_waypoint!=waypoint) {
                stair_waypoint=waypoint;
                launch=0;
            }
            const int riser=x-138;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const auto *stairs=floor && floor->owner && floor->owner->actorID==153 ? floor->owner : nullptr;
            if(stairs && player->mPosX>(riser+8)*4096 &&
               std::abs(player->mPosY-y*4096)<10*4096) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky stairs] tread tick=%llu height=%d uid=%u x=%d\n",
                    static_cast<unsigned long long>(tick),y,unsigned(stairs->uniqueID),player->mPosX);
            }
            const bool on_lower_tread=stairs && std::abs(player->mPosY-(y-250)*4096)<10*4096;
            if(on_lower_tread && player->mPosX>=(riser-114)*4096 &&
               (!launch || tick-launch>=65) &&
               ((!std::strcmp(state,"St_Walk_Main") && player->mHorzSpeed>=0x7000) ||
                   !std::strcmp(state,"St_OnWall_Main"))) {
                launch=tick;
                std::fprintf(stderr,"[native Sky stairs] jump tick=%llu height=%d player=%d,%d,%d speed=%d\n",
                    static_cast<unsigned long long>(tick),y,player->mPosX,player->mPosY,player->mPosZ,player->mHorzSpeed);
            }
            const double angle=std::atan2(450.0*4096.0,std::clamp(dz,-75.0*4096.0,75.0*4096.0))
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            const bool climbing=!std::strcmp(state,"St_LedgeHang_Main");
            const bool jump_held=climbing ? tick%12<6 : launch && tick-launch<32;
            ntr::input_test_controls(true,jump_held ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*32767),static_cast<int16_t>(-std::cos(angle)*32767));
            return true;
        }
        // Run straight onto the arrow ramp without interrupting the approach mid-slope.
        if(level==39 && ((x==5700 && y==2789 && z==-875) || (x==6900 && y==4240 && z==-1050)) && jump==0 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS") && horizontal>=radius*4096.0) {
            const double ramp_dz=x==6900 && player->mPosX<6400*4096 ? -875.0*4096.0-player->mPosZ : dz;
            const double angle=std::atan2(dx,ramp_dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            ntr::input_test_controls(true,0,static_cast<int16_t>(std::sin(angle)*32767),
                static_cast<int16_t>(-std::cos(angle)*32767));
            return true;
        }
        // Keep the normal climb and drop inputs separate from the first lift ride.
        if(level==39 && x==680 && y==2370 && z==-883 && jump==2 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static bool caught_stone=false, crossed_stone=false;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const int px=player->mPosX;
            const bool hanging=!std::strcmp(state,"St_LedgeHang_Main");
            if(hanging && px>1600*4096 && px<1720*4096) caught_stone=true;
            if(caught_stone && floor && !floor->owner && !hanging && px<1645*4096 && px>890*4096 &&
               std::abs(player->mPosY-2471*4096)<12*4096 && !crossed_stone) {
                crossed_stone=true;
                std::fprintf(stderr,"[native Sky path lift] first block top tick=%llu\n",tick);
            }
            if(crossed_stone && floor && floor->owner && floor->owner->actorID==157 && px<890*4096) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky path lift] reboard tick=%llu uid=%u x=%d\n",
                    tick,unsigned(floor->owner->uniqueID),px);
            }
            const double angle=std::atan2(-450.0*4096.0,std::clamp(dz,-70.0*4096.0,70.0*4096.0))
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=caught_stone && px>790*4096 ? 32767 : 0;
            ntr::input_test_controls(true,hanging && caught_stone && tick%12<6 ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // Jump onto the first wood block, then drop onto the westbound lift.
        if(level==39 && x==20 && y==2370 && z==-883 && jump==2 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static uint64_t launched=0;
            static bool on_wood=false;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const bool on_lift=floor && floor->owner && floor->owner->actorID==157;
            const bool hanging=!std::strcmp(state,"St_LedgeHang_Main");
            const int px=player->mPosX/4096;
            if(!launched && on_lift && px<=510 &&
               (!std::strcmp(state,"St_Walk_Main") || !std::strcmp(state,"St_Wait_Main"))) {
                launched=tick;
                std::fprintf(stderr,"[native Sky path lift] wood jump tick=%llu x=%d\n",tick,px);
            }
            if(!on_wood && launched && floor && !floor->owner && !hanging &&
               px>78 && px<278 && std::abs(player->mPosY-2571*4096)<12*4096) {
                on_wood=true;
                std::fprintf(stderr,"[native Sky path lift] wood top tick=%llu x=%d\n",tick,px);
            }
            if(on_wood && on_lift && px<78) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky path lift] wood reboard tick=%llu uid=%u x=%d\n",
                    tick,unsigned(floor->owner->uniqueID),px);
            }
            const bool brake=launched && !on_wood && !hanging && px<210;
            const double angle=std::atan2((brake ? 450.0 : -450.0)*4096.0,
                std::clamp(dz,-70.0*4096.0,70.0*4096.0))-GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=px<590 && px>-45 ? (on_wood ? 32767 : 22000) : 0;
            const bool jump_held=hanging ? tick%12<6 : launched && tick-launched<28;
            ntr::input_test_controls(true,jump_held ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // Request the next jump during Land, before reaching the second wood face.
        if(level==39 && x==-580 && y==2370 && z==-883 && jump==2 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static uint64_t launched=0;
            static bool on_wood=false;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const bool on_lift=floor && floor->owner && floor->owner->actorID==157;
            const bool hanging=!std::strcmp(state,"St_LedgeHang_Main");
            const int px=player->mPosX/4096;
            if(!launched && on_lift && px<0 && px>-275 &&
               (!std::strcmp(state,"St_Land_Main") || !std::strcmp(state,"St_Walk_Main"))) {
                launched=tick;
                std::fprintf(stderr,"[native Sky path lift] second wood jump tick=%llu x=%d\n",tick,px);
            }
            if(!on_wood && launched && floor && !floor->owner && !hanging &&
               px>-522 && px<-322 && std::abs(player->mPosY-2571*4096)<12*4096) {
                on_wood=true;
                std::fprintf(stderr,"[native Sky path lift] second wood top tick=%llu x=%d\n",tick,px);
            }
            if(on_wood && on_lift && px<-522) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky path lift] second wood reboard tick=%llu uid=%u x=%d\n",
                    tick,unsigned(floor->owner->uniqueID),px);
            }
            const bool brake=launched && !on_wood && !hanging && px<-410;
            const double angle=std::atan2((brake ? 450.0 : -450.0)*4096.0,
                std::clamp(dz,-70.0*4096.0,70.0*4096.0))-GetAngleToCamera(0)*6.283185307179586/65536.0;
            auto *lift=on_wood ? dActor_c::FindWithActorID(157,nullptr) : nullptr;
            static bool deck_under_exit=false;
            if(lift && lift->mPosX<=-220*4096) deck_under_exit=true;
            const int stick=on_wood ? (deck_under_exit && px>-595 ? 15000 : 0) : 22000;
            const bool jump_held=hanging ? tick%12<6 : launched && tick-launched<22;
            ntr::input_test_controls(true,jump_held ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // Backflip onto the taller blocks using the lift's westward carry.
        const bool final_lift_block=x==-2600 && y==2011;
        if(level==39 && ((x==-1490 && y==2370) || final_lift_block) && z==-883 && jump==2 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static unsigned flip_waypoint=~0u;
            static bool launched=false, on_wood=false, deck_under_exit=false;
            if(flip_waypoint!=waypoint) {
                flip_waypoint=waypoint;
                launched=on_wood=deck_under_exit=false;
            }
            const int offset=final_lift_block ? -800 : 0;
            const char *name=final_lift_block ? "final" : "tall";
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const bool on_lift=floor && floor->owner && floor->owner->actorID==157;
            const bool hanging=!std::strcmp(state,"St_LedgeHang_Main");
            const int px=player->mPosX/4096;
            const auto steer=[&](double world_x,int stick) {
                const double angle=std::atan2(world_x*4096.0,std::clamp(dz,-70.0*4096.0,70.0*4096.0))
                    -GetAngleToCamera(0)*6.283185307179586/65536.0;
                sx=static_cast<int16_t>(std::sin(angle)*stick);
                sy=static_cast<int16_t>(-std::cos(angle)*stick);
            };
            if(!launched && player->mState==&data_ov002_0211052c) {
                launched=true;
                std::fprintf(stderr,"[native Sky path lift] %s wood backflip tick=%llu x=%d\n",name,tick,px);
            }
            if(!on_wood && launched && floor && !floor->owner && !hanging &&
               px>-1422+offset && px<-1222+offset && std::abs(player->mPosY-2671*4096)<12*4096) {
                on_wood=true;
                std::fprintf(stderr,"[native Sky path lift] %s wood top tick=%llu x=%d\n",name,tick,px);
            }
            if(on_wood && final_lift_block && floor && !floor->owner && !hanging && px<-2450 &&
               px>-3800 && std::abs(player->mPosY-y*4096)<12*4096) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky path lift] far bank tick=%llu x=%d\n",tick,px);
            } else if(on_wood && final_lift_block) {
                if(px>-2590) steer(-450,20000);
            } else if(on_wood && on_lift && px<-1422) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky path lift] tall wood reboard tick=%llu uid=%u x=%d\n",
                    tick,unsigned(floor->owner->uniqueID),px);
            } else if(on_wood) {
                auto *lift=dActor_c::FindWithActorID(157,nullptr);
                if(lift && lift->mPosX<=-1190*4096) deck_under_exit=true;
                if(deck_under_exit && px>-1490) steer(-450,15000);
            } else if(hanging) {
                buttons=tick%12<6 ? 2 : 0;
            } else if(launched && player->mIsAirborne) {
                if(player->mPosY>2480*4096 && px>-1300+offset) steer(-450,22000);
                if(px<-1330+offset) steer(450,20000);
            } else if(!launched && on_lift && px<=-820+offset) {
                const bool east=std::abs(static_cast<int16_t>(player->mAngleY-0x4000))<1800;
                if(!east) steer(450,9000);
                else if(px<=-970+offset && player->mHorzSpeed==0)
                    buttons=!std::strcmp(state,"St_Crouch_Main") ? 0x102 : 0x100;
            }
            ntr::input_test_controls(true,buttons,sx,sy);
            return true;
        }
        // Wait off the Sky Star Switch until its original timeout rearms it.
        if(level==39 && x==-4140 && y==-2400 && z==-670 && jump==0 &&
           horizontal<radius*4096.0) {
            auto *sw=static_cast<daObjSwitch_c *>(dActor_c::FindWithActorID(12,nullptr));
            if(sw && sw->aliveState==1 && sw->mState==0) {
                ++waypoint;
                settle_until=tick+20;
                std::fprintf(stderr,"[native Sky Star Switch] rearmed tick=%llu\n",
                    static_cast<unsigned long long>(tick));
            }
            ntr::input_test_controls(true,0,0,0);
            return true;
        }
        if(level==39 && x==565 && y==-1420 && z==-800 && jump==0) {
            static uint64_t takeoff=0;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            if(floor && floor->owner && floor->owner->actorID==149) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky vertical seesaw] landed tick=%llu uid=%u\n",
                    static_cast<unsigned long long>(tick),unsigned(floor->owner->uniqueID));
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            if(!takeoff && grounded && player->mPosX<=1200*4096 &&
               player->mPosX>=1120*4096 && player->mHorzSpeed>=0x13000 &&
               std::abs(static_cast<int16_t>(player->mAngleY-0xc000))<4000) {
                takeoff=tick;
                std::fprintf(stderr,"[native Sky vertical seesaw] takeoff tick=%llu x=%d z=%d\n",
                    static_cast<unsigned long long>(tick),int(player->mPosX),int(player->mPosZ));
            }
            const double angle=std::atan2(-450.0*4096.0,std::clamp(dz,-100.0*4096.0,100.0*4096.0))
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=player->mPosX>710*4096 ? 32767 : 0;
            ntr::input_test_controls(true,takeoff && tick-takeoff<30 ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // Opt-in Sky wheel replay. Leave the cart near the top of its
        // westward arc and accept a native ledge climb onto the stone.
        if(level==39 && x==-2680 && y==-1300 && z==-769 && jump==0) {
            static bool running=false;
            static uint64_t launch=0;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const auto *cart=floor ? floor->owner : nullptr;
            if(running && floor && !cart && player->mPosX<-2500*4096 &&
               std::abs(player->mPosY-y*4096)<25*4096 && horizontal<radius*4096.0) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky wheel] west ledge tick=%llu\n",
                    static_cast<unsigned long long>(tick));
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            if(cart && cart->actorID==151 && !launch) {
                if(!running && cart->mPosX<-1890*4096 && cart->mPosY>-1010*4096 &&
                   !std::strcmp(state,"St_Wait_Main"))running=true;
                if(running && player->mHorzSpeed>=0xc000 &&
                   std::abs(static_cast<int16_t>(player->mAngleY-0xc000))<3200) {
                    launch=tick;
                    std::fprintf(stderr,"[native Sky wheel] west jump tick=%llu x=%d y=%d\n",
                        static_cast<unsigned long long>(tick),int(player->mPosX),int(player->mPosY));
                }
            }
            const double angle=std::atan2(-450.0*4096.0,std::clamp(dz,-80.0*4096.0,80.0*4096.0))
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=running && player->mPosX>-2710*4096 ? 32767 : 0;
            ntr::input_test_controls(true,launch && tick-launch<30 ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        if(level==39 && x==-1280 && y==-1300 && z==-769 && jump==0) {
            static uint64_t launch=0;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const auto *owner=floor ? floor->owner : nullptr;
            if(owner && owner->actorID==151) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky wheel] boarded tick=%llu uid=%u\n",
                    static_cast<unsigned long long>(tick),unsigned(owner->uniqueID));
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            if(!launch && owner && owner->actorID==149 && player->mPosX<-680*4096 &&
               player->mHorzSpeed>=0x18000 &&
               std::abs(static_cast<int16_t>(player->mAngleY-0xc000))<3200) {
                launch=tick;
                std::fprintf(stderr,"[native Sky wheel] seesaw takeoff tick=%llu x=%d\n",
                    static_cast<unsigned long long>(tick),int(player->mPosX));
            }
            const double angle=std::atan2(-450.0*4096.0,std::clamp(dz,-120.0*4096.0,120.0*4096.0))
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=player->mPosX>-1090*4096 ? 32767 : 0;
            ntr::input_test_controls(true,launch && tick-launch<32 ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // Opt-in route across the long seesaw. Carry the boarding momentum
        // past the hinge and step down to the lower stone platform.
        if(level==39 && x==-1190 && y==-2400 && z==-800 && jump==0) {
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            if(floor && !floor->owner && player->mPosX<-1000*4096 &&
               std::abs(player->mPosY-y*4096)<30*4096 && horizontal<radius*4096.0) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky vertical seesaw] far platform tick=%llu\n",
                    static_cast<unsigned long long>(tick));
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            const double angle=std::atan2(-450.0*4096.0,std::clamp(dz,-120.0*4096.0,120.0*4096.0))
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=player->mPosX>-1040*4096 ? 32767 : 0;
            ntr::input_test_controls(true,0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // Opt-in Sky disc dismount. Ride past the center hazard before
        // taking a westbound run-up to the stone walkway.
        if(level==39 && x==2880 && y==-1440 && z==-1789 && jump==0) {
            static unsigned rider=0;
            static bool running=false;
            static uint64_t launch=0;
            if(rider!=player->uniqueID) {
                rider=player->uniqueID;
                running=false;
                launch=0;
            }
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const bool onDisc=floor && floor->owner && floor->owner->actorID==156;
            const int playerX=player->mPosX;
            const int playerZ=player->mPosZ;
            if(launch && grounded && !onDisc && playerX<3050*4096 &&
               std::abs(player->mPosY-y*4096)<50*4096 && horizontal<radius*4096.0) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky disc] far walkway tick=%llu\n",
                    static_cast<unsigned long long>(tick));
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            if(onDisc && !running && !std::strcmp(state,"St_Wait_Main") &&
               playerX<3880*4096 && playerZ>-1780*4096) {
                running=true;
                std::fprintf(stderr,"[native Sky disc] west run-up tick=%llu\n",
                    static_cast<unsigned long long>(tick));
            }
            if(!launch && running && onDisc && playerX<=3520*4096 &&
               player->mHorzSpeed>=0x10000 &&
               std::abs(static_cast<int16_t>(player->mAngleY-0xc000))<4500) {
                launch=tick;
                std::fprintf(stderr,"[native Sky disc] west takeoff tick=%llu x=%d z=%d\n",
                    static_cast<unsigned long long>(tick),playerX,playerZ);
            }
            const double angle=std::atan2(-450.0*4096.0,std::clamp(dz,-160.0*4096.0,160.0*4096.0))
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=running && playerX>2980*4096 ? 32767 : 0;
            ntr::input_test_controls(true,launch && tick-launch<30 ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // Transfer between the two western discs when the outer rim is aligned.
        if(level==39 && x==-5910 && y==1990 && z==-1090 && jump==2 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static bool running=false;
            static uint64_t launch=0;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const auto *disc=floor && floor->owner && floor->owner->actorID==156 ? floor->owner : nullptr;
            const bool on_first=disc && disc->mPosX>-5000*4096 && disc->mPosY>0;
            const int px=player->mPosX;
            const int pz=player->mPosZ;
            if(launch && disc && disc->mPosX<-6000*4096) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky west discs] landed tick=%llu uid=%u x=%d z=%d\n",
                    tick,unsigned(disc->uniqueID),px,pz);
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            if(!running && on_first && !std::strcmp(state,"St_Wait_Main") &&
               px<-4900*4096 && pz>-1620*4096 && pz<-1140*4096) {
                running=true;
                std::fprintf(stderr,"[native Sky west discs] run-up tick=%llu x=%d z=%d\n",tick,px,pz);
            }
            if(!launch && running && on_first && px<=-5230*4096 &&
               player->mHorzSpeed>=0x9000 && std::abs(static_cast<int16_t>(player->mPrevAngleY-0xc000))<5200) {
                launch=tick;
                std::fprintf(stderr,"[native Sky west discs] jump tick=%llu x=%d z=%d speed=%d\n",
                    tick,px,pz,player->mHorzSpeed);
            }
            const double angle=std::atan2(-530.0*4096.0,std::clamp(dz,-130.0*4096.0,130.0*4096.0))
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=running && px>-5780*4096 ? 32767 : 0;
            ntr::input_test_controls(true,launch && tick-launch<34 ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // Grab the pole from the rotating deck and climb with normal stick input.
        if(level==39 && x==-6309 && y==2000 && z==-883 && (jump==2 || jump==3) &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static uint64_t launch=0;
            static uint64_t tip_release=0, dismount_tick=0;
            static bool attached=false, reported_top=false;
            if(!std::strcmp(state,"St_Climb_Main") || !std::strcmp(state,"St_Headstand_Main")) {
                dCc_c *attachment=nullptr;
                std::memcpy(&attachment,&player->unk_37c,sizeof(attachment));
                if(attachment) {
                    auto *pole=dActor_c::FindWithActorID(287,nullptr);
                    while(pole && pole->uniqueID!=attachment->GetOwnerID())
                        pole=dActor_c::FindWithActorID(287,pole);
                    if(pole && pole->mPosX<-6000*4096) {
                        if(!attached) {
                            attached=true;
                            std::fprintf(stderr,"[native Sky west pole] attached tick=%llu uid=%u height=%d\n",
                                tick,unsigned(pole->uniqueID),int(player->mAttachOffsetY));
                        }
                        if(!reported_top && player->mAttachOffsetY>=1880*4096) {
                            reported_top=true;
                            std::fprintf(stderr,"[native Sky west pole] top tick=%llu uid=%u height=%d\n",
                                tick,unsigned(pole->uniqueID),int(player->mAttachOffsetY));
                        }
                        const bool tipped=!std::strcmp(state,"St_Headstand_Main");
                        if(jump==3 && tipped) {
                            if(!dismount_tick && player->mStateStep==3) {
                                const auto turn=static_cast<int16_t>(0x4000-player->mAngleY);
                                if(std::abs(turn)>650) {
                                    const int stick=std::clamp(turn*18,-32767,32767);
                                    ntr::input_test_controls(true,0,static_cast<int16_t>(stick),0);
                                    return true;
                                }
                                dismount_tick=tick;
                                std::fprintf(stderr,"[native Sky west pole] dismount input tick=%llu yaw=%d\n",
                                    tick,int(player->mAngleY));
                            }
                            ntr::input_test_controls(true,dismount_tick && tick-dismount_tick<34 ? 2 : 0,0,0);
                            return true;
                        }
                        if(jump==3 && !tip_release && player->mAttachOffsetY>=1890*4096)
                            tip_release=tick;
                        if(tip_release && tick-tip_release<12) {
                            ntr::input_test_controls(true,0,0,0);
                            return true;
                        }
                        ntr::input_test_controls(true,0,0,tipped ? 0 : 32767);
                        return true;
                    }
                }
            }
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            if(dismount_tick) {
                const int px=player->mPosX;
                const bool on_walkway=floor && !floor->owner && px>-5840*4096 && px<-4309*4096 &&
                    std::abs(player->mPosY-3711*4096)<10*4096 && player->mPosZ>-1230*4096 && player->mPosZ<-530*4096;
                if(on_walkway) {
                    ++waypoint;
                    std::fprintf(stderr,"[native Sky west pole] walkway tick=%llu x=%d z=%d\n",
                        tick,px,player->mPosZ);
                    ntr::input_test_controls(true,0,0,0);
                    return true;
                }
                const double angle=std::atan2(470.0*4096.0,std::clamp(dz,-100.0*4096.0,100.0*4096.0))
                    -GetAngleToCamera(0)*6.283185307179586/65536.0;
                const int stick=px<-5600*4096 ? 25000 : 0;
                ntr::input_test_controls(true,tick-dismount_tick<34 ? 2 : 0,
                    static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
                return true;
            }
            const bool on_disc=floor && floor->owner && floor->owner->actorID==156 && floor->owner->mPosX<-6000*4096;
            if(on_disc && horizontal<240*4096.0 && (!launch || tick-launch>75) &&
               (!std::strcmp(state,"St_Walk_Main") || !std::strcmp(state,"St_Wait_Main"))) {
                launch=tick;
                std::fprintf(stderr,"[native Sky west pole] jump tick=%llu distance=%.1f\n",tick,horizontal/4096.0);
            }
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=horizontal>200*4096.0 ? 25000 : horizontal>65*4096.0 ? 15000 : 0;
            ntr::input_test_controls(true,launch && tick-launch<30 ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // Board the first upper extender while its deck moves east past the bank.
        if(level==39 && x==-4050 && y==3660 && z==-883 && jump==2 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static uint64_t launch=0;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            auto *deck=dActor_c::FindWithActorID(155,nullptr);
            while(deck && deck->mPosX>-3600*4096) deck=dActor_c::FindWithActorID(155,deck);
            const int px=player->mPosX;
            if(launch && deck && floor && floor->owner==deck) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky upper extending] boarded tick=%llu uid=%u x=%d\n",
                    tick,unsigned(deck->uniqueID),px);
            } else if(!launch && deck && floor && !floor->owner && px>-4520*4096 &&
                      std::abs(dz)<110*4096.0 && deck->mPosX>=-4330*4096 &&
                      deck->mPosX<=-3970*4096 && deck->mPosX>deck->mPrevPosX &&
                      (!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main"))) {
                launch=tick;
                std::fprintf(stderr,"[native Sky upper extending] jump tick=%llu uid=%u x=%d deck_x=%d\n",
                    tick,unsigned(deck->uniqueID),px,deck->mPosX);
            }
            const double angle=launch ? std::atan2(470.0*4096.0,std::clamp(dz,-130.0*4096.0,130.0*4096.0)) :
                std::atan2(-4460.0*4096.0-px,dz);
            const double stick_angle=angle-GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=launch ? (px<-4070*4096 ? 26000 : 0) :
                (std::hypot(-4460.0*4096.0-px,dz)>60*4096.0 ? 15500 : 0);
            ntr::input_test_controls(true,launch && tick-launch<24 ? 2 : 0,
                static_cast<int16_t>(std::sin(stick_angle)*stick),static_cast<int16_t>(-std::cos(stick_angle)*stick));
            return true;
        }
        // Use the short pole to cross between the two upper moving decks.
        if(level==39 && x==-3247 && y==3150 && z==-883 && jump==2 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static uint64_t tip_release=0, dismount=0;
            static bool attached=false;
            const bool climbing=!std::strcmp(state,"St_Climb_Main");
            const bool headstand=!std::strcmp(state,"St_Headstand_Main");
            if(climbing || headstand) {
                dCc_c *attachment=nullptr;
                std::memcpy(&attachment,&player->unk_37c,sizeof(attachment));
                const auto *pole=attachment ? dActor_c::FindWithID(attachment->GetOwnerID()) : nullptr;
                if(pole && pole->actorID==287 && pole->mPosX==x*4096) {
                    if(!attached) {
                        attached=true;
                        std::fprintf(stderr,"[native Sky middle pole] attached tick=%llu uid=%u height=%d\n",
                            tick,unsigned(pole->uniqueID),int(player->mAttachOffsetY));
                    }
                    if(climbing) {
                        if(!tip_release && player->mAttachOffsetY>=640*4096) tip_release=tick;
                        ntr::input_test_controls(true,0,0,tip_release && tick-tip_release<12 ? 0 : 32767);
                        return true;
                    }
                    if(!dismount && player->mStateStep==3) {
                        const auto turn=static_cast<int16_t>(0x4000-player->mAngleY);
                        if(std::abs(turn)>650) {
                            ntr::input_test_controls(true,0,static_cast<int16_t>(std::clamp(turn*18,-32767,32767)),0);
                            return true;
                        }
                        auto *deck=dActor_c::FindWithActorID(155,nullptr);
                        while(deck && deck->mPosX<-3200*4096) deck=dActor_c::FindWithActorID(155,deck);
                        if(deck && deck->mPosX<=-2300*4096 && deck->mPosX<=deck->mPrevPosX) {
                            dismount=tick;
                            std::fprintf(stderr,"[native Sky middle pole] jump to second deck tick=%llu uid=%u\n",
                                tick,unsigned(deck->uniqueID));
                        }
                    }
                    ntr::input_test_controls(true,dismount && tick-dismount<30 ? 2 : 0,0,0);
                    return true;
                }
            }
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const auto *deck=floor && floor->owner && floor->owner->actorID==155 ? floor->owner : nullptr;
            const int px=player->mPosX;
            if(dismount && deck && deck->mPosX>-3200*4096) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky middle pole] second deck tick=%llu uid=%u x=%d\n",
                    tick,unsigned(deck->uniqueID),px);
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            const bool braking_for_pole=!dismount && px>=-3290*4096;
            const double angle=std::atan2((braking_for_pole ? -450.0 : 450.0)*4096.0,
                std::clamp(dz,-95.0*4096.0,95.0*4096.0))
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=dismount ? (px<-2530*4096 ? 25000 : 0) :
                (px>-4070*4096 ? 24000 : 0);
            ntr::input_test_controls(true,dismount && tick-dismount<30 ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // Start the upper-bank jump with a short run-up as the deck extends.
        if(level==39 && x==-1620 && y==3711 && z==-660 && jump==2 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static uint64_t launch=0;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const auto *deck=floor && floor->owner && floor->owner->actorID==155 &&
                floor->owner->mPosX>-3200*4096 ? floor->owner : nullptr;
            const int px=player->mPosX;
            const int pz=player->mPosZ;
            if(launch && floor && !floor->owner && px>-2000*4096 &&
               px<-750*4096 && std::abs(player->mPosY-y*4096)<8*4096 &&
               pz>-1120*4096 && pz<-550*4096) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky upper bank] landed tick=%llu x=%d z=%d\n",tick,px,pz);
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            const bool running=deck && !launch && px>=-2300*4096 && deck->mPosX>=deck->mPrevPosX;
            if(running && px>=-2180*4096 && player->mHorzSpeed>=0x9000 &&
               std::abs(static_cast<int16_t>(player->mPrevAngleY-0x4000))<4900) {
                launch=tick;
                std::fprintf(stderr,"[native Sky upper bank] jump tick=%llu uid=%u x=%d z=%d\n",
                    tick,unsigned(deck->uniqueID),px,pz);
            }
            const bool braking=launch && px>-1660*4096;
            const double angle=std::atan2((braking ? -360.0 : 360.0)*4096.0,
                std::clamp(dz,-155.0*4096.0,155.0*4096.0))
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=running || launch ? (braking ? 11500 : 26000) : 0;
            ntr::input_test_controls(true,launch && tick-launch<27 ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // Time a running jump through the opening at the coin ledge so the
        // descending cart is near the west end of its arc at landing.
        if(level==39 && x==2650 && y==4590 && z==-990 && jump==2 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static unsigned target_cart=0;
            static uint64_t launch=0;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            if(launch && floor && floor->owner && floor->owner->actorID==151 &&
               floor->owner->mPosZ==z*4096) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky upper wheel] boarded tick=%llu uid=%u x=%d y=%d\n",
                    tick,unsigned(floor->owner->uniqueID),int(player->mPosX),int(player->mPosY));
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            if(!target_cart && floor && !floor->owner && !std::strcmp(state,"St_Wait_Main")) {
                for(auto *cart=dActor_c::FindWithActorID(151,nullptr);cart;cart=dActor_c::FindWithActorID(151,cart)) {
                    if(cart->mPosZ==z*4096 && cart->mPosX>=2780*4096 &&
                       cart->mPosX<=2845*4096 && cart->mPosY>=4850*4096 &&
                       cart->mPosY<4950*4096 && cart->mPosY<cart->mPrevPosY) {
                        target_cart=cart->uniqueID;
                        std::fprintf(stderr,"[native Sky upper wheel] run-up tick=%llu uid=%u x=%d y=%d\n",
                            tick,target_cart,int(cart->mPosX),int(cart->mPosY));
                        break;
                    }
                }
            }
            const int px=player->mPosX;
            if(target_cart && !launch && floor && !floor->owner && px>=2055*4096 &&
               player->mHorzSpeed>=0x10000) {
                launch=tick;
                std::fprintf(stderr,"[native Sky upper wheel] jump tick=%llu uid=%u x=%d\n",tick,target_cart,px);
            }
            const double angle=std::atan2(500.0*4096.0,std::clamp(dz,-75.0*4096.0,75.0*4096.0))
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=target_cart && px<2670*4096 ? 32767 : 0;
            ntr::input_test_controls(true,launch && tick-launch<32 ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // Run west near the crest of the first high wheel. The next wheel's
        // lower-right cart rises into the jump path as both axles turn.
        if(level==39 && x==2460 && y==5260 && z==-985 && jump==2 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static bool running=false;
            static uint64_t launch=0;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const auto *cart=floor && floor->owner && floor->owner->actorID==151 ? floor->owner : nullptr;
            const int px=player->mPosX;
            if(launch && cart && cart->mPosZ==z*4096) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky high wheel transfer] boarded tick=%llu uid=%u x=%d y=%d\n",
                    tick,unsigned(cart->uniqueID),px,int(player->mPosY));
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            if(cart && cart->mPosZ==-990*4096) {
                if(!running && cart->mPosX<=3135*4096 && cart->mPosX>=3060*4096 &&
                   cart->mPosY>=4965*4096 && cart->mPosX<cart->mPrevPosX) {
                    running=true;
                    std::fprintf(stderr,"[native Sky high wheel transfer] run-up tick=%llu uid=%u x=%d\n",
                        tick,unsigned(cart->uniqueID),px);
                }
                if(running && !launch && px<=2995*4096 && player->mHorzSpeed>=0x14000 &&
                   std::abs(static_cast<int16_t>(player->mPrevAngleY-0xc000))<3000) {
                    launch=tick;
                    std::fprintf(stderr,"[native Sky high wheel transfer] jump tick=%llu x=%d y=%d\n",
                        tick,px,int(player->mPosY));
                }
            }
            const bool brake=launch && px<=2660*4096;
            const bool heading_west=std::abs(static_cast<int16_t>(player->mPrevAngleY-0xc000))<5000;
            const double angle=std::atan2((brake ? 500.0 : -500.0)*4096.0,
                std::clamp(dz,-65.0*4096.0,65.0*4096.0))
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=running && (!brake || (heading_west && player->mHorzSpeed>0x2000)) ? 32767 : 0;
            ntr::input_test_controls(true,launch && tick-launch<32 ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // Leave the second high wheel on its upper westbound arc.
        if(level==39 && x==970 && y==5696 && z==-985 && jump==2 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static bool running=false;
            static uint64_t launch=0;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const auto *cart=floor && floor->owner && floor->owner->actorID==151 ? floor->owner : nullptr;
            const int px=player->mPosX;
            const int pz=player->mPosZ;
            if(launch && floor && !floor->owner && px>370*4096 && px<1320*4096 &&
               pz>-1200*4096 && pz<-760*4096 && std::abs(player->mPosY-y*4096)<8*4096) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky upper west ledge] landed tick=%llu x=%d z=%d\n",tick,px,pz);
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            if(cart && cart->mPosZ==z*4096) {
                if(!running && cart->mPosX<=2080*4096 && cart->mPosY>=5820*4096 &&
                   cart->mPosX<cart->mPrevPosX) {
                    running=true;
                    std::fprintf(stderr,"[native Sky upper west ledge] run-up tick=%llu uid=%u x=%d\n",
                        tick,unsigned(cart->uniqueID),px);
                }
                if(running && !launch && px<=1860*4096 && player->mHorzSpeed>=0xa000 &&
                   std::abs(static_cast<int16_t>(player->mPrevAngleY-0xc000))<3000) {
                    launch=tick;
                    std::fprintf(stderr,"[native Sky upper west ledge] jump tick=%llu x=%d y=%d\n",
                        tick,px,int(player->mPosY));
                }
            }
            const bool brake=launch && px<=1160*4096;
            const bool heading_west=std::abs(static_cast<int16_t>(player->mPrevAngleY-0xc000))<5000;
            const double angle=std::atan2((brake ? 500.0 : -500.0)*4096.0,
                std::clamp(dz,-70.0*4096.0,70.0*4096.0))
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=running && (!brake || (heading_west && player->mHorzSpeed>0x2000)) ? 32767 : 0;
            ntr::input_test_controls(true,launch && tick-launch<32 ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // Use ordinary held jumps on the final authored stairs.
        if(level==39 && x==343 && z==-5625 && y==6496 && jump==2 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static uint64_t stair_jump=0;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const int pz=player->mPosZ/4096;
            const int py=player->mPosY/4096;
            if(grounded && py>=6490 && pz<=-5600 && std::abs(dx)<80*4096.0) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky final stairs] landed tick=%llu y=%d z=%d\n",tick,py,pz);
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            const int riser=py<5946 ? -4385 : py<6046 ? -4585 : py<6146 ? -4785 :
                py<6246 ? -4985 : py<6346 ? -5381 : -5566;
            if(grounded && pz<=riser+125 && py<6490 && (!stair_jump || tick-stair_jump>=42) &&
               std::abs(dx)<90*4096.0) {
                stair_jump=tick;
                std::fprintf(stderr,"[native Sky final stairs] jump tick=%llu y=%d z=%d\n",tick,py,pz);
            }
            const double angle=std::atan2(std::clamp(dx,-75.0*4096.0,75.0*4096.0),-420.0*4096.0)
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            ntr::input_test_controls(true,stair_jump && tick-stair_jump<28 ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*23000),static_cast<int16_t>(-std::cos(angle)*23000));
            return true;
        }
        // Brake at the rim, then let Mario drop through the center of the pipe.
        if(level==39 && x==343 && z==-5889 && y==6646 && jump==2 &&
           std::getenv("SM64DS_PC_TEST_SKY_WHOMP_CROSS")) {
            static bool approached=false;
            if(!approached) {
                approached=true;
                std::fprintf(stderr,"[native Sky final pipe] approach tick=%llu x=%d z=%d\n",
                    tick,int(player->mPosX),int(player->mPosZ));
            }
            const double speed=(std::max)(0.0,player->mHorzSpeed/4096.0);
            const bool north=std::abs(static_cast<int16_t>(player->mPrevAngleY-0x8000))<0x3000;
            const double stop_distance=(std::max)(0.0,speed*speed/(2.0*0xd00/4096.0)-speed/2.0);
            const double error=dz/4096.0+(north ? stop_distance : -stop_distance);
            const double angle=std::atan2(std::clamp(dx,-75.0*4096.0,75.0*4096.0),
                (error>0 ? 380.0 : -380.0)*4096.0)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            const bool countersteer=speed>4 && (north == (error>0));
            const int stick=countersteer ? 32767 : std::abs(error)>15 ? 10800 : 0;
            ntr::input_test_controls(true,0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // Opt-in Sky disc replay. Run from the upper walkway and brake over
        // the east half of the disc before the center Amp.
        if(level==39 && x==4320 && y==-1400 && z==-1850 && jump==0) {
            static uint64_t launch=0;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            if(floor && floor->owner && floor->owner->actorID==156) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky disc] landed tick=%llu uid=%u\n",
                    static_cast<unsigned long long>(tick),unsigned(floor->owner->uniqueID));
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            if(!launch && grounded && player->mPosX<=5150*4096 &&
               player->mPosX>=4950*4096 && player->mHorzSpeed>=0x13000 &&
               std::abs(static_cast<int16_t>(player->mAngleY-0xc000))<3500) {
                launch=tick;
                std::fprintf(stderr,"[native Sky disc] takeoff tick=%llu x=%d speed=%d\n",
                    static_cast<unsigned long long>(tick),int(player->mPosX),int(player->mHorzSpeed));
            }
            const double angle=std::atan2(-550.0*4096.0,std::clamp(dz,-100.0*4096.0,100.0*4096.0))
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=player->mPosX>4490*4096 ? 32767 : 0;
            ntr::input_test_controls(true,launch && tick-launch<30 ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // Opt-in Sky route: jump both cutouts along the hinge line.
        if(level==39 && y==-4000 && z==0 && (x==-720 || x==770 || x==1350) && jump==0) {
            static unsigned sky_jump_waypoint=~0u;
            static uint64_t launch=0;
            if(sky_jump_waypoint!=waypoint) {
                sky_jump_waypoint=waypoint;
                launch=0;
            }
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const bool onSeesaw=floor && floor->owner && floor->owner->actorID==150;
            const bool bank=x==1350;
            const int landing_x=x==-720 ? -770 : x==770 ? 550 : 1210;
            const bool arrived=grounded && (bank ? !onSeesaw : onSeesaw && launch && tick-launch>12) &&
                player->mPosX>=landing_x*4096 && horizontal<radius*4096.0;
            if(arrived) {
                ++waypoint;
                std::fprintf(stderr,"[native Sky seesaw] landed x=%d tick=%llu\n",x,
                    static_cast<unsigned long long>(tick));
                if(bank) {
                    settle_until=tick+20;
                    ntr::input_test_controls(true,0,0,0);
                    return true;
                }
            }
            const bool eastbound=std::abs(static_cast<int16_t>(player->mAngleY-0x4000))<3500;
            const int takeoff_x=x==-720 ? -1235 : x==770 ? 140 : 875;
            if(!launch && onSeesaw && eastbound && player->mPosX>=takeoff_x*4096 &&
               player->mHorzSpeed>=0x11000) {
                launch=tick;
                std::fprintf(stderr,"[native Sky seesaw] takeoff x=%d speed=%d tick=%llu\n",
                    int(player->mPosX),int(player->mHorzSpeed),static_cast<unsigned long long>(tick));
            }
            const uint16_t input=!arrived && launch && tick-launch<30 ? 2 : 0;
            const double steer_z=std::clamp(dz,-140.0*4096.0,140.0*4096.0);
            const double angle=std::atan2(410.0*4096.0,steer_z)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=dx>28*4096 || arrived || (!bank && !launch) ? 32767 : 0;
            ntr::input_test_controls(true,input,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        // The Sky replay boards the moving floor while aiming for the third
        // stone block. Switch to platform-relative input as soon as it lands.
        if(level==39 && x==-3420 && y==-4420 && z==0) {
            static unsigned rider=0;
            static uint64_t departed=0;
            const bool grounded=player->mMeshClsn.IsOnGround() && !player->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const auto *lift=floor ? floor->owner : nullptr;
            const bool aboard=lift && lift->actorID==154;
            if(aboard && rider!=player->uniqueID) {
                rider=player->uniqueID;
                departed=0;
                std::fprintf(stderr,"[native Sky platform] boarded tick=%llu uid=%u\n",
                    static_cast<unsigned long long>(tick),unsigned(lift->uniqueID));
            }
            if(rider==player->uniqueID && rider!=0) {
                int stick=0;
                uint16_t input=0;
                if(departed) {
                    if(grounded && !aboard && player->mPosY>=-4010*4096 &&
                       player->mPosX>-2700*4096 && player->mPosX<-1900*4096) {
                        // Skip the obsolete static bank and boarding markers.
                        waypoint+=3;
                        std::fprintf(stderr,"[native Sky platform] far bank tick=%llu\n",
                            static_cast<unsigned long long>(tick));
                    } else {
                        if(tick-departed<30)input=2;
                        if(player->mPosX<-2290*4096)stick=24000;
                    }
                } else if(aboard) {
                    const int offset=player->mPosX-lift->mPosX;
                    if(offset<70*4096)stick=18000;
                    // The bank face stops the rider before the platform
                    // reaches full extension. Jump on approach to that face.
                    if(player->mPosX>=-2940*4096 && player->mHorzSpeed>=0xa000) {
                        departed=tick;
                        input=2;
                        stick=24000;
                        std::fprintf(stderr,"[native Sky platform] dismount tick=%llu x=%d platform=%d\n",
                            static_cast<unsigned long long>(tick),int(player->mPosX),int(lift->mPosX));
                    }
                }
                const double angle=1.5707963267948966-GetAngleToCamera(0)*6.283185307179586/65536.0;
                ntr::input_test_controls(true,input,static_cast<int16_t>(std::sin(angle)*stick),
                    static_cast<int16_t>(-std::cos(angle)*stick));
                return true;
            }
        }
        // The original warp triggers when Mario stops inside its cylinder.
        if(wdw_cannon_warp && player->mPosY<100*4096 && horizontal<(blue_switch_warp ? 24 : 40)*4096.0) {
            ntr::input_test_controls(true,0,0,0);
            return true;
        }
        // Soaked Silver Stars replay: use Luigi's crouch jump from the
        // center platform, and steer back toward the Star during the jump.
        if(level==21 && x==-200 && y==4700 && z==50 && jump==2 &&
           player->mCharacter==1 && std::getenv("SM64DS_PC_TEST_WDW_PLATEAU_JUMP")) {
            uint16_t input=0;
            int magnitude=0;
            if(player->mIsAirborne)
                magnitude=horizontal>28*4096.0 ? 14500 : 0;
            else if(horizontal>45*4096.0)
                magnitude=10500;
            else if(!std::strcmp(state,"St_Crouch_Main"))
                input=0x102;
            else if(!std::strcmp(state,"St_Wait_Main"))
                input=0x100;
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            ntr::input_test_controls(true,input,static_cast<int16_t>(std::sin(angle)*magnitude),
                static_cast<int16_t>(-std::cos(angle)*magnitude));
            return true;
        }
        // The first Downtown cage step is too high for the pilot's regular
        // jump. The preceding waypoint faces away from the step for a backflip.
        if(wdw_cage_steps && x==1950 && y==-2100 && z==3370 && jump==1 &&
           player->mPosY< -2200*4096) {
            uint16_t input=0;
            if(!player->mIsAirborne && player->mHorzSpeed==0) {
                if(!std::strcmp(state,"St_Crouch_Main"))input=0x102;
                else if(!std::strcmp(state,"St_Wait_Main"))input=0x100;
            }
            ntr::input_test_controls(true,input,0,0);
            return true;
        }
        const bool upper_wdw_flower=level==21 && player->mAreaId==0 &&
            x==-1600 && y==3500 && z==-3475 && jump==2 &&
            std::getenv("SM64DS_PC_TEST_WDW_PLATEAU_JUMP");
        if(upper_wdw_flower || (wdw_timed_route && x==-1700 && y==-2800 && z==3550 && jump==2)) {
            static bool pound_from_top=false;
            if(player->mIsBalloon || player->mIsVanish) {
                pound_from_top=false;
                ++waypoint;
                std::fprintf(stderr,"[native WDW power flower] %s pickup tick=%llu\n",
                    player->mIsVanish ? "vanish" : "balloon",
                    static_cast<unsigned long long>(tick));
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            // Approach directly below the block and let the normal jump
            // collide with its underside before moving to the flight route.
            uint16_t input=0;
            int magnitude=0;
            if(upper_wdw_flower) {
                if(!player->mIsAirborne && player->mPosY>=3890*4096 &&
                   horizontal<70*4096.0 && !std::strcmp(state,"St_Wait_Main"))
                    pound_from_top=true;
                if(pound_from_top && !std::strcmp(state,"St_Wait_Main") &&
                   player->mPosY>=3890*4096) {
                    input=2;
                } else if(pound_from_top && !std::strcmp(state,"St_Jump_Main")) {
                    input=0x100;
                } else if(player->mIsAirborne && !pound_from_top)
                    magnitude=horizontal>32*4096.0 ? 15000 : 0;
                else if(!pound_from_top && !std::strcmp(state,"St_Crouch_Main"))
                    input=0x102;
                else if(!pound_from_top && !std::strcmp(state,"St_Wait_Main") && !player->mHorzSpeed)
                    input=0x100;
                else if(pound_from_top && !player->mIsAirborne && horizontal>25*4096.0)
                    magnitude=11000;
            } else if(!player->mIsAirborne && horizontal>48*4096.0)
                magnitude=horizontal>150*4096.0 ? 12000 : 8500;
            else if(!player->mIsAirborne && player->mHorzSpeed==0)
                input=tick%52<16 ? 2 : 0;
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            ntr::input_test_controls(true,input,static_cast<int16_t>(std::sin(angle)*magnitude),
                static_cast<int16_t>(-std::cos(angle)*magnitude));
            return true;
        }
        if(silver_reward_cannon && level==21 && player->mAreaId==0 &&
           x==0 && y==3275 && z==3500 && jump==2 && player->mIsBalloon) {
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            // Rise over the intervening platforms, then descend onto the sphere.
            static bool reached_cruise_height=false;
            if(player->mPosY>=4375*4096)reached_cruise_height=true;
            const int magnitude=reached_cruise_height && horizontal>100*4096.0 ? 32700 : 0;
            const uint16_t lift=horizontal>320*4096.0 && player->mPosY<4450*4096 &&
                tick%8<4 ? 2 : 0;
            ntr::input_test_controls(true,lift,static_cast<int16_t>(std::sin(angle)*magnitude),
                static_cast<int16_t>(-std::cos(angle)*magnitude));
            return true;
        }
        if(level==21 && player->mAreaId==0 && x==-200 && y==4760 && z==50 &&
           jump==2 && std::getenv("SM64DS_PC_TEST_WDW_PLATEAU_JUMP")) {
            if(player->mMeshClsn.IsOnGround() && !player->mIsAirborne &&
               std::abs(player->mPosY-3750*4096)<20*4096 && horizontal<200*4096.0) {
                for(auto *actor=dActor_c::FindWithActorID(179,nullptr);actor;
                    actor=dActor_c::FindWithActorID(179,actor)) {
                    if(static_cast<const daStar_c *>(actor)->mState==7 &&
                       (actor->param1&0x7f)==7 &&
                       std::abs(actor->mPosX-player->mPosX)<150*4096 &&
                       std::abs(actor->mPosZ-player->mPosZ)<150*4096) {
                        ++waypoint;
                        ntr::input_test_controls(true,0,0,0);
                        return true;
                    }
                }
            }
            // Gain height in the clear over the launch platform, then turn
            // toward the original Silver Star with the timed lift input.
            const int magnitude=player->mIsBalloon && player->mPosY>=4710*4096 ? 24500 : 0;
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            const uint16_t lift=player->mIsBalloon && player->mPosY<4840*4096 && tick%8<4 ? 2 : 0;
            ntr::input_test_controls(true,lift,static_cast<int16_t>(std::sin(angle)*magnitude),
                static_cast<int16_t>(-std::cos(angle)*magnitude));
            return true;
        }
        if(wdw_timed_route && jump==2 && y==-1375 && player->mIsBalloon) {
            // Steer through the open plaza above the roofs. The original
            // balloon callback supplies all movement and lift.
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            if(horizontal<radius*4096.0 && player->mPosY>=-1450*4096) {
                ++waypoint;
                if((x==1500 && z==700) || (x==-750 && z==3005))
                    ntr::input_test_controls(true,0x100,0,0);
                else
                    ntr::input_test_controls(true,0,0,0);
                return true;
            }
            const int magnitude=horizontal>radius*4096.0 ? 32767 : 0;
            const uint16_t lift=player->mPosY< -1330*4096 && tick%8<4 ? 2 : 0;
            ntr::input_test_controls(true,lift,static_cast<int16_t>(std::sin(angle)*magnitude),
                static_cast<int16_t>(-std::cos(angle)*magnitude));
            return true;
        }
        if(wdw_timed_route && x==-750 && y==-1375 && z==3005 && jump==2 &&
           !player->mIsBalloon && player->mMeshClsn.IsOnGround() && !player->mIsAirborne &&
           std::abs(player->mPosY+2050*4096)<12*4096 &&
           horizontal<180*4096.0 && player->mPosZ>=2880*4096 && player->mPosZ<=3120*4096) {
            // The balloon can expire before the descent command. The same
            // supported shelf landing lets the route continue on foot.
            ++waypoint;
            std::fprintf(stderr,"[native WDW Star shelf] grounded after balloon expiry tick=%llu\n",
                static_cast<unsigned long long>(tick));
            ntr::input_test_controls(true,0,0,0);
            return true;
        }
        const bool balloon_drop=(x==1500 && y==-1675 && z==700) ||
            (x==-750 && y==-2050 && z==3005);
        if(wdw_timed_route && balloon_drop && player->mIsBalloon) {
            ntr::input_test_controls(true,0x100,0,0);
            return true;
        }
        if(wdw_timed_route && x==1035 && y==-1550 && z==450 && jump==1 &&
           player->mIsAirborne && player->mPosX<960*4096 &&
           player->mPosY< -1550*4096 && std::abs(dz)<150*4096.0) {
            // A single jump can clear both edges. Continue toward the street
            // if Mario is already descending outside the roof's outer wall.
            ++waypoint;
            ntr::input_test_controls(true,0,0,0);
            return true;
        }
        if(wdw_timed_route && x==-1150 && y==-2200 && z==-189 && jump==0) {
            // Finish coasting west before turning toward the brick. A
            // running turnaround arcs off this 125-unit-wide roof.
            static bool stopped=false;
            if(!stopped && (player->mIsAirborne || player->mHorzSpeed!=0)) {
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            stopped=true;
            const bool on_roof=player->mMeshClsn.IsOnGround() && std::abs(dy)<15*4096;
            const bool facing_brick=std::abs(static_cast<int16_t>(player->mAngleY-0x4000))<1200;
            if(on_roof && horizontal>radius*4096.0) {
                const double angle=1.5707963267948966-GetAngleToCamera(0)*6.283185307179586/65536.0;
                const uint16_t attack=facing_brick && dx>0 && dx<200*4096 ?
                    replay_route_window_buttons(waypoint) : 0;
                const int magnitude=facing_brick ? 14000 : 8500;
                ntr::input_test_controls(true,attack,static_cast<int16_t>(std::sin(angle)*magnitude),
                    static_cast<int16_t>(-std::cos(angle)*magnitude));
                return true;
            }
        }
        // The crossbar roof is only 125 units deep. Release the stick on the
        // way down so normal air deceleration keeps Mario over the roof.
        if(wdw_timed_route && x==-165 && y==-2200 && z==-190 && jump==2) {
            static uint64_t jump_tick=0;
            const bool grounded=player->mMeshClsn.IsOnGround();
            if(grounded && std::abs(dy)<15*4096 && player->mPosZ>=-250*4096 &&
               player->mPosZ<=-125*4096) {
                ++waypoint;
                std::fprintf(stderr,"[native WDW crossbar] landed tick=%llu pos=%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            if(!jump_tick && grounded && player->mPosZ>=-940*4096 &&
               player->mPosZ<=-750*4096 && !std::strcmp(state,"St_Walk_Main"))
                jump_tick=tick;
            const bool brake=jump_tick && player->mPosZ>=-355*4096;
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int magnitude=brake ? 0 : 24500;
            ntr::input_test_controls(true,jump_tick && tick-jump_tick<26 ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*magnitude),
                static_cast<int16_t>(-std::cos(angle)*magnitude));
            return true;
        }
        // The Downtown roof is higher than a standing jump from the top
        // timed step. This waypoint requests an ordinary crouch/backflip.
        if(wdw_timed_route && x==-2810 && y==-1550 && z==2710 && jump==2) {
            static bool stopped_on_step=false,launched=false;
            const auto steer=[&](double world_angle,int magnitude) {
                const double angle=world_angle-GetAngleToCamera(0)*6.283185307179586/65536.0;
                ntr::input_test_controls(true,0,static_cast<int16_t>(std::sin(angle)*magnitude),
                                         static_cast<int16_t>(-std::cos(angle)*magnitude));
            };
            if(player->mMeshClsn.IsOnGround() && player->mPosY>=-1560*4096 &&
               player->mPosX< -2750*4096) {
                ++waypoint;
                std::fprintf(stderr,"[native WDW roof] landed tick=%llu pos=%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
            } else if(!std::strcmp(state,"St_LedgeHang_Main")) {
                ntr::input_test_controls(true,tick%12<6 ? 2 : 0,0,0);
                return true;
            } else if(player->mState==&data_ov002_0211052c) {
                if(!launched) {
                    launched=true;
                    std::fprintf(stderr,"[native WDW roof] backflip tick=%llu pos=%d,%d,%d heading=%d\n",
                        static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ,
                        int(player->mPrevAngleY));
                }
                if(player->mPosX> -2830*4096 && player->mPosY> -1760*4096) {
                    steer(std::atan2(dx,dz),22000);
                    return true;
                }
            } else if(!launched && player->mMeshClsn.IsOnGround() &&
                      std::abs(player->mPosY+1999*4096)<12*4096) {
                if(player->mHorzSpeed==0) stopped_on_step=true;
                if(stopped_on_step && std::abs(static_cast<int16_t>(player->mAngleY-0x4000))>1800) {
                    steer(1.5707963267948966,8500);
                    return true;
                }
                if(player->mHorzSpeed==0) {
                    ntr::input_test_controls(true,!std::strcmp(state,"St_Crouch_Main") ? 0x102 : 0x100,0,0);
                    return true;
                }
            }
            ntr::input_test_controls(true,0,0,0);
            return true;
        }
        // At the Downtown cannon Buddy, keep ordinary confirm input active
        // until the authored shutter reports that it has opened.
        if(level==21 && x==-400 && y==3500 && z==-3650 && jump==2 &&
           std::getenv("SM64DS_PC_TEST_WDW_HIGH_ENTRY") && horizontal<210*4096.0 &&
           std::abs(dy)<120*4096.0) {
            for(auto *actor=dActor_c::FindWithActorID(14,nullptr);actor;
                actor=dActor_c::FindWithActorID(14,actor)) {
                if(actor->aliveState!=1 || actor->mAreaId!=0)continue;
                if(static_cast<daObjCannonShutter_c *>(actor)->mCannonOpen) {
                    ++waypoint;
                    std::fprintf(stderr,"[native WDW cannon] shutter open tick=%llu\n",
                                 static_cast<unsigned long long>(tick));
                    ntr::input_test_controls(true,0,0,0);
                    return true;
                }
            }
            ntr::input_test_controls(true,tick%32<6 ? 1 : 0,0,0);
            return true;
        }
        // The Mission 3 replay jumps under the cage block and waits for the
        // native secret Star before leaving the roof for its landing marker.
        const bool wdw_secret_star=level==21 && std::getenv("SM64DS_PC_TEST_WDW_SECRET_STAR");
        const bool wdw_plank_jump=wdw_secret_star && jump==2 &&
            ((z==3312 && (x==2187 || x==1562 || x==1187)) || (x==1187 && z==2687));
        if(wdw_plank_jump && Event::GetBit(0)) {
            const auto *floor=player->mMeshClsn.IsOnGround()
                ? static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
            const auto *owner=floor && floor->colliderIdx<24 ? floor->owner : nullptr;
            const bool onPlank=owner && owner->actorID==98;
            if(onPlank && owner->mPosX==x*4096 && owner->mPosZ==z*4096) {
                std::fprintf(stderr,"[native WDW plank crossing] waypoint=%u uid=%u tick=%llu\n",
                    waypoint,owner->uniqueID,static_cast<unsigned long long>(tick));
                ++waypoint;
                settle_until=tick+24;
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=player->mIsAirborne && horizontal<95*4096.0 ? 0 : 32767;
            const bool takeoff=onPlank && !player->mIsAirborne &&
                !std::strcmp(state,"St_Walk_Main") && player->mHorzSpeed>=10*4096 &&
                (std::max)(std::abs(player->mPosX-owner->mPosX),
                           std::abs(player->mPosZ-owner->mPosZ))>=90*4096;
            ntr::input_test_controls(true,takeoff || player->mState==&data_ov002_0211052c ||
                !std::strcmp(state,"St_Jump_Main") ? 2 : 0,
                static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
            return true;
        }
        if(wdw_secret_star && x==900 && y==3750 && z==-1750 && jump==2) {
            for(auto *a=dActor_c::FindWithActorID(178,nullptr);a;a=dActor_c::FindWithActorID(178,a)) {
                if(a->aliveState!=1 || a->param1!=0x43)continue;
                std::fprintf(stderr,"[native WDW secret Star] tick=%llu uid=%u\n",
                    static_cast<unsigned long long>(tick),a->uniqueID);
                ++waypoint;
                settle_until=tick+180;
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
        }
        // The southwest block has a proven backflip path from the pushed block.
        const bool cageCoinBlock=x==900 && y==3750 && z==-1750;
        const bool southwestCoinBlock=x==-3550 && y==625 && z==4050;
        const bool northwestCoinBlock=x==-2050 && y==2900 && z==-3550;
        if(level==21 && player->mAreaId==0 && (cageCoinBlock || southwestCoinBlock || northwestCoinBlock) && jump==2 &&
           std::getenv("SM64DS_PC_TEST_WDW_CAGE_COINS")) {
            static bool sawBlock=false;
            static uint64_t nextJump=0;
            static unsigned blockWaypoint=~0u;
            if(blockWaypoint!=waypoint) {
                blockWaypoint=waypoint;
                // The southwest approach can open the block during the
                // backflip before this waypoint takes control.
                sawBlock=southwestCoinBlock;
                nextJump=0;
            }
            const dActor_c *block=nullptr;
            const unsigned coinParam=northwestCoinBlock ? 0x0300 : 0x0a00;
            for(auto *actor=dActor_c::FindWithActorID(21,nullptr);actor;
                actor=dActor_c::FindWithActorID(21,actor)) {
                if(actor->aliveState==1 && actor->param1==coinParam &&
                   actor->mPosX==x*4096 && actor->mPosZ==z*4096) {
                    block=actor;
                    sawBlock=true;
                    break;
                }
            }
            if(block && horizontal<34*4096.0) {
                if(northwestCoinBlock && !std::strcmp(state,"St_Swim_Main")) {
                    // Surface jump directly under the original box. The water
                    // must remain below its underside for a hit to count.
                    ntr::input_test_controls(true,tick%70<18 ? 2 : 0,0,0);
                    return true;
                }
                const bool jumpReady=!player->mIsAirborne && !player->mHorzSpeed &&
                    !std::strcmp(state,"St_Wait_Main");
                if(jumpReady && tick>=nextJump)nextJump=tick+70;
                ntr::input_test_controls(true,nextJump && tick+59<nextJump ? 2 : 0,0,0);
                return true;
            }
            if(!block && sawBlock) {
                const dActor_c *coin=nullptr;
                double best=1100*4096.0;
                for(auto *actor=dActor_c::FindWithActorID(288,nullptr);actor;
                    actor=dActor_c::FindWithActorID(288,actor)) {
                    if(actor->aliveState!=1 || actor->param1!=2 || actor->mAreaId!=0)continue;
                    if(cageCoinBlock && (actor->mPosY<3440*4096 || actor->mPosX<635*4096 ||
                       actor->mPosX>1135*4096 || actor->mPosZ< -2080*4096 || actor->mPosZ> -1260*4096))continue;
                    if(!cageCoinBlock && (std::abs(actor->mPosX-x*4096)>700*4096 ||
                       std::abs(actor->mPosZ-z*4096)>700*4096))continue;
                    const double distance=std::hypot(double(actor->mPosX)-player->mPosX,
                                                     double(actor->mPosZ)-player->mPosZ);
                    if(distance<best){best=distance;coin=actor;}
                }
                if(!coin) {
                    if(cageCoinBlock)
                        std::fprintf(stderr,"[native WDW cage coins] roof payout ended tick=%llu total=%d\n",
                            static_cast<unsigned long long>(tick),int(data_0209f358[0]));
                    else
                        std::fprintf(stderr,"[native WDW west coins] x=%d z=%d payout ended tick=%llu total=%d\n",
                            x,z,static_cast<unsigned long long>(tick),int(data_0209f358[0]));
                    ++waypoint;
                }
                const double angle=coin ? std::atan2(double(coin->mPosX)-player->mPosX,
                    double(coin->mPosZ)-player->mPosZ)-GetAngleToCamera(0)*6.283185307179586/65536.0 : 0;
                const int stick=coin && best>36*4096.0 ? 16000 : 0;
                if(coin && !std::strcmp(state,"St_Swim_Main")) {
                    const auto yaw=static_cast<int16_t>(std::atan2(double(coin->mPosX)-player->mPosX,
                        double(coin->mPosZ)-player->mPosZ)*65536.0/6.283185307179586);
                    const auto delta=static_cast<int16_t>(yaw-player->mAngleY);
                    const int steer=int(delta)-int(player->mAngleYSpeed)*6;
                    uint16_t input=steer>768 ? 0x20 : steer< -768 ? 0x10 : 0;
                    if(coin->mPosY<player->mPosY-25*4096)input|=0x40;
                    if(coin->mPosY>player->mPosY+70*4096)input|=0x80;
                    if(std::abs(int(delta))<0x2000 && tick%24<12)input|=2;
                    ntr::input_test_controls(true,input,0,0);
                } else {
                    ntr::input_test_controls(true,0,static_cast<int16_t>(std::sin(angle)*stick),
                        static_cast<int16_t>(-std::cos(angle)*stick));
                }
                return true;
            }
        }
        if(wdw_secret_star && x==3305 && y==1250 && z==825 && jump==1) {
            static bool jumped=false;
            static bool reentered=false;
            if(reentered!=replay_lava_bridge_reentered) {
                reentered=replay_lava_bridge_reentered;
                jumped=false;
            }
            if(!jumped && !std::strcmp(state,"St_Jump_Main")) {
                jumped=true;
                std::fprintf(stderr,"[native WDW board jump] tick=%llu pos=%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
            }
            if(!jumped) {
                const bool ready=!player->mIsAirborne && !std::strcmp(state,"St_Wait_Main");
                ntr::input_test_controls(true,ready ? 2 : 0,0,0);
                return true;
            }
            if(player->mIsAirborne && !std::strcmp(state,"St_Jump_Main")) {
                const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                const int magnitude=horizontal>40*4096.0 ? 32767 : 0;
                ntr::input_test_controls(true,2,static_cast<int16_t>(std::sin(angle)*magnitude),
                    static_cast<int16_t>(-std::cos(angle)*magnitude));
                return true;
            }
        }
        const char *fine=std::getenv("SM64DS_PC_TEST_ROUTE_FINE_SETTLE");
        const bool fine_settle=precise && radius<=10 && fine && !std::strcmp(fine,"1");
        if(slide_route && !std::strcmp(slide_route,"1") &&
           !std::strcmp(state,"St_ButtSlide_Main") && !has_y && !jump) {
            // A single QA route may begin in the castle and continue into
            // Secret Slide. Once the player enters ButtSlide, project only
            // onto the remaining same-course suffix. Keep the original
            // waypoint base so lookahead retains the preceding slide point
            // on every frame; this changes test input only, never physics.
            static bool slide_route_started=false;
            static unsigned slide_route_base=0;
            if(!slide_route_started) {
                slide_route_base=waypoint;
                slide_route_started=true;
            }
            replay_path::Point points[256];unsigned count=0,route_index=0;
            bool valid=true;
            for(const char *s=route;s && *s;) {
                // The timed input segment ends this section of the route.
                if (resume_tick && resume_waypoint > slide_route_base &&
                    route_index == resume_waypoint) break;
                if(route_index>=slide_route_base) {
                    int l,px,pz,r,n=0;
                    if(count==256 || std::sscanf(s,"%d:%d:%d:%d%n",&l,&px,&pz,&r,&n)!=4 ||
                       l!=level || r<1 || r>1000 || (s[n] && s[n]!=',' && s[n]!=':')) {valid=false;break;}
                    if(s[n]==':') {
                        int action=0,used=0;
                        if(std::sscanf(s+n,":%d%n",&action,&used)!=1 || action<1 || action>3 ||
                           (s[n+used] && s[n+used]!=',')) {valid=false;break;}
                    }
                    points[count++]={double(px),double(pz),double(r)};
                }
                const char *next=std::strchr(s,',');
                s=next?next+1:nullptr;
                ++route_index;
            }
            const unsigned local_waypoint=waypoint>=slide_route_base?waypoint-slide_route_base:0;
            if(valid && count && local_waypoint<count) {
                const double speed=std::abs(double(player->mHorzSpeed))/4096.0;
                const double ahead=(std::max)(300.0,(std::min)(900.0,speed*12));
                const auto aim=replay_path::follow(points,count,local_waypoint,
                    player->mPosX/4096.0,player->mPosZ/4096.0,ahead,600);
                const unsigned absolute_waypoint=slide_route_base+unsigned(aim.waypoint);
                if(absolute_waypoint!=waypoint || tick%30==0)
                    std::fprintf(stderr,"[native slide route] tick=%llu waypoint=%u->%u aim=%.1f,%.1f speed=%.1f\n",
                        static_cast<unsigned long long>(tick),waypoint,absolute_waypoint,aim.x,aim.z,speed);
                waypoint=absolute_waypoint;
                replay_course_route_complete=aim.complete;
                if(!aim.complete) {
                    const double angle=std::atan2(aim.x-player->mPosX/4096.0,
                        aim.z-player->mPosZ/4096.0)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                    sx=static_cast<int16_t>(std::sin(angle)*32767);
                    sy=static_cast<int16_t>(-std::cos(angle)*32767);
                }
                ntr::input_test_controls(true,0,sx,sy);return true;
            }
        }
        // Isolated block-contact replay: use ordinary jump plus midair R to
        // test the block's ground-pound callback. This only injects input
        // under automation; it never edits actor, player, collision or save
        // state.
        // Wait for each original arrow lift to bring Mario within jumping
        // distance of the next target. Only replay input is generated here.
        if(level==21 && std::getenv("SM64DS_PC_TEST_WDW_ARROW_TRANSFER")) {
            struct Transfer { int x,z,wait_x,wait_z; };
            static constexpr Transfer transfers[] = {
                {-940,3063,-945,2938}, {-1065,3438,-940,3443},
                {-1440,3313,-1445,3438}, {-1565,2938,-1440,2933},
                {-2075,2938,-1945,2938},
            };
            static unsigned airborne_waypoint=~0u;
            for(const auto &target:transfers) {
                if(x!=target.x || z!=target.z || airborne_waypoint==waypoint) continue;
                if(!player->mIsAirborne) {
                    const bool ready=std::abs(player->mPosX-target.wait_x*4096)<55*4096 &&
                        std::abs(player->mPosZ-target.wait_z*4096)<65*4096;
                    ntr::input_test_controls(true,ready ? 2 : 0,0,0);
                    return true;
                }
                airborne_waypoint=waypoint;
                std::fprintf(stderr,"[native WDW arrow transfer] tick=%llu pos=%d,%d,%d target=%d,%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ,x,z);
            }
        }
        // Jump from the floating board to the first stone shelf using the
        // same crouch/backflip controls as the high painting entry.
        if(level==21 && x==-750 && z==2120 &&
           std::getenv("SM64DS_PC_TEST_WDW_BOARD_JUMP")) {
            static bool launched=false;
            if(player->mState==&data_ov002_0211052c) {
                if(!launched) {
                    launched=true;
                    std::fprintf(stderr,"[native WDW board flip] tick=%llu pos=%d,%d,%d heading=%d\n",
                        static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ,
                        int(player->mPrevAngleY));
                }
                const double angle=-GetAngleToCamera(0)*6.283185307179586/65536.0;
                const int speed=player->mPosZ<2030*4096 ? 20000 : 0;
                ntr::input_test_controls(true,0,static_cast<int16_t>(std::sin(angle)*speed),
                                         static_cast<int16_t>(-std::cos(angle)*speed));
                return true;
            }
            if(!launched) {
                const bool ready=player->mHorzSpeed==0 && !player->mIsAirborne;
                const uint16_t input=!ready ? 0 : !std::strcmp(state,"St_Crouch_Main") ? 0x102 :
                    !std::strcmp(state,"St_Wait_Main") ? 0x100 : 0;
                ntr::input_test_controls(true,input,0,0);
                return true;
            }
            if(player->mPosY<2050*4096) {
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
        }
        // The Top o' the Town step is taller than a standing jump. Wait for
        // Mario to stop facing away, then use his ordinary backflip and steer
        // onto the middle of the raised walkway.
        const bool cage_backflip=level==21 && x==975 && y==600 && (z==-1510 || z==-1620) &&
            std::getenv("SM64DS_PC_TEST_WDW_HEAVE_HO_ASCENT");
        const bool castle_backflip=jump==2 &&
            ((level==5 && x==210 && y==3100 && z==550) ||
             (level==2 && x==1990 && y==800 && z==1180));
        const bool maze_backflip=level==13 && player->mAreaId==2 &&
            x==3250 && y==-400 && z==-6200 && jump==2;
        const bool deep_freeze_backflip=level==19 && x==3700 && y==1500 &&
            (z==4150 || z==4680) && jump==2;
        const bool snow_silver_backflip=level==19 && x==4300 && y==1345 && z==-4900 && jump==2;
        if(level==20 && std::getenv("SM64DS_PC_TEST_SNOW_IGLOO_ROUTE")) {
            if(tick%10==0)
                std::fprintf(stderr,"[native igloo ability] tick=%llu vanish=%u timer=%u pos=%d,%d,%d state=%s\n",
                    static_cast<unsigned long long>(tick),unsigned(player->mIsVanish),unsigned(player->mPowerupTimer),
                    player->mPosX,player->mPosY,player->mPosZ,state);
            if(data_0209d660) {
                ntr::input_test_controls(true,tick%30<3?1:0,0,0);return true;
            }
        }
        // Finish the reward waypoint after its real collection, so an opt-in
        // stay-in-course replay does not keep jumping at the consumed Star.
        if(level==20 && player->mCharacter==1 && x==1800 && y==194 && z==-50 &&
           std::getenv("SM64DS_PC_TEST_SNOW_IGLOO_ROUTE")) {
            if(replay_igloo_reward_collected()) {
                std::fprintf(stderr,"[native igloo reward] route-finished tick=%llu waypoint=%u\n",
                    static_cast<unsigned long long>(tick),waypoint);
                ++waypoint;settle_until=tick;
                ntr::input_test_controls(true,0,0,0);return true;
            }
        }
        // An elevated red-coin QA waypoint completes only after the original
        // coin disappears. Reuse the original crouch/backflip controls and
        // air braking; a normal jump cannot reach this elevated coin.
        if(level==20 && player->mCharacter==1 &&
           ((y==450 && ((x==-1050 && z==-200) || (x==-350 && z==600) || (x==1700 && z==-1750))) ||
            (y==350 && x==1650 && z==-700) || (y==300 && x==650 && z==250)) &&
           std::getenv("SM64DS_PC_TEST_SNOW_IGLOO_ROUTE")) {
            static unsigned coin_uid=0,phase=0;
            static uint64_t jump_at=0;
            static unsigned air_phase=0;
            static bool collected=false;
            const bool south_coin=x==650 && z==250;
            const bool over_channel=(x==1700 && z==-1750) || (x==1650 && z==-700) || south_coin;
            const int ledge_x=south_coin?650:x==1650?1100:1300;
            const int ledge_z=south_coin?-150:z;
            static unsigned last_coin_waypoint=~0u;
            if(last_coin_waypoint!=waypoint) {
                last_coin_waypoint=waypoint;coin_uid=0;phase=0;jump_at=0;
                air_phase=0;collected=false;
            }
            dActor_c *coin=nullptr;
            for(auto *a=dActor_c::FindWithActorID(289,nullptr);a;a=dActor_c::FindWithActorID(289,a))
                if(a->aliveState==1 && std::abs(a->mPosX-x*4096)<5*4096 &&
                   std::abs(a->mPosZ-z*4096)<5*4096) {coin=a;coin_uid=a->uniqueID;break;}
            if(coin_uid && !coin) {
                if(!collected) {
                    collected=true;
                    if(over_channel)air_phase=0;
                    std::fprintf(stderr,"[native igloo red] collected tick=%llu uid=%u\n",
                        static_cast<unsigned long long>(tick),coin_uid);
                }
                const bool safe_return=!over_channel || (player->mMeshClsn.IsOnGround() &&
                    player->mPosY>=-2*4096 && std::hypot(player->mPosX-ledge_x*4096.0,player->mPosZ-ledge_z*4096.0)<200*4096.0);
                if(safe_return && !player->mIsAirborne && player->mHorzSpeed==0 && !std::strcmp(state,"St_Wait_Main")) {
                    ++waypoint;settle_until=tick;
                    ntr::input_test_controls(true,0,0,0);return true;
                }
                // A native ledge pull-up can restore the floor while still
                // playing its landing animation. End air steering at that
                // contact rather than walking back off the narrow platform.
                if(over_channel && safe_return && !player->mIsAirborne) {
                    ntr::input_test_controls(true,0,0,0);return true;
                }
            }
            const bool aim_at_ledge=over_channel && (phase<3 || collected);
            const double cx=(aim_at_ledge?ledge_x:x)*4096.0-player->mPosX,
                         cz=(aim_at_ledge?ledge_z:z)*4096.0-player->mPosZ;
            const double distance=std::hypot(cx,cz)/4096.0;
            const double speed=std::abs(player->mHorzSpeed)/4096.0;
            constexpr double au=6.283185307179586/65536.0;
            double heading=std::atan2(cx,cz);
            int strength=distance>250?22000:12000;
            uint16_t keys=0;
            if(phase==0 && distance<=speed*speed/(2*.8125)+2*speed+45)phase=1;
            // Do not wait for an exact zero on ice beside active enemies.
            // The previous trace reached this low-speed takeoff envelope
            // before contact; crouch starts the original higher jump setup.
            if((phase==1 || phase==2) && distance<160 && speed<=4 && !player->mIsAirborne &&
               (!std::strcmp(state,"St_Walk_Main") || !std::strcmp(state,"St_Wait_Main"))) {
                phase=3;jump_at=tick;
                std::fprintf(stderr,"[native igloo red] crouch-start tick=%llu distance=%.1f speed=%.1f pos=%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),distance,speed,player->mPosX,player->mPosY,player->mPosZ);
            }
            if(phase==1) {
                heading=int16_t(player->mPrevAngleY+0x8000)*au;strength=32767;
                if(speed<=2)phase=2;
            }
            if(phase==2) {
                strength=0;
                if(speed==0 && !player->mIsAirborne) {
                    if(distance>100)phase=0;
                    else if(!std::strcmp(state,"St_Wait_Main")) {
                        phase=3;jump_at=tick;
                        std::fprintf(stderr,"[native igloo red] jump tick=%llu distance=%.1f pos=%d,%d,%d\n",
                            static_cast<unsigned long long>(tick),distance,player->mPosX,player->mPosY,player->mPosZ);
                    }
                }
            }
            if(phase==3) {
                strength=0;
                keys=!std::strcmp(state,"St_Crouch_Main")?0x102:
                    (!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main"))?0x100:0;
                if(player->mState==&data_ov002_0211052c) {
                    phase=5;jump_at=tick;keys=0;
                    std::fprintf(stderr,"[native igloo red] backflip tick=%llu pos=%d,%d,%d\n",
                        static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
                } else if(tick-jump_at>100) {
                    phase=4;
                    std::fprintf(stderr,"[native igloo red] takeoff-failed tick=%llu pos=%d,%d,%d\n",
                        static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
                }
            }
            if(phase==5) {
                if((air_phase==0 || air_phase==3) && speed<=2)++air_phase;
                if(air_phase==1 && speed==0)air_phase=2;
                if(air_phase==2 && ((collected && !over_channel) || distance<=speed*speed/(2*.8125)+2*speed+30))air_phase=3;
                if(air_phase==4 && speed==0 && (!collected || over_channel) && distance>60)air_phase=2;
                const bool neutral=air_phase==1 || air_phase==4;
                if(air_phase==0 || air_phase==3)heading=int16_t(player->mPrevAngleY+0x8000)*au;
                strength=neutral?0:22000;keys=0;
                if(tick-jump_at>160 && !player->mIsAirborne && !collected) {
                    phase=4;
                    std::fprintf(stderr,"[native igloo red] backflip-missed tick=%llu pos=%d,%d,%d\n",
                        static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
                }
            }
            if(phase==4) {strength=0;keys=0;}
            const double angle=heading-GetAngleToCamera(0)*au;
            ntr::input_test_controls(true,keys,int16_t(std::sin(angle)*strength),int16_t(-std::cos(angle)*strength));
            return true;
        }
        // Input-only crossings of the igloo's narrow ice channels.
        if(level==20 && player->mCharacter==1 &&
           y==0 && ((x==-1650 && z==-650) || (x==-1700 && z==-1350) ||
                    (x==-1700 && z==-650) || (x==-1050 && z==-650) ||
                    (x==-1050 && z==1500) || (x==-350 && z==600) ||
                    (x==-300 && z==-500) || (x==650 && (z==-850 || z==-1350)) || (x==1300 && z==-1500) ||
                    (x==1200 && z==-700)) &&
           std::getenv("SM64DS_PC_TEST_SNOW_IGLOO_ROUTE")) {
            static unsigned gap_phase=0,last_gap_waypoint=~0u;
            static uint64_t launched_at=0;
            if(last_gap_waypoint!=waypoint) {
                last_gap_waypoint=waypoint;gap_phase=0;launched_at=0;
            }
            const bool west=x==-1650,south=x==-1700 && z==-1350,east=x==-1050 && z==-650;
            const bool north_flower=x==-1700 && z==-650;
            const bool central=x==-350 && z==600;
            const bool central_north=x==-300 && z==-500;
            const bool north_row=x==650 && (z==-850 || z==-1350);
            const bool right_top=x==1300 && z==-1500;
            const bool right_middle=x==1200 && z==-700;
            const int direction=west || south || central_north?-1:1;
            const double progress=direction*(west || east || central || north_row || right_top?player->mPosX:player->mPosZ)/4096.0;
            const int launch_plane=right_middle?-1300:right_top?700:central_north?-350:north_row?100:central?-1010:west?1100:south?720:east?-1580:north_flower?-1250:700;
            const int brake_plane=right_middle?-800:right_top?1150:central_north?400:north_row?550:central?-400:west?1580:south?1260:east?-1240:north_flower?-780:1320;
            const double speed=std::abs(player->mHorzSpeed)/4096.0;
            const bool supported=!player->mIsAirborne && player->mMeshClsn.IsOnGround();
            if(gap_phase==0 && supported && speed==0)gap_phase=1;
            if(gap_phase==1 && supported && progress>=launch_plane && speed>=12) {
                launched_at=tick;gap_phase=2;
                std::fprintf(stderr,"[native igloo channel] launch tick=%llu pos=%d,%d,%d speed=%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ,player->mHorzSpeed);
            }
            if(gap_phase==2 && progress>=brake_plane)gap_phase=3;
            if(gap_phase==3 && (supported || speed<=1))gap_phase=4;
            if(gap_phase==4 && supported && speed==0) {
                std::fprintf(stderr,"[native igloo channel] landed tick=%llu pos=%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
                ++waypoint;settle_until=tick;
                ntr::input_test_controls(true,0,0,0);return true;
            }
            constexpr double au=6.283185307179586/65536.0;
            const double heading=(gap_phase==3 ? int16_t(player->mPrevAngleY+0x8000) : west?-16384:(south || central_north)?-32768:(east || central || north_row || right_top)?16384:0);
            const double angle=(heading-GetAngleToCamera(0))*au;
            const int strength=gap_phase==0 || gap_phase==4?0:32767;
            const uint16_t held=0x800 | (launched_at && tick-launched_at<48?2:0);
            ntr::input_test_controls(true,held,int16_t(std::sin(angle)*strength),int16_t(-std::cos(angle)*strength));
            return true;
        }
        if(level==20 && player->mCharacter==1 && x==-1700 && y==250 && z==-1350 &&
           std::getenv("SM64DS_PC_TEST_SNOW_IGLOO_ROUTE")) {
            static uint64_t flower_jump=0,next_flower_jump=0;
            if(player->mIsVanish) {
                std::fprintf(stderr,"[native igloo flower] acquired tick=%llu timer=%u pos=%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),unsigned(player->mPowerupTimer),
                    player->mPosX,player->mPosY,player->mPosZ);
                ++waypoint;settle_until=tick;
                ntr::input_test_controls(true,0,0,0);return true;
            }
            double aim_x=-1700*4096.0,aim_z=-1350*4096.0;
            for(auto *a=dActor_c::FindWithActorID(306,nullptr);a;a=dActor_c::FindWithActorID(306,a))
                if(a->aliveState==1 && std::hypot(a->mPosX-aim_x,a->mPosZ-aim_z)<600*4096.0) {
                    aim_x=a->mPosX;aim_z=a->mPosZ;break;
                }
            const double fx=aim_x-player->mPosX,fz=aim_z-player->mPosZ;
            const double distance=std::hypot(fx,fz)/4096.0;
            if(distance<45 && !player->mIsAirborne && player->mHorzSpeed==0 && tick>=next_flower_jump) {
                flower_jump=tick;next_flower_jump=tick+120;
            }
            const double angle=std::atan2(fx,fz)-GetAngleToCamera(0)*(6.283185307179586/65536.0);
            const int strength=distance>30?12000:0;
            const bool pound=flower_jump && tick-flower_jump>20 &&
                player->mIsAirborne && player->mPosY>400*4096;
            const uint16_t held=pound?0x100:flower_jump && tick-flower_jump<48?2:0;
            ntr::input_test_controls(true,held,int16_t(std::sin(angle)*strength),int16_t(-std::cos(angle)*strength));
            return true;
        }
        const bool snow_igloo_route=level==19 && std::getenv("SM64DS_PC_TEST_SNOW_IGLOO_ROUTE");
        if(snow_igloo_route && y==2100 && ((x==650 && z==1350) || (x==400 && z==1300) || (x==500 && z==1320))) {
            static uint64_t crawl_start=0;
            if(!crawl_start)crawl_start=tick;
            if(horizontal<=radius*4096.0 && std::abs(dy)<50*4096.0) {
                ++waypoint;settle_until=tick;
                ntr::input_test_controls(true,0x100,0,0);return true;
            }
            const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*(6.283185307179586/65536.0);
            const int strength=tick-crawl_start<40?0:22000;
            ntr::input_test_controls(true,0x100,int16_t(std::sin(a)*strength),int16_t(-std::cos(a)*strength));
            if(tick%30==0)std::fprintf(stderr,"[native igloo crawl] tick=%llu state=%s pos=%d,%d,%d\n",
                static_cast<unsigned long long>(tick),state,player->mPosX,player->mPosY,player->mPosZ);
            return true;
        }
        // Luigi can climb the shelf caught by his second recovery jump.
        // Walk off its west edge, then brake over the lower entrance floor;
        // a jump here would lift him back toward the upper ice wall.
        if(snow_igloo_route && player->mCharacter==1 && x==250 && y==2100 && z==1350) {
            static unsigned drop_phase=0;
            constexpr double au=6.283185307179586/65536.0;
            const double distance=horizontal/4096.0;
            const double speed=std::abs(player->mHorzSpeed)/4096.0;
            if(!player->mIsAirborne && player->mMeshClsn.IsOnGround() &&
               player->mFloorNormalY>=0xff0 && std::abs(dy)<2*4096 &&
               horizontal<=radius*4096.0) {
                std::fprintf(stderr,"[native Luigi igloo drop] entrance floor tick=%llu pos=%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
                ++waypoint;settle_until=tick;
                ntr::input_test_controls(true,0,0,0);return true;
            }
            double heading=std::atan2(dx,dz)/au;
            int strength=11000;
            // The drop can leave Luigi behind the hut. Follow the entrance
            // floor between its curved outer wall and the angled fence.
            static unsigned hut_corner=0;
            constexpr int corners[][2]={{697,1450},{628,1480},{543,1517},{431,1525},{310,1480}};
            if(player->mMeshClsn.IsOnGround() && std::abs(dy)<2*4096 &&
               hut_corner<sizeof(corners)/sizeof(corners[0])) {
                const double corner_x=corners[hut_corner][0]-player->mPosX/4096.0;
                const double corner_z=corners[hut_corner][1]-player->mPosZ/4096.0;
                heading=std::atan2(corner_x,corner_z)/au;
                if(std::hypot(corner_x,corner_z)<16)++hut_corner;
            }
            if(player->mIsAirborne) {
                if(!drop_phase)drop_phase=1;
                if(drop_phase==1 && distance<=speed*speed/(2*1.625)+2*speed+20)drop_phase=2;
                if(drop_phase==2 && speed<=2)drop_phase=3;
                if(drop_phase==3 && player->mHorzSpeed==0 && distance>45)drop_phase=1;
                if(drop_phase==2)heading=int16_t(player->mPrevAngleY+0x8000);
                strength=drop_phase==3?0:32767;
            } else drop_phase=0;
            const double a=(heading-GetAngleToCamera(0))*au;
            ntr::input_test_controls(true,0,int16_t(std::sin(a)*strength),int16_t(-std::cos(a)*strength));
            if(tick%20==0)std::fprintf(stderr,"[native Luigi igloo drop] tick=%llu phase=%u pos=%d,%d,%d speed=%d state=%s\n",
                static_cast<unsigned long long>(tick),drop_phase,player->mPosX,player->mPosY,player->mPosZ,player->mHorzSpeed,state);
            return true;
        }
        if(snow_igloo_route && x==500 && y==2100 && (z==1100 || z==1101) && jump==1) {
            static uint64_t recovery_tick=0;
            static unsigned recovery_phase=0;
            static bool recovery_air=false,recovery_done=false;
            static unsigned recovery_count=0;
            static uint64_t snow_escape_tick=0;
            constexpr double au=6.283185307179586/65536.0;
            if((!recovery_tick || (recovery_done && recovery_count==1)) && !std::strcmp(state,"St_ButtSlide_Main") &&
               player->mStatePhase==0 && player->mStateWaitTimer==0 &&
               player->mMeshClsn.IsOnGround() && !player->mIsAirborne &&
               player->mPosY>(recovery_count?2600:3000)*4096 &&
               std::abs(int(int16_t(player->mAngleY-player->mFloorAngle)))<0x4000) {
                recovery_tick=tick;
                ++recovery_count; recovery_phase=0; recovery_air=false; recovery_done=false;
                std::fprintf(stderr,"[native igloo recovery] launch tick=%llu pos=%d,%d,%d speed=%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ,player->mHorzSpeed);
            }
            if(recovery_tick && !recovery_done) {
                recovery_air=recovery_air || player->mIsAirborne;
                if(player->mCharacter==1 && (!std::strcmp(state,"St_LedgeHang_Main") ||
                   !std::strcmp(state,"St_LedgeGrab_Main") || !std::strcmp(state,"St_Headstand_Main"))) {
                    static uint64_t ledge_tick=0;
                    if(!ledge_tick) {
                        ledge_tick=tick;
                        std::fprintf(stderr,"[native Luigi igloo ledge] climb tick=%llu pos=%d,%d,%d\n",
                            static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
                    }
                    const bool hanging=!std::strcmp(state,"St_LedgeHang_Main");
                    // Inward stick immediately starts the slow climb. Leave
                    // it neutral while releasing Jump, then request the
                    // original fast climb with a fresh Jump edge instead.
                    ntr::input_test_controls(true,hanging && tick-ledge_tick>=4?2:0,0,0);
                    return true;
                }
                if(recovery_air && !player->mIsAirborne &&
                   (player->mCharacter!=1 || player->mMeshClsn.IsOnGround())) {
                    recovery_done=true;
                    std::fprintf(stderr,"[native igloo recovery] landed tick=%llu pos=%d,%d,%d state=%s\n",
                        static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ,state);
                } else {
                    const double recovery_dx=recovery_count==2?(z==1101?250:650)*4096.0-player->mPosX:500*4096.0-player->mPosX;
                    const double recovery_dz=recovery_count==2?(z==1101?1350:1150)*4096.0-player->mPosZ:1100*4096.0-player->mPosZ;
                    const double speed=std::abs(player->mHorzSpeed)/4096.0;
                    const double distance=std::hypot(recovery_dx,recovery_dz)/4096.0;
                    if((recovery_phase==0 || recovery_phase==3) && speed<=2)++recovery_phase;
                    if(recovery_phase==1 && player->mHorzSpeed==0)recovery_phase=2;
                    if(recovery_phase==2 && distance<=speed*speed/(2*.8125)+2*speed+20)recovery_phase=3;
                    if(recovery_phase==4 && player->mHorzSpeed==0 && distance>65)recovery_phase=2;
                    double heading=std::atan2(recovery_dx,recovery_dz)/au;
                    if(recovery_phase==0 || recovery_phase==3)heading=int16_t(player->mPrevAngleY+0x8000);
                    const int strength=(recovery_phase==1 || recovery_phase==4)?0:32767;
                    const double a=(heading-GetAngleToCamera(0))*au;
                    ntr::input_test_controls(true,(recovery_phase==4 && distance<=65 && speed==0)?0:2,
                        int16_t(std::sin(a)*strength),int16_t(-std::cos(a)*strength));
                    if(tick%10==0)std::fprintf(stderr,"[native igloo recovery] air tick=%llu phase=%u pos=%d,%d,%d speed=%d state=%s\n",
                        static_cast<unsigned long long>(tick),recovery_phase,player->mPosX,player->mPosY,player->mPosZ,player->mHorzSpeed,state);
                    return true;
                }
            }
            if(recovery_done && recovery_count==2) {
                if(z==1101) {
                    ++waypoint;settle_until=tick;
                    ntr::input_test_controls(true,0,0,0);return true;
                }
                if(horizontal<=radius*4096.0 && std::abs(dy)<50*4096.0 &&
                   player->mMeshClsn.IsOnGround() && !player->mIsAirborne) {
                    std::fprintf(stderr,"[native igloo recovery] approach reached tick=%llu pos=%d,%d,%d\n",
                        static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
                    ++waypoint;settle_until=tick;
                    ntr::input_test_controls(true,0,0,0);return true;
                }
                if(!std::strcmp(state,"St_StuckInGround_Main")) {
                    if(!snow_escape_tick)snow_escape_tick=tick;
                    const bool press=player->mStateWork==1 && (tick-snow_escape_tick)%12>=6;
                    ntr::input_test_controls(true,press?2:0,0,0);
                    if(tick%10==0)std::fprintf(stderr,"[native igloo snow escape] tick=%llu work=%u step=%u jump=%u\n",
                        static_cast<unsigned long long>(tick),unsigned(player->mStateWork),unsigned(player->mStateStep),unsigned(press));
                    return true;
                }
                // Walk on the entrance floor after escaping; no extra jump
                // into the low roof just because this waypoint uses mode 1.
                const double a=std::atan2(dx,dz)-GetAngleToCamera(0)*au;
                ntr::input_test_controls(true,0,int16_t(std::sin(a)*14000),int16_t(-std::cos(a)*14000));
                return true;
            }
        }
        // Observe the original slide recovery gate without altering input or state.
        if(snow_igloo_route && x==500 && y==2100 && z==1100 && tick<10800) {
            std::fprintf(stderr,"[native igloo recovery gate] tick=%llu state=%s phase=%u wait=%u ground=%u air=%u pos=%d,%d,%d body=%d move=%d floor=%d diff=%d speed=%d\n",
                static_cast<unsigned long long>(tick),state,unsigned(player->mStatePhase),
                unsigned(player->mStateWaitTimer),unsigned(player->mMeshClsn.IsOnGround()),
                unsigned(player->mIsAirborne),player->mPosX,player->mPosY,player->mPosZ,
                int(player->mAngleY),int(player->mPrevAngleY),int(player->mFloorAngle),
                int(int16_t(player->mAngleY-player->mFloorAngle)),player->mHorzSpeed);
        }
        // Ordinary-input running jump from the flat 3000 shelf. A backflip
        // strikes the vertical face beginning at 3500; leave the flat before
        // the ice redirects takeoff, and release Jump to keep this arc lower.
        const bool igloo_low_south=x==900 && y==3133 && z==50;
        if(snow_igloo_route && jump==1 && ((x==600 && y==3219 && z==-450) || igloo_low_south)) {
            static uint64_t low_takeoff=0;
            static bool low_air=false,low_failed=false,low_released=false;
            constexpr double au=6.283185307179586/65536.0;
            auto low_aim=[&](double tx,double tz,int strength,uint16_t keys) {
                const double a=std::atan2(tx*4096-player->mPosX,tz*4096-player->mPosZ)-GetAngleToCamera(0)*au;
                ntr::input_test_controls(true,keys,int16_t(std::sin(a)*strength),int16_t(-std::cos(a)*strength));
            };
            if(low_failed) {ntr::input_test_controls(true,0,0,0);return true;}
            if(!low_takeoff) {
                const bool flat=player->mMeshClsn.IsOnGround() && player->mFloorNormalY>=0xff0 &&
                    std::abs(player->mPosY-3000*4096)<2*4096;
                const int heading=int(std::atan2(dx,dz)/au);
                const bool aligned=std::abs(int(int16_t(heading-player->mPrevAngleY)))<0x600 &&
                    std::abs(int(int16_t(heading-player->mAngleY)))<0x600;
                const bool ready=flat && !std::strcmp(state,"St_Walk_Main") &&
                    (igloo_low_south?player->mPosZ>=-450*4096:player->mPosX<=1080*4096) &&
                    player->mHorzSpeed>=18*4096 && aligned;
                if(ready) {
                    low_takeoff=tick;
                    std::fprintf(stderr,"[native igloo low jump] command tick=%llu pos=%d,%d,%d speed=%d move=%d body=%d\n",
                        static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ,
                        player->mHorzSpeed,int(player->mPrevAngleY),int(player->mAngleY));
                } else if(!flat || (igloo_low_south?player->mPosZ>-380*4096:player->mPosX<1020*4096)) {
                    low_failed=true;
                    std::fprintf(stderr,"[native igloo low jump] unsafe run-up tick=%llu pos=%d,%d,%d state=%s speed=%d\n",
                        static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ,state,player->mHorzSpeed);
                    ntr::input_test_controls(true,0,0,0);return true;
                }
                low_aim(x,z,22000,ready?2:0);return true;
            }
            low_air=low_air || player->mIsAirborne;
            if(!low_released && (player->mPosY>=3280*4096 || tick>=low_takeoff+28)) {
                low_released=true;
                std::fprintf(stderr,"[native igloo low jump] release tick=%llu pos=%d,%d,%d vy=%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ,player->mVertSpeed);
            }
            if(low_air && !player->mIsAirborne && tick>low_takeoff+6) {
                const bool landed=player->mMeshClsn.IsOnGround() && player->mFloorNormalY>=0xb00 &&
                    player->mPosY>=(igloo_low_south?3060:3120)*4096 && player->mPosY<3400*4096 &&
                    (igloo_low_south ? (player->mPosX>850*4096 && player->mPosX<1100*4096 &&
                        player->mPosZ> -300*4096 && player->mPosZ<200*4096) :
                        (player->mPosX>550*4096 && player->mPosX<950*4096 &&
                         player->mPosZ> -650*4096 && player->mPosZ< -250*4096));
                std::fprintf(stderr,"[native igloo low jump] %s tick=%llu pos=%d,%d,%d normal=%d state=%s\n",
                    landed?"landed":"missed",static_cast<unsigned long long>(tick),
                    player->mPosX,player->mPosY,player->mPosZ,int(player->mFloorNormalY),state);
                if(landed) {++waypoint;settle_until=tick;low_aim(igloo_low_south?500:1000,igloo_low_south?1100:-50,32767,0);}
                else {low_failed=true;ntr::input_test_controls(true,0,0,0);}
                return true;
            }
            if(!std::strcmp(state,"St_SlopeJump_Main") || tick>low_takeoff+180) {
                low_failed=true;
                std::fprintf(stderr,"[native igloo low jump] failed tick=%llu state=%s\n",static_cast<unsigned long long>(tick),state);
                ntr::input_test_controls(true,0,0,0);return true;
            }
            if(tick%10==0)std::fprintf(stderr,"[native igloo low jump] air tick=%llu pos=%d,%d,%d speed=%d vy=%d state=%s\n",
                static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ,
                player->mHorzSpeed,player->mVertSpeed,state);
            low_aim(x,z,22000,low_released?0:2);return true;
        }
        // Input-only lower igloo approach. The cave floor is behind the
        // ridge's south tip; steer around that tip before turning into it.
        if(snow_igloo_route && jump==2 && x==750 && y==2100 && z==1500) {
            static uint64_t cave_takeoff=0;
            static bool cave_turn=false,cave_failed=false;
            constexpr double au=6.283185307179586/65536.0;
            auto cave_aim=[&](double tx,double tz,int strength,uint16_t keys) {
                const double a=std::atan2(tx*4096-player->mPosX,tz*4096-player->mPosZ)-GetAngleToCamera(0)*au;
                ntr::input_test_controls(true,keys,int16_t(std::sin(a)*strength),int16_t(-std::cos(a)*strength));
            };
            if(cave_failed) {ntr::input_test_controls(true,0,0,0);return true;}
            if(player->mState==&data_ov002_0211052c && !cave_takeoff) {
                cave_takeoff=tick;
                std::fprintf(stderr,"[native igloo lower jump] launch tick=%llu pos=%d,%d,%d heading=%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ,int(player->mPrevAngleY));
            }
            if(!cave_takeoff) {
                const int facing=int(std::atan2(player->mPosX-850*4096.0,player->mPosZ-1700*4096.0)/au);
                if(std::abs(int(int16_t(facing-player->mAngleY)))>0x500) {
                    const double a=(facing-GetAngleToCamera(0))*au;
                    ntr::input_test_controls(true,0,int16_t(std::sin(a)*11000),int16_t(-std::cos(a)*11000));
                } else {
                    const bool ready=!player->mIsAirborne && player->mHorzSpeed==0;
                    ntr::input_test_controls(true,ready ? (!std::strcmp(state,"St_Crouch_Main")?0x102:
                        !std::strcmp(state,"St_Wait_Main")?0x100:0):0,0,0);
                }
                return true;
            }
            if(!cave_turn && player->mPosX<=1200*4096) {
                cave_turn=true;
                std::fprintf(stderr,"[native igloo lower jump] turn tick=%llu pos=%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
            }
            if(!std::strcmp(state,"St_LedgeHang_Main")) {
                ntr::input_test_controls(true,tick%12<6?2:0,0,0);return true;
            }
            if(tick>cave_takeoff+6 && !player->mIsAirborne) {
                const bool landed=player->mMeshClsn.IsOnGround() && player->mFloorNormalY>=0xff0 &&
                    std::abs(player->mPosY-2100*4096)<2*4096 && player->mPosX<850*4096;
                // The low fence in front of the cave is original KCL. Walk
                // off its inner face before accepting the actual cave floor.
                if(!landed && tick<cave_takeoff+180 && player->mMeshClsn.IsOnGround() &&
                   player->mPosX<900*4096 && player->mPosZ>1450*4096 &&
                   player->mPosY>=2100*4096 && player->mPosY<2240*4096) {
                    cave_aim(650,1450,14000,0);return true;
                }
                std::fprintf(stderr,"[native igloo lower jump] %s tick=%llu pos=%d,%d,%d state=%s\n",
                    landed?"landed":"missed",static_cast<unsigned long long>(tick),
                    player->mPosX,player->mPosY,player->mPosZ,state);
                if(landed) {++waypoint;settle_until=tick+20;} else cave_failed=true;
                ntr::input_test_controls(true,0,0,0);return true;
            }
            if(tick>cave_takeoff+180) {
                cave_failed=true;ntr::input_test_controls(true,0,0,0);return true;
            }
            cave_aim(cave_turn?650:850,cave_turn?1500:1700,32767,0);
            return true;
        }
        const bool snow_igloo_cross_slope=x==600 && y==3219 && z==-450;
        const bool snow_igloo_backflip=snow_igloo_route && jump==2 && horizontal<(snow_igloo_cross_slope?560:380)*4096.0 &&
            ((x==1075 && y==1500 && z==1980) || (x==1540 && y==2058 && z==1000) || (x==1700 && y==2750 && z==-750) || (x==1550 && y==2782 && z==-650) || (x==1250 && y==3000 && z==-650) || snow_igloo_cross_slope);
        // Input-only pilot: the authored moving ice crosses the narrow dry
        // corridor. Jump before contact instead of walking onto its slippery KCL.
        if(snow_igloo_route && x==1075 && y==1500 && z==1980 && !snow_igloo_backflip) {
            static uint64_t wave_jump_until=0,wave_next_jump=0;
            if(!player->mIsAirborne && tick>=wave_next_jump &&
               (!std::strcmp(state,"St_Walk_Main") || !std::strcmp(state,"St_Wait_Main"))) {
                for(auto *ice=dActor_c::FindWithActorID(93,nullptr);ice;ice=dActor_c::FindWithActorID(93,ice)) {
                    const double ahead=double(ice->mPosX)-player->mPosX;
                    if(ice->aliveState==1 && ahead>0 && ahead<800*4096.0 &&
                       std::abs(double(ice->mPosZ)-player->mPosZ)<340*4096.0 &&
                       std::abs(double(ice->mPosY)-player->mPosY)<240*4096.0) {
                        wave_jump_until=tick+40;wave_next_jump=tick+100;
                        std::fprintf(stderr,"[native igloo ice jump] tick=%llu ice=%u x=%d ahead=%.1f\n",
                            static_cast<unsigned long long>(tick),ice->uniqueID,player->mPosX,ahead/4096.0);
                        break;
                    }
                }
            }
            if(tick<wave_jump_until) {
                const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                ntr::input_test_controls(true,2,static_cast<int16_t>(std::sin(angle)*26000),
                    static_cast<int16_t>(-std::cos(angle)*26000));
                return true;
            }
        }
        if(snow_silver_backflip && data_0209f310[0]>=1) {
            std::fprintf(stderr,"[native Snowman's Land replay] first silver pickup tick=%llu\n",
                         static_cast<unsigned long long>(tick));
            ++waypoint;
            settle_until=tick+45;
            ntr::input_test_controls(true,0,0,0);
            return true;
        }
        if(maze_backflip || castle_backflip || deep_freeze_backflip || snow_silver_backflip || snow_igloo_backflip || (level==21 &&
           (cage_backflip || (x==-2200 && z==-2160) || (x==1110 && z==800) || (x==-3540 && z==4000) || (x==890 && z==3370) || (x==625 && (z==3370 || z==3625))) &&
           std::getenv("SM64DS_PC_TEST_WDW_PLATEAU_JUMP"))) {
            static unsigned launched_waypoint=~0u;
            static bool reentered=false;
            if(reentered!=replay_lava_bridge_reentered) {
                reentered=replay_lava_bridge_reentered;
                launched_waypoint=~0u;
            }
            const bool launched=launched_waypoint==waypoint;
            if((cage_backflip || snow_igloo_backflip) && launched &&
               !std::strcmp(state,"St_LedgeHang_Main")) {
                if(snow_igloo_backflip && tick%12==0)
                    std::fprintf(stderr,"[native igloo bank] pull-up input tick=%llu pos=%d,%d,%d\n",
                        static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
                ntr::input_test_controls(true,tick%12<6 ? 2 : 0,0,0);
                return true;
            }
            if(snow_igloo_backflip && launched && !std::strcmp(state,"St_Wait_Main") &&
               player->mMeshClsn.IsOnGround() && player->mFloorNormalY>=0x0ff0 &&
               std::abs(int64_t(player->mPosY)-int64_t(y)*4096)<=2*4096) {
                ++waypoint;
                settle_until=tick+20;
                std::fprintf(stderr,"[native igloo bank] climbed to grounded top tick=%llu pos=%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            if(cage_backflip && launched && !std::strcmp(state,"St_Wait_Main") &&
               player->mMeshClsn.IsOnGround()) {
                const auto *floor=static_cast<const dBgPi *>(player->mMeshClsn.GetFloorResult());
                if(floor && floor->colliderIdx<24 && floor->owner && floor->owner->actorID==99) {
                    ++waypoint;
                    std::fprintf(stderr,"[native WDW cage] climbed onto lift tick=%llu\n",
                                 static_cast<unsigned long long>(ntr::rt_frame()));
                    ntr::input_test_controls(true,0,0,0);
                    return true;
                }
            }
            if(player->mState==&data_ov002_0211052c) {
                if(!launched) {
                    launched_waypoint=waypoint;
                    std::fprintf(stderr,"[native %s] tick=%llu heading=%d\n",
                        maze_backflip ? "HMC exit backflip" : castle_backflip ? "castle upper landing backflip" :
                        deep_freeze_backflip ? "Deep Freeze block backflip" :
                        snow_silver_backflip ? "Snowman silver backflip" : snow_igloo_backflip ? "igloo platform backflip" : "WDW walkway flip",
                        static_cast<unsigned long long>(tick),int(player->mPrevAngleY));
                }
                const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                const int magnitude=horizontal>((maze_backflip || deep_freeze_backflip || snow_silver_backflip || snow_igloo_backflip) ? 30 : 75)*4096.0 ? 14000 : 0;
                ntr::input_test_controls(true,0,static_cast<int16_t>(std::sin(angle)*magnitude),
                                         static_cast<int16_t>(-std::cos(angle)*magnitude));
                return true;
            }
            if(!launched) {
                if((deep_freeze_backflip || snow_silver_backflip || snow_igloo_backflip) && !player->mIsAirborne) {
                    constexpr double angle_unit=6.283185307179586/65536.0;
                    const double away=std::atan2(-dx,-dz);
                    const auto facing=static_cast<int>(away/angle_unit);
                    if(std::abs(int(static_cast<s16>(facing-player->mAngleY)))>0x600) {
                        const double angle=away-GetAngleToCamera(0)*angle_unit;
                        ntr::input_test_controls(true,0,static_cast<int16_t>(std::sin(angle)*12500),
                                                 static_cast<int16_t>(-std::cos(angle)*12500));
                        return true;
                    }
                }
                const bool ready=player->mHorzSpeed==0 && !player->mIsAirborne;
                const uint16_t input=!ready ? 0 : !std::strcmp(state,"St_Crouch_Main") ? 0x102 :
                    !std::strcmp(state,"St_Wait_Main") ? 0x100 : 0;
                ntr::input_test_controls(true,input,0,0);
                return true;
            }
        }
        if(level==21 && x==900 && y==3325 && z==-1900 &&
           std::getenv("SM64DS_PC_TEST_WDW_HEAVE_HO_ASCENT")) {
            static bool launched=false;
            if(!launched) {
                if(player->mIsAirborne) launched=true;
                else {
                    const bool ready=player->mPosY>=3180*4096 &&
                        !std::strcmp(state,"St_Wait_Main");
                    ntr::input_test_controls(true,ready ? 2 : 0,0,0);
                    return true;
                }
            }
        }
        // Start running while the disc is still bringing Mario around the
        // near side, so the jump leaves its far edge with forward momentum.
        if(level==21 && x==1300 && z==82 &&
           std::getenv("SM64DS_PC_TEST_WDW_PLATEAU_JUMP")) {
            static bool running=false,launched=false;
            if(!launched && player->mIsAirborne) {
                launched=true;
                std::fprintf(stderr,"[native WDW Star ledge jump] tick=%llu pos=%d,%d,%d speed=%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ,
                    player->mHorzSpeed);
            }
            if(!running) {
                running=player->mGroundY>3850*4096 && player->mPosX>=855*4096 &&
                    player->mPosZ>=-60*4096 && player->mPosZ<=0 && !std::strcmp(state,"St_Wait_Main");
            }
            if(!launched || player->mIsAirborne) {
                const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                const int magnitude=running && horizontal>55*4096.0 ? 32767 : 0;
                const bool jumpFromEdge=running && player->mPosX>=915*4096 &&
                    !std::strcmp(state,"St_Walk_Main");
                ntr::input_test_controls(true,(launched || jumpFromEdge) ? 2 : 0,
                    static_cast<int16_t>(std::sin(angle)*magnitude),
                    static_cast<int16_t>(-std::cos(angle)*magnitude));
                return true;
            }
        }
        // Opt-in input replay for the painting's high entrance band.
        if(level==5 && x==-644 && z==-4400 &&
           std::getenv("SM64DS_PC_TEST_WDW_HIGH_ENTRY")) {
            if(player->mState==&data_ov002_0211052c) {
                ntr::input_test_controls(true,0,0,0);
            } else if(!std::strcmp(state,"St_Crouch_Main") && player->mHorzSpeed==0) {
                ntr::input_test_controls(true,0x102,0,0);
            } else if(!player->mIsAirborne && player->mHorzSpeed==0 &&
                      !std::strcmp(state,"St_Wait_Main")) {
                ntr::input_test_controls(true,0x100,0,0);
            } else {
                ntr::input_test_controls(true,0,0,0);
            }
            return true;
        }
        // Original swimming steers heading/pitch directly. Opt-in QA routes
        // use ordinary D-pad/stroke buttons; never write pose or player state.
        const char *swim_route=std::getenv("SM64DS_PC_TEST_SWIM_ROUTE");
        const bool soaked_low_diamond=level==21 && player->mAreaId==0 &&
            x==1850 && y==45 && z==-3100 &&
            std::getenv("SM64DS_PC_TEST_WDW_PLATEAU_JUMP") &&
            std::getenv("SM64DS_PC_TEST_BLOCK_INTERACTION");
        if(soaked_low_diamond) {
            const auto *water=static_cast<const daObjWc_Mizu_c *>(dActor_c::FindWithActorID(101,nullptr));
            if(water && water->mTargetPosY==45*4096) {
                if(water->mPosY==water->mTargetPosY) {
                    ++waypoint;
                    std::fprintf(stderr,"[native WDW low diamond] settled tick=%llu\n",
                        static_cast<unsigned long long>(tick));
                }
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
        }
        // Use the ordinary jump and crouch inputs once stopped over the switch.
        if(level==21 && x==500 && y==375 && z==0 &&
           std::getenv("SM64DS_PC_TEST_WDW_BLUE_SWITCH")) {
            const auto *coinSwitch=static_cast<const daObjBC_Switch_c *>(dActor_c::FindWithActorID(10,nullptr));
            if(coinSwitch && coinSwitch->mCoinTimer>0) {
                ++waypoint;
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            if(coinSwitch && horizontal<240*4096.0) {
                static bool jumped=false;
                static uint64_t firstLanding=0;
                if(jumped && !player->mIsAirborne && player->mPosY>425*4096 && horizontal<90*4096.0 && !firstLanding) {
                    firstLanding=tick;
                    std::fprintf(stderr,"[native WDW blue switch] ordinary landing tick=%llu\n",static_cast<unsigned long long>(tick));
                }
                const auto elapsed=firstLanding ? tick-firstLanding : 0;
                const bool pound=firstLanding && elapsed>=44 && elapsed<65 && player->mIsAirborne;
                const bool jump=firstLanding ? elapsed>=28 && elapsed<44 : true;
                if(player->mIsAirborne)jumped=true;
                const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                const int stick=firstLanding || horizontal<52*4096.0 ? 0 : player->mIsAirborne ? 17500 : 12500;
                ntr::input_test_controls(true,pound ? 0x100 : jump ? 2 : 0,
                    static_cast<int16_t>(std::sin(angle)*stick),static_cast<int16_t>(-std::cos(angle)*stick));
                return true;
            }
        }
        if(!route_override && replay_dorrie_cap(player,tick))return true;
        if(has_y && swim_route && !std::strcmp(swim_route,"1") &&
            !std::strcmp(state,"St_Swim_Main")) {
            // For Mission 7, advance a Silver Star waypoint once its
            // original collection animation has returned control.
            if(level==21 &&
               ((x==2200 && y==1200 && z==-2450) ||
                (x==1600 && y==1850 && z==2300) ||
                (x==-750 && y==2275 && z==2190))) {
                for(auto *actor=dActor_c::FindWithActorID(179,nullptr);actor;
                    actor=dActor_c::FindWithActorID(179,actor)) {
                    if(actor->mAreaId!=0 || (actor->param1&0x7f)!=7 ||
                       std::abs(actor->mPosX-x*4096)>100*4096 ||
                       std::abs(actor->mPosZ-z*4096)>100*4096)
                        continue;
                    if(static_cast<const daStar_c *>(actor)->mState==7) {
                        ++waypoint;
                        ntr::input_test_controls(true,0,0,0);
                        return true;
                    }
                    break;
                }
            }
            const short desired_yaw=static_cast<short>(std::atan2(dx,dz)*65536.0/6.283185307179586);
            const short delta=static_cast<short>(desired_yaw-player->mAngleY);
            const int steer=int(delta)-int(player->mAngleYSpeed)*6;
            uint16_t swim_buttons=steer>768?0x20:steer< -768?0x10:0;
            const double pitch=std::abs(dy)<40*4096.0?0.0:
                std::atan2(-dy,(std::max)(horizontal,100*4096.0))*65536.0/6.283185307179586;
            const double desired_pitch=pitch/(pitch<0?0.6:1.25);
            const double pitch_error=desired_pitch-player->mPrevAngleX;
            if(pitch_error>1536)swim_buttons|=0x40;
            if(pitch_error< -1536)swim_buttons|=0x80;
            if(std::abs(int(delta))<0x2000 && tick%24<12)swim_buttons|=2;
            if(level==21 && x==1700 && y==-1550 && z==1000 && jump==2) {
                bool brick_present=false;
                for(auto *actor=dActor_c::FindWithActorID(15,nullptr);actor;
                    actor=dActor_c::FindWithActorID(15,actor)) {
                    if(actor->aliveState==1 && actor->mAreaId==1 &&
                       actor->mPosX==1700*4096 && actor->mPosZ==1000*4096) {
                        brick_present=true;
                        break;
                    }
                }
                if(brick_present && horizontal<290*4096.0 && std::abs(int(delta))<0x1300 &&
                   std::abs(dy)<160*4096.0) {
                    swim_buttons&=~2;
                    swim_buttons|=replay_route_window_buttons(waypoint);
                }
                if(brick_present) {
                    ntr::input_test_controls(true,swim_buttons,0,0);
                    return true;
                }
            }
            // Use the ordinary surface jump at opted-in bank exit waypoints.
            // The forward stick enables the jump even before wall contact.
            const bool cannon_ramp=level==21 && x==-2625 && z==3650 && jump==1 &&
                std::abs(player->mPosX+2625*4096)<135*4096 && player->mPosZ>3740*4096;
            const bool igloo_bank=level==20 && y==0 && jump==1 &&
                std::getenv("SM64DS_PC_TEST_SNOW_IGLOO_ROUTE") &&
                std::abs(player->mPosX-x*4096)<135*4096 && player->mPosY>=-140*4096 &&
                ((x==350 && z==-150 && player->mPosZ<-300*4096 && player->mPosZ>-550*4096) ||
                 (x==1800 && z==-50 && player->mPosZ<-200*4096 && player->mPosZ>-500*4096) ||
                 (x==-1400 && z==-1350 &&
                  ((player->mPosZ>-1200*4096 && player->mPosZ<-950*4096) ||
                   (player->mPosZ<-1500*4096 && player->mPosZ>-1800*4096))));
            if(((cannon_ramp && player->mPosY>=2610*4096) || igloo_bank) &&
               std::abs(int(delta))<0x900) {
                const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                ntr::input_test_controls(true,tick%12<6 ? 2 : 0,
                    static_cast<int16_t>(std::sin(angle)*25000),static_cast<int16_t>(-std::cos(angle)*25000));
                return true;
            }
            if(!soaked_low_diamond && horizontal<=radius*4096.0 && std::abs(dy)<=120*4096.0) {
                std::fprintf(stderr,"[native swim route] reached waypoint=%u tick=%llu\n",waypoint,static_cast<unsigned long long>(tick));
                ++waypoint;
            }
            if(tick%120==0)std::fprintf(stderr,"[native swim route] tick=%llu target=%d,%d,%d yaw_delta=%d pitch=%d buttons=%x\n",
                static_cast<unsigned long long>(tick),x,y,z,int(delta),int(player->mPrevAngleX),unsigned(swim_buttons));
            ntr::input_test_controls(true,swim_buttons,0,0);return true;
        }
        const char *block_replay=std::getenv("SM64DS_PC_TEST_BLOCK_INTERACTION");
        int block_level=6,block_actor=15;
        if(const char *target=std::getenv("SM64DS_PC_TEST_BLOCK_TARGET")) {
            char extra=0;
            if(std::sscanf(target,"%d:%d%c",&block_level,&block_actor,&extra)!=2 ||
               block_level<0 || block_level>=52 ||
               (block_actor!=15 && block_actor!=16 && block_actor!=17 && block_actor!=19 &&
                block_actor!=20 && block_actor!=21 && block_actor!=46 && block_actor!=295))
                block_level=-1;
        }
        const bool soaked_brick=level==21 && block_actor==15 &&
            std::getenv("SM64DS_PC_TEST_WDW_PLATEAU_JUMP");
        const bool shell_block = level == 14 && block_level == 14 && block_actor == 21 && block_replay &&
            !std::strcmp(block_replay, "1");
        if (shell_block && x == 850 && y == 150 && z == 5950) {
            static uint64_t launched = 0;
            const double dx = x * 4096.0 - player->mPosX;
            const double dz = z * 4096.0 - player->mPosZ;
            if (!launched && std::hypot(dx, dz) > 20 * 4096.0) {
                constexpr double turn = 6.283185307179586 / 65536.0;
                const double heading = std::atan2(dx, dz) - GetAngleToCamera(0) * turn;
                sx = static_cast<int16_t>(std::sin(heading) * 10000);
                sy = static_cast<int16_t>(-std::cos(heading) * 10000);
            } else if (!launched && player->mMeshClsn.IsOnGround() && !player->mIsAirborne &&
                       player->mHorzSpeed == 0 && !std::strcmp(state, "St_Wait_Main")) {
                launched = tick;
                std::fprintf(stderr, "[native lava shell replay] jump tick=%llu x=%d y=%d z=%d\n",
                             static_cast<unsigned long long>(tick), player->mPosX, player->mPosY, player->mPosZ);
            }
            if (launched && tick - launched < 48) buttons = 2;
            if (!std::strcmp(state, "St_Shell_Main") && std::strchr(segment, ',')) ++waypoint;
            ntr::input_test_controls(true, buttons, sx, sy);
            return true;
        }
        if (shell_block && x == 6500 && y == 175 && z == -2450 &&
            !std::strcmp(state, "St_Shell_Main")) {
            enum class ShellLeg { LeaveIsland, Align, South, East };
            static ShellLeg leg = ShellLeg::LeaveIsland;
            static uint64_t hop = 0;
            const double px = player->mPosX / 4096.0, pz = player->mPosZ / 4096.0;
            if (leg == ShellLeg::LeaveIsland && px >= 3000 && pz <= 4100)
                leg = ShellLeg::Align;
            if (leg == ShellLeg::Align && pz <= 2950)
                leg = ShellLeg::South;
            if (leg == ShellLeg::South && pz <= -2050)
                leg = ShellLeg::East;
            double aim_x = 3500, aim_z = 2750;
            if (leg == ShellLeg::South) aim_z = -2550;
            if (leg == ShellLeg::East) {
                aim_x = x;
                aim_z = z;
                if (!hop && px >= 6050 && std::abs(pz - z) < 170 && !player->mIsAirborne) {
                    hop = tick;
                    std::fprintf(stderr, "[native lava shell replay] silver hop tick=%llu x=%.1f z=%.1f\n",
                                 static_cast<unsigned long long>(tick), px, pz);
                }
                if (hop && tick - hop < 32) buttons = 2;
                // Keep turning around the small rock until the shell clears its west edge.
                if (data_0209f310[0] >= 1 && px <= 6380 && pz > -2450 && std::strchr(segment, ',')) {
                    ++waypoint;
                    std::fprintf(stderr, "[native lava shell replay] west lane entry tick=%llu x=%.1f z=%.1f\n",
                                 static_cast<unsigned long long>(tick), px, pz);
                }
            }
            if (leg != ShellLeg::LeaveIsland) {
                constexpr double turn = 6.283185307179586 / 65536.0;
                const double heading = std::atan2(aim_x - px, aim_z - pz) - GetAngleToCamera(0) * turn;
                sx = static_cast<int16_t>(std::sin(heading) * 28000);
                sy = static_cast<int16_t>(-std::cos(heading) * 28000);
            }
            ntr::input_test_controls(true, buttons, sx, sy);
            return true;
        }
        if (shell_block && x == -2900 && y == 250 && z == -2000 &&
            !std::strcmp(state, "St_Shell_Main")) {
            enum class ShellLeg { WestLane, NorthOfWall, Approach, ClearIsland };
            static ShellLeg leg = ShellLeg::WestLane;
            static uint64_t hop = 0;
            const double px = player->mPosX / 4096.0, pz = player->mPosZ / 4096.0;
            // Turn after the center obstacles, before reaching the island's south wall.
            if (leg == ShellLeg::WestLane && px <= -1050) leg = ShellLeg::NorthOfWall;
            if (leg == ShellLeg::NorthOfWall && px <= -1600 && pz >= -2290) leg = ShellLeg::Approach;
            if (leg == ShellLeg::Approach && px <= -3000) leg = ShellLeg::ClearIsland;
            constexpr double turn = 6.283185307179586 / 65536.0;
            double aim_x = -1850, aim_z = -2550;
            if (leg == ShellLeg::NorthOfWall) {
                aim_x = -1775;
                aim_z = -1875;
            } else if (leg == ShellLeg::Approach) {
                // A shell hop holds its travel direction until landing. Use a long
                // steering lead and check where the current heading crosses the Star.
                aim_x = px - 1150;
                aim_z = -2130;
                const double yaw = player->mAngleY * turn;
                const double forward = (x - px) * std::sin(yaw) + (z - pz) * std::cos(yaw);
                const double side = (x - px) * std::cos(yaw) - (z - pz) * std::sin(yaw);
                if (!hop && forward >= 305 && forward <= 420 && std::abs(side) <= 65 && !player->mIsAirborne) {
                    hop = tick;
                    std::fprintf(stderr, "[native lava shell replay] second silver hop tick=%llu x=%.1f z=%.1f forward=%.1f side=%.1f\n",
                                 static_cast<unsigned long long>(tick), px, pz, forward, side);
                }
            } else if (leg == ShellLeg::ClearIsland) {
                aim_x = -3050;
                aim_z = -950;
                if (data_0209f310[0] >= 2 && !player->mIsAirborne &&
                    px < -3500 && pz >= -1650 && std::strchr(segment, ',')) {
                    ++waypoint;
                }
            }
            if (hop && tick - hop < 32) buttons = 2;
            const double heading = std::atan2(aim_x - px, aim_z - pz) - GetAngleToCamera(0) * turn;
            sx = static_cast<int16_t>(std::sin(heading) * 28000);
            sy = static_cast<int16_t>(-std::cos(heading) * 28000);
            ntr::input_test_controls(true, buttons, sx, sy);
            return true;
        }
        if (shell_block && x == -6500 && y == 250 && z == 4450 &&
            !std::strcmp(state, "St_Shell_Main")) {
            enum class ShellLeg { OpenLane, WestPastPuzzle, Approach, ClearIsland };
            static ShellLeg leg = ShellLeg::OpenLane;
            static uint64_t hop = 0;
            const double px = player->mPosX / 4096.0, pz = player->mPosZ / 4096.0;
            // Pass between the sliding puzzle and the raised islands before turning up the ramp.
            if (leg == ShellLeg::OpenLane && pz >= 1740) leg = ShellLeg::WestPastPuzzle;
            if (leg == ShellLeg::WestPastPuzzle && px <= -6100) leg = ShellLeg::Approach;
            if (leg == ShellLeg::Approach && pz >= 4580) leg = ShellLeg::ClearIsland;
            constexpr double turn = 6.283185307179586 / 65536.0;
            double aim_x = -3750, aim_z = 2200;
            if (leg == ShellLeg::WestPastPuzzle) {
                aim_x = -6900;
                aim_z = 2060;
            } else if (leg == ShellLeg::Approach) {
                aim_x = x;
                aim_z = pz + 1150;
                const double yaw = player->mAngleY * turn;
                const double forward = (x - px) * std::sin(yaw) + (z - pz) * std::cos(yaw);
                const double side = (x - px) * std::cos(yaw) - (z - pz) * std::sin(yaw);
                if (!hop && forward >= 305 && forward <= 420 && std::abs(side) <= 65 && !player->mIsAirborne) {
                    hop = tick;
                    std::fprintf(stderr, "[native lava shell replay] third silver hop tick=%llu x=%.1f z=%.1f forward=%.1f side=%.1f\n",
                                 static_cast<unsigned long long>(tick), px, pz, forward, side);
                }
            } else if (leg == ShellLeg::ClearIsland) {
                aim_x = -6200;
                aim_z = 5500;
                if (data_0209f310[0] >= 3 && pz >= 5250 && std::strchr(segment, ',')) ++waypoint;
            }
            if (hop && tick - hop < 32) buttons = 2;
            const double heading = std::atan2(aim_x - px, aim_z - pz) - GetAngleToCamera(0) * turn;
            sx = static_cast<int16_t>(std::sin(heading) * 28000);
            sy = static_cast<int16_t>(-std::cos(heading) * 28000);
            ntr::input_test_controls(true, buttons, sx, sy);
            return true;
        }
        if (shell_block && x == -6450 && y == 250 && z == -6500 &&
            !std::strcmp(state, "St_Shell_Main")) {
            enum class ShellLeg { RoundRamp, OuterLane, TurnIn, Approach, ClearIsland };
            static ShellLeg leg = ShellLeg::RoundRamp;
            static uint64_t hop = 0;
            const double px = player->mPosX / 4096.0, pz = player->mPosZ / 4096.0;
            // Go around the last ramp's high face, then use the clear outer lava lane.
            if (leg == ShellLeg::RoundRamp && px <= -7050) leg = ShellLeg::OuterLane;
            if (leg == ShellLeg::OuterLane && pz <= -4000) leg = ShellLeg::TurnIn;
            if (leg == ShellLeg::TurnIn && pz <= -5100) leg = ShellLeg::Approach;
            if (leg == ShellLeg::Approach && pz <= -6630) leg = ShellLeg::ClearIsland;
            constexpr double turn = 6.283185307179586 / 65536.0;
            double aim_x = -7600, aim_z = 5750;
            if (leg == ShellLeg::OuterLane) {
                aim_x = -7370;
                aim_z = pz - 1450;
            } else if (leg == ShellLeg::TurnIn) {
                aim_x = -6350;
                aim_z = -5500;
            } else if (leg == ShellLeg::Approach) {
                aim_x = -6560;
                aim_z = pz - 1050;
                const double yaw = player->mAngleY * turn;
                const double forward = (x - px) * std::sin(yaw) + (z - pz) * std::cos(yaw);
                const double side = (x - px) * std::cos(yaw) - (z - pz) * std::sin(yaw);
                if (!hop && forward >= 305 && forward <= 420 && std::abs(side) <= 65 && !player->mIsAirborne) {
                    hop = tick;
                    std::fprintf(stderr, "[native lava shell replay] fourth silver hop tick=%llu x=%.1f z=%.1f forward=%.1f side=%.1f\n",
                                 static_cast<unsigned long long>(tick), px, pz, forward, side);
                }
            } else if (leg == ShellLeg::ClearIsland) {
                aim_x = -4800;
                aim_z = -7250;
                if (data_0209f310[0] >= 4 && px >= -5650 && std::strchr(segment, ',')) ++waypoint;
            }
            if (hop && tick - hop < 32) buttons = 2;
            const double heading = std::atan2(aim_x - px, aim_z - pz) - GetAngleToCamera(0) * turn;
            sx = static_cast<int16_t>(std::sin(heading) * 28000);
            sy = static_cast<int16_t>(-std::cos(heading) * 28000);
            ntr::input_test_controls(true, buttons, sx, sy);
            return true;
        }
        if (shell_block && x == 6100 && y == 750 && z == -6350 &&
            !std::strcmp(state, "St_Shell_Main")) {
            static uint64_t hop = 0;
            static bool clear_ramp = false;
            const double px = player->mPosX / 4096.0, pz = player->mPosZ / 4096.0;
            constexpr double turn = 6.283185307179586 / 65536.0;
            double aim_x = px + 1500, aim_z = -7300;
            if (px >= 3550) {
                // The high ramp starts across a break in the low approach slope.
                aim_x = px + 650;
                aim_z = aim_x - 12300;
                const double yaw = player->mAngleY * turn;
                if (!hop && px >= 5310 && px <= 5400 && std::sin(yaw) > 0.6 && !player->mIsAirborne) {
                    const double landing_z = pz + (5830 - px) * std::cos(yaw) / std::sin(yaw);
                    if (landing_z >= -6790 && landing_z <= -6660) {
                        hop = tick;
                        std::fprintf(stderr, "[native lava shell replay] tall ramp hop tick=%llu x=%.1f z=%.1f projected_z=%.1f\n",
                                     static_cast<unsigned long long>(tick), px, pz, landing_z);
                    }
                }
                if (hop && !player->mIsAirborne && px >= 5780) {
                    aim_x = px + 900;
                    aim_z = aim_x - 12450;
                }
                if (px >= 6250 || data_0209f310[0] >= 5) {
                    aim_x = 7150;
                    aim_z = -5900;
                }
                // Keep riding away from the wall after the reward camera releases.
                if (px >= 7030 && player->mPosY < 60 * 4096) clear_ramp = true;
                if (clear_ramp) {
                    aim_x = 7420;
                    aim_z = pz + 1350;
                    if (pz >= -3070 && data_0209f310[0] == 5 && std::strchr(segment, ',')) ++waypoint;
                }
            }
            if (hop && tick - hop < 36) buttons = 2;
            const double heading = std::atan2(aim_x - px, aim_z - pz) - GetAngleToCamera(0) * turn;
            sx = static_cast<int16_t>(std::sin(heading) * 28000);
            sy = static_cast<int16_t>(-std::cos(heading) * 28000);
            ntr::input_test_controls(true, buttons, sx, sy);
            return true;
        }
        if (shell_block && x == -5750 && y == 400 && z == 6750 &&
            !std::strcmp(state, "St_Shell_Main")) {
            enum class ShellLeg { LeaveEast, CrossLava, OuterLane, TurnIn, Approach };
            static ShellLeg leg = ShellLeg::LeaveEast;
            static uint64_t hop = 0;
            const double px = player->mPosX / 4096.0, pz = player->mPosZ / 4096.0;
            if (leg == ShellLeg::LeaveEast && px <= 5850) leg = ShellLeg::CrossLava;
            if (leg == ShellLeg::CrossLava && px <= -6890) leg = ShellLeg::OuterLane;
            if (leg == ShellLeg::OuterLane && pz >= 6370) leg = ShellLeg::TurnIn;
            if (leg == ShellLeg::TurnIn && px >= -6780) leg = ShellLeg::Approach;
            constexpr double turn = 6.283185307179586 / 65536.0;
            double aim_x = 5500, aim_z = -2325;
            if (leg == ShellLeg::CrossLava) {
                aim_x = px - 1250;
                aim_z = -3360;
            } else if (leg == ShellLeg::OuterLane) {
                aim_x = -7420;
                aim_z = pz + 1300;
            } else if (leg == ShellLeg::TurnIn) {
                aim_x = -6400;
                aim_z = 6750;
            } else if (leg == ShellLeg::Approach) {
                aim_x = px + 1050;
                aim_z = 6600;
                const double yaw = player->mAngleY * turn;
                const double forward = (x - px) * std::sin(yaw) + (z - pz) * std::cos(yaw);
                const double side = (x - px) * std::cos(yaw) - (z - pz) * std::sin(yaw);
                if (!hop && forward >= 330 && forward <= 460 && std::abs(side) <= 70 && !player->mIsAirborne) {
                    hop = tick;
                    std::fprintf(stderr, "[native lava shell replay] power star hop tick=%llu x=%.1f z=%.1f forward=%.1f side=%.1f\n",
                                 static_cast<unsigned long long>(tick), px, pz, forward, side);
                }
            }
            if (hop && tick - hop < 36) buttons = 2;
            const double heading = std::atan2(aim_x - px, aim_z - pz) - GetAngleToCamera(0) * turn;
            sx = static_cast<int16_t>(std::sin(heading) * 28000);
            sy = static_cast<int16_t>(-std::cos(heading) * 28000);
            ntr::input_test_controls(true, buttons, sx, sy);
            return true;
        }
        if(block_replay && !std::strcmp(block_replay,"1") && level==block_level &&
           !shell_block && (!soaked_brick || (x==4400 && y==0 && z==1000))) {
            if(soaked_brick && data_0209f310[0]>=5) {
                ++waypoint;
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            dActor_c *block=nullptr;double block_distance=1e100;
            for(auto *candidate=dActor_c::FindWithActorID(block_actor,nullptr);candidate;
                candidate=dActor_c::FindWithActorID(block_actor,candidate)) {
                const double bx=double(candidate->mPosX)-player->mPosX;
                const double by=double(candidate->mPosY)-player->mPosY;
                const double bz=double(candidate->mPosZ)-player->mPosZ;
                if(candidate->aliveState!=1 || std::abs(by)>700*4096.0)continue;
                if(soaked_brick && (candidate->mAreaId!=0 ||
                    candidate->mPosX!=4400*4096 || candidate->mPosZ!=1000*4096))continue;
                const double distance=std::hypot(bx,bz);
                if(distance<block_distance){block=candidate;block_distance=distance;}
            }
            static bool block_contact_seen=false;
            static int reward_x=0,reward_z=0;
            if(block && block_distance<260*4096.0) {
                block_contact_seen=true;reward_x=block->mPosX;reward_z=block->mPosZ;
            }
            if(block_contact_seen && (!block || block_distance>=260*4096.0)) {
                // The ice sheet opens access below it; it does not spawn a coin.
                // Stop the isolated input pilot after the original break callback.
                if(block_actor==295 && !block) {
                    ntr::input_test_controls(true,0,0,0);return true;
                }
                dActor_c *coin=nullptr;double nearest=500*4096.0;
                for(auto *a=dActor_c::FindWithActorID(288,nullptr);a;
                    a=dActor_c::FindWithActorID(288,a)) {
                    if(a->aliveState!=1 || std::hypot(double(a->mPosX)-reward_x,
                       double(a->mPosZ)-reward_z)>600*4096.0)continue;
                    double d=std::hypot(double(a->mPosX)-player->mPosX,double(a->mPosZ)-player->mPosZ);
                    if(d<nearest){nearest=d;coin=a;}
                }
                sx=sy=0;
                if(coin) {
                    double angle=std::atan2(double(coin->mPosX)-player->mPosX,
                        double(coin->mPosZ)-player->mPosZ)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                    sx=static_cast<int16_t>(std::sin(angle)*18000);
                    sy=static_cast<int16_t>(-std::cos(angle)*18000);
                }
                ntr::input_test_controls(true,0,sx,sy);return true;
            }
            if(block && block_distance<260*4096.0 &&
               (!std::strcmp(state,"St_LedgeHang_Main") ||
                !std::strcmp(state,"St_Wait_Main") ||
                !std::strcmp(state,"St_Walk_Main") ||
                !std::strcmp(state,"St_OnWall_Main") ||
                !std::strcmp(state,"St_Jump_Main") ||
                !std::strcmp(state,"St_GroundPound_Main"))) {
                const double bx=double(block->mPosX)-player->mPosX;
                const double bz=double(block->mPosZ)-player->mPosZ;
                const double angle=std::atan2(bx,bz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                sx=static_cast<int16_t>(std::sin(angle)*22000);
                sy=static_cast<int16_t>(-std::cos(angle)*22000);
                static uint64_t r_until=0,climb_until=0,next_climb=0,next_pound=0;
                static bool climb_jump_pending=false,pound_jump_pending=false;
                static bool climbed_onto_block=false;
                static uint64_t block_top_since=0;
                const bool grounded_state=!std::strcmp(state,"St_Wait_Main") ||
                    !std::strcmp(state,"St_Walk_Main") || !std::strcmp(state,"St_OnWall_Main");
                const bool above_block=player->mPosY-block->mPosY>120*4096;
                if(!player->mIsAirborne && grounded_state && above_block && block_distance<90*4096.0) {
                    climbed_onto_block=true;
                    if(!block_top_since)block_top_since=tick;
                }
                if(climbed_onto_block) { sx=0;sy=0; }
                const char *pound_from_floor=std::getenv("SM64DS_PC_TEST_BLOCK_GROUND_POUND");
                const bool direct_ground_pound=pound_from_floor && !std::strcmp(pound_from_floor,"1");
                static bool direct_pound_pending=false;
                static uint64_t direct_next_jump=0,direct_r_until=0;
                if(direct_ground_pound && direct_pound_pending && !player->mIsAirborne &&
                   tick>=direct_next_jump)direct_pound_pending=false;
                if(direct_ground_pound && !direct_pound_pending && !player->mIsAirborne && grounded_state &&
                   block_distance<180*4096.0 && tick>=direct_next_jump) {
                    sx=sy=0;
                    buttons=2; // Ordinary jump, followed by the DS R ground-pound input in air.
                    direct_pound_pending=true;
                    direct_next_jump=tick+180;
                } else if(direct_ground_pound && direct_pound_pending && !player->mIsAirborne &&
                          tick+172<direct_next_jump) {
                    sx=sy=0;
                    buttons=2;
                } else if(direct_ground_pound && player->mIsAirborne && direct_pound_pending &&
                          !std::strcmp(state,"St_Jump_Main")) {
                    buttons=0x100;
                    direct_pound_pending=false;
                    direct_r_until=tick+3;
                } else if(direct_ground_pound && tick<direct_r_until) {
                    buttons=0x100;
                } else if(!direct_ground_pound && pound_jump_pending && !player->mIsAirborne && tick>=next_pound)
                    pound_jump_pending=false;
                if(!direct_ground_pound && !climbed_onto_block && !player->mIsAirborne && grounded_state &&
                   block_distance<260*4096.0 && tick>=next_climb) {
                    buttons=2; // DS B jump; the PC A binding maps here.
                    climb_jump_pending=true;
                    climb_until=tick+5;
                    next_climb=tick+90;
                } else if(!direct_ground_pound && !climbed_onto_block && !player->mIsAirborne &&
                          climb_jump_pending && tick<climb_until) {
                    buttons=2;
                } else if(!direct_ground_pound && !climbed_onto_block && climb_jump_pending && tick>=climb_until) {
                    climb_jump_pending=false;
                } else if(!direct_ground_pound && climbed_onto_block && !player->mIsAirborne && grounded_state &&
                          !pound_jump_pending && tick>=next_pound && tick>=block_top_since+100) {
                    buttons=2; // Jump from the block before pressing R in midair.
                    pound_jump_pending=true;
                    climb_until=tick+8;
                    next_pound=tick+180;
                } else if(!direct_ground_pound && player->mIsAirborne && pound_jump_pending &&
                          !std::strcmp(state,"St_Jump_Main")) {
                    buttons=0x100; // DS R while airborne initiates a ground pound.
                    r_until=tick+3;
                    pound_jump_pending=false;
                } else if(!direct_ground_pound && pound_jump_pending && !player->mIsAirborne && tick<climb_until) {
                    buttons=2; // Hold through input polling, as during the ledge approach.
                } else if(!direct_ground_pound && tick<r_until) {
                    buttons=0x100;
                }
                static const char *last_state=nullptr;
                if(!last_state || std::strcmp(last_state,state) || tick%120==0 || buttons) {
                    std::fprintf(stderr,"[native block replay] tick=%llu id=%u distance=%.1f state=%s stick=%d,%d buttons=%x\n",
                        static_cast<unsigned long long>(tick),block->uniqueID,block_distance/4096.0,
                        state,int(sx),int(sy),unsigned(buttons));
                    last_state=state;
                }
                ntr::input_test_controls(true,buttons,sx,sy);return true;
            }
        }
        // End each push waypoint once the original block has travelled far
        // enough to release its linked secret. The target lies behind the block.
        if(level==21 && std::getenv("SM64DS_PC_TEST_WDW_PLATEAU_JUMP") &&
           ((x==-2150 && z==735) || (x==-3600 && (z==3535 || z==4140)))) {
            const int homeZ=x==-2150 ? 1100 : 3150;
            const int direction=x==-2150 ? -1 : 1;
            for(auto *a=dActor_c::FindWithActorID(192,nullptr);a;a=dActor_c::FindWithActorID(192,a)) {
                if(a->mPosX!=x*4096 || a->mPosY!=y*4096)continue;
                if(direction*(a->mPosZ-homeZ*4096)<(z==4140 ? 850 : 300)*4096)continue;
                std::fprintf(stderr,"[native WDW push waypoint] tick=%llu waypoint=%u uid=%u\n",
                    static_cast<unsigned long long>(tick),waypoint,a->uniqueID);
                ++waypoint;
                settle_until=tick+20;
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
        }
        // The spin landing is a crossing gate, not a stopping point. R7
        // reached the top west of this marker, then turned back off its lip.
        // Require a real grounded top contact before continuing north.
        const bool igloo_landing_crossed=igloo_mound && x==975 && z==3000 &&
            !player->mIsAirborne && player->mFloorNormalY>=0x0f00 &&
            player->mPosX>=850*4096 && player->mPosX<=1050*4096 &&
            player->mPosZ<=3020*4096 && player->mPosZ>=2900*4096;
        const bool horizontal_reached=horizontal<=radius*4096.0 || igloo_landing_crossed;
        // A Goomba dodge must not reverse in midair to land on a marker
        // already crossed. Opt in only for the measured re-entry floor route,
        // within ordinary jump height; retain strict landings for other tests.
        const char *jump_markers=std::getenv("SM64DS_PC_TEST_REENTRY_JUMP_WAYPOINTS");
        const bool crossing_jump=jump_markers && !std::strcmp(jump_markers,"1") &&
            !route_override && replay_lava_bridge_reentered && evading &&
            player->mIsAirborne && !std::strcmp(state,"St_Jump_Main") &&
            dy<=0 && dy>=-350*4096.0;
        const bool luigi_igloo_deck=igloo_mound && player->mCharacter==1 &&
            x==975 && y==1500 && z==2150;
        const bool luigi_deck_contact=!luigi_igloo_deck ||
            (player->mMeshClsn.IsOnGround() && player->mFloorNormalY>=0xff0 &&
             std::abs(player->mPosY-1500*4096)<=10*4096 &&
             player->mPosX>=854*4096 && player->mPosX<=1154*4096 &&
             player->mPosZ>=1534*4096 && player->mPosZ<=2234*4096);
        const bool height_reached=luigi_deck_contact && (!has_y || crossing_jump ||
            (!player->mIsAirborne && std::abs(dy)<=vertical_tolerance));
        if(fine_settle && horizontal<400*4096.0 && !player->mIsAirborne) {
            // Brief ordinary stick pulses, each followed by a full natural
            // stop. Low analog input alone retains substantial DS inertia.
            static uint64_t fine_pulse_until=0;
            const bool stopped=player->mHorzSpeed==0 && !std::strcmp(state,"St_Wait_Main");
            if((horizontal_reached && height_reached && !stopped) ||
               (!horizontal_reached && (std::abs(player->mHorzSpeed)>=0x1000 ||
                 (tick>=fine_pulse_until && !stopped)))) {
                ntr::input_test_controls(true,0,0,0);return true;
            }
            if(!horizontal_reached && stopped)fine_pulse_until=tick+6;
        }
        // Optional QA route mode 3: ordinary running crouch/jump inputs for
        // a wide gap. Never change player position, velocity or actor state.
        static uint64_t route3_launch=0;
        static bool route3_jump_command=false,route3_long_jump=false;
        static unsigned downtown_gap_waypoint=~0u;
        if(jump==3) {
            // The far snow bank is deeper than the waypoint's landing radius.
            if(level==19 && x==-3680 && y==1000 && z==720 &&
               player->mPosX<-3600*4096 && player->mPosZ>=720*4096 &&
               player->mPosZ<1800*4096 && std::abs(int64_t(player->mPosY)-1000*4096)<20*4096 &&
               !player->mIsAirborne && player->mMeshClsn.IsOnGround()) {
                std::fprintf(stderr,"[native Snowman's Land replay] far bank landing tick=%llu\n",
                             static_cast<unsigned long long>(tick));
                ++waypoint;
                settle_until=tick+18;
                ntr::input_test_controls(true,0,0,0);
                return true;
            }
            const bool volcano_bully_jump = level == 15 && x == -690 && y == 2385 && z == -2500 &&
                std::getenv("SM64DS_PC_TEST_VOLCANO_ENTRY");
            const bool wdw_gap=level==21 && x==-1550 && z==-3550 &&
                std::getenv("SM64DS_PC_TEST_WDW_PLATEAU_JUMP");
            const bool downtown_gap=wdw_timed_route && x==-3560 && y==-1425 && z==750;
            const bool downtown_northwest=wdw_timed_route && x==-2425 && y==-2015 && z==-1050;
            const bool downtown_north=wdw_timed_route && x==-550 && y==-2050 && z==-1230;
            const bool downtown_crossbars=wdw_timed_route && x==-1475 && y==-2200 && z==-189;
            const bool downtown_roofs=downtown_gap || downtown_northwest || downtown_north || downtown_crossbars;
            if(downtown_roofs && downtown_gap_waypoint!=waypoint) {
                downtown_gap_waypoint=waypoint;
                route3_launch=0;
                route3_jump_command=route3_long_jump=false;
            }
            bool runway=horizontal<1600*4096.0 && player->mHorzSpeed>0x18000;
            if(wdw_gap)
                runway=player->mPosX<=-405*4096 && player->mPosY>=3490*4096 &&
                    player->mHorzSpeed>0xb000;
            if(downtown_gap)
                runway=player->mPosZ<=1865*4096 && player->mPosZ>=1750*4096 &&
                    player->mPosY>=-1450*4096 && player->mHorzSpeed>0x18000;
            if(downtown_northwest)
                runway=player->mPosZ<=275*4096 && player->mPosZ>=180*4096 &&
                    player->mPosX< -3500*4096 && player->mPosY>=-1435*4096 &&
                    player->mHorzSpeed>0x16000;
            if(downtown_north)
                runway=player->mPosX>=-2160*4096 && player->mPosX<=-1250*4096 &&
                    player->mPosY>=-1940*4096 && player->mHorzSpeed>0x10000 &&
                    std::abs(static_cast<int16_t>(player->mAngleY-0x4000))<3500;
            if(downtown_crossbars)
                runway=player->mPosX<=-375*4096 && player->mPosX>=-500*4096 &&
                    std::abs(player->mPosY+2200*4096)<15*4096 &&
                    player->mHorzSpeed>0xb000 &&
                    std::abs(static_cast<int16_t>(player->mAngleY-0xc000))<2200;
            if (level == 14 && x == 0 && y == 300 && z == -3700 &&
                std::getenv("SM64DS_PC_TEST_LAVA_RING_EXIT")) {
                runway = player->mPosZ < -2065 * 4096 && player->mPosZ > -2130 * 4096 &&
                    player->mMeshClsn.IsOnGround() && player->mHorzSpeed >= 0xe000;
            }
            if (level == 15 && std::getenv("SM64DS_PC_TEST_VOLCANO_ENTRY") &&
                ((x == -1490 && z == 525) || (x == -1380 && z == 1520))) {
                const int takeoff_z = z == 525 ? -323 : 675;
                runway = player->mPosZ >= takeoff_z * 4096 &&
                    player->mMeshClsn.IsOnGround() && player->mHorzSpeed >= 14 * 4096;
            }
            if (volcano_bully_jump) {
                runway = player->mMeshClsn.IsOnGround() && player->mPosX >= -1320 * 4096 &&
                    player->mPosX < -1190 * 4096 && player->mHorzSpeed >= 16 * 4096;
                if (player->mPosX >= -845 * 4096 && player->mIsAirborne &&
                    !std::strcmp(state, "St_LongJump_Main")) {
                    // Brake along the original jump heading over the widened stone.
                    constexpr double turn = 6.283185307179586 / 65536.0;
                    const double heading = (player->mPrevAngleY + 0x8000 - GetAngleToCamera(0)) * turn;
                    const int strength = player->mHorzSpeed > 3 * 4096 ? 32767 : 0;
                    ntr::input_test_controls(true, 0, static_cast<int16_t>(std::sin(heading) * strength),
                        static_cast<int16_t>(-std::cos(heading) * strength));
                    return true;
                }
            }
            const bool may_launch=(wdw_gap || downtown_roofs) ? !route3_launch : tick>=next_jump;
            if(runway && may_launch && !player->mIsAirborne && !std::strcmp(state,"St_Walk_Main")) {
                route3_launch=tick;next_jump=tick+100;
                route3_jump_command=false;route3_long_jump=false;
                std::fprintf(stderr,"[native trapdoor replay] runway tick=%llu speed=%d\n",
                    static_cast<unsigned long long>(tick),player->mHorzSpeed);
            }
            // Retail crouch chooses LongJump only above 0xa000 speed.
            // Keep R held while running, then hold B+R only during the real
            // crouch state. The input poll can miss a single-frame press; the
            // state-specific hold ensures retail crouch consumes it, while
            // releasing outside crouch avoids turning another move into jump.
            if(route3_launch && tick-route3_launch<18) {
                if(!std::strcmp(state,"St_Walk_Main"))buttons|=0x100;
                else if(!std::strcmp(state,"St_Crouch_Main")) {
                    buttons|=0x102;
                    if(!route3_jump_command) {
                        route3_jump_command=true;
                        std::fprintf(stderr,"[native trapdoor replay] long-jump-input tick=%llu speed=%d timer=%d\n",
                            static_cast<unsigned long long>(tick),player->mHorzSpeed,player->mStateTimer);
                    }
                }
            }
            if(route3_jump_command && !route3_long_jump && !std::strcmp(state,"St_LongJump_Main")) {
                route3_long_jump=true;
                std::fprintf(stderr,"[native trapdoor replay] long-jump tick=%llu speed=%d\n",
                    static_cast<unsigned long long>(tick),player->mHorzSpeed);
            }
        }
        // The wooden walkway starts behind a 100-unit raised face. Start
        // Yoshi's ordinary held jump close to the face, then use his original
        // flutter and air braking to land on the small base. This opt-in QA
        // pilot only sends stick and button input; retail movement is unchanged.
        if(level==19 && player->mCharacter==3 && x==1300 && y==2158 && z==300 &&
           jump==2 && std::getenv("SM64DS_PC_TEST_SNOW_IGLOO_ROUTE")) {
            static uint64_t takeoff_tick=0;
            static unsigned air_phase=0,logged_phase=~0u;
            static bool failed=false;
            constexpr double angle_unit=6.283185307179586/65536.0;
            auto steer=[&](double heading,int strength,uint16_t keys) {
                const double angle=heading-GetAngleToCamera(0)*angle_unit;
                ntr::input_test_controls(true,keys,int16_t(std::sin(angle)*strength),
                    int16_t(-std::cos(angle)*strength));
                return true;
            };
            if(failed) {ntr::input_test_controls(true,0,0,0);return true;}
            if(!takeoff_tick) {
                const double tx=1300*4096.0-player->mPosX;
                const double tz=535*4096.0-player->mPosZ;
                const double distance=std::hypot(tx,tz)/4096.0;
                if(distance>12) return steer(std::atan2(tx,tz),11000,0);
                if(player->mHorzSpeed!=0 || std::strcmp(state,"St_Wait_Main")) {
                    ntr::input_test_controls(true,0,0,0);return true;
                }
                takeoff_tick=tick;
                std::fprintf(stderr,"[native igloo walkway] takeoff tick=%llu pos=%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ);
                ntr::input_test_controls(true,2,0,0);return true;
            }
            const uint64_t elapsed=tick-takeoff_tick;
            if(!player->mIsAirborne && elapsed>6) {
                // Accept support on the measured flat base, including a
                // safe landing before its center; the next marker walks north.
                const bool landed=player->mMeshClsn.IsOnGround() &&
                    player->mFloorNormalY>=0x0ff0 &&
                    std::abs(player->mPosY-2158*4096)<=2*4096 &&
                    player->mPosX>=1270*4096 && player->mPosX<=1330*4096 &&
                    player->mPosZ>=270*4096 && player->mPosZ<=410*4096;
                std::fprintf(stderr,"[native igloo walkway] %s tick=%llu pos=%d,%d,%d state=%s\n",
                    landed?"landed":"missed",static_cast<unsigned long long>(tick),
                    player->mPosX,player->mPosY,player->mPosZ,state);
                if(landed) {++waypoint;settle_until=tick+20;}
                else failed=true;
                ntr::input_test_controls(true,0,0,0);return true;
            }
            const double distance=horizontal/4096.0;
            const double speed=std::abs(player->mHorzSpeed)/4096.0;
            if(air_phase==0 && player->mIsAirborne)air_phase=1;
            if(air_phase==1 && distance<=speed*speed/(2*.8125)+2*speed+20)air_phase=2;
            if(air_phase==2 && speed<=2)air_phase=3;
            if(air_phase==3 && player->mHorzSpeed==0 && distance>45)air_phase=1;
            if(air_phase!=logged_phase) {
                logged_phase=air_phase;
                std::fprintf(stderr,"[native igloo walkway] air tick=%llu phase=%u distance=%.1f speed=%.1f\n",
                    static_cast<unsigned long long>(tick),air_phase,distance,speed);
            }
            const bool neutral=air_phase==0 || air_phase==3;
            const double heading=air_phase==2 ? int16_t(player->mPrevAngleY+0x8000)*angle_unit : std::atan2(dx,dz);
            return steer(heading,neutral?0:16000,elapsed<55?2:0);
        }
        // Route mode 2 takes off with a neutral stick. Retail Wait prioritizes
        // entering Walk over the jump edge when both arrive together. Keep
        // the input neutral through takeoff; never alter the player state.
        // A height-aware mode2 point is a traversable step: stop retrying
        // after landing at the point. Legacy collection points have no Y and
        // retain their repeated neutral jumping until the collector finishes.
        if(jump==2 && horizontal<320*4096.0 &&
           !(has_y && horizontal_reached && height_reached)) {
            if(tick<jump_until && (!pc_sign_pound_replay_enabled() || !player->mIsAirborne)) {
                ntr::input_test_controls(true,2,0,0);return true;
            }
            if(!player->mIsAirborne && tick>=next_jump &&
               (!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main") ||
                !std::strcmp(state,"St_OnWall_Main"))) {
                if(!std::strcmp(state,"St_Wait_Main")) {
                    jump_until=tick+12;next_jump=tick+75;
                    ntr::input_test_controls(true,2,0,0);
                } else ntr::input_test_controls(true,0,0,0);
                return true;
            }
        }
        // Optional input-only tree acceptance: keep climbing after the route
        // reaches the trunk, rest at its top, then jump off. No actor/state
        // placement or save edits are involved.
        const char *tree_test=replay_fortress_island_exit?nullptr:std::getenv("SM64DS_PC_TEST_TREE_CLIMB");
        if(!route_override && !replay_fortress_island_exit && replay_owl_ride(player))return true;
        if(tree_test && !std::strcmp(tree_test,"1")) {
            static uint64_t attached_at=0;
            static const char *last_state=nullptr;
            static unsigned climb_player=0;
            static unsigned climb_waypoint=0;
            static bool reached_top=false,climb_complete=false;
            if(climb_player!=player->uniqueID){climb_player=player->uniqueID;attached_at=0;last_state=nullptr;reached_top=false;climb_complete=false;}
            if(!climb_complete && !attached_at && player->mIsAirborne && !std::strcmp(state,"St_Climb_Main")) {
                attached_at=tick;climb_waypoint=replay_course_route_waypoint;
            }
            if(attached_at) {
                const auto elapsed=tick-attached_at;
                if(!std::strcmp(state,"St_Headstand_Main"))reached_top=true;
                const char *resume=std::getenv("SM64DS_PC_TEST_TREE_RESUME");
                if(resume && !std::strcmp(resume,"1") && reached_top && elapsed>=700 &&
                   !player->mIsAirborne && player->mMeshClsn.IsOnGround() &&
                   !player->mIsNoControl && (!std::strcmp(state,"St_Wait_Main") ||
                                           !std::strcmp(state,"St_Walk_Main"))) {
                    if(replay_course_route_waypoint==climb_waypoint)++replay_course_route_waypoint;
                    std::fprintf(stderr,"[native tree replay] completed tick=%llu waypoint=%u next=%u\n",
                        static_cast<unsigned long long>(tick),climb_waypoint,replay_course_route_waypoint);
                    climb_complete=true;attached_at=0;
                    ntr::input_test_controls(true,0,0,0);
                    return true;
                }
                if(!last_state || std::strcmp(last_state,state)) {
                    std::fprintf(stderr,"[native tree replay] tick=%llu elapsed=%llu state=%s y=%d attachment=%p\n",
                        static_cast<unsigned long long>(tick),static_cast<unsigned long long>(elapsed),
                        state,player->mPosY,*reinterpret_cast<void **>(reinterpret_cast<char *>(player)+0x37c));
                    last_state=state;
                }
                ntr::input_test_controls(true,elapsed>=650 && elapsed<660 ? 2:0,
                    0,(elapsed<500 || (elapsed>=540 && elapsed<600)) ? 32767:0);
                return true;
            }
        }
        const char *dodge=std::getenv("SM64DS_PC_TEST_ROUTE_DODGE_GOOMBAS");
        if(dodge && !std::strcmp(dodge,"1") && !player->mIsAirborne && tick>=next_jump &&
           (!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main") ||
            !std::strcmp(state,"St_HoldLight_Main"))) {
            bool close=false;
            for(unsigned kind:{200u,201u,202u})
                for(auto *a=dActor_c::FindWithActorID(kind,nullptr);a;a=dActor_c::FindWithActorID(kind,a)) {
                    if(a->aliveState==1 && std::abs(a->mPosY-player->mPosY)<200*4096 &&
                       std::hypot(double(a->mPosX)-player->mPosX,double(a->mPosZ)-player->mPosZ)<360*4096.0)close=true;
                }
            if(close) {jump_until=tick+12;next_jump=tick+60;}
        }
        double jump_range=fortress_lower_started && fortress_lower ? 550.0 :
            (tree_test && !std::strcmp(tree_test,"1") ? 120.0:320.0);
        // Input-only QA for a gap reached from a moving floor. A test may
        // request its ordinary jump before the default approach threshold.
        if(const char *value=std::getenv("SM64DS_PC_TEST_ROUTE_JUMP_RANGE")) {
            char *end=nullptr;const long distance=std::strtol(value,&end,10);
            if(end && !*end && distance>=64 && distance<=1200)jump_range=distance;
        }
        static bool fortress_lower_jumped[2]{};
        if(fortress_lower_gap) {
            const unsigned gap=z==-2025?0:1;
            const int launchZ=gap==0?-1110:-2770;
            if(!fortress_lower_jumped[gap] && !player->mIsAirborne &&
               !std::strcmp(state,"St_Walk_Main") && player->mPosZ<=launchZ*4096 &&
               player->mPosZ>=(launchZ-60)*4096 && player->mHorzSpeed>0x15000) {
                fortress_lower_jumped[gap]=true;
                jump_until=tick+55;
                next_jump=tick+90;
                std::fprintf(stderr,"[native fortress lower red] running jump tick=%llu gap=%u z=%d speed=%d\n",
                             static_cast<unsigned long long>(tick),gap+1,player->mPosZ,player->mHorzSpeed);
            }
        }
        const bool fortress_reward_gap=fortress_reward_started && jump==1 && x!=4500;
        // Uphill takeoff on this original icy face selects SlopeJump, which
        // cannot steer and decelerates to a stop. Turn across the slope first
        // to request the normal jump, then steer toward the flat lower deck.
        // This opt-in pilot sends only normal stick/jump inputs.
        const bool igloo_descent=igloo_mound && jump==1 &&
            ((x==1075 && z==2300) || (x==975 && z==2150) ||
             (player->mCharacter==1 && x==1000 && y==1726 && z==2800));
        if(igloo_descent) {
            static uint64_t launch_tick=0;
            static bool landed=false;
            static unsigned air_phase=0,last_logged_phase=~0u;
            static uint64_t last_logged_tick=0;
            constexpr double angle_unit=6.283185307179586/65536.0;
            if(!launch_tick && !player->mIsAirborne &&
               player->mPosY>1650*4096 && player->mPosZ>2500*4096) {
                const int16_t takeoff=int16_t(player->mFloorAngle+0x3800);
                const bool walking=!std::strcmp(state,"St_Walk_Main");
                const bool slide_jump=!std::strcmp(state,"St_ButtSlide_Main") &&
                    player->mStatePhase==0 && player->mStateWaitTimer==0;
                // The original icy face starts a seated slide during the
                // turn. Its Jump edge is legal after the six-update delay.
                // Check the actual body heading used by the jump guard.
                const bool across_slope=std::abs(int(int16_t(
                    player->mAngleY-player->mFloorAngle)))<0x4000;
                const bool aligned=std::abs(int(int16_t(player->mAngleY-takeoff)))<0x400 &&
                    std::abs(int(int16_t(player->mPrevAngleY-takeoff)))<0x400;
                const bool ready=across_slope && player->mHorzSpeed>8*4096 &&
                    ((walking && aligned) || slide_jump);
                if(ready) {
                    launch_tick=tick;
                    std::fprintf(stderr,"[native igloo deck jump] launch tick=%llu pos=%d,%d,%d heading=%d floor_angle=%d speed=%d\n",
                        static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ,
                        int(player->mAngleY),int(player->mFloorAngle),player->mHorzSpeed);
                }
                const double angle=(takeoff-GetAngleToCamera(0))*angle_unit;
                ntr::input_test_controls(true,ready?2:0,int16_t(std::sin(angle)*32767),
                    int16_t(-std::cos(angle)*32767));
                return true;
            }
            if(launch_tick && !landed && tick-launch_tick<300) {
                if(tick-launch_tick>4 && !player->mIsAirborne) {
                    landed=true;
                    std::fprintf(stderr,"[native igloo deck jump] landed tick=%llu pos=%d,%d,%d state=%s\n",
                        static_cast<unsigned long long>(tick),player->mPosX,player->mPosY,player->mPosZ,state);
                    // Luigi's early takeoff marker describes the launch,
                    // not its lower landing. Keeping that marker active
                    // steers him back uphill after the real slope contact.
                    // Continue ordinary input toward the following deck
                    // marker, which still requires its own grounded arrival.
                    if(player->mCharacter==1 && x==1000 && y==1726 && z==2800) {
                        ++waypoint;
                        settle_until=tick;
                        const double heading=std::atan2(975*4096.0-player->mPosX,
                            2150*4096.0-player->mPosZ)/angle_unit;
                        const double angle=(heading-GetAngleToCamera(0))*angle_unit;
                        std::fprintf(stderr,"[native igloo deck jump] early marker consumed tick=%llu next=%u\n",
                            static_cast<unsigned long long>(tick),waypoint);
                        ntr::input_test_controls(true,0,int16_t(std::sin(angle)*32767),
                            int16_t(-std::cos(angle)*32767));
                        return true;
                    }
                } else {
                    const double deck_dx=975*4096.0-player->mPosX;
                    const double deck_dz=2150*4096.0-player->mPosZ;
                    const double distance=std::hypot(deck_dx,deck_dz)/4096.0;
                    const double speed=std::abs(player->mHorzSpeed)/4096.0;
                    // Air turns are capped at 0x100 per game update. Brake
                    // opposite actual travel, settle exactly to zero, then
                    // let the original zero-speed branch set a new heading.
                    if((air_phase==0 || air_phase==3) && speed<=2)++air_phase;
                    if(air_phase==1 && player->mHorzSpeed==0)air_phase=2;
                    if(air_phase==2 && distance<=speed*speed/(2*.8125)+2*speed+20)
                        air_phase=3;
                    if(air_phase==4 && player->mHorzSpeed==0 && distance>65)air_phase=2;
                    const bool neutral=air_phase==1 || air_phase==4;
                    double heading=std::atan2(deck_dx,deck_dz)/angle_unit;
                    if(air_phase==0 || air_phase==3)
                        heading=int16_t(player->mPrevAngleY+0x8000);
                    const double angle=(heading-GetAngleToCamera(0))*angle_unit;
                    const int magnitude=neutral?0:32767;
                    const uint16_t held=air_phase==4 && distance<=65 && speed==0?0:2;
                    if(air_phase!=last_logged_phase || tick-last_logged_tick>=10) {
                        last_logged_phase=air_phase;last_logged_tick=tick;
                        std::fprintf(stderr,"[native igloo deck air] tick=%llu phase=%u pos=%d,%d,%d move=%d body=%d desired=%d speed=%d distance=%.1f state=%s\n",
                            static_cast<unsigned long long>(tick),air_phase,player->mPosX,player->mPosY,player->mPosZ,
                            int(player->mPrevAngleY),int(player->mAngleY),int(player->mDesiredAngleY),
                            player->mHorzSpeed,distance,state);
                    }
                    ntr::input_test_controls(true,held,int16_t(std::sin(angle)*magnitude),
                        int16_t(-std::cos(angle)*magnitude));
                    return true;
                }
            }
        }
        const bool igloo_bank_exit=level==20 && y==0 &&
            ((x==350 && z==-150) || (x==-1400 && z==-1350) || (x==1800 && z==-50)) &&
            std::getenv("SM64DS_PC_TEST_SNOW_IGLOO_ROUTE");
        if(jump==1 && !igloo_bank_exit && !fortress_lower_gap && !(wdw_secret_star && x==3305 && y==1250 && z==825) &&
           horizontal<jump_range*4096.0 && tick>=next_jump && !igloo_descent &&
           (!fortress_reward_gap || (player->mMeshClsn.IsOnGround() && player->mHorzSpeed>=20*4096)) &&
           (!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main") ||
            (!player->mIsAirborne && !std::strcmp(state,"St_OnWall_Main")))) {
            // Hold the ordinary jump input for this opt-in igloo gap test.
            const bool igloo_gap=level==20 && player->mCharacter==1 &&
                x==-1050 && z==650 && std::getenv("SM64DS_PC_TEST_SNOW_IGLOO_ROUTE");
            jump_until=tick+(igloo_gap?48:fortress_reward_gap?55:12);next_jump=tick+75;
        }
        // These QA waypoints cross rising gaps. Keep the run-up on the near
        // block and wait until Mario can cover the gap before his apex.
        const bool sky_rising_gap=level==39 && z==0 && jump==0 &&
            ((x==-4200 && y==-4600) || (x==-3420 && y==-4420));
        if(sky_rising_gap && tick>=next_jump && player->mMeshClsn.IsOnGround() &&
           !player->mIsAirborne && !std::strcmp(state,"St_Walk_Main") &&
           int16_t(player->mPrevAngleY-0x4000)>-0x800 && int16_t(player->mPrevAngleY-0x4000)<0x800 &&
           player->mPosX>=(x==-4200 ? -4670 : -3870)*4096 &&
           player->mPosX<(x==-4200 ? -4600 : -3800)*4096 &&
           player->mHorzSpeed>=0x14000) {
            jump_until=tick+30;next_jump=tick+75;
            std::fprintf(stderr,"[native Sky gap] jump tick=%llu x=%d speed=%d\n",
                static_cast<unsigned long long>(tick),int(player->mPosX),int(player->mHorzSpeed));
        }
        if(tick<jump_until || (evading && tick<replay_reentry_jump_held_until))buttons|=2;
        // The optional post-diamond pilot requests the original belly-slide
        // recovery with a fresh input edge. Its eligibility differs from the
        // seated sliding jump; do not change either gameplay state's physics.
        if(route_override && level==35 && dy>0 && std::getenv("SM64DS_PC_TEST_DIAMOND_CONTINUE_ROUTE") &&
           !std::strcmp(state,"St_StomachSlide_Main") && player->mStatePhase==0 &&
           !(player->mStateFlags&1) && tick>=next_jump) {
            jump_until=tick+8;next_jump=tick+60;buttons|=2;
            std::fprintf(stderr,"[native diamond rise] belly-recover tick=%llu phase=%u flags=%u air=%u\n",
                static_cast<unsigned long long>(tick),unsigned(player->mStatePhase),unsigned(player->mStateFlags),unsigned(player->mIsAirborne));
        }
        // A near-apex attack in a slope jump requests Mario's original dive.
        if (route_override && level == 35 && jump == 1 && dy > 0 &&
            std::getenv("SM64DS_PC_TEST_DIAMOND_SLOPE_DIVE") &&
            !std::strcmp(state, "St_SlopeJump_Main") && player->mIsAirborne &&
            player->mHorzSpeed > 0 && player->mVertSpeed <= 10 * 4096 && player->mVertSpeed > 0)
            buttons |= 1;
        // Height-aware route points represent walkable floor positions, not
        // transient jump arcs. Only advance after the player has landed at
        // the requested height; otherwise an overhead stair edge can make
        // the route skip forward while the player falls back to the lower floor.
        const char *trapdoor_recovery=std::getenv("SM64DS_PC_TEST_TRAPDOOR_RECOVERY");
        const bool trapdoor_mode=level==46 && jump==3 && trapdoor_recovery && !std::strcmp(trapdoor_recovery,"1");
        // Optional CCM replay: leave the campfire after the original swallow
        // finishes with a fire charge. The marker is behind the fire's solid
        // support, so reaching its center is not the interaction's success gate.
        const bool ccm_fire_captured = level == 10 && waypoint == 18 &&
            x == 900 && z == -350 && player->mCharacter == 3 &&
            std::getenv("SM64DS_PC_TEST_CCM_FIRE_RETURN") && player->unk_6f4 != 0 &&
            !player->mObjInMouth && (!std::strcmp(state, "St_Walk_Main") ||
                                    !std::strcmp(state, "St_OnWall_Main"));
        bool ccm_lower_block_melted=false;
        const bool ccm_lower_test=!route_override && level==10 &&
            std::getenv("SM64DS_PC_TEST_CCM_SLIDE_PATH") && player->mCharacter==3;
        // S246's collision-mesh route places the lower ice interaction after
        // its detour around the wall; these markers follow that authored route.
        if(ccm_lower_test && waypoint==43) {
            for(auto *actor=dActor_c::FindWithActorID(18,nullptr);actor;
                actor=dActor_c::FindWithActorID(18,actor)) {
                auto *block=static_cast<daObjIceBlock_c *>(actor);
                if(block->aliveState==1 && std::abs(block->mPosX-(-919*4096))<160*4096 &&
                   std::abs(block->mPosZ-2146*4096)<160*4096 && block->mMeltTimer>0) {
                    ccm_lower_block_melted=true;break;
                }
            }
        }
        const bool ccm_lower_hold=(ccm_lower_test &&
            ((waypoint==38 && player->unk_6f4==0) ||
             (waypoint==43 && !ccm_lower_block_melted)));
        // The observed melt is the interaction gate; fire recoil can move Yoshi outside the marker radius.
        if((horizontal_reached && height_reached && !trapdoor_mode && !ccm_lower_hold) || ccm_fire_captured || ccm_lower_block_melted) {
            // Opt-in Scuttlebug QA: replay the proven ordinary inputs from
            // the same entrance marker on both visits, not from wall time.
            const char *scuttle_cycle=std::getenv("SM64DS_PC_TEST_SCUTTLEBUG_YOSHI_CYCLE");
            const char *scuttle_auto=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
            if(!route_override && level==13 && player->mCharacter==3 &&
               x==-6100 && y==2000 && z==5900 && scuttle_cycle &&
               !std::strcmp(scuttle_cycle,"1") && scuttle_auto &&
               !std::strcmp(scuttle_auto,"1") &&
               std::getenv("SM64DS_PC_TEST_LAVA_BRIDGE_LIFECYCLE")) {
                static uint64_t first_marker=0;
                if(!replay_lava_bridge_reentered) first_marker=tick;
                else if(first_marker) {
                    replay_blizzard_route_clock_shift=tick-first_marker;
                    ntr::input_test_button_schedule_shift(replay_blizzard_route_clock_shift);
                    std::fprintf(stderr,"[native Scuttlebug Yoshi cycle] marker tick=%llu first=%llu shift=%llu\n",
                        static_cast<unsigned long long>(tick),
                        static_cast<unsigned long long>(first_marker),
                        static_cast<unsigned long long>(replay_blizzard_route_clock_shift));
                }
            }
            const char *blizzard_mode = std::getenv("SM64DS_PC_TEST_BLIZZARD_CAP");
            if (!route_override && level == 19 && waypoint == 37 &&
                blizzard_mode && *blizzard_mode == '2') {
                // Reuse the first visit's input timing from the same entrance marker.
                static uint64_t first_entry = 0;
                if (!replay_lava_bridge_reentered) {
                    first_entry = tick;
                } else if (first_entry) {
                    replay_blizzard_route_clock_shift = tick - first_entry;
                    ntr::input_test_button_schedule_shift(replay_blizzard_route_clock_shift);
                    std::fprintf(stderr, "[native Blizzard cap replay] re-entry clock tick=%llu shift=%llu\n",
                                 static_cast<unsigned long long>(tick),
                                 static_cast<unsigned long long>(replay_blizzard_route_clock_shift));
                }
            }
            if (level==14 && waypoint==151 &&
                std::getenv("SM64DS_PC_TEST_LAVA_MESH_LIFT_ROUTE") &&
                std::getenv("SM64DS_PC_TEST_LAVA_BRIDGE_LIFECYCLE")) {
                // Keep ordinary recorded input synchronized with each visit
                // once Luigi reaches the same position at the course entrance.
                static uint64_t first_entry=0;
                if (!replay_lava_bridge_reentered) first_entry=tick;
                else if (first_entry) {
                    replay_lava_mesh_clock_shift=tick-first_entry;
                    ntr::input_test_button_schedule_shift(replay_lava_mesh_clock_shift);
                    std::fprintf(stderr,"[native lava log replay] re-entry clock tick=%llu shift=%llu\n",
                        static_cast<unsigned long long>(tick),
                        static_cast<unsigned long long>(replay_lava_mesh_clock_shift));
                }
            }
            if(has_y)
                std::fprintf(stderr,"[native course route] reached waypoint=%u level=%d target=%d,%d,%d tick=%llu\n",
                    waypoint,level,x,y,z,static_cast<unsigned long long>(ntr::rt_frame()));
            else
                std::fprintf(stderr,"[native course route] reached waypoint=%u level=%d target=%d,%d tick=%llu\n",
                    waypoint,level,x,z,static_cast<unsigned long long>(ntr::rt_frame()));
            ++waypoint;
            if(precise && !maintain_uphill)settle_until=tick+20;
        } else if(horizontal_reached && !(level==10 && waypoint>=32 && waypoint<=42 &&
                                           player->mCharacter==3 && player->mIsAirborne &&
                                           std::getenv("SM64DS_PC_TEST_CCM_SECOND_RED_ROUTE"))) {
            // Stay under the height target while the normal jump input retries.
            // Horizontal-only routes and their original controls are unchanged.
            sx=0;sy=0;
        } else {
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            double magnitude=precise?horizontal/(180*4096.0)*22000:22000.0;
            // Optional input-only QA approach for narrow overhead targets.
            // Slow down before the final marker so ordinary inertia cannot
            // leave the character grazing a corner after the route finishes.
            if(fine_settle && horizontal<120*4096.0)magnitude=8500;
            // Keep low-speed travel above the controller's radial deadzone.
            const double minimum=fine_settle?8500:12000;
            const double effective_minimum=maintain_uphill?22000.0:minimum;
            if(magnitude<effective_minimum)magnitude=effective_minimum;
            if(magnitude>22000)magnitude=22000;
            // Input-only QA: allow a selected run-up to use the controller's
            // full travel. Normal play and existing replays keep their inputs.
            if(const char *window=std::getenv("SM64DS_PC_TEST_ROUTE_FULL_STICK_WINDOW")) {
                unsigned first=0,last=0;char trailing=0;
                if(std::sscanf(window,"%u:%u%c",&first,&last,&trailing)==2 &&
                   first<last && last<=4096 && waypoint>=first && waypoint<last)
                    magnitude=32767;
            }
            // Isolated comparison of full controller travel on uphill ground.
            // Ground contact is bit 1; cached wall normals are not contact flags.
            const char *full_uphill=std::getenv("SM64DS_PC_TEST_ROUTE_FULL_UPHILL");
            if(full_uphill && !std::strcmp(full_uphill,"1") && has_y &&
               (player->mClsnFlags & 1) && dy>0 &&
               player->mFloorNormalY<0x0f00 && player->mFloorClass>=2 &&
               player->mFloorClass<5 && horizontal>radius*4096.0)
                magnitude=32767;
            // The isolated post-diamond comparison must reach full stick
            // travel even when the surface-class filter above does not match.
            if(route_override && level==35 && dy>0 && full_uphill && !std::strcmp(full_uphill,"1") &&
               std::getenv("SM64DS_PC_TEST_DIAMOND_CONTINUE_ROUTE"))magnitude=32767;
            if(jump==3 || passing_chomp || fortress_lower_gap)magnitude=32767;
            if(igloo_mound)magnitude=32767;
            sx=static_cast<int16_t>(std::sin(angle)*magnitude);
            sy=static_cast<int16_t>(-std::cos(angle)*magnitude);
        }
        // A long jump over the narrow crossbars needs a coast on the far
        // half, before the stick would reverse direction over the gap.
        if(wdw_timed_route && x==-1475 && y==-2200 && z==-189 && jump==3 &&
           route3_long_jump && player->mIsAirborne && player->mPosX<=-1200*4096) {
            sx=sy=0;
        }
        // Optional maze trapdoor QA: retail stick braking gives a real rider
        // callback, then a running jump leaves the tilting floor for its bank.
        if(trapdoor_mode) {
            static uint64_t landed=0,recovery=0,jump_off=0;
            static bool seen_airborne=false,recovered=false;
            if(route3_launch && !std::strcmp(state,"St_LongJump_Main") && !recovery) {
                seen_airborne=true;
                if(player->mVertSpeed<0){sx=-sx;sy=-sy;}
            }
            if(seen_airborne && !player->mIsAirborne && !landed) {
                landed=tick;
                std::fprintf(stderr,"[native trapdoor replay] landed tick=%llu\n",static_cast<unsigned long long>(tick));
            }
            if(landed && !recovery) {
                buttons=0;sx=sy=0;
                // Land consumes a pressed edge, not a continuously held
                // jump. Mario lands on the opposite side of this trapdoor;
                // leave it before its growing tilt starts a butt slide.
                if(player->mCharacter==0 && !std::strcmp(state,"St_Land_Main") &&
                   tick>=landed+4 && player->mStateTimer==0) {
                    recovery=tick;jump_off=tick;
                    std::fprintf(stderr,"[native trapdoor replay] jump-off tick=%llu\n",static_cast<unsigned long long>(tick));
                } else if(!std::strcmp(state,"St_Wait_Main") && tick>=landed+20) {
                    recovery=tick;
                    std::fprintf(stderr,"[native trapdoor replay] run-up tick=%llu\n",static_cast<unsigned long long>(tick));
                }
            }
            if(recovery) {
                if(!jump_off && !player->mIsAirborne && !std::strcmp(state,"St_Walk_Main") && player->mHorzSpeed>=0xa000) {
                    jump_off=tick;
                    std::fprintf(stderr,"[native trapdoor replay] jump-off tick=%llu\n",static_cast<unsigned long long>(tick));
                }
                buttons=jump_off && tick-jump_off<8?2:0;
                const double bank_dx=3500*4096.0-player->mPosX;
                const double bank_dz=-3900*4096.0-player->mPosZ;
                const double distance=std::hypot(bank_dx,bank_dz);
                {
                    const double angle=std::atan2(bank_dx,bank_dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                    const double magnitude=(std::min)(22000.0,distance/(180*4096.0)*22000.0);
                    sx=static_cast<int16_t>(std::sin(angle)*magnitude);
                    sy=static_cast<int16_t>(-std::cos(angle)*magnitude);
                }
                if(!recovered && jump_off && tick>jump_off+12 && !player->mIsAirborne && distance<100*4096.0) {
                    recovered=true;
                    std::fprintf(stderr,"[native trapdoor replay] safe-bank tick=%llu\n",static_cast<unsigned long long>(tick));
                }
                if(recovered){buttons=0;sx=sy=0;}
            }
        }
    }
    // Input-only QA windows follow route progress, so preceding travel and
    // door animations cannot shift combat inputs onto a different encounter.
    // Records are first:last:hex-mask:period:hold[:include-settle[:delay]]; last is exclusive.
    // Ordinary jump input at the upper snow-track corner; the original
    // slide state decides whether it is supported and can take off.
    if(big_snowman_following && level==10 && std::getenv("SM64DS_PC_TEST_BIG_SNOWMAN_JUMP")) {
        static uint64_t corner_jump=0;
        if(!corner_jump && waypoint==7 && !player->mIsAirborne &&
           player->mMeshClsn.IsOnGround() && !std::strcmp(pc_player_state_name(player),"St_ButtSlide_Main") &&
           player->mStatePhase==0 && player->mStateWaitTimer==0 &&
           player->mPosX<-3800*4096 && player->mPosY>790*4096 &&
           player->mPosZ<-1700*4096 && player->mPosZ>-1900*4096) {
            corner_jump=ntr::rt_frame();
            std::fprintf(stderr,"[native snowman corner] jump tick=%llu pos=%d,%d,%d speed=%d phase=%u wait=%u\n",
                static_cast<unsigned long long>(corner_jump),player->mPosX,player->mPosY,player->mPosZ,
                player->mHorzSpeed,unsigned(player->mStatePhase),unsigned(player->mStateWaitTimer));
        }
        if(corner_jump && ntr::rt_frame()-corner_jump<16)buttons|=2;
    }
    if(big_snowman_following && level==10 && std::getenv("SM64DS_PC_TEST_BIG_SNOWMAN_BRAKE")) {
        static unsigned lower_brake=0;
        static uint64_t lower_jump=0;
        if(lower_brake==2 && !lower_jump && waypoint==15 &&
           std::getenv("SM64DS_PC_TEST_BIG_SNOWMAN_LOWER_JUMP") &&
           !player->mIsAirborne && player->mMeshClsn.IsOnGround() &&
           !std::strcmp(pc_player_state_name(player),"St_ButtSlide_Main") &&
           player->mStatePhase==0 && player->mStateWaitTimer==0 &&
           player->mPosX<-3500*4096 && player->mPosX>-3850*4096 &&
           player->mPosZ<-3200*4096 && player->mPosZ>-3700*4096) {
            lower_jump=ntr::rt_frame();
            std::fprintf(stderr,"[native snowman lower] jump tick=%llu pos=%d,%d,%d speed=%d\n",
                static_cast<unsigned long long>(lower_jump),player->mPosX,player->mPosY,player->mPosZ,player->mHorzSpeed);
        }
        if(lower_jump && ntr::rt_frame()-lower_jump<16)buttons|=2;
        if(!lower_brake && waypoint==14 && !player->mIsAirborne &&
           player->mPosX<-900*4096 && player->mPosX>-1500*4096 &&
           player->mPosZ<-3300*4096 && player->mPosZ>-3900*4096) {
            lower_brake=1;
            std::fprintf(stderr,"[native snowman lower] brake begins tick=%llu speed=%d\n",
                static_cast<unsigned long long>(ntr::rt_frame()),player->mHorzSpeed);
        }
        if(lower_brake==1) {
            if(player->mHorzSpeed<=32*4096) {
                lower_brake=2;
                std::fprintf(stderr,"[native snowman lower] brake ends tick=%llu pos=%d,%d,%d speed=%d\n",
                    static_cast<unsigned long long>(ntr::rt_frame()),player->mPosX,player->mPosY,player->mPosZ,player->mHorzSpeed);
            } else {
                const double angle=(int(player->mPrevAngleY)+32768-GetAngleToCamera(0))*6.283185307179586/65536.0;
                sx=static_cast<int16_t>(std::sin(angle)*32767);
                sy=static_cast<int16_t>(-std::cos(angle)*32767);
                if(ntr::rt_frame()%20==0)std::fprintf(stderr,"[native snowman lower] braking tick=%llu pos=%d,%d,%d speed=%d\n",
                    static_cast<unsigned long long>(ntr::rt_frame()),player->mPosX,player->mPosY,player->mPosZ,player->mHorzSpeed);
            }
        }
    }
    buttons|=replay_route_window_buttons(waypoint);
    // Opt-in input-only QA: wait for actual travel alignment before jumping.
    // Keep holding an accepted jump through its normal ascent; never alter yaw.
    if (level == 10 && std::getenv("SM64DS_PC_TEST_CCM_ALIGNED_JUMP")) {
        static bool launched = false;
        if (waypoint != 6) launched = false;
        else {
            const double bearing = std::atan2(double(x)*4096-player->mPosX,
                                              double(z)*4096-player->mPosZ);
            const int target = int(bearing*65536/6.283185307179586);
            const int error = std::abs(int(static_cast<int16_t>(target-player->mPrevAngleY)));
            if (!launched && x == -1500 && z == -820 && (buttons & 2) && !player->mIsAirborne &&
                (player->mClsnFlags & 1) && player->mHorzSpeed > 0 && error <= 0x800) {
                launched = true;
                std::fprintf(stderr,"[native aligned jump] tick=%llu yaw=%d desired=%d target=%d error=%d speed=%d pos=%d,%d,%d\n",
                    static_cast<unsigned long long>(ntr::rt_frame()),int(player->mPrevAngleY),
                    int(player->mDesiredAngleY),target,error,player->mHorzSpeed,
                    player->mPosX,player->mPosY,player->mPosZ);
            }
            if (!launched) buttons &= ~uint16_t(2);
        }
    }
    buttons|=replay_lava_platform_jump(player, waypoint);
    if (level == 14 && std::getenv("SM64DS_PC_TEST_VOLCANO_BRIDGE_JUMP")) {
        // The saved run reaches each edge at a different frame from the first clear.
        // Request an ordinary jump at the supported takeoff points in that trace.
        static uint64_t launches[5]{};
        int crossing = -1;
        if (x == 0 && z == 3500 && !has_y) crossing = 0;
        else if (x == 1700 && z == 1700) crossing = 1;
        else if (x == 900 && z == 2100) crossing = 2;
        else if (x == 370 && z == 1250) crossing = 3;
        else if (x == 0 && z == 60) crossing = 4;
        const int px = player->mPosX / 4096;
        const int py = player->mPosY / 4096;
        const int pz = player->mPosZ / 4096;
        const bool takeoff = crossing == 0 ? py >= 285 && pz >= 3950 && pz <= 4050 :
            crossing == 1 ? pz <= 2235 && py >= 90 :
            crossing == 2 ? px <= 1440 && py >= 85 :
            crossing == 3 ? px <= 735 && py >= 80 :
            crossing == 4 && pz <= 980 && py >= 125;
        const auto frame = ntr::rt_frame();
        if (crossing >= 0) {
            auto &launch = launches[crossing];
            if (!launch && takeoff && player->mMeshClsn.IsOnGround() && !player->mIsAirborne &&
                !std::strcmp(pc_player_state_name(player), "St_Walk_Main")) {
                launch = frame;
                std::fprintf(stderr, "[native volcano exterior replay] jump=%d tick=%llu pos=%d,%d,%d\n",
                             crossing, static_cast<unsigned long long>(frame), px, py, pz);
            }
            if (launch && frame - launch < (crossing == 0 ? 36u : 48u)) buttons |= 2;
        }
    }
    if (level == 15 && jump == 0 && std::getenv("SM64DS_PC_TEST_VOLCANO_ENTRY")) {
        static uint64_t launch_tick[5]{};
        const int gap = x == -1680 && z == -445 ? 0 :
            x == -1490 && z == 525 ? 1 : x == -1380 && z == 1520 ? 2 :
            x == -750 && z == 1650 ? 3 : x == -60 && z == -1435 ? 4 : -1;
        if (gap >= 0) {
            const auto frame = ntr::rt_frame();
            const bool at_edge = gap == 0 ? player->mPosX <= -1090 * 4096 && player->mPosZ >= -935 * 4096 :
                gap == 1 ? player->mPosZ >= -340 * 4096 :
                gap == 2 ? player->mPosZ >= 670 * 4096 :
                gap == 3 ? player->mPosX >= -1210 * 4096 :
                player->mPosX >= -635 * 4096 && player->mPosZ <= -1160 * 4096;
            if (!launch_tick[gap] && at_edge && player->mMeshClsn.IsOnGround() &&
                player->mHorzSpeed >= 14 * 4096 &&
                !std::strcmp(pc_player_state_name(player), "St_Walk_Main")) {
                launch_tick[gap] = frame;
                std::fprintf(stderr, "[native volcano interior replay] jump=%d tick=%llu pos=%d,%d,%d speed=%d\n",
                    gap + 1, static_cast<unsigned long long>(frame), player->mPosX,
                    player->mPosY, player->mPosZ, player->mHorzSpeed);
            }
            if (launch_tick[gap] && frame - launch_tick[gap] < 36) buttons |= 2;
        }
    }
    ntr::input_test_controls(true,buttons,sx,sy);
    return true;
}

#include "hal/arrow_sign_replay.h"
#include "hal/fall_block_replay.h"

// Opt-in courtyard encounter QA. Submit pad input; original actors own damage,
// rewards, collision, animation and course transitions.
static bool replay_courtyard_boo(Player *p) {
    if(!std::getenv("SM64DS_PC_TEST_COURTYARD_BOO") || data_0209f2f8!=3 || !p)return false;
    const auto tick=ntr::rt_frame();
    static unsigned phase=0;
    static uint64_t began=0,jumpUntil=0,poundUntil=0,nextJump=0;
    daTrs_c *boo=nullptr;
    for(auto *a=dActor_c::FindWithActorID(209,nullptr);a;a=dActor_c::FindWithActorID(209,a))
        if(a->aliveState==1 && (a->param1&15)==5){boo=static_cast<daTrs_c *>(a);break;}
    uint16_t buttons=0;int16_t sx=0,sy=0;
    auto steer=[&](double dx,double dz,double magnitude) {
        const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        sx=static_cast<int16_t>(std::sin(angle)*magnitude);sy=static_cast<int16_t>(-std::cos(angle)*magnitude);
    };
    if(!p->mIsNoControl && !p->mIsControlDisabled) {
        const char *state=pc_player_state_name(p);
        const bool grounded=!p->mIsAirborne && (!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main") || !std::strcmp(state,"St_Land_Main"));
        if(boo) {
            const double dx=double(boo->mPosX)-p->mPosX,dz=double(boo->mPosZ)-p->mPosZ;
            const double distance=std::hypot(dx,dz)/4096.0;
            const double colliderDistance=std::hypot(double(boo->mdCcAcPos_c.pos.x)-p->mdCcAcPos_c.pos.x,
                                                     double(boo->mdCcAcPos_c.pos.z)-p->mdCcAcPos_c.pos.z)/4096.0;
            const double contactRadius=(double(boo->mdCcAcPos_c.radius)+double(p->mdCcAcPos_c.radius))/4096.0;
            if(phase>=2 && tick%2==0) {
                auto trace=[&](const char *name,dCcAcPos_c &c) {
                    std::fprintf(stderr,"[courtyard collider] tick=%llu name=%s pos=%.1f,%.1f,%.1f radius=%.1f height=%.1f flags=%x vuln=%x hit=%x other=%u step=%u\n",
                        static_cast<unsigned long long>(tick),name,double(c.pos.x)/4096,double(c.pos.y)/4096,double(c.pos.z)/4096,double(c.radius)/4096,double(c.height)/4096,
                        unsigned(c.flags),unsigned(c.vulnFlags),unsigned(c.hitFlags),unsigned(c.otherOwner),unsigned(p->mStateStep));
                };
                trace("boo",boo->mdCcAcPos_c);trace("body",p->mdCcAcPos_c);trace("attack",p->mAttackClsn);
            }
            if(phase==0) {
                // Turn away using movement so the original Boo facing test
                // makes him visible; give the player room for a vertical jump.
                steer(-dx,-dz,22000);
                if(distance>320 && boo->mOpacity==255){phase=1;began=tick;}
            } else if(phase==1) {
                // Neutral input preserves the away-facing heading. The Boo
                // closes the gap through its original chase state.
                if(boo->mOpacity<255 && tick-began>60){phase=0;}
                // The Boo cylinder is offset behind its visible center. Jump
                // 30 units before body contact, giving time to rise and arm
                // the pound while the original chase closes the remaining gap.
                else if(grounded && colliderDistance<contactRadius+30 && boo->mOpacity==255 && tick>=nextJump) {
                    phase=2;jumpUntil=tick+8;began=tick;buttons=2;
                }
            } else if(phase==2) {
                if(tick<jumpUntil)buttons=2;
                if(p->mIsAirborne && p->mPosY>boo->mPosY+60*4096 && distance<260) {
                    phase=3;poundUntil=tick+4;buttons=0x100;
                } else if(tick-began>100 && grounded){phase=0;}
            } else {
                if(tick<poundUntil)buttons=0x100;
                if(grounded && tick>poundUntil+20){phase=0;nextJump=tick+30;}
            }
            if(tick%30==0 || buttons)std::fprintf(stderr,"[courtyard Boo pilot] tick=%llu phase=%u uid=%u state=%u opacity=%u distance=%.1f player=%s heading=%d buttons=%x\n",static_cast<unsigned long long>(tick),phase,boo->uniqueID,unsigned(boo->unk_5cc),unsigned(boo->mOpacity),distance,state,int(p->mAngleY),unsigned(buttons));
        } else if(auto *cage=dActor_c::FindWithActorID(212,nullptr)) {
            const double dx=double(cage->mPosX)-p->mPosX,dz=double(cage->mPosZ)-p->mPosZ;
            const double distance=std::hypot(dx,dz)/4096.0;
            steer(dx,dz,18000);
            if(grounded && distance<220 && tick>=nextJump){jumpUntil=tick+8;nextJump=tick+100;}
            if(tick<jumpUntil)buttons=2;
            if(tick%30==0)std::fprintf(stderr,"[courtyard cage pilot] tick=%llu uid=%u distance=%.1f player=%s\n",static_cast<unsigned long long>(tick),cage->uniqueID,distance,state);
        }
    }
    ntr::input_test_controls(true,buttons,sx,sy);return true;
}

// Input-only course lifecycle QA: use the original Exit Course menu and
// entrance. The Dark World check observes a fresh platform cycle at re-entry.
static bool replay_lava_bridge_lifecycle() {
    const char *mode=std::getenv("SM64DS_PC_TEST_LAVA_BRIDGE_LIFECYCLE");
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!mode || std::strcmp(mode,"1") || !automation || std::strcmp(automation,"1"))return false;
    int course_level=14;
    if(const char *configured=std::getenv("SM64DS_PC_TEST_LAVA_COURSE_LEVEL")) {
        const int requested=std::atoi(configured);
        if(requested>=0 && requested<52)course_level=requested;
    }
    const bool snow_mission_qa = course_level==19 &&
        (std::getenv("SM64DS_PC_TEST_MONEYBAGS_COMBAT") ||
         std::getenv("SM64DS_PC_TEST_FLYGUY_FIREBALL"));
    unsigned lifecycle_mission=0;
    if(const char *configured=std::getenv("SM64DS_PC_TEST_LIFECYCLE_MISSION")) {
        char *end=nullptr;const long requested=std::strtol(configured,&end,10);
        if(end!=configured && !*end && requested>=1 && requested<=7)
            lifecycle_mission=static_cast<unsigned>(requested);
    }
    const unsigned mission_target=lifecycle_mission ? lifecycle_mission-1 : unsigned(pc_test_mission()-1);
    static int phase=0;static uint64_t began=0,jumpUntil=0,nextJump=0;
    const auto tick=ntr::rt_frame();
    auto event=[&](const char *name){std::fprintf(stderr,"[native lava bridge lifecycle] %s tick=%llu level=%d phase=%d\n",name,static_cast<unsigned long long>(tick),int(data_0209f2f8),phase);};
    if(phase>=4){
        if(course_level==35 && replay_lava_bridge_reentered){ntr::input_test_controls(true,0,0,0);return true;}
        if(course_level==28 && std::getenv("SM64DS_PC_TEST_RAINBOW_REENTRY_READY") && !std::getenv("SM64DS_PC_TEST_RAINBOW_REPEAT_RIDE")){ntr::input_test_controls(true,0,0,0);return true;}
        return false;
    }
    if(!phase) {
        // The initial course selector can appear much later than the early
        // boot button pulses when shaders/assets are cold. For the
        // opt-in re-entry replays, select the requested mission from the
        // selector's actual state instead of relying on guessed poll times.
        if(snow_mission_qa || lifecycle_mission) {
            unsigned selected=0,selectionPhase=0,selectionMode=0,confirmed=0,selectionReady=0;
            if(pc_star_select_status(&selected,&selectionPhase,&selectionMode,&confirmed,&selectionReady)) {
                const unsigned target=mission_target;
                uint16_t menuButtons=0;
                if(selectionReady && !confirmed && selectionMode==0 && tick%20<3)
                    menuButtons=selected==target?1:selected<target?0x10:0x20;
                else if(selectionReady && !confirmed && selectionMode==2 && selected==target && tick%20<3)
                    menuButtons=1;
                if(menuButtons)
                    std::fprintf(stderr,"[%s] tick=%llu selected=%u target=%u mode=%u phase=%u buttons=%x\n",
                        lifecycle_mission?"native lifecycle mission menu":"native Moneybags mission menu",
                        static_cast<unsigned long long>(tick),selected,target,selectionMode,selectionPhase,unsigned(menuButtons));
                ntr::input_test_controls(true,menuButtons,0,0);
                return true;
            }
        }
        // Optional input-replay checkpoint: a wall-contact target cannot be
        // reached through its collider. Let the caller leave after the planned
        // contact/back-away interval, using the original Exit Course controls.
        bool initial_route_ready = replay_course_route_complete;
        if (const char *text = std::getenv("SM64DS_PC_TEST_LIFECYCLE_EXIT_TICK")) {
            char *end = nullptr;
            const auto requested = std::strtoull(text, &end, 10);
            int exit_level = course_level;
            if (const char *level_text = std::getenv("SM64DS_PC_TEST_LIFECYCLE_EXIT_LEVEL")) {
                char *level_end = nullptr;
                const long level = std::strtol(level_text, &level_end, 10);
                if (level_end != level_text && !*level_end && level >= 0 && level < 52)
                    exit_level = static_cast<int>(level);
            }
            if (end != text && !*end && requested > 0 && requested <= 60000 &&
                tick >= requested && data_0209f2f8 == exit_level)
                initial_route_ready = true;
        }
        // Some reset tests need a minimum dwell in the original course after
        // the route reaches its observation point (for example, to let a
        // native falling actor finish its cycle). This opt-in gate only delays
        // the lifecycle menu; it never changes player or course behavior.
        if (const char *text = std::getenv("SM64DS_PC_TEST_LIFECYCLE_MIN_EXIT_TICK")) {
            char *end = nullptr;
            const auto requested = std::strtoull(text, &end, 10);
            if (end != text && !*end && requested > 0 && requested <= 60000 &&
                tick < requested)
                initial_route_ready = false;
        }
        if(!initial_route_ready)return false;
        if(course_level==21 && Event::GetBit(0))return false;
        if(course_level==35 && !replay_dark_world_extending_cross_settled)return false;
        if(std::getenv("SM64DS_PC_TEST_UDLIFT_RETURN") && !replay_udlift_return_complete)return false;
        if(std::getenv("SM64DS_PC_TEST_RAINBOW_LIFT_RETURN") && !replay_rainbow_lift_return_complete)return false;
        // For bookshelf reset tests, don't leave until the original shelf has
        // completed its native slide and cleanup after all three book hits.
        if(std::getenv("SM64DS_PC_TEST_BOOK_PUZZLE") && !replay_book_puzzle_complete)return false;
        if(std::getenv("SM64DS_PC_TEST_FURNITURE_ENCOUNTER") && !replay_furniture_complete)return false;
        phase=1;began=tick;event("exit-request");
    }
    uint64_t lifecycle_timeout=12000;
    if(const char *configured_timeout=std::getenv("SM64DS_PC_TEST_LAVA_LIFECYCLE_TIMEOUT")) {
        const unsigned long long requested=std::strtoull(configured_timeout,nullptr,10);
        if(requested>=12000 && requested<=60000)lifecycle_timeout=requested;
    }
    if(tick-began>lifecycle_timeout){phase=4;event("timeout");return false;}
    auto *p=static_cast<Player *>(data_0209f394[0]);
    const bool ready=p && p->aliveState==1 && !p->mIsNoControl && !p->mIsControlDisabled;
    uint16_t buttons=0;int16_t sx=0,sy=0;
    auto controls=[&](){ntr::input_test_controls(true,buttons,sx,sy);return true;};
    if(phase==1) {
        if((data_0209f2f8==2 || data_0209f2f8==4 || (course_level==21 && data_0209f2f8==5)) && ready) {
            phase=2;event("castle-return");
            const char *crate_mode=std::getenv("SM64DS_PC_TEST_CRATE");
            if(crate_mode && !std::strcmp(crate_mode,"pound-reentry"))++pc_crate_reentry_epoch;
            replay_course_route_waypoint=0;replay_course_route_complete=false;
        }
        else {
            if(!data_0209f2c4){if(ready && tick%45<3)buttons=8;}
            else if(data_0209f248==3 && tick%45<3)buttons=data_0209f2e0==3?1:0x80;
            return controls();
        }
    }
    if(phase==2) {
        unsigned selected=0,selectionPhase=0,selectionMode=0,confirmed=0,selectionReady=0;
        if(pc_star_select_status(&selected,&selectionPhase,&selectionMode,&confirmed,&selectionReady)) {
            if(course_level==28 && std::getenv("SM64DS_PC_TEST_RAINBOW_CASTLE_ENTRY"))return replay_rainbow_castle_entry();
            const bool select_mission=course_level==21 || std::getenv("SM64DS_PC_TEST_OWL_CYCLE") ||
                snow_mission_qa || lifecycle_mission;
            const unsigned target=select_mission ? mission_target:0;
            if(selectionReady && !confirmed && selectionMode==0 && tick%20<3)
                buttons=select_mission ? (selected==target ? 1 : selected<target ? 0x10 : 0x20)
                                       : (selected==target && selectionPhase==2 ? 1 : 0x20);
            else if(selectionReady && !confirmed && selectionMode==2 && selected==target &&
                    tick%20<3)
                buttons=1; // Original Yoshi character choice needs a second confirm edge.
            return controls();
        }
        if(data_0209f2f8==course_level && ready) {
            phase=3;began=tick;event("original-course-reentry");
            if(course_level==35){replay_lava_bridge_reentered=true;phase=4;return controls();}
            if(course_level==28 && std::getenv("SM64DS_PC_TEST_RAINBOW_REENTRY_READY") && !std::getenv("SM64DS_PC_TEST_RAINBOW_REPEAT_RIDE")){phase=4;return controls();}
            if(course_level==12) {
                auto *shelf=static_cast<daTrsTrap_c *>(dActor_c::FindWithActorID(158,nullptr));
                std::fprintf(stderr,"[bookshelf lifecycle] event=reentry-entry tick=%llu shelf=%s state=%u flags=%02x index=%d\n",
                    static_cast<unsigned long long>(tick),shelf&&shelf->aliveState==1?"present":"absent",
                    shelf&&shelf->aliveState==1?unsigned(shelf->mState):0u,
                    shelf&&shelf->aliveState==1?unsigned(shelf->mBookFlags):0u,
                    shelf&&shelf->aliveState==1?int(shelf->mIndex):-1);
                std::fflush(stderr);
            }
            replay_lava_bridge_reentered=true;
            replay_course_route_waypoint=0;
            const char *route=std::getenv("SM64DS_PC_TEST_LAVA_REENTRY_ROUTE");
            if(!route || !*route)route=std::getenv("SM64DS_PC_TEST_COURSE_ROUTE");
            if(route) {
                // On re-entry, resume the ordinary course route at its first
                // waypoint for this course instead of replaying the castle
                // approach from the beginning.
                unsigned index=0;const char *segment=route;
                while(segment && *segment) {
                    int route_level=-1;
                    if(std::sscanf(segment,"%d:",&route_level)==1 && route_level==course_level) {
                        replay_course_route_waypoint=index;break;
                    }
                    const char *next=std::strchr(segment,',');segment=next?next+1:nullptr;++index;
                }
            }
            replay_course_route_complete=false;
            return false;
        }
        // An entry through the development picker returns to the lobby. Feed
        // the existing route controller a private, geometry-reviewed castle
        // path; it must reach the actual basement painting through real doors.
        if(const char *castle_route=std::getenv("SM64DS_PC_TEST_LAVA_CASTLE_ROUTE")) {
            if(!replay_course_route_complete) {
                if(data_0209f2c4) {if(tick%45<3)buttons=8;return controls();}
                if(replay_course_route(castle_route))return true;
                if(!replay_course_route_complete)return controls();
                event("painting-approach");
            }
        }
        if(course_level==28 && replay_course_route_complete && replay_rainbow_castle_entry())return true;
        if(replay_course_route_complete && replay_courtyard_boo(p))return true;
        if(course_level!=14 || data_0209f2f8!=4 || !ready)return controls();
        if(data_0209d660){if(tick%45<3)buttons=1;return controls();}
        // Original level4 exit/painting at(-1350,-1100,-3850), facing south.
        const double dx=-1350*4096.0-p->mPosX,dz=-4150*4096.0-p->mPosZ;
        const char *state=pc_player_state_name(p);
        // Measure takeoff from the painting plane, not the steering target
        // behind it. An early jump lands at the wall before crossing the exit.
        // Neutralize Walk/OnWall first so Wait cannot consume the jump edge.
        const double paintingDistance=std::hypot(dx,-3850*4096.0-p->mPosZ);
        if(tick<jumpUntil){buttons=2;return controls();}
        if(paintingDistance<220*4096.0 && tick>=nextJump && !p->mIsAirborne &&
           (!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main") ||
            !std::strcmp(state,"St_OnWall_Main"))) {
            if(!std::strcmp(state,"St_Wait_Main")) {
                jumpUntil=tick+12;nextJump=tick+75;buttons=2;event("painting-neutral-takeoff");
            }
            return controls();
        }
        const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        sx=static_cast<int16_t>(std::sin(angle)*22000);sy=static_cast<int16_t>(-std::cos(angle)*22000);
        return controls();
    }
    if(phase==3 && course_level==12 && data_0209f2f8==12 && tick%120==0) {
        auto *shelf=static_cast<daTrsTrap_c *>(dActor_c::FindWithActorID(158,nullptr));
        std::fprintf(stderr,"[bookshelf lifecycle] event=course-sample tick=%llu shelf=%s state=%u flags=%02x index=%d\n",
            static_cast<unsigned long long>(tick),shelf&&shelf->aliveState==1?"present":"absent",
            shelf&&shelf->aliveState==1?unsigned(shelf->mState):0u,
            shelf&&shelf->aliveState==1?unsigned(shelf->mBookFlags):0u,
            shelf&&shelf->aliveState==1?int(shelf->mIndex):-1);
        std::fflush(stderr);
    }
    if(phase==3 && replay_course_route_complete){phase=4;event("done");}
    return false;
}

// Input-only heart course cycle. Original menus, stage transitions, actors,
// damage and healing remain responsible for every observed gameplay change.
static bool replay_healing_heart_cycle() {
    const char *mode=std::getenv("SM64DS_PC_TEST_HEART");
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    const char *route=std::getenv("SM64DS_PC_TEST_HEART_RETURN_ROUTE");
    if(!mode || std::strcmp(mode,"cycle") || !automation || std::strcmp(automation,"1") || !route || !*route)return false;
    enum {FIRST,EXIT,CASTLE,RETURN_ROUTE,SECOND,FINISHED};
    static int phase=FIRST,visit=1;
    static unsigned heartId=0;
    static uint64_t contactAt=0;
    const auto tick=ntr::rt_frame();
    auto *p=static_cast<Player *>(data_0209f394[0]);
    auto *heart=data_0209f2f8==6?static_cast<daObjHeart_c *>(dActor_c::FindWithActorID(297,nullptr)):nullptr;
    auto ready=[&](){return p && p->aliveState==1 && !p->mIsNoControl && !p->mIsControlDisabled;};
    auto event=[&](const char *name){std::fprintf(stderr,
        "[native heart cycle] event=%s visit=%d tick=%llu uid=%u level=%d health=%d\n",
        name,visit,static_cast<unsigned long long>(tick),heart?unsigned(heart->uniqueID):heartId,
        int(data_0209f2f8),p?p->GetHealth():-1);};
    uint16_t buttons=0;
    auto controls=[&](){ntr::input_test_controls(true,buttons,0,0);return true;};
    if(phase==EXIT) {
        if(data_0209f2f8==2 && p && p->aliveState==1) {
            phase=CASTLE;replay_course_route_waypoint=0;replay_course_route_complete=false;
            event("castle-return");
        } else {
            if(!data_0209f2c4) {if(ready() && tick%45<3)buttons=8;}
            else if(data_0209f248==11 && tick%45<3)buttons=4;
            else if(data_0209f248==3 && tick%45<3)buttons=data_0209f2e0==3?1:0x80;
            return controls();
        }
    }
    if(phase==CASTLE) {
        unsigned selected=0,selectionPhase=0,selectionMode=0,confirmed=0,selectionReady=0;
        if(pc_star_select_status(&selected,&selectionPhase,&selectionMode,&confirmed,&selectionReady))
            return false; // Existing ordinary Mission2 menu pilot handles this.
        if(data_0209f2f8==6 && ready()) {
            visit=2;phase=RETURN_ROUTE;contactAt=0;
            event("course-reentry");
        } else {
            if(data_0209f2f8==2 && ready()) {replay_course_route(route);return true;}
            if(data_0209d660 && tick%45<3)buttons=1;
            return controls();
        }
    }
    if(phase==RETURN_ROUTE) {
        if(data_0209f2f8!=6 || !ready())return controls();
        if(!replay_course_route_complete) {replay_course_route(route);return true;}
        phase=SECOND;heartId=heart?heart->uniqueID:0;event("return-route-complete");
    }
    if(phase==FINISHED)return controls();
    if((phase==FIRST || phase==SECOND) && heart && heart->aliveState==1 && ready()) {
        if(!heartId){heartId=heart->uniqueID;event("initial-heart");}
        if(heart->mWasTouched && p->GetHealth()==8) {
            if(!contactAt){contactAt=tick;event("healed-contact");}
            if(tick>=contactAt+360) {
                if(phase==FIRST) {phase=EXIT;event("exit-request");return controls();}
                phase=FINISHED;event("repeat-healing-complete");return controls();
            }
        }
    }
    return false;
}

// End-to-end Battlefield question-block reward re-entry QA. The player,
// block, course transition, menu, and flower all use ordinary game logic.
static bool replay_question_block_reentry() {
    const char *enabled=std::getenv("SM64DS_PC_TEST_QUESTION_BLOCK_REENTRY");
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!enabled || std::strcmp(enabled,"1") || !automation || std::strcmp(automation,"1"))return false;
    enum {INITIAL_ROUTE,FIRST_HIT,EXIT,CASTLE,RETURN_ROUTE,SECOND_HIT,FINISHED};
    static int phase=INITIAL_ROUTE,visits=0;
    static unsigned block_uid=0;
    static uint64_t jump_until=0,next_jump=0,last_event=0;
    static unsigned reward_flags_baseline=0;
    static bool reward_wings_baseline=false;
    static bool reward_vanish_baseline=false,vanish_expiry_observed=false;
    static bool reward_metal_baseline=false,metal_expiry_observed=false;
    const auto tick=ntr::rt_frame();
    auto *p=static_cast<Player *>(data_0209f394[0]);
    uint16_t buttons=0;int16_t sx=0,sy=0;
    auto controls=[&](){ntr::input_test_controls(true,buttons,sx,sy);return true;};
    auto ready=[&](){return p && p->aliveState==1 && !p->mIsNoControl && !p->mIsControlDisabled;};
    auto event=[&](const char *name,unsigned uid=0){std::fprintf(stderr,
        "[native question reentry] event=%s visit=%d tick=%llu block=%u level=%d\n",
        name,visits,static_cast<unsigned long long>(tick),uid,int(data_0209f2f8));};
    if(phase==INITIAL_ROUTE) {
        if(data_0209f2f8==6 && replay_course_route_complete && ready()) {
            ++visits;phase=FIRST_HIT;next_jump=tick;event("initial-course-ready");
        } else return false;
    }
    if(phase==EXIT) {
        if(data_0209f2f8==2 && p && p->aliveState==1) {
            phase=CASTLE;replay_course_route_waypoint=0;replay_course_route_complete=false;
            event("castle-return");
        }
        else {
            if(!data_0209f2c4) {if(ready() && tick%45<3){buttons=8;event("pause-request");}}
            // State 11 is the full-screen pause map; IsButtonInputValid only
            // accepts Start/Select while pause is active, so B is ignored.
            else if(data_0209f248==11 && tick%45<3)buttons=4;
            else if(data_0209f248==3 && tick%45<3)buttons=data_0209f2e0==3?1:0x80;
            return controls();
        }
    }
    if(phase==CASTLE) {
        unsigned selected=0,selectionPhase=0,selectionMode=0,confirmed=0,selectionReady=0;
        if(pc_star_select_status(&selected,&selectionPhase,&selectionMode,&confirmed,&selectionReady)) {
            if(selectionReady && !confirmed && selectionMode==0 && tick%20<3)
                buttons=selected==0 && selectionPhase==2?1:0x20;
            return controls();
        }
        if(data_0209f2f8==6 && ready()) {
            ++visits;
            phase=RETURN_ROUTE;replay_course_route_waypoint=0;replay_course_route_complete=false;
            next_jump=tick;event("course-reentry");return controls();
        }
        if(!p || p->aliveState!=1)return controls();
        if(data_0209d660){if(tick%45<3)buttons=1;return controls();}
        if(!ready())return controls();
        static const char *route=
            "2:-1000:1400:60,2:-2100:600:50,2:-2300:500:40,2:-2750:50:40,"
            "2:-2800:-700:50,2:-3400:-700:50,2:-3700:-450:40,2:-5200:-450:40:1,"
            "6:-6200:6400:100,6:-4100:0:6700:40:0,6:-3200:0:6700:40:0,6:294:0:6400:5:0";
        replay_course_route(route);
        return true;
    }
    if(phase==RETURN_ROUTE) {
        static const char *route=
            "6:-6200:6400:100,6:-4100:0:6700:40:0,6:-3200:0:6700:40:0,6:294:0:6400:5:0";
        if(data_0209f2f8!=6)return controls();
        replay_course_route(route);
        if(replay_course_route_complete && ready()) {
            phase=SECOND_HIT;block_uid=0;next_jump=tick;event("return-route-complete");
        }
        return true;
    }
    if(phase==FINISHED) {
        if(p && p->aliveState==1 && p->param1==1 && !p->mIsVanish &&
           !p->mPowerupTimer && !vanish_expiry_observed) {
            vanish_expiry_observed=true;event("vanish-expired");
        }
        if(p && p->aliveState==1 && p->param1==2 && !p->mIsMetal &&
           !p->mPowerupTimer && !metal_expiry_observed) {
            metal_expiry_observed=true;event("metal-expired");
        }
        return controls();
    }
    if(data_0209f2f8!=6 || !p || p->aliveState!=1)return false;
    const auto *state=pc_player_state_name(p);
    if(data_0209d660) {if(tick%45<3)buttons=1;return controls();}
    daObjHatenaBlock_c *block=nullptr;double nearest=1e100;
    for(auto *a=dActor_c::FindWithActorID(20,nullptr);a;a=dActor_c::FindWithActorID(20,a)) {
        auto *candidate=static_cast<daObjHatenaBlock_c *>(a);
        if(a->aliveState!=1 || (block_uid && a->uniqueID!=block_uid))continue;
        const double d=std::hypot(double(a->mPosX)-p->mPosX,double(a->mPosZ)-p->mPosZ);
        if(d<nearest){nearest=d;block=candidate;}
    }
    if(!block || nearest>100*4096.0 || !ready())return controls();
    if(!block_uid){block_uid=block->uniqueID;reward_flags_baseline=p->mStateFlags;
        reward_wings_baseline=p->mHasWings!=0;reward_vanish_baseline=p->mIsVanish!=0;
        reward_metal_baseline=p->mIsMetal!=0;
        event("selected-block",block_uid);}
    if(block->mState!=0 && block->mState!=2) {
        return controls();
    }
    if(block->mState==0 && !p->mIsAirborne &&
       (!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main")) && tick>=next_jump) {
        jump_until=tick+12;next_jump=tick+90;event("jump",block_uid);
    }
    if(block->mState==0 && tick<jump_until)buttons=2;
    if(block->mState==2 && !last_event) {
        last_event=tick;event("popped",block_uid);
    }
    // Observe the character's original reward state. Never grant a power-up
    // from the replay: only ordinary block contact and item pickup may do so.
    const bool reward_active=p->param1==0 ? (p->mHasWings && !reward_wings_baseline) :
        p->param1==1 ? (p->mIsVanish && !reward_vanish_baseline) :
        p->param1==2 ? (p->mIsMetal && !reward_metal_baseline) :
        (p->param1==3 && (p->mStateFlags&0x1000u) && !(reward_flags_baseline&0x1000u));
    if(block->mState==2 && reward_active && last_event) {
        event("reward-active",block_uid);
        if(visits==1) {phase=EXIT;block_uid=0;last_event=0;event("exit-request");}
        else {phase=FINISHED;event("repeat-reward-complete");}
    }
    return controls();
}

// Input-only approach to the authored question switch. No switch/save writes.
static bool replay_hatena_switch_controls() {
    const char *enabled=std::getenv("SM64DS_PC_TEST_HATENA_SWITCH");
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!enabled || std::strcmp(enabled,"1") || !automation || std::strcmp(automation,"1"))return false;
    auto *p=static_cast<Player *>(data_0209f394[0]);
    if(data_0209f2f8!=31 || !p || p->aliveState!=1)return false;
    auto *sw=static_cast<daObjHatenaSwitch_c *>(dActor_c::FindWithActorID(26,nullptr));
    if(!sw || sw->aliveState!=1)return false;
    const auto tick=ntr::rt_frame();
    uint16_t buttons=0;int16_t sx=0,sy=0;
    const bool saved=(reinterpret_cast<const SaveData *>(data_0209caa0)->flags1&0x80000000u)!=0;
    const char *state=pc_player_state_name(p);
    static bool dropped=false,completed=false;
    static uint64_t jump_until=0,next_jump=0,pound_until=0;
    if(data_0209d660) {
        if(tick%30<3)buttons=1;
    } else if(saved) {
        if(!sw->mTalking && !completed) {
            completed=true;
            std::fprintf(stderr,"[native question switch replay] event=complete tick=%llu saved=1\n",
                static_cast<unsigned long long>(tick));
        }
    } else if(!p->mIsNoControl && !p->mIsControlDisabled) {
        const double dx=double(sw->mPosX)-p->mPosX,dz=double(sw->mPosZ)-p->mPosZ;
        const double distance=std::hypot(dx,dz);
        if(!std::strcmp(state,"St_Fly_Main")) {
            if(!dropped && distance<120*4096.0) {
                dropped=true;pound_until=tick+8;buttons=chomp_replay_button(0x400);
                std::fprintf(stderr,"[native question switch replay] event=ground-pound tick=%llu x=%d y=%d z=%d\n",
                    static_cast<unsigned long long>(tick),p->mPosX,p->mPosY,p->mPosZ);
            }
            if(tick<pound_until)buttons=chomp_replay_button(0x400);
        } else if(std::strcmp(state,"St_GroundPound_Main")) {
            if(distance>35*4096.0) {
                const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                sx=static_cast<int16_t>(std::sin(angle)*22000);
                sy=static_cast<int16_t>(-std::cos(angle)*22000);
            }
            if(!p->mIsAirborne && distance<400*4096.0 && tick>=next_jump) {
                jump_until=tick+12;next_jump=tick+100;
            }
            if(tick<jump_until)buttons=2;
        }
    }
    ntr::input_test_controls(true,buttons,sx,sy);return true;
}

// Input-only action-button conversation with the original castle light actor.
static bool replay_castle_light_talk_controls() {
    const char *enabled=std::getenv("SM64DS_PC_TEST_LIGHT_BEAM_TALK");
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    const bool cycle=enabled && !std::strcmp(enabled,"cycle");
    if(!enabled || (!cycle && std::strcmp(enabled,"1")) || !automation || std::strcmp(automation,"1"))return false;
    static bool finished=false,pressed=false,talking=false,travelling=false,exterior_seen=false;
    static unsigned completed=0,first_uid=0;
    static uint64_t began=0,press_until=0,travel_began=0;
    if(finished)return false;
    auto *p=static_cast<Player *>(data_0209f394[0]);
    const auto tick=ntr::rt_frame();
    if(travelling) {
        if(!exterior_seen && data_0209f2f8==1 && p && p->aliveState==1) {
            exterior_seen=true;
            std::fprintf(stderr,"[native light talk replay] event=castle-exterior tick=%llu uid=%u\n",static_cast<unsigned long long>(tick),first_uid);
        }
        if(tick-travel_began>6000) {
            finished=true;
            std::fprintf(stderr,"[native light talk replay] event=reload-route-timeout tick=%llu\n",static_cast<unsigned long long>(tick));
            ntr::input_test_controls(true,0,0,0);return true;
        }
        // Original lobby front-door pair lies at z2150. Walk clear of the
        // exterior trigger before using the already-tested inbound approach.
        const char *route=std::getenv("SM64DS_PC_TEST_LIGHT_BEAM_CYCLE_ROUTE");
        if(!route || !*route)route="2:-1000:1400:60,2:-1000:2400:30,1:-75:600:60,1:-75:-1250:40,2:-1000:1400:60,2:-1000:-40:700:30:0";
        replay_course_route(route);
        if(!replay_course_route_complete) return true;
        auto *reloaded=static_cast<daObjC1Hikari_c *>(dActor_c::FindWithActorID(37,nullptr));
        if(!exterior_seen || data_0209f2f8!=2 || !reloaded || reloaded->aliveState!=1 || reloaded->uniqueID==first_uid) {
            finished=true;
            std::fprintf(stderr,"[native light talk replay] event=reload-identity-failed tick=%llu\n",static_cast<unsigned long long>(tick));
        } else {
            travelling=false;pressed=talking=false;began=press_until=0;
            std::fprintf(stderr,"[native light talk replay] event=castle-reloaded tick=%llu uid=%u\n",static_cast<unsigned long long>(tick),unsigned(reloaded->uniqueID));
        }
        ntr::input_test_controls(true,0,0,0);return true;
    }
    if(data_0209f2f8!=2 || !replay_course_route_complete)return false;
    auto *beam=static_cast<daObjC1Hikari_c *>(dActor_c::FindWithActorID(37,nullptr));
    if(!p || p->aliveState!=1 || !beam || beam->aliveState!=1)return false;
    const bool ready=!p->mIsNoControl && !p->mIsControlDisabled;
    if(!began)began=tick;
    if(beam->mTalkPlayer==p && !talking) {
        talking=true;
        std::fprintf(stderr,"[native light talk replay] event=talking tick=%llu uid=%u\n",static_cast<unsigned long long>(tick),unsigned(beam->uniqueID));
    }
    if(talking && !beam->mTalkPlayer && ready && !data_0209d660) {
        ++completed;
        std::fprintf(stderr,"[native light talk replay] event=complete tick=%llu visit=%u uid=%u\n",static_cast<unsigned long long>(tick),completed,unsigned(beam->uniqueID));
        if(cycle && completed==1) {
            first_uid=beam->uniqueID;travelling=true;travel_began=tick;
            replay_course_route_waypoint=0;replay_course_route_complete=false;
            ntr::input_test_controls(true,0,0,0);return true;
        }
        finished=true;
        if(cycle)std::fprintf(stderr,"[native light talk replay] event=repeat-hint-complete tick=%llu\n",static_cast<unsigned long long>(tick));
        return false;
    }
    uint16_t buttons=0;
    if(tick-began>1200) {
        finished=true;
        std::fprintf(stderr,"[native light talk replay] event=timeout tick=%llu\n",static_cast<unsigned long long>(tick));
    } else if(talking) {
        if(data_0209d660 && tick%45<3)buttons=1;
    } else if(ready && p->mSurfaceType==13 && !p->mHorzSpeed && !std::strcmp(pc_player_state_name(p),"St_Wait_Main")) {
        if(!pressed) {
            pressed=true;press_until=tick+8;
            std::fprintf(stderr,"[native light talk replay] event=press-action tick=%llu uid=%u\n",static_cast<unsigned long long>(tick),unsigned(beam->uniqueID));
        }
        if(tick<press_until)buttons=1;
    }
    ntr::input_test_controls(true,buttons,0,0);return true;
}

// Input-only original castle-to-switch-tower entry QA. Observe original
// eligibility and use the retail view-mode/D-pad controls, never LoadLevel.
static bool replay_castle_tower_entry_controls() {
    const char *enabled=std::getenv("SM64DS_PC_TEST_TOWER_ENTRY");
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!enabled || std::strcmp(enabled,"1") || !automation || std::strcmp(automation,"1"))return false;
    auto *p=static_cast<Player *>(data_0209f394[0]);
    if(!p || p->aliveState!=1)return false;
    const auto tick=ntr::rt_frame();
    const auto *camera=reinterpret_cast<const unsigned char *>(data_0209f318);
    short pitch=0;if(camera)std::memcpy(&pitch,camera+0x17e,sizeof(pitch));
    const auto yaw=GetAngleToCamera(p->mPlayerNo);
    static FILE *file=nullptr;
    if(!file)if(const char *path=std::getenv("SM64DS_PC_TOWER_ENTRY_TRACE")) {
        file=std::fopen(path,"w");
        if(file)std::fputs("tick,level,stars,character,surface,x,y,z,state,view_mode,flags,head_pitch,camera_yaw,camera_pitch,route_complete\n",file);
    }
    const char *state=pc_player_state_name(p);
    if(file && tick%5==0) {
        std::fprintf(file,"%llu,%d,%u,%u,%d,%d,%d,%d,%s,%u,%u,%d,%d,%d,%u\n",
            static_cast<unsigned long long>(tick),int(data_0209f2f8),observed_power_star_total(),
            unsigned(p->param1),p->mSurfaceType,p->mPosX,p->mPosY,p->mPosZ,state,
            unsigned(p->mUseFarCamera),unsigned(p->mStateFlags),int(p->unk_766),int(yaw),int(pitch),unsigned(replay_course_route_complete));
        std::fflush(file);
    }
    static bool finished=false,timed_out=false;
    static uint64_t began=0,next_view=0,view_until=0;
    if(finished || timed_out)return false;
    if(data_0209f2f8==31) {
        finished=true;
        std::fprintf(stderr,"[native tower entry] event=original-course-entered tick=%llu\n",static_cast<unsigned long long>(tick));
        return false;
    }
    if(data_0209f2f8!=2 || !replay_course_route_complete)return false;
    if(!began){began=tick;std::fprintf(stderr,"[native tower entry] event=marked-floor-approach-complete tick=%llu surface=%d\n",static_cast<unsigned long long>(tick),p->mSurfaceType);}
    uint16_t buttons=0;
    if(tick-began>1200) {
        timed_out=true;
        std::fprintf(stderr,"[native tower entry] event=timeout tick=%llu surface=%d state=%s\n",static_cast<unsigned long long>(tick),p->mSurfaceType,state);
    } else if(!p->mIsNoControl && !p->mIsControlDisabled && !data_0209d660 && p->mSurfaceType==13) {
        if(!std::strcmp(state,"St_CameraZoom_Main")) {
            // Original inspection subtracts horizontal input from yaw and
            // adds vertical input to pitch. Native D-pad Down has positive
            // vertical input, raising the inspection look angle toward sky.
            if(yaw>0x600)buttons|=0x10;
            else if(yaw < -0x600)buttons|=0x20;
            if(pitch<0x1b00)buttons|=0x80;
        } else if(!p->mIsAirborne && !p->mHorzSpeed && !std::strcmp(state,"St_Wait_Main") && tick>=next_view) {
            buttons=chomp_replay_button(0x8000);next_view=tick+90;view_until=tick+8;
            std::fprintf(stderr,"[native tower entry] event=view-mode-input tick=%llu raw=%04x mode=%u\n",
                static_cast<unsigned long long>(tick),unsigned(buttons),unsigned(p->mUseFarCamera));
        }
        if(std::strcmp(state,"St_CameraZoom_Main") && tick<view_until)buttons=chomp_replay_button(0x8000);
    }
    ntr::input_test_controls(true,buttons,0,0);return true;
}

// Input-only rabbit capture replay. The original route handles the opening
// and locked-door guide first; this controller then follows the live rabbit.
static bool rabbit_replay_waypoint(int px,int pz,int tx,int tz,double &dx,double &dz) {
    const char *path=std::getenv("SM64DS_PC_TEST_NAV_GRID");
    if(!path || !*path)return true;
    static int header[6]={},parent[20000],queue[20000];
    static unsigned char blocked[20000];
    static bool loaded=false;
    if(!loaded) {
        FILE *file=std::fopen(path,"rb");
        if(!file)return false;
        const bool valid=std::fread(header,sizeof(header),1,file)==1 && header[0]==0x3156414e &&
            header[1]>0 && header[2]>0 && header[1]*header[2]<=20000 && header[5]>0;
        loaded=valid && std::fread(blocked,1,header[1]*header[2],file)==static_cast<size_t>(header[1]*header[2]);
        std::fclose(file);if(!loaded)return false;
    }
    const int w=header[1],h=header[2],step=header[5];
    auto cell=[&](int x,int z) {
        const int cx=static_cast<int>(std::floor((x/4096.0-header[3])/step));
        const int cz=static_cast<int>(std::floor((z/4096.0-header[4])/step));
        return cx>=0 && cx<w && cz>=0 && cz<h ? cz*w+cx : -1;
    };
    int start=cell(px,pz),goal=cell(tx,tz);
    if(start<0 || goal<0)return false;
    if(blocked[goal]) {
        int best=-1;double distance=1e100;
        for(int y=-3;y<=3;++y)for(int x=-3;x<=3;++x) {
            const int cx=goal%w+x,cz=goal/w+y;
            if(cx<0 || cx>=w || cz<0 || cz>=h || blocked[cz*w+cx])continue;
            const double d=x*x+y*y;
            if(d<distance){best=cz*w+cx;distance=d;}
        }
        if(best<0)return false;goal=best;
    }
    for(int i=0;i<w*h;++i)parent[i]=-1;
    int head=0,tail=0;queue[tail++]=goal;parent[goal]=goal;
    while(head<tail && parent[start]<0) {
        const int c=queue[head++],cx=c%w,cz=c/w;
        const int neighbors[]={cx>0?c-1:-1,cx<w-1?c+1:-1,cz>0?c-w:-1,cz<h-1?c+w:-1};
        for(int next:neighbors)if(next>=0 && (!blocked[next] || next==start) && parent[next]<0) {
            parent[next]=c;queue[tail++]=next;
        }
    }
    if(parent[start]<0)return false;
    int next=parent[start];
    if(next==goal && std::hypot(dx,dz)<220*4096.0)return true;
    dx=(header[3]+(next%w+.5)*step)*4096.0-px;
    dz=(header[4]+(next/w+.5)*step)*4096.0-pz;
    return true;
}

static bool replay_rabbit_controls() {
    const char *enabled=std::getenv("SM64DS_PC_TEST_RABBIT_BOT");
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!enabled || std::strcmp(enabled,"1") || !automation || std::strcmp(automation,"1") || ntr::rt_frame()<6500)return false;
    // The original intro can outlast the historical tick6500 handoff. Let
    // the input-only route actually leave the locked door before taking over;
    // its castle-to-maze navigation grid does not cover that doorway.
    const char *route=std::getenv("SM64DS_PC_TEST_COURSE_ROUTE");
    if(route && *route && !replay_course_route_complete)return false;
    auto *player=static_cast<Player *>(data_0209f394[0]);
    if(!player || player->aliveState!=1)return false;
    unsigned flags1=0,flags2=0;
    std::memcpy(&flags1,data_0209caa0+4,4);std::memcpy(&flags2,data_0209caa0+8,4);
    if(!(flags2&0x20000))return false;
    const auto tick=ntr::rt_frame();
    uint16_t buttons=0;int16_t sx=0,sy=0;
    if(data_0209d660) {
        if(tick%45<3)buttons=1;
    } else if(!(flags1&0x40) && !player->mIsNoControl && !player->mIsControlDisabled) {
        daMip_c *rabbit=nullptr;
        for(auto *actor=dActor_c::FindWithActorID(187,nullptr);actor;actor=dActor_c::FindWithActorID(187,actor)) {
            auto *r=static_cast<daMip_c *>(actor);
            if(actor->aliveState==1 && r->mRabbitId==7 && !r->mIsDisabled){rabbit=r;break;}
        }
        if(rabbit && !rabbit->mEatenByYoshi && rabbit->unk_426!=2) {
            double dx=double(rabbit->mPosX)-player->mPosX,dz=double(rabbit->mPosZ)-player->mPosZ;
            if(!rabbit_replay_waypoint(player->mPosX,player->mPosZ,rabbit->mPosX,rabbit->mPosZ,dx,dz)) {
                ntr::input_test_controls(true,0,0,0);return true;
            }
            const double heading=std::atan2(dx,dz);
            const double angle=heading-GetAngleToCamera(0)*6.283185307179586/65536.0;
            sx=static_cast<int16_t>(std::sin(angle)*28000);
            sy=static_cast<int16_t>(-std::cos(angle)*28000);
            const short desired=static_cast<short>(heading*65536.0/6.283185307179586);
            const int turn=std::abs(static_cast<int>(static_cast<short>(desired-player->mAngleY)));
            static uint64_t next_press=0,press_until=0;
            const double target_distance=std::hypot(double(rabbit->mPosX)-player->mPosX,double(rabbit->mPosZ)-player->mPosZ);
            if(target_distance<250*4096.0 && turn<0x1800 && tick>=next_press) {
                press_until=tick+3;next_press=tick+35;
            }
            if(tick<press_until)buttons=1;
        }
    }
    ntr::input_test_controls(true,buttons,sx,sy);
    return true;
}

static bool replay_wdw_skeeter_contact() {
    if (!std::getenv("SM64DS_PC_TEST_SKEETER_CONTACT") || data_0209f2f8 != 21 ||
        !replay_course_route_complete || data_0209d660)
        return false;
    auto *player = static_cast<Player *>(data_0209f394[0]);
    if (!player || player->aliveState != 1 || player->mAreaId != 0)
        return false;

    static unsigned targetId = 0;
    static int initialHealth = -1;
    static uint64_t damageTick = 0;
    static bool recovered = false;
    const auto tick = ntr::rt_frame();
    const char *state = pc_player_state_name(player);
    const int health = player->GetHealth();
    if (!targetId) {
        double nearest = 1000 * 4096.0;
        for (auto *a = dActor_c::FindWithActorID(230, nullptr); a;
             a = dActor_c::FindWithActorID(230, a)) {
            if (a->mAreaId != 0 || a->aliveState != 1) continue;
            const double distance = std::hypot(double(a->mPosX) - player->mPosX,
                                               double(a->mPosZ) - player->mPosZ);
            if (distance >= nearest) continue;
            nearest = distance;
            targetId = a->uniqueID;
        }
        if (!targetId) return false;
        initialHealth = health;
        std::fprintf(stderr, "[skeeter test] approach tick=%llu target=%u player=%u health=%d\n",
                     static_cast<unsigned long long>(tick), targetId, unsigned(player->uniqueID), health);
    }

    const auto *target = static_cast<const daMenbo_c *>(dActor_c::FindWithID(targetId));
    if (!target || target->aliveState != 1) return false;
    const auto &collider = target->mdCcAcPos_c;
    const double distance = std::hypot(double(target->mPosX) - player->mPosX,
                                       double(target->mPosZ) - player->mPosZ);
    if (tick % 15 == 0 || collider.otherOwner == player->uniqueID) {
        std::fprintf(stderr, "[skeeter test] sample tick=%llu target=%u owner=%u hit=%x dist=%.1f health=%d pending=%u state=%s x=%d y=%d z=%d\n",
                     static_cast<unsigned long long>(tick), targetId, unsigned(collider.otherOwner),
                     unsigned(collider.hitFlags), distance / 4096.0, health,
                     unsigned(player->mHurtDamage), state, player->mPosX, player->mPosY, player->mPosZ);
    }
    if (!damageTick && health < initialHealth) {
        damageTick = tick;
        std::fprintf(stderr, "[skeeter test] damage tick=%llu target=%u health=%d\n",
                     static_cast<unsigned long long>(tick), targetId, health);
    }
    const bool swimming = !std::strcmp(state, "St_Swim_Main") &&
                          !player->mIsControlDisabled && !player->mIsNoControl;
    if (damageTick && swimming && distance > 420 * 4096.0 && tick > damageTick + 60 && !recovered) {
        recovered = true;
        std::fprintf(stderr, "[skeeter test] recovered tick=%llu target=%u dist=%.1f health=%d\n",
                     static_cast<unsigned long long>(tick), targetId, distance / 4096.0, health);
    }
    uint16_t buttons = 0;
    if (swimming && !recovered) {
        const double aimX = damageTick ? 2460 * 4096.0 : target->mPosX;
        const double aimZ = damageTick ? -1490 * 4096.0 : target->mPosZ;
        const double dx = aimX - player->mPosX;
        const double dz = aimZ - player->mPosZ;
        const auto yaw = static_cast<int16_t>(std::atan2(dx, dz) * 65536.0 / 6.283185307179586);
        const auto delta = static_cast<int16_t>(yaw - player->mAngleY);
        const int steer = int(delta) - int(player->mAngleYSpeed) * 6;
        buttons = steer > 768 ? 0x20 : steer < -768 ? 0x10 : 0;
        if (player->mPosY < target->mPosY - 125 * 4096) buttons |= 0x80;
        if (std::abs(int(delta)) < 0x2000 && tick % 24 < 12) buttons |= 2;
    }
    ntr::input_test_controls(true, buttons, 0, 0);
    return true;
}

// Ordinary attack and movement inputs against the original low-water enemy.
static bool replay_wdw_skeeter_attack() {
    if (!std::getenv("SM64DS_PC_TEST_SKEETER_ATTACK") || data_0209f2f8 != 21 ||
        data_0209d660)
        return false;
    auto *player = static_cast<Player *>(data_0209f394[0]);
    if (!player || player->aliveState != 1 || player->mAreaId != 0) return false;

    static unsigned targetId = 0;
    static bool started = false;
    static uint64_t punchTick = 0;
    static int coinBaseline = -1;
    const auto tick = ntr::rt_frame();
    const char *state = pc_player_state_name(player);
    auto controls = [](uint16_t keys = 0, int16_t x = 0, int16_t y = 0) {
        ntr::input_test_controls(true, keys, x, y);
        return true;
    };
    auto steer = [&](double dx, double dz, double magnitude) {
        const double angle = std::atan2(dx, dz) - GetAngleToCamera(0) * 6.283185307179586 / 65536.0;
        return controls(0, static_cast<int16_t>(std::sin(angle) * magnitude),
                        static_cast<int16_t>(-std::cos(angle) * magnitude));
    };

    if (!targetId) {
        for (auto *a = dActor_c::FindWithActorID(230, nullptr); a;
             a = dActor_c::FindWithActorID(230, a)) {
            const auto *candidate = static_cast<const daMenbo_c *>(a);
            if (a->aliveState == 1 && a->mAreaId == 0 && candidate->unk_374 == 500 * 4096) {
                targetId = a->uniqueID;
                break;
            }
        }
    }
    if (!targetId || !replay_course_route_complete) return false;
    if (!started) {
        started = true;
        coinBaseline = data_0209f358[0];
        std::fprintf(stderr, "[skeeter attack] start tick=%llu target=%u player=%u coins=%d\n",
            static_cast<unsigned long long>(tick), targetId, unsigned(player->uniqueID), coinBaseline);
    }
    const auto *target = static_cast<const daMenbo_c *>(dActor_c::FindWithID(targetId));
    if (target && target->aliveState == 1) {
        const double dx = double(target->mPosX) - player->mPosX;
        const double dz = double(target->mPosZ) - player->mPosZ;
        const double dy = double(target->mPosY) - player->mPosY;
        const double distance = std::hypot(dx, dz);
        const auto yaw = static_cast<int16_t>(std::atan2(dx, dz) * 65536.0 / 6.283185307179586);
        const auto facing = static_cast<int16_t>(yaw - player->mAngleY);
        const auto &collider = target->mdCcAcPos_c;
        if (tick % 15 == 0 || collider.otherOwner == player->uniqueID) {
            std::fprintf(stderr, "[skeeter attack] sample tick=%llu target=%u owner=%u hit=%x death=%d distance=%.1f dy=%.1f facing=%d state=%s health=%d target_pos=%d,%d,%d player_pos=%d,%d,%d\n",
                static_cast<unsigned long long>(tick), targetId, unsigned(collider.otherOwner),
                unsigned(collider.hitFlags), int(target->mDeathState), distance / 4096.0, dy / 4096.0,
                int(facing), state, player->GetHealth(), target->mPosX, target->mPosY, target->mPosZ,
                player->mPosX, player->mPosY, player->mPosZ);
        }
        if (target->mDeathState || player->mIsNoControl || player->mIsControlDisabled)
            return controls();
        if (punchTick && tick < punchTick + 8) return controls(chomp_replay_button(1));
        if (player->mIsAirborne || !std::strcmp(state, "St_PunchKick_Main")) return controls();
        if (distance < 220 * 4096.0 && std::abs(dy) < 110 * 4096.0 &&
            std::abs(int(facing)) < 2600 && tick >= punchTick + 48) {
            punchTick = tick;
            std::fprintf(stderr, "[skeeter attack] punch tick=%llu distance=%.1f\n",
                static_cast<unsigned long long>(tick), distance / 4096.0);
            return controls(chomp_replay_button(1));
        }
        return steer(dx, dz, distance < 330 * 4096.0 ? 11800 : 22000);
    }

    const dActor_c *nearestCoin = nullptr;
    double nearest = 1300 * 4096.0;
    for (auto *a = dActor_c::FindWithActorID(288, nullptr); a;
         a = dActor_c::FindWithActorID(288, a)) {
        const auto *coin = static_cast<const daCoin_c *>(a);
        if (a->aliveState != 1 || a->mAreaId != 0 || coin->param1 != 2 ||
            (a->mFlags & 8) || std::abs(a->mPosY - player->mPosY) > 180 * 4096)
            continue;
        const double distance = std::hypot(double(a->mPosX) - player->mPosX,
                                           double(a->mPosZ) - player->mPosZ);
        if (distance >= nearest) continue;
        nearest = distance;
        nearestCoin = a;
    }
    if (nearestCoin && data_0209f358[0] < coinBaseline + 3)
        return steer(double(nearestCoin->mPosX) - player->mPosX,
                     double(nearestCoin->mPosZ) - player->mPosZ, 13000);
    return controls();
}

static bool replay_wdw_flame_chomp_eat() {
    if (!std::getenv("SM64DS_PC_TEST_FLAME_CHOMP_EAT") ||
        data_0209f2f8 != 21 || !replay_course_route_complete)
        return false;
    auto *p = static_cast<Player *>(data_0209f394[0]);
    if (!p || p->aliveState != 1 || p->mAreaId != 0 || p->mCharacter != 3) return false;
    constexpr double unit = 4096.0;
    const auto tick = ntr::rt_frame();
    static unsigned targetId = 0;
    static uint64_t attack = 0, breath = 0;
    if (!targetId) {
        for (auto *a = dActor_c::FindWithActorID(270, nullptr); a; a = dActor_c::FindWithActorID(270,a)) {
            if (a->mPosX == -100*4096 && a->mPosZ == 1450*4096) {
                targetId = a->uniqueID;
                break;
            }
        }
        if (!targetId) return false;
    }
    auto *a = static_cast<daKrpa_c *>(dActor_c::FindWithID(targetId));
    const char *state = pc_player_state_name(p);
    const bool inMouth = a && p->mObjInMouth == reinterpret_cast<std::intptr_t>(a);
    if ((tick%10==0 && (!breath || tick < breath+150)) || inMouth) {
        std::fprintf(stderr,"[flame chomp eat] tick=%llu target=%u alive=%u mouth=%u enemy_flags=%x enemy_state=%u hit=%x player_flags=%x charge=%u step=%u fire_particles=%d,%d health=%d state=%s pos=%d,%d,%d heading=%d\n",
            static_cast<unsigned long long>(tick), targetId, a ? unsigned(a->aliveState) : 0,
            inMouth ? targetId : 0, a ? unsigned(a->mFlags) : 0u,
            a ? unsigned(a->mStateIndex) : 255u, a ? unsigned(a->mdCcAcPos_c.hitFlags) : 0u,
            unsigned(p->mStateFlags), unsigned(p->unk_6f4), unsigned(p->mStateStep), p->mParticle1, p->mParticle2, p->GetHealth(), state, p->mPosX,p->mPosY,p->mPosZ,p->mAngleY);
    }
    uint16_t keys = 0;
    int16_t x = 0, y = 0;
    if (!a && !breath && p->unk_6f4 && !std::strcmp(state, "St_Wait_Main")) {
        breath=tick;
        std::fprintf(stderr,"[flame chomp eat] fire input tick=%llu charge=%u\n",
            static_cast<unsigned long long>(tick), unsigned(p->unk_6f4));
    }
    if (breath && tick<breath+10) keys=chomp_replay_button(1);
    if (!inMouth && a && a->aliveState==1 && !p->mIsAirborne && !p->mIsNoControl && !p->mIsControlDisabled) {
        const double dx=double(a->mPosX)-p->mPosX, dz=double(a->mPosZ)-p->mPosZ;
        const double distance=std::hypot(dx,dz);
        const auto yaw=static_cast<int16_t>(std::atan2(dx,dz)*65536.0/6.283185307179586);
        if (distance<260*unit && std::abs(int(static_cast<int16_t>(yaw-p->mAngleY)))<3200 &&
            tick>=attack+60 && (!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main"))) {
            attack=tick;
            std::fprintf(stderr,"[flame chomp eat] tongue input tick=%llu range=%.1f\n",
                         static_cast<unsigned long long>(tick),distance/unit);
        }
        if (attack && tick<attack+10) keys=chomp_replay_button(1);
        if (!attack || tick>=attack+50) {
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            x=static_cast<int16_t>(std::sin(angle)*12000);
            y=static_cast<int16_t>(-std::cos(angle)*12000);
        }
    }
    ntr::input_test_controls(true,keys,x,y);
    return true;
}

static bool replay_wdw_flame_chomp_dodge() {
    if (!std::getenv("SM64DS_PC_TEST_FLAME_CHOMP_DODGE") ||
        data_0209f2f8 != 21 || !replay_course_route_complete)
        return false;
    auto *player = static_cast<Player *>(data_0209f394[0]);
    if (!player || player->aliveState != 1 || player->mAreaId != 0) return false;

    constexpr double unit = 4096.0;
    const auto tick = ntr::rt_frame();
    static unsigned shotId = 0;
    static uint64_t dodgeAt = 0;
    static bool cleanedUp = false;
    const int health = player->GetHealth();
    if (!shotId) {
        for (auto *shot = dActor_c::FindWithActorID(271, nullptr); shot;
             shot = dActor_c::FindWithActorID(271, shot)) {
            if (shot->mAreaId != 0 || shot->aliveState != 1 ||
                std::hypot(double(shot->mPosX)-player->mPosX, double(shot->mPosZ)-player->mPosZ) > 350*unit)
                continue;
            shotId = shot->uniqueID;
            dodgeAt = tick;
            std::fprintf(stderr, "[flame chomp dodge] launch tick=%llu shot=%u health=%d player=%d,%d,%d shot_pos=%d,%d,%d\n",
                static_cast<unsigned long long>(tick), shotId, health, player->mPosX, player->mPosY,
                player->mPosZ, shot->mPosX, shot->mPosY, shot->mPosZ);
            break;
        }
    }
    if (shotId) {
        const auto *shot = dActor_c::FindWithID(shotId);
        if (shot && tick%5==0) {
            std::fprintf(stderr, "[flame chomp dodge] flight tick=%llu shot=%u health=%d player=%d,%d,%d shot_pos=%d,%d,%d\n",
                static_cast<unsigned long long>(tick), shotId, health, player->mPosX, player->mPosY,
                player->mPosZ, shot->mPosX, shot->mPosY, shot->mPosZ);
        }
        if (!shot && !cleanedUp) {
            cleanedUp = true;
            std::fprintf(stderr, "[flame chomp dodge] cleanup tick=%llu shot=%u health=%d\n",
                         static_cast<unsigned long long>(tick), shotId, health);
        }
    }
    uint16_t buttons = 0;
    int16_t x = 0, y = 0;
    if (dodgeAt && !player->mIsControlDisabled && !player->mIsNoControl) {
        const double dx = 810*unit-player->mPosX;
        const double dz = 1680*unit-player->mPosZ;
        if (std::hypot(dx,dz) > 65*unit && tick < dodgeAt+175) {
            const double angle = std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            x = static_cast<int16_t>(std::sin(angle)*26500);
            y = static_cast<int16_t>(-std::cos(angle)*26500);
        }
        if (tick >= dodgeAt+8 && tick < dodgeAt+30) buttons = chomp_replay_button(2);
    }
    ntr::input_test_controls(true,buttons,x,y);
    return true;
}

// Observe an original mission1 dropper, take a hit, then leave its range.
static bool replay_waterbomb_controls() {
    const char *mode=std::getenv("SM64DS_PC_TEST_WATERBOMB");
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!mode || (std::strcmp(mode,"1") && std::strcmp(mode,"reentry")) || !automation || std::strcmp(automation,"1"))return false;
    const bool reentry=!std::strcmp(mode,"reentry");
    const char *route=std::getenv("SM64DS_PC_TEST_WATERBOMB_ROUTE");
    int observe_x=0,observe_z=0,retreat_x=0,retreat_z=0;
    if(!route || std::sscanf(route,"%d:%d:%d:%d",&observe_x,&observe_z,&retreat_x,&retreat_z)!=4)return false;
    if(observe_x< -32768 || observe_x>32767 || observe_z< -32768 || observe_z>32767 ||
       retreat_x< -32768 || retreat_x>32767 || retreat_z< -32768 || retreat_z>32767)return false;
    auto *p=static_cast<Player *>(data_0209f394[0]);
    enum {APPROACH,OBSERVE,RETREAT,DRAIN,COMPLETE,EXIT,CASTLE,REENTERED};
    static int phase=APPROACH,initial_health=0,retreat_leg=0;
    static bool fragments_seen=false;
    static unsigned waypoint=0;
    static uint64_t jump_until=0,next_jump=0;
    const auto tick=ntr::rt_frame();
    uint16_t buttons=0;int16_t sx=0,sy=0;
    auto controls=[&]() {ntr::input_test_controls(true,buttons,sx,sy);return true;};
    auto ready=[&]() {return p && p->aliveState==1 && !p->mIsNoControl && !p->mIsControlDisabled;};
    auto event=[&](const char *name) {
        std::fprintf(stderr,"[native waterbomb replay] event=%s tick=%llu health=%d pos=%d,%d,%d\n",
            name,static_cast<unsigned long long>(tick),p?p->GetHealth():-1,p?p->mPosX:0,p?p->mPosY:0,p?p->mPosZ:0);
    };
    if(phase==EXIT) {
        if(data_0209f2f8==2 && p && p->aliveState==1) {phase=CASTLE;event("castle-return");}
        else {
            if(!data_0209f2c4) {
                // Original pause falls back to the full-screen map during Hurt.
                // Wait for its own player eligibility check before opening it.
                if(ready() && func_02029408() && tick%45<3) {buttons=8;event("pause-request");}
            }
            else if(data_0209f248==11 && tick%45<3)buttons=2;
            else if(data_0209f248==3 && tick%45<3)buttons=data_0209f2e0==3?1:0x80;
            return controls();
        }
    }
    if(phase==CASTLE) {
        unsigned selection=0,selection_phase=0,selection_mode=0,confirm=0,selection_ready=0;
        if(pc_star_select_status(&selection,&selection_phase,&selection_mode,&confirm,&selection_ready)) {
            if(selection_ready && !confirm && selection_mode==0 && tick%20<3) {
                buttons=selection==0 && selection_phase==2?1:0x20;
                if(tick%20==0)std::fprintf(stderr,"[native mission replay] tick=%llu selected=%u phase=%u buttons=%x\n",
                    static_cast<unsigned long long>(tick),selection,selection_phase,unsigned(buttons));
            }
            return controls();
        }
        if(data_0209f2f8==6 && p && p->aliveState==1) {phase=REENTERED;event("course-reentry");}
        else {
            if(!p || p->aliveState!=1)return controls();
            if(data_0209d660) {if(tick%45<3)buttons=1;return controls();}
            if(!ready())return controls();
            const int route[][3]={{-1000,1400,60},{-2100,600,50},{-2300,500,40},
                {-2750,50,40},{-2800,-700,50},{-3400,-700,50},{-3700,-450,40},{-5200,-450,40}};
            const unsigned last=sizeof(route)/sizeof(route[0])-1;
            const unsigned index=waypoint>last?last:waypoint;
            const double dx=route[index][0]*4096.0-p->mPosX,dz=route[index][1]*4096.0-p->mPosZ;
            if(index==last && std::hypot(dx,dz)<320*4096.0 && tick>=next_jump &&
               (!std::strcmp(pc_player_state_name(p),"St_Wait_Main") || !std::strcmp(pc_player_state_name(p),"St_Walk_Main"))) {
                jump_until=tick+12;next_jump=tick+75;
            }
            if(tick<jump_until)buttons=2;
            if(std::hypot(dx,dz)<=route[index][2]*4096.0) {if(waypoint<=last)++waypoint;}
            else {
                const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                sx=static_cast<int16_t>(std::sin(angle)*22000);sy=static_cast<int16_t>(-std::cos(angle)*22000);
            }
            return controls();
        }
    }
    if(data_0209f2f8!=6 || !p || p->aliveState!=1)return false;
    const char *state=pc_player_state_name(p);
    const bool free=ready();
    if(phase==REENTERED) {
        if(free && !p->mIsAirborne && !std::strcmp(state,"St_Wait_Main")) {phase=COMPLETE;event("reentry-complete");}
        return controls();
    }
    if(phase==APPROACH) {
        if(!free || std::hypot(p->mPosX-observe_x*4096.0,p->mPosZ-observe_z*4096.0)>60*4096.0 ||
           (std::strcmp(state,"St_Wait_Main") && std::strcmp(state,"St_Walk_Main")))return false;
        initial_health=p->GetHealth();phase=OBSERVE;event("observe");
    }
    unsigned moving=0;
    for(auto *a=dActor_c::FindWithActorID(208,nullptr);a;a=dActor_c::FindWithActorID(208,a)) {
        if(a->aliveState!=1)continue;
        auto *bomb=static_cast<daWbm_c *>(a);
        if(bomb->mVariant!=0)++moving;
        if(phase==OBSERVE && bomb->mVariant==2)fragments_seen=true;
    }
    if(phase==OBSERVE && fragments_seen && p->GetHealth()<initial_health) {
        phase=RETREAT;event("damage-and-fragments");
        if(reentry) {phase=EXIT;event("exit-request");}
    }
    if(phase==RETREAT && free) {
        const double dx=retreat_x*4096.0-p->mPosX,dz=(retreat_leg?retreat_z:observe_z)*4096.0-p->mPosZ;
        if(std::hypot(dx,dz)<60*4096.0) {
            if(retreat_leg==0){retreat_leg=1;event("retreat-corner");}
            else {phase=DRAIN;event("outside-dropper-range");}
        }
        else if(!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main")) {
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            sx=static_cast<int16_t>(std::sin(angle)*22000);sy=static_cast<int16_t>(-std::cos(angle)*22000);
        } else if(!std::strcmp(state,"St_StomachSlide_Main") && tick%75<3)buttons=2;
    }
    if(phase==DRAIN && moving==0 && free && !p->mIsAirborne && !std::strcmp(state,"St_Wait_Main")) {
        phase=COMPLETE;event("complete");
    }
    ntr::input_test_controls(true,buttons,sx,sy);return true;
}

static void capture_waterbomb_state() {
    const char *path=std::getenv("SM64DS_PC_WATERBOMB_CAPTURE");
    if(!path || !*path)return;
    static FILE *file=nullptr;static uint64_t previous=~uint64_t(0);
    static FILE *bombhei_file=nullptr;
    const auto tick=ntr::rt_frame();if(tick==previous)return;previous=tick;
    if(!file) {
        file=std::fopen(path,"w");if(!file)return;
        std::fputs("tick,level,id,kind,variant,state,phase,timer,bounces,x,y,z,vertical_speed,horizontal_speed,hit,other,player_id,px,py,pz,player_state,player_step,health,hurt_damage,airborne,disabled,no_control\n",file);
    }
    auto *p=static_cast<Player *>(data_0209f394[0]);
    const int health=p?p->GetHealth():-1;
    auto emit=[&](dActor_c *a,int variant,int state,int phase,int timer,int bounces,unsigned hit,unsigned other) {
        std::fprintf(file,"%llu,%d,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%d,%d,%d,%s,%u,%d,%d,%u,%u,%u\n",
            static_cast<unsigned long long>(tick),data_0209f2f8,a->uniqueID,unsigned(a->actorID),variant,state,phase,timer,bounces,
            a->mPosX,a->mPosY,a->mPosZ,a->mVertSpeed,a->mHorzSpeed,hit,other,p?p->uniqueID:0,
            p?p->mPosX:0,p?p->mPosY:0,p?p->mPosZ:0,pc_player_state_name(p),p?p->mStateStep:0,
            health,p?p->mHurtDamage:0,p?p->mIsAirborne:0,p?p->mIsControlDisabled:0,p?p->mIsNoControl:0);
    };
    if(p && p->aliveState==1)emit(p,p->mCharacter,-1,p->mStatePhase,p->mStateTimer,0,0,0);
    for(unsigned kind:{207u,208u})for(auto *a=dActor_c::FindWithActorID(kind,nullptr);a;a=dActor_c::FindWithActorID(kind,a)) {
        if(a->aliveState!=1)continue;
        if(kind==207) {
            auto *c=static_cast<daCnn_c *>(a);
            if(c->mVariant!=2)emit(c,c->mVariant,c->mState,c->mLoadStep,c->mTimer,0,c->mdCcAc_c.hitFlags,c->mdCcAc_c.otherOwner);
        } else {
            auto *b=static_cast<daWbm_c *>(a);
            emit(b,b->mVariant,b->mState,b->mBouncePhase,b->mStateTimer,b->mBounceCount,b->mdCcAc_c.hitFlags,b->mdCcAc_c.otherOwner);
        }
    }
    std::fflush(file);
    const char *bombhei_path=std::getenv("SM64DS_PC_BOMBHEI_CAPTURE");
    if(bombhei_path && *bombhei_path) {
        if(!bombhei_file) {
            bombhei_file=std::fopen(bombhei_path,"w");
            if(bombhei_file)std::fputs("tick,level,id,alive,variant,state,death,fuse,carried,hit,other,flags,vuln,x,y,z\n",bombhei_file);
        }
        if(bombhei_file) {
            for(auto *a=dActor_c::FindWithActorID(206,nullptr);a;a=dActor_c::FindWithActorID(206,a)) {
                auto *b=static_cast<daBmb_c *>(a);
                std::fprintf(bombhei_file,"%llu,%d,%u,%u,%u,%d,%d,%u,%u,%u,%u,%u,%u,%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),data_0209f2f8,b->uniqueID,b->aliveState,
                    unsigned(b->mVariant),b->mState,b->mDeathState,unsigned(b->mFuse),b->mCarrier?1u:0u,
                    b->mdCc_c.hitFlags,b->mdCc_c.otherOwner,b->mdCc_c.flags,b->mdCc_c.vulnFlags,b->mPosX,b->mPosY,b->mPosZ);
            }
            std::fflush(bombhei_file);
        }
    }
}

// Opt-in coin position telemetry for isolated gameplay-route validation.
// This only reads live actor fields and writes when explicitly requested.
static void capture_coin_actors() {
    const char *path=std::getenv("SM64DS_PC_COIN_ACTOR_CAPTURE");
    if(!path || !*path)return;
    static FILE *file=nullptr;
    static uint64_t previous=~uint64_t(0);
    const auto tick=ntr::rt_frame();
    if(tick==previous || tick%10!=0)return;
    previous=tick;
    if(!file) {
        file=std::fopen(path,"w");
        if(!file)return;
        std::fputs("tick,level,player_x,player_y,player_z,coin_id,coin_uid,alive,flags,x,y,z,heading,clip_result,clip_distance\n",file);
    }
    auto *player=static_cast<Player *>(data_0209f394[0]);
    unsigned live=0;
    for(unsigned kind : {288u,289u,290u}) {
        for(auto *coin=dActor_c::FindWithActorID(kind,nullptr);coin;coin=dActor_c::FindWithActorID(kind,coin)) {
            if(coin->aliveState!=1)continue;
            ++live;
            std::fprintf(file,"%llu,%d,%d,%d,%d,%u,%u,%u,%08x,%d,%d,%d,%d,%u,%d\n",
                static_cast<unsigned long long>(tick),int(data_0209f2f8),
                player?player->mPosX:0,player?player->mPosY:0,player?player->mPosZ:0,
                kind,coin->uniqueID,unsigned(coin->aliveState),unsigned(coin->mFlags),
                coin->mPosX,coin->mPosY,coin->mPosZ,coin->mAngleY,unsigned(coin->mClipResult),coin->mClipDistance);
        }
    }
    if(!live)std::fprintf(file,"%llu,%d,%d,%d,%d,0,0,0,0,0,0,0,0,0,0\n",
        static_cast<unsigned long long>(tick),int(data_0209f2f8),
        player?player->mPosX:0,player?player->mPosY:0,player?player->mPosZ:0);
    std::fflush(file);
}

extern "C" int pc_native_collision_capture_enabled(void) {
    const char *path=std::getenv("SM64DS_PC_COLLISION_CAPTURE");
    return path && *path;
}

extern "C" void pc_native_collision_trace_pair(
    unsigned int owner0, unsigned int owner1, unsigned int flags0, unsigned int flags1,
    unsigned int sharedFlags, int overlap, const Vector3 *pos0, const Vector3 *pos1) {
    const char *path=std::getenv("SM64DS_PC_COLLISION_CAPTURE");
    if(!path || !*path)return;
    dActor_c *actor0=dActor_c::FindWithID(owner0);
    dActor_c *actor1=dActor_c::FindWithID(owner1);
    static FILE *file=nullptr;
    if(!file) {
        file=std::fopen(path,"w");
        if(file)std::fputs("tick,owner0,actor0,owner1,actor1,flags0,flags1,shared_flags,overlap,x0,y0,z0,x1,y1,z1,bombhei_fuse,bombhei_state,waterbomb_variant,waterbomb_state\n",file);
    }
    if(!file)return;
    int fuse=-1,bombState=-1,waterVariant=-1,waterState=-1;
    if(actor0 && actor0->actorID==206) {auto *b=static_cast<const daBmb_c *>(actor0);fuse=b->mFuse;bombState=b->mState;}
    if(actor1 && actor1->actorID==206) {auto *b=static_cast<const daBmb_c *>(actor1);fuse=b->mFuse;bombState=b->mState;}
    if(actor0 && actor0->actorID==208) {auto *w=static_cast<const daWbm_c *>(actor0);waterVariant=w->mVariant;waterState=w->mState;}
    if(actor1 && actor1->actorID==208) {auto *w=static_cast<const daWbm_c *>(actor1);waterVariant=w->mVariant;waterState=w->mState;}
    std::fprintf(file,"%llu,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
        static_cast<unsigned long long>(ntr::rt_frame()),owner0,actor0?unsigned(actor0->actorID):0,owner1,actor1?unsigned(actor1->actorID):0,
        flags0,flags1,sharedFlags,overlap,pos0->x,pos0->y,pos0->z,pos1->x,pos1->y,pos1->z,fuse,bombState,waterVariant,waterState);
    std::fflush(file);
}
// Input-only repeated cannon/course-lifecycle replay. All travel is ordinary
// stick/button input; pointers, actors, camera fields and saves are only read.
static bool replay_cannon_cycle_controls() {
    const char *mode=std::getenv("SM64DS_PC_TEST_CANNON");
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!mode || (std::strcmp(mode,"repeat-reentry") && std::strcmp(mode,"other-cannon")) || !automation || std::strcmp(automation,"1"))return false;
    const bool other_cannon=!std::strcmp(mode,"other-cannon");
    enum {RIDE,RETURN,EXIT,CASTLE,FINISHED};
    static int phase=RIDE,visit=1,rides=0,waypoint=0;
    static unsigned target=0;
    static unsigned selected_target=0;
    static bool shot=false;
    static uint64_t aim_tick=0,land_tick=0,jump_until=0,next_jump=0;
    const auto tick=ntr::rt_frame();
    if(other_cannon && !selected_target) {
        if(const char *value=std::getenv("SM64DS_PC_TEST_CANNON_TARGET"))selected_target=static_cast<unsigned>(std::strtoul(value,nullptr,10));
    }
    auto *p=static_cast<Player *>(data_0209f394[0]);
    uint16_t buttons=0;int16_t sx=0,sy=0;
    auto controls=[&]() {ntr::input_test_controls(true,buttons,sx,sy);return true;};
    auto event=[&](const char *name) {
        std::fprintf(stderr,"[native cannon cycle] visit=%d ride=%d event=%s tick=%llu id=%u\n",
            visit,rides+1,name,static_cast<unsigned long long>(tick),target);
    };
    auto ready=[&]() {return p && p->aliveState==1 && !p->mIsNoControl && !p->mIsControlDisabled;};
    auto move=[&](double x,double z,int radius) {
        const double dx=x*4096-p->mPosX,dz=z*4096-p->mPosZ;
        if(std::hypot(dx,dz)<=radius*4096.0)return true;
        const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        sx=static_cast<int16_t>(std::sin(angle)*22000);sy=static_cast<int16_t>(-std::cos(angle)*22000);
        return false;
    };
    if(phase==FINISHED)return controls();
    if(phase==EXIT) {
        if(data_0209f2f8==2 && p && p->aliveState==1) {
            event("castle-return");phase=CASTLE;waypoint=0;target=0;
        } else {
            if(!data_0209f2c4) {if(ready() && tick%45<3)buttons=8;}
            else if(data_0209f248==3 && tick%45<3)buttons=data_0209f2e0==3?1:0x80;
            return controls();
        }
    }
    if(phase==CASTLE) {
        if(data_0209f2f8==6 && p && p->aliveState==1) {
            visit=2;rides=0;phase=RIDE;shot=false;aim_tick=0;target=0;event("course-reentry");
        } else {
            // Original mission selection accepts confirm after its own fade.
            if(!p || p->aliveState!=1) {if(tick%60<3)buttons=1;return controls();}
            if(data_0209d660) {if(tick%45<3)buttons=1;return controls();}
            if(!ready())return controls();
            const int route[][3]={{-1000,1400,60},{-2100,600,50},{-2300,500,40},
                {-2750,50,40},{-2800,-700,50},{-3400,-700,50},{-3700,-450,40},{-5200,-450,40}};
            const int last=int(sizeof(route)/sizeof(route[0]))-1;
            const int index=waypoint>last?last:waypoint;
            if(index==last && std::hypot(route[index][0]*4096.0-p->mPosX,route[index][1]*4096.0-p->mPosZ)<320*4096.0 &&
               tick>=next_jump && (!std::strcmp(pc_player_state_name(p),"St_Wait_Main") || !std::strcmp(pc_player_state_name(p),"St_Walk_Main"))) {
                jump_until=tick+12;next_jump=tick+75;
            }
            if(tick<jump_until)buttons=2;
            if(move(route[index][0],route[index][1],route[index][2]) && waypoint<=last) {
                std::fprintf(stderr,"[native cannon cycle] castle-waypoint=%d tick=%llu\n",waypoint,static_cast<unsigned long long>(tick));++waypoint;
            }
            return controls();
        }
    }
    if(data_0209f2f8!=6 || !p || p->aliveState!=1)return false;
    unsigned cannon_flags=0;std::memcpy(&cannon_flags,data_0209caa0+0x10,4);
    if(!target && (!(cannon_flags&1) || !ready() || data_0209d660))return false;
    daCnn_c *c=nullptr;double best=1e100;
    for(auto *a=dActor_c::FindWithActorID(207,nullptr);a;a=dActor_c::FindWithActorID(207,a)) {
        auto *candidate=static_cast<daCnn_c *>(a);
        if(a->aliveState!=1 || candidate->mVariant!=2 || (target && a->uniqueID!=target) ||
           (other_cannon && selected_target && a->uniqueID!=selected_target))continue;
        const double distance=std::hypot(double(a->mPosX)-p->mPosX,double(a->mPosZ)-p->mPosZ);
        if(distance<best){c=candidate;best=distance;}
    }
    // Let the input-only course route reach this cannon before taking over.
    if(!c || (!target && best>(other_cannon?650:1200)*4096.0))return false;
    if(!target) {target=c->uniqueID;event("approach");}
    if(phase==RETURN) {
        if(tick<land_tick+90 || !ready())return controls();
        struct ReturnPoint {int x,z,radius;};
        static ReturnPoint route[128]={{0,6500,70},{-5950,6500,180}};
        static unsigned count=2;static bool loaded=false;
        if(!loaded) {
            loaded=true;
            if(const char *path=std::getenv("SM64DS_PC_TEST_CANNON_RETURN_ROUTE")) {
                count=0;
                if(FILE *file=std::fopen(path,"r")) {
                    ReturnPoint point;
                    while(count<128 && std::fscanf(file,"%d,%d,%d ",&point.x,&point.z,&point.radius)==3) {
                        if(std::abs(point.x)>32767 || std::abs(point.z)>32767 || point.radius<1 || point.radius>1000)break;
                        route[count++]=point;
                    }
                    std::fclose(file);
                }
                std::fprintf(stderr,"[native cannon return route] points=%u\n",count);
            }
        }
        if(!count)return controls();
        if(unsigned(waypoint)<count) {
            // Optional private collision-derived waypoints avoid newly
            // restored actors. This remains normal stick/button input only.
            if(move(route[waypoint].x,route[waypoint].z,route[waypoint].radius)) {++waypoint;event("return-waypoint");}
        } else {phase=RIDE;shot=false;aim_tick=0;event("repeat-ready");}
        return controls();
    }
    if(c->mState==3 && c->mLoadStep==3 && !shot) {
        if(!aim_tick){aim_tick=tick;event("aim");}
        const auto elapsed=tick-aim_tick;
        if(elapsed<60) {
            short pitch=0;if(data_0209f318)std::memcpy(&pitch,reinterpret_cast<const char *>(data_0209f318)+0x17e,2);
            if(pitch>0x1000)sy=24000;
            if(elapsed<20)sx=18000;
        }
        if(elapsed>=120 && elapsed<123)buttons=1;
    } else if(c->mState==3 && c->mLoadStep==4) {
        if(!shot)event("launch");shot=true;
    } else if(!shot && ready()) {
        // The second cannon's mound has steep sides; jump into its opening.
        if(other_cannon && !p->mIsAirborne && tick>=next_jump &&
           (!std::strcmp(pc_player_state_name(p),"St_Wait_Main") || !std::strcmp(pc_player_state_name(p),"St_Walk_Main"))) {
            jump_until=tick+12;next_jump=tick+75;
        }
        if(other_cannon && tick<jump_until)buttons=2;
        move(c->mPosX/4096.0,c->mPosZ/4096.0,15);
    }
    if(shot && ready() && !p->mIsAirborne && !std::strcmp(pc_player_state_name(p),"St_Wait_Main")) {
        event("grounded-idle");++rides;land_tick=tick;
        if(other_cannon) {phase=FINISHED;event("complete");}
        else if(visit==2) {phase=FINISHED;event("complete");}
        else if(rides==2) {phase=EXIT;event("exit-request");}
        else {phase=RETURN;waypoint=0;}
    }
    return controls();
}

// Input-only single-cannon acceptance replay. Never changes an actor or save.
static bool replay_cannon_controls() {
    const char *mode=std::getenv("SM64DS_PC_TEST_CANNON");
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!mode || !automation || std::strcmp(automation,"1"))return false;
    auto *p=static_cast<Player *>(data_0209f394[0]);
    const bool silver_reward=!std::strcmp(mode,"wdw-silver-reward");
    if(!std::strcmp(mode,"wdw-downtown") || silver_reward) {
        if(data_0209f2f8!=21 || !p || p->aliveState!=1 ||
           std::strcmp(pc_player_state_name(p),"St_Cannon_Main") || p->mStateStep!=1)
            return false;
        // Aim with the native camera stick and fire using the original button.
        const auto desired=static_cast<int16_t>(silver_reward ? -32768 :
                     std::atan2(6525.0,-6325.0)*65536.0/6.283185307179586);
        const auto yaw_error=static_cast<int16_t>(GetAngleToCamera(0)+0x8000-desired);
        if(std::abs(int(yaw_error))>125) {
            const int magnitude=(std::clamp)(std::abs(int(yaw_error))*8,12000,24000);
            const auto stick=static_cast<int16_t>(yaw_error>0 ? magnitude : -magnitude);
            ntr::input_test_controls(true,0,stick,0);
        } else if(silver_reward && data_0209f318) {
            // Use the northbound shot to return to Mario's Power Flower.
            short pitch=0;
            std::memcpy(&pitch,reinterpret_cast<const char *>(data_0209f318)+0x17e,2);
            const int pitch_error=int(pitch)-7680;
            if(std::abs(pitch_error)>135) {
                const int magnitude=(std::clamp)(std::abs(pitch_error)*8,12000,24000);
                ntr::input_test_controls(true,0,0,
                    static_cast<int16_t>(pitch_error>0 ? magnitude : -magnitude));
            } else {
                std::fprintf(stderr,"[native WDW silver reward cannon] fire tick=%llu pitch=%d\n",
                    static_cast<unsigned long long>(ntr::rt_frame()),int(pitch));
                ntr::input_test_controls(true,1,0,0);
            }
        } else {
            std::fprintf(stderr,"[native WDW cannon] fire tick=%llu yaw_error=%d\n",
                         static_cast<unsigned long long>(ntr::rt_frame()),int(yaw_error));
            ntr::input_test_controls(true,1,0,0);
        }
        return true;
    }
    if(std::strcmp(mode,"fire"))return false;
    if(data_0209f2f8!=6 || !p || p->aliveState!=1)return false;
    static unsigned target=0;
    static bool shot=false,done=false;
    static uint64_t aim_tick=0;
    unsigned cannon_flags=0;std::memcpy(&cannon_flags,data_0209caa0+0x10,4);
    // Let original entry/dialogue and the Buddy opening finish before riding.
    if(!target && (!(cannon_flags&1) || data_0209d660 || p->mIsNoControl || p->mIsControlDisabled))return false;
    const auto tick=ntr::rt_frame();
    daCnn_c *c=nullptr;double best=1e100;
    for(auto *a=dActor_c::FindWithActorID(207,nullptr);a;a=dActor_c::FindWithActorID(207,a)) {
        auto *candidate=static_cast<daCnn_c *>(a);
        if(a->aliveState!=1 || candidate->mVariant!=2 || (target && a->uniqueID!=target))continue;
        const double distance=std::hypot(double(a->mPosX)-p->mPosX,double(a->mPosZ)-p->mPosZ);
        if(distance<best){c=candidate;best=distance;}
    }
    if(!c || (!target && best>1200*4096.0))return false;
    if(!target) {
        target=c->uniqueID;
        std::fprintf(stderr,"[native cannon replay] target=%u pos=%d,%d,%d tick=%llu\n",target,c->mPosX,c->mPosY,c->mPosZ,static_cast<unsigned long long>(tick));
    }
    uint16_t buttons=0;int16_t sx=0,sy=0;
    if(c->mState==3 && c->mLoadStep==3 && !shot) {
        if(!aim_tick){aim_tick=tick;std::fprintf(stderr,"[native cannon replay] aiming tick=%llu\n",static_cast<unsigned long long>(tick));}
        const auto elapsed=tick-aim_tick;
        if(elapsed<60) {
            short camera_pitch=0;if(data_0209f318)std::memcpy(&camera_pitch,reinterpret_cast<const char *>(data_0209f318)+0x17e,2);
            if(camera_pitch>0x1000)sy=24000;
            if(elapsed<20)sx=18000;
        }
        if(elapsed>=120 && elapsed<123)buttons=1;
    } else if(c->mState==3 && c->mLoadStep==4) {
        if(!shot)std::fprintf(stderr,"[native cannon replay] launched tick=%llu\n",static_cast<unsigned long long>(tick));
        shot=true;
    } else if(!shot && !p->mIsNoControl && !p->mIsControlDisabled) {
        const double angle=std::atan2(double(c->mPosX)-p->mPosX,double(c->mPosZ)-p->mPosZ)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        if(best>15*4096.0){sx=static_cast<int16_t>(std::sin(angle)*18000);sy=static_cast<int16_t>(-std::cos(angle)*18000);}
    }
    if(shot && !done && !p->mIsAirborne && !p->mIsControlDisabled && !p->mIsNoControl && std::strcmp(pc_player_state_name(p),"St_Cannon_Main")) {
        done=true;std::fprintf(stderr,"[native cannon replay] landed tick=%llu state=%s\n",static_cast<unsigned long long>(tick),pc_player_state_name(p));
    }
    ntr::input_test_controls(true,buttons,sx,sy);return true;
}

static bool replay_buddy_controls() {
    const char *mode=std::getenv("SM64DS_PC_TEST_BUDDY_TALK");
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!mode || !automation || std::strcmp(automation,"1"))return false;
    const bool persistence=!std::strcmp(mode,"cannon-persistence");
    const bool repeat=persistence || !std::strcmp(mode,"cannon-repeat");
    const bool cannon=repeat || !std::strcmp(mode,"cannon");
    static unsigned target=0,rounds=0,visit=0,phase=0;
    static bool started=false,completed=false,in_course=false,saw_save=false;
    static uint64_t completed_tick=0;
    static int start_x=0,start_z=0;
    auto *p=static_cast<Player *>(data_0209f394[0]);
    const auto tick=ntr::rt_frame();
    const bool pulse=tick%45<3;
    if(data_0209f2f8!=6 && in_course) {
        target=rounds=0;started=completed=in_course=false;
    }
    // Input only: Exit Course, then castle pause -> Save & Quit.
    if(persistence && phase>=1) {
        if(phase==4) {ntr::input_test_controls(true,0,0,0);return true;}
        uint16_t buttons=0;
        if(phase==1 && data_0209f2f8==2 && p && p->aliveState==1) {
            phase=2;
            std::fprintf(stderr,"[native Buddy persistence] castle returned tick=%llu\n",static_cast<unsigned long long>(tick));
        }
        if(phase==1 || phase==2) {
            if(!data_0209f2c4) {
                if(p && !p->mIsNoControl && !p->mIsControlDisabled && pulse)buttons=8;
            } else if((phase==1 && data_0209f248==3) || (phase==2 && data_0209f248==1)) {
                if(pulse)buttons=data_0209f2e0==3?1:0x80;
            } else if(phase==2 && data_0209f248==13) {
                if(pulse)buttons=data_0209f2e0==1?1:0x80;
            } else if(phase==2 && data_0209f248==15) {
                saw_save=true;phase=3;
                std::fprintf(stderr,"[native Buddy persistence] original save dialog tick=%llu\n",static_cast<unsigned long long>(tick));
            }
        } else if(phase==3 && saw_save && !data_0209f2c4) {
            phase=4;
            std::fprintf(stderr,"[native Buddy persistence] saved; awaiting fresh-process reload tick=%llu\n",static_cast<unsigned long long>(tick));
        }
        ntr::input_test_controls(true,buttons,0,0);return true;
    }
    if(data_0209f2f8!=6 || !p || p->aliveState!=1)return false;
    if(!in_course) {in_course=true;++visit;}
    if(repeat && completed &&
       std::hypot(double(start_x)-p->mPosX,double(start_z)-p->mPosZ)<=60*4096.0 && tick>completed_tick+150) {
        if(rounds>=2) {
            if(persistence) {
                phase=1;
                std::fprintf(stderr,"[native Buddy persistence] visit=%u repeated interactions done tick=%llu\n",visit,static_cast<unsigned long long>(tick));
            }
            return false;
        }
        started=completed=false;
    }
    daRedBombhei_c *buddy=nullptr;
    if(target)buddy=static_cast<daRedBombhei_c *>(dActor_c::FindWithID(target));
    if(!target) {
        double best=1e100;
        for(auto *a=dActor_c::FindWithActorID(181,nullptr);a;a=dActor_c::FindWithActorID(181,a)) {
            if(a->aliveState!=1)continue;
            const int variant=a->mAngleX&255;
            if(cannon && variant!=1 && variant!=2)continue;
            const double distance=std::hypot(double(a->mPosX)-p->mPosX,double(a->mPosZ)-p->mPosZ);
            if(distance<best){buddy=static_cast<daRedBombhei_c *>(a);best=distance;}
        }
        if(buddy) {
            target=buddy->uniqueID;start_x=p->mPosX;start_z=p->mPosZ;
            std::fprintf(stderr,"[native Buddy replay] target=%u variant=%u param=%u mode=%s\n",target,buddy->mAngleX&255,buddy->param1,mode);
        }
    }
    if(!buddy)return false;
    if(buddy->mState!=0)started=true;
    if(started && !completed && buddy->mState==0 && (!cannon || buddy->mCannonOpened) &&
       !data_0209d660 && !p->mIsNoControl && !p->mIsControlDisabled) {
        completed=true;completed_tick=tick;++rounds;
        if(repeat)std::fprintf(stderr,"[native Buddy repeat] visit=%u interaction=%u complete tick=%llu\n",visit,rounds,static_cast<unsigned long long>(tick));
        std::fprintf(stderr,"[native Buddy replay] completed tick=%llu target=%u cannon=%u\n",
            static_cast<unsigned long long>(ntr::rt_frame()),target,buddy->mCannonOpened);
    }
    uint16_t buttons=0;int16_t sx=0,sy=0;
    if(data_0209d660 || (!completed && !p->mIsNoControl && !p->mIsControlDisabled &&
       std::hypot(double(buddy->mPosX)-p->mPosX,double(buddy->mPosZ)-p->mPosZ)<300*4096.0)) {
        if(ntr::rt_frame()%45<3)buttons=1;
    }
    if(!data_0209d660 && !p->mIsNoControl && !p->mIsControlDisabled) {
        const double dx=(completed?start_x:buddy->mPosX)-double(p->mPosX);
        const double dz=(completed?start_z:buddy->mPosZ)-double(p->mPosZ);
        if(std::hypot(dx,dz)>(completed?60:100)*4096.0) {
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            sx=static_cast<int16_t>(std::sin(angle)*18000);sy=static_cast<int16_t>(-std::cos(angle)*18000);
        }
    }
    ntr::input_test_controls(true,buttons,sx,sy);
    return true;
}

// Opt-in QA pilot: observe the native tail, move around Bowser, and use only
// normal stick/crouch/attack input. Never move actors or set collision results.
// Once the ordinary route actually lands on a diamond island, release all
// controls to observe its original rider-carry behavior without steering.
static bool replay_wheel_main_route_ready = false;
static void replay_dark_world_wheel_board(Player *player) {
    static unsigned phase = 0, target = 0, boarded = 0;
    static bool braking = false;
    static uint64_t began = 0;
    static unsigned cart_ids[4] = {};
    static int cart_y[4] = {};
    const auto tick = ntr::rt_frame();
    const char *state = pc_player_state_name(player);
    const auto *hit = player->mMeshClsn.IsOnGround() && !player->mIsAirborne
        ? static_cast<dBgPi *>(player->mMeshClsn.GetFloorResult()) : nullptr;
    const auto *owner = hit && hit->colliderIdx < 24 ? hit->owner : nullptr;
    auto event = [&](const char *name) {
        std::fprintf(stderr, "[native wheel ride] %s tick=%llu uid=%u state=%s pos=%d,%d,%d speed=%d\n",
            name, static_cast<unsigned long long>(tick), target, state,
            player->mPosX, player->mPosY, player->mPosZ, player->mHorzSpeed);
    };
    if (!boarded && owner && owner->actorID == 136) {
        boarded = owner->uniqueID;
        target = boarded;
        event("boarded");
    }
    if (boarded) {
        if (!std::getenv("SM64DS_PC_TEST_DIAMOND_WHEEL_DISMOUNT")) {
            ntr::input_test_controls(true, 0, 0, 0);
            return;
        }
        // QA inputs only. Centre on the original moving cart, build running
        // speed and let the real crouch state select the long jump (>0xa000).
        // Keep the same world heading through takeoff to avoid an airborne turn.
        enum class Dismount { Centre, Settle, Window, Run, Crouch, Flight, Landed, Failed };
        const bool main_ledge = std::getenv("SM64DS_PC_TEST_WHEEL_MAIN_LEDGE") != nullptr;
        const int launch_direction = main_ledge ? -1 : 1;
        static Dismount dismount = Dismount::Centre;
        static uint64_t dismount_began = tick, main_landed_at = 0;
        static bool brake = false;
        auto steer = [&](int direction, int magnitude, uint16_t buttons = 0) {
            const double angle = direction * 1.570796326794897 -
                GetAngleToCamera(0) * 6.283185307179586 / 65536.0;
            ntr::input_test_controls(true, buttons,
                static_cast<int16_t>(std::sin(angle) * magnitude),
                static_cast<int16_t>(-std::cos(angle) * magnitude));
        };
        auto *cart = dActor_c::FindWithID(boarded);
        const bool on_cart = hit && owner && owner->actorID == 136 && owner->uniqueID == boarded;
        const bool walking = !std::strcmp(state, "St_Walk_Main");
        const bool waiting = !std::strcmp(state, "St_Wait_Main");
        if (dismount == Dismount::Centre) {
            if (!cart || !on_cart || tick - dismount_began > 1024) {
                dismount = Dismount::Failed;
                event("direct-cart-centre-failed");
            } else if (walking || waiting) {
                const int dx = cart->mPosX - player->mPosX;
                if (std::abs(dx) <= 20 * 4096) {
                    dismount = Dismount::Settle;
                    event("direct-cart-centred");
                } else {
                    steer(dx > 0 ? 1 : -1, 9000);
                    return;
                }
            }
        }
        if (dismount == Dismount::Settle && waiting && !player->mHorzSpeed && on_cart) {
            if (std::abs(cart->mPosX - player->mPosX) > 70 * 4096)
                dismount = Dismount::Centre;
            else dismount = Dismount::Window;
        }
        if (dismount == Dismount::Window && on_cart && cart && waiting &&
            cart->mPosX > 60 * 4096 && cart->mPosY > -1700 * 4096) {
            dismount = Dismount::Run;
            dismount_began = tick;
            event("direct-cart-runway");
        }
        if (dismount == Dismount::Run) {
            if (!on_cart || tick - dismount_began > 90) {
                dismount = Dismount::Failed;
                event("direct-cart-runway-failed");
            } else if (walking && player->mHorzSpeed > 0xa000) {
                dismount = Dismount::Crouch;
                event("direct-cart-crouch");
            } else {
                steer(launch_direction, 32767);
                return;
            }
        }
        if (dismount == Dismount::Crouch) {
            if (!std::strcmp(state, "St_LongJump_Main")) {
                dismount = Dismount::Flight;
                dismount_began = tick;
                event("direct-cart-long-jump");
            } else if (!on_cart || tick - dismount_began > 90) {
                dismount = Dismount::Failed;
                event("direct-cart-takeoff-failed");
            } else {
                steer(launch_direction, 32767, !std::strcmp(state, "St_Crouch_Main") ? 0x102 : 0x100);
                return;
            }
        }
        if (dismount == Dismount::Flight) {
            if (hit && !owner && !player->mIsAirborne &&
                (main_ledge ? (player->mPosX >= -1300 * 4096 && player->mPosX <= -900 * 4096 &&
                    player->mPosY >= -1620 * 4096 && player->mPosY <= -1600 * 4096) :
                    (player->mPosX >= 780 * 4096 && player->mPosX <= 1320 * 4096 &&
                    player->mPosY >= -2020 * 4096 && player->mPosY <= -1940 * 4096)) &&
                player->mPosZ >= 3350 * 4096 && player->mPosZ <= 3850 * 4096) {
                dismount = Dismount::Landed;
                if (main_ledge) main_landed_at = tick;
                event(main_ledge ? "direct-cart-landed-main-platform" : "direct-cart-landed-upper-platform");
            } else if (tick - dismount_began > 240) {
                dismount = Dismount::Failed;
                event("direct-cart-flight-failed");
            } else {
                // Original LongJump air control changes speed by 1.5 units per
                // simulation update. Include one update of margin so landing
                // stays inside the x800..1320 raised stone surface.
                const double speed = (std::max)(0.0, player->mHorzSpeed / 4096.0);
                if (!brake && launch_direction * player->mPosX / 4096.0 + speed * speed / 3.0 + speed >= (main_ledge ? 1100.0 : 1050.0)) {
                    brake = true;
                    event("direct-cart-air-brake");
                }
                if (!brake || player->mHorzSpeed > 0) {
                    steer(brake ? -launch_direction : launch_direction, 32767);
                    return;
                }
            }
        }
        if (dismount == Dismount::Landed && main_ledge && main_landed_at &&
            tick >= main_landed_at + 100 && waiting && !player->mHorzSpeed &&
            std::getenv("SM64DS_PC_TEST_WHEEL_MAIN_ROUTE") && !replay_wheel_main_route_ready) {
            replay_wheel_main_route_ready = true;
            replay_course_route_waypoint = 0;
            replay_course_route_complete = false;
            event("main-rise-route");
        }
        if (dismount == Dismount::Landed && std::getenv("SM64DS_PC_TEST_WHEEL_UPPER_BANK")) {
            static bool arrived = false;
            const double dx = 2400 * 4096.0 - player->mPosX;
            const double dz = 3800 * 4096.0 - player->mPosZ;
            const double distance = std::hypot(dx, dz) / 4096.0;
            if (!arrived && waiting && !player->mHorzSpeed && tick > dismount_began + 240)
                event("upper-bank-walk");
            if (!arrived && distance < 45 && hit && !owner && !player->mIsAirborne) {
                arrived = true;
                event("upper-bank-arrived");
            }
            if (!arrived) {
                const double angle = std::atan2(dx, dz) - GetAngleToCamera(0) * 6.283185307179586 / 65536.0;
                const int magnitude = distance < 200 ? 9000 : 12000;
                ntr::input_test_controls(true, 0, static_cast<int16_t>(std::sin(angle) * magnitude),
                    static_cast<int16_t>(-std::cos(angle) * magnitude));
                return;
            }
        }
        ntr::input_test_controls(true, 0, 0, 0);
        return;
    }
    unsigned index = 0;
    for (auto *cart = dActor_c::FindWithActorID(136, nullptr); cart && index < 4;
         cart = dActor_c::FindWithActorID(136, cart), ++index) {
        const bool rising = cart_ids[index] == cart->uniqueID && cart->mPosY > cart_y[index];
        if (phase == 0 && rising && cart->mPosX > -120 * 4096 && cart->mPosX < -60 * 4096 &&
            cart->mPosY < -2240 * 4096 &&
            !player->mIsAirborne && !player->mHorzSpeed) {
            phase = 1;
            target = cart->uniqueID;
            began = tick;
            event("runway");
        }
        cart_ids[index] = cart->uniqueID;
        cart_y[index] = cart->mPosY;
    }
    if (phase > 0 && phase < 4 && tick - began > 240) {
        phase = 4;
        event("timeout");
    }
    if (phase == 1 && !player->mIsAirborne && player->mPosX < 645 * 4096 &&
        player->mHorzSpeed > 10 * 4096) {
        phase = 2;
        event("crouch");
    }
    uint16_t buttons = 0;
    if (phase == 2) {
        if (!std::strcmp(state, "St_Walk_Main")) buttons = 0x100;
        else if (!std::strcmp(state, "St_Crouch_Main")) buttons = 0x102;
        if (!std::strcmp(state, "St_LongJump_Main")) {
            phase = 3;
            event("long-jump");
        }
    }
    if (phase == 1 || phase == 2 || phase == 3) {
        auto *cart = dActor_c::FindWithID(target);
        if (phase == 3 && player->mPosX < 500 * 4096) braking = true;
        if (braking && player->mHorzSpeed <= 0) {
            ntr::input_test_controls(true, 0, 0, 0);
            return;
        }
        const double target_x = braking ? double(player->mPosX) + 1000 * 4096
            : phase == 3 && cart ? double(cart->mPosX) : -50.0 * 4096;
        const double target_z = braking ? double(player->mPosZ) : 3602.0 * 4096;
        const double angle = std::atan2(target_x - player->mPosX,
            target_z - player->mPosZ) - GetAngleToCamera(0) * 6.283185307179586 / 65536.0;
        ntr::input_test_controls(true, buttons,
            static_cast<int16_t>(std::sin(angle) * 32767),
            static_cast<int16_t>(-std::cos(angle) * 32767));
        return;
    }
    ntr::input_test_controls(true, 0, 0, 0);
}

// Optional QA continuation through the upper red switch and its timer.
static void replay_dark_world_stairs_switch(Player *p) {
    enum Phase { Settle, Align, AlignWait, Run, Crouch, Flight, Shelf, AimWait,
                 Press, SwitchHop, SwitchBrake, StepAside, StairApproach,
                 StairJump, StairExit, PipeRun, PipeJump, Done, Fail };
    static Phase phase=Settle;
    static uint64_t start=ntr::rt_frame(), jumped=0;
    static bool braking=false;
    static bool switchActivated=false;
    static unsigned tread=0;
    static const bool climb=std::getenv("SM64DS_PC_TEST_DARK_WORLD_STAIRS_CLIMB")!=nullptr;
    static const bool enterPipe=std::getenv("SM64DS_PC_TEST_DARK_WORLD_ARENA_PIPE")!=nullptr;
    static bool pipeBraking=false;
    const auto tick=ntr::rt_frame();
    const char *state=pc_player_state_name(p);
    const bool idle=!p->mHorzSpeed&&!std::strcmp(state,"St_Wait_Main");
    const auto *hit=p->mMeshClsn.IsOnGround()&&!p->mIsAirborne?
        static_cast<dBgPi *>(p->mMeshClsn.GetFloorResult()):nullptr;
    const auto *owner=hit&&hit->colliderIdx<24?hit->owner:nullptr;
    auto event=[&](const char *name){
        std::fprintf(stderr,"[native dark world stairs] %s tick=%llu pos=%d,%d,%d state=%s\n",
            name,static_cast<unsigned long long>(tick),p->mPosX,p->mPosY,p->mPosZ,state);
    };
    auto steer=[&](int x,int z,int magnitude,uint16_t buttons=0){
        const double angle=std::atan2(x*4096.0-p->mPosX,z*4096.0-p->mPosZ)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        ntr::input_test_controls(true,buttons,static_cast<int16_t>(std::sin(angle)*magnitude),static_cast<int16_t>(-std::cos(angle)*magnitude));
    };
    if(tick-start>(climb?1800:1400)&&phase!=Done&&phase!=Fail){phase=Fail;event("timeout");}
    if(phase==Settle&&tick>start+115&&idle&&hit&&!owner&&p->mPosY>1750*4096){
        phase=Align;event("roof-align");
    }
    if(phase==Align){
        if(p->mPosZ<375*4096)phase=AlignWait;
        else {steer(2728,340,14000);return;}
    }
    if(phase==AlignWait&&idle){phase=Run;event("roof-run");}
    if(phase==Run){
        if(hit&&!owner&&p->mPosX>2850*4096&&p->mHorzSpeed>12*4096&&!std::strcmp(state,"St_Walk_Main")){
            phase=Crouch;event("roof-crouch");
        } else {steer(3700,355,32767);return;}
    }
    if(phase==Crouch){
        if(!std::strcmp(state,"St_LongJump_Main")){phase=Flight;jumped=tick;event("roof-long-jump");}
        else {steer(3700,355,32767,!std::strcmp(state,"St_Crouch_Main")?0x102:0x100);return;}
    }
    if(phase==Flight){
        if(hit&&!owner&&p->mPosX>3560*4096&&p->mPosX<3860*4096&&
           p->mPosZ>298*4096&&p->mPosZ<540*4096&&p->mPosY>1590*4096){
            phase=Shelf;jumped=tick;event("shelf-landed");
        } else if(tick-jumped>160){phase=Fail;event("shelf-missed");}
        else {
            const double speed=(std::max)(0.0,p->mHorzSpeed/4096.0);
            if(!braking&&p->mPosX/4096.0+speed*speed/3.0+speed>=3705){
                braking=true;event("roof-brake");
            }
            if(!braking||p->mHorzSpeed>0){steer(braking?2400:3700,355,32767);return;}
        }
    }
    if(phase==Shelf&&tick>jumped+70){
        if(std::abs(p->mPosX-3850*4096)<25*4096&&std::abs(p->mPosZ-425*4096)<25*4096){
            phase=AimWait;event("switch-align");
        } else {steer(3850,425,13500);return;}
    }
    if(phase==AimWait&&idle){phase=Press;event("switch-walk");}
    if(phase==Press){
        // The slope ends at a lip that Mario cannot walk over.
        if(p->mPosZ>350*4096){steer(3855,-6,32767);return;}
        phase=SwitchHop;
        jumped=tick;
        event("switch-hop");
    }
    if(phase==SwitchHop){
        if(owner&&owner->actorID==11&&p->mPosZ<135*4096){
            phase=SwitchBrake;
            event("switch-brake");
        } else {
            steer(3855,-6,32767,tick<jumped+14?2:0);
            return;
        }
    }
    if(phase==SwitchBrake){
        if(!switchActivated&&Event::GetBit(0)){
            switchActivated=true;
            event("switch-event-on");
        }
        if(switchActivated&&idle&&hit)phase=StepAside;
    }
    if(phase==StepAside){
        // Leave the trigger radius before its timer expires, but stay on
        // the switch platform to observe the stairs returning to the ramp.
        if(hit&&p->mPosX>4015*4096&&p->mPosY>1650*4096&&std::abs(p->mPosZ)<240*4096){
            phase=climb?StairApproach:Done;event("switch-clear");
        } else {steer(4040,75,14500);return;}
    }
    if((phase==StairApproach||phase==StairJump||phase==StairExit)&&!Event::GetBit(0)){
        phase=Fail;
        event("stairs-expired-before-exit");
    }
    if(phase==StairApproach){
        const int edge=4155+300*tread;
        const int floor=1700+250*tread;
        if(owner&&owner->actorID==134&&std::abs(p->mPosY-floor*4096)<12*4096&&
           p->mPosX>=(edge-95)*4096&&p->mHorzSpeed>=5*4096){
            phase=StairJump;
            jumped=tick;
            event("stair-jump");
        } else {
            steer(edge+130,75,17800);
            return;
        }
    }
    if(phase==StairJump){
        const int edge=4155+300*tread;
        const int floor=1950+250*tread;
        if(owner&&owner->actorID==134&&std::abs(p->mPosY-floor*4096)<12*4096&&p->mPosX>=edge*4096){
            event("stair-landed");
            ++tread;
            phase=tread==4?StairExit:StairApproach;
        } else if(tick-jumped>95){
            phase=Fail;
            event("stair-jump-missed");
        } else {
            steer(edge+220,75,17800,tick<jumped+36?2:0);
            return;
        }
    }
    if(phase==StairExit){
        if(hit&&!owner&&p->mPosX>=5500*4096&&std::abs(p->mPosY-2700*4096)<12*4096){
            phase=enterPipe?PipeRun:Done;
            event("stairs-exit-landed");
        } else {
            steer(5550,75,17800);
            return;
        }
    }
    if(phase==PipeRun){
        if(hit&&!owner&&p->mPosX>=6375*4096&&std::abs(p->mPosZ+6*4096)<65*4096){
            phase=PipeJump;
            jumped=tick;
            event("arena-pipe-jump");
        } else {
            steer(6655,-6,17800);
            return;
        }
    }
    if(phase==PipeJump&&tick-jumped<140){
        const uint16_t buttons=tick<jumped+36?2:0;
        const double speed=(std::max)(0.0,p->mHorzSpeed/4096.0);
        // Normal jumps brake by 0xd00 fixed-point units per game step.
        // Wait for the original jump state before reversing the stick.
        const double stopDistance=speed*speed/(2.0*0xd00/4096.0)-speed/2.0;
        if(!pipeBraking&&!std::strcmp(state,"St_Jump_Main")&&
           p->mPosX/4096.0+stopDistance>=6655){
            pipeBraking=true;
            event("arena-pipe-brake");
        }
        if(!pipeBraking||p->mHorzSpeed>0){
            steer(pipeBraking?6000:6800,-6,pipeBraking?32767:17800,buttons);
        } else {
            ntr::input_test_controls(true,buttons,0,0);
        }
        return;
    }
    if(phase==PipeJump&&tick-jumped>=140){
        phase=Fail;
        event("arena-pipe-missed");
    }
    ntr::input_test_controls(true,0,0,0);
}

// Optional QA continuation: ordinary jump onto the upper native diamond loop.
static void replay_dark_world_upper_diamond(Player *p) {
    enum Phase { Align, Settle, Wait, Jump, Ride, Center, CenterWait, Window, RunUp, TransferCrouch, Flight, Transferred, BankRun, BankFlight, BankLanded, Failed };
    static Phase phase=Align;
    static uint64_t began=ntr::rt_frame(),jumped=0,ride_at=0,transfer_at=0;
    static unsigned target=0;
    static bool transfer_brake=false;
    const auto tick=ntr::rt_frame();
    const char *state=pc_player_state_name(p);
    const auto *hit=p->mMeshClsn.IsOnGround()&&!p->mIsAirborne?static_cast<dBgPi *>(p->mMeshClsn.GetFloorResult()):nullptr;
    const auto *owner=hit&&hit->colliderIdx<24?hit->owner:nullptr;
    auto event=[&](const char *name){std::fprintf(stderr,"[native upper diamond] %s tick=%llu uid=%u pos=%d,%d,%d state=%s\n",name,static_cast<unsigned long long>(tick),target,p->mPosX,p->mPosY,p->mPosZ,state);};
    auto steer=[&](int x,int z,int magnitude,uint16_t buttons=0){
        const double angle=std::atan2(x*4096.0-p->mPosX,z*4096.0-p->mPosZ)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        ntr::input_test_controls(true,buttons,static_cast<int16_t>(std::sin(angle)*magnitude),static_cast<int16_t>(-std::cos(angle)*magnitude));
    };
    if(tick-began>6000&&phase!=Ride&&phase!=Transferred&&phase!=BankLanded&&phase!=Failed){phase=Failed;event("timeout");}
    if(phase==Align){
        if(std::abs(p->mPosX+3450*4096)<20*4096){phase=Settle;began=tick;event("bank-edge");}
        else {steer(-3450,-2101,9000);return;}
    }
    if(phase==Settle&&tick>began+60&&!p->mHorzSpeed&&!std::strcmp(state,"St_Wait_Main")){phase=Wait;began=tick;event("waiting");}
    if(phase==Wait){
        for(auto *a=dActor_c::FindWithActorID(135,nullptr);a;a=dActor_c::FindWithActorID(135,a)) {
            if(a->mPosY>980*4096&&a->mPosY<1010*4096&&a->mPosX<-2850*4096&&a->mPosZ<-2250*4096&&a->mPrevAngleY==0){
                target=a->uniqueID;phase=Jump;jumped=tick;event("jump");break;
            }
        }
    }
    if(phase==Jump){
        if(owner&&owner->actorID==135){target=owner->uniqueID;phase=Ride;ride_at=tick;event("boarded");}
        else {steer(-2894,-2101,22000,tick<jumped+12?2:0);return;}
    }
    if(std::getenv("SM64DS_PC_TEST_UPPER_DIAMOND_TRANSFER")) {
        auto *source=dActor_c::FindWithID(target);
        if(phase==Ride&&tick>ride_at+480){phase=Center;event("transfer-center");}
        if(phase==Center&&source){
            if(std::hypot(double(p->mPosX-source->mPosX),double(p->mPosZ-source->mPosZ))<20*4096){phase=CenterWait;transfer_at=tick;event("transfer-centered");}
            else {steer(source->mPosX/4096,source->mPosZ/4096,9000);return;}
        }
        if(phase==CenterWait&&tick>transfer_at+60&&!p->mHorzSpeed&&!std::strcmp(state,"St_Wait_Main")){phase=Window;event("transfer-wait");}
        if(phase==Window&&source&&source->mPosZ>-1850*4096&&source->mPrevAngleY==16384&&source->mPosX>-2630*4096&&source->mPosX<-2530*4096){phase=RunUp;transfer_at=tick;event("transfer-run");}
        if(phase==RunUp&&source){
            if(owner&&owner->uniqueID==target&&p->mPosZ-source->mPosZ>100*4096&&p->mHorzSpeed>10*4096&&!std::strcmp(state,"St_Walk_Main")){phase=TransferCrouch;transfer_at=tick;event("transfer-crouch");}
            else {steer(source->mPosX/4096,source->mPosZ/4096+400,22000);return;}
        }
        if(phase==TransferCrouch){
            if(!std::strcmp(state,"St_LongJump_Main")){phase=Flight;transfer_at=tick;event("transfer-jump-request");}
            else {steer(-2304,-950,22000,!std::strcmp(state,"St_Crouch_Main")?0x102:0x100);return;}
        }
        if(phase==Flight){
            if(owner&&owner->actorID==135&&owner->uniqueID!=target&&owner->mPosZ>-1300*4096){target=owner->uniqueID;phase=Transferred;transfer_at=tick;event("transfer-landed");}
            else if(tick-transfer_at>200){phase=Failed;event("transfer-flight-failed");}
            else {
                const double speed=(std::max)(0.0,p->mHorzSpeed/4096.0);
                if(!transfer_brake&&p->mPosZ/4096.0+speed*speed/3.0+speed>=-950){transfer_brake=true;event("transfer-brake");}
                if(!transfer_brake||p->mHorzSpeed>0){steer(-2304,transfer_brake?-3500:-950,32767);return;}
            }
        }
    }
    if(std::getenv("SM64DS_PC_TEST_UPPER_DIAMOND_DISMOUNT")) {
        const auto *island=owner&&owner->uniqueID==target?owner:nullptr;
        // Wait for the eastbound pass along the side closest to the bank.
        if(phase==Transferred&&tick>transfer_at+90&&island&&island->mPosZ>-650*4096&&
           island->mPosX>-1900*4096&&island->mPosX<-1840*4096&&island->mPrevAngleY==16384&&
           !p->mHorzSpeed&&!std::strcmp(state,"St_Wait_Main")){
            phase=BankRun;event("bank-run");
        }
        if(phase==BankRun){
            if(!island){phase=Failed;event("bank-run-lost-floor");}
            else if(p->mPosZ-island->mPosZ>25*4096&&p->mHorzSpeed>12*4096&&!std::strcmp(state,"St_Walk_Main")){
                phase=BankFlight;transfer_at=tick;event("bank-jump");
            } else {steer(p->mPosX/4096,-100,32767);return;}
        }
        if(phase==BankFlight){
            if(hit&&!owner&&p->mPosZ>-375*4096&&p->mPosX>-1980*4096&&
               std::abs(p->mPosY-1000*4096)<5*4096){
                phase=BankLanded;transfer_at=tick;event("bank-landed");
            } else if(tick-transfer_at>150){phase=Failed;event("bank-flight-failed");}
            else if(p->mPosZ<-130*4096){steer(-1700,-80,32767,tick<transfer_at+12?2:0);return;}
        }
    }
    if(phase==BankLanded&&std::getenv("SM64DS_PC_TEST_DARK_WORLD_SEESAW")) {
        enum See { Rest, Run, Hop, Cross, FirstLaunch, Transfer, SecondCross, SecondLaunch, Exit, Stop, Fail };
        static See step=Rest;
        static uint64_t jump_at=0;
        static unsigned seesaw_uid=0, second_uid=0;
        const bool transfer=std::getenv("SM64DS_PC_TEST_DARK_WORLD_SEESAW_TRANSFER")!=nullptr;
        auto trace=[&](const char *name){
            std::fprintf(stderr,"[native dark world seesaw] %s tick=%llu uid=%u pos=%d,%d,%d state=%s\n",
                name,static_cast<unsigned long long>(tick),second_uid?second_uid:seesaw_uid,p->mPosX,p->mPosY,p->mPosZ,state);
        };
        if(tick-transfer_at>1000&&step!=Stop&&step!=Fail){step=Fail;trace("timeout");}
        if(step==Rest&&tick-transfer_at>75&&!p->mHorzSpeed&&!std::strcmp(state,"St_Wait_Main")){
            step=Run;trace("run");
        }
        if(step==Run){
            if(hit&&!owner&&p->mPosX>-1345*4096&&p->mPosZ>220*4096&&
               p->mHorzSpeed>12*4096&&!std::strcmp(state,"St_Walk_Main")){
                step=Hop;jump_at=tick;trace("jump");
            } else {steer(-1250,315,32767);return;}
        }
        if(step==Hop){
            if(owner&&owner->actorID==133&&owner->mPosY<1000*4096){
                seesaw_uid=owner->uniqueID;step=Cross;trace("boarded");
            } else if(tick-jump_at>110){step=Fail;trace("missed");}
            else {steer(-320,470,32767,tick<jump_at+12?2:0);return;}
        }
        if(step==Cross){
            if(!owner||owner->uniqueID!=seesaw_uid){step=Fail;trace("lost-floor");}
            else if(transfer&&p->mPosX>-120*4096){step=FirstLaunch;trace("transfer-run");}
            else if(p->mPosX>220*4096){step=Stop;trace("crossed-center");}
            else {steer(400,500,17000);return;}
        }
        if(step==FirstLaunch){
            if(!owner||owner->uniqueID!=seesaw_uid){step=Fail;trace("transfer-lost-floor");}
            else if(p->mPosX>445*4096&&p->mPosY>1100*4096&&owner->mAngleX<-1500&&
                    p->mHorzSpeed>12*4096&&!std::strcmp(state,"St_Walk_Main")){
                step=Transfer;jump_at=tick;trace("transfer-jump");
            } else if(p->mPosX>535*4096){step=Fail;trace("transfer-no-window");}
            else {steer(950,500,32767);return;}
        }
        if(step==Transfer){
            if(owner&&owner->actorID==133&&owner->uniqueID!=seesaw_uid&&owner->mPosY>1200*4096){
                second_uid=owner->uniqueID;step=SecondCross;trace("transfer-landed");
            } else if(tick-jump_at>130){step=Fail;trace("transfer-missed");}
            else {steer(1750,500,32767,tick<jump_at+12?2:0);return;}
        }
        if(step==SecondCross){
            if(!owner||owner->uniqueID!=second_uid){step=Fail;trace("second-lost-floor");}
            else if(p->mPosX>1700*4096){step=SecondLaunch;trace("exit-run");}
            else {steer(2400,500,32767);return;}
        }
        if(step==SecondLaunch){
            if(!owner||owner->uniqueID!=second_uid){step=Fail;trace("second-lost-floor");}
            else if(p->mPosX>1950*4096&&p->mHorzSpeed>12*4096&&!std::strcmp(state,"St_Walk_Main")){
                step=Exit;jump_at=tick;trace("exit-jump");
            } else {steer(2650,500,32767);return;}
        }
        if(step==Exit){
            // The original ledge climb can put Mario on the upper stone
            // platform. Keep steering until he is clear of its lip.
            if(hit&&!owner&&p->mPosX>=2600*4096&&
               (std::abs(p->mPosY-1800*4096)<5*4096||std::abs(p->mPosY-1000*4096)<5*4096)){
                step=Stop;trace(p->mPosY>1500*4096?"exit-upper-landed":"exit-landed");
            } else if(tick-jump_at>150){step=Fail;trace("exit-missed");}
            else if(p->mPosX<2600*4096){steer(2750,500,32767,tick<jump_at+12?2:0);return;}
        }
        if(step==Stop&&std::getenv("SM64DS_PC_TEST_DARK_WORLD_STAIRS_SWITCH")){
            replay_dark_world_stairs_switch(p);return;
        }
    }
    ntr::input_test_controls(true,0,0,0);
}

static bool replay_dark_world_extending_cross(Player *p) {
    if (!std::getenv("SM64DS_PC_TEST_EXTENDING_CROSS")) return false;
    enum Phase { Approach, Wait, Cross, BoardFlight, Flight, Landed, Failed };
    static Phase phase=Approach;
    static uint64_t began=ntr::rt_frame(),jump_until=0,landed_at=0;
    static unsigned boarded=0;
    const auto tick=ntr::rt_frame();
    const char *state=pc_player_state_name(p);
    const auto *hit=p->mMeshClsn.IsOnGround() && !p->mIsAirborne ? static_cast<dBgPi *>(p->mMeshClsn.GetFloorResult()):nullptr;
    const auto *owner=hit && hit->colliderIdx<24?hit->owner:nullptr;
    auto event=[&](const char *name){std::fprintf(stderr,"[native extending cross] %s tick=%llu uid=%u pos=%d,%d,%d state=%s\n",name,static_cast<unsigned long long>(tick),boarded,p->mPosX,p->mPosY,p->mPosZ,state);};
    auto steer=[&](int x,int magnitude,uint16_t buttons=0){
        const double angle=std::atan2(x*4096.0-p->mPosX,-2101*4096.0-p->mPosZ)-GetAngleToCamera(0)*6.283185307179586/65536.0;
        ntr::input_test_controls(true,buttons,static_cast<int16_t>(std::sin(angle)*magnitude),static_cast<int16_t>(-std::cos(angle)*magnitude));
    };
    if(owner && owner->actorID==138 && !boarded){boarded=owner->uniqueID;event("boarded");}
    if(tick-began>1600 && phase!=Landed && phase!=Failed){phase=Failed;event("timeout");}
    if(phase==Approach){
        if(std::abs(p->mPosX+6130*4096)<20*4096){phase=Wait;event("bank-edge");}
        else {steer(-6130,9000);return true;}
    }
    if(phase==Wait && !p->mHorzSpeed && !std::strcmp(state,"St_Wait_Main")){
        auto *lift=dActor_c::FindWithActorID(138,nullptr);
        if(lift && lift->mPosX<-5500*4096 && lift->mPrevAngleY==-16384){phase=Cross;event("walk");}
    }
    if(phase==BoardFlight){
        if(boarded){phase=Cross;}
        else {steer(-5000,22000,tick<jump_until?2:0);return true;}
    }
    if(phase==Cross){
        if(!boarded && p->mPosX>-6070*4096 && p->mHorzSpeed>8*4096 && !std::strcmp(state,"St_Walk_Main")){
            phase=BoardFlight;jump_until=tick+12;event("bank-hop");
            steer(-5000,22000,2);return true;
        }
        if(boarded && owner && owner->actorID==138 && p->mPosX>-5530*4096 && p->mHorzSpeed>8*4096 && !std::strcmp(state,"St_Walk_Main")){
            phase=Flight;jump_until=tick+12;event("jump");
        } else {steer(-5000,22000);return true;}
    }
    if(phase==Flight){
        if(hit && !owner && !p->mIsAirborne && p->mPosX>-5200*4096 && p->mPosY>1180*4096){phase=Landed;landed_at=tick;event("landed");}
        else if(p->mPosX<-5050*4096){steer(-5000,16000,tick<jump_until?2:0);return true;}
    }
    if(phase==Landed && std::getenv("SM64DS_PC_TEST_EXTENDING_NEXT_ISLAND")) {
        enum Next { Settle, Run, Crouch, Air, Done, Fail };
        static Next next=Settle;
        static uint64_t started=0;
        static bool brake=false;
        if(!started)started=tick;
        if(tick-started>1000 && next!=Done && next!=Fail){next=Fail;event("next-island-timeout");}
        if(next==Settle && tick>started+100 && !p->mHorzSpeed && !std::strcmp(state,"St_Wait_Main")){next=Run;event("next-island-run");}
        if(next==Run){
            if(p->mPosX>-4950*4096 && p->mHorzSpeed>0xa000){next=Crouch;event("next-island-crouch");}
            else {steer(-3600,32767);return true;}
        }
        if(next==Crouch){
            if(!std::strcmp(state,"St_LongJump_Main")){next=Air;event("next-island-jump");}
            else {steer(-3600,32767,!std::strcmp(state,"St_Crouch_Main")?0x102:0x100);return true;}
        }
        if(next==Air){
            if(hit && !owner && !p->mIsAirborne && p->mPosX>-3950*4096 && p->mPosX<-3250*4096 && std::abs(p->mPosY-1000*4096)<5*4096){next=Done;event("next-island-landed");}
            else {
                const double speed=(std::max)(0.0,p->mHorzSpeed/4096.0);
                if(!brake && p->mPosX/4096.0+speed*speed/3.0+speed>=-3600){brake=true;event("next-island-brake");}
                if(!brake || p->mHorzSpeed>0){steer(brake?-6000:-3600,32767);return true;}
            }
        }
        if(next==Done && std::getenv("SM64DS_PC_TEST_UPPER_DIAMOND")){
            replay_dark_world_upper_diamond(p);return true;
        }
    }
    if(phase==Landed && hit && !owner && tick>=landed_at+340 &&
       !std::strcmp(state,"St_Wait_Main"))replay_dark_world_extending_cross_settled=true;
    ntr::input_test_controls(true,0,0,0);return true;
}

// Input-only Fire Sea route continuation after reaching the first path lift.
static bool replay_firesea_first_platform() {
    if (data_0209f2f8 != 37 || !replay_course_route_complete ||
        !std::getenv("SM64DS_PC_AUTOMATION_ONLY") ||
        !std::getenv("SM64DS_PC_TEST_FIRESEA_PATH_LIFT")) return false;
    auto *p = static_cast<Player *>(data_0209f394[0]);
    if (!p || p->aliveState != 1) return false;
    const auto *hit = p->mMeshClsn.IsOnGround() && !p->mIsAirborne
        ? static_cast<dBgPi *>(p->mMeshClsn.GetFloorResult()) : nullptr;
    const auto *owner = hit && hit->colliderIdx < 24 ? hit->owner : nullptr;
    const auto tick = ntr::rt_frame();
    const char *state = pc_player_state_name(p);
    const double x = p->mPosX / 4096.0;
    const double z = p->mPosZ / 4096.0;
    enum Phase {
        Ride, Run, Jump, Landed, CrossBlock, ReboardJump, Reboarded,
        GuraRun, GuraJump, GuraLanded, SecondRun, SecondJump, SecondLanded,
        ReturnRun, ReturnJump, Returned, BankRun, BankJump, BankLanded,
        IslandLineUp, IslandBrake, IslandRun, IslandJump, IslandLanded,
        RidgeRun, RidgeJump, EastBankLanded, BullyApproach, BullyHit, BullyAim, BullyStrike,
        GrateCross, GreenBank, SeesawApproach, SeesawView, RunwayTravel, RunwayEnd,
        PoleRun, PoleJump, PoleClimb, PoleHold, PoleTip, PoleTipRelease,
        PoleHeadstand, PoleExitJump, PoleBrake, PoleDrop, PoleShelf,
        AmpContact, AmpRetreat, AmpRetreatJump, AmpRetreatHold,
        RisingLiftRamp, RisingLiftView, RisingLiftJump, RisingLiftHold,
        LiftPoleCombo, LiftPoleFlight, LiftPoleLedge, LiftPoleClimb, LiftPoleHold, LiftBankWest, LiftBankLineUp, LiftBankSettle, LiftBankRun, LiftBankJump, LiftBankRide, LiftTopWalk, LiftTopHold, LiftGapRun, LiftGapCrouch, LiftGapAir, LiftGapBrake, LiftGapHold, UpperBlueRamp, UpperBlueCrest, UpperYellowLine, UpperYellowSettle, UpperYellowClimb, UpperYellowEvade, UpperYellowHold, UpperSilverInward, UpperSilverDrop, UpperSilverHold, SilverDirectLaunch, SilverDirectAir, SilverDirectBrake, SilverDirectLand, SilverWestDrop, SilverWestHold, SlideNearJump, SlideNearRide, SlideFarJump, SlideFarRide, SlideBankJump, SlideBankHold, SlideBullyRun, SlideBullyJump, SlideBullyWest, SlideBullyHold, StretchRampClimb, StretchRampHold, StretchSecondLine, StretchSecondSettle, StretchSecondClimb, StretchSecondHold, StretchThirdLine, StretchThirdSettle, StretchThirdClimb, StretchThirdHold, StretchFourthLine, StretchFourthSettle, StretchFourthClimb, StretchFourthHold, StretchShelfLineX, StretchShelfLineZ, StretchShelfWait, StretchShelfWalk, StretchShelfHold, FixedRampLine, FixedRampUp, FixedRampTurn, FixedUpperRun, FixedUpperHold, FixedBlockLine, FixedBlockSettle, FixedBlockJump, UpperBridgeLine, UpperBridgeRun, UpperBridgeJump, UpperBridgeHold, UpperIslandRun, UpperIslandJump, UpperIslandHold, UpperDeckRun, UpperDeckCrouch, UpperDeckRidgeJump, UpperDeckRidgeBrake, UpperDeckRidgeRun, UpperDeckJump, UpperDeckHold, UpperPoleRun, UpperPoleJump, UpperPoleRejump, UpperPoleClimb, UpperPoleHold, UpperPoleTip, UpperPoleTipRelease, UpperPoleHeadstand, UpperPoleExit, UpperPoleExitBrake, UpperPoleShelf
    };
    static Phase phase = Ride;
    static uint64_t launched = 0, landed = 0, reboard_launch = 0, gura_launch = 0;
    static unsigned lift_uid = 0;
    static unsigned first_gura_uid = 0;
    static uint64_t gura_landed = 0, second_launch = 0, return_launch = 0, bank_launch = 0;
    static uint64_t bank_landed = 0, island_launch = 0;
    static uint64_t ridge_landed = 0, ridge_launch = 0;
    static unsigned island_uid = 0, ridge_hop = 0;
    static unsigned bully_uid = 0;
    static uint64_t bully_strike = 0;
    static uint64_t green_bank_tick = 0;
    static uint64_t runway_end_tick = 0, pole_launch = 0;
    static uint64_t pole_climbed = 0, pole_tip_release = 0, pole_exit_launch = 0;
    static uint64_t amp_retreat_launch = 0;
    static uint64_t lift_view_depart = 0, lift_view_jump = 0;
    static uint64_t lift_combo_launch = 0, lift_pole_jump = 0, lift_ledge_jump = 0;
    static uint64_t lift_bank_jump = 0, upper_bank_jump = 0;
    static uint64_t slide_jump = 0, slide_bully_jump = 0;
    static int slide_board_z = 0;
    static uint64_t fixed_block_jump = 0, upper_bridge_jump = 0, upper_island_jump = 0, upper_deck_jump = 0;
    static uint64_t upper_pole_jump = 0, upper_tip_release = 0, upper_pole_exit = 0;
    static uint64_t upper_shelf_tick = 0, second_pole_jump = 0;
    static uint64_t second_pole_grab = 0, second_tip_release = 0, second_exit = 0;
    static bool second_brake = false, second_settled = false;
    static uint64_t underpass_tick = 0, third_pole_jump = 0;
    static bool third_pole_run = false, third_pole_hop = false, third_pole_held = false;
    static uint64_t third_pole_grab = 0, third_tip_release = 0, third_exit = 0;
    static bool third_brake = false;
    static uint64_t third_shelf_tick = 0;
    static unsigned second_pole_uid = 0;
    static unsigned lift_combo_count = 0;
    static unsigned lift_combo_requested = 0;
    static unsigned pole_uid = 0;
    uint16_t buttons = 0;
    int steer = 0;
    double heading = 1.5707963267948966;
    if (phase == Ride && owner && owner->actorID == 144 && x >= -4580) {
        phase = Run;
        lift_uid = owner->uniqueID;
        std::fprintf(stderr, "[native Fire Sea route] run tick=%llu x=%.1f\n",
                     static_cast<unsigned long long>(tick), x);
    }
    if (phase == Run) {
        steer = 22000;
        if (owner && owner->actorID == 144 && x >= -4510 && p->mHorzSpeed >= 8*4096 &&
            !std::strcmp(state, "St_Walk_Main")) {
            phase = Jump;
            launched = tick;
            std::fprintf(stderr, "[native Fire Sea route] jump tick=%llu x=%.1f speed=%d\n",
                         static_cast<unsigned long long>(tick), x, p->mHorzSpeed);
        }
    }
    if (phase == Jump) {
        if (hit && !owner && -4350 < x && x < -4050 &&
            std::abs(p->mPosY + 2680*4096) < 8*4096) {
            phase = Landed;
            landed = tick;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] landed tick=%llu x=%.1f\n",
                         static_cast<unsigned long long>(tick), x);
        } else {
            if (tick < launched + 22) buttons = 2;
            steer = x < -4260 ? 22000 : 0;
        }
    }
    if (phase == Landed && tick >= landed + 20 && std::getenv("SM64DS_PC_TEST_FIRESEA_REBOARD"))
        phase = CrossBlock;
    const auto *lift = phase == CrossBlock || phase == ReboardJump || phase == SecondLanded
        ? dActor_c::FindWithID(lift_uid) : nullptr;
    if (phase == CrossBlock) {
        const bool ready = lift && lift->aliveState == 1 && lift->mPosX > lift->mPrevPosX &&
            -4230*4096 <= lift->mPosX && lift->mPosX <= -3860*4096;
        if (x < -4210 || (ready && x < -4110)) steer = 22000;
        if (ready && hit && !owner && x >= -4210 && p->mHorzSpeed >= 8*4096 &&
            !std::strcmp(state, "St_Walk_Main")) {
            phase = ReboardJump;
            reboard_launch = tick;
            std::fprintf(stderr, "[native Fire Sea route] reboard-jump tick=%llu x=%.1f lift=%d\n",
                         static_cast<unsigned long long>(tick), x, lift->mPosX);
        }
    }
    if (phase == ReboardJump) {
        if (owner && owner->actorID == 144 && owner->uniqueID == lift_uid) {
            phase = Reboarded;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] reboarded tick=%llu uid=%u x=%.1f\n",
                         static_cast<unsigned long long>(tick), lift_uid, x);
        } else {
            if (tick < reboard_launch + 18) buttons = 2;
            steer = lift && p->mPosX < lift->mPosX + 40*4096 ? 22000 : 0;
        }
    }
    if (phase == Reboarded && owner && owner->uniqueID == lift_uid && x >= -3210 &&
        std::getenv("SM64DS_PC_TEST_FIRESEA_GURA")) {
        phase = GuraRun;
    }
    if (phase == GuraRun) {
        heading = std::atan2(-2810 - x, -650 - z);
        steer = 22000;
        if (owner && owner->uniqueID == lift_uid && z <= -190 && p->mHorzSpeed >= 10*4096 &&
            !std::strcmp(state, "St_Walk_Main")) {
            phase = GuraJump;
            gura_launch = tick;
            std::fprintf(stderr, "[native Fire Sea route] gura-jump tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == GuraJump) {
        if (owner && owner->actorID == 141) {
            phase = GuraLanded;
            first_gura_uid = owner->uniqueID;
            gura_landed = tick;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] gura-landed tick=%llu uid=%u x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), owner->uniqueID, x, z);
        } else {
            if (tick < gura_launch + 22) buttons = 2;
            const double dx = -2810 - x, dz = -650 - z;
            heading = std::atan2(dx, dz);
            steer = std::hypot(dx, dz) > 100 ? 22000 : 0;
        }
    }
    if (phase == GuraLanded && tick >= gura_landed + 24 &&
        std::getenv("SM64DS_PC_TEST_FIRESEA_GURA_CROSS")) phase = SecondRun;
    if (phase == SecondRun) {
        heading = std::atan2(-1910 - x, -675 - z);
        steer = 22000;
        if (owner && owner->uniqueID == first_gura_uid && x >= -2580 &&
            p->mHorzSpeed >= 12*4096 && !std::strcmp(state, "St_Walk_Main")) {
            phase = SecondJump;
            second_launch = tick;
            std::fprintf(stderr, "[native Fire Sea route] second-gura-jump tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == SecondJump) {
        if (owner && owner->actorID == 141 && owner->uniqueID != first_gura_uid) {
            phase = SecondLanded;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] second-gura-landed tick=%llu uid=%u x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), owner->uniqueID, x, z);
        } else {
            if (tick < second_launch + 22) buttons = 2;
            heading = std::atan2(-1910 - x, -675 - z);
            steer = x < -2010 ? 22000 : 0;
        }
    }
    if (phase == SecondLanded && lift && lift->aliveState == 1 &&
        lift->mPosX >= -1850*4096 && lift->mPosX > lift->mPrevPosX) phase = ReturnRun;
    if (phase == ReturnRun) {
        heading = std::atan2(-1530 - x, -55 - z);
        steer = 22000;
        if (owner && owner->actorID == 141 && z >= -470 &&
            p->mHorzSpeed >= 12*4096 && !std::strcmp(state, "St_Walk_Main")) {
            phase = ReturnJump;
            return_launch = tick;
            std::fprintf(stderr, "[native Fire Sea route] post-dip-jump tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == ReturnJump) {
        if (owner && owner->uniqueID == lift_uid) {
            phase = Returned;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] post-dip-boarded tick=%llu uid=%u x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), lift_uid, x, z);
        } else {
            if (tick < return_launch + 22) buttons = 2;
            const double dx = -1530 - x, dz = -55 - z;
            heading = std::atan2(dx, dz);
            steer = std::hypot(dx, dz) > 110 ? 22000 : 0;
        }
    }
    if (phase == Returned && owner && owner->uniqueID == lift_uid && x >= -835 &&
        std::getenv("SM64DS_PC_TEST_FIRESEA_ONEUP_BANK")) phase = BankRun;
    if (phase == BankRun) {
        heading = std::atan2(-150 - x, -100 - z);
        steer = 19000;
        if (owner && owner->uniqueID == lift_uid && x >= -560 &&
            p->mHorzSpeed >= 10*4096 && !std::strcmp(state, "St_Walk_Main")) {
            phase = BankJump;
            bank_launch = tick;
            std::fprintf(stderr, "[native Fire Sea route] bank-jump tick=%llu x=%.1f z=%.1f speed=%d\n",
                         static_cast<unsigned long long>(tick), x, z, p->mHorzSpeed);
        }
    }
    if (phase == BankJump) {
        if (hit && !owner && -300 < x && x < 0 && -300 < z && z < 300 &&
            std::abs(p->mPosY + 2800*4096) < 8*4096) {
            phase = BankLanded;
            bank_landed = tick;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] bank-landed tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        } else {
            if (tick < bank_launch + 16) buttons = 2;
            heading = std::atan2(-150 - x, -100 - z);
            steer = x < -245 ? 19000 : 0;
        }
    }
    if (phase == BankLanded && tick >= bank_landed + 104 &&
        std::getenv("SM64DS_PC_TEST_FIRESEA_UKISHIMA")) phase = IslandLineUp;
    if (phase == IslandLineUp) {
        heading = -1.5707963267948966;
        steer = 11000;
        if (x <= -218) {
            phase = IslandBrake;
            steer = 0;
        }
    }
    if (phase == IslandBrake && hit && !owner && !std::strcmp(state, "St_Wait_Main"))
        phase = IslandRun;
    if (phase == IslandRun) {
        heading = std::atan2(500 - x, -100 - z);
        steer = 22000;
        if (hit && !owner && x >= -51 && p->mHorzSpeed >= 15*4096 &&
            !std::strcmp(state, "St_Walk_Main")) {
            phase = IslandJump;
            island_launch = tick;
            std::fprintf(stderr, "[native Fire Sea route] island-jump tick=%llu x=%.1f z=%.1f speed=%d\n",
                         static_cast<unsigned long long>(tick), x, z, p->mHorzSpeed);
        }
    }
    if (phase == IslandJump) {
        if (owner && owner->actorID == 145) {
            phase = IslandLanded;
            island_uid = owner->uniqueID;
            ridge_landed = tick;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] island-landed tick=%llu uid=%u x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), owner->uniqueID, x, z);
        } else {
            if (tick < island_launch + 22) buttons = 2;
            heading = std::atan2(500 - x, -100 - z);
            steer = x < 320 ? 22000 : 0;
        }
    }
    // The island's low sections sink below the lava. Jump between the raised
    // ridges and wait for the island to rise before starting each run-up.
    constexpr double ridge_targets[] = {1100, 1700, 2200};
    constexpr double ridge_takeoffs[] = {646, 1246, 1780};
    if (phase == IslandLanded && std::getenv("SM64DS_PC_TEST_FIRESEA_ISLAND_CROSS") &&
        tick >= ridge_landed + (ridge_hop == 0 ? 310 : 22) &&
        owner && owner->uniqueID == island_uid && !std::strcmp(state, "St_Wait_Main") &&
        owner->mPosY >= -3006*4096 && owner->mPosY >= owner->mPrevPosY) phase = RidgeRun;
    if (phase == RidgeRun) {
        heading = std::atan2(ridge_targets[ridge_hop] - x, -100 - z);
        steer = 22000;
        if (owner && owner->uniqueID == island_uid && x >= ridge_takeoffs[ridge_hop] &&
            p->mHorzSpeed >= 10*4096 && !std::strcmp(state, "St_Walk_Main")) {
            phase = RidgeJump;
            ridge_launch = tick;
            std::fprintf(stderr, "[native Fire Sea route] ridge-jump tick=%llu hop=%u x=%.1f y=%.1f speed=%d\n",
                         static_cast<unsigned long long>(tick), ridge_hop + 1,
                         x, p->mPosY/4096.0, p->mHorzSpeed);
        }
    }
    if (phase == RidgeJump) {
        const double target = ridge_targets[ridge_hop];
        const bool east_bank = ridge_hop == 2;
        const bool landed_on_target = east_bank
            ? hit && !owner && x > 2000 && x < 2450 && std::abs(p->mPosY + 2700*4096) < 4*4096
            : owner && owner->uniqueID == island_uid && std::abs(target - x) < 90;
        if (landed_on_target) {
            phase = east_bank ? EastBankLanded : IslandLanded;
            ridge_landed = tick;
            ++ridge_hop;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] ridge-landed tick=%llu hop=%u x=%.1f y=%.1f\n",
                         static_cast<unsigned long long>(tick), ridge_hop, x, p->mPosY/4096.0);
        } else {
            if (tick < ridge_launch + 26) buttons = 2;
            heading = std::atan2(target - x, -100 - z);
            steer = x < target - (east_bank ? 75 : 140) ? 22000 : 0;
        }
    }
    if (phase == EastBankLanded && !std::strcmp(state, "St_Wait_Main") &&
        std::getenv("SM64DS_PC_TEST_FIRESEA_BULLY")) {
        phase = BullyApproach;
        std::fprintf(stderr, "[native Fire Sea route] bully-approach tick=%llu\n",
                     static_cast<unsigned long long>(tick));
    }
    if (phase == BullyApproach) {
        if (!std::strcmp(state, "St_Hurt_Main")) {
            phase = BullyHit;
            std::fprintf(stderr, "[native Fire Sea route] bully-hurt tick=%llu\n",
                         static_cast<unsigned long long>(tick));
        } else {
            const bool counter = std::getenv("SM64DS_PC_TEST_FIRESEA_BULLY_COUNTER") != nullptr;
            const double dx = (counter ? 2450 : 2340) - x;
            const double dz = (counter ? 125 : 230) - z;
            heading = std::atan2(dx, dz);
            steer = std::hypot(dx, dz) > 45 ? 18000 : 0;
            if (counter && x >= 2260 && z >= -10) {
                for (auto *bully = dActor_c::FindWithActorID(215, nullptr); bully;
                     bully = dActor_c::FindWithActorID(215, bully)) {
                    if (bully->aliveState == 1 && bully->mPosX > 1950*4096 && bully->mPosX < 2700*4096 &&
                        std::abs(bully->mPosY + 2700*4096) < 5*4096) {
                        bully_uid = bully->uniqueID;
                        phase = BullyAim;
                        std::fprintf(stderr, "[native Fire Sea route] bully-aim tick=%llu uid=%u x=%.1f z=%.1f\n",
                                     static_cast<unsigned long long>(tick), bully_uid, x, z);
                        break;
                    }
                }
            }
        }
    }
    if (phase == BullyAim) {
        const auto *bully = dActor_c::FindWithID(bully_uid);
        if (bully && bully->aliveState == 1) {
            const double dx = bully->mPosX/4096.0 - x, dz = bully->mPosZ/4096.0 - z;
            const double distance = std::hypot(dx, dz);
            heading = std::atan2(dx, dz);
            steer = 8200;
            const auto desired = static_cast<int>(heading*65536.0/6.283185307179586);
            // Start while the Bully is still in front of the attack cylinder,
            // allowing the first punch's animation to reach its active window.
            if (distance < 215 && std::abs(int(static_cast<s16>(desired - p->mAngleY))) < 0x2600 &&
                p->mHorzSpeed < 17*4096 && hit) {
                phase = BullyStrike;
                bully_strike = tick;
                steer = 0;
                std::fprintf(stderr, "[native Fire Sea route] bully-counter tick=%llu uid=%u distance=%.1f\n",
                             static_cast<unsigned long long>(tick), bully_uid, distance);
            }
        }
    }
    if (phase == BullyStrike && tick < bully_strike + 5) buttons = 1;
    if (phase == BullyStrike && tick >= bully_strike + 315 &&
        std::getenv("SM64DS_PC_TEST_FIRESEA_GRATE_CROSS") &&
        hit && !owner && !std::strcmp(state, "St_Wait_Main") &&
        !dActor_c::FindWithID(bully_uid)) {
        phase = GrateCross;
        std::fprintf(stderr, "[native Fire Sea route] grate-cross tick=%llu\n",
                     static_cast<unsigned long long>(tick));
    }
    if (phase == GrateCross) {
        // The center of the horizontal grate is continuous with both banks.
        const bool lift_view = std::getenv("SM64DS_PC_TEST_FIRESEA_RISING_LIFT_VIEW") != nullptr;
        heading = std::atan2((lift_view ? 2810 : 3220) - x, 125 - z);
        const double brake_x = lift_view ? 2660 :
            (std::getenv("SM64DS_PC_TEST_FIRESEA_SEESAW_VIEW") ? 3025 : 3110);
        steer = x < brake_x ? 19000 : 0;
        const bool settled = hit && !owner && z > 60 && z < 400 &&
            !std::strcmp(state, "St_Wait_Main");
        if (lift_view && settled && x >= 2660 && x < 2920) {
            phase = RisingLiftRamp;
            lift_view_depart = tick;
            std::fprintf(stderr, "[native Fire Sea route] rising-lift-view-depart tick=%llu\n",
                         static_cast<unsigned long long>(tick));
        } else if (!lift_view && settled && x >= 3110 && x < 3310) {
            phase = GreenBank;
            green_bank_tick = tick;
            std::fprintf(stderr, "[native Fire Sea route] green-bank tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == GreenBank && tick >= green_bank_tick + 54 &&
        std::getenv("SM64DS_PC_TEST_FIRESEA_SEESAW_VIEW")) {
        phase = SeesawApproach;
        std::fprintf(stderr, "[native Fire Sea route] seesaw-approach tick=%llu\n",
                     static_cast<unsigned long long>(tick));
    }
    if (phase == GreenBank && tick >= green_bank_tick + 2 &&
        std::getenv("SM64DS_PC_TEST_FIRESEA_LIFT_POLE")) {
        phase = LiftPoleCombo;
        std::fprintf(stderr, "[native Fire Sea route] lift-pole-approach tick=%llu\n",
                     static_cast<unsigned long long>(tick));
    }
    if (phase == LiftPoleCombo) {
        const bool jumping = !std::strcmp(state, "St_Jump_Main") && p->mIsAirborne;
        if (jumping && unsigned(p->mJumpComboStage) == lift_combo_count) {
            ++lift_combo_count;
            lift_combo_launch = tick;
            std::fprintf(stderr, "[native Fire Sea route] lift-pole-combo tick=%llu step=%u x=%.1f speed=%d\n",
                         static_cast<unsigned long long>(tick), lift_combo_count, x, p->mHorzSpeed);
            if (lift_combo_count == 3) {
                phase = LiftPoleFlight;
                lift_pole_jump = tick;
                std::fprintf(stderr, "[native Fire Sea route] lift-pole-triple tick=%llu x=%.1f z=%.1f\n",
                             static_cast<unsigned long long>(tick), x, z);
            }
        }
        const bool landing = !std::strcmp(state, "St_Land_Main");
        // Floor contact can precede the native Land state by a game update.
        // A press on that update is consumed before Land can use its edge.
        const bool ready = hit && (!lift_combo_count ||
            (landing && p->mJumpComboTimer && (lift_combo_count == 1 || p->mHorzSpeed > 20*4096)));
        if (ready) {
            buttons = 2;
            if (lift_combo_requested == lift_combo_count) {
                ++lift_combo_requested;
                std::fprintf(stderr, "[native Fire Sea route] lift-pole-press tick=%llu step=%u state=%s timer=%u speed=%d\n",
                             static_cast<unsigned long long>(tick), lift_combo_requested, state,
                             unsigned(p->mJumpComboTimer), p->mHorzSpeed);
            }
        } else if (jumping && tick < lift_combo_launch + (lift_combo_count == 1 ? 8 : 36)) {
            buttons = 2;
        }
        heading = std::atan2(3800 - x, 250 - z);
        if (lift_combo_count >= 2) steer = 32767;
    }
    if (phase == LiftPoleFlight || phase == LiftPoleLedge || phase == LiftPoleClimb) {
        if (!std::strcmp(state, "St_Climb_Main")) {
            dCc_c *attachment = nullptr;
            std::memcpy(&attachment, &p->unk_37c, sizeof(attachment));
            const auto *pole = attachment ? dActor_c::FindWithID(attachment->GetOwnerID()) : nullptr;
            if (pole && pole->actorID == 287 && pole->mPosX == 3800*4096) {
                if (phase != LiftPoleClimb) {
                    phase = LiftPoleClimb;
                    pole_uid = pole->uniqueID;
                    std::fprintf(stderr, "[native Fire Sea route] lift-pole-attached tick=%llu uid=%u offset=%d\n",
                                 static_cast<unsigned long long>(tick), pole->uniqueID, p->mAttachOffsetY);
                }
                if (p->mAttachOffsetY < 520*4096) {
                    ntr::input_test_controls(true, 0, 0, 32767);
                    return true;
                }
                phase = LiftPoleHold;
                std::fprintf(stderr, "[native Fire Sea route] lift-pole-climbed tick=%llu offset=%d\n",
                             static_cast<unsigned long long>(tick), p->mAttachOffsetY);
            }
        } else if (phase == LiftPoleClimb && hit && owner && owner->actorID == 143 &&
                   !lift_ledge_jump && !std::strcmp(state, "St_Wait_Main")) {
            // A grip at floor height can resolve as grounded on the seesaw.
            // Jump from its edge before steering back into the pole.
            phase = LiftPoleLedge;
            lift_ledge_jump = tick;
            buttons = 2;
            std::fprintf(stderr, "[native Fire Sea route] lift-pole-rejump tick=%llu x=%.1f\n",
                         static_cast<unsigned long long>(tick), x);
        } else if (phase == LiftPoleFlight || phase == LiftPoleLedge) {
            heading = std::atan2(3800 - x, 250 - z);
            steer = x < 3790 ? 16000 : 0;
            if (phase == LiftPoleFlight && tick < lift_pole_jump + 48) {
                buttons = 2;
                if (p->mHorzSpeed > 5*4096 && p->mPosY < -2110*4096) {
                    heading = (static_cast<int>(p->mPrevAngleY) + 0x8000)*6.283185307179586/65536.0;
                    steer = 32767;
                }
            }
            if (!std::strcmp(state, "St_LedgeHang_Main")) {
                phase = LiftPoleLedge;
                buttons = 0;
            }
            if (phase == LiftPoleLedge && !lift_ledge_jump && hit && !owner &&
                x >= 3749 && x <= 3849 && std::abs(p->mPosY + 1995*4096) < 4*4096 &&
                (!std::strcmp(state, "St_Wait_Main") || !std::strcmp(state, "St_Walk_Main"))) {
                lift_ledge_jump = tick;
            }
            if (lift_ledge_jump && tick < lift_ledge_jump + 22) buttons = 2;
            if (lift_ledge_jump && p->mPosY > -1940*4096) steer = 16000;
        }
    }
    if (phase == LiftPoleHold && std::getenv("SM64DS_PC_TEST_FIRESEA_LIFT_BANK")) {
        phase = PoleTip;
    }
    if (phase == RisingLiftRamp) {
        heading = std::atan2(2810 - x, -495 - z);
        steer = z > -420 ? 21000 : 0;
        if (hit && !owner && z < -400 && std::abs(p->mPosY + 2400*4096) < 4*4096 &&
            !std::strcmp(state, "St_Wait_Main")) {
            phase = RisingLiftView;
            std::fprintf(stderr, "[native Fire Sea route] rising-lift-view-reached tick=%llu\n",
                         static_cast<unsigned long long>(tick));
        }
    }
    if (phase == RisingLiftView && tick >= lift_view_depart + 350) {
        phase = RisingLiftJump;
        lift_view_jump = tick;
    }
    if (phase == RisingLiftJump) {
        if (tick < lift_view_jump + 32) buttons = 2;
        if (tick > lift_view_jump + 40 && hit && !owner) phase = RisingLiftHold;
    }
    if (phase == SeesawApproach) {
        heading = x < 3230 && z > -70 ? 3.141592653589793 : std::atan2(3950 - x, -120 - z);
        steer = x < 3840 ? 22000 : 0;
        if (hit && !owner && x >= 3840 && x < 4060 && !std::strcmp(state, "St_Wait_Main")) {
            phase = SeesawView;
            std::fprintf(stderr, "[native Fire Sea route] seesaw-view tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == SeesawView && x >= 4200 && hit && !owner && !std::strcmp(state, "St_Wait_Main") &&
        std::getenv("SM64DS_PC_TEST_FIRESEA_RUNWAY")) {
        phase = RunwayTravel;
        std::fprintf(stderr, "[native Fire Sea route] runway-start tick=%llu x=%.1f z=%.1f\n",
                     static_cast<unsigned long long>(tick), x, z);
    }
    if (phase == RunwayTravel) {
        heading = std::atan2(6050 - x, 260 - z);
        steer = x < 5890 ? 22000 : 0;
        if (hit && !owner && x >= 5980 && x < 6140 && z > 125 && z < 500 &&
            std::abs(p->mPosY + 2850*4096) < 4*4096 && !std::strcmp(state, "St_Wait_Main")) {
            phase = RunwayEnd;
            runway_end_tick = tick;
            std::fprintf(stderr, "[native Fire Sea route] runway-end tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == RunwayEnd && tick >= runway_end_tick + 60 &&
        std::getenv("SM64DS_PC_TEST_FIRESEA_NET_POLE")) {
        for (auto *pole = dActor_c::FindWithActorID(142, nullptr); pole;
             pole = dActor_c::FindWithActorID(142, pole)) {
            if (pole->aliveState == 1 && pole->mPosX == 6449*4096 &&
                pole->mPosY >= -3080*4096 && pole->mPosY >= pole->mPrevPosY) {
                pole_uid = pole->uniqueID;
                phase = PoleRun;
                std::fprintf(stderr, "[native Fire Sea route] pole-run tick=%llu uid=%u\n",
                             static_cast<unsigned long long>(tick), pole_uid);
                break;
            }
        }
    }
    if (phase == PoleRun) {
        heading = std::atan2(6449 - x, 260 - z);
        steer = 22000;
        if (x >= 6100 && std::getenv("SM64DS_PC_TEST_FIRESEA_AMP_CONTACT")) {
            phase = AmpContact;
        } else if (hit && !owner && x >= 6100 && p->mHorzSpeed >= 8*4096 &&
            !std::strcmp(state, "St_Walk_Main")) {
            phase = PoleJump;
            pole_launch = tick;
            std::fprintf(stderr, "[native Fire Sea route] pole-jump tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == AmpContact) {
        // Step down to the grate at the western end of the Amp's orbit.
        heading = std::atan2(6270 - x, 260 - z);
        steer = x < 6210 && std::strcmp(state, "St_Electrocute_Main") ? 22000 : 0;
        if (!std::strcmp(state, "St_Electrocute_Main") &&
            std::getenv("SM64DS_PC_TEST_FIRESEA_AMP_RETREAT")) phase = AmpRetreat;
    }
    if (phase == AmpRetreat && std::strcmp(state, "St_Electrocute_Main")) {
        heading = std::atan2(5990 - x, 260 - z);
        steer = 26000;
        if (hit && owner && owner->actorID == 142 && x <= 6305 &&
            p->mHorzSpeed >= 5*4096 && !std::strcmp(state, "St_Walk_Main")) {
            phase = AmpRetreatJump;
            amp_retreat_launch = tick;
            std::fprintf(stderr, "[native Fire Sea route] amp-retreat-jump tick=%llu x=%.1f\n",
                         static_cast<unsigned long long>(tick), x);
        }
    }
    if (phase == AmpRetreatJump) {
        if (hit && !owner && x >= 5700 && x < 6140 && z > 125 && z < 500 &&
            std::abs(p->mPosY + 2850*4096) < 4*4096) {
            phase = AmpRetreatHold;
            std::fprintf(stderr, "[native Fire Sea route] amp-retreat-landed tick=%llu x=%.1f\n",
                         static_cast<unsigned long long>(tick), x);
        } else {
            heading = std::atan2(5990 - x, 260 - z);
            steer = x > 6030 ? 26000 : 0;
            if (tick < amp_retreat_launch + 34) buttons = 2;
        }
    }
    if (phase == PoleJump || phase == PoleClimb) {
        if (!std::strcmp(state, "St_Climb_Main")) {
            dCc_c *attachment = nullptr;
            std::memcpy(&attachment, &p->unk_37c, sizeof(attachment));
            if (attachment && attachment->GetOwnerID() == pole_uid) {
                if (phase == PoleJump) {
                    phase = PoleClimb;
                    std::fprintf(stderr, "[native Fire Sea route] pole-attached tick=%llu uid=%u offset=%d\n",
                                 static_cast<unsigned long long>(tick), pole_uid, p->mAttachOffsetY);
                }
                if (p->mAttachOffsetY >= 530*4096) {
                    phase = PoleHold;
                    pole_climbed = tick;
                    std::fprintf(stderr, "[native Fire Sea route] pole-climbed tick=%llu uid=%u offset=%d\n",
                                 static_cast<unsigned long long>(tick), pole_uid, p->mAttachOffsetY);
                } else {
                    ntr::input_test_controls(true, 0, 0, 32767);
                    return true;
                }
            }
        } else if (phase == PoleJump) {
            if (tick < pole_launch + 24) buttons = 2;
            heading = std::atan2(6449 - x, 260 - z);
            steer = x < 6360 ? 22000 : 0;
        }
    }
    if (phase == PoleHold && tick >= pole_climbed + 100 &&
        std::getenv("SM64DS_PC_TEST_FIRESEA_POLE_EXIT")) phase = PoleTip;
    const bool lift_bank = std::getenv("SM64DS_PC_TEST_FIRESEA_LIFT_BANK") != nullptr;
    if (phase == PoleTip || phase == PoleTipRelease) {
        if (!std::strcmp(state, "St_Headstand_Main")) {
            phase = PoleHeadstand;
            std::fprintf(stderr, "[native Fire Sea route] pole-headstand tick=%llu uid=%u\n",
                         static_cast<unsigned long long>(tick), pole_uid);
        } else if (!std::strcmp(state, "St_Climb_Main")) {
            // Climbing turns Mario toward the current camera heading. Keep
            // climbing at the tip until he faces the shelf before rearming.
            const bool facing_shelf = std::abs(static_cast<int16_t>(p->mAngleY - 0x4000)) <= 0x800;
            if (phase == PoleTip && p->mAttachOffsetY >= (lift_bank ? 690 : 600)*4096 && (lift_bank || facing_shelf)) {
                phase = PoleTipRelease;
                pole_tip_release = tick;
                std::fprintf(stderr, "[native Fire Sea route] pole-tip tick=%llu offset=%d\n",
                             static_cast<unsigned long long>(tick), p->mAttachOffsetY);
            }
            // Releasing the stick arms the original headstand transition.
            const bool climb = phase == PoleTip || tick >= pole_tip_release + 6;
            ntr::input_test_controls(true, 0, 0, climb ? 32767 : 0);
            return true;
        }
    }
    if (phase == PoleHeadstand && p->mStateStep == 3) {
        const auto *pole = dActor_c::FindWithID(pole_uid);
        if (pole && (lift_bank || (pole->mPosY >= -3008*4096 && pole->mPosY >= pole->mPrevPosY))) {
            phase = PoleExitJump;
            pole_exit_launch = tick;
            std::fprintf(stderr, "[native Fire Sea route] pole-exit-jump tick=%llu y=%d yaw=%d\n",
                         static_cast<unsigned long long>(tick), p->mPosY, p->mAngleY);
        }
    }
    if (phase == PoleExitJump || phase == PoleBrake || phase == PoleDrop) {
        if (hit && !owner && (lift_bank
            ? (x >= 3300 && x <= 4300 && std::abs(p->mPosY + 1250*4096) < 4*4096)
            : (x >= 6750 && x < 7350 && z > -40 && z < 560 && std::abs(p->mPosY + 2100*4096) < 4*4096))) {
            phase = PoleShelf;
            std::fprintf(stderr, "[native Fire Sea route] pole-shelf-landed tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        } else if (tick < pole_exit_launch + 100) {
            if (tick < pole_exit_launch + 34) buttons = 2;
            // The stone begins at x=6750, before the overhanging item block.
            // Brake in the air so Mario drops onto that strip of stone.
            if (phase == PoleExitJump && x >= (lift_bank ? 4020 : 6600)) {
                phase = PoleBrake;
                std::fprintf(stderr, "[native Fire Sea route] pole-brake tick=%llu x=%.1f speed=%d\n",
                             static_cast<unsigned long long>(tick), x, p->mHorzSpeed);
            }
            if (phase == PoleBrake && p->mHorzSpeed <= 0x1800) phase = PoleDrop;
            if (phase == PoleBrake) {
                heading = (static_cast<int>(p->mPrevAngleY) + 0x8000)*6.283185307179586/65536.0;
                steer = 30000;
            } else if (phase == PoleExitJump && std::strcmp(state, "St_Headstand_Main")) {
                heading = std::atan2((lift_bank ? 4160 : 6940) - x, 260 - z);
                steer = 30000;
            }
        }
    }
    if (phase == PoleShelf && std::getenv("SM64DS_PC_TEST_FIRESEA_LIFT_RIDE") &&
        !std::strcmp(state, "St_Wait_Main")) {
        phase = LiftBankWest;
    }
    if (phase == LiftBankWest) {
        heading = std::atan2(3450 - x, 610 - z);
        steer = 22000;
        if (x < 3490) phase = LiftBankLineUp;
    }
    if (phase == LiftBankLineUp) {
        heading = std::atan2(3450 - x, 300 - z);
        steer = 20000;
        if (z < 345) phase = LiftBankSettle;
    }
    if (phase == LiftBankSettle) {
        steer = 0;
        if (!std::strcmp(state, "St_Wait_Main")) phase = LiftBankRun;
    }
    if (phase == LiftBankRun) {
        heading = std::atan2(2800 - x, 300 - z);
        steer = 32767;
        if (hit && !owner && x < 3340) {
            phase = LiftBankJump;
            lift_bank_jump = tick;
            std::fprintf(stderr, "[native Fire Sea route] lift-bank-jump tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == LiftBankJump) {
        if (hit && owner && owner->actorID == 140) {
            phase = LiftBankRide;
            std::fprintf(stderr, "[native Fire Sea route] rising-lift-boarded tick=%llu uid=%u\n",
                         static_cast<unsigned long long>(tick), owner->uniqueID);
        } else {
            buttons = tick < lift_bank_jump + 34 ? 2 : 0;
            heading = std::atan2(2800 - x, 300 - z);
            steer = x > 2900 ? 30000 : 0;
        }
    }
    if (phase == LiftBankRide) {
        buttons = 0;
        steer = 0;
    }
    if (phase == LiftBankRide && owner && owner->actorID == 140 &&
        owner->mPosY >= 250*4096 && std::getenv("SM64DS_PC_TEST_FIRESEA_LIFT_EXIT")) {
        phase = LiftTopWalk;
        std::fprintf(stderr, "[native Fire Sea route] rising-lift-exit tick=%llu\n",
                     static_cast<unsigned long long>(tick));
    }
    if (phase == LiftTopWalk) {
        heading = std::atan2(2180 - x, 300 - z);
        steer = 28000;
        if (hit && !owner && x < 2350 && std::abs(p->mPosY - 400*4096) < 4*4096) {
            phase = LiftTopHold;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] rising-lift-walkway tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == LiftTopHold && std::getenv("SM64DS_PC_TEST_FIRESEA_LIFT_GAP") &&
        !std::strcmp(state, "St_Wait_Main")) {
        phase = LiftGapRun;
    }
    if (phase == LiftGapRun) {
        heading = std::atan2(600 - x, 300 - z);
        steer = 32767;
        if (hit && !owner && x < 1850 && p->mHorzSpeed > 16*4096) phase = LiftGapCrouch;
    }
    if (phase == LiftGapCrouch) {
        heading = std::atan2(600 - x, 300 - z);
        steer = 32767;
        if (!std::strcmp(state, "St_LongJump_Main")) {
            phase = LiftGapAir;
            std::fprintf(stderr, "[native Fire Sea route] lift-gap-jump tick=%llu x=%.1f\n",
                         static_cast<unsigned long long>(tick), x);
        } else {
            buttons = !std::strcmp(state, "St_Crouch_Main") ? 0x102 : 0x100;
        }
    }
    if (phase == LiftGapAir || phase == LiftGapBrake) {
        if (hit && !owner && x < 900 && x > 200 &&
            std::abs(p->mPosY - 400*4096) < 4*4096) {
            phase = LiftGapHold;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] lift-gap-landed tick=%llu x=%.1f\n",
                         static_cast<unsigned long long>(tick), x);
        } else {
            const double speed = p->mHorzSpeed / 4096.0;
            if (phase == LiftGapAir && x - speed*speed/3.0 - speed <= 540) phase = LiftGapBrake;
            if (phase == LiftGapBrake && speed > 1) {
                heading = (static_cast<int>(p->mPrevAngleY) + 0x8000)*6.283185307179586/65536.0;
                steer = 32767;
            } else if (phase == LiftGapAir) {
                heading = std::atan2(600 - x, 300 - z);
                steer = 32767;
            }
        }
    }
    if (phase == LiftGapHold && std::getenv("SM64DS_PC_TEST_FIRESEA_UPPER_RAMP") &&
        !std::strcmp(state, "St_Wait_Main")) {
        phase = UpperBlueRamp;
    }
    if (phase == UpperBlueRamp) {
        heading = std::atan2(-580 - x, 300 - z);
        steer = x > -450 ? 32767 : 12000;
        if (hit && !owner && x < -530 && p->mPosY >= 780*4096) {
            phase = UpperBlueCrest;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] upper-blue-crest tick=%llu x=%.1f\n",
                         static_cast<unsigned long long>(tick), x);
        }
    }
    if (phase == UpperBlueCrest && std::getenv("SM64DS_PC_TEST_FIRESEA_SILVER_DIRECT")) {
        phase = SilverDirectLaunch;
    }
    if (phase == SilverDirectLaunch) {
        heading = std::atan2(-1580 - x, 300 - z);
        steer = 32767;
        if (!std::strcmp(state, "St_LongJump_Main")) {
            phase = SilverDirectAir;
            std::fprintf(stderr, "[native Fire Sea route] silver-direct-jump tick=%llu\n",
                         static_cast<unsigned long long>(tick));
        } else if (x < -550) {
            buttons = !std::strcmp(state, "St_Crouch_Main") ? 0x102 : 0x100;
        }
    }
    if (phase == SilverDirectAir || phase == SilverDirectBrake) {
        if (hit && !owner && x < -1300 && x > -2100 &&
            std::abs(p->mPosY - 735*4096) < 4*4096) {
            phase = SilverDirectLand;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] silver-direct-land tick=%llu\n",
                         static_cast<unsigned long long>(tick));
        } else {
            const double speed = p->mHorzSpeed / 4096.0;
            if (phase == SilverDirectAir && x - speed*speed/3.0 - speed <= -1550) phase = SilverDirectBrake;
            steer = 0;
            if (phase == SilverDirectBrake && speed > 1) {
                heading = (static_cast<int>(p->mPrevAngleY) + 0x8000)*6.283185307179586/65536.0;
                steer = 32767;
            } else if (phase == SilverDirectAir) {
                heading = std::atan2(-1580 - x, 300 - z);
                steer = 32767;
            }
        }
    }
    if (phase == SilverDirectLand && !std::strcmp(state, "St_Wait_Main")) phase = SilverWestDrop;
    if (phase == SilverWestDrop) {
        heading = std::atan2(-2670 - x, 300 - z);
        steer = x > -2570 ? 24000 : 0;
        if (hit && !owner && x < -2450 && x > -2850 &&
            p->mPosY > 335*4096 && p->mPosY < 395*4096) {
            phase = SilverWestHold;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] silver-west-land tick=%llu x=%.1f\n",
                         static_cast<unsigned long long>(tick), x);
        }
    }
    if (phase == UpperBlueCrest && std::getenv("SM64DS_PC_TEST_FIRESEA_YELLOW") &&
        !std::strcmp(state, "St_Wait_Main")) {
        phase = UpperYellowLine;
    }
    if (phase == UpperYellowLine) {
        heading = std::atan2(-580 - x, -335 - z);
        steer = 24000;
        if (z < -285) phase = UpperYellowSettle;
    }
    if (phase == UpperYellowSettle) {
        steer = 0;
        if (!std::strcmp(state, "St_Wait_Main")) {
            phase = UpperYellowClimb;
            std::fprintf(stderr, "[native Fire Sea route] upper-yellow-climb tick=%llu z=%.1f\n",
                         static_cast<unsigned long long>(tick), z);
        }
    }
    if (phase == UpperYellowClimb) {
        heading = std::atan2(-1630 - x, -355 - z);
        steer = x > -1530 ? 32767 : 18000;
        if (hit && !owner && x < -1560 && p->mPosY >= 1295*4096 &&
            !std::strcmp(state, "St_Walk_Main")) {
            phase = UpperYellowEvade;
            upper_bank_jump = tick;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] upper-yellow-landed tick=%llu x=%.1f\n",
                         static_cast<unsigned long long>(tick), x);
        }
    }
    if (phase == UpperYellowEvade) {
        heading = std::atan2(-1880 - x, -690 - z);
        steer = z > -610 ? 20000 : 0;
        if (tick >= upper_bank_jump + 14 && tick < upper_bank_jump + 44) buttons = 2;
        if (hit && !owner && z < -560 && tick >= upper_bank_jump + 54 &&
            std::abs(p->mPosY - 1300*4096) < 4*4096) {
            phase = UpperYellowHold;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] upper-bank-evaded tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == UpperYellowHold && std::getenv("SM64DS_PC_TEST_FIRESEA_SILVER_DROP") &&
        !std::strcmp(state, "St_Wait_Main")) {
        phase = UpperSilverInward;
    }
    if (phase == UpperSilverInward) {
        heading = std::atan2(-2020 - x, -540 - z);
        steer = 32767;
        if (z > -715) phase = UpperSilverDrop;
    }
    if (phase == UpperSilverDrop) {
        heading = std::atan2(-2200 - x, 270 - z);
        steer = z < 160 ? 28000 : 0;
        if (hit && !owner && std::abs(p->mPosY - 735*4096) < 4*4096 &&
            x > -2450 && x < -1350 && z > 65 && z < 600) {
            phase = UpperSilverHold;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] upper-silver-drop tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == SilverWestHold && std::getenv("SM64DS_PC_TEST_FIRESEA_SLIDE_CROSS") &&
        !std::strcmp(state, "St_Wait_Main")) {
        for (auto *lift = dActor_c::FindWithActorID(147, nullptr); lift;
             lift = dActor_c::FindWithActorID(147, lift)) {
            if (lift->mPosX == -3199*4096 && std::abs(lift->mPosZ - 300*4096) < 100*4096) {
                phase = SlideNearJump;
                slide_jump = tick;
                break;
            }
        }
    }
    if (phase == SlideNearJump || phase == SlideFarJump || phase == SlideBankJump) {
        const Phase flight = phase;
        const double target = flight == SlideNearJump ? -3200 : (flight == SlideFarJump ? -3790 : -4360);
        heading = std::atan2(target - x, 300 - z);
        steer = x > target + 95 ? 26000 : 0;
        buttons = tick < slide_jump + 28 ? 2 : 0;
        if (hit && owner && owner->actorID == 147 &&
            ((flight == SlideNearJump && owner->mPosX == -3199*4096) ||
             (flight == SlideFarJump && owner->mPosX == -3800*4096))) {
            phase = flight == SlideNearJump ? SlideNearRide : SlideFarRide;
            slide_board_z = p->mPosZ;
            steer = 0;
            buttons = 0;
            std::fprintf(stderr, "[native Fire Sea route] sliding-lift-board tick=%llu uid=%u x=%.1f\n",
                         static_cast<unsigned long long>(tick), owner->uniqueID, x);
        }
        if (flight == SlideBankJump && hit && !owner && x < -4180 &&
            std::abs(p->mPosY - 400*4096) < 4*4096) {
            phase = SlideBankHold;
            steer = 0;
            buttons = 0;
            std::fprintf(stderr, "[native Fire Sea route] sliding-lift-bank tick=%llu x=%.1f\n",
                         static_cast<unsigned long long>(tick), x);
        }
    }
    if ((phase == SlideNearRide || phase == SlideFarRide) && hit && owner && owner->actorID == 147 &&
        z > 180 && z < 420 && std::abs(p->mPosZ - slide_board_z) >= 100*4096 &&
        !std::strcmp(state, "St_Wait_Main")) {
        phase = phase == SlideNearRide ? SlideFarJump : SlideBankJump;
        slide_jump = tick + 1;
    }
    if (phase == SlideBankHold && std::getenv("SM64DS_PC_TEST_FIRESEA_SLIDE_BULLIES")) {
        phase = SlideBullyRun;
    }
    if (phase == SlideBullyRun || phase == SlideBullyJump || phase == SlideBullyWest) {
        heading = std::atan2(-5510 - x, 300 - z);
        steer = x > -5400 ? 32767 : 0;
        if (phase == SlideBullyRun && hit && x < -4650) {
            phase = SlideBullyJump;
            slide_bully_jump = tick;
            std::fprintf(stderr, "[native Fire Sea route] slide-bullies-jump tick=%llu\n",
                         static_cast<unsigned long long>(tick));
        }
        if (phase == SlideBullyJump) {
            buttons = tick < slide_bully_jump + 32 ? 2 : 0;
            if (tick > slide_bully_jump + 36 && hit && !owner && x < -4950) phase = SlideBullyWest;
        }
        if (phase == SlideBullyWest && hit && !owner && x < -5350 &&
            std::abs(p->mPosY - 400*4096) < 4*4096) {
            phase = SlideBullyHold;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] slide-bullies-west tick=%llu x=%.1f\n",
                         static_cast<unsigned long long>(tick), x);
        }
    }
    if (phase == SlideBullyHold && std::getenv("SM64DS_PC_TEST_FIRESEA_STRETCH_CLIMB")) {
        phase = StretchRampClimb;
    }
    if (phase == StretchRampClimb) {
        heading = std::atan2(-7050 - x, 305 - z);
        steer = x > -6860 ? 32767 : 16000;
        if (hit && owner && owner->actorID == 148 && x < -6930 && p->mPosY > 700*4096) {
            phase = StretchRampHold;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] stretch-first-landing tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == StretchRampHold && std::getenv("SM64DS_PC_TEST_FIRESEA_STRETCH_SECOND") &&
        !std::strcmp(state, "St_Wait_Main")) {
        phase = StretchSecondLine;
    }
    if (phase == StretchSecondLine) {
        heading = std::atan2(-7105 - x, -430 - z);
        steer = 24000;
        if (z < -285) phase = StretchSecondSettle;
    }
    if (phase == StretchSecondSettle) {
        steer = 0;
        if (!std::strcmp(state, "St_Wait_Main")) {
            phase = StretchSecondClimb;
            std::fprintf(stderr, "[native Fire Sea route] stretch-second-turn tick=%llu z=%.1f\n",
                         static_cast<unsigned long long>(tick), z);
        }
    }
    if (phase == StretchSecondClimb) {
        heading = std::atan2(-5540 - x, -430 - z);
        steer = x < -6070 ? 32767 : 16000;
        if (hit && owner && owner->actorID == 148 && x > -5960 && z < -100 &&
            p->mPosY > 1200*4096) {
            phase = StretchSecondHold;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] stretch-second-landing tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == StretchSecondHold && std::getenv("SM64DS_PC_TEST_FIRESEA_STRETCH_THIRD") &&
        !std::strcmp(state, "St_Wait_Main")) {
        phase = StretchThirdLine;
    }
    if (phase == StretchThirdLine) {
        heading = std::atan2(-5910 - x, 235 - z);
        steer = 24000;
        if (z > 85) phase = StretchThirdSettle;
    }
    if (phase == StretchThirdSettle) {
        steer = 0;
        if (!std::strcmp(state, "St_Wait_Main")) {
            phase = StretchThirdClimb;
            std::fprintf(stderr, "[native Fire Sea route] stretch-third-turn tick=%llu z=%.1f\n",
                         static_cast<unsigned long long>(tick), z);
        }
    }
    if (phase == StretchThirdClimb) {
        heading = std::atan2(-4170 - x, 235 - z);
        steer = x < -4460 ? 32767 : 16000;
        if (hit && owner && owner->actorID == 148 && x > -4350 && z > 0) {
            phase = StretchThirdHold;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] stretch-third-landing tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == StretchThirdHold && std::getenv("SM64DS_PC_TEST_FIRESEA_STRETCH_FOURTH") &&
        !std::strcmp(state, "St_Wait_Main")) {
        phase = StretchFourthLine;
    }
    if (phase == StretchFourthLine) {
        heading = std::atan2(-4240 - x, -440 - z);
        steer = 24000;
        if (z < -290) phase = StretchFourthSettle;
    }
    if (phase == StretchFourthSettle) {
        steer = 0;
        if (!std::strcmp(state, "St_Wait_Main")) {
            phase = StretchFourthClimb;
            std::fprintf(stderr, "[native Fire Sea route] stretch-fourth-turn tick=%llu z=%.1f\n",
                         static_cast<unsigned long long>(tick), z);
        }
    }
    if (phase == StretchFourthClimb) {
        heading = std::atan2(-5850 - x, -440 - z);
        steer = x > -5470 ? 32767 : 16000;
        if (hit && owner && owner->actorID == 148 && x < -5620 && z < -100) {
            phase = StretchFourthHold;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] stretch-fourth-landing tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == StretchFourthHold && std::getenv("SM64DS_PC_TEST_FIRESEA_STRETCH_SHELF") &&
        !std::strcmp(state, "St_Wait_Main")) {
        phase = StretchShelfLineX;
    }
    if (phase == StretchShelfLineX) {
        heading = std::atan2(-6010 - x, -442 - z);
        steer = x > -5920 ? 18000 : 0;
        if (x <= -5920 && !std::strcmp(state, "St_Wait_Main")) phase = StretchShelfLineZ;
    }
    if (phase == StretchShelfLineZ) {
        heading = std::atan2(-6010 - x, 300 - z);
        steer = 24000;
        if (z > 145) phase = StretchShelfWait;
    }
    if (phase == StretchShelfWait) {
        steer = 0;
        if (hit && owner && owner->actorID == 148 && p->mPosY >= 2730*4096 &&
            !std::strcmp(state, "St_Wait_Main")) {
            phase = StretchShelfWalk;
            std::fprintf(stderr, "[native Fire Sea route] stretch-shelf-depart tick=%llu y=%.1f\n",
                         static_cast<unsigned long long>(tick), p->mPosY/4096.0);
        }
    }
    if (phase == StretchShelfWalk) {
        heading = std::atan2(-6540 - x, 300 - z);
        steer = x > -6410 ? 23000 : 0;
        if (hit && !owner && x < -6280 && z > 51 && z < 551 &&
            std::abs(p->mPosY - 2700*4096) < 4*4096) {
            phase = StretchShelfHold;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] stretch-shelf-landed tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == StretchShelfHold && std::getenv("SM64DS_PC_TEST_FIRESEA_FIXED_UPPER") &&
        !std::strcmp(state, "St_Wait_Main")) phase = FixedRampLine;
    if (phase == FixedRampLine) {
        heading = std::atan2(-6940 - x, 295 - z);
        steer = x > -6890 ? (x > -6750 ? 22000 : 12500) : 0;
        if (x <= -6890 && hit && !owner && p->mHorzSpeed == 0) phase = FixedRampUp;
    }
    if (phase == FixedRampUp) {
        heading = std::atan2(-6940 - x, -790 - z);
        steer = 26000;
        if (z < -675) phase = FixedRampTurn;
    }
    if (phase == FixedRampTurn) {
        steer = 0;
        if (hit && !owner && std::abs(p->mPosY - 3000*4096) < 8*4096 &&
            !std::strcmp(state, "St_Wait_Main")) {
            phase = FixedUpperRun;
            std::fprintf(stderr, "[native Fire Sea route] fixed-upper-turn tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == FixedUpperRun) {
        heading = std::atan2(-5260 - x, -780 - z);
        steer = x < -5480 ? 32767 : 15000;
        if (hit && !owner && x > -5420 && std::abs(p->mPosY - 3600*4096) < 4*4096) {
            phase = FixedUpperHold;
            steer = 0;
            std::fprintf(stderr, "[native Fire Sea route] fixed-upper-land tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == FixedUpperHold && std::getenv("SM64DS_PC_TEST_FIRESEA_FIXED_BLOCK") &&
        !std::strcmp(state, "St_Wait_Main")) phase = FixedBlockLine;
    if (phase == FixedBlockLine) {
        heading = std::atan2(-5200 - x, 100 - z);
        steer = z < -170 ? 24000 : 13000;
        if (z > 45) phase = FixedBlockSettle;
    }
    if (phase == FixedBlockSettle) {
        steer = 0;
        if (hit && !owner && !std::strcmp(state, "St_Wait_Main") &&
            std::hypot(x + 5200, z - 100) < 90) {
            phase = FixedBlockJump;
            fixed_block_jump = tick;
            std::fprintf(stderr, "[native Fire Sea route] fixed-item-jump tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
    }
    if (phase == FixedBlockJump && tick < fixed_block_jump + 26) buttons = 2;
    if (phase == FixedUpperHold && std::getenv("SM64DS_PC_TEST_FIRESEA_UPPER_BRIDGE") &&
        !std::strcmp(state, "St_Wait_Main")) {
        for (auto *island = dActor_c::FindWithActorID(145, nullptr); island;
             island = dActor_c::FindWithActorID(145, island)) {
            // Wait away from the Bob-omb while the island nears its low point.
            // Lining up, running and jumping take most of its rising half-cycle.
            if (island->mPosX == -3150*4096 && island->mPosY <= 3325*4096 &&
                island->mPosY < island->mPrevPosY) {
                phase = UpperBridgeLine;
                break;
            }
        }
    }
    if (phase == UpperBridgeLine) {
        heading = std::atan2(-5250 - x, -75 - z);
        steer = z < -145 ? 23000 : 0;
        if (z >= -145 && !std::strcmp(state, "St_Wait_Main")) {
            phase = UpperBridgeRun;
            std::fprintf(stderr, "[native Fire Sea route] upper-bridge-depart tick=%llu z=%.1f\n",
                         static_cast<unsigned long long>(tick), z);
        }
    }
    if (phase == UpperBridgeRun || phase == UpperBridgeJump) {
        heading = std::atan2(-3460 - x, 93 - z);
        steer = x < -3560 ? 28000 : 0;
        if (phase == UpperBridgeRun && hit && !owner && x > -4240) {
            phase = UpperBridgeJump;
            upper_bridge_jump = tick;
        }
        if (phase == UpperBridgeJump) {
            buttons = tick < upper_bridge_jump + 26 ? 2 : 0;
            if (hit && owner && owner->actorID == 145 && owner->mPosX == -3150*4096) {
                phase = UpperBridgeHold;
                steer = 0;
                buttons = 0;
                std::fprintf(stderr, "[native Fire Sea route] upper-bridge-land tick=%llu x=%.1f uid=%u\n",
                             static_cast<unsigned long long>(tick), x, owner->uniqueID);
            }
        }
    }
    if (phase == UpperBridgeHold && std::getenv("SM64DS_PC_TEST_FIRESEA_UPPER_ISLAND") &&
        !std::strcmp(state, "St_Wait_Main")) {
        if (!std::getenv("SM64DS_PC_TEST_FIRESEA_ARENA_PIPE")) {
            phase = UpperIslandRun;
        } else {
            // With the player settled here, the replay reaches the first jet in
            // about 50 ticks and the ridge jet in about 235. Leaving at 37 keeps
            // both crossings in their retracted phase and passes behind the Amp.
            constexpr int bridge_departure_timer = 37;
            for (auto *actor = dActor_c::FindWithActorID(318, nullptr); actor;
                 actor = dActor_c::FindWithActorID(318, actor)) {
                if (actor->mPosX != -1350 * 4096) continue;
                const auto *jet = static_cast<const daObjFlamethrower_c *>(actor);
                if (jet->mState == 0 && jet->mTimer == bridge_departure_timer) {
                    phase = UpperIslandRun;
                    std::fprintf(stderr,
                        "[native Fire Sea route] upper-bridge-flame-depart tick=%llu timer=%d x=%.1f\n",
                        static_cast<unsigned long long>(tick), jet->mTimer, x);
                }
                break;
            }
        }
    }
    if (phase == UpperIslandRun || phase == UpperIslandJump) {
        heading = std::atan2(-1890 - x, 93 - z);
        steer = x < -2040 ? 28000 : 0;
        if (phase == UpperIslandRun && hit && owner && owner->actorID == 145 && x > -2730) {
            phase = UpperIslandJump;
            upper_island_jump = tick;
            std::fprintf(stderr, "[native Fire Sea route] upper-island-jump tick=%llu x=%.1f\n",
                         static_cast<unsigned long long>(tick), x);
        }
        if (phase == UpperIslandJump) {
            buttons = tick < upper_island_jump + 28 ? 2 : 0;
            if (hit && owner && owner->actorID == 145 && owner->mPosX == -1349*4096) {
                phase = UpperIslandHold;
                buttons = 0;
                steer = 0;
                std::fprintf(stderr, "[native Fire Sea route] upper-island-land tick=%llu x=%.1f uid=%u\n",
                             static_cast<unsigned long long>(tick), x, owner->uniqueID);
            }
        }
    }
    if (phase == UpperIslandHold && std::getenv("SM64DS_PC_TEST_FIRESEA_UPPER_DECK") &&
        !std::strcmp(state, "St_Wait_Main")) phase = UpperDeckRun;
    if (phase == UpperDeckRun || phase == UpperDeckCrouch || phase == UpperDeckRidgeJump ||
        phase == UpperDeckRidgeBrake || phase == UpperDeckRidgeRun ||
        phase == UpperDeckJump) {
        heading = std::atan2(-70 - x, 93 - z);
        steer = phase == UpperDeckJump && x > -200 ? 0 : 32767;
        if (phase == UpperDeckRun && hit && owner && owner->actorID == 145 && x > -1830)
            phase = UpperDeckCrouch;
        if (phase == UpperDeckCrouch) {
            if (!std::strcmp(state, "St_LongJump_Main")) {
                phase = UpperDeckRidgeJump;
                upper_deck_jump = tick;
                std::fprintf(stderr, "[native Fire Sea route] upper-deck-ridge-longjump tick=%llu x=%.1f\n",
                             static_cast<unsigned long long>(tick), x);
            } else {
                buttons = !std::strcmp(state, "St_Crouch_Main") ? 0x102 : 0x100;
            }
        }
        if (phase == UpperDeckRidgeJump || phase == UpperDeckRidgeBrake) {
            const double speed = p->mHorzSpeed / 4096.0;
            if (phase == UpperDeckRidgeJump && x + speed*speed/3.0 + speed >= -835)
                phase = UpperDeckRidgeBrake;
            if (phase == UpperDeckRidgeBrake) {
                heading = (static_cast<int>(p->mPrevAngleY) + 0x8000)*6.283185307179586/65536.0;
                steer = speed > 1 ? 32767 : 0;
            }
            if (tick > upper_deck_jump + 36 && hit && owner && owner->actorID == 145 && x > -1030) {
                phase = UpperDeckRidgeRun;
                std::fprintf(stderr, "[native Fire Sea route] upper-deck-ridge-land tick=%llu x=%.1f\n",
                             static_cast<unsigned long long>(tick), x);
            }
        }
        if (phase == UpperDeckRidgeRun && hit && owner && owner->actorID == 145 &&
            x > -720 && !std::strcmp(state, "St_Walk_Main")) {
            phase = UpperDeckJump;
            upper_deck_jump = tick;
            std::fprintf(stderr, "[native Fire Sea route] upper-deck-jump tick=%llu x=%.1f y=%.1f\n",
                         static_cast<unsigned long long>(tick), x, p->mPosY / 4096.0);
        }
        if (phase == UpperDeckJump) {
            buttons = tick < upper_deck_jump + 44 ? 2 : 0;
            if (hit && !owner && x > -300 && x < 300 &&
                std::abs(p->mPosY - 3700*4096) < 4*4096) {
                phase = UpperDeckHold;
                buttons = 0;
                steer = 0;
                std::fprintf(stderr, "[native Fire Sea route] upper-deck-land tick=%llu x=%.1f\n",
                             static_cast<unsigned long long>(tick), x);
            }
        }
    }
    if (phase == UpperDeckHold && std::getenv("SM64DS_PC_TEST_FIRESEA_UPPER_POLE") &&
        !std::strcmp(state, "St_Wait_Main")) phase = UpperPoleRun;
    if (phase == UpperPoleRun || phase == UpperPoleJump || phase == UpperPoleRejump) {
        heading = std::atan2(600 - x, 93 - z);
        steer = x < 565 ? 29000 : 0;
        if (phase == UpperPoleRun && hit && !owner && x > 220) {
            phase = UpperPoleJump;
            upper_pole_jump = tick;
            std::fprintf(stderr, "[native Fire Sea route] upper-pole-jump tick=%llu x=%.1f\n",
                         static_cast<unsigned long long>(tick), x);
        }
        if (phase == UpperPoleJump && tick >= upper_pole_jump + 36 &&
            hit && owner && owner->actorID == 142 && owner->mPosX == 600*4096 &&
            x > 465 && !std::strcmp(state, "St_Walk_Main")) {
            phase = UpperPoleRejump;
            upper_pole_jump = tick;
            std::fprintf(stderr, "[native Fire Sea route] upper-pole-net-hop tick=%llu x=%.1f\n",
                         static_cast<unsigned long long>(tick), x);
        }
        if ((phase == UpperPoleJump || phase == UpperPoleRejump) && tick < upper_pole_jump + 34)
            buttons = 2;
    }
    if ((phase == UpperPoleJump || phase == UpperPoleRejump || phase == UpperPoleClimb) &&
        !std::strcmp(state, "St_Climb_Main")) {
        dCc_c *attachment = nullptr;
        std::memcpy(&attachment, &p->unk_37c, sizeof(attachment));
        const auto *pole = attachment ? dActor_c::FindWithID(attachment->GetOwnerID()) : nullptr;
        if (pole && pole->actorID == 142 && pole->mPosX == 600*4096) {
            if (phase != UpperPoleClimb) {
                phase = UpperPoleClimb;
                std::fprintf(stderr, "[native Fire Sea route] upper-pole-grab tick=%llu uid=%u offset=%d\n",
                             static_cast<unsigned long long>(tick), pole->uniqueID, p->mAttachOffsetY);
            }
            if (p->mAttachOffsetY < 525*4096) {
                ntr::input_test_controls(true, 0, 0, 32767);
                return true;
            }
            phase = UpperPoleHold;
            std::fprintf(stderr, "[native Fire Sea route] upper-pole-climbed tick=%llu offset=%d\n",
                         static_cast<unsigned long long>(tick), p->mAttachOffsetY);
        }
    }
    if (phase == UpperPoleHold && std::getenv("SM64DS_PC_TEST_FIRESEA_UPPER_POLE_EXIT"))
        phase = UpperPoleTip;
    if (phase == UpperPoleTip || phase == UpperPoleTipRelease) {
        if (!std::strcmp(state, "St_Headstand_Main")) {
            phase = UpperPoleHeadstand;
            std::fprintf(stderr, "[native Fire Sea route] upper-pole-headstand tick=%llu\n",
                         static_cast<unsigned long long>(tick));
        } else if (!std::strcmp(state, "St_Climb_Main")) {
            if (phase == UpperPoleTip && p->mAttachOffsetY >= 600*4096) {
                phase = UpperPoleTipRelease;
                upper_tip_release = tick;
            }
            const bool climb = phase == UpperPoleTip || tick >= upper_tip_release + 6;
            ntr::input_test_controls(true, 0, 0, climb ? 32767 : 0);
            return true;
        }
    }
    if (phase == UpperPoleHeadstand && p->mStateStep == 3) {
        const auto turn = static_cast<int16_t>(0x4000 - p->mAngleY);
        if (std::abs(turn) > 600) {
            // Horizontal input accelerates the original handstand turn.
            // Reduce input near the target to limit its angular speed.
            ntr::input_test_controls(true, 0, static_cast<int16_t>(std::clamp(turn*18, -32767, 32767)), 0);
            return true;
        }
        if (p->mPosY < 4280*4096) {
            ntr::input_test_controls(true, 0, 0, 0);
            return true;
        }
        phase = UpperPoleExit;
        upper_pole_exit = tick;
        std::fprintf(stderr, "[native Fire Sea route] upper-pole-exit tick=%llu yaw=%d\n",
                     static_cast<unsigned long long>(tick), p->mAngleY);
    }
    if (phase == UpperPoleExit || phase == UpperPoleExitBrake) {
        if (hit && !owner && !p->mIsAirborne && !std::strcmp(state, "St_Wait_Main") &&
            x > 900 && x < 1500 && z > -207 && z < 393 &&
            std::abs(p->mPosY - 4300*4096) < 4*4096) {
            phase = UpperPoleShelf;
            upper_shelf_tick = tick;
            std::fprintf(stderr, "[native Fire Sea route] upper-pole-shelf tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        } else {
            buttons = tick < upper_pole_exit + 32 ? 2 : 0;
            if (!std::strcmp(state, "St_LedgeHang_Main")) {
                heading = p->mAngleY*6.283185307179586/65536.0;
                steer = 32767;
            } else if (std::strcmp(state, "St_Headstand_Main") && std::strcmp(state, "St_LedgeGrab_Main")) {
                const double speed = p->mHorzSpeed / 4096.0;
                if (phase == UpperPoleExit && x > 900 && x + speed*speed/3.0 + speed > 1250)
                    phase = UpperPoleExitBrake;
                if (phase == UpperPoleExitBrake && speed > 1) {
                    heading = (static_cast<int>(p->mPrevAngleY) + 0x8000)*6.283185307179586/65536.0;
                    steer = 32767;
                } else if (phase == UpperPoleExit) {
                    heading = std::atan2(1180 - x, 93 - z);
                    steer = 32767;
                }
            }
        }
    }
    if (phase == UpperPoleShelf && x < 1270) {
        // Walk inward after the native ledge climb restores normal control.
        heading = std::atan2(1310 - x, 93 - z);
        steer = 18000;
    }
    if (phase == UpperPoleShelf && std::getenv("SM64DS_PC_TEST_FIRESEA_SECOND_UPPER_POLE") &&
        tick > upper_shelf_tick + 150) {
        const dActor_c *pole = nullptr;
        for (auto *a = dActor_c::FindWithActorID(142, nullptr); a; a = dActor_c::FindWithActorID(142, a)) {
            if (a->mPosX == 1800*4096 && a->mPosZ == 93*4096) {
                pole = a;
                break;
            }
        }
        if (pole && !second_pole_uid) {
            if (!std::strcmp(state, "St_Climb_Main")) {
                dCc_c *attachment = nullptr;
                std::memcpy(&attachment, &p->unk_37c, sizeof(attachment));
                if (attachment && attachment->GetOwnerID() == pole->uniqueID) {
                    second_pole_uid = pole->uniqueID;
                    second_pole_grab = tick;
                    std::fprintf(stderr, "[native Fire Sea route] second-upper-pole-grab tick=%llu uid=%u offset=%d\n",
                                 static_cast<unsigned long long>(tick), second_pole_uid, p->mAttachOffsetY);
                }
            } else if (!second_pole_jump) {
                heading = std::atan2(1590 - x, 93 - z);
                steer = x < 1560 ? 18000 : 0;
                if (hit && !owner && x >= 1560 && !std::strcmp(state, "St_Wait_Main") &&
                    pole->mPosY >= 3690*4096) {
                    second_pole_jump = tick;
                    std::fprintf(stderr, "[native Fire Sea route] second-upper-pole-jump tick=%llu pole_y=%.1f x=%.1f\n",
                                 static_cast<unsigned long long>(tick), pole->mPosY/4096.0, x);
                }
            }
            if (second_pole_jump && !second_pole_uid) {
                heading = std::atan2(1800 - x, 93 - z);
                steer = x < 1770 ? 22000 : 0;
                buttons = tick < second_pole_jump + 18 ? 2 : 0;
            }
        }
    }
    if (second_pole_uid && tick > second_pole_grab + 120 &&
        std::getenv("SM64DS_PC_TEST_FIRESEA_SECOND_UPPER_POLE_EXIT") && !second_settled) {
        const bool underpass = std::getenv("SM64DS_PC_TEST_FIRESEA_POLE_UNDERPASS") != nullptr;
        if (!second_exit && !std::strcmp(state, "St_Climb_Main")) {
            if (!second_tip_release && p->mAttachOffsetY >= 600*4096)
                second_tip_release = tick;
            const bool climb = !second_tip_release || tick >= second_tip_release + 6;
            ntr::input_test_controls(true, 0, 0, climb ? 32767 : 0);
            return true;
        }
        if (!second_exit && !std::strcmp(state, "St_Headstand_Main") && p->mStateStep == 3) {
            const auto turn = static_cast<int16_t>(0x4000 - p->mAngleY);
            const bool at_height = underpass ? p->mPosY <= 3820*4096 : p->mPosY >= 4310*4096;
            if (std::abs(turn) > 600 || !at_height) {
                const int stick = std::abs(turn) > 600 ? std::clamp(turn*18, -32767, 32767) : 0;
                ntr::input_test_controls(true, 0, static_cast<int16_t>(stick), 0);
                return true;
            }
            second_exit = tick;
            std::fprintf(stderr, "[native Fire Sea route] second-pole-exit tick=%llu yaw=%d y=%.1f\n",
                         static_cast<unsigned long long>(tick), p->mAngleY, p->mPosY/4096.0);
        }
        if (second_exit) {
            const bool on_rim = x > 1910 && x < 2100 && std::abs(p->mPosY - 4300*4096) < 4*4096;
            const bool in_tunnel = x > 2200 && x < 2650 && std::abs(p->mPosY - 3700*4096) < 4*4096;
            if (hit && !owner && !p->mIsAirborne && (underpass ? in_tunnel : on_rim)) {
                second_settled = true;
                if (underpass)
                    underpass_tick = tick;
                std::fprintf(stderr, "[native Fire Sea route] %s tick=%llu x=%.1f z=%.1f\n",
                             underpass ? "second-pole-underpass" : "second-pole-east-rim",
                             static_cast<unsigned long long>(tick), x, z);
            } else {
                buttons = tick < second_exit + (underpass ? 6 : 20) ? 2 : 0;
                if (std::strcmp(state, "St_Headstand_Main")) {
                    const double speed = p->mHorzSpeed/4096.0;
                    if (!underpass && x > 1915 && x + speed*speed/3.0 + speed > 2010)
                        second_brake = true;
                    if (second_brake && speed > 1) {
                        heading = (static_cast<int>(p->mPrevAngleY) + 0x8000)*6.283185307179586/65536.0;
                        steer = 32767;
                    } else if (!second_brake) {
                        heading = std::atan2((underpass ? 2400 : 2000) - x, 93 - z);
                        steer = 22000;
                    }
                }
            }
        }
    }
    if (underpass_tick && tick > underpass_tick + 120 && !third_pole_held &&
        std::getenv("SM64DS_PC_TEST_FIRESEA_THIRD_UPPER_POLE")) {
        const dActor_c *pole = nullptr;
        for (auto *a = dActor_c::FindWithActorID(142, nullptr); a; a = dActor_c::FindWithActorID(142, a)) {
            if (a->mPosX == 3000*4096 && a->mPosZ == 93*4096) {
                pole = a;
                break;
            }
        }
        if (pole && !std::strcmp(state, "St_Climb_Main")) {
            dCc_c *attachment = nullptr;
            std::memcpy(&attachment, &p->unk_37c, sizeof(attachment));
            if (attachment && attachment->GetOwnerID() == pole->uniqueID) {
                third_pole_held = true;
                third_pole_grab = tick;
                std::fprintf(stderr, "[native Fire Sea route] third-upper-pole-grab tick=%llu uid=%u offset=%d\n",
                             static_cast<unsigned long long>(tick), pole->uniqueID, p->mAttachOffsetY);
            }
        }
        if (pole && !third_pole_held) {
            if (!third_pole_run && pole->mPosY >= 3580*4096 && pole->mPosY > pole->mPrevPosY)
                third_pole_run = true;
            if (third_pole_run) {
                heading = std::atan2(3000 - x, 93 - z);
                steer = x < 2960 ? 29000 : 0;
                if (!third_pole_jump && x > 2570 && hit && !owner &&
                    !std::strcmp(state, "St_Walk_Main")) {
                    third_pole_jump = tick;
                    std::fprintf(stderr, "[native Fire Sea route] third-upper-pole-jump tick=%llu x=%.1f pole_y=%.1f\n",
                                 static_cast<unsigned long long>(tick), x, pole->mPosY/4096.0);
                }
                if (third_pole_jump && !third_pole_hop && tick > third_pole_jump + 36 &&
                    hit && owner == pole && x > 2850 && !std::strcmp(state, "St_Walk_Main")) {
                    third_pole_hop = true;
                    third_pole_jump = tick;
                }
                if (third_pole_jump && tick < third_pole_jump + 20)
                    buttons = 2;
            }
        }
    }
    if (third_pole_grab && tick > third_pole_grab + 120 && !third_shelf_tick &&
        std::getenv("SM64DS_PC_TEST_FIRESEA_THIRD_UPPER_POLE_EXIT")) {
        if (!third_exit && !std::strcmp(state, "St_Climb_Main")) {
            if (!third_tip_release && p->mAttachOffsetY >= 600*4096)
                third_tip_release = tick;
            const bool climb = !third_tip_release || tick >= third_tip_release + 6;
            ntr::input_test_controls(true, 0, 0, climb ? 32767 : 0);
            return true;
        }
        if (!third_exit && !std::strcmp(state, "St_Headstand_Main") && p->mStateStep == 3) {
            const auto turn = static_cast<int16_t>(0x4000 - p->mAngleY);
            if (std::abs(turn) > 600 || p->mPosY < 4310*4096) {
                const int stick = std::abs(turn) > 600 ? std::clamp(turn*18, -32767, 32767) : 0;
                ntr::input_test_controls(true, 0, static_cast<int16_t>(stick), 0);
                return true;
            }
            third_exit = tick;
            std::fprintf(stderr, "[native Fire Sea route] third-pole-exit tick=%llu yaw=%d y=%.1f\n",
                         static_cast<unsigned long long>(tick), p->mAngleY, p->mPosY/4096.0);
        }
        if (third_exit) {
            if (hit && !owner && !p->mIsAirborne && x > 3330 && x < 3850 &&
                std::abs(p->mPosY - 4300*4096) < 4*4096) {
                third_shelf_tick = tick;
                std::fprintf(stderr, "[native Fire Sea route] third-pole-shelf tick=%llu x=%.1f z=%.1f\n",
                             static_cast<unsigned long long>(tick), x, z);
            } else {
                buttons = tick < third_exit + 20 ? 2 : 0;
                if (std::strcmp(state, "St_Headstand_Main")) {
                    const double speed = p->mHorzSpeed/4096.0;
                    if (x > 3340 && x + speed*speed/3.0 + speed > 3600)
                        third_brake = true;
                    if (third_brake && speed > 1) {
                        heading = (static_cast<int>(p->mPrevAngleY) + 0x8000)*6.283185307179586/65536.0;
                        steer = 32767;
                    } else if (!third_brake) {
                        heading = std::atan2(3580 - x, 93 - z);
                        steer = 22000;
                    }
                }
            }
        }
    }
    if (third_shelf_tick && tick > third_shelf_tick + 120 &&
        std::getenv("SM64DS_PC_TEST_FIRESEA_FALLING_BRIDGE")) {
        static uint64_t bridge_arrived = 0;
        if (!bridge_arrived && hit && !owner && !p->mIsAirborne && x > 5460 && x < 5825 &&
            std::abs(p->mPosY - 4300*4096) < 4*4096) {
            bridge_arrived = tick;
            std::fprintf(stderr, "[native Fire Sea route] falling-bridge-arrived tick=%llu x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
        if (!bridge_arrived && x < 5520) {
            heading = std::atan2(5600 - x, 93 - z);
            steer = 29000;
        }
        if (bridge_arrived && tick > bridge_arrived + 150 &&
            std::getenv("SM64DS_PC_TEST_FIRESEA_ARENA_PIPE") &&
            !p->mIsNoControl && !p->mIsControlDisabled && x < 6575) {
            // Walk down the inside of the basin toward the horizontal exit.
            heading = std::atan2(6600 - x, 115 - z);
            steer = 18000;
        }
    }
    const double angle = heading - GetAngleToCamera(0)*6.283185307179586/65536.0;
    ntr::input_test_controls(true, buttons, static_cast<int16_t>(std::sin(angle)*steer),
                            static_cast<int16_t>(-std::cos(angle)*steer));
    return true;
}

static bool replay_dark_world_island_hold() {
    if(!std::getenv("SM64DS_PC_AUTOMATION_ONLY") ||
       !std::getenv("SM64DS_PC_TEST_DIAMOND_RIDE") || data_0209f2f8!=35)return false;
    if(replay_dark_world_extending_cross_settled &&
       std::getenv("SM64DS_PC_TEST_LAVA_BRIDGE_LIFECYCLE")) {
        const char *course=std::getenv("SM64DS_PC_TEST_LAVA_COURSE_LEVEL");
        if(course && !std::strcmp(course,"35"))return false;
    }
    auto *p=static_cast<Player *>(data_0209f394[0]);
    if(!p || p->aliveState!=1)return false;
    if (replay_wheel_main_route_ready) {
        if (const char *route = std::getenv("SM64DS_PC_TEST_WHEEL_MAIN_ROUTE")) {
            if (!replay_course_route(route)) {
                static bool logged = false;
                if (!logged) {
                    logged = true;
                    std::fprintf(stderr, "[native wheel ride] main-rise-complete tick=%llu pos=%d,%d,%d\n",
                        static_cast<unsigned long long>(ntr::rt_frame()), p->mPosX, p->mPosY, p->mPosZ);
                }
                if (!replay_dark_world_extending_cross(p)) ntr::input_test_controls(true, 0, 0, 0);
            }
            return true;
        }
    }
    static unsigned boarded=0;
    static uint64_t launch=0;
    static uint64_t boarded_at=0,dismount_at=0;
    static bool landed=false;
    const auto *hit=p->mMeshClsn.IsOnGround() && !p->mIsAirborne?
        static_cast<dBgPi *>(p->mMeshClsn.GetFloorResult()):nullptr;
    const auto *owner=hit && hit->colliderIdx<24?hit->owner:nullptr;
    if(!boarded && owner && owner->actorID==135) {
        boarded=owner->uniqueID;
        boarded_at=ntr::rt_frame();
        std::fprintf(stderr,"[native diamond ride] boarded tick=%llu uid=%u pos=%d,%d,%d\n",
            static_cast<unsigned long long>(ntr::rt_frame()),boarded,p->mPosX,p->mPosY,p->mPosZ);
    }
    if(!boarded) {
        if(!replay_course_route_complete)return false;
        const auto tick=ntr::rt_frame();
        if(!launch && !std::strcmp(pc_player_state_name(p),"St_Wait_Main") && !p->mHorzSpeed) {
            for(auto *a=dActor_c::FindWithActorID(135,nullptr);a;a=dActor_c::FindWithActorID(135,a)) {
                if(a->mPosY < -3000*4096 && a->mPosX < -1850*4096 &&
                   a->mPosZ >= 3480*4096 && a->mPosZ <= 3600*4096 && a->mPrevAngleY==0) {
                    launch=tick;
                    std::fprintf(stderr,"[native diamond ride] jump tick=%llu target=%u pos=%d,%d,%d\n",
                        static_cast<unsigned long long>(tick),a->uniqueID,a->mPosX,a->mPosY,a->mPosZ);
                    break;
                }
            }
        }
        if(launch && tick-launch<120) {
            const double dx=-1920*4096.0-p->mPosX,dz=3800*4096.0-p->mPosZ;
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int magnitude=std::hypot(dx,dz)>60*4096.0?22000:0;
            ntr::input_test_controls(true,tick-launch<8?2:0,
                static_cast<int16_t>(std::sin(angle)*magnitude),
                static_cast<int16_t>(-std::cos(angle)*magnitude));
        } else ntr::input_test_controls(true,0,0,0);
        return true;
    }
    if(std::getenv("SM64DS_PC_TEST_DIAMOND_DISMOUNT") && ntr::rt_frame()>boarded_at+480 && !landed) {
        const auto tick=ntr::rt_frame();
        auto *island=dActor_c::FindWithID(boarded);
        if(dismount_at && hit && !owner && p->mPosX>-1050*4096 && !p->mIsAirborne) {
            landed=true;
            std::fprintf(stderr,"[native diamond ride] far-bank-landed tick=%llu pos=%d,%d,%d\n",
                static_cast<unsigned long long>(tick),p->mPosX,p->mPosY,p->mPosZ);
        } else if(!dismount_at && island && owner && owner->actorID==135) {
            const double dx=double(island->mPosX)-p->mPosX;
            if(std::abs(dx)>25*4096.0) {
                const double angle=std::atan2(dx,0.0)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                ntr::input_test_controls(true,0,static_cast<int16_t>(std::sin(angle)*9000),
                    static_cast<int16_t>(-std::cos(angle)*9000));return true;
            }
            if(!p->mHorzSpeed && !std::strcmp(pc_player_state_name(p),"St_Wait_Main") &&
               island->mPosX>-1400*4096 && island->mPrevAngleY==-32768 &&
               p->mPosZ>3600*4096 && p->mPosZ<3950*4096) {
                dismount_at=tick;
                std::fprintf(stderr,"[native diamond ride] dismount-jump tick=%llu pos=%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),p->mPosX,p->mPosY,p->mPosZ);
            }
        }
        if(dismount_at && !landed && tick-dismount_at<120) {
            const double dx=-800*4096.0-p->mPosX,dz=3800*4096.0-p->mPosZ;
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int magnitude=std::hypot(dx,dz)>60*4096.0?22000:0;
            ntr::input_test_controls(true,tick-dismount_at<12?2:0,
                static_cast<int16_t>(std::sin(angle)*magnitude),static_cast<int16_t>(-std::cos(angle)*magnitude));return true;
        }
    }
    if(landed && !p->mHorzSpeed && !std::strcmp(pc_player_state_name(p),"St_Wait_Main")) {
        if(const char *route=std::getenv("SM64DS_PC_TEST_DIAMOND_CONTINUE_ROUTE")) {
            static bool continued=false;
            if(!continued) {
                continued=true;replay_course_route_waypoint=0;replay_course_route_complete=false;
                std::fprintf(stderr,"[native diamond ride] continue-route tick=%llu\n",static_cast<unsigned long long>(ntr::rt_frame()));
            }
        }
    }
    if(landed) {
        if(const char *route=std::getenv("SM64DS_PC_TEST_DIAMOND_CONTINUE_ROUTE")) {
            // The QA route starts only after a confirmed, settled static landing.
            static bool began=false;
            if(!began && !p->mHorzSpeed && !std::strcmp(pc_player_state_name(p),"St_Wait_Main"))began=true;
            if (began) {
                if (!replay_course_route(route)) {
                    if (std::getenv("SM64DS_PC_TEST_DIAMOND_WHEEL_BOARD"))
                        replay_dark_world_wheel_board(p);
                    else ntr::input_test_controls(true, 0, 0, 0);
                }
                return true;
            }
        }
    }
    ntr::input_test_controls(true,0,0,0);return true;
}
static bool replay_bowser_tail_controls() {
    const char *enabled=std::getenv("SM64DS_PC_TEST_BOWSER_TAIL");
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    const bool firesea_combat = data_0209f2f8 == 38 && std::getenv("SM64DS_PC_TEST_FIRESEA_BOWSER_THROW");
    const bool sky_combat = data_0209f2f8 == 40 && std::getenv("SM64DS_PC_TEST_BOWSER_THROW");
    const bool firesea_key = firesea_combat && std::getenv("SM64DS_PC_TEST_FIRESEA_BOWSER_KEY");
    if (firesea_key && data_0209f20c)
        return false; // The original clear screen has its own confirm replay.
    if (data_0209f2f8 == 38 && automation && !std::strcmp(automation, "1") &&
        std::getenv("SM64DS_PC_TEST_FIRESEA_BOWSER_TILT")) {
        const auto tick = ntr::rt_frame();
        const auto *bowser = static_cast<const daKpa_c *>(dActor_c::FindWithActorID(279, nullptr));
        const auto *floor = dActor_c::FindWithActorID(166, nullptr);
        static bool tilt_seen = false, tilt_finished = false;
        if (bowser && floor) {
            tilt_seen |= bowser->mState == 19;
            tilt_finished |= tilt_seen && bowser->mState != 19 && !floor->mAngleX && !floor->mAngleZ;
        }
        if (bowser && floor && tick % 5 == 0) {
            std::fprintf(stderr, "[Fire Sea Bowser] tick=%llu state=%u step=%u y=%d vy=%d floor=%u x_angle=%d z_angle=%d message=%u timer=%u\n",
                         static_cast<unsigned long long>(tick), unsigned(bowser->mState), unsigned(bowser->mStep),
                         bowser->mPosY, bowser->mVertSpeed, floor->uniqueID, floor->mAngleX, floor->mAngleZ,
                         unsigned(data_0209d660), unsigned(bowser->mTimer));
        }
        if (!firesea_combat || !tilt_finished) {
            ntr::input_test_controls(true, data_0209d660 && tick % 45 < 3 ? 1 : 0, 0, 0);
            return true;
        }
    }
    if(!enabled || std::strcmp(enabled,"1") || !automation || std::strcmp(automation,"1") ||
       (data_0209f2f8!=36 && !firesea_combat && !sky_combat) || ntr::rt_frame()<1700)return false;
    auto *p=static_cast<Player *>(data_0209f394[0]);
    auto *b=static_cast<daKpa_c *>(dActor_c::FindWithActorID(279,nullptr));
    auto *a=b?dActor_c::FindWithID(b->mTailUniqueID):nullptr;
    if(!p || !b || !a || a->actorID!=278)return false;
    auto *tail=static_cast<daKpaTail_c *>(a);
    const auto tick=ntr::rt_frame();
    uint16_t buttons=0;int16_t sx=0,sy=0;
    static uint64_t heldSince=0,releasedAt=0;
    if(sky_combat) {
        static uint64_t footing_started=0;
        static bool footing_checked=false;
        if(tick%30==0) {
            std::fprintf(stderr,"[native Sky Bowser] tick=%llu state=%d health=%d tail=%d x=%d z=%d\n",
                tick,int(b->mState),int(b->mHealth),int(tail->mState),int(p->mPosX),int(p->mPosZ));
        }
        if(b->mHealth==1 && tick%30==0) {
            std::fprintf(stderr,"[native Sky Bowser final phase] tick=%llu boss=%d,%d,%d tail=%d,%d,%d\n",
                tick,b->mPosX,b->mPosY,b->mPosZ,tail->mPosX,tail->mPosY,tail->mPosZ);
        }
        if(!footing_checked && !data_0209d660 && !p->mIsNoControl && !p->mIsControlDisabled) {
            if(!footing_started)footing_started=tick;
            const bool grounded=p->mMeshClsn.IsOnGround() && !p->mIsAirborne;
            const auto *floor=grounded ? static_cast<const dBgPi *>(p->mMeshClsn.GetFloorResult()) : nullptr;
            if(floor && floor->owner && floor->owner->actorID==167) {
                footing_checked=true;
                std::fprintf(stderr,"[native Sky Bowser] wedge contact tick=%llu uid=%u x=%d z=%d\n",
                    tick,unsigned(floor->owner->uniqueID),int(p->mPosX),int(p->mPosZ));
            } else if(tick-footing_started<480) {
                const double angle=std::atan2(2570.0*4096.0-p->mPosX,-double(p->mPosZ))
                    -GetAngleToCamera(0)*6.283185307179586/65536.0;
                ntr::input_test_controls(true,0,static_cast<int16_t>(std::sin(angle)*32767),
                    static_cast<int16_t>(-std::cos(angle)*32767));
                return true;
            } else footing_checked=true;
        }
        // Wait for the hurt hop, then approach again. After the second hit,
        // state 3 begins the final phase on the shrinking floor.
        const bool next_approach = b->mHealth==2 && b->mState!=1 && b->mState!=12;
        const bool final_approach = b->mHealth==1 && b->mState==3;
        if(releasedAt && (next_approach || final_approach) &&
           !data_0209d660 && !p->mIsNoControl && !p->mIsControlDisabled) {
            releasedAt=0;
            heldSince=0;
            std::fprintf(stderr,"[native Sky Bowser] %s approach tick=%llu state=%d\n",
                final_approach ? "third" : "second",tick,int(b->mState));
        }
    }
    if(releasedAt) {
        buttons=tick<releasedAt+3?1:0;
        const auto *last_star=sky_combat && b->mHealth==0 ?
            static_cast<const daObjKey_c *>(dActor_c::FindWithActorID(283,nullptr)) : nullptr;
        if(data_0209d660)buttons=tick%45<3?1:0;
        else if(last_star && last_star->mStep==3 && !p->mIsNoControl && !p->mIsControlDisabled) {
            static uint64_t star_jump=0;
            const double dx=double(last_star->mPosX)-p->mPosX;
            const double dz=double(last_star->mPosZ)-p->mPosZ;
            const double distance=std::hypot(dx,dz);
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            if(!star_jump && distance<60*4096.0 && p->mMeshClsn.IsOnGround() && !p->mIsAirborne) {
                star_jump=tick;
                std::fprintf(stderr,"[native Sky last star] jump tick=%llu uid=%u\n",tick,last_star->uniqueID);
            }
            if(star_jump && tick-star_jump<32)buttons=2;
            const int stick=distance>35*4096.0 ? 12500 : 0;
            sx=static_cast<int16_t>(std::sin(angle)*stick);
            sy=static_cast<int16_t>(-std::cos(angle)*stick);
        }
        else if(sky_combat && b->mHealth==0 && b->mState==4 && b->mStep==2 &&
                !p->mIsNoControl && !p->mIsControlDisabled) {
            const double dx=double(b->mPosX)-p->mPosX;
            const double dz=double(b->mPosZ)-p->mPosZ;
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            const int stick=std::hypot(dx,dz)>160*4096.0 ? 14500 : 0;
            sx=static_cast<int16_t>(std::sin(angle)*stick);
            sy=static_cast<int16_t>(-std::cos(angle)*stick);
        }
        else if(sky_combat && b->mHealth>0 && b->mHealth<3 && !p->mIsNoControl && !p->mIsControlDisabled &&
                std::hypot(double(p->mPosX),double(p->mPosZ))>170*4096.0) {
            const double angle=std::atan2(-double(p->mPosX),-double(p->mPosZ))
                -GetAngleToCamera(0)*6.283185307179586/65536.0;
            sx=static_cast<int16_t>(std::sin(angle)*22000);
            sy=static_cast<int16_t>(-std::cos(angle)*22000);
        }
        else if(!sky_combat && (!firesea_combat || firesea_key) && b->mState==4 && !p->mIsNoControl && !p->mIsControlDisabled) {
            auto *key=dActor_c::FindWithActorID(282,nullptr);
            const double gx=key?key->mPosX:b->mPosX,gz=key?key->mPosZ:b->mPosZ;
            const double dx=gx-p->mPosX,dz=gz-p->mPosZ;
            if(std::hypot(dx,dz)>(key?25:220)*4096.0) {
                const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                sx=static_cast<int16_t>(std::sin(angle)*18000);sy=static_cast<int16_t>(-std::cos(angle)*18000);
            }
        }
        ntr::input_test_controls(true,buttons,sx,sy);
        return true;
    }
    if(data_0209d660)buttons=tick%45<3?1:0;
    else if(!p->mIsNoControl && !p->mIsControlDisabled) {
        const double px=p->mPosX/4096.0,pz=p->mPosZ/4096.0;
        const double bx=b->mPosX/4096.0,bz=b->mPosZ/4096.0;
        const double tx=tail->mPosX/4096.0,tz=tail->mPosZ/4096.0;
        const double distance=std::hypot(tx-px,tz-pz);
        double gx=tx,gz=tz;
        const double pa=std::atan2(px-bx,pz-bz),ta=std::atan2(tx-bx,tz-bz);
        const double delta=std::remainder(ta-pa,6.283185307179586);
        const bool orbit=std::abs(delta)>0.45;
        if(orbit) {
            const double step=(delta < -0.55 ? -0.55 : delta > 0.55 ? 0.55 : delta);
            gx=bx+std::sin(pa+step)*500;gz=bz+std::cos(pa+step)*500;
        }
        if(sky_combat && b->mHealth==1) {
            const double radius=std::hypot(gx,gz);
            if(radius>1100) {
                gx*=1100/radius;
                gz*=1100/radius;
            }
        }
        if(tail->mState==2) {
            // Keep turning through the normal stick path; holding is accepted
            // only from the original tail callback and its recorded Player.
            const bool final_throw=sky_combat && b->mHealth==1;
            const double swing=tick*(final_throw ? 0.48 : 0.055);
            sx=static_cast<int16_t>(std::sin(swing)*32767);
            sy=static_cast<int16_t>(-std::cos(swing)*32767);
            if(!heldSince)heldSince=tick;
            if(std::getenv("SM64DS_PC_TEST_BOWSER_THROW") && tick>heldSince+(final_throw ? 30 : 180) &&
               p->mStateStep==1 && std::abs(int(p->mAngleYSpeed))>=(final_throw ? 0xfe0 : 0xf00)) {
                // Select an armed, naturally spawned mine. Fire Sea's replay
                // observes the current Bowser heading before the release edge.
                daKirai_c *nearest=nullptr; double best=1e100;
                for(auto *actor=dActor_c::FindWithActorID(284,nullptr);actor;actor=dActor_c::FindWithActorID(284,actor)) {
                    auto *candidate=static_cast<daKirai_c *>(actor);
                    // The southwest mine lies next to the final falling wedge.
                    if(final_throw && (actor->mPosX>=0 || actor->mPosZ>=0))continue;
                    const double distance=std::hypot(double(actor->mPosX)-p->mPosX,double(actor->mPosZ)-p->mPosZ);
                    if(actor->aliveState==1 && candidate->mStateIndex==0 && distance<best){best=distance;nearest=candidate;}
                }
                if(auto *mine=nearest) {
                    const auto desired=static_cast<int16_t>(std::lround(std::atan2(double(mine->mPosX)-p->mPosX,double(mine->mPosZ)-p->mPosZ)*65536.0/6.283185307179586));
                    const int heading = (firesea_combat || sky_combat) ? b->mAngleY : p->mAngleY+p->mAngleYSpeed;
                    // Bias the final line through the late wedge beside the mine.
                    const auto error=static_cast<int16_t>(desired-heading-(final_throw ? 590 : 0));
                    if(std::abs(int(error))<(final_throw ? 500 : 800)) {
                        buttons=1;releasedAt=tick;
                        std::fprintf(stderr,"[native Bowser throw pilot] release tick=%llu mine=%u target=%d,%d,%d heading=%d speed=%d error=%d\n",
                            static_cast<unsigned long long>(tick),mine->uniqueID,mine->mPosX,mine->mPosY,mine->mPosZ,p->mAngleY,p->mAngleYSpeed,int(error));
                    }
                }
            }

        } else {
            if(orbit || distance>65) {
                const double angle=std::atan2(gx-px,gz-pz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                const double speed=orbit || distance>180?32767:14000;
                sx=static_cast<int16_t>(std::sin(angle)*speed);
                sy=static_cast<int16_t>(-std::cos(angle)*speed);
            }
            if(!orbit && distance<190)buttons=(tick%24<4)?1:0;
        }
        if(tick%60==0)std::fprintf(stderr,"[native Bowser tail pilot] tick=%llu character=%u distance=%.2f orbit=%d tail=%d player=%s buttons=%u\n",
            static_cast<unsigned long long>(tick),p->mCharacter,distance,orbit?1:0,tail->mState,pc_player_state_name(p),buttons);
    }
    ntr::input_test_controls(true,buttons,sx,sy);
    return true;
}

static void replay_boss_controls() {
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    const char *bot=std::getenv("SM64DS_PC_TEST_BOSS_BOT");
    if(!automation || std::strcmp(automation,"1") || !bot || std::strcmp(bot,"1") || ntr::rt_frame()<1702) {
        ntr::input_test_controls(false,0,0,0);return;
    }
    const auto tick=ntr::rt_frame();auto *player=static_cast<Player *>(data_0209f394[0]);
    if(!player || player->aliveState!=1){ntr::input_test_controls(true,0,0,0);return;}
    static uint64_t press_until=0,next_press=0,jump_until=0,next_jump=0;
    uint16_t buttons=tick<press_until?1:0;int16_t sx=0,sy=0;
    auto press=[&](uint64_t delay=35) { if(tick>=next_press) {press_until=tick+3;next_press=tick+delay;buttons=1;} };
    if(data_0209f2f8==1) {
        // Course-clear menus accept input while the player's movement is
        // deliberately disabled by the original level-entry animation.
        if(data_0209f2d4==3)press();
        ntr::input_test_controls(true,buttons,0,0);return;
    }
    if(data_0209d660 || player->mIsNoControl) {
        if(data_0209d660)press();
        ntr::input_test_controls(true,buttons,0,0);return;
    }
    if(data_0209f2f8!=6){ntr::input_test_controls(false,0,0,0);return;}
    auto *boss=static_cast<daBombking_c *>(dActor_c::FindWithActorID(189,nullptr));
    auto *mouth=reinterpret_cast<dActor_c *>(player->mObjInMouth);
    double tx=0,tz=0;bool target=false,face_only=false;
    if(mouth && boss) {tx=boss->mPosX;tz=boss->mPosZ;target=true;face_only=true;}
    else if(boss) {
        // Catch a released Bob-omb, never a bomb still in the boss's hand.
        dActor_c *nearest=nullptr;double best=1e30;
        for(auto *a=dActor_c::FindWithActorID(206,nullptr);a;a=dActor_c::FindWithActorID(206,a)) {
            auto *b=static_cast<daBmb_c *>(a);void *held=nullptr;std::memcpy(&held,reinterpret_cast<char *>(a)+0xc8,4);
            const double d=std::hypot(double(a->mPosX-player->mPosX),double(a->mPosZ-player->mPosZ));
            if(a->aliveState==1 && b->mVariant==2 && b->mState!=5 && !held && b->mFuse>30 &&
               std::abs(a->mPosY-player->mPosY)<400*4096 && d<best &&
               std::hypot(double(a->mPosX-boss->mArenaPosX),double(a->mPosZ-boss->mArenaPosZ))<1100*4096 &&
               std::hypot(double(a->mPosX-boss->mPosX),double(a->mPosZ-boss->mPosZ))>200*4096) {best=d;nearest=a;}
        }
        if(nearest) {tx=nearest->mPosX;tz=nearest->mPosZ;target=true;face_only=best<190*4096;}
        else {
            const double dx=player->mPosX-boss->mPosX,dz=player->mPosZ-boss->mPosZ,d=std::hypot(dx,dz);
            if(d<500*4096 && d>0) {tx=boss->mPosX+dx/d*650*4096;tz=boss->mPosZ+dz/d*650*4096;target=true;}
        }
        if(!mouth && std::hypot(double(player->mPosX-boss->mArenaPosX),double(player->mPosZ-boss->mArenaPosZ))>950*4096) {
            tx=boss->mArenaPosX;tz=boss->mArenaPosZ;target=true;face_only=false;
        }
    } else {
        for(auto *a=dActor_c::FindWithActorID(178,nullptr);a;a=dActor_c::FindWithActorID(178,a)) {
            auto *star=static_cast<daStar_c *>(a);
            if(star->mStarID==1 && star->mState<5) {
                tx=star->mPosX;tz=star->mPosZ;
                const double distance=std::hypot(tx-player->mPosX,tz-player->mPosZ);
                target=distance>50*4096;
                const char *state=pc_player_state_name(player);
                if(distance<180*4096 && star->mPosY-player->mPosY>60*4096 && tick>=next_jump &&
                   (!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main"))) {
                    jump_until=tick+30;next_jump=tick+75;
                }
                break;
            }
        }
    }
    if(target) {
        const double angle=std::atan2(tx-player->mPosX,tz-player->mPosZ);
        const auto desired=static_cast<int16_t>(std::lround(angle*65536.0/6.283185307179586));
        const auto error=static_cast<int16_t>(desired-player->mAngleY);
        const double relative=angle-GetAngleToCamera(0)*6.283185307179586/65536.0;
        if(!face_only || std::abs(int(error))>1800) {
            const double magnitude=face_only?11500:22000;
            sx=static_cast<int16_t>(std::sin(relative)*magnitude);
            sy=static_cast<int16_t>(-std::cos(relative)*magnitude);
        } else {
            const char *state=pc_player_state_name(player);
            if(!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main"))press(32);
        }
    }
    if(tick<jump_until)buttons|=2;
    ntr::input_test_controls(true,buttons,sx,sy);
}

static bool trace_enabled()
{
    const char *value = std::getenv("SM64DS_PC_TRACE");
    return value && value[0] && value[0] != '0';
}

// Input-only collection for the labelled Power Star fixture below. A fixed
// camera-relative stick recording becomes invalid when an entry camera changes.
// Observe the actual star position and use the ordinary controller path instead.
static unsigned power_star_fixture_target;
static bool replay_power_star_controls()
{
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    const char *fixture=std::getenv("SM64DS_PC_TEST_POWER_STAR");
    if(!automation || std::strcmp(automation,"1") || !fixture ||
       std::strcmp(fixture,"1") || ntr::rt_frame()<1700)return false;
    uint16_t buttons=0;int16_t sx=0,sy=0;
    auto *player=static_cast<Player *>(data_0209f394[0]);
    if(data_0209f2f8==6 && player && player->aliveState==1 &&
       !player->mIsNoControl && !player->mIsControlDisabled && !data_0209d660) {
        for(auto *actor=dActor_c::FindWithActorID(178,nullptr);actor;
            actor=dActor_c::FindWithActorID(178,actor)) {
            auto *star=static_cast<daStar_c *>(actor);
            if(star->aliveState!=1 || star->uniqueID!=power_star_fixture_target || star->mState!=4)continue;
            static bool logged=false;
            if(!logged) {
                std::fprintf(stderr,"[native Power Star replay] target=%u tick=%llu; input-only collection\n",
                    star->uniqueID,static_cast<unsigned long long>(ntr::rt_frame()));
                logged=true;
            }
            const double dx=double(star->mPosX)-player->mPosX;
            const double dz=double(star->mPosZ)-player->mPosZ;
            if(std::hypot(dx,dz)>15*4096.0) {
                const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                sx=static_cast<int16_t>(std::sin(angle)*18000);
                sy=static_cast<int16_t>(-std::cos(angle)*18000);
            }
            break;
        }
    }
    ntr::input_test_controls(true,buttons,sx,sy);
    return true;
}

// Test input after the original entry, first hit and rim detour finish.
static bool replay_goomboss_second_hit()
{
    const char *enabled = std::getenv("SM64DS_PC_TEST_GOOMBOSS_SECOND_HIT");
    const char *automation = std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if (!enabled || !automation || std::strcmp(automation, "1") ||
        data_0209f2f8 != 45 || !replay_course_route_complete)
        return false;

    auto *player = static_cast<Player *>(data_0209f394[0]);
    const auto *boss = static_cast<const daKuriKing_c *>(dActor_c::FindWithActorID(198, nullptr));
    const bool finalHitEnabled = std::getenv("SM64DS_PC_TEST_GOOMBOSS_FINAL_HIT") != nullptr;
    if (finalHitEnabled && player && (!boss || boss->aliveState != 1)) {
        const auto *key = dActor_c::FindWithActorID(282, nullptr);
        if (key && key->aliveState == 1 && (key->param1 & 7) == 2 &&
            !(key->mFlags & 0x04000000) && !player->mIsNoControl &&
            !player->mIsControlDisabled && !player->mIsAirborne) {
            const char *state = pc_player_state_name(player);
            if (!std::strcmp(state, "St_Walk_Main") || !std::strcmp(state, "St_Wait_Main")) {
                static bool clearedPoison = false;
                const double x = player->mPosX / 4096.0;
                const double z = player->mPosZ / 4096.0;
                clearedPoison |= std::hypot(490.0 - x, -1410.0 - z) < 60.0;
                const double targetX = clearedPoison ? key->mPosX / 4096.0 : 490.0;
                const double targetZ = clearedPoison ? key->mPosZ / 4096.0 : -1410.0;
                const double angle = std::atan2(targetX - x, targetZ - z) -
                                     GetAngleToCamera(0) * 6.283185307179586 / 65536.0;
                ntr::input_test_controls(true, 0, static_cast<int16_t>(std::sin(angle) * 21000),
                                                static_cast<int16_t>(-std::cos(angle) * 21000));
                return true;
            }
        }
    }
    if (!player || !boss || boss->aliveState != 1 ||
        (boss->mSizeIndex != 2 && !(finalHitEnabled && boss->mSizeIndex == 1)))
        return false;

    auto input = [](uint16_t buttons, int16_t x = 0, int16_t y = 0) {
        ntr::input_test_controls(true, buttons, x, y);
        return true;
    };
    const auto tick = ntr::rt_frame();
    static uint64_t attackUntil = 0;
    static uint64_t nextAttack = 0;
    static bool finalCircling = false;
    static bool finalFlankReached = false;
    static uint64_t finalJumpUntil = 0;
    static uint64_t finalEscapeUntil = 0;
    const char *state = pc_player_state_name(player);
    const bool finalApproach = boss->mSizeIndex == 1 && !finalFlankReached;
    const bool finalEscapeLanding = finalEscapeUntil && player->mIsAirborne &&
                                    !std::strcmp(state, "St_Jump_Main");
    const bool finalEscapeLanded = finalEscapeUntil && !player->mIsAirborne &&
                                   !std::strcmp(state, "St_Land_Main");
    if (player->mIsNoControl || player->mIsControlDisabled ||
        (player->mIsAirborne && !finalApproach && !finalEscapeLanding) || player->mIsTakingDamage)
        return input(0);
    if (tick < attackUntil)
        return input(1);
    if (player->mObjInMouth)
        return input(0x100);
    if (!player->mIsAirborne && !finalEscapeLanded &&
        std::strcmp(state, "St_Wait_Main") && std::strcmp(state, "St_Walk_Main"))
        return input(0);

    if (finalApproach) {
        const double x = player->mPosX / 4096.0;
        const double z = player->mPosZ / 4096.0;
        constexpr double turn = 6.283185307179586;
        const double azimuth = std::atan2(x, z);
        finalCircling |= boss->mState == 2;
        // Leave after the summoning state starts to keep the original
        // minion placement. Hop past the foot on the outside lane.
        if (finalCircling && azimuth < -0.96 && !player->mIsAirborne) {
            finalFlankReached = true;
            return input(0);
        }
        const double next = finalCircling ? (std::max)(azimuth - 0.20, -1.0) : -0.14;
        const double radius = 1480.0;
        // Aim the jump toward the middle of the wood so the foot's
        // outward displacement cannot carry the landing off the rim.
        const double targetX = player->mIsAirborne ? -1120.0 : radius * std::sin(next);
        const double targetZ = player->mIsAirborne ? 1025.0 : radius * std::cos(next);
        const double dx = targetX - x;
        const double dz = targetZ - z;
        if (!finalCircling && std::hypot(dx, dz) < 22.0)
            return input(0);
        const double camera = GetAngleToCamera(0) * turn / 65536.0;
        const double angle = std::atan2(dx, dz) - camera;
        const int magnitude = finalCircling ? 30000 : 14000;
        if (finalCircling && tick % 5 == 0) {
            for (int index = 2; index < 4; ++index) {
                const auto &foot = boss->mdCc_cs[index];
                std::fprintf(stderr, "[native Goomboss foot] tick=%llu index=%d pos=%d,%d,%d radius=%d height=%d flags=%x other=%u\n",
                             static_cast<unsigned long long>(tick), index, int(foot.pos.x), int(foot.pos.y),
                             int(foot.pos.z), int(foot.radius), int(foot.height), unsigned(foot.flags),
                             unsigned(foot.otherOwner));
            }
        }
        if (finalCircling && azimuth < -0.29 && !finalJumpUntil) {
            finalJumpUntil = tick + 100;
            std::fprintf(stderr, "[native Goomboss replay] tick=%llu action=rim-jump x=%.1f z=%.1f\n",
                         static_cast<unsigned long long>(tick), x, z);
        }
        const uint16_t buttons = tick < finalJumpUntil ? 2 : 0;
        return input(buttons, static_cast<int16_t>(std::sin(angle) * magnitude),
                        static_cast<int16_t>(-std::cos(angle) * magnitude));
    }

    const dActor_c *target = nullptr;
    const daYegg_c *heldEgg = nullptr;
    for (auto *actor = dActor_c::FindWithActorID(9, nullptr); actor;
         actor = dActor_c::FindWithActorID(9, actor)) {
        const auto *egg = static_cast<const daYegg_c *>(actor);
        if (egg->aliveState == 1 && egg->mPlayer == player &&
            egg->mState == daYegg_STATE_FOLLOW_PLAYER) {
            heldEgg = egg;
            break;
        }
    }
    const bool hasEgg = heldEgg != nullptr;
    if (hasEgg) {
        target = boss;
    } else {
        double nearest = 850.0;
        for (auto *actor = dActor_c::FindWithActorID(200, nullptr); actor;
             actor = dActor_c::FindWithActorID(200, actor)) {
            const auto *goomba = static_cast<const daKrb_c *>(actor);
            if (goomba->aliveState != 1 || goomba->mTargetUniqueID != boss->uniqueID ||
                goomba->mEatenByYoshi || goomba->mDeathState)
                continue;
            const double distance = std::hypot(double(goomba->mPosX) - player->mPosX,
                                               double(goomba->mPosZ) - player->mPosZ) / 4096.0;
            const double radius = std::hypot(double(goomba->mPosX), double(goomba->mPosZ)) / 4096.0;
            if (boss->mSizeIndex == 1 && (radius < 1330.0 || radius > 1690.0))
                continue;
            if (distance < nearest) {
                nearest = distance;
                target = goomba;
            }
        }
    }
    if (!target)
        return input(0);

    const double dx = (double(target->mPosX) - player->mPosX) / 4096.0;
    const double dz = (double(target->mPosZ) - player->mPosZ) / 4096.0;
    const double distance = std::hypot(dx, dz);
    constexpr double angleUnits = 65536.0 / 6.283185307179586;
    const double heading = std::atan2(dx, dz);
    const int facingError = std::abs(int(static_cast<int16_t>(int(heading * angleUnits) - player->mAngleY)));
    if (heldEgg && boss->mSizeIndex == 1) {
        const auto distanceToEgg = [heldEgg](const dActor_c &actor) {
            return std::hypot(double(actor.mPosX) - heldEgg->mPosX,
                              double(actor.mPosY) - heldEgg->mPosY,
                              double(actor.mPosZ) - heldEgg->mPosZ) / 4096.0;
        };
        const double bossDistance = distanceToEgg(*boss);
        bool minionCloser = false;
        for (auto *actor = dActor_c::FindWithActorID(200, nullptr); actor;
             actor = dActor_c::FindWithActorID(200, actor)) {
            if (actor->aliveState == 1 && (actor->mFlags & 0x10000000) &&
                !(actor->mFlags & 8) && distanceToEgg(*actor) < bossDistance + 72.0) {
                minionCloser = true;
                break;
            }
        }
        if (finalEscapeLanding && !minionCloser && bossDistance < 1700.0 &&
            (boss->mState == 3 || boss->mState == 4) && tick >= nextAttack) {
            attackUntil = tick + 8;
            nextAttack = tick + 70;
            std::fprintf(stderr, "[native Goomboss replay] tick=%llu action=air-throw target=%u distance=%.1f\n",
                         static_cast<unsigned long long>(tick), boss->uniqueID, bossDistance);
            return input(1);
        }
        // Eggs seek the closest eligible actor from where they start. Run
        // around the formation on the wood until that actor is Goomboss.
        if (minionCloser || tick < finalEscapeUntil || finalEscapeLanding) {
            if (!finalEscapeUntil || (finalEscapeLanded && tick >= finalEscapeUntil)) {
                finalEscapeUntil = tick + 60;
                std::fprintf(stderr, "[native Goomboss replay] tick=%llu action=egg-escape-jump\n",
                             static_cast<unsigned long long>(tick));
            }
            const double x = player->mPosX / 4096.0;
            const double z = player->mPosZ / 4096.0;
            const double next = std::atan2(x, z) - 0.20;
            const double alongRim = std::atan2(1520.0 * std::sin(next) - x,
                                               1520.0 * std::cos(next) - z)
                                   - GetAngleToCamera(0) / angleUnits;
            return input(tick < finalEscapeUntil ? 2 : 0,
                         static_cast<int16_t>(std::sin(alongRim) * 30000),
                         static_cast<int16_t>(-std::cos(alongRim) * 30000));
        }
    }
    const bool ready = hasEgg ? boss->mState == 3 || boss->mState == 4 : distance < 245;
    if (ready && facingError < 4200 && tick >= nextAttack) {
        attackUntil = tick + 8;
        nextAttack = tick + 70;
        std::fprintf(stderr, "[native Goomboss replay] tick=%llu action=%s target=%u distance=%.1f\n",
                     static_cast<unsigned long long>(tick), hasEgg ? "throw" : "tongue",
                     target->uniqueID, distance);
        return input(1);
    }
    if (hasEgg && distance < 500 && facingError < 4200)
        return input(0);

    const double targetRadius = std::hypot(double(target->mPosX), double(target->mPosZ)) / 4096.0;
    if ((boss->mSizeIndex == 2 && targetRadius < 1120) || targetRadius > 1690)
        return input(0);
    const double stickAngle = heading - GetAngleToCamera(0) / angleUnits;
    const int magnitude = distance < 260 ? 12000 : 22000;
    return input(0, static_cast<int16_t>(std::sin(stickAngle) * magnitude),
                    static_cast<int16_t>(-std::cos(stickAngle) * magnitude));
}
// Opt-in read-only actor census for fresh-save route investigation. The
// original object table may spawn actors whose retail profile is not yet
// named/native; enumerate the live actor IDs once at a requested frame.
extern "C" unsigned char data_ov001_020ad628[], data_ov001_020ad62c[];
static void trace_actor_census(uint64_t frame)
{
    static uint64_t last_frame = ~uint64_t(0);
    const char *when = std::getenv("SM64DS_PC_TRACE_ACTORS_AT");
    if (last_frame == frame || !when || !*when) return;
    bool selected=false;
    while(when && *when) {
        char *end=nullptr;
        const auto target=std::strtoull(when,&end,10);
        if(end!=when && (!*end || *end==',') && frame==target)selected=true;
        const char *next=std::strchr(when,',');when=next?next+1:nullptr;
    }
    if(!selected)return;
    last_frame=frame;

    unsigned count = 0;
    for (auto *actor = dActor_c::Next(nullptr); actor && count < 4096;
         actor = dActor_c::Next(actor)) {
        ++count;
        std::fprintf(stderr,
            "[native actor census] tick=%llu id=%u unique=%u alive=%u param=%08x area=%d pos=%d,%d,%d flags=%08x\n",
            static_cast<unsigned long long>(frame), actor->actorID,
            actor->uniqueID, actor->aliveState, actor->param1,
            static_cast<int>(actor->mAreaId), actor->mPosX, actor->mPosY,
            actor->mPosZ, actor->mFlags);
        if (actor->actorID == 261 && actor->aliveState == 1) {
            const auto *moneybags = static_cast<const daGmch_c *>(actor);
            std::fprintf(stderr,
                "[native Moneybags census] tick=%llu uid=%u state_index=%d anim_state=%u phase=%u timer=%u "
                "flags=%08x hit=%08x other=%u spawn=%d,%d,%d vptr=%p\n",
                static_cast<unsigned long long>(frame), actor->uniqueID,
                moneybags->mStateIndex, unsigned(moneybags->mState), unsigned(moneybags->mPhase),
                unsigned(moneybags->mTimer), actor->mFlags, moneybags->mdCcAc_c.hitFlags,
                moneybags->mdCcAc_c.otherOwner, moneybags->mSpawnPosX, moneybags->mSpawnPosY,
                moneybags->mSpawnPosZ, *reinterpret_cast<void *const *>(actor));
        }
        if (actor->actorID == 200 && actor->aliveState == 1) {
            const auto *goomba = static_cast<const daKrb_c *>(actor);
            const unsigned cap = goomba->mCapId & 7;
            if (cap < 3) {
                const auto &icon = goomba->mCapIcon;
                std::fprintf(stderr,
                    "[native cap census] tick=%llu uid=%u cap=%u bank=%u icon_flags=%u "
                    "icon_kind=%u slot=%d request_flags=%u dispatch_flags=%u\n",
                    static_cast<unsigned long long>(frame), goomba->uniqueID,
                    unsigned(goomba->mCapId), unsigned(goomba->mCapBank), unsigned(icon.mFlags),
                    unsigned(icon.unk_19), icon.mSlot, unsigned(data_ov001_020ad628[cap]),
                    unsigned(data_ov001_020ad62c[cap]));
            }
        }
        if (actor->actorID == 269 && actor->aliveState == 1) {
            const auto *cap = static_cast<const daObjMarioCap_c *>(actor);
            const auto &icon = cap->mCapIcon;
            const unsigned model = unsigned(cap->mModelIndex);
            if (model < 3) {
                std::fprintf(stderr,
                    "[native world cap census] tick=%llu uid=%u character=%u type=%d dormant=%u "
                    "scale=%d icon_flags=%u icon_kind=%u slot=%d requests=%u dispatch=%u "
                    "collision_flags=%u hit=%u other=%u\n",
                    static_cast<unsigned long long>(frame), actor->uniqueID, model, cap->mType,
                    unsigned(cap->mDormant), cap->mScaleX, unsigned(icon.mFlags),
                    unsigned(icon.unk_19), icon.mSlot, unsigned(data_ov001_020ad628[model]),
                    unsigned(data_ov001_020ad62c[model]), unsigned(cap->mdCcAc_c.flags),
                    unsigned(cap->mdCcAc_c.hitFlags), unsigned(cap->mdCcAc_c.otherOwner));
            }
        }
    }
    for (auto *actor = dActor_c::FindWithActorID(318, nullptr); actor;
         actor = dActor_c::FindWithActorID(318, actor)) {
        const auto *jet = static_cast<const daObjFlamethrower_c *>(actor);
        std::fprintf(stderr,
            "[native flamethrower] tick=%llu uid=%u state=%u active=%u timer=%u "
            "angle=%d,%d,%d pos=%d,%d,%d\n",
            static_cast<unsigned long long>(frame), jet->uniqueID,
            unsigned(jet->mState), unsigned(jet->mActiveFlames),
            unsigned(jet->mTimer), int(jet->mAngleX), int(jet->mAngleY),
            int(jet->mAngleZ), jet->mPosX, jet->mPosY, jet->mPosZ);
    }
    if (const auto *actor = dActor_c::FindWithActorID(198, nullptr)) {
        const auto *boss = static_cast<const daKuriKing_c *>(actor);
        std::fprintf(stderr,
            "[native Goomboss] tick=%llu uid=%u state=%d substate=%u size=%u scale=%d wave=%u heading=%d\n",
            static_cast<unsigned long long>(frame), boss->uniqueID, boss->mState,
            unsigned(boss->mSubState), unsigned(boss->mSizeIndex), boss->mScaleX,
            unsigned(boss->mSpawnedCount), int(boss->mAngleY));
    }
    std::fprintf(stderr, "[native actor census] tick=%llu total=%u\n",
        static_cast<unsigned long long>(frame), count);
    std::fflush(stderr);
}

// QA controller only: approach the live original stump, jump, then press
// crouch while airborne over it. No actor, collision or save mutation.
extern "C" unsigned short *data_0209214c[3];
static uint16_t chomp_replay_button(unsigned action) {
    // The save can select Standard, Touch or Dual-Hand control. Use the
    // original live mapping rather than assuming Standard DS button bits.
    const unsigned mode=data_0209f4ae[0];
    if(mode>2)return 0;
    for(unsigned bit=0;bit<12;++bit)if(data_0209214c[mode][bit]==action)return uint16_t(1u<<bit);
    return 0;
}
static bool replay_chomp_controls() {
    const char *mode=std::getenv("SM64DS_PC_TEST_CHOMP");
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!mode || (std::strcmp(mode,"release") && std::strcmp(mode,"release-local") && std::strcmp(mode,"spawn-view")) || !automation || std::strcmp(automation,"1") ||
       data_0209f2f8!=6 || ntr::rt_frame()<4800)return false;
    auto *p=static_cast<Player *>(data_0209f394[0]);
    auto *c=static_cast<daWanwan_c *>(dActor_c::FindWithActorID(219,nullptr));
    auto *s=c?static_cast<daObjPile_c *>(dActor_c::FindWithID(c->mStumpUniqueID)):nullptr;
    uint16_t buttons=0;int16_t sx=0,sy=0;
    static bool released=false;
    if(c && c->mState==3 && c->mChainBroken)released=true;
    if(released && !c && std::getenv("SM64DS_PC_TEST_CHOMP_STAR")) {
        // Input-only approach through the opened fence to the original Star.
        // The release-local fixture's one initial player travel is unchanged.
        auto *f=static_cast<daObjWanwanShutter_c *>(dActor_c::FindWithActorID(41,nullptr));
        if(p && p->aliveState==1 && f && f->mDisabled &&
           !p->mIsNoControl && !p->mIsControlDisabled && !data_0209d660) {
            for(auto *a=dActor_c::FindWithActorID(178,nullptr);a;a=dActor_c::FindWithActorID(178,a)) {
                auto *star=static_cast<daStar_c *>(a);
                if(star->aliveState!=1 || star->param1!=7 || star->mState!=4)continue;
                const double dx=double(star->mPosX)-p->mPosX,dz=double(star->mPosZ)-p->mPosZ;
                const double distance=std::hypot(dx,dz);
                if(distance>15*4096.0) {
                    const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
                    const double magnitude=distance<180*4096.0?12000:22000;
                    sx=static_cast<int16_t>(std::sin(angle)*magnitude);
                    sy=static_cast<int16_t>(-std::cos(angle)*magnitude);
                }
                if(distance<200*4096.0 && star->mPosY>p->mPosY+100*4096 && ntr::rt_frame()%60<10)
                    buttons=chomp_replay_button(2);
                break;
            }
        } else if(data_0209d660 && ntr::rt_frame()%45<3)buttons=1;
        ntr::input_test_controls(true,buttons,sx,sy);return true;
    }
    uint64_t travel_tick=4800;
    if(const char *value=std::getenv("SM64DS_PC_TEST_CHOMP_TRAVEL_TICK")) {
        const auto requested=std::strtoull(value,nullptr,10);
        if(requested>=4800 && requested<=20000)travel_tick=requested;
    }
    const bool before_travel=!std::strcmp(mode,"release-local") && ntr::rt_frame()<travel_tick;
    static bool local_travel=false;
    if(!std::strcmp(mode,"release-local") && !before_travel && !local_travel && p && s && p->aliveState==1 &&
       !p->mIsNoControl && !p->mIsControlDisabled) {
        local_travel=true;
        p->mPosX=p->mPrevPosX=p->mPreClsnPosX=s->mPosX;
        p->mPosY=p->mPrevPosY=p->mPreClsnPosY=s->mPosY+220*4096;
        p->mPosZ=p->mPrevPosZ=p->mPreClsnPosZ=s->mPosZ;
        p->mHorzSpeed=p->mVertSpeed=0;
        std::fprintf(stderr,"[native chomp QA travel] tick=%llu stump=%u player=%d,%d,%d; encounter state untouched, subsequent input only\n",
            static_cast<unsigned long long>(ntr::rt_frame()),s->uniqueID,p->mPosX,p->mPosY,p->mPosZ);
    }
    if(!std::strcmp(mode,"spawn-view") || before_travel) {
        const auto tick=ntr::rt_frame();
        if(p && c && tick<4810) {
            const double angle=std::atan2(double(c->mPosX)-p->mPosX,double(c->mPosZ)-p->mPosZ)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            sx=static_cast<int16_t>(std::sin(angle)*15000);
            sy=static_cast<int16_t>(-std::cos(angle)*15000);
        }
        if(tick>=4820 && tick<4900)buttons=chomp_replay_button(0x4000);
        ntr::input_test_controls(true,buttons,sx,sy);return true;
    }
    static bool at_stump_area=false;
    if(p && s && p->mPosY>s->mPosY-200*4096 &&
       std::hypot(double(s->mPosX)-p->mPosX,double(s->mPosZ)-p->mPosZ)<2200*4096.0)at_stump_area=true;
    if(!at_stump_area)return false; // original input-only route crosses the bridge first
    if(p && p->aliveState==1 && s && s->mStepsLeft && !p->mIsNoControl && !p->mIsControlDisabled && !data_0209d660) {
        const auto tick=ntr::rt_frame();
        const double dx=double(s->mPosX)-p->mPosX,dz=double(s->mPosZ)-p->mPosZ;
        const double distance=std::hypot(dx,dz);
        static uint64_t jump_tick=0,next_jump=0;
        const char *state=pc_player_state_name(p);
        const bool ground=!std::strcmp(state,"St_Wait_Main") || !std::strcmp(state,"St_Walk_Main");
        if(ground && tick>=next_jump && distance<260*4096.0) {
            jump_tick=tick;next_jump=tick+40;
        }
        if(jump_tick && tick<jump_tick+10)buttons|=chomp_replay_button(2);
        if(p->mIsAirborne && distance<18*4096.0 && p->mPosY>s->mPosY+210*4096 &&
           !std::strcmp(state,"St_Jump_Main"))buttons|=chomp_replay_button(0x400);
        if(distance>20*4096.0 && std::strcmp(state,"St_GroundPound_Main")) {
            const double angle=std::atan2(dx,dz)-GetAngleToCamera(0)*6.283185307179586/65536.0;
            const double magnitude=distance<130*4096.0?12000:22000;
            sx=static_cast<int16_t>(std::sin(angle)*magnitude);
            sy=static_cast<int16_t>(-std::cos(angle)*magnitude);
        }
    } else if(data_0209d660 && ntr::rt_frame()%45<3)buttons=1;
    ntr::input_test_controls(true,buttons,sx,sy);return true;
}

static bool trace_script_progress(uint64_t)
{
    // Opt-in read-only ownership trace: preserve driver order and return values.
    auto dispatch_probe=[](const char *driver,bool handled) {
        const char *path=std::getenv("SM64DS_PC_REPLAY_DISPATCH_TRACE");
        const auto tick=ntr::rt_frame();
        if(path && *path && tick>=1100 && tick<=1800 && tick%30==0) {
            static FILE *file=nullptr;
            if(!file){file=std::fopen(path,"w");if(file)std::fputs("tick,phase,driver,handled,automation,koopa,lifecycle\n",file);}
            if(file){
                const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
                const char *koopa=std::getenv("SM64DS_PC_TEST_KOOPA");
                const char *lifecycle=std::getenv("SM64DS_PC_TEST_LAVA_BRIDGE_LIFECYCLE");
                std::fprintf(file,"%llu,%.2f,%s,%u,%s,%s,%s\n",
                    static_cast<unsigned long long>(tick),double(ntr::rt_presentation_phase()),driver,
                    unsigned(handled),automation?automation:"unset",koopa?koopa:"unset",lifecycle?lifecycle:"unset");
                std::fflush(file);
            }
        }
        return handled;
    };
    dispatch_probe("frame-hook",false);
    if(ntr::rt_presentation_phase()!=0)return true;
    const auto frame=ntr::rt_frame();
    if(const char *path=std::getenv("SM64DS_PC_DRAIN_CAPTURE")) {
        static FILE *file=nullptr;static uint64_t previous=~uint64_t(0);
        const auto tick=ntr::rt_frame();
        if(tick!=previous && tick%10==0) {
            previous=tick;
            if(!file){file=std::fopen(path,"w");if(file)std::fputs("tick,level,flags2,water_height,kind,id,y,pressed,lowered_y,draining,collision_enabled\n",file);}
            extern int data_0209f32c;
            if(file) {
                const auto flags=static_cast<unsigned>(reinterpret_cast<const SaveData *>(data_0209caa0)->flags2);
                std::fprintf(file,"%llu,%d,%u,%d,0,0,0,0,0,0,0\n",static_cast<unsigned long long>(tick),int(data_0209f2f8),flags,data_0209f32c);
                for(unsigned kind:{34u,35u})for(auto *a=dActor_c::FindWithActorID(kind,nullptr);a;a=dActor_c::FindWithActorID(kind,a)) {
                    if(a->aliveState!=1)continue;
                    const auto *pillar=kind==34?static_cast<daObjC0_Switch_c *>(a):nullptr;
                    const auto *water=kind==35?static_cast<daObjC0Water_c *>(a):nullptr;
                    std::fprintf(file,"%llu,%d,%u,%d,%u,%u,%d,%u,%d,%u,%u\n",static_cast<unsigned long long>(tick),int(data_0209f2f8),flags,data_0209f32c,
                        kind,a->uniqueID,int(a->mPosY),pillar?unsigned(pillar->mPressed):0,water?water->mLoweredY:0,water?unsigned(water->mWasJustDrained):0,
                        unsigned(static_cast<dBgActor_c *>(a)->mMeshCollider.IsEnabled()));
                }
                std::fflush(file);
            }
        }
    }

    // Read-only Bob-omb diagnostics: ordinary contacts may trigger detonation.
    if(const char *path=std::getenv("SM64DS_PC_BOBOMB_CAPTURE")) {
        static FILE *file=std::fopen(path,"w");
        static uint64_t last=~uint64_t(0);
        const auto tick=ntr::rt_frame();
        if(file && last!=tick) {
            if(last==~uint64_t(0))std::fputs("tick,id,x,y,z,state,fuse,other,hit,player_id,player_x,player_y,player_z,health,player_state\n",file);
            last=tick;
            auto *p=static_cast<Player *>(data_0209f394[0]);
            for(auto *a=dActor_c::FindWithActorID(206,nullptr);a;a=dActor_c::FindWithActorID(206,a)) {
                auto *b=static_cast<daBmb_c *>(a);
                std::fprintf(file,"%llu,%u,%d,%d,%d,%d,%u,%u,%u,%u,%d,%d,%d,%u,%s\n",
                    static_cast<unsigned long long>(tick),a->uniqueID,a->mPosX,a->mPosY,a->mPosZ,
                    b->mState,unsigned(b->mFuse),unsigned(b->mdCc_c.otherOwner),unsigned(b->mdCc_c.hitFlags),
                    p?p->uniqueID:0,p?p->mPosX:0,p?p->mPosY:0,p?p->mPosZ:0,p?p->GetHealth():0,pc_player_state_name(p));
            }
            std::fflush(file);
        }
    }
    // Per-tick contact evidence for route failures; never changes actor state.
    if(const char *path=std::getenv("SM64DS_PC_CHOMP_CONTACT_CAPTURE")) {
        static FILE *file=std::fopen(path,"w");
        static uint64_t last=~uint64_t(0);
        const auto tick=ntr::rt_frame();
        if(file && last!=tick) {
            if(last==~uint64_t(0))std::fputs("tick,id,x,y,z,state,other,hit,player_id,player_x,player_y,player_z,health,player_state\n",file);
            last=tick;
            auto *p=static_cast<Player *>(data_0209f394[0]);
            for(auto *a=dActor_c::FindWithActorID(219,nullptr);a;a=dActor_c::FindWithActorID(219,a)) {
                auto *c=static_cast<daWanwan_c *>(a);
                std::fprintf(file,"%llu,%u,%d,%d,%d,%u,%u,%u,%u,%d,%d,%d,%u,%s\n",
                    static_cast<unsigned long long>(tick),a->uniqueID,a->mPosX,a->mPosY,a->mPosZ,
                    unsigned(c->mState),unsigned(c->mdCcAcPos_c.otherOwner),unsigned(c->mdCcAcPos_c.hitFlags),
                    p?p->uniqueID:0,p?p->mPosX:0,p?p->mPosY:0,p?p->mPosZ:0,p?p->GetHealth():0,pc_player_state_name(p));
            }
            std::fflush(file);
        }
    }
    // Opt-in, read-only observations of the original three-actor encounter.
    if(const char *path=std::getenv("SM64DS_PC_CHOMP_CAPTURE")) {
        static FILE *file=std::fopen(path,"w");static uint64_t last=~uint64_t(0);
        const auto tick=ntr::rt_frame();
        if(file && last!=tick && tick%5==0) {
            if(last==~uint64_t(0))std::fputs("tick,id,kind,alive,x,y,z,state,step,broken,stump,fence,steps,cooldown,busy,disabled,collision,player_x,player_y,player_z,player_state,airborne,no_control,health,flags,area,camera_x,camera_y,camera_z,clip_result\n",file);
            last=tick;
            auto *p=static_cast<Player *>(data_0209f394[0]);
            for(unsigned kind:{219u,27u,41u,158u})
            for(auto *a=dActor_c::FindWithActorID(kind,nullptr);a;a=dActor_c::FindWithActorID(kind,a)) {
                int state=-1,step=-1,broken=-1,stump=-1,fence=-1,steps=-1,cooldown=-1,busy=-1,disabled=-1,collision=-1;
                if(kind==158) {auto *s=static_cast<daTrsTrap_c *>(a);state=s->mState;step=s->mIndex;broken=s->mBookFlags;}
                if(kind==219) {auto *c=static_cast<daWanwan_c *>(a);state=c->mState;step=c->mReleaseStep;broken=c->mChainBroken;stump=c->mStumpUniqueID;fence=c->mFenceUniqueID;}
                if(kind==27) {auto *s=static_cast<daObjPile_c *>(a);steps=s->mStepsLeft;cooldown=s->mAttackCooldown;busy=s->mBusy;collision=s->mMeshCollider.IsEnabled();}
                if(kind==41) {auto *f=static_cast<daObjWanwanShutter_c *>(a);disabled=f->mDisabled;collision=f->mMeshCollider.IsEnabled();}
                std::fprintf(file,"%llu,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,%u,%u,%u,%u,%d,%d,%d,%d,%u\n",
                    static_cast<unsigned long long>(tick),a->uniqueID,kind,a->aliveState,a->mPosX,a->mPosY,a->mPosZ,state,step,broken,stump,fence,steps,cooldown,busy,disabled,collision,
                    p?p->mPosX:0,p?p->mPosY:0,p?p->mPosZ:0,pc_player_state_name(p),p?p->mIsAirborne:0,p?p->mIsNoControl:0,p?p->GetHealth():0,
                    a->mFlags,int(a->mAreaId),a->mCamSpacePosX,a->mCamSpacePosY,a->mCamSpacePosZ,unsigned(a->mClipResult));
            }
            std::fflush(file);
        }
    }
    trace_actor_census(ntr::rt_frame());
    // Explicit QA placement only: keep course geometry/ROM and ordinary play
    // intact while exercising the original Power Star pickup and exit path.
    // The host hook runs between game ticks on the same thread.
    static uint64_t power_star_fixture_tick=~uint64_t(0);
    const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
    const char *power_fixture=std::getenv("SM64DS_PC_TEST_POWER_STAR");
    const auto fixture_frame=ntr::rt_frame();
    // Isolate lift contact from the still incomplete water and approach route.
    static bool wdw_lift_placed=false;
    if (!wdw_lift_placed && automation && !std::strcmp(automation,"1") &&
        data_0209f2f8==21) {
        const char *tick=std::getenv("SM64DS_PC_TEST_WDW_ARROW_DROP");
        if (tick && fixture_frame==std::strtoull(tick,nullptr,10)) {
            auto *player=static_cast<Player *>(data_0209f394[0]);
            for (auto *lift=dActor_c::FindWithActorID(96,nullptr); lift;
                 lift=dActor_c::FindWithActorID(96,lift)) {
                if (!player || player->aliveState!=1 || player->mIsNoControl ||
                    player->mIsControlDisabled || lift->aliveState!=1 ||
                    lift->mPosX!=-565*4096 || lift->mPosZ!=2938*4096) continue;
                wdw_lift_placed=true;
                player->mPosX=player->mPrevPosX=player->mPreClsnPosX=lift->mPosX;
                player->mPosY=player->mPrevPosY=player->mPreClsnPosY=lift->mPosY+240*4096;
                player->mPosZ=player->mPrevPosZ=player->mPreClsnPosZ=lift->mPosZ;
                player->mHorzSpeed=player->mVertSpeed=0;
                std::fprintf(stderr,"[native WDW arrow drop] tick=%llu uid=%u\n",
                             static_cast<unsigned long long>(fixture_frame),lift->uniqueID);
                break;
            }
        }
    }
    // Isolated QA encounters. Ordinary mode approaches an original Mario-cap
    // Goomba; fixture mode spawns a native bank-1 Mario-cap Goomba nearby.
    // The normal tongue/contact/reward path must release and collect its cap.
    // No cap actor, hit, transformation or camera state is injected.
    static bool camera_goomba_approached=false;
    if(!camera_goomba_approached && automation && !std::strcmp(automation,"1"))
    if(const char *cap_tick=std::getenv("SM64DS_PC_TEST_CAMERA_GOOMBA"))
    if(fixture_frame==std::strtoull(cap_tick,nullptr,10) && data_0209f2f8==6) {
        camera_goomba_approached=true;
        auto *player=static_cast<Player *>(data_0209f394[0]);
        if(player && player->aliveState==1 && !player->mIsNoControl && !player->mIsControlDisabled) {
            daKrb_c *target=nullptr;double nearest=1e30;
            const char *fixture=std::getenv("SM64DS_PC_TEST_CAMERA_GOOMBA_FIXTURE");
            if(fixture && !std::strcmp(fixture,"1")) {
                Vector3 position={player->mPosX,player->mPosY,player->mPosZ+180*4096};
                target=static_cast<daKrb_c *>(dActor_c::Spawn(200,0xf0f3,position,nullptr,player->mAreaId,-1));
            }
            if(!fixture || std::strcmp(fixture,"1"))
            for(auto *a=dActor_c::FindWithActorID(200,nullptr);a;a=dActor_c::FindWithActorID(200,a)) {
                auto *g=static_cast<daKrb_c *>(a);
                const double distance=std::hypot(double(g->mPosX)-player->mPosX,double(g->mPosZ)-player->mPosZ);
                if(g->aliveState==1 && g->mCapId==0 && distance<nearest) {target=g;nearest=distance;}
            }
            if(target) {
                player->mPosX=player->mPrevPosX=player->mPreClsnPosX=target->mPosX;
                player->mPosY=player->mPrevPosY=player->mPreClsnPosY=target->mPosY;
                player->mPosZ=player->mPrevPosZ=player->mPreClsnPosZ=target->mPosZ-180*4096;
                player->mAngleY=player->mPrevAngleY=0;
                player->mHorzSpeed=player->mVertSpeed=0;
                std::fprintf(stderr,"[native QA camera Goomba] tick=%llu actor=%u cap=%u dormant=%u pos=%d,%d,%d\n",
                    static_cast<unsigned long long>(fixture_frame),target->uniqueID,unsigned(target->mCapId),unsigned(target->mIsDormant),
                    player->mPosX,player->mPosY,player->mPosZ);
            }
        }
    }
    unsigned fixture_param=0;
    const char *fixture_sequence=std::getenv("SM64DS_PC_TEST_POWER_STAR_SEQUENCE");
    if(!fixture_sequence)fixture_sequence="1700:1";
    while(fixture_sequence && *fixture_sequence) {
        char *tick_end=nullptr,*param_end=nullptr;
        const auto tick=std::strtoull(fixture_sequence,&tick_end,10);
        if(tick_end!=fixture_sequence && *tick_end==':') {
            const auto param=std::strtoul(tick_end+1,&param_end,10);
            if(param_end!=tick_end+1 && (!*param_end || *param_end==',') &&
               tick==fixture_frame && param>=1 && param<=7)fixture_param=static_cast<unsigned>(param);
        }
        const char *next=std::strchr(fixture_sequence,',');fixture_sequence=next?next+1:nullptr;
    }
    if(power_star_fixture_tick!=fixture_frame && fixture_param &&
       automation && std::strcmp(automation,"1")==0 &&
       power_fixture && std::strcmp(power_fixture,"1")==0 && data_0209f2f8==6) {
        auto *player=static_cast<Player *>(data_0209f394[0]);
        power_star_fixture_tick=fixture_frame;
        if(player && player->aliveState==1 && !player->mIsNoControl && !player->mIsControlDisabled) {
            Vector3 position;
            position.x=player->mPosX;position.y=player->mPosY+120*4096;
            position.z=player->mPosZ-350*4096;
            auto *star=dActor_c::Spawn(178,fixture_param,position,nullptr,player->mAreaId,-1);
            power_star_fixture_target=star?star->uniqueID:0u;
            std::fprintf(stderr,"[native QA fixture] Power Star level=6 param=%04x actor=%u pos=%d,%d,%d; ordinary native collection\n",
                fixture_param,power_star_fixture_target,position.x,position.y,position.z);
        }else std::fprintf(stderr,"[native QA fixture] Power Star cancelled: player not ready\n");
    }
    // Explicit QA travel only. The boss, fight, health and rewards stay on
    // their original map/native state path; the test starts at the summit.
    static bool boss_arena_placed=false;
    const char *boss_test=std::getenv("SM64DS_PC_TEST_BOSS_ARENA");
    if(!boss_arena_placed && ntr::rt_frame()==1700 && data_0209f2f8==6 &&
       automation && std::strcmp(automation,"1")==0 && boss_test && std::strcmp(boss_test,"1")==0) {
        boss_arena_placed=true;
        auto *player=static_cast<Player *>(data_0209f394[0]);
        auto *boss=static_cast<daBombking_c *>(dActor_c::FindWithActorID(189,nullptr));
        if(player && boss && player->aliveState==1 && !player->mIsNoControl && !player->mIsControlDisabled) {
            player->mPosX=player->mPrevPosX=player->mPreClsnPosX=boss->mPosX+260*4096;
            player->mPosY=player->mPrevPosY=player->mPreClsnPosY=boss->mPosY+40*4096;
            player->mPosZ=player->mPrevPosZ=player->mPreClsnPosZ=boss->mPosZ;
            player->mHorzSpeed=player->mVertSpeed=0;
            std::fprintf(stderr,"[native QA fixture] summit travel: player=%u boss=%u param=%04x pos=%d,%d,%d; boss health/state/reward unchanged\n",
                player->uniqueID,boss->uniqueID,boss->param1,player->mPosX,player->mPosY,player->mPosZ);
        } else std::fprintf(stderr,"[native QA fixture] summit travel cancelled: actor/player not ready\n");
    }
    // Presentations can repeat a simulation tick, even at a 60 Hz target.
    // Advance input-only replay state once per game tick, so a repeated
    // presentation cannot skip the neutral input at a waypoint boundary.
    pc_trace_warp_player(static_cast<Player *>(data_0209f394[0]));
    trace_star_completion();
    pc_trace_warp_ground(static_cast<Player *>(data_0209f394[0]));
    pc_probe_koopa_ground(static_cast<Player *>(data_0209f394[0]));
    if(const char *path=std::getenv("SM64DS_PC_MOVING_CONTACT_CAPTURE")) {
        static FILE *file=nullptr;static uint64_t last=~uint64_t(0);
        const auto tick=ntr::rt_frame();
        auto *p=static_cast<Player *>(data_0209f394[0]);
        static const unsigned interval=[](){const char *v=std::getenv("SM64DS_PC_MOVING_CONTACT_INTERVAL");return v?(std::max)(1u,unsigned(std::strtoul(v,nullptr,10))):5u;}();
        if(!file) {file=std::fopen(path,"w");if(file)std::fputs("tick,level,grounded,airborne,owner_kind,owner_uid,x,y,z,ground_y,normal_x,normal_y,normal_z,floor_class,surface_type,floor_angle,player_yaw,horz_speed,clsn_flags,wall_x,wall_y,wall_z,wall_owner_kind,wall_owner_uid,wall_triangle\n",file);}
        if(file && p && p->aliveState==1 && tick%interval==0 && tick!=last) {
            last=tick;
            const bool grounded=p->mMeshClsn.IsOnGround()!=0;
            const auto *hit=grounded?static_cast<dBgPi *>(p->mMeshClsn.GetFloorResult()):nullptr;
            const auto *owner=hit && hit->colliderIdx<24 ? hit->owner:nullptr;
            const auto *wall=p->mMeshClsn.IsOnWall()?static_cast<dBgPi *>(p->mMeshClsn.GetWallResult()):nullptr;
            const auto *wallOwner=wall && wall->colliderIdx<24?wall->owner:nullptr;
            std::fprintf(file,"%llu,%d,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%d,%d,%d,%u,%u,%u\n",
                static_cast<unsigned long long>(tick),int(data_0209f2f8),unsigned(grounded),unsigned(p->mIsAirborne),
                owner?unsigned(owner->actorID):0,owner?unsigned(owner->uniqueID):0,
                p->mPosX,p->mPosY,p->mPosZ,p->mGroundY,p->mFloorNormalX,p->mFloorNormalY,p->mFloorNormalZ,
                p->mFloorClass,p->mSurfaceType,p->mFloorAngle,p->mAngleY,p->mHorzSpeed,
                unsigned(p->mClsnFlags),p->mWallNormalX,p->mWallNormalY,p->mWallNormalZ,
                wallOwner?unsigned(wallOwner->actorID):0,wallOwner?unsigned(wallOwner->uniqueID):0,
                wall?unsigned(wall->triangleID):0);std::fflush(file);
        }
    }
    static uint64_t last_controls_tick=~uint64_t(0);
    if(last_controls_tick!=ntr::rt_frame()) {
        last_controls_tick=ntr::rt_frame();
        replay_igloo_reward_collected();
        if(!dispatch_probe("replay_goomboss_second_hit",replay_goomboss_second_hit()))
        if(!dispatch_probe("replay_big_mri_approach",replay_big_mri_approach()))
        if(!dispatch_probe("replay_mri_circle",replay_mri_circle()))
        if(!dispatch_probe("replay_blizzard_cap",replay_blizzard_cap()))
        if(!dispatch_probe("replay_furniture_encounter",replay_furniture_encounter()))
        if(!dispatch_probe("replay_firesea_first_platform",replay_firesea_first_platform()) && !dispatch_probe("replay_dark_world_island_hold",replay_dark_world_island_hold()) && !dispatch_probe("replay_bowser_tail_controls",replay_bowser_tail_controls()) && !dispatch_probe("pc_replay_fall_block_crossing",pc_replay_fall_block_crossing()) && !dispatch_probe("pc_replay_fall_block_recovery",pc_replay_fall_block_recovery()) && !dispatch_probe("pc_replay_arrow_contact",pc_replay_arrow_contact()) && !dispatch_probe("replay_healing_heart_cycle",replay_healing_heart_cycle()) && !dispatch_probe("pc_replay_healing_heart",pc_replay_healing_heart(static_cast<Player *>(data_0209f394[0]))) && !dispatch_probe("pc_replay_koopa",pc_replay_koopa(static_cast<Player *>(data_0209f394[0]),replay_course_route_complete)) && !pc_replay_lift_ride(static_cast<Player *>(data_0209f394[0]),replay_course_route_complete,replay_lava_bridge_reentered) && !replay_question_block_reentry() && !replay_castle_light_talk_controls() && !replay_castle_tower_entry_controls() && !replay_hatena_switch_controls() && !replay_lava_bridge_lifecycle() && !pc_replay_warp_repeat(static_cast<Player *>(data_0209f394[0]),replay_course_route_complete) && !pc_replay_warp_lifecycle(static_cast<Player *>(data_0209f394[0])) && !replay_toad_controls() && !replay_chomp_controls() && !replay_wdw_skeeter_contact() && !replay_wdw_skeeter_attack() && !replay_wdw_flame_chomp_dodge() && !replay_wdw_flame_chomp_eat() && !replay_waterbomb_controls() && !replay_cannon_cycle_controls() && !replay_cannon_controls() && !replay_buddy_controls() && !replay_rabbit_controls() && !replay_pillar_controls() && !replay_drain_save_controls() && !replay_star_save_controls() && !replay_book_puzzle() && !replay_udlift_return() && !replay_rainbow_castle_entry() && !replay_rainbow_disc() && !replay_carpet_reboard() && !replay_course_route() && !replay_power_star_controls())replay_boss_controls();
    }

    if(std::getenv("SM64DS_PC_KEY_TRACE") && data_0209f2f8==2 && ntr::rt_frame()%60==0) {
        auto *p=static_cast<Player *>(data_0209f394[0]);
        if(p && p->aliveState==1){
            const auto id=p->GetBodyModelID(p->param1&255,false);auto *anim=id<4?p->mBodyModels[id]:nullptr;
            if(anim)std::fprintf(stderr,"[native key return trace] tick=%llu state=%s step=%u work=%u arg=%u anim=%p frame=%d countflags=%08x speed=%d finished=%d\n",static_cast<unsigned long long>(ntr::rt_frame()),pc_player_state_name(p),p->mStateStep,p->mStateWork,p->mStateArg,anim->file,anim->currFrame,anim->numFramesAndFlags,anim->speed,p->FinishedAnim());
        }
    }
    if(const char *path=std::getenv("SM64DS_PC_BOSS_CAPTURE")) {
        static FILE *file=std::fopen(path,"w");static uint64_t last=~uint64_t(0);
        const auto tick=ntr::rt_frame();
        if(file && tick>=600 && last!=tick) {
            if(last==~uint64_t(0))std::fputs("tick,id,kind,param,alive,x,y,z,state,health,action,held,spawn0,spawn1,hit,other,hit2,other2,fuse,mouth,egg,player_state,player_x,player_y,player_z,player_heading,player_no_control,player_health,message_active,power_star_total,tail_id,hold_state,grabbed_player,tail_state,tail_timer,tail_flags,tail_other,tail_x,tail_y,tail_z,tail_radius,tail_height,tail_held_player,tail_hold_countdown,talk_step,player_talk_state\n",file);
            last=tick;
            auto *player=static_cast<Player *>(data_0209f394[0]);
            unsigned count=0;
            for(auto *a=dActor_c::Next(nullptr);a && count++<4096;a=dActor_c::Next(a)) {
                if(a->actorID!=189 && a->actorID!=206 && a->actorID!=279)continue;
                unsigned state=0,hit=0,other=0,hit2=0,other2=0,held=0,spawn0=0,spawn1=0,fuse=0;int health=0,action=0;
                unsigned tailId=0,holdState=0,grabbed=0,tailState=0,tailTimer=0,tailFlags=0,tailOther=0,tailHeldPlayer=0,tailHoldCountdown=0,talkStep=0;int tailX=0,tailY=0,tailZ=0,tailRadius=0,tailHeight=0,playerTalk=999;
                if(a->actorID==189) {
                    auto *b=static_cast<daBombking_c *>(a);
                    state=observed_boss_state(b);health=b->mHealth;action=b->mActionStep;
                    held=b->mHeldActor?b->mHeldActor->uniqueID:0;spawn0=b->mSpawnedId[0];spawn1=b->mSpawnedId[1];
                    hit=b->mdCcAcPos_c.hitFlags;other=b->mdCcAcPos_c.otherOwner;
                    hit2=b->mdCcAcPos_c2.hitFlags;other2=b->mdCcAcPos_c2.otherOwner;
                }else if(a->actorID==206) {
                    auto *b=static_cast<daBmb_c *>(a);state=b->mState;fuse=b->mFuse;action=b->mVariant;
                    hit=b->mdCc_c.hitFlags;other=b->mdCc_c.otherOwner;
                }else {
                    auto *b=static_cast<daKpa_c *>(a);state=b->mState;health=b->mHealth;action=b->mStep;
                    hit=b->mdCcAcPos_c.hitFlags;other=b->mdCcAcPos_c.otherOwner;
                    tailId=static_cast<unsigned>(b->mTailUniqueID);holdState=static_cast<unsigned>(b->mHoldState);
                    talkStep=b->mTalkStep;playerTalk=player?player->GetTalkState():999;
                    grabbed=b->mGrabbedPlayer?b->mGrabbedPlayer->uniqueID:0;
                    auto *tail=dActor_c::FindWithID(tailId);
                    if(tail && tail->actorID==278){auto *t=static_cast<daKpaTail_c *>(tail);tailState=static_cast<unsigned>(t->mState);tailTimer=t->mTimer;tailFlags=t->mdCcAc_c.hitFlags;tailOther=t->mdCcAc_c.otherOwner;tailX=t->mPosX;tailY=t->mPosY;tailZ=t->mPosZ;tailRadius=t->mdCcAc_c.radius;tailHeight=t->mdCcAc_c.height;tailHeldPlayer=t->mHeldPlayer?t->mHeldPlayer->uniqueID:0;tailHoldCountdown=t->mHoldCountdown;}
                }
                auto *egg=dActor_c::FindWithActorID(9,nullptr);
                auto *mouth=player?reinterpret_cast<dActor_c *>(player->mObjInMouth):nullptr;
                std::fprintf(file,"%llu,%u,%u,%u,%u,%d,%d,%d,%u,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%s,%d,%d,%d,%d,%u,%d,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d,%d,%d,%u,%u,%u,%d,%u,%d\n",
                    static_cast<unsigned long long>(tick),a->uniqueID,a->actorID,a->param1,a->aliveState,
                    a->mPosX,a->mPosY,a->mPosZ,state,health,action,held,spawn0,spawn1,hit,other,hit2,other2,fuse,
                    mouth?mouth->uniqueID:0,egg?egg->uniqueID:0,pc_player_state_name(player),
                    player?player->mPosX:0,player?player->mPosY:0,player?player->mPosZ:0,player?player->mAngleY:0,
                    player?player->mIsNoControl:0,player?player->GetHealth():0,data_0209d660,observed_power_star_total(),tailId,holdState,grabbed,tailState,tailTimer,tailFlags,tailOther,tailX,tailY,tailZ,tailRadius,tailHeight,tailHeldPlayer,tailHoldCountdown,talkStep,playerTalk);
            }
            std::fflush(file);
        }
    }
    if (const char *path=std::getenv("SM64DS_PC_REWARD_CAPTURE")) {
        static FILE *file=std::fopen(path,"w");
        static uint64_t previous=~uint64_t(0);
        const auto tick=ntr::rt_frame();
        if(file && tick>=1500 && previous!=tick) {
            if(previous==~uint64_t(0))std::fputs("tick,id,kind,alive,param,x,y,z,flags,state,death,hit,other,target,payout_index,payout_bits,payload,course_coins,silver_stars,active_star_index,active_star_id,last_hit,tracked_star,player_anim_index,player_anim_file_id,star_id,star_kind,star_home_state,star_talk_step,star_sequence_timer,story_course,save_star_mask,power_star_total,message_active,message_answer,player_noctrl_kind,coin_behavior,coin_timer,coin_no_collision,coin_flags,coin_horz_speed,coin_vert_speed,coin_grounded,coin_floor_y,coin_floor_triangle,coin_floor_slot,coin_wall_triangle,coin_wall_slot\n",file);
            previous=tick;
            // Observe the exact VS sequence used by the original conditional
            // Goomba/marker workers. Story mission selection is a separate value.
            unsigned char current_star=0;
            SIZE_T bytes_read=0;
            const int active_star=(data_0209f344 && data_0209f208<12 &&
                ReadProcessMemory(GetCurrentProcess(),data_0209f344+data_0209f208,
                    &current_star,sizeof(current_star),&bytes_read) && bytes_read==1)
                ? static_cast<int>(current_star) : -1;
            const auto *observed_player=static_cast<Player *>(data_0209f394[0]);
            const unsigned anim_index=observed_player ? observed_player->mCharFileBase+(observed_player->param1&3) : player_animation_entries;
            unsigned short anim_file=0;bytes_read=0;
            const int anim_file_id=(anim_index<player_animation_entries && ReadProcessMemory(GetCurrentProcess(),
                reinterpret_cast<void *>(data_ov002_020ff480[anim_index]),&anim_file,sizeof(anim_file),&bytes_read) &&
                bytes_read==sizeof(anim_file)) ? static_cast<int>(anim_file) : -1;
            unsigned count=0;
            for(auto *a=dActor_c::Next(nullptr);a && count++<4096;a=dActor_c::Next(a)) {
                if(a->actorID!=9 && a->actorID!=10 && a->actorID!=178 && a->actorID!=179 && a->actorID!=180 && a->actorID!=232 && a->actorID!=269 && (a->actorID<200 || a->actorID>202) && (a->actorID<288 || a->actorID>290))continue;
                int state=-1,death=0,index=-1,bits=0,payload=0;
                unsigned hit=0,other=0,target=0,last_hit=0;
                int tracked_star=-1;
                int star_id=-1,star_kind=-1,star_home=-1,star_talk=-1,star_timer=-1;
                if(a->actorID==9) {
                    const auto *e=static_cast<daYegg_c *>(a);
                    state=e->mState;hit=e->mdCcAc_c.hitFlags;other=e->mdCcAc_c.otherOwner;
                    target=e->mTargetId;index=e->mPayoutIdx;payload=e->mParamHigh;
                    for(int i=0;i<5;++i)if(e->mPayoutDone[i])bits|=1<<i;
                }else if(a->actorID==10) {
                    auto *coinSwitch=static_cast<daObjBC_Switch_c *>(a);
                    state=coinSwitch->mPressed;
                    target=coinSwitch->mEventBit;
                    payload=coinSwitch->mCoinTimerSeed;
                    index=coinSwitch->mCoinTimer;
                    bits=coinSwitch->mMeshCollider.IsEnabled();
                }else if(a->actorID>=200 && a->actorID<=202) {
                    const auto *g=static_cast<daKrb_c *>(a);
                    state=g->mState;death=g->mDeathState;hit=g->mdCcAc_c.hitFlags;other=g->mdCcAc_c.otherOwner;
                    payload=g->unk_108;index=g->mCapId;bits=g->mRewardType;target=g->mStarID;
                    last_hit=g->mLastHitFlags;tracked_star=g->mStarTracked;
                }else if(a->actorID==178 || a->actorID==179) {
                    const auto *s=static_cast<daStar_c *>(a);
                    state=s->mState;hit=s->mdCc_c.hitFlags;other=s->mdCc_c.otherOwner;
                    target=s->mMarkerID;payload=s->mStarFlags;
                    star_id=s->mStarID;star_kind=s->mKind;star_home=s->mHomeState;
                    star_talk=s->mTalkStep;star_timer=s->mSeqTimer;
                }else if(a->actorID==180) {
                    const auto *s=static_cast<daStarBase_c *>(a);
                    state=s->mState;target=s->mLinkedStarID;
                }else if(a->actorID==232) {
                    // Fly Guy QA row: state indicates that the recovered state pointer is set;
                    // target=mEatenByYoshi, index=mStateStep, bits=mHitDuringAttack, payload=mCooldown.
                    const auto *c=static_cast<const daPropeller_Heyho_c *>(a);
                    state=c->mCurrentState?1:0;
                    death=c->mDeathState;hit=c->mdCcAc_c.hitFlags;
                    other=c->mdCcAc_c.otherOwner;target=c->mEatenByYoshi;
                    index=c->mStateStep;bits=c->mHitDuringAttack;payload=c->mCooldown;
                }else if(a->actorID==269) {
                    const auto *c=static_cast<daObjMarioCap_c *>(a);
                    state=c->mType;index=c->mTakenStep;payload=c->mModelIndex;
                    hit=c->mdCcAc_c.hitFlags;other=c->mdCcAc_c.otherOwner;
                }
                std::fprintf(file,"%llu,%u,%u,%u,%u,%d,%d,%d,%u,%d,%d,%u,%u,%u,%d,%d,%d,%d,%d,%u,%d,%u,%d,%u,%d",
                    static_cast<unsigned long long>(tick),a->uniqueID,a->actorID,a->aliveState,a->param1,
                    a->mPosX,a->mPosY,a->mPosZ,a->mFlags,state,death,hit,other,target,index,bits,payload,(int)data_0209f358[0],(int)data_0209f310[0],
                    static_cast<unsigned>(data_0209f208),active_star,last_hit,tracked_star,anim_index,anim_file_id);
                const int course=observed_story_course();
                std::fprintf(file,",%d,%d,%d,%d,%d,%d,%u,%u,%u,%u,%u",
                    star_id,star_kind,star_home,star_talk,star_timer,course,
                    course>=0 && course<30 ? data_0209caa0[0x14+course] : 0u,
                    observed_power_star_total(),data_0209d660,data_0209d684,
                    observed_player ? observed_player->mNoCtrlKind : 255u);
                const auto *coin=(a->actorID>=288 && a->actorID<=290)?static_cast<const daCoin_c *>(a):nullptr;
                const bool grounded=coin && coin->mWithMeshClsn.IsOnGround();
                const auto *floor=grounded?static_cast<const dBgPi *>(coin->mWithMeshClsn.GetFloorResult()):nullptr;
                const auto *wall=coin && coin->mWithMeshClsn.IsOnWall()?static_cast<const dBgPi *>(coin->mWithMeshClsn.GetWallResult()):nullptr;
                std::fprintf(file,",%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
                    coin?coin->mBehaviorType:-1,coin?int(coin->mDisappearTimer):-1,
                    coin?int(coin->mNoClsnTimer):-1,coin?int(coin->mCoinFlags):-1,
                    coin?coin->mHorzSpeed:0,coin?coin->mVertSpeed:0,int(grounded),coin?coin->mFloorPosY:0,
                    floor && floor->colliderIdx<24?int(floor->triangleID):-1,floor?int(floor->colliderIdx):-1,
                    wall && wall->colliderIdx<24?int(wall->triangleID):-1,wall?int(wall->colliderIdx):-1);
            }
            std::fflush(file);
        }
    }
    // Optional per-frame observation of real tongue contacts; never changes game state.
    if (const char *path = std::getenv("SM64DS_PC_YOSHI_CAPTURE")) {
        static FILE *file = std::fopen(path, "w");
        static uint64_t previous = ~uint64_t(0);
        const auto tick = ntr::rt_frame();
        auto *p = static_cast<Player *>(data_0209f394[0]);
        if (file && tick != previous && p && tick >= 1500) {
            if (previous == ~uint64_t(0)) std::fputs("tick,state,step,mouth,egg_params,px,py,pz,heading,attack_flags,attack_hit,attack_other,ax,ay,az,radius,height,goomba,gx,gy,gz,gflags,ghit,gother,eaten,egg_id,egg_x,egg_y,egg_z\n",file);
            previous = tick;
            const auto *egg=dActor_c::FindWithActorID(9,nullptr);
            for (dActor_c *a=dActor_c::Next(nullptr);a;a=dActor_c::Next(a)) {
                if(a->actorID<200 || a->actorID>202)continue;
                auto *g=static_cast<daKrb_c *>(a);
                auto &c=p->mAttackClsn;
                auto *mouth=reinterpret_cast<dActor_c *>(p->mObjInMouth);
                std::fprintf(file,"%llu,%s,%u,%u,%u,%d,%d,%d,%d,%u,%u,%u,%d,%d,%d,%d,%d,%u,%d,%d,%d,%u,%u,%u,%u,%u,%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),pc_player_state_name(p),p->mStateStep,mouth?mouth->uniqueID:0,unsigned(p->mEggParams),
                    p->mPosX,p->mPosY,p->mPosZ,p->mAngleY,c.flags,c.hitFlags,c.otherOwner,
                    (int)c.pos.x,(int)c.pos.y,(int)c.pos.z,(int)c.radius,(int)c.height,
                    g->uniqueID,g->mPosX,g->mPosY,g->mPosZ,g->mFlags,g->mdCcAc_c.hitFlags,g->mdCcAc_c.otherOwner,g->mEatenByYoshi,
                    egg?egg->uniqueID:0,egg?egg->mPosX:0,egg?egg->mPosY:0,egg?egg->mPosZ:0);
            }
            std::fflush(file);
        }
    }
    // Optional read-only Fly Guy swallow trace. Keep it separate from the
    // Goomba-specific Yoshi capture so existing QA readers keep their schema.
    if (const char *path = std::getenv("SM64DS_PC_FLYGUY_CAPTURE")) {
        static FILE *file = std::fopen(path, "w");
        static uint64_t previous = ~uint64_t(0);
        const auto tick = ntr::rt_frame();
        auto *p = static_cast<Player *>(data_0209f394[0]);
        if (file && tick != previous && p && tick >= 1500) {
            if (previous == ~uint64_t(0))
                std::fputs("tick,player_state,player_step,player_character,px,py,pz,heading,attack_flags,attack_hit,attack_other,mouth_id,mouth_actor,mouth_flags,fly_uid,fx,fy,fz,fly_flags,fly_hit,fly_other,eaten,death,state_present,fly_step,hit_during_attack,cooldown,can_fire,state_token,anim_frame\n", file);
            previous = tick;
            auto *mouth = reinterpret_cast<dActor_c *>(p->mObjInMouth);
            for (dActor_c *a = dActor_c::Next(nullptr); a; a = dActor_c::Next(a)) {
                if (a->actorID != 232) continue;
                const auto *fly = static_cast<const daPropeller_Heyho_c *>(a);
                const auto &attack = p->mAttackClsn;
                std::fprintf(file, "%llu,%s,%u,%u,%d,%d,%d,%d,%u,%u,%u,%u,%d,%u,%u,%d,%d,%d,%u,%u,%u,%u,%d,%d,%d,%d,%u,%d,%p,%d\n",
                    static_cast<unsigned long long>(tick), pc_player_state_name(p), p->mStateStep,
                    unsigned(p->param1 & 3), p->mPosX, p->mPosY, p->mPosZ, p->mAngleY,
                    attack.flags, attack.hitFlags, attack.otherOwner,
                    mouth ? mouth->uniqueID : 0, mouth ? int(mouth->actorID) : -1,
                    mouth ? mouth->mFlags : 0, fly->uniqueID, fly->mPosX, fly->mPosY, fly->mPosZ,
                    fly->mFlags, fly->mdCcAc_c.hitFlags, fly->mdCcAc_c.otherOwner,
                    unsigned(fly->mEatenByYoshi), fly->mDeathState, fly->mCurrentState != nullptr,
                    fly->mStateStep, fly->mHitDuringAttack, unsigned(fly->mCooldown),
                    fly->mCanSpitFire, static_cast<const void *>(fly->mCurrentState), fly->mModelAnim.currFrame);
            }
            std::fflush(file);
        }
    }
    // Optional read-only trace for both Fly Guy fireball candidates: the
    // dedicated profile 233 and the shared SpawnFireball profile 254. This is intentionally opt-in so normal play never opens a
    // file or pays the actor-list scan cost.
    if (const char *path = std::getenv("SM64DS_PC_FLYGUY_FIRE_CAPTURE")) {
        static FILE *file = std::fopen(path, "w");
        static uint64_t previous = ~uint64_t(0);
        const auto tick = ntr::rt_frame();
        if (file && tick != previous) {
            if (previous == ~uint64_t(0))
                std::fputs("tick,uid,actor_id,alive,x,y,z,heading\n", file);
            previous = tick;
            for (dActor_c *a = dActor_c::Next(nullptr); a; a = dActor_c::Next(a)) {
                if ((a->actorID != 233 && a->actorID != 254) || a->aliveState != 1) continue;
                std::fprintf(file, "%llu,%u,%u,%u,%d,%d,%d,%d\n",
                    static_cast<unsigned long long>(tick), a->uniqueID, unsigned(a->actorID),
                    unsigned(a->aliveState), a->mPosX, a->mPosY, a->mPosZ, a->mAngleY);
            }
            std::fflush(file);
        }
    }
    // Optional per-frame Wario/iron-ball attack diagnostic. This only reads
    // the live colliders; it does not alter collision or gameplay state.
    if (const char *path = std::getenv("SM64DS_PC_IRONBALL_ATTACK_TRACE")) {
        static FILE *file = std::fopen(path, "w");
        static uint64_t previous = ~uint64_t(0);
        const auto tick = ntr::rt_frame();
        auto *p = static_cast<Player *>(data_0209f394[0]);
        if (file && tick != previous && p && data_0209f2f8 == 6 && p->param1 == 2 && tick >= 10000) {
            if (previous == ~uint64_t(0))
                std::fputs("tick,state,step,pchar,px,py,pz,heading,grounded,body_x,body_y,body_z,body_r,body_h,body_flags,body_vuln,body_hit,body_other,attack_x,attack_y,attack_z,attack_r,attack_h,attack_flags,attack_vuln,attack_hit,attack_other,ball_uid,ball_kind,bx,by,bz,ball_flags,ball_vuln,ball_hit,ball_other\n", file);
            previous = tick;
            auto &body = p->mdCcAcPos_c;
            auto &attack = p->mAttackClsn;
            for (dActor_c *a = dActor_c::Next(nullptr); a; a = dActor_c::Next(a)) {
                if (a->actorID != 220 || a->aliveState != 1) continue;
                auto *ball = static_cast<daIbl_c *>(a);
                std::fprintf(file, "%llu,%s,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%u,%d,%d,%d,%d,%d,%u,%u,%u,%u,%u,%u,%d,%d,%d,%u,%u,%u,%u\n",
                    static_cast<unsigned long long>(tick), pc_player_state_name(p), p->mStateStep, p->param1,
                    p->mPosX, p->mPosY, p->mPosZ, p->mAngleY, int(!p->mIsAirborne),
                    body.pos.x, body.pos.y, body.pos.z, body.radius, body.height, body.flags, body.vulnFlags, body.hitFlags, body.otherOwner,
                    attack.pos.x, attack.pos.y, attack.pos.z, attack.radius, attack.height, attack.flags, attack.vulnFlags, attack.hitFlags, attack.otherOwner,
                    ball->uniqueID, ball->mVariant, ball->mPosX, ball->mPosY, ball->mPosZ,
                    ball->mdCcAc_c.flags, ball->mdCcAc_c.vulnFlags, ball->mdCcAc_c.hitFlags, ball->mdCcAc_c.otherOwner);
            }
            std::fflush(file);
        }
    }
    // Optional bounded state sampling for reproducible gameplay checks. It
    // observes actual actors after the frame; normal play never opens a file.
    if(const char *path=std::getenv("SM64DS_PC_MODEL_CACHE_TRACE")) {
        static FILE *file=std::fopen(path,"w");
        static int previousCount=-1,previousLevel=-999;
        const int count=data_0209cef8[0],level=int(data_0209f2f8);
        if(file && (count!=previousCount || level!=previousLevel)) {
            if(previousCount==-1)std::fputs("tick,level,count\n",file);
            std::fprintf(file,"%llu,%d,%d\n",static_cast<unsigned long long>(ntr::rt_frame()),level,count);
            std::fflush(file);previousCount=count;previousLevel=level;
        }
    }
    const char *state_path = std::getenv("SM64DS_PC_STATE_CAPTURE");
    if (state_path && state_path[0]) {
        static FILE *state_file = nullptr;
        static uint64_t last_tick = ~uint64_t(0);
        const uint64_t tick = ntr::rt_frame();
        const char *interval_text = std::getenv("SM64DS_PC_STATE_CAPTURE_INTERVAL");
        const uint64_t requested_interval = interval_text ? std::strtoull(interval_text, nullptr, 10) : 120;
        const uint64_t interval = requested_interval ? requested_interval : 120;
        if (last_tick != tick && (tick == 1 || tick % interval == 0)) {
            last_tick = tick;
            if (!state_file) {
                state_file = std::fopen(state_path, "w");
                if (state_file)
                    std::fprintf(state_file, "tick,level,script_active,stick_x,stick_y,player_x,player_y,player_z,actors,yellow_total,yellow_alive,red_alive,blue_alive,intro_ready,game_stick_magnitude,game_mode,lakitu_alive,lakitu_state,lakitu_timer,lakitu_param,camera_state,camera_flags,camera_look_x,camera_look_y,camera_look_z,camera_x,camera_y,camera_z,player_heading,minimap_pa,minimap_pb,minimap_pc,minimap_pd,minimap_rotate,minimap_hide_target,pause_active,pause_state,pause_next,pause_selection,pause_delay,pause_fullscreen,pc_settings_page,pc_settings_row,output_width,output_height,target_fps,hd_textures,crisp_2d,minimap_enabled,map_opacity,map_scale,map_x,map_y,player_state,player_disabled,player_no_control,player_airborne,player_horz_speed,player_vert_speed,player_attachment,player_state_step,player_state_work,player_state_timer,player_state_flags,player_pre_x,player_pre_y,player_pre_z,game_held,game_pressed,reader_magnitude,reader_angle,control_mode,texture_quality,save_character,selected_character,player_character,player_parameter,player_body_model,player_hat_character,save_status,save_course2_stars,save_course5_coins,power_star_total,story_course,story_star_mask\n");
            }
            if (state_file) {
                unsigned actors = 0, yellow = 0, alive[3] = {};
                dActor_c *lakitu = nullptr;
                unsigned lakitu_alive = 0;
                static FILE *goomba_file=nullptr;
                const char *goomba_path=std::getenv("SM64DS_PC_GOOMBA_CAPTURE");
                if(goomba_path && !goomba_file) {
                    goomba_file=std::fopen(goomba_path,"w");
                    if(goomba_file)std::fputs("tick,id,kind,alive,x,y,z,state,eaten,death,flags\n",goomba_file);
                }
                for (dActor_c *actor = dActor_c::Next(nullptr); actor && actors < 4096;
                     actor = dActor_c::Next(actor)) {
                    ++actors;
                    if(goomba_file && tick%60==0 && actor->actorID>=200 && actor->actorID<=202) {
                        const auto *g=static_cast<const daKrb_c *>(actor);
                        std::fprintf(goomba_file,"%llu,%u,%u,%u,%d,%d,%d,%d,%u,%u,%u\n",
                            static_cast<unsigned long long>(tick),g->uniqueID,g->actorID,g->aliveState,
                            g->mPosX,g->mPosY,g->mPosZ,g->mState,g->mEatenByYoshi,g->mDeathState,g->mFlags);
                    }
                    if (actor->actorID == 0x120) ++yellow;
                    if (actor->actorID >= 0x120 && actor->actorID <= 0x122 && actor->aliveState == 1)
                        ++alive[actor->actorID - 0x120];
                    if (actor->actorID == 235) {
                        lakitu = actor;
                        if (actor->aliveState == 1) ++lakitu_alive;
                    }
                }
                auto *player = static_cast<dActor_c *>(data_0209f394[0]);
                if(goomba_file)std::fflush(goomba_file);
                const ntr::InputState input = ntr::input_state();
                uint32_t intro_flags;
                int16_t game_magnitude;
                std::memcpy(&intro_flags, data_0209caa0 + 8, sizeof(intro_flags));
                std::memcpy(&game_magnitude, data_0209f498 + 8, sizeof(game_magnitude));
                std::fprintf(state_file, "%llu,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%u,%u,%u,%d,%u,%u,%d,%d,%u,%d,%u,%d,%d,%d,%d,%d,%d,%u,%d,%d,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%d,%d",
                             static_cast<unsigned long long>(tick), static_cast<int>(data_0209f2f8),
                             data_0209fc48 ? 1 : 0, static_cast<int>(input.left_x), static_cast<int>(input.left_y),
                             player ? player->mPosX : 0, player ? player->mPosY : 0,
                             player ? player->mPosZ : 0, actors, yellow, alive[0], alive[1], alive[2],
                             (intro_flags & 0x80u) ? 1u : 0u, static_cast<int>(game_magnitude),
                             static_cast<unsigned>(data_0209f2d8), lakitu_alive,
                             pc_lakitu_state_id(lakitu), pc_lakitu_timer(lakitu),
                             lakitu ? lakitu->param1 : 0u,
                             pc_camera_state_id(data_0209f318), data_0209f318 ? data_0209f318->mFlags : 0u,
                             data_0209f318 ? (int)data_0209f318->lookAt.x : 0,
                             data_0209f318 ? (int)data_0209f318->lookAt.y : 0,
                             data_0209f318 ? (int)data_0209f318->lookAt.z : 0,
                             data_0209f318 ? (int)data_0209f318->pos.x : 0,
                             data_0209f318 ? (int)data_0209f318->pos.y : 0,
                             data_0209f318 ? (int)data_0209f318->pos.z : 0,
                             player ? (unsigned)(unsigned short)player->mAngleY : 0u,
                             data_0209f3c4.matrix[0], data_0209f3c4.matrix[1],
                             data_0209f3c4.matrix[2], data_0209f3c4.matrix[3],
                             ntr::video_get_settings().minimap_rotate_with_player ? 1u : 0u,
                             ntr::video_get_settings().minimap_hide_touch_target ? 1u : 0u,
                             (unsigned)data_0209f2c4, (unsigned)data_0209f248,
                             (unsigned)data_0209f1ec, (unsigned)data_0209f2e0,
                             (unsigned)data_0209f300, ntr::video_pause_screen() ? 1u : 0u,
                             pc_pause_settings_page(), pc_pause_settings_row());
                const auto settings = ntr::video_get_settings();
                std::fprintf(state_file, ",%u,%u,%u,%u,%u,%u,%u,%u,%u,%u",
                    settings.width, settings.height, settings.target_fps,
                    settings.texture_quality==ntr::TextureQuality::Upscaled?1u:0u,settings.upscale_2d?1u:0u,
                    settings.minimap?1u:0u,settings.minimap_opacity,settings.minimap_scale,
                    settings.minimap_x,settings.minimap_y);
                const auto *full=static_cast<const Player *>(player);
                uint32_t attachment=0;
                if(full) std::memcpy(&attachment,&full->unk_37c,sizeof(attachment));
                uint16_t game_held=0,game_pressed=0;int16_t reader_magnitude=0,reader_angle=0;
                std::memcpy(&game_held,data_0209f49c,2);std::memcpy(&game_pressed,data_0209f49e,2);
                std::memcpy(&reader_magnitude,data_0209f4a0,2);std::memcpy(&reader_angle,data_0209f4a6,2);
                std::fprintf(state_file,",%s,%u,%u,%u,%d,%d,%u,%u,%u,%u,%u,%d,%d,%d,%u,%u,%d,%d,%u,%u",
                    pc_player_state_name(full),full?full->mIsControlDisabled:0u,
                    full?full->mIsNoControl:0u,full?full->mIsAirborne:0u,
                    full?full->mHorzSpeed:0,full?full->mVertSpeed:0,attachment,
                    full?full->mStateStep:0u,full?full->mStateWork:0u,full?full->mStateTimer:0u,
                    full?full->mStateFlags:0u,full?full->mPreClsnPosX:0,
                    full?full->mPreClsnPosY:0,full?full->mPreClsnPosZ:0,
                    game_held,game_pressed,reader_magnitude,reader_angle,data_0209f4ae[0],static_cast<unsigned>(settings.texture_quality));
                std::fprintf(state_file,",%u,%u,%u,%u,%u,%u,%d,%u,%u,%u,%d,%u\n",data_0209caa0[0x41],data_02092128[0],
                    full?full->mCharacter:255u,full?full->param1:255u,full?full->mBodyModelId:255u,full?full->mHatCharacter:255u,pc_pause_save_status(),
                    static_cast<unsigned>(SaveData::CountStarsCollectedInLevel(2)),static_cast<unsigned>(SaveData::GetCoinRecord(5)),
                    observed_power_star_total(),observed_story_course(),
                    observed_story_course()>=0 && observed_story_course()<30 ? data_0209caa0[0x14+observed_story_course()] : 0u);

                std::fflush(state_file);
                if(auto *gate_player=static_cast<Player *>(player); gate_player && std::getenv("SM64DS_PC_STAR_GATE_TRACE") &&
                   data_0209f2f8==5 && ntr::rt_frame()%120==0) {
                    std::fprintf(stderr,"[native Star Gate player] tick=%llu area=%d prevarea=%u state=%s step=%u kind=%u arg=%d flags=%u target=%d,%d,%d anchor=%d,%d,%d heading=%d moveheading=%d wall=%d,%d,%d pos=%d,%d,%d\n",
                        static_cast<unsigned long long>(ntr::rt_frame()),gate_player->mAreaId,gate_player->mPrevAreaId,
                        pc_player_state_name(gate_player),gate_player->mStateStep,gate_player->mNoCtrlKind,int(gate_player->mStateArg),
                        gate_player->mIsOpeningBigDoor,gate_player->unk_744,gate_player->unk_748,gate_player->unk_74c,
                        gate_player->unk_750,gate_player->unk_754,gate_player->unk_758,gate_player->mAngleY,gate_player->mPrevAngleY,
                        gate_player->mWallNormalX,gate_player->mWallNormalY,gate_player->mWallNormalZ,
                        gate_player->mPosX,gate_player->mPosY,gate_player->mPosZ);
                    for(auto *a=dActor_c::FindWithActorID(354,nullptr);a;a=dActor_c::FindWithActorID(354,a)) {
                        auto *g=static_cast<daStarGate_c *>(a);
                        if(g->param1!=2)continue;
                        std::fprintf(stderr,"[native Star Gate geometry] tick=%llu state=%d areas=%d,%d speed=%d target=%d offset=%d,%d,%d timer=%u\n",
                            static_cast<unsigned long long>(ntr::rt_frame()),g->mState==&daStarGate_c::ST_WAIT?0:g->mState==&daStarGate_c::ST_OPEN_CLOSE?3:9,
                            g->mAngleX,g->mAngleZ,g->mHorzSpeed,g->mTerminalVelocity,g->unk_0a4,g->mVertSpeed,g->unk_0ac,g->mCloseDoorTimer);
                    }
                }
            }
        }
    }
    // Opt-in diagnostic for the original Secret Slide timed surfaces. The
    // matched Player routine starts/stops this same native Timer on types 15/16.
    if (const char *timer_path = std::getenv("SM64DS_PC_SLIDE_TIMER_TRACE")) {
        static FILE *timer_file = nullptr;
        static unsigned long long last_timer_tick = ~0ull;
        const auto tick = ntr::rt_frame();
        if (tick != last_timer_tick && tick % 10 == 0) {
            last_timer_tick = tick;
            if (!timer_file) {
                timer_file = std::fopen(timer_path, "w");
                if (timer_file)
                    std::fputs("tick,level,player_surface,timer_running,timer_started,key_event,elapsed_sec,player_x,player_y,player_z\n", timer_file);
            }
            auto *p = static_cast<Player *>(data_0209f394[0]);
            if (timer_file && p && p->aliveState == 1) {
                auto *timer = reinterpret_cast<Timer *>(data_0209d4c8);
                const unsigned long long elapsed = (static_cast<unsigned long long>(timer->GetTime()) << 6) / 33514000;
                std::fprintf(timer_file, "%llu,%d,%d,%u,%u,%d,%llu,%d,%d,%d\n",
                    tick, int(data_0209f2f8), int(p->mSurfaceType), unsigned(timer->mIsRunning),
                    unsigned(data_ov002_02111184[0]), Event::GetBit(0x1d), elapsed,
                    p->mPosX, p->mPosY, p->mPosZ);
                std::fflush(timer_file);
            }
        }
    }
    if(const char *path=std::getenv("SM64DS_PC_CANNON_CAPTURE")) {
        static FILE *file=nullptr;static uint64_t previous=~uint64_t(0);
        const auto tick=ntr::rt_frame();
        if(tick!=previous && tick%10==0) {
            previous=tick;
            if(!file){file=std::fopen(path,"w");if(file)std::fputs("tick,level,id,kind,variant,state,step,x,y,z,pitch,yaw,hit,other,player_state,player_step,px,py,pz,vy,speed,airborne,control_disabled,camera_state,camera_yaw,camera_pitch\n",file);}
            auto *p=static_cast<Player *>(data_0209f394[0]);
            for(unsigned kind:{207u,208u})for(auto *a=dActor_c::FindWithActorID(kind,nullptr);file && a;a=dActor_c::FindWithActorID(kind,a)) {
                if(a->aliveState!=1)continue;
                auto *c=kind==207?static_cast<daCnn_c *>(a):nullptr;
                auto *b=kind==208?static_cast<daWbm_c *>(a):nullptr;
                const auto *cam=reinterpret_cast<const char *>(data_0209f318);
                short pitch=0;if(cam)std::memcpy(&pitch,cam+0x17e,2);
                std::fprintf(file,"%llu,%d,%u,%u,%u,%d,%u,%d,%d,%d,%d,%d,%u,%u,%s,%u,%d,%d,%d,%d,%d,%u,%u,%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),data_0209f2f8,a->uniqueID,kind,c?unsigned(c->mVariant):unsigned(b->mVariant),c?c->mState:b->mState,c?c->mLoadStep:0,
                    a->mPosX,a->mPosY,a->mPosZ,a->mAngleX,a->mAngleY,c?c->mdCcAc_c.hitFlags:b->mdCcAc_c.hitFlags,c?c->mdCcAc_c.otherOwner:b->mdCcAc_c.otherOwner,
                    pc_player_state_name(p),p?p->mStateStep:0,p?p->mPosX:0,p?p->mPosY:0,p?p->mPosZ:0,p?p->mVertSpeed:0,p?p->mHorzSpeed:0,p?p->mIsAirborne:0,p?p->mIsControlDisabled:0,
                    pc_camera_state_id(data_0209f318),cam?reinterpret_cast<const dCamera_c *>(cam)->mAngleY:0,pitch);
            }
            if(file)std::fflush(file);
        }
    }
    capture_waterbomb_state();
    capture_coin_actors();
    if (const char *path = std::getenv("SM64DS_PC_BUDDY_CAPTURE")) {
        static FILE *file=nullptr;
        static uint64_t previous=~uint64_t(0);
        const auto tick=ntr::rt_frame();
        if(tick!=previous && tick%10==0) {
            previous=tick;
            if(!file) {
                file=std::fopen(path,"w");
                if(file)std::fputs("tick,level,id,kind,param,variant,x,y,z,state,step,opened,shutter,hit,other,message,player_state,no_control,cannon_flags\n",file);
            }
            auto *player=static_cast<Player *>(data_0209f394[0]);
            unsigned cannon_flags=0;std::memcpy(&cannon_flags,data_0209caa0+0x10,4);
            if(file)for(unsigned kind : {181u,14u})
                for(auto *a=dActor_c::FindWithActorID(kind,nullptr);a;a=dActor_c::FindWithActorID(kind,a)) {
                    if(a->aliveState!=1)continue;
                    auto *b=kind==181?static_cast<daRedBombhei_c *>(a):nullptr;
                    auto *s=kind==14?static_cast<daObjCannonShutter_c *>(a):nullptr;
                    if(s && std::getenv("SM64DS_PC_MOVING_TRACE")) {
                        static unsigned probes=0;
                        if(probes++<6) {
                            auto &mesh=s->mMeshCollider;
                            auto **vt=*reinterpret_cast<void ***>(&mesh);
                            std::fprintf(stderr,"[moving instance] id=%u vptr=%p slot=%u scale=%d mat=%d,%d,%d inv=%d,%d,%d\n",
                                a->uniqueID,vt,mesh.slotIdx,mesh.scale,mesh.mat.t.x,mesh.mat.t.y,mesh.mat.t.z,
                                mesh.invScaledMat.t.x,mesh.invScaledMat.t.y,mesh.invScaledMat.t.z);
                            for(unsigned i=0;i<12;++i)std::fprintf(stderr,"[moving slot] %u %p\n",i,vt[i]);
                        }
                    }
                    std::fprintf(file,"%llu,%d,%u,%u,%u,%u,%d,%d,%d,%d,%u,%u,%u,%u,%u,%u,%s,%u,%u\n",
                        static_cast<unsigned long long>(tick),data_0209f2f8,a->uniqueID,kind,a->param1,
                        a->mAngleX&255,a->mPosX,a->mPosY,a->mPosZ,b?b->mState:-1,
                        b?b->mCutsceneStep:s->mOpenPhase,b?b->mCannonOpened:s->mCannonOpen,
                        b?b->mShutterID:0,b?b->mdCcAc_c.hitFlags:0,b?b->mdCcAc_c.otherOwner:0,
                        data_0209d660,pc_player_state_name(player),player?player->mIsNoControl:0,cannon_flags);
                }
            if(file)std::fflush(file);
        }
    }
    if (const char *path = std::getenv("SM64DS_PC_RABBIT_CAPTURE")) {
        static FILE *file=nullptr;
        static uint64_t previous=~uint64_t(0);
        const auto tick=ntr::rt_frame();
        if(tick!=previous && tick%10==0) {
            previous=tick;
            if(!file) {
                file=std::fopen(path,"w");
                if(file)std::fputs("tick,flags1,flags2,rabbits,unique,param,rabbit_id,state,disabled,eaten,grab,talk,x,y,z,collision,other,key_alive,key_unique,key_talk,key_source,player_state\n",file);
            }
            daMip_c *rabbit=nullptr;unsigned count=0;
            for(auto *a=dActor_c::FindWithActorID(187,nullptr);a;a=dActor_c::FindWithActorID(187,a)) {
                if(a->aliveState!=1)continue;
                ++count;auto *r=static_cast<daMip_c *>(a);
                if(!rabbit || r->mRabbitId==7)rabbit=r;
            }
            auto *key=static_cast<daObj_Mip_Key_c *>(dActor_c::FindWithActorID(229,nullptr));
            auto *player=static_cast<Player *>(data_0209f394[0]);
            unsigned flags1=0,flags2=0;
            std::memcpy(&flags1,data_0209caa0+4,4);std::memcpy(&flags2,data_0209caa0+8,4);
            if(file) {
                std::fprintf(file,"%llu,%08x,%08x,%u,%u,%u,%d,%d,%u,%u,%u,%u,%d,%d,%d,%08x,%u,%u,%u,%d,%d,%s\n",
                    static_cast<unsigned long long>(tick),flags1,flags2,count,
                    rabbit?rabbit->uniqueID:0,rabbit?rabbit->param1:0,rabbit?rabbit->mRabbitId:-1,
                    pc_rabbit_state_id(rabbit),rabbit?rabbit->mIsDisabled:0,rabbit?rabbit->mEatenByYoshi:0,
                    rabbit?rabbit->unk_426:0,rabbit?rabbit->mTalkState:0,
                    rabbit?rabbit->mPosX:0,rabbit?rabbit->mPosY:0,rabbit?rabbit->mPosZ:0,
                    rabbit?rabbit->mdCcAc_c.hitFlags:0,rabbit?rabbit->mdCcAc_c.otherOwner:0,
                    key&&key->aliveState==1?1u:0u,key?key->uniqueID:0,key?key->mTalkState:-1,key?key->unk_190:0,
                    player?pc_player_state_name(player):"none");
                std::fflush(file);
            }
        }
    }
    // Read-only library approach diagnostics; never call door eligibility helpers
    // here because those belong to the original actor's behavior dispatch.
    if (const char *path = std::getenv("SM64DS_PC_MERRY_TRACE")) {
        static FILE *file=nullptr;
        static uint64_t previous=~uint64_t(0);
        const auto tick=ntr::rt_frame();
        if(data_0209f2f8==12 && tick!=previous && tick%5==0) {
            previous=tick;
            if(!file) {
                std::string name=std::string(path)+".doors.csv";
                file=std::fopen(name.c_str(),"w");
                if(file)std::fputs("tick,waypoint,uid,area,x,y,z,relative_x,relative_y,relative_z,door_yaw,door_state,player_x,player_y,player_z,player_yaw,player_state,camera_angle,wall_x,wall_y,wall_z,ground_y\n",file);
            }
            auto *p=static_cast<Player *>(data_0209f394[0]);
            if(file && p)for(auto *a=dActor_c::FindWithActorID(353,nullptr);a;a=dActor_c::FindWithActorID(353,a)) {
                if(a->aliveState!=1 || std::abs(double(a->mPosX)-p->mPosX)>600*4096.0 || std::abs(double(a->mPosZ)-p->mPosZ)>600*4096.0)continue;
                auto *d=static_cast<daDoor_c *>(a);
                std::fprintf(file,"%llu,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%p,%d,%d,%d,%d,%s,%d,%d,%d,%d,%d\n",
                    static_cast<unsigned long long>(tick),replay_course_route_waypoint,a->uniqueID,unsigned(a->mAreaId),
                    a->mPosX,a->mPosY,a->mPosZ,d->mScaleX,d->mScaleY,d->mScaleZ,d->mAngleY,d->mState,
                    p->mPosX,p->mPosY,p->mPosZ,p->mAngleY,pc_player_state_name(p),GetAngleToCamera(0),
                    p->mWallNormalX,p->mWallNormalY,p->mWallNormalZ,p->mGroundY);
            }
            if(file)std::fflush(file);
        }
    }
    // Optional read-only Lakitu/intro gate trace for first-file route work.
    // Keep it separate from the broad state CSV so existing consumers retain
    // their schema. This records the save gate and native actor state together.
    if (const char *path = std::getenv("SM64DS_PC_LAKITU_CAPTURE")) {
        static FILE *file = nullptr;
        static uint64_t previous = ~uint64_t(0);
        const uint64_t tick = ntr::rt_frame();
        if (tick != previous && tick % 10 == 0) {
            previous = tick;
            if (!file) {
                file = std::fopen(path, "w");
                if (file) std::fputs("tick,flags2,lakitu_alive,lakitu_state,lakitu_timer,param,x,y,z,hidden,variant,player_x,player_y,player_z,player_state,no_control,player_angle,door_dx,door_dy,door_dz,door_angle,door_state,music_volume,message_volume,door_countdown\n", file);
            }
            if (file) {
                dActor_c *lakitu = nullptr;
                for (dActor_c *actor = dActor_c::Next(nullptr); actor; actor = dActor_c::Next(actor))
                    if (actor->actorID == 235) { lakitu = actor; break; }
                auto *npc = static_cast<daC_Jugem_c *>(lakitu);
                auto *player = static_cast<Player *>(data_0209f394[0]);
                daDoor_c *door = nullptr;
                double nearest = 1e100;
                if (player) for (auto *actor = dActor_c::FindWithActorID(353, nullptr);
                    actor; actor = dActor_c::FindWithActorID(353, actor)) {
                    const double dx = double(actor->mPosX) - player->mPosX;
                    const double dz = double(actor->mPosZ) - player->mPosZ;
                    if (dx * dx + dz * dz < nearest) {
                        nearest = dx * dx + dz * dz;
                        door = static_cast<daDoor_c *>(actor);
                    }
                }
                uint32_t flags2 = 0;
                std::memcpy(&flags2, data_0209caa0 + 8, sizeof(flags2));
                std::fprintf(file, "%llu,%08x,%u,%d,%d,%u,%d,%d,%d,%u,%d,%d,%d,%d,%s,%u,%d,%d,%d,%d,%d,%p,%d,%d,%u\n",
                    static_cast<unsigned long long>(tick), flags2,
                    lakitu && lakitu->aliveState == 1 ? 1u : 0u,
                    pc_lakitu_state_id(lakitu), pc_lakitu_timer(lakitu),
                    lakitu ? lakitu->param1 : 0u,
                    lakitu ? lakitu->mPosX : 0, lakitu ? lakitu->mPosY : 0,
                    lakitu ? lakitu->mPosZ : 0, npc ? npc->mHidden : 0,
                    npc ? npc->mVariant : -1,
                    player ? player->mPosX : 0, player ? player->mPosY : 0,
                    player ? player->mPosZ : 0,
                    player ? pc_player_state_name(player) : "none",
                    player ? player->mNoCtrlKind : 0u,
                    player ? player->mAngleY : 0,
                    door ? door->mScaleX : 0, door ? door->mScaleY : 0,
                    door ? door->mScaleZ : 0, door ? door->mAngleY : 0,
                    door ? door->mState : nullptr, data_0209b490, data_0209b49c,
                    data_ov100_02148708[0]);
                std::fflush(file);
            }
        }
    }
    if (trace_enabled() && (frame == 1 || frame % 120 == 0)) {
        auto *fader = data_0209f5bc;
        std::fprintf(stderr, "[script progress] tick=%llu script=%p movie_frame=%u fade=%d speed=%d pending_level=%d current_level=%d\n",
                     static_cast<unsigned long long>(frame), data_0209fc48,
                     static_cast<unsigned>(data_0209b274),
                     fader ? static_cast<int>(fader->currInterp) : -1,
                     fader ? static_cast<int>(fader->speed) : 0,
                     static_cast<int>(data_02092110), static_cast<int>(data_0209f2f8));
    }
    return true;
}

static void report_player_animation()
{
    unsigned char snapshot[0x740]={};SIZE_T read=0;
    if(!ReadProcessMemory(GetCurrentProcess(),data_0209f394[0],snapshot,sizeof(snapshot),&read) || read!=sizeof(snapshot))return;
    auto word=[&](unsigned offset) { unsigned value;std::memcpy(&value,snapshot+offset,4);return value; };
    const unsigned animation=word(0x63c)+(word(8)&3);
    std::fprintf(stderr,"[sm64ds] animation snapshot tick=%llu player=%p char=%u animation=%u held=%08x flags=%u/%u/%u/%u\n",
        static_cast<unsigned long long>(ntr::rt_frame()),data_0209f394[0],word(8),animation,word(0x358),
        snapshot[0x6f9],snapshot[0x6fb],snapshot[0x6fd],snapshot[0x6ff]);
    if(animation<player_animation_entries) {
        unsigned handle[2]={};read=0;
        ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void *>(data_ov002_020ff480[animation]),handle,sizeof(handle),&read);
        std::fprintf(stderr,"[sm64ds] animation handle=%08x fileID/ref=%08x file=%08x\n",data_ov002_020ff480[animation],handle[0],handle[1]);
    }
    for(unsigned i=0;i<4;++i) {
        unsigned model[0x78/4]={};read=0;
        if(!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void *>(word(0xdc+i*4)),model,sizeof(model),&read) || read!=sizeof(model))continue;
        unsigned header[6]={};read=0;
        ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void *>(model[0x60/4]),header,sizeof(header),&read);
        std::fprintf(stderr,"[sm64ds] model%u=%08x BCA=%08x frame=%08x other=%08x bones=%08x header=%08x/%08x/%08x/%08x/%08x/%08x\n",
            i,word(0xdc+i*4),model[0x60/4],model[0x58/4],model[0x64/4],model[0x10/4],header[0],header[1],header[2],header[3],header[4],header[5]);
    }
}
static LONG WINAPI report_unhandled_exception(EXCEPTION_POINTERS *exception)
{
    const char *crash_trace = std::getenv("SM64DS_PC_CRASH_TRACE");
    if ((trace_enabled() || (crash_trace && crash_trace[0] == '1')) && exception && exception->ExceptionRecord &&
        exception->ContextRecord) {
        const CONTEXT *context = exception->ContextRecord;
        const uintptr_t module_base = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
        std::fprintf(stderr,
                     "[sm64ds] unhandled exception: code=%08lx address=%p "
                     "module=%08lx EIP=%08lx RVA=%08lx ESP=%08lx "
                     "EAX=%08lx EBX=%08lx ECX=%08lx EDX=%08lx "
                     "EBP=%08lx ESI=%08lx EDI=%08lx\n",
                     exception->ExceptionRecord->ExceptionCode,
                     exception->ExceptionRecord->ExceptionAddress,
                     static_cast<unsigned long>(module_base),
                     context->Eip,
                     static_cast<unsigned long>(context->Eip - module_base),
                     context->Esp, context->Eax, context->Ebx,
                     context->Ecx, context->Edx, context->Ebp,
                     context->Esi, context->Edi);
        std::fflush(stderr);
        unsigned char code[24] = {};
        SIZE_T bytes_read = 0;
        std::fprintf(stderr, "[sm64ds] fault bytes:");
        if (context->Eip >= 8 && ReadProcessMemory(GetCurrentProcess(),
                reinterpret_cast<const void *>(context->Eip - 8), code,
                sizeof(code), &bytes_read)) {
            for (SIZE_T i = 0; i < bytes_read; ++i)
                std::fprintf(stderr, " %02x", static_cast<unsigned>(code[i]));
        } else {
            std::fprintf(stderr, " unavailable");
        }
        std::fputc('\n', stderr);
        std::fprintf(stderr,
                     "[sm64ds] x86 regs EAX=%08lx EBX=%08lx ECX=%08lx EDX=%08lx ESI=%08lx EDI=%08lx EBP=%08lx ESP=%08lx EFLAGS=%08lx\n",
                     context->Eax, context->Ebx, context->Ecx, context->Edx,
                     context->Esi, context->Edi, context->Ebp, context->Esp,
                     context->EFlags);
        // Frame pointers are retained by the host build. Read defensively so a
        // damaged stack cannot fault the exception reporter itself.
        uintptr_t caller_frame=context->Ebp;
        for(unsigned depth=0;depth<16 && caller_frame;++depth) {
            uint32_t words[6]={};SIZE_T read=0;
            if(!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void *>(caller_frame),
                                  words,sizeof(words),&read) || read!=sizeof(words))break;
            std::fprintf(stderr,"[sm64ds] frame%u fp=%08lx return=%08lx RVA=%08lx args=%08lx,%08lx,%08lx,%08lx\n",
                depth,static_cast<unsigned long>(caller_frame),static_cast<unsigned long>(words[1]),
                static_cast<unsigned long>(words[1]-module_base),
                static_cast<unsigned long>(words[2]),static_cast<unsigned long>(words[3]),
                static_cast<unsigned long>(words[4]),static_cast<unsigned long>(words[5]));
            if(words[0]<=caller_frame || words[0]-caller_frame>0x100000)break;
            caller_frame=words[0];
        }
        const uint32_t *stack = reinterpret_cast<const uint32_t *>(context->Esp);
        report_player_animation();
        std::fprintf(stderr, "[sm64ds] exception stack:");
        for (unsigned i = 0; i < 8; ++i)
            std::fprintf(stderr, " %08lx", static_cast<unsigned long>(stack[i]));
        std::fputc('\n', stderr);
        const uint32_t *frame = reinterpret_cast<const uint32_t *>(context->Ebp - 0x60);
        std::fprintf(stderr, "[sm64ds] exception frame (-60..+0c):");
        for (unsigned i = 0; i < 28; ++i)
            std::fprintf(stderr, " %08lx", static_cast<unsigned long>(frame[i]));
        std::fputc('\n', stderr);
        std::fflush(stderr);
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

static void trace(const char *message)
{
    if (trace_enabled()) {
        std::fprintf(stderr, "[sm64ds] %s\n", message);
        std::fflush(stderr);
    }
}

static void run_game()
{
    trace("game entry");
    _ZN4Heap18InitializeRootHeapEv();
    _ZN4Heap9SetNodeIDEj(data_020a0e9c, 1);
    trace("root heap initialized");
    func_0201a054();
    trace("ARM9 initialization returned; entering main scene");
    func_020197b8();
    trace("main scene returned");
}

static uint64_t runtime_frame_limit()
{
    const char *value = std::getenv("SM64DS_PC_MAX_FRAMES");
    if (!value || !value[0]) return 0;
    char *end = nullptr;
    const unsigned long long parsed = std::strtoull(value, &end, 10);
    return end != value && *end == '\0' ? static_cast<uint64_t>(parsed) : 0;
}

static bool copy_path(char *destination, size_t capacity, const char *source)
{
    if (!destination || capacity == 0 || !source || !source[0]) return false;
    const size_t length = std::strlen(source);
    if (length >= capacity) return false;
    std::memcpy(destination, source, length + 1);
    return true;
}

static bool executable_directory(char *directory, size_t capacity)
{
    trace("ROM path lookup: get executable path");
    if (!directory || capacity == 0) return false;
    const DWORD length = GetModuleFileNameA(nullptr, directory,
                                             static_cast<DWORD>(capacity));
    trace("ROM path lookup: executable path returned");
    if (!length || length >= capacity) return false;
    char *slash = std::strrchr(directory, '\\');
    if (!slash) slash = std::strrchr(directory, '/');
    if (!slash) return false;
    *slash = '\0';
    trace("ROM path lookup: executable directory found");
    return true;
}

static bool find_rom_path(int argc, char **argv, char *rom_path,
                          size_t capacity)
{
    if (!rom_path || capacity == 0) return false;
    rom_path[0] = '\0';
    if (argc > 1 && argv[1] && argv[1][0])
        return copy_path(rom_path, capacity, argv[1]);
    const char *environment_path = std::getenv("SM64DS_ROM");
    if (environment_path && environment_path[0])
        return copy_path(rom_path, capacity, environment_path);

    trace("ROM path lookup: search beside executable");
    char directory[MAX_PATH] = {};
    if (!executable_directory(directory, sizeof(directory))) return false;
    WIN32_FIND_DATAA entry{};
    char pattern[MAX_PATH] = {};
    const int pattern_length = std::snprintf(pattern, sizeof(pattern), "%s\\*.nds",
                                               directory);
    if (pattern_length < 0 || static_cast<size_t>(pattern_length) >= sizeof(pattern))
        return false;
    trace("ROM path lookup: enumerate NDS files");
    HANDLE search = FindFirstFileA(pattern, &entry);
    trace("ROM path lookup: enumeration returned");
    if (search == INVALID_HANDLE_VALUE) return false;
    bool found = false;
    do {
        if (!(entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            const int path_length = std::snprintf(rom_path, capacity, "%s\\%s",
                                                   directory, entry.cFileName);
            found = path_length >= 0 && static_cast<size_t>(path_length) < capacity;
            break;
        }
    } while (FindNextFileA(search, &entry));
    FindClose(search);
    if (found) trace("ROM path lookup: selected ROM path");
    return found;
}


int main(int argc, char **argv)
{
    // Reserve the DS address ranges before reading the ROM. The ROM buffer's
    // host allocation can otherwise occupy 0x02000000, where ARM9 data objects
    // from the native game's fixed-address tables are expected to live.
    if (!ntr::io_init()) {
        trace("host MMIO initialization failed");
        return 2;
    }
    SetUnhandledExceptionFilter(report_unhandled_exception);
    trace("process start");
    trace("host MMIO initialized");
    char rom_path[MAX_PATH] = {};
    const bool has_rom_path = find_rom_path(argc, argv, rom_path,
                                             sizeof(rom_path));
    trace("ROM path lookup: completed");
    if (!has_rom_path) {
        MessageBoxA(nullptr,
                    "Place the European Mario 64 DS .nds ROM beside sm64ds_pc.exe, "
                    "or launch with the ROM path as the first argument.",
                    "Mario 64 DS - ROM required", MB_OK | MB_ICONERROR);
        return 4;
    }
    if (trace_enabled()) {
        std::fprintf(stderr, "[sm64ds] mounting ROM: %s\n", rom_path);
        std::fflush(stderr);
    }
    if (!ntr::fs_mount_rom(rom_path, true)) {
        trace("ROM mount failed");
        MessageBoxA(nullptr,
                    "The ROM could not be mounted. Check that the supplied .nds "
                    "file is a valid Mario 64 DS image.",
                    "Mario 64 DS - ROM error", MB_OK | MB_ICONERROR);
        return 5;
    }
    trace("ROM mounted");

    // Keep runtime-generated files and optional texture replacements beside
    // the distributed executable. The ROM has already been opened through its
    // explicit path, so startup no longer depends on the source checkout's cwd.
    char app_directory[MAX_PATH] = {};
    if (executable_directory(app_directory, sizeof(app_directory)))
        SetCurrentDirectoryA(app_directory);

    trace("opening game window");
    if (!ntr::video_open("Super Mario 64 DS - Native PC")) {
        trace("game window creation failed");
        return 3;
    }
    trace("game window opened; starting frame runtime");
    ntr::audio_open();
    // Native playback replaces the DS driver startup, but the game's original
    // distance policy still needs its default preset. Later retail preset
    // changes remain authoritative; do not reset these values per frame.
    func_02048fd4(0);
    if(std::getenv("SM64DS_PC_AUDIO_TRACE"))std::fprintf(stderr,
        "[native sound range] initialized preset=0 near=%u far=%u\n",
        unsigned(data_02099fa8),unsigned(data_02099fac));

    if(const char *test=std::getenv("SM64DS_PC_TEST_AUDIO_ABI"))if(!std::strcmp(test,"1")){
        int waiting=-1,finished=-1;
        if(ntr::audio_ready()){
            data_0209b490=0;data_0209b49c=0;
            waiting=_ZN5Sound7PlaySubEjjj5Fix12IiEb(0,127,0,0x15666,1);
            data_0209b490=127<<12;
            finished=_ZN5Sound7PlaySubEjjj5Fix12IiEb(0,127,0,0x15666,1);
        }
        const bool ok=waiting==0 && finished==1;
        std::fprintf(stderr,"[native audio ABI] waiting=%d finished=%d expected=0,1 result=%s\n",waiting,finished,ok?"PASS":"FAIL");
        ntr::audio_close();ntr::video_close();ExitProcess(ok?0:10);
    }

    ntr::rt_run(run_game, trace_script_progress, runtime_frame_limit(), pc_stage_graph_prepare);
    trace("frame runtime returned");
    ntr::audio_close();
    trace("closing game window");
    ntr::video_close();
    trace("game window closed");
    // The game replaces global delete with its game-heap allocator after
    // startup, while process-global host objects retain CRT allocations.
    // Returning from main runs their C++ destructors through the replaced
    // delete path, so terminate after closing the native window and let the
    // operating system reclaim process-owned resources.
    trace("terminating process after native shutdown");
    ExitProcess(0);
}




