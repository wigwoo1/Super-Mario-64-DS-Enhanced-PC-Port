#include "hal/stage_graph_state.h"
#include "hal/snowball_replay_pilot.h"
#include "dScStage_c.h"
#include "ntr/video.h"
#include "ntr/input.h"
#include "ntr/gpu.h"
#include "ntr/gx.h"
#include "ntr/rt.h"
#include "ntr/audio.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#if defined(SM64DS_GAME_TARGET)
#include "Timer.h"
#include "Event.h"
#include <algorithm>
#include "hal/dsmt_scene.h"
#include "hal/wanted_pause_settings.h"
#include "hal/touch_menu_navigation.h"
#include "hal/pc_pause_settings_state.h"
#include "dScMgLuigi_c.h"
#include "dScMgFlower_c.h"
#include "dScMgCoin_c.h"
#include "dScMgPanel_c.h"
#include "dScMgCup_c.h"
#include "dScMgRoulette_c.h"
#include "dScMgSlot1_c.h"
#include "dScMgSlot3_c.h"
#include "dScMgSnowball_c.h"
#include "dScMgPachinko_c.h"
#include "dScMgPachinko2_c.h"
#include "dScMgAmida_c.h"
#include "dScMgTeresa_c.h"
#include "dScMgMemory_c.h"
#include "dScMgMemory2_c.h"
#include "dScMgCard_c.h"
#include "dScMgBSC_c.h"
#include "dScMgMCarlo_c.h"
#include "dScMgMCarlo2_c.h"
#include "dScMgTrampoline_c.h"
#include "dScMgTrampoline2_c.h"
#include "dScMgJump_c.h"
#include "dScMgJump2_c.h"
extern unsigned char gTouchHeld[], gTouchEdge[], gTouchX[][4], gTouchY[][4], gActivePlayerSlot;
extern "C" int data_ov006_02140308;
extern "C" int data_ov006_02140304;
extern "C" int data_ov006_02140328;
extern "C" int data_ov006_0213af80[2];
extern "C" int data_ov006_0213af90[2];
extern "C" int data_ov006_02140418;
extern "C" int data_ov006_02140428;
extern "C" int data_ov006_02140434;
extern "C" int func_ov006_020c4710(void *);
extern "C" void pc_mg_dMgJump3DMario_c_StateMove(void *);
extern "C" void pc_mg_dMgJump3DMario_c_StateHold(void *);
extern "C" int data_ov006_02140830;
extern "C" int data_ov006_0213b0f0;
extern "C" dMgMCarlo2CardObj_c *data_ov006_0214257c;
extern "C" s16 data_ov006_0213d6f8;
extern "C" int data_ov006_0213d700;
extern "C" int data_ov006_0213d6fc;
extern "C" s16 data_ov006_02142560;
extern "C" s16 data_ov006_02142564;
extern "C" dMgMCarloCardObj_c *data_ov006_02142500;
extern "C" int data_ov006_0213d570;
extern "C" int data_ov006_0213d574;
extern "C" int data_ov006_0213d564;
#include "dScMgBomroom_c.h"
#include "dScMgCurling_c.h"
#include "dScMgCurling2_c.h"
#include "Player.h"
extern "C" dScMgBase_c::graphCallback_c data_ov004_020beb74;
extern "C" int pc_pause_settings_page();
extern "C" int pc_pause_settings_row();
extern "C" int func_ov004_020adbc0();
extern "C" int func_ov004_020adc1c();
#endif

#if defined(SM64DS_GAME_TARGET)
bool pc_minimap_hud_art_prepare();
#endif

extern "C" {
PcStageGraphState data_0209f3c4 = {};
extern void *data_0209d4a8;
extern unsigned char data_0209f2c4;
extern unsigned char data_0208ee00;
#if defined(SM64DS_GAME_TARGET)
extern void *data_0209f394[];
extern unsigned char data_0209f294,data_0209f20c;
extern unsigned char data_0209d660;
extern void *data_0209fc48;
extern unsigned char data_0209f2d8;
extern unsigned char data_02088610[],data_02087740[],data_02087c00[],data_02088fb8[];
extern unsigned char data_0209f250;
extern signed char data_0209f2f4;
extern short data_0209f358[];
extern unsigned char NumStars(void);
extern short data_02092144[];
extern unsigned char data_0209d4c8[],data_ov002_02111184[];
extern signed char data_0209f2f8;
// The C IRQ/OAM shards use cdecl tables. The minigame registry is a real
// native C++ object, whose virtual methods require the MSVC thiscall ABI.
extern signed char data_0208e42c;
extern int data_0209b490;
int pc_minigame_graph_dispatch(void *object, int slot, int *result)
{
    if(object != &data_ov004_020beb74) return 0;
    switch(slot) {
    case 0: *result=data_ov004_020beb74.GraphCallback0();break;
    case 1: *result=data_ov004_020beb74.GraphCallback1();break;
    case 2: *result=data_ov004_020beb74.GraphCallback2();break;
    case 3: *result=data_ov004_020beb74.GraphCallback3();break;
    default: return 0;
    }
    return 1;
}
#endif
int pc_stage_graph_apply(void *self)
{
    return static_cast<dScStage_c *>(self)->GraphCallback2();
}
#if defined(SM64DS_GAME_TARGET)
int pc_stage_graph_draw_particles(void *self)
{
    // Restore the original slot1 worker in the game's graphics phase, before
    // SWAP_BUFFERS. before_present() can repeat at120/240Hz and is too late.
    return static_cast<dScStage_c *>(self)->GraphCallback1();
}
#endif
void pc_stage_graph_prepare()
{
#if defined(SM64DS_GAME_TARGET)
    const bool title_menu = pc_dsmt_active();
    ntr::gpu_set_menu_scene(title_menu);
    // A message can close after its final update or while changing scenes.
    // Do not leave the last observed dialogue card latched once the original
    // message state is inactive, including when the title takes over.
    if (title_menu || data_0209d660==0)
        ntr::video_set_dialogue_card_active(false);
#endif
    // The fiber runtime does not execute the ARM VBlank IRQ dispatcher.
    // Upload this active Stage callback's latest transform before scanout.
    const bool active = data_0209d4a8 == &data_0209f3c4;
    bool gameplay_overlay=active;
#if defined(SM64DS_GAME_TARGET)
    // The original movie mode spans the castle ending and credits. The two
    // arena flight scripts start before that mode is enabled.
    const bool ending_movie=data_0209f2d8==2;
    const bool ending_flight=data_0209fc48==data_02088610 || data_0209fc48==data_02087740;
    static bool credits_started=false;
    credits_started=ending_movie && (credits_started || data_0209fc48==data_02087c00 ||
                                    data_0209fc48==data_02088fb8);
    ntr::video_set_credits_active(active && credits_started);
    ntr::video_set_course_clear_active(active && !title_menu && data_0209f20c!=0);
    gameplay_overlay=active && !ending_movie && !ending_flight;
#endif
    if(!gameplay_overlay)ntr::video_set_cannon_sight(false);
    ntr::video_set_minimap_gameplay(gameplay_overlay);
#if defined(SM64DS_GAME_TARGET)
    const unsigned player_slot=data_0209f250<4?data_0209f250:0;
    const int coin_count=data_0209f358[player_slot];
    const int life_count=data_0209f2f4;
    const auto *hud_player=static_cast<const Player *>(data_0209f394[player_slot]);
    const bool hud_ready=gameplay_overlay && hud_player && pc_minimap_hud_art_prepare();
    ntr::video_set_minimap_counters(hud_ready,NumStars(),
        unsigned(coin_count<0?0:coin_count),unsigned(life_count<0?0:life_count),
        unsigned((data_02092144[player_slot]>>8)&255),hud_player?hud_player->mCharacter:3);
    unsigned timer_hundredths=0;
    const bool slide_timer=gameplay_overlay && data_0209f2f8==29 &&
        data_ov002_02111184[0]!=0 && Event::GetBit(0x1d)==0;
    if(slide_timer) {
        auto *timer=reinterpret_cast<Timer *>(data_0209d4c8);
        const unsigned long long ds_ticks=static_cast<unsigned long long>(timer->GetTime())<<6;
        const unsigned long long seconds=ds_ticks/33514000;
        const unsigned long long centiseconds=(ds_ticks/33514)%1000/10;
        timer_hundredths=unsigned(seconds*100+centiseconds);
        timer_hundredths=std::min(timer_hundredths,599999u);
    }
    ntr::video_set_minimap_timer(slide_timer,timer_hundredths);
#else
    ntr::video_set_minimap_counters(false,0,0,0);
    ntr::video_set_minimap_timer(false,0);
#endif
    const bool paused = active && data_0209f2c4 != 0;
    bool custom_settings = false;
#if defined(SM64DS_GAME_TARGET)
    custom_settings = pc_pause_settings_page() != 0;
#endif
    bool wanted_settings=false;
#if defined(SM64DS_GAME_TARGET)
    wanted_settings=pc_wanted_settings_page()!=0;
#endif
    ntr::video_set_pause_screen(paused || wanted_settings,custom_settings);
    bool music_paused=paused || wanted_settings;
#if defined(SM64DS_GAME_TARGET)
    if(data_0209d4a8==&data_ov004_020beb74) {
        const auto *scene=data_ov004_020beb74.mScene;
        music_paused=scene && scene->mMenuOpen;
    }
#endif
    ntr::audio_set_pause_menu(music_paused,ntr::video_get_settings().pause_music_rec_room);
#if defined(SM64DS_GAME_TARGET)
    ntr::video_set_minimap_editor(paused && pc_pause_settings_page()==6,pc_pause_settings_row());
#endif
    if (active || paused) {
        bool menu_context=paused;
#if defined(SM64DS_GAME_TARGET)
        const auto *player=static_cast<const Player *>(data_0209f394[0]);
        menu_context=menu_context || data_0209f294 || data_0209f20c || data_0209fc48 ||
            (player && (player->mIsNoControl || player->mIsControlDisabled));
#endif
        ntr_input_set_menu_navigation(menu_context ? 1 : 0);
    }
    if (active) {
        pc_stage_graph_apply(&data_0209f3c4);
#if defined(SM64DS_GAME_TARGET)
        if(const char *prefix=std::getenv("SM64DS_PC_DSMT_DUMP")) if(ntr::rt_frame()==2400) {
            extern unsigned char data_0209e660;
            extern unsigned int data_0209e674[],data_0209ea74[];
            extern int data_0209e664,data_0209e670;
            char path[2048];static ntr::Framebuffer frame;
            ntr::ppu_scanout(ntr::ENGINE_B,frame,true,0x0b);
            std::snprintf(path,sizeof(path),"%s-game-bg.bmp",prefix);ntr::ppu_write_bmp(path,frame);
            ntr::ppu_scanout_obj(ntr::ENGINE_B,frame);
            std::snprintf(path,sizeof(path),"%s-game-obj.bmp",prefix);ntr::ppu_write_bmp(path,frame);
            std::snprintf(path,sizeof(path),"%s-game-oam.bin",prefix);
            if(FILE *out=std::fopen(path,"wb")) {
                std::fwrite(data_0209e674,1,0x400,out);std::fwrite(data_0209ea74,1,0x400,out);
                std::fwrite(reinterpret_cast<void*>(0x07000000),1,0x800,out);std::fclose(out);
            }
            std::fprintf(stderr,"[game OAM compare] suppress=%u fill=%d,%d capture=%04x shadow0=%08x,%08x hw0=%08x,%08x\n",
                data_0209e660,data_0209e664,data_0209e670,*reinterpret_cast<volatile unsigned short*>(0x04000304),
                data_0209e674[0],data_0209ea74[0],*reinterpret_cast<volatile unsigned*>(0x07000000),*reinterpret_cast<volatile unsigned*>(0x07000400));
        }
#endif
    }
#if defined(SM64DS_GAME_TARGET)
    else if (data_0209d4a8 == &data_ov004_020beb74) {
        data_ov004_020beb74.GraphCallback2();
        pc_wanted_settings_prepare();
        auto *scene = data_ov004_020beb74.mScene;
        if (scene && scene->actorID == 381 && std::getenv("CODEX_MCARLO_TRACE") && ntr::rt_frame()%30==0) {
            const auto *pairGame = static_cast<const dScMgMCarlo_c *>(scene);
            std::fprintf(stderr, "[native Pair-a-Gone] tick=%llu state=%d remaining=%d shown=%d ready=%d score=%d cards=",
                static_cast<unsigned long long>(ntr::rt_frame()), pairGame->unk_60a8,
                data_ov006_0213d570, data_ov006_0213d574>>12, data_ov006_0213d564, pairGame->mHudScore);
            const auto *card = data_ov006_02142500;
            for (int i=0; card && i<80; ++i, card=card->mNext)
                if (card->mVisible)
                    std::fprintf(stderr, "%d:%d:%d:%u:%u,", card->mSlot, card->mX>>12, card->mY>>12,
                        unsigned(card->mFace), unsigned(card->mState));
            std::fputc('\n', stderr);
        }
        if (scene && scene->actorID == 382 && std::getenv("CODEX_MCARLO2_TRACE") && ntr::rt_frame()%30==0) {
            const auto *pairGame = static_cast<const dScMgMCarlo2_c *>(scene);
            std::fprintf(stderr, "[native Pair-a-Gone and On] tick=%llu state=%d remaining=%d shown=%d ready=%d score=%d difficulty=%d cards=",
                static_cast<unsigned long long>(ntr::rt_frame()), pairGame->unk_5928,
                data_ov006_0213d6f8, data_ov006_0213d700>>12, data_ov006_0213d6fc,
                data_ov006_02142564, data_ov006_02142560);
            const auto *card = data_ov006_0214257c;
            for (int i=0; card && i<40; ++i, card=card->mNext)
                if (card->mVisible)
                    std::fprintf(stderr, "%d:%d:%d:%u:%u,", card->mSlot, card->mX>>12, card->mY>>12,
                        unsigned(card->mFace), unsigned(card->mState));
            std::fputc('\n', stderr);
        }
        if (scene && scene->actorID == 384 && std::getenv("CODEX_TRAMPOLINE_TRACE") && ntr::rt_frame()%30==0) {
            const auto *trampoline = static_cast<const dScMgTrampoline_c *>(scene);
            std::fprintf(stderr, "[native Trampoline Time] tick=%llu state=%08x timer=%d scroll=%d target=%d enabled=%d round_over=%d touch=%d:%d:%d:%d\n",
                static_cast<unsigned long long>(ntr::rt_frame()), trampoline->mState[0],
                trampoline->mTimer, trampoline->mScrollY, trampoline->mScrollTargetY,
                trampoline->mInputEnabled, trampoline->mRoundOver,
                trampoline->mTouchX, trampoline->mTouchY, trampoline->mTouching, trampoline->mTouchReleased);
        }
        if (scene && scene->actorID == 372 && std::getenv("CODEX_JUMP_TRACE") && (ntr::rt_frame()%30==0 || std::getenv("CODEX_JUMP_FINE_TRACE"))) {
            const auto *jump = static_cast<const dScMgJump_c *>(scene);
            std::fprintf(stderr, "[native Jump] tick=%llu state=%08x timer=%d score=%d mode=%d lives=%d characters=",
                static_cast<unsigned long long>(ntr::rt_frame()), unsigned(jump->unk_5004),
                jump->unk_5014, jump->mHudScore, data_ov006_02140304, data_ov006_02140428);
            for (const auto &player : jump->mPlayers) {
                const char *state = player.mState.function == pc_mg_dMgJump3DMario_c_StateMove ? "move" :
                    player.mState.function == pc_mg_dMgJump3DMario_c_StateHold ? "hold" : "other";
                std::fprintf(stderr, "%d:%d:%d:%u:%u:%d:%d:%d:%s,", player.mPos.x, player.mPos.y, player.mPos.z,
                    unsigned(player.mCommand), unsigned(player.mVisible), player.mScreenX, player.mScreenY,
                    player.mVel.y, state);
            }
            std::fputc('\n', stderr);
            if (std::getenv("CODEX_JUMP_TARGET_TRACE")) {
                // The supplied Fly Guy object update uses position at 0x9c,
                // velocity at 0xa8, and six entries of stride 0xf0.
                std::fprintf(stderr, "[native Jump targets] tick=%llu round=%u defeated=%d escaped=%d expected=%d horizontal=",
                    static_cast<unsigned long long>(ntr::rt_frame()), unsigned(jump->unk_0bc),
                    data_ov006_02140308, data_ov006_02140434, data_ov006_02140418);
                for (const auto &player : jump->mPlayers)
                    std::fprintf(stderr, "%d,", player.mVel.x);
                std::fputs(" targets=", stderr);
                const int count = std::clamp(data_ov006_02140328, 0, 6);
                for (int i = 0; i < count; ++i) {
                    const auto *object = jump->mArray2 + i * 0xf0;
                    int coordinates[6];
                    std::memcpy(coordinates, object + 0x9c, sizeof coordinates);
                    // The collision effect installs af80 and then af90.
                    // Ignore these already-defeated entries in the pilot.
                    const bool defeated = std::memcmp(object + 0x30, data_ov006_0213af80, 8) == 0 ||
                        std::memcmp(object + 0x30, data_ov006_0213af90, 8) == 0;
                    int collisionScale;
                    std::memcpy(&collisionScale, object + 0xd8, sizeof collisionScale);
                    std::fprintf(stderr, "%d:%d:%d:%d:%d:%d:%d:%d,",
                        !defeated && func_ov006_020c4710(const_cast<u8 *>(object)),
                        coordinates[0], coordinates[1], coordinates[2],
                        coordinates[3], coordinates[4], coordinates[5], collisionScale);
                }
                std::fputc('\n', stderr);
            }
        }
        if (scene && scene->actorID == 373 && std::getenv("CODEX_JUMP2_TRACE") && (ntr::rt_frame()%30==0 || std::getenv("CODEX_JUMP2_FINE_TRACE"))) {
            const auto *jump = static_cast<const dScMgJump2_c *>(scene);
            const auto &callback = *reinterpret_cast<const PcMinigameCallback<> *>(jump->pad_5004);
            std::fprintf(stderr, "[native Jump2] tick=%llu state=%p timer=%d phase=%d score=%d mode=%d lives=%d characters=",
                static_cast<unsigned long long>(ntr::rt_frame()), reinterpret_cast<void *>(callback.function),
                jump->unk_5a74, jump->unk_5a64, data_ov006_02140308, data_ov006_02140304, data_ov006_02140428);
            for (const auto &player : jump->mPlayers) {
                const char *state = player.mState.function == pc_mg_dMgJump3DMario_c_StateMove ? "move" :
                    player.mState.function == pc_mg_dMgJump3DMario_c_StateHold ? "hold" : "other";
                std::fprintf(stderr, "%d:%d:%d:%u:%u:%d:%d:%d:%s,", player.mPos.x, player.mPos.y, player.mPos.z,
                    unsigned(player.mCommand), unsigned(player.mVisible), player.mScreenX, player.mScreenY,
                    player.mVel.y, state);
            }
            std::fputc('\n', stderr);
        }
        if (scene && scene->actorID == 385 && std::getenv("CODEX_TRAMPOLINE2_TRACE") && ntr::rt_frame()%30==0) {
            const auto *terror = static_cast<const dScMgTrampoline2_c *>(scene);
            std::fprintf(stderr, "[native Trampoline Terror] tick=%llu state=%08x timer=%d pattern=%d ramp=%d score=%d lives=%d enabled=%d round_over=%d touch=%d:%d:%d:%d\n",
                static_cast<unsigned long long>(ntr::rt_frame()), terror->mState[0],
                terror->mTimer, terror->mPattern, terror->mRamp, data_ov006_02140830,
                data_ov006_0213b0f0, terror->mInputEnabled, terror->mRoundOver,
                terror->mTouchX, terror->mTouchY, terror->mTouching, terror->mTouchReleased);
        }
        if (scene && scene->actorID == 388 && std::getenv("CODEX_BSC_TRACE") && ntr::rt_frame()%30==0) {
            const auto *lucky = static_cast<const dScMgBSC_c *>(scene);
            std::fprintf(stderr, "[native BSC] tick=%llu state=%d timer=%d dealt=%d chosen=%d other=%d balance=%d rank=%d cards=",
                static_cast<unsigned long long>(ntr::rt_frame()), lucky->mState,
                lucky->mStateTimer, lucky->mDealCount, lucky->mChosenCard,
                lucky->mOtherCard, lucky->unk_0a8, lucky->mHudScore);
            for (unsigned i=0; i<2; ++i)
                std::fprintf(stderr, "%d:%d:%u:%u,", lucky->mCardPos[i].x>>12,
                    lucky->mCardPos[i].y>>12, unsigned(lucky->mCardValue[i]),
                    unsigned(lucky->mCardFrame[i]));
            std::fputc('\n', stderr);
        }
        if (scene && scene->actorID == 379 && std::getenv("CODEX_CARD_TRACE") && ntr::rt_frame()%30==0) {
            const auto *poker = static_cast<const dScMgCard_c *>(scene);
            std::fprintf(stderr, "[native Card] tick=%llu state=%d timer=%d score=%d balance=%d rank=%d player=",
                static_cast<unsigned long long>(ntr::rt_frame()), poker->mState,
                poker->mStateTimer, func_ov004_020adbc0(), poker->unk_0a8, poker->mHudScore);
            for (const auto &card : poker->mArray1)
                std::fprintf(stderr, "%d:%d:%u:%u:%d,", card.mX>>12, card.mY>>12,
                    unsigned(card.mValue), unsigned(card.mState), card.mLift);
            std::fputs(" dealer=", stderr);
            for (const auto &card : poker->mArray2)
                std::fprintf(stderr, "%d:%d:%u:%u:%d,", card.mX>>12, card.mY>>12,
                    unsigned(card.mValue), unsigned(card.mState), card.mLift);
            std::fputc('\n', stderr);
        }
        if (scene && scene->actorID == 363 && std::getenv("CODEX_MEMORY2_TRACE") && ntr::rt_frame()%30==0) {
            const auto *memory = static_cast<const dScMgMemory2_c *>(scene);
            std::fprintf(stderr,"[native Memory2] tick=%llu state=%d sub=%d ready=%d dealt=%d pairs=%u selected=%u misses=%u max=%u score=%d preview=%u cards=",
                static_cast<unsigned long long>(ntr::rt_frame()),memory->mState,memory->mSubstate,
                memory->mReadyCount,memory->mDealCount,unsigned(memory->mPairsFound),unsigned(memory->mSelectedCount),
                unsigned(memory->mMisses),unsigned(memory->mMaxMisses),func_ov004_020adbc0(),unsigned(memory->mPreviewTimer));
            for (unsigned i=0;i<20;++i) {
                const auto &card=memory->mCards[i];
                if (card.active || card.visible)
                    std::fprintf(stderr,"%u:%d:%d:%u:%u:%u:%u:%u,",i,card.x>>12,card.y>>12,
                        unsigned(card.value),unsigned(card.state),unsigned(card.active),unsigned(card.visible),unsigned(card.frame));
            }
            std::fputc('\n',stderr);
        }
        if (scene && scene->actorID == 362 && std::getenv("CODEX_MEMORY_TRACE") && ntr::rt_frame()%30==0) {
            const auto *memory = static_cast<const dScMgMemory_c *>(scene);
            std::fprintf(stderr,"[native Memory] tick=%llu state=%d sub=%d ready=%d dealt=%d pairs=%u selected=%u misses=%u max=%u score=%d cards=",
                static_cast<unsigned long long>(ntr::rt_frame()),memory->mState,memory->mSubstate,
                memory->mReadyCount,memory->mDealCount,unsigned(memory->mPairsFound),unsigned(memory->mSelectedCount),
                unsigned(memory->mMisses),unsigned(memory->mMaxMisses),func_ov004_020adbc0());
            for (unsigned i=0;i<12;++i) {
                const auto &card=memory->mCards[i];
                if (card.active || card.visible)
                    std::fprintf(stderr,"%u:%d:%d:%u:%u:%u:%u,",i,card.x>>12,card.y>>12,
                        unsigned(card.value),unsigned(card.state),unsigned(card.active),unsigned(card.visible));
            }
            std::fputc('\n',stderr);
        }
        if (scene && scene->actorID == 375 && std::getenv("CODEX_CURLING2_TRACE") && ntr::rt_frame()%120==0) {
            const auto *curling = static_cast<const dScMgCurling2_c *>(scene);
            std::fprintf(stderr,"[native Curling2] tick=%llu state=%d thrown=%u held=%u aim=%d:%d score=%d best=%d combo=%u stones=",
                static_cast<unsigned long long>(ntr::rt_frame()),curling->mState,
                unsigned(curling->thrown),unsigned(curling->unk_55b8),
                curling->unk_5584>>12,curling->unk_5588>>12,
                func_ov004_020adbc0(),func_ov004_020adc1c(),unsigned(curling->combo));
            for (unsigned i=0;i<11;++i) {
                const auto &stone=curling->mStone[i];
                if (stone.active || stone.visible)
                    std::fprintf(stderr,"%u:%d:%d:%d:%u:%u:%u:%u,",i,stone.x>>12,stone.y>>12,
                        stone.speed,unsigned(stone.state),unsigned(stone.active),unsigned(stone.visible),unsigned(stone.target));
            }
            std::fputc('\n',stderr);
        }
        if (scene && scene->actorID == 374 && std::getenv("CODEX_CURLING_TRACE") && ntr::rt_frame()%120==0) {
            const auto *curling = static_cast<const dScMgCurling_c *>(scene);
            std::fprintf(stderr,"[native Curling] tick=%llu state=%d house=%d:%d held=%u aim=%d:%d score=%d best=%d stones=",
                static_cast<unsigned long long>(ntr::rt_frame()),curling->mState,
                curling->mHouseX>>12,curling->mHouseY>>12,unsigned(curling->mStylusHeld),
                curling->mAimX>>12,curling->mAimY>>12,func_ov004_020adbc0(),func_ov004_020adc1c());
            for (unsigned i=0;i<5;++i) {
                const auto &stone=curling->mStone[i];
                if (stone.active || stone.dealt)
                    std::fprintf(stderr,"%u:%d:%d:%d:%u:%u:%u,",i,stone.x>>12,stone.y>>12,
                        stone.speed,unsigned(stone.state),unsigned(stone.active),unsigned(stone.dealt));
            }
            std::fputc('\n',stderr);
        }
        if (scene && scene->actorID == 370 && std::getenv("CODEX_BOMROOM_TRACE") && ntr::rt_frame()%120==0) {
            const auto *room = static_cast<const dScMgBomroom_c *>(scene);
            unsigned active=0, sorted[2]={};
            for (const auto &bomb : room->mBombs) {
                active += bomb.active != 0;
                if (bomb.active && bomb.state == 5 && bomb.color < 2) ++sorted[bomb.color];
            }
            std::fprintf(stderr,"[native Bomroom] tick=%llu state=%d sub=%d spawned=%d active=%u sorted=%u,%u held=%u blast=%u score=%d bombs=",
                static_cast<unsigned long long>(ntr::rt_frame()),room->mSceneState,room->mSubState,
                room->mSpawnCount,active,sorted[0],sorted[1],unsigned(room->mHeldColor),
                unsigned(room->mBlastPen),func_ov004_020adbc0());
            for (unsigned i=0;i<0x70;++i) {
                const auto &bomb=room->mBombs[i];
                if (bomb.active) std::fprintf(stderr,"%u:%d:%d:%u:%u,",i,bomb.x>>12,bomb.y>>12,unsigned(bomb.color),unsigned(bomb.state));
            }
            std::fputc('\n',stderr);
        }
        if (scene && scene->actorID == 368 && std::getenv("CODEX_PACHINKO_TRACE") && ntr::rt_frame()%5==0) {
            const auto *game = static_cast<const dScMgPachinko_c *>(scene);
            std::fprintf(stderr,"[native Pachinko] tick=%llu state=%d score=%d shots=",
                static_cast<unsigned long long>(ntr::rt_frame()),game->unk_5c10,func_ov004_020adbc0());
            for (unsigned i=0;i<24;++i) {
                const auto &shot=game->mShot[i];
                if (shot.active) std::fprintf(stderr,"%u:%d:%d:%d:%d:%u,",i,shot.x>>12,shot.y>>12,
                    shot.velX,shot.velY,unsigned(shot.state));
            }
            std::fprintf(stderr," targets=");
            for (unsigned i=0;i<30;++i) {
                const auto &ball=game->mBall[i];
                if (ball.active) std::fprintf(stderr,"%u:%d:%d:%u,",i,ball.x>>12,ball.y>>12,unsigned(ball.state));
            }
            std::fputc('\n',stderr);
        }
        if (scene && scene->actorID == 369 && std::getenv("CODEX_PACHINKO2_TRACE") && ntr::rt_frame()%5==0) {
            const auto *game = static_cast<const dScMgPachinko2_c *>(scene);
            std::fprintf(stderr,"[native Pachinko2] tick=%llu state=%d score=%d timer=%u sub=%u held=%u result=%u balls=",
                static_cast<unsigned long long>(ntr::rt_frame()),game->unk_5660,func_ov004_020adbc0(),
                unsigned(game->mCountdown),unsigned(game->mCountdownTick),unsigned(game->mHeldBall),unsigned(game->mResult));
            for (unsigned i=0;i<0x30;++i) {
                const auto &ball=game->mBalls[i];
                if (ball.unk_38) std::fprintf(stderr,"%u:%d:%d:%d:%d:%u,",i,ball.x>>12,ball.y>>12,
                    ball.vx,ball.vy,unsigned(ball.state));
            }
            std::fprintf(stderr," paddles=");
            for (unsigned i=0;i<3;++i) {
                const auto &paddle=game->mPaddles[i];
                if (paddle.active) std::fprintf(stderr,"%u:%d:%d:%u:%u,",i,paddle.x>>12,paddle.y>>12,
                    unsigned(paddle.state),unsigned(paddle.ballsHeld));
            }
            std::fputc('\n',stderr);
        }
        if (scene && scene->actorID == 386 && std::getenv("CODEX_HANACHAN_TRACE") && ntr::rt_frame()%10==0) {
            const auto *g=reinterpret_cast<const unsigned char *>(scene);
            auto word=[g](size_t offset){int v;std::memcpy(&v,g+offset,sizeof(v));return v;};
            std::fprintf(stderr,"[native Which Wiggler] tick=%llu phase=%08x timer=%d time=%d hit=%u target=%08x\n",
                static_cast<unsigned long long>(ntr::rt_frame()),unsigned(word(0x4660)),word(0x466c),
                word(0x4670),unsigned(g[0x4f64]),unsigned(word(0x4f60)));
            const unsigned char *target=nullptr;
            std::memcpy(&target,g+0x4f60,sizeof(target));
            if (target && unsigned(word(0x4660))==0x020ed494) {
                int x,y;
                std::memcpy(&x,target+0x18,sizeof(x));
                std::memcpy(&y,target+0x1c,sizeof(y));
                std::fprintf(stderr,"[native Which Wiggler target] tick=%llu x=%d y=%d alive=%u\n",
                    static_cast<unsigned long long>(ntr::rt_frame()),x>>12,y>>12,unsigned(target[0x92]));
            }
        }
        if (scene && scene->actorID == 371 && std::getenv("CODEX_AMIDA_TOUCH_TRACE") && ntr::rt_frame()>=5495 && ntr::rt_frame()<=5540) {
            unsigned i=(gActivePlayerSlot & 3)*4;
            std::fprintf(stderr,"[native Amida touch] tick=%llu slot=%u held=%u edge=%u x=%u y=%u\n",
                static_cast<unsigned long long>(ntr::rt_frame()),i/4,unsigned(gTouchHeld[i]),unsigned(gTouchEdge[i]),unsigned(gTouchX[i/4][0]),unsigned(gTouchY[i/4][0]));
        }
        if (scene && scene->actorID == 371 && std::getenv("CODEX_AMIDA_TRACE") && ntr::rt_frame()%5==0) {
            const auto *game = static_cast<const dScMgAmida_c *>(scene);
            std::fprintf(stderr,"[native Amida] tick=%llu state=%d round=%d score=%d timer=%d lines=%u hurry=%u walkers=%d done=%d\n",
                static_cast<unsigned long long>(ntr::rt_frame()),game->mState,game->mRoundCount,
                game->mScore,game->mRoundTimer,unsigned(game->mLineCount),unsigned(game->mHurry),
                game->mWalkerCount,game->mWalkersDone);
            std::fprintf(stderr,"[native Amida pen] tick=%llu pen=%d,%d start=%d,%d endY=%d locked=%u lineStart=%u\n",
                static_cast<unsigned long long>(ntr::rt_frame()),game->mPen.x,game->mPen.y,
                game->mPenStart.x,game->mPenStart.y,game->mLineEndY,
                unsigned(game->mPenLocked),unsigned(game->mLineStartSet));
        }
        if (scene && scene->actorID == 371 && std::getenv("CODEX_AMIDA_PATH_TRACE") &&
            ntr::rt_frame()>=4750 && ntr::rt_frame()<=11500 && ntr::rt_frame()%10==0) {
            const auto *g=static_cast<const dScMgAmida_c *>(scene);
            std::fprintf(stderr,"[amida path] tick=%llu state=%d cell=%d,%d dir=%d lane=%d goal=%d results=%d,%d,%d,%d failed=%u\n",
                static_cast<unsigned long long>(ntr::rt_frame()),g->mState,g->mWalkerCell[0][0],g->mWalkerCell[0][1],
                g->mWalkerDir[0],g->mLanePerm[0],g->mLaneWants[0],g->mLaneResult[0],g->mLaneResult[1],
                g->mLaneResult[2],g->mLaneResult[3],unsigned(g->mRoundFailed));
        }
        if (scene && scene->actorID == 371 && std::getenv("CODEX_AMIDA_GRID_TRACE") &&
            ntr::rt_frame()==4750) {
            const auto *g=static_cast<const dScMgAmida_c *>(scene);
            if (g->mInkGrid) {
                for(int y=-192;y<=g->mLineEndY;++y) {
                    for(int lane=0;lane<3;++lane) {
                        bool full=true;
                        for(int x=32+64*lane;x<=96+64*lane;++x)
                            if(g->mInkGrid[x*0x158+y+0xc0]<2) {full=false;break;}
                        if(full) std::fprintf(stderr,"[amida rung] y=%d lane=%d\n",y,lane);
                    }
                }
            }
        }
        if (scene && scene->actorID == 387 && std::getenv("CODEX_TERESA_TRACE") && ntr::rt_frame()%5==0) {
            const auto *game = static_cast<const dScMgTeresa_c *>(scene);
            const auto *bytes = reinterpret_cast<const unsigned char *>(game);
            auto read32=[bytes](size_t offset){int value;std::memcpy(&value,bytes+offset,sizeof(value));return value;};
            auto read16=[bytes](size_t offset){unsigned short value;std::memcpy(&value,bytes+offset,sizeof(value));return value;};
            std::fprintf(stderr,"[native Teresa] tick=%llu state=%d score=%d round=%d timer=%u delay=%u brush=%u touch=%u revealed=%u success=%u boos=",
                static_cast<unsigned long long>(ntr::rt_frame()),game->unk_4be8,func_ov004_020adbc0(),read32(0xbc),
                unsigned(read16(0x4c0c)),unsigned(read16(0x4c0e)),unsigned(bytes[0x4c20]),unsigned(bytes[0x4c1d]),
                unsigned(bytes[0x4c21]),unsigned(bytes[0x4c1f]));
            for (unsigned i=0;i<16;++i) {
                const size_t offset=0x4660+i*0x24;
                if (bytes[offset+0x17]) std::fprintf(stderr,"%u:%d:%d:%u:%u,",i,read32(offset)>>12,read32(offset+4)>>12,
                    unsigned(bytes[offset+0x18]),unsigned(bytes[offset+0x1c]));
            }
            std::fputc('\n',stderr);
        }
        if (scene && scene->actorID == 365 && std::getenv("CODEX_SLOT3_DETAIL") &&
            ntr::rt_frame() >= 5100 && ntr::rt_frame() <= 5900) {
            const auto *slot=static_cast<const dScMgSlot3_c *>(scene);
            std::fprintf(stderr,"[Slot3 detail] tick=%llu state=%d target=%u length=%u pos=%d,%d,%d stopped=%u,%u,%u result=%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
                static_cast<unsigned long long>(ntr::rt_frame()),slot->mState,unsigned(slot->mWinSymbol),
                unsigned(slot->mStripLength),slot->mReelPos[0],slot->mReelPos[1],slot->mReelPos[2],
                unsigned(slot->mLineActive[0]),unsigned(slot->mLineActive[1]),unsigned(slot->mLineActive[2]),
                unsigned(slot->mResultSymbols[0][0]),unsigned(slot->mResultSymbols[0][1]),unsigned(slot->mResultSymbols[0][2]),
                unsigned(slot->mResultSymbols[1][0]),unsigned(slot->mResultSymbols[1][1]),unsigned(slot->mResultSymbols[1][2]),
                unsigned(slot->mResultSymbols[2][0]),unsigned(slot->mResultSymbols[2][1]),unsigned(slot->mResultSymbols[2][2]));
        }
          const auto snowFrame = ntr::rt_frame();
          if (scene && scene->actorID == 377 && std::getenv("CODEX_SNOWBALL_PILOT") &&
              std::getenv("SM64DS_PC_AUTOMATION_ONLY") &&
              std::strcmp(std::getenv("SM64DS_PC_AUTOMATION_ONLY"),"1")==0) {
              static pc_snowball::Pilot pilot;
              static bool loaded=pilot.load(std::getenv("CODEX_SNOWBALL_PILOT"));
              static uint64_t last=~uint64_t(0);
              static uint64_t rolling_start=~uint64_t(0);
              static bool planned=false;
              const auto *snow=static_cast<const dScMgSnowball_c *>(scene);
              if (loaded && last!=snowFrame) {
                  last=snowFrame;
                  if (snow->mState==1) {
                      if (rolling_start==~uint64_t(0)) {
                          rolling_start=snowFrame;
                          planned=!std::getenv("CODEX_SNOWBALL_DYNAMIC_MAP") ||
                              pilot.plan(snow->mTileMap,snow->mStartY,snow->mGoalY);
                          if (!planned) std::fprintf(stderr,"[snowball pilot] no clear route\n");
                      }
                      const char *delay_text=std::getenv("CODEX_SNOWBALL_PILOT_DELAY");
                      const unsigned long delay=delay_text?std::strtoul(delay_text,nullptr,10):0;
                      if (!planned || snowFrame-rolling_start<delay) {
                          ntr::input_test_touch_hold(true,false,128,96);
                      } else {
                      const auto sample=pilot.update(snow->mPosX/4096.0,snow->mPosY/4096.0,
                                                     snow->mVelX/4096.0,snow->mVelY/4096.0);
                      ntr::input_test_touch_hold(true,sample.down,sample.x,sample.y);
                      if (snowFrame%30==0) std::fprintf(stderr,
                          "[snowball pilot] tick=%llu down=%u touch=%u,%u pos=%d,%d velocity=%d,%d\n",
                          static_cast<unsigned long long>(snowFrame),unsigned(sample.down),sample.x,sample.y,
                          snow->mPosX,snow->mPosY,snow->mVelX,snow->mVelY);
                      }
                  } else {
                      rolling_start=~uint64_t(0);
                      planned=false;
                      pilot.reset();
                      ntr::input_test_touch_hold(false,false,0,0);
                  }
              }
          }
          const bool snowDetail = std::getenv("CODEX_SNOWBALL_DETAIL") && snowFrame >= 5460 && snowFrame <= 5630;
          if (scene && scene->actorID == 377 && std::getenv("CODEX_SNOWBALL_TRACE") && (snowFrame%30==0 || snowDetail)) {
              const auto *snow = static_cast<const dScMgSnowball_c *>(scene);
              if (snowDetail) {
                  const unsigned slot = unsigned(gActivePlayerSlot) * 4;
                  std::fprintf(stderr,"[snowball input] frame=%llu held=%u edge=%u touch=%u,%u\n",
                      static_cast<unsigned long long>(snowFrame), unsigned(gTouchHeld[slot]),
                      unsigned(gTouchEdge[slot]), unsigned(gTouchX[gActivePlayerSlot][0]),
                      unsigned(gTouchY[gActivePlayerSlot][0]));
              }
              // Optional course snapshot for offline route diagnostics.
              if (const char *path = std::getenv("CODEX_SNOWBALL_MAP_DUMP")) {
                  static bool dumped = false;
                  if (!dumped && snow->mState == 1) {
                      if (std::FILE *out = std::fopen(path, "w")) {
                          std::fprintf(out, "goal=%d start=%d\n", snow->mGoalY, snow->mStartY);
                          for (int row = 0; row < 0x2e0; ++row) {
                              std::fprintf(out, "%d:", row);
                              for (int lane = 0; lane < 16; ++lane)
                                  std::fprintf(out, "%02x", unsigned(snow->mTileMap[lane][row]));
                              std::fputc('\n', out);
                          }
                          std::fclose(out);
                          dumped = true;
                      }
                  }
              }
              std::fprintf(stderr,"[native Snowball] tick=%llu state=%d time=%d score=%d pos=%d,%d velocity=%d,%d size=%d\n",
                  static_cast<unsigned long long>(ntr::rt_frame()), snow->mState, snow->mTimeLeft,
                  snow->mScore, snow->mPosX, snow->mPosY, snow->mVelX, snow->mVelY, snow->mBallSize);
                if (std::getenv("CODEX_SNOWBALL_TILES") && snow->mState == 1 && snowFrame%30==0) {
                    int row = (snow->mPosY >> 12) / 16;
                    std::fprintf(stderr, "[snowball course] row=%d goal=%d start=%d tiles=", row,
                        snow->mGoalY, snow->mStartY);
                    for (int r = row; r >= row - 6; --r) {
                        if (r < 0 || r >= 0x2e0) continue;
                        std::fprintf(stderr, "%s%d:", r == row ? "" : "/", r);
                        for (int lane = 0; lane < 16; ++lane)
                            std::fprintf(stderr, "%02x", snow->mTileMap[lane][r]);
                    }
                    std::fputc('\n', stderr);
                }
          }
          if (scene && scene->actorID == 365 && std::getenv("CODEX_SLOT3_TRACE") && ntr::rt_frame()%30==0) {
            const auto *slot=static_cast<const dScMgSlot3_c *>(scene);
            std::fprintf(stderr,"[native Slot3] tick=%llu state=%d frame=%u score=%d balance=%d initial=%d round=%d reels=%d,%d,%d column=%d lines=%u,%u,%u timer=%u\n",
                static_cast<unsigned long long>(ntr::rt_frame()),slot->mState,unsigned(slot->mFrameCounter),
                slot->mHudScore,slot->unk_0a8,slot->unk_0bc,slot->unk_5004,
                slot->mReelPos[0],slot->mReelPos[1],slot->mReelPos[2],slot->mWinColumn,
                unsigned(slot->mLineActive[0]),unsigned(slot->mLineActive[1]),unsigned(slot->mLineActive[2]),
                unsigned(slot->unk_503e));
        }
        if (scene && scene->actorID == 364 && std::getenv("CODEX_SLOT1_TRACE") && ntr::rt_frame()%30==0) {
            const auto *slot=static_cast<const dScMgSlot1_c *>(scene);
              std::fprintf(stderr,"[native Mario Slot] tick=%llu state=%d param=%08x bet=%d reels=%u,%u,%u stops=%u,%u,%u starting_score=%d payout=%d score=%d\n",
                static_cast<unsigned long long>(ntr::rt_frame()),slot->unk_46b4,
                  slot->param1,slot->mBetIcon.unk_01c,
                slot->unk_4702[0],slot->unk_4702[1],slot->unk_4702[2],
                slot->unk_46ff[0],slot->unk_46ff[1],slot->unk_46ff[2],
                  slot->unk_0a8,
                  *reinterpret_cast<const int *>(reinterpret_cast<const char *>(slot)+0x46b8),
                  slot->mHudScore);
        }
        if (scene && scene->actorID == 383 && std::getenv("CODEX_ROULETTE_TRACE") && ntr::rt_frame()%30==0) {
            const auto *roulette=static_cast<const dScMgRoulette_c *>(scene);
            std::fprintf(stderr,"[native Roulette] tick=%llu phase=%d timer=%d score=%d target=%d deal=%d racers=%d\n",
                static_cast<unsigned long long>(ntr::rt_frame()),roulette->mPhase,roulette->mPhaseTimer,
                roulette->mScore,roulette->mTargetScore,roulette->mDealIndex,roulette->mRacerCount);
            std::fprintf(stderr,"[Roulette board] tile=%d busy=%d ready=%d racers=",roulette->mSelectedTile,roulette->mBoardBusy,roulette->mTableReady);
            for(int i=0;i<5;++i) {
                const auto *r=roulette->mArray+i*0x34;
                std::fprintf(stderr,"%d:%d:%u:tile%d:pay%d,",*reinterpret_cast<const int *>(r)>>12,
                    *reinterpret_cast<const int *>(r+4)>>12,unsigned(r[0x32]),
                    int(*reinterpret_cast<const short *>(r+0x2c)),int(*reinterpret_cast<const short *>(r+0x2e)));
            }
            std::fputc('\n',stderr);
        }
        if (scene && scene->actorID == 361 && std::getenv("CODEX_CUP_MODEL_TRACE") && ntr::rt_frame()%30==0) {
            const auto *cup = static_cast<const dScMgCup_c *>(scene);
            const auto *model = reinterpret_cast<const unsigned char *>(&cup->mModel);
            auto word = [model](unsigned offset) { unsigned value; std::memcpy(&value, model + offset, sizeof(value)); return value; };
            std::fprintf(stderr, "[native Cup model] tick=%llu state=%d callback=%u frames=%u frame=%u texture_frames=%u texture_frame=%u transform_frames=%u transform_frame=%u blend=%u\n",
                static_cast<unsigned long long>(ntr::rt_frame()), cup->mState,
                unsigned(word(0) != 0), word(0x5c), word(0x60), word(0xcc),
                word(0xd0), word(0xe0), word(0xe4), word(0x6c));
        }
        if (scene && scene->actorID == 361 && std::getenv("CODEX_CUP_TRACE") && ntr::rt_frame()%120==0) {
            const auto *cup = static_cast<const dScMgCup_c *>(scene);
            std::fprintf(stderr,"[native Cup] tick=%llu state=%d timer=%d swaps=%u target=%u correct=%u score=%d lives=%d positions=",
                static_cast<unsigned long long>(ntr::rt_frame()),cup->mState,cup->mTimer,
                unsigned(cup->mSwapsRemaining),unsigned(cup->mTargetContent),unsigned(cup->mCorrect),cup->mHudScore,cup->unk_0a8);
            for (int i=0;i<3;++i) {
                std::fprintf(stderr,"%d:%d:%d:%u,",i,cup->mCup[i].x>>12,cup->mCup[i].y>>12,unsigned(cup->mCupContents[i]));
            }
            std::fputc('\n',stderr);
        }
        if(scene && scene->actorID==380 && std::getenv("CODEX_PUZZLE_PANEL_TRACE") && ntr::rt_frame()%120==0) {
            const auto *panel=static_cast<const dScMgPanel_c *>(scene);
            unsigned mismatch=0;
            const int count=std::clamp(panel->mCount,0,36);
            for(int i=0;i<count;++i)mismatch+=panel->mFace[i]!=panel->mGoal[i];
            std::fprintf(stderr,"[native Puzzle Panel] tick=%llu state=%d width=%d mismatch=%u flips=%u lives=%u score=%d busy=%u deal=",
                static_cast<unsigned long long>(ntr::rt_frame()),panel->mState,panel->mWidth,mismatch,
                unsigned(panel->mFlipCount),unsigned(panel->mLives),panel->mHudScore,unsigned(panel->mBusy));
            for(unsigned i=0;i<std::min<unsigned>(panel->mFlipCount,48);++i) {
                const unsigned index=panel->mFlipAt[i];
                if(index<static_cast<unsigned>(count))std::fprintf(stderr,"%u:%d:%d,",index,panel->mX[index]>>12,panel->mY[index]>>12);
            }
            std::fputc('\n',stderr);
        }
        if (scene && scene->actorID == 378 && std::getenv("CODEX_COINCENTRATION_TRACE") &&
            ntr::rt_frame()%120==0) {
            const auto *coin=static_cast<const dScMgCoin_c *>(scene);
            unsigned settled=0, collected=0, valued_mask=0;
            for (unsigned i=0; i<24; ++i) {
                const auto &item = coin->mCoins[i];
                settled += item.value && item.state==2;
                collected += item.value && item.collected;
                if(item.value) valued_mask |= 1u<<i;
            }
            std::fprintf(stderr,"[native Coincentration] tick=%llu phase=%d countdown=%d settled=%u collected=%u score=%u total=%u menu=%d valued=%06x\n",
                static_cast<unsigned long long>(ntr::rt_frame()),coin->unk_51c8,coin->mCountdown,
                settled,collected,unsigned(coin->mScore.shown),unsigned(coin->mScore.total),scene->mMenuOpen,valued_mask);
        }
        if (scene && scene->actorID == 390 && std::getenv("SM64DS_PC_FLOWER_RENDER_TRACE") &&
            ntr::rt_frame()%120==0) {
            const auto *flower=static_cast<const dScMgFlower_c *>(scene);
            std::fprintf(stderr,"[native Flower state] tick=%llu state=%d petals=%d held=%d cursor=%d,%d scroll=%u score=%d engine3d=%u swap_serial=%llu\n",
                static_cast<unsigned long long>(ntr::rt_frame()),flower->mState,flower->mPetalsLeft,
                flower->mHeldPetal,flower->mCursorX>>12,flower->mCursorY>>12,
                unsigned(flower->mBgScrollPhase),flower->mScore,unsigned(data_0208ee00),
                static_cast<unsigned long long>(ntr::gx_display_camera().serial));
        }
        if (std::getenv("SM64DS_PC_FLOWER_RENDER_TRACE")) {
            static const void *previous=nullptr;
            if (scene != previous) {
                std::fprintf(stderr,"[native minigame scene] tick=%llu ptr=%p id=%d state=%d menu=%d\n",
                    static_cast<unsigned long long>(ntr::rt_frame()),static_cast<void *>(scene),
                    scene ? int(scene->actorID) : -1,scene ? scene->mStateController.mState : -1,
                    scene ? scene->mMenuOpen : -1);
                previous=scene;
            }
        }
        ntr_input_set_menu_navigation(scene && (scene->mMenuOpen || scene->mStateController.mState==18) ? 1 : 0);
        if (scene && scene->actorID == 366 &&
            (std::getenv("SM64DS_PC_TRACE") || std::getenv("SM64DS_PC_WANTED_TRACE")) && ntr::rt_frame()%120==0) {
            auto *wanted = static_cast<dScMgLuigi_c *>(scene);
            std::fprintf(stderr,"[native Wanted] tick=%llu controller=%d timer=%d state=%d time=%d menu=%d music_volume=%d music_target=%d\n",
                static_cast<unsigned long long>(ntr::rt_frame()),scene->mStateController.mState,
                scene->mStateController.mTimer,wanted->mState,wanted->mTime,scene->mMenuOpen,
                data_0209b490 >> 12,int(data_0208e42c));
            std::fprintf(stderr,"[Wanted board] tick=%llu board=%u target=%u wanted=%u found=%u slots=",
                static_cast<unsigned long long>(ntr::rt_frame()),wanted->mBoard,wanted->mTarget,
                wanted->mWanted,wanted->mFound);
            for(int i=0;i<4;i++) if(wanted->mActive[i])
                std::fprintf(stderr,"%s%d:%d,%d:c%d:k%d",i?";":"",i,
                    int(wanted->mPosX[i])>>12,int(wanted->mPosY[i])>>12,
                    wanted->mCharacter[i],wanted->mKind[i]);
            std::fputc('\n',stderr);
            std::fprintf(stderr,"[Wanted menu] pos=%d,%d;%d,%d;%d,%d cursor=%d phase=%d options=%d/%d bg=%08x,%08x oam=%04x,%04x,%04x\n",
                scene->mMenuItem0X,scene->mMenuItem0Y,scene->mMenuItem1X,scene->mMenuItem1Y,
                scene->mMenuItem2X,scene->mMenuItem2Y,scene->mMenuCursor,scene->mMenuCursorPhase,
                scene->mTouchOptions.mActive,scene->mTouchOptions.mIconCount,
                *reinterpret_cast<volatile unsigned*>(0x04000000),*reinterpret_cast<volatile unsigned*>(0x04001000),
                *reinterpret_cast<volatile unsigned short*>(0x07000400),*reinterpret_cast<volatile unsigned short*>(0x07000402),
                *reinterpret_cast<volatile unsigned short*>(0x07000404));
        }
    }
    else {ntr_input_set_menu_navigation(1);pc_dsmt_graph_prepare();}
    pc_touch_menus_prepare();
    static bool settings_focus=false;
    const int settings_row=pc_pause_settings_row();
    if(pc_pause_settings_page()>0 && settings_row>=0) {
        const int y=pc_pause::row_top+settings_row*pc_pause::row_height;
        ntr::video_set_menu_focus(8,y,248,y+16);
        settings_focus=true;
    } else if(settings_focus) {
        ntr::video_set_menu_focus(-1,0,0,0);
        settings_focus=false;
    }
#endif
}
}
