// dActor_c-hierarchy vtables (gate 9), per the vtable law (clsn_vtable.cpp):
// MSVC slot order. include/fBase_c.h declares the dtor LAST, so MSVC and
// the ROM agree on slots 0..15 and diverge only at the tail -- the header
// was built for exactly this. Lifecycle slots forward to the class's own
// overrides where they exist and to the fBase_c/dActor_c defaults where
// they do not; the tail traps.
//
// Base-class vtable symbols the ctor chain installs and then overwrites
// (never dispatched between installs) are plain storage.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "fBase_c.h"
#if defined(SM64DS_GAME_TARGET)
#include "Heap.h"
#include "hal/dsmt_scene.h"
#include "ntr/video.h"
#include "daStar_c.h"
#include "daStarBase_c.h"
#include "daSCre_c.h"
#include "daSldMng_c.h"
#include "daObjSm_Lift_c.h"
#include "SharedFilePtr.h"
#endif
#include "daObjYajirusi_c.h"
#include "dClipper.h"
#include "Player.h"

#define PC_OV002_TEXSEQ_HANDLE_LIST(X) \
    X(e1c8) X(e1d0) X(e1e0) X(e1e8) X(e230) X(e250) X(e270) X(e288) \
    X(e2f0) X(e3b0) X(e3c8) X(e3e0) X(e3e8) X(e400) X(e408) X(e430) \
    X(e438) X(e450) X(e458) X(e460) X(e478) X(e4b8) X(e4d0) X(e4e8) \
    X(e500) X(e538) X(e540) X(e600) X(e620) X(e640) X(e660) X(e670) \
    X(e680) X(e6a0) X(e6b8) X(e6e0) X(e708) X(e728) X(e738) X(e770) \
    X(e788) X(e7e8) X(e800) X(e898) X(e8e8) X(e910) X(e958) X(e9d0) \
    X(e9e8) X(ea10) X(ea30) X(ea70) X(ea88) X(eac8) X(eaf0) X(eb10) \
    X(eb38) X(eb58) X(eb70) X(eb90) X(eba8) X(ebc8) X(ec00) X(ec10) \
    X(ec40) X(ec98) X(eca8) X(ecb8)

/* ArrowSignRight is the historical host-gate name for this actor. */
using ArrowSignRight = daObjYajirusi_c;

// The lifecycle definitions are MSVC methods (ArrowSignRight.h/fBase_c.h
// real classes). Every shim calls QUALIFIED -- never virtual.
extern "C" int _ZN14ArrowSignRight13InitResourcesEv(char *self)
{ return ((ArrowSignRight *)self)->ArrowSignRight::InitResources(); }

static int __fastcall sl_init(void *self, void *)
{ return _ZN14ArrowSignRight13InitResourcesEv((char *)self); }
static int __fastcall sl_cleanup(void *self, void *)
{ return ((ArrowSignRight *)self)->ArrowSignRight::CleanupResources(); }
static int __fastcall sl_behavior(void *self, void *)
{ return ((ArrowSignRight *)self)->ArrowSignRight::Behavior(); }
static int __fastcall sl_render(void *self, void *)
{ return ((ArrowSignRight *)self)->ArrowSignRight::Render(); }
static int __fastcall sl_binit(void *self, void *)
{ return ((fBase_c *)self)->fBase_c::BeforeInitResources(); }
static void __fastcall sl_ainit(void *self, void *, u32 a)
{ ((fBase_c *)self)->fBase_c::AfterInitResources(a); }
static int __fastcall sl_bclean(void *self, void *)
{ return ((fBase_c *)self)->fBase_c::BeforeCleanupResources(); }
static void __fastcall sl_aclean(void *self, void *, u32 a)
{ ((fBase_c *)self)->fBase_c::AfterCleanupResources(a); }
static int __fastcall sl_bbeh(void *self, void *)
{ return ((fBase_c *)self)->fBase_c::BeforeBehavior(); }
static void __fastcall sl_abeh(void *self, void *, u32 a)
{ ((fBase_c *)self)->fBase_c::AfterBehavior(a); }
static int __fastcall sl_bren(void *self, void *)
{ return ((fBase_c *)self)->fBase_c::BeforeRender(); }
static void __fastcall sl_aren(void *self, void *, u32 a)
{ ((fBase_c *)self)->fBase_c::AfterRender(a); }
static int __fastcall sl_pdes(void *self, void *)
{ ((fBase_c *)self)->fBase_c::OnPendingDestroy(); return 0; }
static int __fastcall sl_heap(void *self, void *)
{ return ((fBase_c *)self)->fBase_c::OnHeapCreated(); }

#define ATRAP(n) \
    static void __fastcall a_trap##n(void *, void *) { \
        fprintf(stderr, "FATAL: ArrowSignRight vtable slot %d trap\n", n); \
        abort(); }
ATRAP(13) ATRAP(14) ATRAP(16) ATRAP(17)

extern "C" void *_ZTV14ArrowSignRight[20] = {
    (void *)sl_init,     /* 0  InitResources */
    (void *)sl_binit,    /* 1  BeforeInitResources */
    (void *)sl_ainit,    /* 2  AfterInitResources */
    (void *)sl_cleanup,  /* 3  CleanupResources */
    (void *)sl_bclean,   /* 4  BeforeCleanupResources */
    (void *)sl_aclean,   /* 5  AfterCleanupResources */
    (void *)sl_behavior, /* 6  Behavior */
    (void *)sl_bbeh,     /* 7  BeforeBehavior */
    (void *)sl_abeh,     /* 8  AfterBehavior */
    (void *)sl_render,   /* 9  Render */
    (void *)sl_bren,     /* 10 BeforeRender */
    (void *)sl_aren,     /* 11 AfterRender */
    (void *)sl_pdes,     /* 12 OnPendingDestroy */
    (void *)a_trap13, (void *)a_trap14,
    (void *)sl_heap,     /* 15 OnHeapCreated */
    (void *)a_trap16, (void *)a_trap17,
    0, 0,
};

// ExclamationSwitch still uses a literal ROM-vtable boundary. The dBase_c and
// dActor_c installs are now compiler-owned by the native constructor sources.
extern "C" {
void *_ZTV17ExclamationSwitch[20];
}

// ---- fBase_c::fBase_c() transcription ---------------------------------
// The ROM ctor is a hand-asm block (src/actors/ActorBase.cpp); this is its
// C transcription, field for field against the disassembly there. The spawn
// CONTEXT globals it reads (pending actor ID, area byte, the spawn-info
// pointer table for the two processing-list priorities) are storage here;
// the smoke seeds them the way func_02010e78/dBase_c::Spawn would.
extern "C" {
void _ZN7fBase_c9SceneNodeC1Ev(void *node);
int func_0203b438(void *a, void *b, void *c);
int func_02043810(void *p);

int data_02099edc[8];           /* the transient fBase_c vtable install */
#pragma comment(linker, "/alternatename:__ZTV7fBase_c=_data_02099edc")
int data_02099e70[1];           /* next unique actor id */
int data_020a4b60[1];
unsigned short data_020a4b54;   /* PENDING ACTOR ID (the spawn context) */
unsigned char data_020a4b48;    /* pending area byte */
int data_020a4b64[1];
int data_020a4ba8[4];           /* fBase_c processing-list root */
int data_020a4b6c[8];           /* the scene tree root the ctor links into */
void *data_020a4bb8_storage[512];
void **data_020a4bb8 = data_020a4bb8_storage;  /* actorID -> SpawnInfo* */
#if defined(SM64DS_GAME_TARGET)
bool pc_rec_room_can_launch(unsigned scene_id) {
    const bool available=scene_id<sizeof(data_020a4bb8_storage)/sizeof(*data_020a4bb8_storage) &&
        data_020a4bb8 && data_020a4bb8[scene_id];
    ntr::video_set_minigame_unavailable(!available);
    if(!available)
        fprintf(stderr, "[native Rec Room] scene %u unavailable; selection kept open\n", scene_id);
    return available;
}
#endif
// Lifecycle fixtures seed one actor descriptor directly. Full bootstrap
// needs the scene/Player overlay resources and native factories only in game.
#if defined(SM64DS_GAME_TARGET)
#define DECLARE_PC_TEXSEQ_HANDLE(suffix) extern unsigned char data_ov002_0210##suffix[8];
PC_OV002_TEXSEQ_HANDLE_LIST(DECLARE_PC_TEXSEQ_HANDLE)
#undef DECLARE_PC_TEXSEQ_HANDLE
extern unsigned char data_ov002_0210e488[8];
extern unsigned char data_ov002_0210e4a0[8];
extern unsigned char data_ov002_0210e468[8];
extern unsigned char data_ov002_0210e470[8];
extern unsigned char data_ov002_0210e280[8];
extern unsigned char data_ov002_0210e228[8];
extern unsigned char data_ov002_0210e498[8];
extern unsigned short *data_0209d3b8;
extern "C" unsigned int data_0209d3b0 = 0;
extern void *data_ov002_020ff2f0[100];
extern unsigned char data_ov002_0210e798[8];
extern unsigned char data_ov002_0210e4f0[8];
extern unsigned char data_ov002_0210e3d8[8];
extern unsigned char data_ov002_0210e6c0[8];
extern unsigned char data_ov002_0210eb98[8];
extern unsigned char data_ov002_0210eb88[8];
extern unsigned char data_ov002_0210e4c0[8];
extern unsigned char data_ov002_02110aa4[8];
extern unsigned char data_ov002_0210a0fc[8];
extern unsigned char data_ov002_0210a104[8];
extern unsigned char data_ov002_0210a114[8];
extern unsigned char data_ov002_0210e840[8];
extern unsigned char data_ov002_0210e798[8];
extern unsigned char data_ov002_0210e4f0[8];
/* overlay_data emits raw ROM bytes; spell this table as words so its entries
   can be safely rebased in place during native startup. */
extern unsigned int data_ov002_020ff480[0xc2 * 4];
#define PC_PLAYER_ANIM_HANDLE(address, symbol) extern unsigned char symbol[8];
#include "player_anim_handles.inc"
#undef PC_PLAYER_ANIM_HANDLE
void *data_ov002_020ff790[4];
extern unsigned char data_ov002_021104b4[24];
extern PcMemberCallback<void> data_ov002_0211075c[7];
void func_ov002_020c72a4(void *self);
extern unsigned char data_ov002_0210e168[8];
extern unsigned char data_ov002_0210a68c[16];
extern unsigned char data_ov002_0210a69c[16];
extern unsigned char data_ov002_0210a6ac[16];
extern unsigned char data_ov002_0210ec50[8], data_ov002_0210ebb8[8];
extern unsigned char data_ov002_0210ec60[8], data_ov002_0210e818[8];
extern unsigned char data_ov002_0210e690[8], data_ov002_0210eb20[8];
extern unsigned char data_ov002_0210e758[8], data_ov002_0210e7a8[8];
extern unsigned char data_ov002_0210ec38[8], data_ov002_0210eb00[8];
extern unsigned char data_ov002_0210e790[8], data_ov002_0210e7f0[8];
extern void *_ZN13SharedFilePtr9ConstructEj(void *self, unsigned int fileID);
extern void hal_fill_model_vtable(void);
extern "C" void *daPly_c_classInit(void);
extern "C" void *dCamera_c_classInit(void);
extern "C" void pc_sync_actor_profile_table_cpp(void);
extern "C" void __sinit_ov002_02100560(void);
extern "C" void __sinit_ov002_021019d0(void);
extern "C" void __sinit_ov002_0210804c(void);
extern "C" void __sinit_ov065_0211c110(void);
#pragma comment(linker, "/alternatename:_data_ov002_0210a83c=??_7Player@@6B@")

static unsigned int pc_player_method_address(int (Player::*method)())
{
    unsigned int address = 0;
    memcpy(&address, &method, sizeof(address));
    return address;
}

static void __fastcall pc_level_enter_ground(Player *self, void *)
{
    func_ov002_020c72a4(self);
}

static void pc_fill_player_level_enter_callbacks()
{
    // Exact retail initializer order, decoded from its seven constant records.
    data_ov002_0211075c[0] = &Player::func_ov002_020c75f0;
    data_ov002_0211075c[1] = &Player::func_ov002_020c7350;
    data_ov002_0211075c[2] = &Player::func_ov002_020c71e0;
    data_ov002_0211075c[3] = &Player::func_ov002_020c7194;
    data_ov002_0211075c[4].address =
        reinterpret_cast<uintptr_t>(&pc_level_enter_ground);
    data_ov002_0211075c[4].adjustment = 0;
    data_ov002_0211075c[5] = &Player::func_ov002_020c70ac;
    data_ov002_0211075c[6] = &Player::func_ov002_020c6fe4;
}


static void *pc_resolve_player_anim_handle(unsigned int address)
{
    // Each generated global owns separate host storage. Preserve the exact
    // DS-address-to-symbol mapping instead of assuming contiguous native BSS.
    switch (address) {
#define PC_PLAYER_ANIM_HANDLE(address, symbol) case address: return symbol;
#include "player_anim_handles.inc"
#undef PC_PLAYER_ANIM_HANDLE
    default: return 0;
    }
}

static void *pc_resolve_player_texseq_handle(unsigned int address)
{
    switch (address) {
#define PC_CASE_TEXSEQ_HANDLE(suffix) case 0x0210##suffix: return data_ov002_0210##suffix;
        PC_OV002_TEXSEQ_HANDLE_LIST(PC_CASE_TEXSEQ_HANDLE)
#undef PC_CASE_TEXSEQ_HANDLE
    default:
        return 0;
    }
}

/* The retail ACTOR_SPAWN_TABLE contains ARM9 virtual addresses to profile
   records. Those values cannot be dereferenced by the Windows process. Keep
   the first boot profile in host storage so the initial BOOT scene constructor
   can read its execute/draw priorities after func_0201a054 selects it. */
struct PcActorProfile {
    void *factory;
    unsigned short behaviorPriority;
    unsigned short renderPriority;
};
#if defined(SM64DS_GAME_TARGET)
extern "C" void *daChScene_c_classInit(void);
extern "C" unsigned char g_profile_CH_ROOM[];
extern "C" void *daDoor_c_classInit(void);
extern "C" unsigned char g_profile_STAR_GATE[];
extern "C" void *dMap_c_classInit(void);
extern "C" void *dMeter_c_classInit(void);
static PcActorProfile pc_meter_profile = {(void *)&dMeter_c_classInit,334,334};
extern "C" void *daDemo_c_classInit(void);
extern "C" void *daC_Jugem_c_classInit(void);
extern "C" void *dScDSMT_c_classInit(void);
static PcActorProfile pc_dsmt_profile = {(void *)&dScDSMT_c_classInit,1,3};
extern "C" void *dScMiniGm_c_classInit(void);
// Overlay 5's original 8-byte profile: native factory, priorities 5 and 8.
static PcActorProfile pc_minigame_menu_profile = {(void *)&dScMiniGm_c_classInit,5,8};
extern "C" void *dScMgLuigi_c_classInit(void);
static PcActorProfile pc_wanted_profile = {(void *)&dScMgLuigi_c_classInit,366,366};
extern "C" void *dScMgCoin_c_classInit(void);
static PcActorProfile pc_coin_minigame_profile = {(void *)&dScMgCoin_c_classInit,378,378};
extern "C" void *dScMgBomroom_c_classInit(void);
static PcActorProfile pc_bomroom_minigame_profile = {(void *)&dScMgBomroom_c_classInit,370,370};
extern "C" void *dScMgCurling_c_classInit(void);
static PcActorProfile pc_curling_minigame_profile = {(void *)&dScMgCurling_c_classInit,374,374};
extern "C" void *dScMgCurling2_c_classInit(void);
static PcActorProfile pc_curling2_minigame_profile = {(void *)&dScMgCurling2_c_classInit,375,375};
extern "C" void *dScMgSmartball_c_classInit(void);
static PcActorProfile pc_smartball_minigame_profile = {(void *)&dScMgSmartball_c_classInit,376,376};
extern "C" void *dScMgCup_c_classInit(void);
static PcActorProfile pc_cup_minigame_profile = {(void *)&dScMgCup_c_classInit,361,361};
extern "C" void *dScMgPachinko_c_classInit(void);
static PcActorProfile pc_pachinko_minigame_profile = {(void *)&dScMgPachinko_c_classInit,368,368};
extern "C" void *dScMgPachinko2_c_classInit(void);
static PcActorProfile pc_pachinko2_minigame_profile = {(void *)&dScMgPachinko2_c_classInit,369,369};
extern "C" void *dScMgHanachan_c_classInit(void);
static PcActorProfile pc_hanachan_minigame_profile = {(void *)&dScMgHanachan_c_classInit,386,386};
extern "C" void *dScMgRoulette_c_classInit(void);
static PcActorProfile pc_roulette_minigame_profile = {(void *)&dScMgRoulette_c_classInit,383,383};
extern "C" void *dScMgSlot1_c_classInit(void);
static PcActorProfile pc_slot1_minigame_profile = {(void *)&dScMgSlot1_c_classInit,364,364};
extern "C" void *dScMgSlot3_c_classInit(void);
extern "C" void *dScMgSnowball_c_classInit(void);
static PcActorProfile pc_snowball_minigame_profile = {(void *)&dScMgSnowball_c_classInit,377,377};
static PcActorProfile pc_slot3_minigame_profile = {(void *)&dScMgSlot3_c_classInit,365,365};
extern "C" void *dScMgAmida_c_classInit(void);
static PcActorProfile pc_amida_minigame_profile = {(void *)&dScMgAmida_c_classInit,371,371};
extern "C" void *dScMgTeresa_c_classInit(void);
static PcActorProfile pc_teresa_minigame_profile = {(void *)&dScMgTeresa_c_classInit,387,387};
extern "C" void *dScMgMemory_c_classInit(void);
static PcActorProfile pc_memory_minigame_profile = {(void *)&dScMgMemory_c_classInit,362,362};
extern "C" void *dScMgMemory2_c_classInit(void);
static PcActorProfile pc_memory2_minigame_profile = {(void *)&dScMgMemory2_c_classInit,363,363};
extern "C" void *dScMgCard_c_classInit(void);
static PcActorProfile pc_card_minigame_profile = {(void *)&dScMgCard_c_classInit,379,379};
extern "C" void *dScMgMCarlo_c_classInit(void);
static PcActorProfile pc_mcarlo_minigame_profile = {(void *)&dScMgMCarlo_c_classInit,381,381};
extern "C" void *dScMgMCarlo2_c_classInit(void);
static PcActorProfile pc_mcarlo2_minigame_profile = {(void *)&dScMgMCarlo2_c_classInit,382,382};
extern "C" void *dScMgTrampoline_c_classInit(void);
static PcActorProfile pc_trampoline_minigame_profile = {(void *)&dScMgTrampoline_c_classInit,384,384};
extern "C" void *dScMgTrampoline2_c_classInit(void);
static PcActorProfile pc_trampoline2_minigame_profile = {(void *)&dScMgTrampoline2_c_classInit,385,385};
extern "C" void *dScMgJump_c_classInit(void);
static PcActorProfile pc_jump_minigame_profile = {(void *)&dScMgJump_c_classInit,372,372};
extern "C" void *dScMgJump2_c_classInit(void);
static PcActorProfile pc_jump2_minigame_profile = {(void *)&dScMgJump2_c_classInit,373,373};
extern "C" void *dScMgSound_c_classInit(void);
static PcActorProfile pc_sound_minigame_profile = {(void *)&dScMgSound_c_classInit,367,367};
extern "C" void *dScMg3DEsp_c_classInit(void);
static PcActorProfile pc_esp_minigame_profile = {(void *)&dScMg3DEsp_c_classInit,389,389};
extern "C" void *dScMgBSC_c_classInit(void);
static PcActorProfile pc_bsc_minigame_profile = {(void *)&dScMgBSC_c_classInit,388,388};
extern "C" void *dScMgPanel_c_classInit(void);
static PcActorProfile pc_panel_minigame_profile = {(void *)&dScMgPanel_c_classInit,380,380};
extern "C" void *dScMgFlower_c_classInit(void);
static PcActorProfile pc_flower_minigame_profile = {(void *)&dScMgFlower_c_classInit,390,390};
extern "C" void pc_demo_init_jugem_resources(void);
// local extern: these profile POD types are private to daCoin_c.cpp. Keep
// their canonical native factory/metadata records instead of duplicating them.
extern "C" unsigned char g_profile_COIN[];
extern "C" unsigned char g_profile_RED_COIN[];
extern "C" unsigned char g_profile_BLUE_COIN[];
extern "C" unsigned char g_profile_KURIBO[], g_profile_KURIBO_S[], g_profile_KURIBO_L[];
extern "C" void pc_goomba_init_resources();
extern "C" void pc_bombking_init_resources();
extern "C" void pc_goomboss_init_handles();
extern "C" void pc_buddy_init_resources(), pc_shutter_init_resources();
extern "C" void pc_chomp_init_resources(), pc_pile_init_resources(), pc_wanwan_fence_init_resources();
extern "C" void pc_lava_bridge_init_resources();
extern "C" unsigned char g_profile_FL_LONDON[];
extern "C" void *daObjFl_Seesaw_c_classInit();
extern "C" void pc_fl_seesaw_init_resources();
extern "C" unsigned char g_profile_WANWAN[], g_profile_WANWAN2[], g_profile_PILE[], g_profile_WANWAN_SHUTTER[];
extern "C" void pc_unchained_chomp_init_resources();
extern "C" void *daRedBombhei_c_classInit();
extern "C" void *daCnn_c_classInit(), *daWbm_c_classInit();
extern "C" void *daWarpkun_c_classInit();
extern "C" void *daObjMc_Metalnet_c_classInit();
extern "C" void *daObjMcWater_c_classInit();
extern "C" void pc_cannon_init_resources(), pc_waterbomb_init_resources();
extern "C" unsigned char g_profile_CANNON_SHUTTER[];
extern "C" unsigned char g_profile_BOMBKING[];
extern "C" void *daKuriKing_c_classInit_KURIKING();
extern "C" void *daKuriKing_c_classInit_KURIKING_VANISH();
extern "C" unsigned char g_profile_TREE[];
extern "C" unsigned char g_profile_SBIRD[];
extern "C" unsigned char g_profile_KINOPIO[];
extern "C" void pc_toad_init_resources();
extern "C" unsigned char g_profile_BOMBHEI[];
extern "C++" { extern SharedFilePtr data_ov102_0214e9c0, data_ov102_0214e9c8; }
extern "C" void *daYegg_c_classInit();
extern "C" void *daSoundObj_c_classInit();
extern "C" void pc_sound_obj_init_callbacks(void);
// MAP derives directly from dBase_c: its ROM profile is eight bytes.
static PcActorProfile pc_map_profile = {(void *)&dMap_c_classInit, 335, 335};
extern "C" void pc_door_init_tables(void);
struct PcNativeActorProfile {
    void *factory;
    unsigned short behaviorPriority, renderPriority;
    unsigned int flags;
    int clipOffsetY, clipRadius, clipDistance, farDistance;
};
static PcNativeActorProfile pc_goomboss_profile = {
    (void *)&daKuriKing_c_classInit_KURIKING, 198, 22, 0x34800000, 0, 0x100000, 0x3000000, 0x3000000
};
static PcNativeActorProfile pc_goomboss_vanish_profile = {
    (void *)&daKuriKing_c_classInit_KURIKING_VANISH, 199, 23, 0x24800002, 0, 0x100000, 0x3000000, 0x3000000
};
extern "C" void *da1up_c_classInit_ONEUPKINOKO();
extern "C" void *da1up_c_classInit_SCALEUP_KINOKO();
extern "C" void *daObjTatefuda_c_classInit();
extern "C" void *daObjC1Hikari_c_classInit();
extern "C" void *daSetSE_c_classInit();
extern "C" void *daObjHeart_c_classInit();
extern "C" void *daObjTh_Fall_Block_c_classInit();
extern "C" void *daObjBk_Fall_Block_c_classInit();
extern "C" void *daObjFl_Fall_Block_c_classInit();
extern "C" void *daObjKm2_Fall_Block_c_classInit();
extern "C" void *daTrsTrap_c_classInit_KAIDAN();
extern "C" void *daTrs_c_classInit_TERESA();
extern "C" void *daTrs_c_classInit_BOSS_TERESA();
extern "C" void *daTrsIcon_c_classInit();
extern "C" void *daTBasket_c_classInit();
static PcNativeActorProfile pc_boo_profile = {
    (void *)&daTrs_c_classInit_TERESA,209,49,6,0x64000,0x64000,0x1000000,0xa00000
};
extern "C" void *daFPknBall_c_classInit();
extern "C" void *daPkn_c_classInit();
extern "C" void *daSpd_c_classInit();
extern "C" void *daBgSnwmn_c_classInit();
static PcNativeActorProfile pc_big_snowman_profile={(void *)&daBgSnwmn_c_classInit,272,131,3,1,0x12c000,0x1000000,0x1000};
extern "C" void *daBgSnmBdy_c_classInit();
extern "C" void *daBgSnmHed_c_classInit();
static PcNativeActorProfile pc_big_snowman_body_profile={(void *)&daBgSnmBdy_c_classInit,274,133,2,0x82000,0x82000,0x1000000,0x1000000};
static PcNativeActorProfile pc_big_snowman_head_profile={(void *)&daBgSnmHed_c_classInit,273,132,3,0x96000,0x96000,0x1194000,0xbb8000};
extern "C" void *daObjIceBoard_c_classInit();
static PcNativeActorProfile pc_ice_board_profile={
    (void *)&daObjIceBoard_c_classInit,295,168,2,0,0x200000,0x1000000,0
};
extern "C" void *daPgBby_c_classInit();
extern "C" void *daPgMthr_c_classInit();
static PcNativeActorProfile pc_baby_penguin_profile = {
    (void *)&daPgBby_c_classInit,256,114,0x808282,0x28000,0x28000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_mother_penguin_profile = {
    (void *)&daPgMthr_c_classInit,257,115,3,0xa0000,0x96000,0x1000000,0xaf0000
};
static PcNativeActorProfile pc_scuttlebug_profile = {
    (void *)&daSpd_c_classInit,255,113,0x10000007,0x32000,0x46000,0x1000000,0x7d0000
};
static PcNativeActorProfile pc_piranha_profile = {
    (void *)&daPkn_c_classInit,250,108,0x10000002,0x64000,0xc8000,0x1000000,0x1000000
};
extern "C" void *daObjCtMecha10_c_classInit_CT_MECHA10();
extern "C" void *daObjCtMecha10_c_classInit_CT_MECHA12L();
extern "C" void *daObjCtMecha10_c_classInit_CT_MECHA12S();
static PcNativeActorProfile pc_mecha10_profile={
    (void *)&daObjCtMecha10_c_classInit_CT_MECHA10,119,242,2,0x60000,0x1000000,0x1000000,0
};
static PcNativeActorProfile pc_mecha12l_profile={
    (void *)&daObjCtMecha10_c_classInit_CT_MECHA12L,121,244,3,0x60000,0x250000,0x1000000,0
};
static PcNativeActorProfile pc_mecha12s_profile={
    (void *)&daObjCtMecha10_c_classInit_CT_MECHA12S,122,245,3,0x60000,0x250000,0x1000000,0
};
extern "C" void *daDkk_c_classInit();
extern "C" void *daDgr_c_classInit();
extern "C" void *daObjBk_Botaosi_c_classInit();
extern "C" void *daObjKi_Ita_c_classInit();
static PcNativeActorProfile pc_ki_ita_profile={
    (void *)&daObjKi_Ita_c_classInit,60,184,2,0,0x250000,0x2000000,0
};
extern "C" void *daObjBkBillboard_c_classInit();
static PcNativeActorProfile pc_bk_billboard_profile={
    (void *)&daObjBkBillboard_c_classInit,42,195,0,0,0x10000,0,0
};
extern "C" void *daObjBk_Dossunbar_c_classInit_BK_DOSSUNBAR_L();
extern "C" void *daObjBk_Dossunbar_c_classInit_BK_DOSSUNBAR_S();
static PcNativeActorProfile pc_dossunbar_large_profile={
    (void *)&daObjBk_Dossunbar_c_classInit_BK_DOSSUNBAR_L,53,207,2,0,0x500000,0x1000000,0
};
static PcNativeActorProfile pc_dossunbar_small_profile={
    (void *)&daObjBk_Dossunbar_c_classInit_BK_DOSSUNBAR_S,54,206,2,0,0x500000,0x1000000,0
};
static PcNativeActorProfile pc_knockdown_plank_profile={
    (void *)&daObjBk_Botaosi_c_classInit,44,197,2,0,0x1000000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_spindel_profile={
    (void *)&daDgr_c_classInit,163,73,0x12000002,0,0x320000,0x2000000,0x2000000
};
static PcNativeActorProfile pc_grindel_profile={
    (void *)&daDkk_c_classInit,162,72,0x12000002,0x100000,0x200000,0x1000000,0x1000000
};
extern "C" void *daDsn_c_classInit();
static PcNativeActorProfile pc_thwomp_profile={
    (void *)&daDsn_c_classInit,161,71,0x12000002,0x100000,0x200000,0x1000000,0x1000000
};
extern "C" void *daFPkn_c_classInit_PAKUN2();
extern "C" void *daFPkn_c_classInit_FIREPAKUN();
extern "C" void *daFPkn_c_classInit_FIREPAKUN_S();
static PcNativeActorProfile pc_piranha2_profile={
    (void *)&daFPkn_c_classInit_PAKUN2,253,111,0x10000006,0x50000,0x50000,0x1000000,0x500000
};
static PcNativeActorProfile pc_fire_piranha_profile={
    (void *)&daFPkn_c_classInit_FIREPAKUN,251,109,0x18000002,0x96000,0x12c000,0x1000000,0x500000
};
static PcNativeActorProfile pc_small_fire_piranha_profile={
    (void *)&daFPkn_c_classInit_FIREPAKUN_S,252,110,0x10000006,0x50000,0x50000,0x1000000,0x500000
};
static PcNativeActorProfile pc_boo_fireball_profile = {
    (void *)&daFPknBall_c_classInit,254,112,2,0x50000,0x50000,0x1000000,0x500000
};
extern "C" void *daLuigi_c_classInit();
static PcNativeActorProfile pc_luigi_reflection_profile = {
    (void *)&daLuigi_c_classInit,195,19,0x00800002,0x50000,0x50000,0x1f40000,0x1f40000
};
static PcNativeActorProfile pc_big_boo_profile = {
    (void *)&daTrs_c_classInit_BOSS_TERESA,210,50,6,0xc8000,0xc8000,0x1000000,0xa00000
};
static PcNativeActorProfile pc_boo_icon_profile = {
    (void *)&daTrsIcon_c_classInit,211,51,0,0,0x1000,0,0
};
static PcNativeActorProfile pc_boo_basket_profile = {
    (void *)&daTBasket_c_classInit,212,52,2,0x64000,0x64000,0x1000000,0xa00000
};
extern "C" void *daTrsTrap_c_classInit_BOOKSHELF();
extern "C" void *daBook_c_classInit_BOOK_SWITCH(), *daBook_c_classInit_SHOOT_BOOK();
extern "C" void *daBook_c_classInit_KILLER_BOOK(), *daBookGen_c_classInit();
extern "C" void *daChair_c_classInit(), *daPiano_c_classInit();
extern "C" unsigned char g_profile_RC_CARPET[];
extern "C" void *daObjRc_Dorifu_c_classInit();
extern "C" void *daObjRc_Guruguru_c_classInit();
static PcNativeActorProfile pc_rainbow_triangles_profile = {(void *)&daObjRc_Dorifu_c_classInit,123,253,0,0x500000,0x1000000,0x2000000,0};
static PcNativeActorProfile pc_rainbow_arm_profile = {(void *)&daObjRc_Guruguru_c_classInit,132,262,2,0,0x800000,0x2000000,0};
extern "C" void *daObjRc_Kaitendai_c_classInit();
extern "C" void *daObjRc_Tikuwa_c_classInit();
extern "C" unsigned char g_profile_BAR[];
extern "C" void *daObjRcBuranko_c_classInit();
static PcNativeActorProfile pc_rainbow_swing_profile = {(void *)&daObjRcBuranko_c_classInit,127,257,2,0,16777216,33554432,0};
static PcNativeActorProfile pc_rainbow_donut_profile = {(void *)&daObjRc_Tikuwa_c_classInit,126,256,33554438,307200,2048000,32768000,3276800};
extern "C" void *daIbl_c_classInit();
extern "C" void *daKpa_c_classInit(), *daKpaTail_c_classInit(), *daKpaFire_c_classInit(), *daKirai_c_classInit(), *daObjKey_c_classInit_OBJ_KEY();
extern "C" void *daObjKey_c_classInit_LAST_STAR();
// Cartridge ov060 profiles. Preview remains opt-in until boss runtime acceptance.
static PcNativeActorProfile pc_bowser_profile = {(void *)&daKpa_c_classInit,279,143,67108864,409600,409600,16777216,16777216};
extern "C" void *daKpa2Bg_c_classInit();
extern "C" void *daKpa3Bg_c_classInit();
static PcNativeActorProfile pc_firesea_arena_profile = {
    (void *)&daKpa2Bg_c_classInit,166,145,0,0,0x1388000,0x1388000,0x1388000
};
static PcNativeActorProfile pc_sky_arena_profile = {
    (void *)&daKpa3Bg_c_classInit,167,146,0,0x190000,0x190000,0x1000000,0x1900000
};
static PcNativeActorProfile pc_bowser_tail_profile = {(void *)&daKpaTail_c_classInit,278,142,128,409600,409600,16777216,16777216};
static PcNativeActorProfile pc_bowser_fire_profile = {(void *)&daKpaFire_c_classInit,280,144,2,327680,327680,16777216,8388608};
static PcNativeActorProfile pc_bowser_mine_profile = {(void *)&daKirai_c_classInit,284,147,2,0,1638400,98304000,0};
static PcNativeActorProfile pc_bowser_key_profile = {(void *)&daObjKey_c_classInit_OBJ_KEY,282,149,536870914,409600,409600,16384000,16384000};
static PcNativeActorProfile pc_last_star_profile = {
    (void *)&daObjKey_c_classInit_LAST_STAR,283,150,536870914,409600,1228800,16384000,16384000
};
extern "C" void *daOwl_c_classInit();
static PcNativeActorProfile pc_owl_profile = {(void *)&daOwl_c_classInit,234,89,0,409600,819200,16777216,16777216};
extern "C" void *daObjPathLift_c_classInit();
extern "C" void *daObjSm_Lift_c_classInit();
static_assert(sizeof(daObjSm_Lift_c)==0x354, "native ski lift layout");
static_assert(offsetof(daObjSm_Lift_c,mPathId)==0x334, "native ski lift path offset");
static PcNativeActorProfile pc_ski_lift_profile = {
    (void *)&daObjSm_Lift_c_classInit,63,230,2,0,0x300000,0x1000000,0
};
static PcNativeActorProfile pc_path_lift_profile = {
    (void *)&daObjPathLift_c_classInit,31,299,2,0,0x300000,0x1000000,0x1000000
};
extern "C" void *daUdlift_c_classInit_UDLIFT_TERESA();
extern "C" void *daUdlift_c_classInit_UDLIFT(), *daUdlift_c_classInit_RC_RIFT02();
extern "C" void *daObjCasket_c_classInit();
extern "C" void *daEykn_c_classInit_EYEKUN(), *daEykn_c_classInit_EYEKUN_BOSS(), *daEyBm_c_classInit();
static PcNativeActorProfile pc_mri_profile={(void *)&daEykn_c_classInit_EYEKUN,262,120,0x10000003,0,0x5f000,0x1000000,0xbb8000};
static PcNativeActorProfile pc_big_mri_profile={(void *)&daEykn_c_classInit_EYEKUN_BOSS,263,121,0x10000003,0,0xbe000,0x1000000,0xbb8000};
static PcNativeActorProfile pc_mri_beam_profile={(void *)&daEyBm_c_classInit,264,122,2,0,0x19000,0x1000000,0x1000000};
static PcNativeActorProfile pc_casket_profile = {(void *)&daObjCasket_c_classInit,64,159,0x2000002,0x100000,0x300000,0x1000000,0};
static PcNativeActorProfile pc_haunt_lift_profile = {
    (void *)&daUdlift_c_classInit_UDLIFT_TERESA,32,300,0x1000002,0,0x1f4000,0xaf0000,0x4b0000
};
static PcNativeActorProfile pc_hmc_lift_profile = {
    (void *)&daUdlift_c_classInit_UDLIFT,33,301,0x1000002,0,0x1f4000,0xaf0000,0x4b0000
};
static PcNativeActorProfile pc_ironball_profile = {(void *)&daIbl_c_classInit,220,69,2,409600,8192000,25165824,25165824};
extern "C" unsigned char g_profile_SECRET_COIN[];
extern "C" void *daObjBC_Switch_c_classInit();
static PcNativeActorProfile pc_blue_coin_switch_profile = {
    (void *)&daObjBC_Switch_c_classInit,10,331,2,0xc8000,0xc8000,0x1000000,0x1000000
};
extern "C" void *daObjPushblock_c_classInit();
extern "C" void *daObjBlockItemTag_c_classInit_BLK_SLVSTAR_TAG();
extern "C" void *daObjBlockItemTag_c_classInit_BLK_OKINOKO_TAG();
extern "C" void *daObjBlockItemTag_c_classInit_BLK_SKINOKO_TAG();
extern "C" void *daObjBlockItemTag_c_classInit_BLK_GNSHELL_TAG();
extern "C" void *daObjNumber_c_classInit();
extern "C" PcNativeActorProfile g_profile_C1_TRAP;
extern "C" void *daObjC1Peach_c_classInit();
static PcNativeActorProfile pc_c1_peach_profile = {(void *)&daObjC1Peach_c_classInit,38,325,0,0,0x1000,0,0};
extern "C" PcNativeActorProfile g_profile_BAKUBAKU;
extern "C" void *daObjCloset_c_classInit();
static PcNativeActorProfile pc_closet_profile = {(void *)&daObjCloset_c_classInit,182,165,0,0,0x1000000,0,0};
extern "C" void *daHyuhyu_c_classInit();
static PcNativeActorProfile pc_fwoosh_profile = {(void *)&daHyuhyu_c_classInit,231,86,3,0x64000,0x12c000,0x1000000,0x1000000};
extern "C" void *daObjKinokoTag_c_classInit_KINOKO_TAG();
extern "C" void *daObjKinokoTag_c_classInit_KINOKO_CREATE_TAG();
static PcNativeActorProfile pc_kinoko_create_tag_profile = {
    (void *)&daObjKinokoTag_c_classInit_KINOKO_CREATE_TAG,319,317,0,0,0,0,0
};
static PcNativeActorProfile pc_kinoko_tag_profile = {
    (void *)&daObjKinokoTag_c_classInit_KINOKO_TAG,320,318,3,0x60000,0x200000,0x1000000,0
};
extern "C" void pc_init_number_resources();
static PcNativeActorProfile pc_push_block_profile = {
    (void *)&daObjPushblock_c_classInit,192,31,2,0x96000,0x12c000,0x1000000,0
};
static PcNativeActorProfile pc_silver_star_block_tag_profile = {
    (void *)&daObjBlockItemTag_c_classInit_BLK_SLVSTAR_TAG,324,322,2,0x60000,0x200000,0x1000000,0
};
static PcNativeActorProfile pc_oneup_block_tag_profile = {
    (void *)&daObjBlockItemTag_c_classInit_BLK_OKINOKO_TAG,321,319,2,0x60000,0x200000,0x1000000,0
};
static PcNativeActorProfile pc_mega_block_tag_profile = {
    (void *)&daObjBlockItemTag_c_classInit_BLK_SKINOKO_TAG,322,320,2,0x60000,0x200000,0x1000000,0
};
static PcNativeActorProfile pc_shell_block_tag_profile = {
    (void *)&daObjBlockItemTag_c_classInit_BLK_GNSHELL_TAG,323,321,2,0x60000,0x200000,0x1000000,0
};
extern "C" void *daObjTbox_c_classInit(), *daObjAbuku_c_classInit();
extern "C" void *daObjShell_c_classInit();
extern "C" void *daManta_c_classInit(), *daWater_Ring_c_classInit();
static PcNativeActorProfile pc_manta_profile = {
    (void *)&daManta_c_classInit,226,80,3,0x64000,0x3e8000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_water_ring_profile = {
    (void *)&daWater_Ring_c_classInit,244,102,2,0x64000,0xc8000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_clam_profile = {
    (void *)&daObjShell_c_classInit,315,313,3,0x60000,0x100000,0x2000000,0
};
extern "C" void *daObjKsWater_c_classInit();
extern "C" void *daObjKi_Fune_c_classInit_KI_FUNE();
extern "C" void *daObjKi_Fune_c_classInit_KI_FUNE_UP();
extern "C" void *daMoray_c_classInit();
// Original ov017 KS_MIZU descriptor: water waits for all room chests.
static PcNativeActorProfile pc_ship_water_profile = {
    (void *)&daObjKsWater_c_classInit,62,186,0,0,0xa000,0,0
};
static PcNativeActorProfile pc_bay_sunken_ship_profile = {
    (void *)&daObjKi_Fune_c_classInit_KI_FUNE,56,180,2,0x600000,0x1500000,0x3000000,0
};
static PcNativeActorProfile pc_bay_raised_ship_profile = {
    (void *)&daObjKi_Fune_c_classInit_KI_FUNE_UP,57,181,2,0x600000,0x1500000,0x3000000,0
};
static PcNativeActorProfile pc_moray_profile = {
    (void *)&daMoray_c_classInit,242,98,0,0,0x3e8000,0x1f40000,0x1f40000
};
static PcNativeActorProfile pc_treasure_chest_profile = {
    (void *)&daObjTbox_c_classInit,13,160,3,0x64000,0xc8000,0x1000000,0
};
static PcNativeActorProfile pc_air_bubble_profile = {
    (void *)&daObjAbuku_c_classInit,291,161,0,0x60000,0x200000,0x1000000,0
};
static PcNativeActorProfile pc_number_profile = {
    (void *)&daObjNumber_c_classInit,330,332,0x4800000,0,0xa000,0,0
};
extern "C" void *daObjWc_Obj05_c_classInit();
extern "C" void *daObjWc_Obj04_c_classInit();
static PcNativeActorProfile pc_wdw_switch_plank_profile = {
    (void *)&daObjWc_Obj04_c_classInit,98,274,2,0x60000,0x100000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_wdw_cage_lift_profile = {
    (void *)&daObjWc_Obj05_c_classInit,99,275,2,0,0x250000,0x2000000,0x2000000
};
extern "C" void *daObjWc_Obj07_c_classInit();
static PcNativeActorProfile pc_wdw_disc_profile = {(void *)&daObjWc_Obj07_c_classInit,94,270,2,0,0x110000,0x1c20000,0x640000};
extern "C" void *daObjKm3_Kaitendai_c_classInit();
static PcNativeActorProfile pc_sky_disc_profile = {(void *)&daObjKm3_Kaitendai_c_classInit,156,227,2,0,0x380000,0x2000000,0};
static PcNativeActorProfile pc_rainbow_disc_profile = {(void *)&daObjRc_Kaitendai_c_classInit,129,259,2,409600,4096000,29491200,6553600};
static PcNativeActorProfile pc_rainbow_lift_profile = {
    (void *)&daUdlift_c_classInit_RC_RIFT02,131,261,0x1000002,0,0x1f4000,0xaf0000,0x4b0000
};
static PcNativeActorProfile pc_haunted_chair_profile = {
    (void *)&daChair_c_classInit,326,326,2,0x64000,0x64000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_mad_piano_profile = {
    (void *)&daPiano_c_classInit,249,107,3,0x60000,0x200000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_bookshelf_profile = {
    (void *)&daTrsTrap_c_classInit_BOOKSHELF,158,55,0,0x64000,0x64000,0x1000000,0xa00000
};
static PcNativeActorProfile pc_book_switch_profile = {
    (void *)&daBook_c_classInit_BOOK_SWITCH,213,54,2,0x64000,0x64000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_shoot_book_profile = {
    (void *)&daBook_c_classInit_SHOOT_BOOK,325,327,2,0x64000,0x64000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_killer_book_profile = {
    (void *)&daBook_c_classInit_KILLER_BOOK,327,328,0x10000002,0x64000,0x64000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_book_generator_profile = {
    (void *)&daBookGen_c_classInit,328,329,1,0x64000,0x64000,0x1000000,0x1000000
};
extern "C" void *daTrsTrap_c_classInit_MERRYGOROUND();
extern "C" void *daTrsTrap_c_classInit_TERESAPIT();
static PcNativeActorProfile pc_kaidan_profile = {
    (void *)&daTrsTrap_c_classInit_KAIDAN,65,53,0,0x64000,0x64000,0x1000000,0xa00000
};
static PcNativeActorProfile pc_teresapit_profile = {
    (void *)&daTrsTrap_c_classInit_TERESAPIT,160,57,0,0x64000,0x64000,0x1000000,0xa00000
};
static PcNativeActorProfile pc_merry_go_round_profile = {
    (void *)&daTrsTrap_c_classInit_MERRYGOROUND,159,56,0,0x64000,0x64000,0x1000000,0xa00000
};
static PcNativeActorProfile pc_th_fall_block_profile = {
    (void *)&daObjTh_Fall_Block_c_classInit,66,209,2,0,0x80000,0x1000000,0
};
static PcNativeActorProfile pc_fortress_fall_block_profile = {
    (void *)&daObjBk_Fall_Block_c_classInit,45,198,2,0,0xf0000,0x1000000,0
};
extern "C" void *daESwitch_c_classInit(), *daECreate_c_classInit();
static PcNativeActorProfile pc_enemy_switch_profile = {
    (void *)&daESwitch_c_classInit,357,357,0,0,0,0,0
};
static PcNativeActorProfile pc_enemy_spawner_profile = {
    (void *)&daECreate_c_classInit,358,358,0,0,0,0,0
};
static PcNativeActorProfile pc_lava_fall_block_profile = {
    (void *)&daObjFl_Fall_Block_c_classInit,83,291,2,0x60000,0x150000,0x1000000,0
};
static PcNativeActorProfile pc_firesea_fall_block_profile = {
    (void *)&daObjKm2_Fall_Block_c_classInit,139,210,2,0x60000,0x150000,0x1000000,0
};
extern "C" void *daObjYajirusi_c_classInit_YAJIRUSI_L(),*daObjYajirusi_c_classInit_YAJIRUSI_R();
static PcNativeActorProfile pc_arrow_left_profile = {
    (void *)&daObjYajirusi_c_classInit_YAJIRUSI_L,299,188,2,0xc0000,0xe0000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_arrow_right_profile = {
    (void *)&daObjYajirusi_c_classInit_YAJIRUSI_R,300,189,2,0xc0000,0xe0000,0x1000000,0x1000000
};
// Original ov002 HEART descriptor at02109c50, native constructor.
static PcNativeActorProfile pc_healing_heart_profile = {
    (void *)&daObjHeart_c_classInit,297,170,3,0x60000,0x60000,0x1000000,0x1000000
};
// Original ov002 SET_SE descriptor at0210b47c, native constructor.
static PcNativeActorProfile pc_ambient_sound_profile = {
    (void *)&daSetSE_c_classInit,350,350,0x64800000,0,0x1000,0,0
};
// Original ov010 C1_HIKARI descriptor at02112b84, native constructor.
static PcNativeActorProfile pc_castle_light_profile = {
    (void *)&daObjC1Hikari_c_classInit,37,324,3,0,0x7d0000,0xfa0000,0
};
extern "C" void *daObjBlockS_c_classInit();
extern "C" void *daBttBk_c_classInit();
extern "C" void *daObjFl_Block_c_classInit();
extern "C" void *daObjFl_Koma_D_c_classInit();
extern "C" void *daObjCvNewsLift_c_classInit();
static PcNativeActorProfile pc_news_lift_profile={
    (void *)&daObjCvNewsLift_c_classInit,68,139,6,0,0x2a8000,0x1900000,0x1900000
};
extern "C" void *daObjFl_KomaU_c_classInit();
static PcNativeActorProfile pc_fl_koma_u_profile={
    (void *)&daObjFl_KomaU_c_classInit,81,289,2,0x60000,0x380000,0x2000000,0
};
// Original ov022 FL_KOMA_D descriptor.
static PcNativeActorProfile pc_fl_koma_d_profile={
    (void *)&daObjFl_Koma_D_c_classInit,80,288,2,0x60000,0x380000,0x2000000,0
};
static PcNativeActorProfile pc_fl_block_profile={
    (void *)&daObjFl_Block_c_classInit,74,282,2,0x80000,0x150000,0x2000000,0x2000000
};
// Original ov080 BATTA_BLOCK descriptor.
static PcNativeActorProfile pc_batta_block_profile = {
    (void *)&daBttBk_c_classInit,193,123,0x8283,0x32000,0x5a000,0x1000000,0x1000000
};
extern "C" void *daObjHsBillboard_c_classInit_HS_MOON();
extern "C" void *daObjHsBillboard_c_classInit_HS_STAR();
extern "C" void *daObjHsBillboard_c_classInit_HS_Y_STAR();
extern "C" void *daObjHsBillboard_c_classInit_HS_B_STAR();
// Original ov031 slide decoration descriptors.
static PcNativeActorProfile pc_hs_moon_profile = {
    (void *)&daObjHsBillboard_c_classInit_HS_MOON,302,191,0,0,0x10000,0,0
};
static PcNativeActorProfile pc_hs_star_profile = {
    (void *)&daObjHsBillboard_c_classInit_HS_STAR,303,192,0,0,0x10000,0,0
};
static PcNativeActorProfile pc_hs_y_star_profile = {
    (void *)&daObjHsBillboard_c_classInit_HS_Y_STAR,304,193,0,0,0x10000,0,0
};
static PcNativeActorProfile pc_hs_b_star_profile = {
    (void *)&daObjHsBillboard_c_classInit_HS_B_STAR,305,194,0,0,0x10000,0,0
};
// Original ov098 BLOCK_S descriptor at0213c510 with its native factory.
static PcNativeActorProfile pc_crate_profile = {
    (void *)&daObjBlockS_c_classInit,194,37,0x82,0x32000,0x64000,0x1000000,0x1000000
};
// Original ov002 TATEFUDA descriptor, with the native constructor.
static PcNativeActorProfile pc_signpost_profile = {
    (void *)&daObjTatefuda_c_classInit,184,167,0x82,0x40000,0x80000,0x1000000,0x1000000
};
// Original ONEUPKINOKO descriptor with its native factory.
static PcNativeActorProfile pc_oneup_profile = {
    (void *)&da1up_c_classInit_ONEUPKINOKO,276,140,3,0x32000,0x12c000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_mega_mushroom_profile = {
    (void *)&da1up_c_classInit_SCALEUP_KINOKO,277,141,3,0x32000,0x12c000,0x1000000,0x1000000
};
extern "C" void *daObj1UpLogo_c_classInit();
static PcNativeActorProfile pc_oneup_logo_profile = {
    (void *)&daObj1UpLogo_c_classInit,331,333,0x4800000,0,0xa000,0,0
};
extern "C" void *daObjHatenaBlock_c_classInit_ITEM_BLOCK();
extern "C" void *daObjHatenaBlock_c_classInit_VS_ITEM_BLOCK();
extern "C" void *daObjHatenaBlock_c_classInit_CAP_BLOCK_M();
extern "C" void *daObjHatenaBlock_c_classInit_CAP_BLOCK_W();
extern "C" void *daObjHatenaBlock_c_classInit_CAP_BLOCK_L();
extern "C" void *daShl_c_classInit();
extern "C" void pc_init_shell_resources();
extern "C" void *daObjHatenaBlock_c_classInit_HATENA_BLOCK();
extern "C" unsigned char g_profile_POWER_UP_ITEM[];
extern "C" unsigned char g_profile_HATENA_SWITCH[];
extern "C" void *daFeather_c_classInit();
static PcNativeActorProfile pc_feather_profile = {
    (void *)&daFeather_c_classInit,345,345,2,0x60000,0x200000,0x1000000,0x1000000
};
// Original ov102 HATENA_BLOCK descriptor, with the native constructor.
static PcNativeActorProfile pc_question_block_profile = {
    (void *)&daObjHatenaBlock_c_classInit_HATENA_BLOCK,20,38,2,0x60000,0x100000,0x1000000,0x1000000
};
// Original ov102 ITEM_BLOCK descriptor; only its constructor is native.
static PcNativeActorProfile pc_item_block_profile = {
    (void *)&daObjHatenaBlock_c_classInit_ITEM_BLOCK,21,39,2,0x60000,0x100000,0x1000000,0x1000000
};
// Original ov102 VS_ITEM_BLOCK descriptor, with its native constructor.
static PcNativeActorProfile pc_vs_item_block_profile = {
    (void *)&daObjHatenaBlock_c_classInit_VS_ITEM_BLOCK,22,40,2,0x60000,0x100000,0x1000000,0x1000000
};
// Original ov102 character cap blocks, using the native block constructors.
static PcNativeActorProfile pc_mario_cap_block_profile = {
    (void *)&daObjHatenaBlock_c_classInit_CAP_BLOCK_M,23,41,2,0x60000,0x100000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_wario_cap_block_profile = {
    (void *)&daObjHatenaBlock_c_classInit_CAP_BLOCK_W,24,42,2,0x60000,0x100000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_luigi_cap_block_profile = {
    (void *)&daObjHatenaBlock_c_classInit_CAP_BLOCK_L,25,43,2,0x60000,0x100000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_shell_profile = {
    (void *)&daShl_c_classInit,285,151,2,0x64000,0x64000,0x1000000,0x640000
};
static_assert(sizeof(PcNativeActorProfile) == 0x1c, "native actor descriptor");
extern "C" void *daRNk_c_classInit(), *daRFlag_c_classInit();
extern "C" void *daNknk_c_classInit_NOKONOKO(), *daNknk_c_classInit_NOKONOKO_S();
extern "C" void pc_nknk_init_resources();
extern "C" void *daPukupuku_c_classInit();
extern "C" void pc_puku_init_resources();
extern "C" void *daShark_c_classInit();
extern "C" void *daWater_Hakidasi_c_classInit();
extern "C" void *daWater_Tatumaki_c_classInit();
static PcNativeActorProfile pc_whirlpool_profile = {
    (void *)&daWater_Tatumaki_c_classInit,246,104,2,0x1000000,0x1000000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_water_spout_profile = {
    (void *)&daWater_Hakidasi_c_classInit,245,103,2,0x1000000,0x1000000,0x1000000,0x1000000
};
extern "C" void pc_shark_init_resources();
static PcNativeActorProfile pc_shark_profile = {
    (void *)&daShark_c_classInit,225,79,3,0x64000,0x258000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_puku_profile = {
    (void *)&daPukupuku_c_classInit,227,81,3,0x64000,0x64000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_nknk_profile = {
    (void *)&daNknk_c_classInit_NOKONOKO,203,27,0x10000006,0x64000,0x64000,0x1000000,0x640000
};
static PcNativeActorProfile pc_nknk_small_profile = {
    (void *)&daNknk_c_classInit_NOKONOKO_S,204,28,0x10000006,0x32000,0x32000,0x6a4000,0x800000
};
// Original ov062 race actor and finish flag descriptors, native constructors.
static PcNativeActorProfile pc_koopa_race_profile = {
    (void *)&daRNk_c_classInit,188,29,0x00800002,0xc8000,0xc8000,0x17d0000,0x17d0000
};
static PcNativeActorProfile pc_koopa_flag_profile = {
    (void *)&daRFlag_c_classInit,205,30,2,0x190000,0x190000,0x13e8000,0x13e8000
};
extern "C" void *daObjRotateUpdownLift_c_classInit_UPDOWN_LIFT();
extern "C" void *daObjRotateUpdownLift_c_classInit_HS_UPDOWN_LIFT();
extern "C" void *daObjKm1_Ukishima_c_classInit();
extern "C" void *daObjSimpleLift_c_classInit_KM1_DERU();
extern "C" void *daObjSimpleLift_c_classInit_KM2_RIFUT01();
extern "C" void *daObjSimpleLift_c_classInit_KM3_DERU01();
extern "C" void *daObjSimpleLift_c_classInit_BK_TRANSBAR();
static PcNativeActorProfile pc_fortress_sliding_profile = {
    (void *)&daObjSimpleLift_c_classInit_BK_TRANSBAR,55,208,2,0,0x350000,0x1000000,0
};
extern "C" void *daObjSimpleLift_c_classInit_KM3_DERU02();
static PcNativeActorProfile pc_sky_extending_profile = {
    (void *)&daObjSimpleLift_c_classInit_KM3_DERU01,154,225,2,0,0x350000,0x2000000,0
};
static PcNativeActorProfile pc_sky_upper_extending_profile = {
    (void *)&daObjSimpleLift_c_classInit_KM3_DERU02,155,226,2,0,0x350000,0x2000000,0
};
extern "C" void *daObjSimpleLift_c_classInit_KM2_RIFUT02();
extern "C" void *daObjSimpleLift_c_classInit_RC_RIFT01();
static PcNativeActorProfile pc_firesea_rectangle_profile = {(void *)&daObjSimpleLift_c_classInit_KM2_RIFUT02,146,217,2,0,0x350000,0x1000000,0};
static PcNativeActorProfile pc_rainbow_sliding_profile = {(void *)&daObjSimpleLift_c_classInit_RC_RIFT01,124,254,2,0,0x350000,0x1000000,0};
static PcNativeActorProfile pc_firesea_sliding_profile = {
    (void *)&daObjSimpleLift_c_classInit_KM2_RIFUT01,147,218,2,0,0x350000,0x1000000,0
};
extern "C" void *daObjWc_Obj02_c_classInit();
extern "C" void *daObjWc_Obj03_c_classInit(), *daObjWc_Mizu_c_classInit();
static PcNativeActorProfile pc_wdw_crystal_profile = {(void *)&daObjWc_Obj03_c_classInit,97,273,2,0,0x40000,0x1000000,0};
static PcNativeActorProfile pc_wdw_water_profile = {(void *)&daObjWc_Mizu_c_classInit,101,277,0,0x96000,0x96000,0xfa0000,0xfa0000};
extern "C" void *daObjWcObj01_c_classInit(), *daObjWcObj06_c_classInit();
static PcNativeActorProfile pc_wdw_square_board_profile = {(void *)&daObjWcObj01_c_classInit,95,271,2,0x60000,0x300000,0x2000000,0};
static PcNativeActorProfile pc_wdw_long_board_profile = {(void *)&daObjWcObj06_c_classInit,100,276,2,0x60000,0x300000,0x2000000,0};
static PcNativeActorProfile pc_wdw_arrow_lift_profile = {(void *)&daObjWc_Obj02_c_classInit,96,272,2,0,0x100000,0x1000000,0x1000000};
static PcNativeActorProfile pc_dark_world_extending_profile = {(void *)&daObjSimpleLift_c_classInit_KM1_DERU,138,179,2,0,0x400000,0x2000000,0};
extern "C" void *daLinelift2_c_classInit_KM2_SUSUMU();
extern "C" void *daLinelift2_c_classInit_KM3_LIFT();
extern "C" unsigned char g_profile_KM2_GURA[];
extern "C" unsigned char g_profile_FL_GURA[];
extern "C" void *daObjFl_UkiKi_c_classInit();
static PcNativeActorProfile pc_lll_bob_profile = {
    (void *)&daObjFl_UkiKi_c_classInit,82,290,6,0x80000,0x200000,0x2000000,0
};
extern "C" void *daObjFl_Ukiyuka_c_classInit_FL_UKIYUKA();
extern "C" void *daObjFl_Ukiyuka_c_classInit_FL_UKIYUKA_L();
static PcNativeActorProfile pc_lava_float_small_profile = {
    (void *)&daObjFl_Ukiyuka_c_classInit_FL_UKIYUKA, 75, 283, 2, 0, 0x650000, 0x2000000, 0
};
static PcNativeActorProfile pc_lava_float_large_profile = {
    (void *)&daObjFl_Ukiyuka_c_classInit_FL_UKIYUKA_L, 76, 284, 2, 0, 0x1000000, 0x2000000, 0
};
extern "C" void *daObjFl_Ring_c_classInit();
extern "C" void *daObjFlMaruta_c_classInit();
extern "C" void *daObjHmMaruta_c_classInit();
extern "C" void *daObjHmBskt_c_classInit();
extern "C" void *daMky_c_classInit_MONKEY_STAR(), *daMky_c_classInit_MONKEY_THIEF();
extern "C" void *daObj_volcanoCannon_c_classInit();
extern "C" void *daObjFl_Amilift_c_classInit();
extern "C" void *daObjEwmIceBlock_c_classInit();
extern "C" void *daObjIceBlock_c_classInit();
extern "C" void *daObjEwbIce_c_classInit_EWB_ICE_A();
extern "C" void *daObjEwbIce_c_classInit_EWB_ICE_B();
extern "C" void *daObjEwbIce_c_classInit_EWB_ICE_C();
extern "C" unsigned char g_profile_FM_BATTAN[];
extern "C" unsigned char g_profile_LAVA[];
extern "C" unsigned char g_profile_OBJ_RED_FIRE[];
extern "C" unsigned char g_profile_OBJ_BLUE_FIRE[];
extern "C" void *daBbl_c_classInit();
extern "C" void *daObjFlamethrower_c_classInit();
static PcNativeActorProfile pc_flamethrower_profile = {
    (void *)&daObjFlamethrower_c_classInit, 318, 316, 2, 0, 0x500000, 0x1000000, 0
};
static PcNativeActorProfile pc_lava_bubble_profile = {
    (void *)&daBbl_c_classInit, 214, 58, 2, 0x64000, 0x64000, 0x1000000, 0x640000
};
static PcNativeActorProfile pc_lava_mesh_lift_profile = {
    (void *)&daObjFl_Amilift_c_classInit, 69, 303, 2, 0x80000, 0x1d0000, 0x2000000, 0x2000000
};
static PcNativeActorProfile pc_moving_ice_profile = {
    (void *)&daObjEwmIceBlock_c_classInit, 173, 15, 2, 0, 0x400000, 0x2000000, 0
};
extern "C" void *daObjBkKillerdai_c_classInit();
extern "C" void *daKlr_c_classInit();
static PcNativeActorProfile pc_bill_launcher_profile = {(void *)&daObjBkKillerdai_c_classInit,43,196,2,0,0x200000,0x1000000,0};
static PcNativeActorProfile pc_bill_profile = {(void *)&daKlr_c_classInit,222,76,2,0,0x64000,0x1000000,0x500000};
extern "C" void *daSlide_Box_c_classInit();
static PcNativeActorProfile pc_slide_box_profile = {(void *)&daSlide_Box_c_classInit,313,312,2,0x96000,0x12c000,0x2000000,0x2000000};
extern "C" void *daObjDpBrock_c_classInit();
static PcNativeActorProfile pc_pyramid_step_profile = {(void *)&daObjDpBrock_c_classInit,87,246,2,0xfa000,0x1f4000,0x1900000,0xc80000};
extern "C" void *daMcFlag_c_classInit();
extern "C" void *daObjRc_Hane_c_classInit();
extern "C" void *daBtfly_c_classInit();
extern "C" void *daBasabasa_c_classInit();
static PcNativeActorProfile pc_castle_flag_profile = {(void *)&daMcFlag_c_classInit,342,342,0x20000003,0xc8000,0xc8000,0x3000000,0};
static PcNativeActorProfile pc_rainbow_wing_profile = { (void *)&daObjRc_Hane_c_classInit, 125, 255, 2, 0, 0x1f4000, 0x1f40000, 0x1f40000 };
static PcNativeActorProfile pc_swoop_profile = {(void *)&daBasabasa_c_classInit,237,92,3,0x64000,0xc8000,0x1000000,0x1000000};
static PcNativeActorProfile pc_butterfly_profile = { (void *)&daBtfly_c_classInit, 336, 336, 65538, 204800, 204800, 16777216, 3276800 };
extern "C" void *daGmch_c_classInit();
static PcNativeActorProfile pc_moneybags_profile = {
    (void *)&daGmch_c_classInit, 261, 119, 0x10000007, 0x3f000, 0x50000, 0x1000000, 0xa28000
};
extern "C" void *daHuwa_c_classInit();
static PcNativeActorProfile pc_spindrift_profile = {
    (void *)&daHuwa_c_classInit, 312, 311, 0x10000003, 0x50000, 0x50000, 0x1000000, 0x7d0000
};
extern "C" void *daFish_c_classInit();
static PcNativeActorProfile pc_fish_profile = {
    (void *)&daFish_c_classInit, 344, 344, 0x00010002, 0, 0x1e000, 0x1000000, 0x4b0000
};
extern "C" void *daObjWakame_c_classInit();
static PcNativeActorProfile pc_wakame_profile = {
    (void *)&daObjWakame_c_classInit, 296, 169, 0x00000003, 0x60000, 0x150000, 0x2000000, 0
};
extern "C" void *daObjWaterfall_c_classInit();
static PcNativeActorProfile pc_waterfall_profile = {
    (void *)&daObjWaterfall_c_classInit, 197, 21, 0x00800003, 0x60000, 0x300000, 0x2000000, 0
};
extern "C" void *daObjKumo_c_classInit();
// ov039 OBJ_KUMO: scenery clouds use their original draw priority and no clip radius.
static PcNativeActorProfile pc_cloud_profile = {
    (void *)&daObjKumo_c_classInit, 314, 5, 0, 0, 0, 0, 0
};
extern "C" unsigned char g_profile_KB1_BILLBOARD[];
extern "C" void *daObjCtMecha03_c_classInit();
static PcNativeActorProfile pc_mecha03_profile = {
    (void *)&daObjCtMecha03_c_classInit, 110, 233, 2, -0x200000, 0x600000, 0x1000000, 0x1000000
};
extern "C" unsigned char g_profile_CLOCK_LONG[];
extern "C" unsigned char g_profile_CLOCK_SHORT[];
extern "C" void *daObjTdFuta_c_classInit();
static PcNativeActorProfile pc_daObjTdFuta_c_profile = { (void *)&daObjTdFuta_c_classInit, 106, 282, 6, 0x64000, 0xfa000, 0xc80000, 0x640000 };
extern "C" void *daObjTtFuta_c_classInit();
static PcNativeActorProfile pc_daObjTtFuta_c_profile = { (void *)&daObjTtFuta_c_classInit, 104, 266, 2, 0x0, 0x200000, 0x1000000, 0x0 };
extern "C" void *daObjTdWater_c_classInit();
static PcNativeActorProfile pc_daObjTdWater_c_profile = { (void *)&daObjTdWater_c_classInit, 107, 269, 0, 0x64000, 0x258000, 0x1f40000, 0x50000 };
extern "C" void *daObjTtWater_c_classInit();
static PcNativeActorProfile pc_daObjTtWater_c_profile = { (void *)&daObjTtWater_c_classInit, 105, 267, 0, 0x64000, 0xfa000, 0xc80000, 0x640000 };
extern "C" void *daObjCvShutter_c_classInit();
static PcNativeActorProfile pc_cv_shutter_profile = {
    (void *)&daObjCvShutter_c_classInit, 67, 138, 2, 0x120000, 0x400000, 0x1000000, 0
};
extern "C" void *daObjClockHuriko_c_classInit();
static PcNativeActorProfile pc_clock_pendulum_profile = {
    (void *)&daObjClockHuriko_c_classInit, 294, 164, 0x6, 0x64000, 0xfa000, 0xc80000, 0x640000
};
extern "C" void *daHanachan_c_classInit();
static PcNativeActorProfile pc_wiggler_profile = {
    (void *)&daHanachan_c_classInit, 248, 106, 6, 0x100000, 0x800000, 0x1000000, 0x1000000
};
extern "C" void *daObjCtMecha04_c_classInit_CT_MECHA04L();
extern "C" void *daObjCtMecha04_c_classInit_CT_MECHA04S();
static PcNativeActorProfile pc_clock_belt_l = {
    (void *)&daObjCtMecha04_c_classInit_CT_MECHA04L, 111, 234, 2, 0x60000, 0x600000, 0x1000000, 0x1000000
};
static PcNativeActorProfile pc_clock_belt_s = {
    (void *)&daObjCtMecha04_c_classInit_CT_MECHA04S, 112, 235, 2, 0x60000, 0x400000, 0x1000000, 0x1000000
};
extern "C" void *daObjCtMecha09_c_classInit();
static PcNativeActorProfile pc_clock_beam_profile = {
    (void *)&daObjCtMecha09_c_classInit, 118, 241, 2, 0, 0x1a0000, 0x1000000, 0x1000000
};
extern "C" unsigned char g_profile_CT_MECHA05[];
extern "C" unsigned char g_profile_CT_MECHA11[];
extern "C" unsigned char g_profile_CT_MECHA06[];
extern "C" unsigned char g_profile_CT_MECHA07[];
extern "C" unsigned char g_profile_CT_MECHA01[];
extern "C" unsigned char g_profile_CT_MECHA02[];
extern "C" void *daPropeller_Heyho_c_classInit();
static PcNativeActorProfile pc_flyguy_profile = {
    (void *)&daPropeller_Heyho_c_classInit, 232, 87, 0x10000003,
    0x64000, 0xc8000, 0x1000000, 0x1000000
};
extern "C" void *daPropeller_Heyho_Fire_c_classInit();
static PcNativeActorProfile pc_flyguy_fireball_profile = {
    (void *)&daPropeller_Heyho_Fire_c_classInit, 233, 88, 0x00000002,
    0x64000, 0x64000, 0x01000000, 0x01000000
};
extern "C" void *daYurei_Mucho_c_classInit();
static PcNativeActorProfile pc_snufit_profile = {
    (void *)&daYurei_Mucho_c_classInit, 236, 91, 0x10000003,
    0x64000, 0xc8000, 0x1000000, 0x1000000
};

static PcNativeActorProfile pc_ice_block_profile = {
    (void *)&daObjIceBlock_c_classInit, 18, 35, 3, 0x100000, 0x300000, 0x1000000, 0x1000000
};
static PcNativeActorProfile pc_arena_ice_profiles[] = {
    {(void *)&daObjEwbIce_c_classInit_EWB_ICE_A, 170, 12, 0, 0, 0x1000000, 0, 0},
    {(void *)&daObjEwbIce_c_classInit_EWB_ICE_B, 171, 13, 0, 0, 0x1000000, 0, 0},
    {(void *)&daObjEwbIce_c_classInit_EWB_ICE_C, 172, 14, 0, 0, 0x1000000, 0, 0},
};
extern "C" void *daKing_Donketu_c_classInit();
extern "C" void *daMugenBGM_c_classInit();
static PcNativeActorProfile pc_mugen_bgm_profile = {
    (void *)&daMugenBGM_c_classInit, 351, 351, 0, 0, 0, 0, 0
};
static PcNativeActorProfile pc_chief_chilly_profile = {
    (void *)&daKing_Donketu_c_classInit, 218, 62, 0x10000000, 0x1f4000, 0x1f4000,
    0x1000000, 0x1000000
};
extern "C" void *daPgDfdr_c_classInit();
static PcNativeActorProfile pc_penguin_defender_profile = {
    (void *)&daPgDfdr_c_classInit, 258, 116, 0x800002, 0xa0000, 0x9c4000,
    0x1000000, 0x1000000
};
extern "C" void *daSnmBth_c_classInit();
static PcNativeActorProfile pc_snowman_breath_profile = {
    (void *)&daSnmBth_c_classInit, 275, 134, 0x800002, 0, 0x3e8000,
    0x1000000, 0x7d0000
};
extern "C" void *daSnowman_c_classInit();
extern "C" void *daSnowball_c_classInit();
static PcNativeActorProfile pc_snowman_profile = {
    (void *)&daSnowman_c_classInit, 223, 77, 0x8000003, 0x64000, 0xc8000,
    0x1000000, 0x1000000
};
static PcNativeActorProfile pc_snowball_profile = {
    (void *)&daSnowball_c_classInit, 224, 78, 2, 0x64000, 0x64000,
    0x1000000, 0x1000000
};
extern "C" void *daObjSlIceBlock_c_classInit_SL_ICEBLOCK();
extern "C" void *daObjSlIceBlock_c_classInit_SL_ICEBLOCK_SHOT();
static PcNativeActorProfile pc_sliding_ice_launcher_profile = {
    (void *)&daObjSlIceBlock_c_classInit_SL_ICEBLOCK, 92, 263, 2, 0x60000, 0x500000, 0x1500000, 0
};
static PcNativeActorProfile pc_sliding_ice_shot_profile = {
    (void *)&daObjSlIceBlock_c_classInit_SL_ICEBLOCK_SHOT, 93, 264, 2, 0x60000, 0x500000, 0x1500000, 0
};
static PcNativeActorProfile pc_lava_log_profile = {
    (void *)&daObjFlMaruta_c_classInit, 70, 278, 2, 0, 0x500000, 0x2000000, 0
};
extern "C" void *daTgz_c_classInit();
static PcNativeActorProfile pc_spiny_profile = {
    (void *)&daTgz_c_classInit, 260, 118, 0x10000002u, 0, 0x3c000, 0x1000000, 0x7d0000
};
extern "C" void *daJgm_c_classInit();
static PcNativeActorProfile pc_gameplay_lakitu_profile = {
    (void *)&daJgm_c_classInit, 265, 124, 0x10000006, 0x1e000, 0x64000, 0x1000000, 0x1000000
};
static PcNativeActorProfile pc_mountain_log_profile = {
    (void *)&daObjHmMaruta_c_classInit, 102, 265, 2, 0, 0x500000, 0x2000000, 0
};
static PcNativeActorProfile pc_mountain_cage_profile = {
    (void *)&daObjHmBskt_c_classInit, 103, 128, 3, 0xbe000, 0xbe000, 0x1000000, 0x1000000
};
static PcNativeActorProfile pc_ukiki_thief_profile = {
    (void *)&daMky_c_classInit_MONKEY_THIEF, 267, 126, 0x8282, 0x5a000, 0x5a000, 0x1000000, 0x1000000
};
static PcNativeActorProfile pc_ukiki_star_profile = {
    (void *)&daMky_c_classInit_MONKEY_STAR, 268, 127, 0x8282, 0x5a000, 0x5a000, 0x1000000, 0x1000000
};
static PcNativeActorProfile pc_volcano_flame_profile = {
    (void *)&daObj_volcanoCannon_c_classInit, 243, 101, 2, 0x10000, 0x60000, 0x4000000, 0
};
static PcNativeActorProfile pc_lava_ring_profile = {
    (void *)&daObjFl_Ring_c_classInit, 71, 279, 2, 0, 0x780000, 0x2000000, 0
};
extern "C" void *daObjFl_Puzzle_c_classInit(), *daObjFl_Coin_c_classInit();
static PcNativeActorProfile pc_lava_puzzle_piece_profile = {
    (void *)&daObjFl_Puzzle_c_classInit, 78, 286, 2, 0, 0x180000, 0x2000000, 0x2000000
};
static PcNativeActorProfile pc_lava_puzzle_manager_profile = {
    (void *)&daObjFl_Coin_c_classInit, 79, 287, 0, 0, 0x400000, 0x2000000, 0x2000000
};
extern "C" void *daObjEmmYuka_c_classInit();
static PcNativeActorProfile pc_emm_yuka_profile = {
    (void *)&daObjEmmYuka_c_classInit, 175, 17, 2, 0, 0x150000, 0x2000000, 0
};
extern "C" unsigned char g_profile_KM2_AMI_BOU[];
extern "C" void *daObjKm2_Nobiru_c_classInit();
static PcNativeActorProfile pc_firesea_stretch_profile = {
    (void *)&daObjKm2_Nobiru_c_classInit,148,219,7,0x3e8000,0x7d0000,0x3e80000,0x50000
};
extern "C" unsigned char g_profile_KM2_AGARU[];
extern "C" unsigned char g_profile_BIRIKYU[];
extern "C" unsigned char g_profile_KERONPA[];
extern "C" unsigned char g_profile_KERONPA_FIRE[];
extern "C" void *daHolhei_c_classInit();
static PcNativeActorProfile pc_chuckya_profile = {
    (void *)&daHolhei_c_classInit,190,100,0x10000003,0xc8000,0x320000,0x1000000,0x1000000
};
extern "C" void *daBtn_c_classInit_BATAN();
extern "C" void *daBtn_c_classInit_BATANKING();
static PcNativeActorProfile pc_whomp_profile = {
    (void *)&daBtn_c_classInit_BATAN,164,74,0x10000002,0,0x320000,0x1000000,0x960000
};
static PcNativeActorProfile pc_king_whomp_profile = {
    (void *)&daBtn_c_classInit_BATANKING,165,75,0x10800002,0,0x640000,0x1f40000,0x1f40000
};
extern "C" void *daMenbo_c_classInit();
static PcNativeActorProfile pc_skeeter_profile = {
    (void *)&daMenbo_c_classInit,230,85,0x10000002,0xc8000,0xc8000,0x1000000,0x1000000
};
extern "C" void *daPopoi_c_classInit();
static PcNativeActorProfile pc_heave_ho_profile = {
    (void *)&daPopoi_c_classInit,238,93,3,0x64000,0xc8000,0x1000000,0x1000000
};
extern "C" unsigned char g_profile_KM2_UKISHIMA[];
extern "C" void *daDonketu_c_classInit();
static PcNativeActorProfile pc_small_bully_profile = {
    (void *)&daDonketu_c_classInit, 215, 59, 0x10000006, 0x64000, 0x64000, 0x1000000, 0x1000000
};
extern "C" void *daBDonketu_c_classInit();
static PcNativeActorProfile pc_big_bully_profile = {
    (void *)&daBDonketu_c_classInit, 216, 60, 0x10000006, 0xc8000, 0xc8000, 0x1000000, 0x1000000
};
extern "C" void *daIDonketu_c_classInit();
static PcNativeActorProfile pc_chill_bully_profile = {
    (void *)&daIDonketu_c_classInit, 217, 61, 0x10000006, 0x64000, 0x64000, 0x1000000, 0xbb8000
};
static PcNativeActorProfile pc_firesea_path_lift_profile = {
    (void *)&daLinelift2_c_classInit_KM2_SUSUMU,144,215,2,0x100000,0x300000,0x1000000,0
};
static PcNativeActorProfile pc_sky_path_lift_profile = {
    (void *)&daLinelift2_c_classInit_KM3_LIFT,157,302,2,0x100000,0x300000,0x1000000,0
};
extern "C" void *daObjSimpleBg_c_classInit_DOKAN();
extern "C" void *daObjSimpleBg_c_classInit_KI_IWA();
extern "C" void *daObjSimpleBg_c_classInit_KI_HASIRA_DAI();
extern "C" void *daObjSimpleBg_c_classInit_MC_DODAI();
extern "C" void *daObjSimpleBg_c_classInit_MC_HAZAD();
// Original ov102 castle cannon base and hazard scenery descriptors.
static PcNativeActorProfile pc_castle_cannon_base_profile = {
    (void *)&daObjSimpleBg_c_classInit_MC_DODAI,340,340,0,0x60000,0x300000,0x1000000,0
};
static PcNativeActorProfile pc_castle_hazard_profile = {
    (void *)&daObjSimpleBg_c_classInit_MC_HAZAD,341,341,0,0x60000,0x300000,0x1000000,0
};
extern "C" void *daObjKi_Hasira_c_classInit();
static PcNativeActorProfile pc_bay_pillar_profile = {
    (void *)&daObjKi_Hasira_c_classInit,58,182,0x02000002,0x100000,0x500000,0x2000000,0
};
static PcNativeActorProfile pc_bay_pillar_base_profile = {
    (void *)&daObjSimpleBg_c_classInit_KI_HASIRA_DAI,59,183,2,0,0x200000,0x2000000,0
};
static PcNativeActorProfile pc_bay_rock_profile = {
    (void *)&daObjSimpleBg_c_classInit_KI_IWA,61,185,2,0,0x500000,0x2000000,0
};
extern "C" void *daObjSimpleBg_c_classInit_BK_TOWER();
extern "C" void *daGrock_c_classInit();
static PcNativeActorProfile pc_hmc_rock_profile = {
    (void *)&daGrock_c_classInit,221,70,2,0,1228800,24969216,24969216
};
extern "C" void *daDossy_c_classInit();
extern "C" void *daDossyCap_c_classInit();
static PcNativeActorProfile pc_dorrie_profile = {
    (void *)&daDossy_c_classInit,168,309,2,819200,4915200,32768000,16777216
};
static PcNativeActorProfile pc_dorrie_cap_profile = {
    (void *)&daDossyCap_c_classInit,169,310,2,0,1228800,32768000,16777216
};
extern "C" void *daObjBk_Ukisima_c_classInit();
static PcNativeActorProfile pc_fortress_floating_island_profile = {
    (void *)&daObjBk_Ukisima_c_classInit,50,203,2,0x3e8000,0x7d0000,0x2000000,0xcd0000
};
extern "C" void *daObjBk_Rotebar_c_classInit();
static PcNativeActorProfile pc_fortress_rotating_bar_profile = {
    (void *)&daObjBk_Rotebar_c_classInit,51,204,2,0,0x350000,0x1000000,0
};
extern "C" void *daObjBk_Lift_c_classInit();
static PcNativeActorProfile pc_fortress_tower_profile = {
    (void *)&daObjSimpleBg_c_classInit_BK_TOWER,49,202,0,0x300000,0x800000,0x1000000,0
};
static PcNativeActorProfile pc_fortress_tower_step_profile = {
    (void *)&daObjBk_Lift_c_classInit,52,205,2,0x30000,0x180000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_warp_pipe_profile = {
    (void *)&daObjSimpleBg_c_classInit_DOKAN, 298, 187, 2, 0, 0x200000, 0x1000000, 0
};
extern "C" void *daObjWlSubmarine_c_classInit();
static PcNativeActorProfile pc_docks_submarine_profile = {
    (void *)&daObjWlSubmarine_c_classInit, 90, 251, 0, 0, 0x1000000, 0, 0
};
extern "C" unsigned char g_profile_KM1_KURUMA[],g_profile_KM1_KURUMAJIKU[];
extern "C" unsigned char g_profile_KM3_KURUMA[],g_profile_KM3_KURUMAJIKU[];
// Original ov043 KM1_UKISHIMA descriptor, constructor rebased to native code.
static PcNativeActorProfile pc_dark_world_island_profile = {
    (void *)&daObjKm1_Ukishima_c_classInit,135,176,2,0,0x300000,0x1000000,0
};
extern "C" void *daObjSeesaw_c_classInit_SEESAW();
extern "C" void *daObjSeesaw_c_classInit_BOMB_SEESAW();
extern "C" void *daObjSeesaw_c_classInit_RC_SEESAW();
extern "C" void *daObjSeesaw_c_classInit_KM1_SEESAW();
extern "C" void *daObjSeesaw_c_classInit_KM2_YOKOSEESAW();
extern "C" void *daObjSeesaw_c_classInit_KM3_YOKOSEESAW();
extern "C" void *daObjSeesaw_c_classInit_KM3_SEESAW();
static PcNativeActorProfile pc_sky_vertical_seesaw_profile = {
    (void *)&daObjSeesaw_c_classInit_KM3_SEESAW,149,220,2,0,0x400000,0x1000000,0
};
static PcNativeActorProfile pc_sky_horizontal_seesaw_profile = {
    (void *)&daObjSeesaw_c_classInit_KM3_YOKOSEESAW,150,221,2,0,0x800000,0x2000000,0
};
extern "C" unsigned char g_profile_KM1_DORIFU[];
extern "C" void *daObjKm3_Dorifu_c_classInit();
static PcNativeActorProfile pc_sky_dorifu_profile = {
    (void *)&daObjKm3_Dorifu_c_classInit,153,224,0,0x500000,0x1000000,0x2000000,0
};
static PcNativeActorProfile pc_dark_world_seesaw_profile = {
    (void *)&daObjSeesaw_c_classInit_KM1_SEESAW,133,174,2,0,0x400000,0x1000000,0
};
static PcNativeActorProfile pc_fire_sea_seesaw_profile = {
    (void *)&daObjSeesaw_c_classInit_KM2_YOKOSEESAW,143,214,2,0,0x400000,0x1000000,0
};
static PcNativeActorProfile pc_rainbow_seesaw_profile = {(void *)&daObjSeesaw_c_classInit_RC_SEESAW,128,258,2,0,4194304,16777216,0};
extern "C" void *daObjBSwdoor_c_classInit();
// Original ov091/095/014 descriptors; only the constructor pointer is rebased.
static PcNativeActorProfile pc_updown_lift_profile = {
    (void *)&daObjRotateUpdownLift_c_classInit_UPDOWN_LIFT,29,297,0x01000002,0,0x200000,0x1000000,0x1000000
};
extern "C" void *daObjWlPolelift_c_classInit();
static PcNativeActorProfile pc_docks_polelift_profile = {
    (void *)&daObjWlPolelift_c_classInit,89,250,0,0,0x400000,0x1000000,0x1000000
};
extern "C" void *daSanbo_c_classInit_SANBO();
extern "C" void *daJango_c_classInit();
// Original ov062 descriptor; only its factory address is rebased.
static PcNativeActorProfile pc_klepto_profile = {(void *)&daJango_c_classInit,239,94,268435458,409600,2457600,32768000,32768000};
extern "C" void *daOnms_c_classInit();
extern "C" void *daObjKanban_c_classInit();
extern "C" void *daChoropu_c_classInit();
extern "C" void *daChoro_Rock_c_classInit();
static PcNativeActorProfile pc_monty_mole_profile = {(void *)&daChoropu_c_classInit,310,307,2,0x50000,0x50000,0x1000000,0};
static PcNativeActorProfile pc_monty_rock_profile = {(void *)&daChoro_Rock_c_classInit,311,308,2,0x1e000,0x1e000,0x1000000,0};
// Original ov085/021303dc wall-sign descriptor.
extern "C" void *daObjEmmLog_c_classInit();
static PcNativeActorProfile pc_emm_log_profile = {(void *)&daObjEmmLog_c_classInit,174,16,2,-0x500000,0x600000,0x4000000,0};
static PcNativeActorProfile pc_kanban_profile = {(void *)&daObjKanban_c_classInit,183,166,2,0x60000,0x300000,0x1000000,0};
// Original ov092/021322ac descriptor; only the factory pointer is rebased.
static PcNativeActorProfile pc_onimasu_profile = {(void *)&daOnms_c_classInit,309,306,0x02000002,0xfa000,0x2ee000,0x1fa0000,0x1fa0000};
extern "C" void *daTor_c_classInit();
// Original ov096/02137a6c descriptor; compiler-owned native actor lifecycle.
static PcNativeActorProfile pc_tornado_profile = {(void *)&daTor_c_classInit,308,305,0,0x64000,0x64000,0x1000000,0x1000000};
extern "C" void *daSanbo_c_classInit_SANBO_BODY();
static PcNativeActorProfile pc_pokey_head_profile = {(void *)&daSanbo_c_classInit_SANBO,240,95,268435458,2048000,2048000,16777216,16777216};
static PcNativeActorProfile pc_pokey_body_profile = {(void *)&daSanbo_c_classInit_SANBO_BODY,241,96,268435458,2048000,2048000,16777216,16777216};
extern "C" void *daIwante_c_classInit();
static PcNativeActorProfile pc_eyerok_profile = {(void *)&daIwante_c_classInit,176,99,0,409600,409600,16777216,13107200};
extern "C" void *daDpLift_c_classInit();
static PcNativeActorProfile pc_pyramid_lift_profile = {(void *)&daDpLift_c_classInit,88,247,0,0,2867200,11468800,4915200};
extern "C" void *daObjDlPyramid_c_classInit();
extern "C" void *daObjDlPyramidDummy_c_classInit();
// Original ov024 profiles: only factory pointers are rebased for the host.
static PcNativeActorProfile pc_pyramid_top_profile = {
    (void *)&daObjDlPyramid_c_classInit,85,248,0,409600,1024000,13107200,6553600
};
static PcNativeActorProfile pc_pyramid_trigger_profile = {
    (void *)&daObjDlPyramidDummy_c_classInit,86,249,1,409600,1024000,13107200,6553600
};
extern "C" void *daObjWlKoopaShutter_c_classInit();
// Original ov026/02113b80 descriptor; the progression gate stays in the actor.
static PcNativeActorProfile pc_docks_shutter_profile = {
    (void *)&daObjWlKoopaShutter_c_classInit,91,252,0,0,0,0,0
};
static PcNativeActorProfile pc_hs_seesaw_profile = {
    (void *)&daObjSeesaw_c_classInit_SEESAW,28,296,2,0,0x500000,0x1850000,0
};
static PcNativeActorProfile pc_hs_updown_lift_profile = {
    (void *)&daObjRotateUpdownLift_c_classInit_HS_UPDOWN_LIFT,30,298,2,0,0x500000,0x1000000,0
};
static PcNativeActorProfile pc_battlefield_seesaw_profile = {
    (void *)&daObjSeesaw_c_classInit_BOMB_SEESAW,39,173,2,0,0x400000,0x1000000,0
};
static PcNativeActorProfile pc_battlefield_gate_profile = {
    (void *)&daObjBSwdoor_c_classInit,40,137,3,0x120000,0x400000,0x1000000,0
};
extern "C" void *daObjSwitch_c_classInit_HANSWITCH();
extern "C" void *daObjSwitch_c_classInit_STAR_SWITCH();
// Original ov002 descriptors at02109900/0210991c, with native factories.
static PcNativeActorProfile pc_floor_switch_profile = {
    (void *)&daObjSwitch_c_classInit_HANSWITCH,11,135,2,0,0x100000,0x1000000,0
};
static PcNativeActorProfile pc_star_switch_profile = {
    (void *)&daObjSwitch_c_classInit_STAR_SWITCH,12,136,2,0,0x100000,0x1000000,0
};
// Original ov002 big-brick actor: five distinct profile IDs share one class.
extern "C" void *daObjBlockL_c_classInit_BK_FUTA();
extern "C" void *daObjBlockL_c_classInit_BLOCK_LL();
extern "C" void *daObjBlockL_c_classInit_SW_BLOCK_L();
extern "C" void *daObjBlockL_c_classInit_DP_BLOCK_L();
extern "C" void *daObjBlockL_c_classInit_BLOCK_L();
extern "C" void pc_block_init_resources(void);
static PcNativeActorProfile pc_block_profile = {
    (void *)&daObjBlockL_c_classInit_BLOCK_L,15,32,0x2u,
    0x64000,0xc8000,0x1800000,0x1800000
};
static PcNativeActorProfile pc_big_block_profile = {
    (void *)&daObjBlockL_c_classInit_BLOCK_LL,17,34,0x2u,
    0x96000,0x12c000,0x1800000,0x1800000
};
static PcNativeActorProfile pc_switch_block_profile = {
    (void *)&daObjBlockL_c_classInit_SW_BLOCK_L,19,36,0x2u,
    0x64000,0xc8000,0x1800000,0x1800000
};
static PcNativeActorProfile pc_heavy_block_profile = {
    (void *)&daObjBlockL_c_classInit_DP_BLOCK_L,16,33,0x2u,
    0x96000,0x12c000,0x4000000,0x4000000
};
static PcNativeActorProfile pc_fortress_wall_profile = {
    (void *)&daObjBlockL_c_classInit_BK_FUTA,46,199,0x2u,
    0x64000,0xc8000,0x1800000,0x1800000
};
extern "C" void *daObjBk_Kabe_c_classInit_BK_KABE00(), *daObjBk_Kabe_c_classInit_BK_KABE01();
static PcNativeActorProfile pc_fortress_cannon_wall_profile = {
    (void *)&daObjBk_Kabe_c_classInit_BK_KABE00,48,201,0,0,0x1000,0,0
};
static PcNativeActorProfile pc_fortress_cannon_left_wall_profile = {
    (void *)&daObjBk_Kabe_c_classInit_BK_KABE01,47,200,0,0,0x1000,0,0
};
// WARPKUN, original ov002 descriptor at 0210ac98; invisible warp cylinder.
static PcNativeActorProfile pc_warp_profile = {
    (void *)&daWarpkun_c_classInit,347,347,3,0,0xa000,0x960000,0
};
static PcNativeActorProfile pc_buddy_profile = { (void *)&daRedBombhei_c_classInit,181,46,3,0x40000,0x80000,0x1000000,0x1000000 };
// ov098 descriptors 0213c67c/0213c74c, with native constructor pointers.
static PcNativeActorProfile pc_cannon_profile = { (void *)&daCnn_c_classInit,207,47,3,0xc8000,0xc8000,0x1000000,0 };
static PcNativeActorProfile pc_waterbomb_profile = { (void *)&daWbm_c_classInit,208,48,2,0x64000,0x64000,0x1000000,0x640000 };
// MC_METALNET (339), reconstructed ov009 profile. This net surrounds the
// castle-grounds cannon and removes itself only when the save has all 150
// stars (or its author-selected unlock bit is set).
static PcNativeActorProfile pc_metalnet_profile = {
    (void *)&daObjMc_Metalnet_c_classInit,339,339,0x2u,
    0,0x500000,0x1000000,0
};
extern "C" void *daObjC0_Switch_c_classInit(), *daObjC0Water_c_classInit();
// Original ov012 C0_SWITCH / C0_WATER descriptor metadata.
static PcNativeActorProfile pc_basement_pillar_profile = {
    (void *)&daObjC0_Switch_c_classInit,34,228,2,0x60000,0x250000,0x1000000,0
};
static PcNativeActorProfile pc_basement_water_profile = {
    (void *)&daObjC0Water_c_classInit,35,229,0,0,0x1000000,0,0
};
// CASTLE_WATER (338), recovered from the mixed ov009 actor profile registry.
static PcNativeActorProfile pc_castle_water_profile = {
    (void *)&daObjMcWater_c_classInit,338,338,0,
    0,0x00320000,0x01f40000,0x00050000
};
// FL_SEESAW (77), exact ov022 descriptor metadata from 0x02114010.
static PcNativeActorProfile pc_fl_seesaw_profile = {
    (void *)&daObjFl_Seesaw_c_classInit,77,285,0x00000002u,
    0,0x00650000,0x02000000,0
};
// The retail STAR_CAMERA factory constructs a base actor with no custom vtable.
static void *pc_star_camera_factory() { return new dActor_c(); }
static void *pc_power_star_factory() { return new daStar_c(); }
static void *pc_silver_star_factory() { return new daStar_c(); }
static void *pc_star_marker_factory() { return new daStarBase_c(); }
extern "C" void *daObjMarioCap_c_classInit();
// Original ov002 STAR_CAMERA descriptor at 0x0210aa94.
static PcNativeActorProfile pc_star_camera_profile = {
    (void *)&pc_star_camera_factory,177,63,0,
    0,0xc8000,0,0
};
// Original ov002 descriptors at 0210aa40/aa5c/aa78/95cc, native factories.
static PcNativeActorProfile pc_power_star_profile = {
    (void *)&pc_power_star_factory,178,64,0x20000002u,
    0x32000,0x1f4000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_silver_star_profile = {
    (void *)&pc_silver_star_factory,179,65,0x28000002u,
    0x32000,0x1f4000,0x1194000,0x1000000
};
static PcNativeActorProfile pc_star_marker_profile = {
    (void *)&pc_star_marker_factory,180,66,0x28000002u,
    0,0xc8000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_cap_reward_profile = {
    (void *)&daObjMarioCap_c_classInit,269,97,0x800002u,
    0x32000,0x32000,0x1000000,0x1000000
};
// YOSHI_EGG (9), recovered ov002 profile at 0x0210ad90.
static PcNativeActorProfile pc_yoshi_egg_profile = {
    (void *)&daYegg_c_classInit, 9, 157, 0x2u,
    0x32000, 0x46000, 0x1000000, 0x1000000
};
static PcNativeActorProfile pc_demo_profile = {
    (void *)&daDemo_c_classInit, 352, 352, 0x64800002u,
    0x3e8000, 0x3e8000, 0x2710000, 0x2710000
};
static PcNativeActorProfile pc_lakitu_profile = {
    (void *)&daC_Jugem_c_classInit, 235, 90, 0,
    0x64000, 0x12c000, 0x1000000, 0x1000000
};
extern "C" void *daMip_c_classInit();
extern "C" void *daObj_Mip_Key_c_classInit();
extern "C" void pc_rabbit_init_resources();
static PcNativeActorProfile pc_rabbit_profile = {
    (void *)&daMip_c_classInit,187,83,0x8282u,
    0x64000,0xc8000,0x1000000,0x1000000
};
static PcNativeActorProfile pc_rabbit_key_profile = {
    (void *)&daObj_Mip_Key_c_classInit,229,84,2,
    0x64000,0x64000,0x1000000,0x1000000
};
// Recovered registry metadata; dActor_c reads every word of this descriptor.
static PcNativeActorProfile pc_exit_profile = {
    (void *)&daChScene_c_classInit, 349, 349, 0, 0, 0, 0, 0
};
extern "C" void *daPgRcer_c_classInit(void);
static PcNativeActorProfile pc_racing_penguin_profile = {
    (void *)&daPgRcer_c_classInit,259,117,2,0x96000,0x96000,0x2648000,0x2648000
};
// STAR_CREATE, original ov018 profile: one-shot proximity reward trigger.
// Keep its recovered Behavior and original zero flags/clip fields.
extern "C" void *daSCre_c_classInit(void);
static_assert(sizeof(daSCre_c) == 0xd4, "native STAR_CREATE layout");
static PcNativeActorProfile pc_star_create_profile = {
    (void *)&daSCre_c_classInit, 355, 355, 0, 0, 0, 0, 0
};
// ICE_SLIDE_MANAGER: original ov019 packed profile at 0x021133a8.
extern "C" void *daSldMng_c_classInit(void);
static_assert(sizeof(daSldMng_c) == 0xd8, "native slide manager layout");
static_assert(offsetof(daSldMng_c, mKillTimer) == 0xd4, "native slide timer offset");
static_assert(offsetof(daSldMng_c, mState) == 0xd6, "native slide state offset");
static PcNativeActorProfile pc_slide_manager_profile = {
    (void *)&daSldMng_c_classInit, 356, 356, 2, 4096, 4096, 4096, 4096
};
extern "C" void *daPicGate_c_classInit(void);
static PcNativeActorProfile pc_picture_gate_profile = {
    (void *)&daPicGate_c_classInit, 307, 304, 3, 4096, 4096, 0x1000000, 4096
};
static PcNativeActorProfile pc_door_profile = {
    (void *)&daDoor_c_classInit, 353, 353, 0x60800002u,
    0x7d000, 0x7d000, 0x1f40000, 0
};
// SOUND_OBJ (359), recovered from the original ov002 profile at 0x0210c064.
static PcNativeActorProfile pc_sound_obj_profile = {
    (void *)&daSoundObj_c_classInit, 359, 359, 0x24800000u,
    0, 0x1000, 0, 0
};
#endif
/* BOOT/TITLE/STAGE dispatch their explicit native factories in the scene
   creation veneer; their descriptors still supply scheduler priorities. */
static void *pc_unused_scene_factory(void) { return 0; }
static PcActorProfile pc_boot_profile = {
    (void *)&pc_unused_scene_factory, 0, 2
};
static PcActorProfile pc_title_profile = {
    (void *)&pc_unused_scene_factory, 0, 2
};
#if defined(SM64DS_GAME_TARGET)
// local extern: registry factories return an opaque actor pointer; no shared
// header declares this original allocation boundary.
extern "C" void *dScStage_c_classInit(void);
extern "C" void *dScStarSel_c_classInit(void);
extern "C" void *dScGameOver_c_classInit(void);
static PcActorProfile pc_star_select_profile = {
    (void *)&dScStarSel_c_classInit, 4,7
};
// Original ov003 GAME_OVER profile: scene ID 8, scheduler priorities 8/11.
static PcActorProfile pc_game_over_profile = {
    (void *)&dScGameOver_c_classInit, 8,11
};
static PcActorProfile pc_stage_profile = {
    (void *)&dScStage_c_classInit, 3, 6
};
#else
static PcActorProfile pc_stage_profile = {
    (void *)&pc_unused_scene_factory, 3, 6
};
#endif
static PcNativeActorProfile pc_player_profile = {
    (void *)&daPly_c_classInit, 191, 18, 0x2u,
    0xfa000, 0xfa000, 0x2ee0000, 0x2ee0000
};
static PcActorProfile pc_camera_profile = {
    (void *)&dCamera_c_classInit, 0, 2
};
static bool pc_player_overlay_data_initialized;
extern "C" void pc_actor_spawn_table_init(void)
{
    data_020a4bb8_storage[0] = &pc_boot_profile;
    data_020a4bb8_storage[2] = &pc_title_profile;
    data_020a4bb8_storage[3] = &pc_stage_profile;
#if defined(SM64DS_GAME_TARGET)
    data_020a4bb8_storage[4] = &pc_star_select_profile;
    data_020a4bb8_storage[8] = &pc_game_over_profile;
#endif
    data_020a4bb8_storage[191] = &pc_player_profile;
    data_020a4bb8_storage[196] = g_profile_LAVA;
    data_020a4bb8_storage[316] = g_profile_OBJ_RED_FIRE;
    data_020a4bb8_storage[317] = g_profile_OBJ_BLUE_FIRE;
    data_020a4bb8_storage[214] = &pc_lava_bubble_profile;
    data_020a4bb8_storage[318] = &pc_flamethrower_profile;
    /* CAMERA is the built-in ARM9 actor profile 332 (0x14c). Stage's
       LoadViewObjects publishes this actor through data_0209f318; without a
       native profile, that global stays null and camera consumers fault. */
    data_020a4bb8_storage[332] = &pc_camera_profile;
#if defined(SM64DS_GAME_TARGET)
    data_020a4bb8_storage[235] = &pc_lakitu_profile;
    data_020a4bb8_storage[187] = &pc_rabbit_profile;
    data_020a4bb8_storage[229] = &pc_rabbit_key_profile;
    pc_rabbit_init_resources();
    pc_init_number_resources();
    pc_init_shell_resources();
    pc_buddy_init_resources();pc_shutter_init_resources();
    pc_chomp_init_resources();pc_pile_init_resources();pc_wanwan_fence_init_resources();
    pc_lava_bridge_init_resources();
    data_020a4bb8_storage[69] = &pc_lava_mesh_lift_profile;
    data_020a4bb8_storage[173] = &pc_moving_ice_profile;
    data_020a4bb8_storage[18] = &pc_ice_block_profile;
    for (unsigned i = 0; i < 3; ++i)
        data_020a4bb8_storage[170 + i] = &pc_arena_ice_profiles[i];
    data_020a4bb8_storage[351] = &pc_mugen_bgm_profile;
    data_020a4bb8_storage[218] = &pc_chief_chilly_profile;
    data_020a4bb8_storage[70] = &pc_lava_log_profile;
    data_020a4bb8_storage[102] = &pc_mountain_log_profile;
    data_020a4bb8_storage[265] = &pc_gameplay_lakitu_profile;
    data_020a4bb8_storage[260] = &pc_spiny_profile;
    data_020a4bb8_storage[103] = &pc_mountain_cage_profile;
    data_020a4bb8_storage[258] = &pc_penguin_defender_profile;
    data_020a4bb8_storage[275] = &pc_snowman_breath_profile;
    data_020a4bb8_storage[223] = &pc_snowman_profile;
    data_020a4bb8_storage[224] = &pc_snowball_profile;
    data_020a4bb8_storage[92] = &pc_sliding_ice_launcher_profile;
    data_020a4bb8_storage[93] = &pc_sliding_ice_shot_profile;
    data_020a4bb8_storage[267] = &pc_ukiki_thief_profile;
    data_020a4bb8_storage[268] = &pc_ukiki_star_profile;
    data_020a4bb8_storage[71] = &pc_lava_ring_profile;
    data_020a4bb8_storage[84] = g_profile_FM_BATTAN;
    data_020a4bb8_storage[243] = &pc_volcano_flame_profile;
    data_020a4bb8_storage[72] = g_profile_FL_GURA;
    data_020a4bb8_storage[73] = g_profile_FL_LONDON;
    data_020a4bb8_storage[82] = &pc_lll_bob_profile;
    data_020a4bb8_storage[75] = &pc_lava_float_small_profile;
    data_020a4bb8_storage[76] = &pc_lava_float_large_profile;
    data_020a4bb8_storage[78] = &pc_lava_puzzle_piece_profile;
    data_020a4bb8_storage[79] = &pc_lava_puzzle_manager_profile;
    data_020a4bb8_storage[15] = &pc_block_profile;
    data_020a4bb8_storage[16] = &pc_heavy_block_profile;
    data_020a4bb8_storage[17] = &pc_big_block_profile;
    data_020a4bb8_storage[19] = &pc_switch_block_profile;
    data_020a4bb8_storage[21] = &pc_item_block_profile;
    data_020a4bb8_storage[22] = &pc_vs_item_block_profile;
    data_020a4bb8_storage[23] = &pc_mario_cap_block_profile;
    data_020a4bb8_storage[24] = &pc_wario_cap_block_profile;
    data_020a4bb8_storage[25] = &pc_luigi_cap_block_profile;
    data_020a4bb8_storage[285] = &pc_shell_profile;
    data_020a4bb8_storage[20] = &pc_question_block_profile;
    data_020a4bb8_storage[26] = g_profile_HATENA_SWITCH;
    data_020a4bb8_storage[37] = &pc_castle_light_profile;
    data_020a4bb8_storage[350] = &pc_ambient_sound_profile;
    data_020a4bb8_storage[297] = &pc_healing_heart_profile;
    data_020a4bb8_storage[299] = &pc_arrow_left_profile;
    data_020a4bb8_storage[300] = &pc_arrow_right_profile;
    data_020a4bb8_storage[66] = &pc_th_fall_block_profile;
    data_020a4bb8_storage[45] = &pc_fortress_fall_block_profile;
    data_020a4bb8_storage[357] = &pc_enemy_switch_profile;
    data_020a4bb8_storage[358] = &pc_enemy_spawner_profile;
    data_020a4bb8_storage[83] = &pc_lava_fall_block_profile;
    data_020a4bb8_storage[139] = &pc_firesea_fall_block_profile;
    data_020a4bb8_storage[65] = &pc_kaidan_profile;
    data_020a4bb8_storage[209] = &pc_boo_profile;
    data_020a4bb8_storage[161] = &pc_thwomp_profile;
    data_020a4bb8_storage[162] = &pc_grindel_profile;
    data_020a4bb8_storage[163] = &pc_spindel_profile;
    data_020a4bb8_storage[44] = &pc_knockdown_plank_profile;
    data_020a4bb8_storage[60] = &pc_ki_ita_profile;
    data_020a4bb8_storage[74] = &pc_fl_block_profile;
    data_020a4bb8_storage[80] = &pc_fl_koma_d_profile;
    data_020a4bb8_storage[68] = &pc_news_lift_profile;
    data_020a4bb8_storage[81] = &pc_fl_koma_u_profile;
    data_020a4bb8_storage[42] = &pc_bk_billboard_profile;
    data_020a4bb8_storage[53] = &pc_dossunbar_large_profile;
    data_020a4bb8_storage[54] = &pc_dossunbar_small_profile;
    data_020a4bb8_storage[250] = &pc_piranha_profile;
    data_020a4bb8_storage[251] = &pc_fire_piranha_profile;
    data_020a4bb8_storage[252] = &pc_small_fire_piranha_profile;
    data_020a4bb8_storage[253] = &pc_piranha2_profile;
    data_020a4bb8_storage[255] = &pc_scuttlebug_profile;
    data_020a4bb8_storage[272] = &pc_big_snowman_profile;
    data_020a4bb8_storage[273] = &pc_big_snowman_head_profile;
    data_020a4bb8_storage[274] = &pc_big_snowman_body_profile;
    data_020a4bb8_storage[295] = &pc_ice_board_profile;
    data_020a4bb8_storage[256] = &pc_baby_penguin_profile;
    data_020a4bb8_storage[257] = &pc_mother_penguin_profile;
    data_020a4bb8_storage[210] = &pc_big_boo_profile;
    data_020a4bb8_storage[254] = &pc_boo_fireball_profile;
    data_020a4bb8_storage[195] = &pc_luigi_reflection_profile;
    data_020a4bb8_storage[211] = &pc_boo_icon_profile;
    data_020a4bb8_storage[212] = &pc_boo_basket_profile;
    data_020a4bb8_storage[158] = &pc_bookshelf_profile;
    data_020a4bb8_storage[213] = &pc_book_switch_profile;
    data_020a4bb8_storage[325] = &pc_shoot_book_profile;
    data_020a4bb8_storage[327] = &pc_killer_book_profile;
    data_020a4bb8_storage[328] = &pc_book_generator_profile;
    data_020a4bb8_storage[326] = &pc_haunted_chair_profile;
    data_020a4bb8_storage[249] = &pc_mad_piano_profile;
    data_020a4bb8_storage[31] = &pc_path_lift_profile;
    data_020a4bb8_storage[32] = &pc_haunt_lift_profile;
    data_020a4bb8_storage[33] = &pc_hmc_lift_profile;
    data_020a4bb8_storage[63] = &pc_ski_lift_profile;
    data_020a4bb8_storage[131] = &pc_rainbow_lift_profile;
    data_020a4bb8_storage[130] = g_profile_RC_CARPET;
    data_020a4bb8_storage[94] = &pc_wdw_disc_profile;
    data_020a4bb8_storage[156] = &pc_sky_disc_profile;
    data_020a4bb8_storage[123] = &pc_rainbow_triangles_profile;
    data_020a4bb8_storage[132] = &pc_rainbow_arm_profile;
    data_020a4bb8_storage[129] = &pc_rainbow_disc_profile;
    data_020a4bb8_storage[126] = &pc_rainbow_donut_profile;
    data_020a4bb8_storage[127] = &pc_rainbow_swing_profile;
    data_020a4bb8_storage[287] = g_profile_BAR;
    data_020a4bb8_storage[128] = &pc_rainbow_seesaw_profile;
    data_020a4bb8_storage[220] = &pc_ironball_profile;
    data_020a4bb8_storage[234] = &pc_owl_profile;
    data_020a4bb8_storage[279] = &pc_bowser_profile;
    data_020a4bb8_storage[166] = &pc_firesea_arena_profile;
    data_020a4bb8_storage[167] = &pc_sky_arena_profile;
    data_020a4bb8_storage[278] = &pc_bowser_tail_profile;
    data_020a4bb8_storage[280] = &pc_bowser_fire_profile;
    data_020a4bb8_storage[284] = &pc_bowser_mine_profile;
    data_020a4bb8_storage[282] = &pc_bowser_key_profile;
    data_020a4bb8_storage[283] = &pc_last_star_profile;
    data_020a4bb8_storage[64] = &pc_casket_profile;
    data_020a4bb8_storage[262] = &pc_mri_profile;
    data_020a4bb8_storage[263] = &pc_big_mri_profile;
    data_020a4bb8_storage[264] = &pc_mri_beam_profile;
    data_020a4bb8_storage[159] = &pc_merry_go_round_profile;
    data_020a4bb8_storage[160] = &pc_teresapit_profile;
    data_020a4bb8_storage[306] = g_profile_POWER_UP_ITEM;
    data_020a4bb8_storage[345] = &pc_feather_profile;
    data_020a4bb8_storage[276] = &pc_oneup_profile;
    data_020a4bb8_storage[277] = &pc_mega_mushroom_profile;
    data_020a4bb8_storage[184] = &pc_signpost_profile;
    data_020a4bb8_storage[183] = &pc_kanban_profile;
    data_020a4bb8_storage[174] = &pc_emm_log_profile;
    data_020a4bb8_storage[310] = &pc_monty_mole_profile;
    data_020a4bb8_storage[311] = &pc_monty_rock_profile;
    data_020a4bb8_storage[194] = &pc_crate_profile;
    data_020a4bb8_storage[193] = &pc_batta_block_profile;
    data_020a4bb8_storage[302] = &pc_hs_moon_profile;
    data_020a4bb8_storage[303] = &pc_hs_star_profile;
    data_020a4bb8_storage[304] = &pc_hs_y_star_profile;
    data_020a4bb8_storage[305] = &pc_hs_b_star_profile;
    data_020a4bb8_storage[331] = &pc_oneup_logo_profile;
    data_020a4bb8_storage[10] = &pc_blue_coin_switch_profile;
    data_020a4bb8_storage[11] = &pc_floor_switch_profile;
    data_020a4bb8_storage[12] = &pc_star_switch_profile;
    data_020a4bb8_storage[89] = &pc_docks_polelift_profile;
    data_020a4bb8_storage[85] = &pc_pyramid_top_profile;
    data_020a4bb8_storage[86] = &pc_pyramid_trigger_profile;
    data_020a4bb8_storage[88] = &pc_pyramid_lift_profile;
    data_020a4bb8_storage[176] = &pc_eyerok_profile;
    data_020a4bb8_storage[240] = &pc_pokey_head_profile;
    data_020a4bb8_storage[239] = &pc_klepto_profile;
    data_020a4bb8_storage[308] = &pc_tornado_profile;
    data_020a4bb8_storage[309] = &pc_onimasu_profile;
    data_020a4bb8_storage[241] = &pc_pokey_body_profile;
    data_020a4bb8_storage[91] = &pc_docks_shutter_profile;
    data_020a4bb8_storage[28] = &pc_hs_seesaw_profile;
    data_020a4bb8_storage[29] = &pc_updown_lift_profile;
    data_020a4bb8_storage[30] = &pc_hs_updown_lift_profile;
    data_020a4bb8_storage[135] = &pc_dark_world_island_profile;
    data_020a4bb8_storage[136] = g_profile_KM1_KURUMA;
    data_020a4bb8_storage[137] = g_profile_KM1_KURUMAJIKU;
    data_020a4bb8_storage[151] = g_profile_KM3_KURUMA;
    data_020a4bb8_storage[152] = g_profile_KM3_KURUMAJIKU;
    data_020a4bb8_storage[95] = &pc_wdw_square_board_profile;
    data_020a4bb8_storage[98] = &pc_wdw_switch_plank_profile;
    data_020a4bb8_storage[99] = &pc_wdw_cage_lift_profile;
    data_020a4bb8_storage[100] = &pc_wdw_long_board_profile;
    data_020a4bb8_storage[96] = &pc_wdw_arrow_lift_profile;
    data_020a4bb8_storage[97] = &pc_wdw_crystal_profile;
    data_020a4bb8_storage[101] = &pc_wdw_water_profile;
    data_020a4bb8_storage[138] = &pc_dark_world_extending_profile;
    data_020a4bb8_storage[154] = &pc_sky_extending_profile;
    data_020a4bb8_storage[155] = &pc_sky_upper_extending_profile;
    data_020a4bb8_storage[150] = &pc_sky_horizontal_seesaw_profile;
    data_020a4bb8_storage[149] = &pc_sky_vertical_seesaw_profile;
    data_020a4bb8_storage[146] = &pc_firesea_rectangle_profile;
    data_020a4bb8_storage[124] = &pc_rainbow_sliding_profile;
    data_020a4bb8_storage[147] = &pc_firesea_sliding_profile;
    data_020a4bb8_storage[148] = &pc_firesea_stretch_profile;
    data_020a4bb8_storage[141] = g_profile_KM2_GURA;
    data_020a4bb8_storage[175] = &pc_emm_yuka_profile;
    data_020a4bb8_storage[140] = g_profile_KM2_AGARU;
    data_020a4bb8_storage[142] = g_profile_KM2_AMI_BOU;
    data_020a4bb8_storage[266] = g_profile_BIRIKYU;
    data_020a4bb8_storage[190] = &pc_chuckya_profile;
    data_020a4bb8_storage[164] = &pc_whomp_profile;
    data_020a4bb8_storage[165] = &pc_king_whomp_profile;
    data_020a4bb8_storage[221] = &pc_hmc_rock_profile;
    data_020a4bb8_storage[168] = &pc_dorrie_profile;
    data_020a4bb8_storage[169] = &pc_dorrie_cap_profile;
    data_020a4bb8_storage[55] = &pc_fortress_sliding_profile;
    data_020a4bb8_storage[49] = &pc_fortress_tower_profile;
    data_020a4bb8_storage[50] = &pc_fortress_floating_island_profile;
    data_020a4bb8_storage[51] = &pc_fortress_rotating_bar_profile;
    data_020a4bb8_storage[52] = &pc_fortress_tower_step_profile;
    data_020a4bb8_storage[230] = &pc_skeeter_profile;
    data_020a4bb8_storage[261] = &pc_moneybags_profile;
    data_020a4bb8_storage[313] = &pc_slide_box_profile;
    data_020a4bb8_storage[87] = &pc_pyramid_step_profile;
    data_020a4bb8_storage[43] = &pc_bill_launcher_profile;
    data_020a4bb8_storage[222] = &pc_bill_profile;
    data_020a4bb8_storage[342] = &pc_castle_flag_profile;
    data_020a4bb8_storage[125] = &pc_rainbow_wing_profile;
    data_020a4bb8_storage[336] = &pc_butterfly_profile;
    data_020a4bb8_storage[237] = &pc_swoop_profile;
    data_020a4bb8_storage[312] = &pc_spindrift_profile;
    data_020a4bb8_storage[344] = &pc_fish_profile;
    data_020a4bb8_storage[296] = &pc_wakame_profile;
    data_020a4bb8_storage[197] = &pc_waterfall_profile;
    data_020a4bb8_storage[314] = &pc_cloud_profile;
    data_020a4bb8_storage[301] = g_profile_KB1_BILLBOARD;
    data_020a4bb8_storage[292] = g_profile_CLOCK_SHORT;
    data_020a4bb8_storage[293] = g_profile_CLOCK_LONG;
    data_020a4bb8_storage[294] = &pc_clock_pendulum_profile;
    data_020a4bb8_storage[110] = &pc_mecha03_profile;
    data_020a4bb8_storage[113] = g_profile_CT_MECHA05;
    data_020a4bb8_storage[120] = g_profile_CT_MECHA11;
    data_020a4bb8_storage[248] = &pc_wiggler_profile;
    data_020a4bb8_storage[111] = &pc_clock_belt_l;
    data_020a4bb8_storage[112] = &pc_clock_belt_s;
    data_020a4bb8_storage[118] = &pc_clock_beam_profile;
    data_020a4bb8_storage[119] = &pc_mecha10_profile;
    data_020a4bb8_storage[121] = &pc_mecha12l_profile;
    data_020a4bb8_storage[122] = &pc_mecha12s_profile;
    data_020a4bb8_storage[114] = g_profile_CT_MECHA06;
    data_020a4bb8_storage[115] = g_profile_CT_MECHA07;
    data_020a4bb8_storage[108] = g_profile_CT_MECHA01;
    data_020a4bb8_storage[109] = g_profile_CT_MECHA02;
    data_020a4bb8_storage[232] = &pc_flyguy_profile;
    data_020a4bb8_storage[233] = &pc_flyguy_fireball_profile;
    data_020a4bb8_storage[236] = &pc_snufit_profile;
    data_020a4bb8_storage[270] = g_profile_KERONPA;
    data_020a4bb8_storage[271] = g_profile_KERONPA_FIRE;
    data_020a4bb8_storage[238] = &pc_heave_ho_profile;
    data_020a4bb8_storage[145] = g_profile_KM2_UKISHIMA;
    data_020a4bb8_storage[215] = &pc_small_bully_profile;
    data_020a4bb8_storage[216] = &pc_big_bully_profile;
    data_020a4bb8_storage[217] = &pc_chill_bully_profile;
    data_020a4bb8_storage[144] = &pc_firesea_path_lift_profile;
    data_020a4bb8_storage[157] = &pc_sky_path_lift_profile;
    data_020a4bb8_storage[298] = &pc_warp_pipe_profile;
    data_020a4bb8_storage[61] = &pc_bay_rock_profile;
    data_020a4bb8_storage[58] = &pc_bay_pillar_profile;
    data_020a4bb8_storage[59] = &pc_bay_pillar_base_profile;
    data_020a4bb8_storage[90] = &pc_docks_submarine_profile;
    data_020a4bb8_storage[133] = &pc_dark_world_seesaw_profile;
    data_020a4bb8_storage[143] = &pc_fire_sea_seesaw_profile;
    data_020a4bb8_storage[134] = g_profile_KM1_DORIFU;
    data_020a4bb8_storage[153] = &pc_sky_dorifu_profile;
    data_020a4bb8_storage[39] = &pc_battlefield_seesaw_profile;
    data_020a4bb8_storage[40] = &pc_battlefield_gate_profile;
    data_020a4bb8_storage[67] = &pc_cv_shutter_profile;
    data_020a4bb8_storage[106] = &pc_daObjTdFuta_c_profile;
    data_020a4bb8_storage[104] = &pc_daObjTtFuta_c_profile;
    data_020a4bb8_storage[107] = &pc_daObjTdWater_c_profile;
    data_020a4bb8_storage[105] = &pc_daObjTtWater_c_profile;
    data_020a4bb8_storage[188] = &pc_koopa_race_profile;
    data_020a4bb8_storage[203] = &pc_nknk_profile;
    data_020a4bb8_storage[204] = &pc_nknk_small_profile;
    pc_nknk_init_resources();
    data_020a4bb8_storage[227] = &pc_puku_profile;
    pc_puku_init_resources();
    data_020a4bb8_storage[225] = &pc_shark_profile;
    data_020a4bb8_storage[245] = &pc_water_spout_profile;
    data_020a4bb8_storage[246] = &pc_whirlpool_profile;
    pc_shark_init_resources();
    data_020a4bb8_storage[205] = &pc_koopa_flag_profile;
    data_020a4bb8_storage[46] = &pc_fortress_wall_profile;
    data_020a4bb8_storage[47] = &pc_fortress_cannon_left_wall_profile;
    data_020a4bb8_storage[48] = &pc_fortress_cannon_wall_profile;
    pc_fl_seesaw_init_resources();
    data_020a4bb8_storage[77] = &pc_fl_seesaw_profile;
    pc_unchained_chomp_init_resources();
    data_020a4bb8_storage[337] = g_profile_WANWAN2;
    data_020a4bb8_storage[219] = g_profile_WANWAN;
    data_020a4bb8_storage[27] = g_profile_PILE;
    data_020a4bb8_storage[41] = g_profile_WANWAN_SHUTTER;
    pc_cannon_init_resources();pc_waterbomb_init_resources();
    data_020a4bb8_storage[207] = &pc_cannon_profile;
    data_020a4bb8_storage[208] = &pc_waterbomb_profile;
    data_020a4bb8_storage[339] = &pc_metalnet_profile;
    data_020a4bb8_storage[340] = &pc_castle_cannon_base_profile;
    data_020a4bb8_storage[341] = &pc_castle_hazard_profile;
    data_020a4bb8_storage[338] = &pc_castle_water_profile;
    data_020a4bb8_storage[34] = &pc_basement_pillar_profile;
    data_020a4bb8_storage[35] = &pc_basement_water_profile;
    data_020a4bb8_storage[286] = g_profile_TREE;
    data_020a4bb8_storage[347] = &pc_warp_profile;
    data_020a4bb8_storage[343] = g_profile_SBIRD;
    pc_toad_init_resources();
    data_020a4bb8_storage[185] = g_profile_KINOPIO;
    data_020a4bb8_storage[181] = &pc_buddy_profile;
    const char *qa_no_shutter=getenv("SM64DS_PC_TEST_NO_SHUTTER");
    const char *qa_only=getenv("SM64DS_PC_AUTOMATION_ONLY");
    if(!(qa_only && !strcmp(qa_only,"1") && qa_no_shutter && !strcmp(qa_no_shutter,"1")))
        data_020a4bb8_storage[14] = g_profile_CANNON_SHUTTER;
    // Save & Quit returns to scene1 even when startup used the development
    // course picker. Keep its native factory available for that transition;
    // the boot scene still independently chooses the startup destination.
    data_020a4bb8_storage[1] = &pc_dsmt_profile;
    data_020a4bb8_storage[5] = &pc_minigame_menu_profile;
    data_020a4bb8_storage[361] = &pc_cup_minigame_profile;
    data_020a4bb8_storage[368] = &pc_pachinko_minigame_profile;
    data_020a4bb8_storage[369] = &pc_pachinko2_minigame_profile;
    data_020a4bb8_storage[383] = &pc_roulette_minigame_profile;
    data_020a4bb8_storage[364] = &pc_slot1_minigame_profile;
    data_020a4bb8_storage[377] = &pc_snowball_minigame_profile;
    data_020a4bb8_storage[365] = &pc_slot3_minigame_profile;
    data_020a4bb8_storage[371] = &pc_amida_minigame_profile;
    data_020a4bb8_storage[386] = &pc_hanachan_minigame_profile;
    data_020a4bb8_storage[387] = &pc_teresa_minigame_profile;
    data_020a4bb8_storage[366] = &pc_wanted_profile;
    data_020a4bb8_storage[367] = &pc_sound_minigame_profile;
    data_020a4bb8_storage[362] = &pc_memory_minigame_profile;
    data_020a4bb8_storage[363] = &pc_memory2_minigame_profile;
    data_020a4bb8_storage[379] = &pc_card_minigame_profile;
    data_020a4bb8_storage[381] = &pc_mcarlo_minigame_profile;
    data_020a4bb8_storage[382] = &pc_mcarlo2_minigame_profile;
    data_020a4bb8_storage[384] = &pc_trampoline_minigame_profile;
    data_020a4bb8_storage[385] = &pc_trampoline2_minigame_profile;
    data_020a4bb8_storage[372] = &pc_jump_minigame_profile;
    data_020a4bb8_storage[373] = &pc_jump2_minigame_profile;
    data_020a4bb8_storage[389] = &pc_esp_minigame_profile;
    data_020a4bb8_storage[388] = &pc_bsc_minigame_profile;
    data_020a4bb8_storage[370] = &pc_bomroom_minigame_profile;
    data_020a4bb8_storage[374] = &pc_curling_minigame_profile;
    data_020a4bb8_storage[375] = &pc_curling2_minigame_profile;
    data_020a4bb8_storage[376] = &pc_smartball_minigame_profile;
    data_020a4bb8_storage[378] = &pc_coin_minigame_profile;
    data_020a4bb8_storage[380] = &pc_panel_minigame_profile;
    data_020a4bb8_storage[390] = &pc_flower_minigame_profile;
    data_020a4bb8_storage[0x120] = g_profile_COIN;
    data_020a4bb8_storage[0x121] = g_profile_RED_COIN;
    data_020a4bb8_storage[0x122] = g_profile_BLUE_COIN;
    data_020a4bb8_storage[200] = g_profile_KURIBO;
    data_020a4bb8_storage[9] = &pc_yoshi_egg_profile;
    data_020a4bb8_storage[201] = g_profile_KURIBO_S;
    data_020a4bb8_storage[202] = g_profile_KURIBO_L;
    data_020a4bb8_storage[177] = &pc_star_camera_profile;
    data_020a4bb8_storage[178] = &pc_power_star_profile;
    data_020a4bb8_storage[179] = &pc_silver_star_profile;
    data_020a4bb8_storage[180] = &pc_star_marker_profile;
    data_020a4bb8_storage[192] = &pc_push_block_profile;
    data_020a4bb8_storage[324] = &pc_silver_star_block_tag_profile;
    data_020a4bb8_storage[319] = &pc_kinoko_create_tag_profile;
    data_020a4bb8_storage[36] = &g_profile_C1_TRAP;
    data_020a4bb8_storage[38] = &pc_c1_peach_profile;
    data_020a4bb8_storage[228] = &g_profile_BAKUBAKU;
    data_020a4bb8_storage[231] = &pc_fwoosh_profile;
    data_020a4bb8_storage[182] = &pc_closet_profile;
    data_020a4bb8_storage[320] = &pc_kinoko_tag_profile;
    data_020a4bb8_storage[321] = &pc_oneup_block_tag_profile;
    data_020a4bb8_storage[322] = &pc_mega_block_tag_profile;
    data_020a4bb8_storage[323] = &pc_shell_block_tag_profile;
    data_020a4bb8_storage[329] = g_profile_SECRET_COIN;
    data_020a4bb8_storage[330] = &pc_number_profile;
    data_020a4bb8_storage[13] = &pc_treasure_chest_profile;
    data_020a4bb8_storage[315] = &pc_clam_profile;
    data_020a4bb8_storage[226] = &pc_manta_profile;
    data_020a4bb8_storage[244] = &pc_water_ring_profile;
    data_020a4bb8_storage[62] = &pc_ship_water_profile;
    data_020a4bb8_storage[56] = &pc_bay_sunken_ship_profile;
    data_020a4bb8_storage[57] = &pc_bay_raised_ship_profile;
    data_020a4bb8_storage[242] = &pc_moray_profile;
    data_020a4bb8_storage[291] = &pc_air_bubble_profile;
    data_020a4bb8_storage[269] = &pc_cap_reward_profile;
    pc_goomba_init_resources();
    pc_bombking_init_resources();
    pc_goomboss_init_handles();
    _ZN13SharedFilePtr9ConstructEj(&data_ov102_0214e9c0,0x2b8);
    _ZN13SharedFilePtr9ConstructEj(&data_ov102_0214e9c8,0x2b7);
    data_020a4bb8_storage[189] = g_profile_BOMBKING;
    data_020a4bb8_storage[198] = &pc_goomboss_profile;
    data_020a4bb8_storage[199] = &pc_goomboss_vanish_profile;
    data_020a4bb8_storage[206] = g_profile_BOMBHEI;
    data_020a4bb8_storage[349] = &pc_exit_profile;
    data_020a4bb8_storage[355] = &pc_star_create_profile;
    data_020a4bb8_storage[356] = &pc_slide_manager_profile;
    data_020a4bb8_storage[259] = &pc_racing_penguin_profile;
    data_020a4bb8_storage[348] = g_profile_CH_ROOM;
    data_020a4bb8_storage[334] = &pc_meter_profile;
    data_020a4bb8_storage[335] = &pc_map_profile;
    data_020a4bb8_storage[352] = &pc_demo_profile;
    data_020a4bb8_storage[353] = &pc_door_profile;
    data_020a4bb8_storage[354] = g_profile_STAR_GATE;
    data_020a4bb8_storage[307] = &pc_picture_gate_profile;
    pc_sound_obj_init_callbacks();
    data_020a4bb8_storage[359] = &pc_sound_obj_profile;
#endif
    data_020a4bb8 = data_020a4bb8_storage;
    pc_sync_actor_profile_table_cpp();
    hal_fill_model_vtable();
    /* Player's SharedFilePtr resources and state-member tables are constructed
       by overlay 2's __sinit routine on the DS. Static linking the code does
       not run that overlay-owned initializer, so run it once after providing
       host storage for the overlay globals. */
    if (!pc_player_overlay_data_initialized) {
#if defined(SM64DS_GAME_TARGET)
        pc_demo_init_jugem_resources();
#endif
        __sinit_ov002_02100560();
        __sinit_ov002_021019d0();
        // The map projection subtracts/adds this constructor-owned screen
        // center (128,0,96). Zero BSS is not its initialized value.
        __sinit_ov002_0210804c();
        /* Shared animation records are constructor-owned on the DS. Native
           host static linking does not run that overlay startup automatically. */
#define PC_INIT_PLAYER_ANIM_HANDLE(suffix, file_id) \
        _ZN13SharedFilePtr9ConstructEj(data_ov002_0210##suffix, file_id)
        // e168 was initialized above by the original constructor to archive
        // animation0x8099 (including Yoshi's slide). A legacy0x4c0 override
        // replaced it with a Mario head BMD and crashed the bone-animation reader.
        /* e1c8 is also a live texture-sequence handle (0x80b1). The player
           texture initializer owns this record, so don't replace it with a
           BCA animation handle here. */
        PC_INIT_PLAYER_ANIM_HANDLE(e468, 0x4c2);
        PC_INIT_PLAYER_ANIM_HANDLE(e470, 0x4c3);
        PC_INIT_PLAYER_ANIM_HANDLE(e280, 0x4c4);
        PC_INIT_PLAYER_ANIM_HANDLE(e488, 0x4c5);
        PC_INIT_PLAYER_ANIM_HANDLE(e228, 0x4c6);
        PC_INIT_PLAYER_ANIM_HANDLE(e498, 0x4c7);
        PC_INIT_PLAYER_ANIM_HANDLE(e4a0, 0x4c8);
        PC_INIT_PLAYER_ANIM_HANDLE(e840, 0x4cf);
#undef PC_INIT_PLAYER_ANIM_HANDLE
        /* The LevelEnter state initializer copies ARM9 addresses from ROM
           constants. Replace its three destination member pointers with the
           linked host methods; ChangeState dispatches through this record. */
        *(unsigned int *)(data_ov002_021104b4 + 0x00) =
            pc_player_method_address(&Player::St_LevelEnter_Init);
        *(unsigned int *)(data_ov002_021104b4 + 0x08) =
            pc_player_method_address(&Player::St_LevelEnter_Main);
        *(unsigned int *)(data_ov002_021104b4 + 0x10) =
            pc_player_method_address(&Player::St_LevelEnter_Cleanup);
        pc_fill_player_level_enter_callbacks();
        /* Player constructor side tables store ARM9 pointers; map their
           ordinary FS handles through the locally generated ROM catalog. */
        extern void pc_fs_init_handle_table(void);
        pc_fs_init_handle_table();
        /* The DS path resolver fills these globals before overlay static
           initializers. Build their host equivalent from the generated local
           handle catalog, so SharedFilePtr constructors can resolve IDs. */
        data_0209d3b8 = (unsigned short *)calloc(0x80a, sizeof(unsigned short));
        data_0209d3b0 = 0x80a;
        if (!data_0209d3b8) abort();
        for (unsigned int handleId = 0; handleId < 0x80a; ++handleId) {
            unsigned int fileId = 0;
            extern unsigned int pc_fs_handle_to_file_id(unsigned int);
            fileId = pc_fs_handle_to_file_id(handleId);
            data_0209d3b8[handleId] = (unsigned short)fileId;
        }
        /* Fly Guy fireballs and Snufits share overlay 65's file handles.
           Initialize them only after the native file-ID table is available. */
        __sinit_ov065_0211c110();
        /* Overlay 2 stores ARM9 addresses in this 100-entry texture-sequence
           table. Rebase them before Player's setup code dereferences handles. */
        for (int i = 0; i < 100; ++i) {
            const unsigned int address = (unsigned int)(uintptr_t)data_ov002_020ff2f0[i];
            void *handle = pc_resolve_player_texseq_handle(address);
            if (handle)
                data_ov002_020ff2f0[i] = handle;
            else {
                const char *trace = getenv("SM64DS_PC_TRACE");
                if (trace && trace[0] && trace[0] != '0')
                    fprintf(stderr, "[sm64ds] unresolved player texseq entry[%d]=%08x\n",
                            i, address);
            }
            const char *trace = getenv("SM64DS_PC_TRACE");
            if (trace && trace[0] && trace[0] != '0')
                fprintf(stderr, "[sm64ds] player texseq slot[%d] guest=%08x host=%p file=%04x\n",
                        i, address, (void *)(uintptr_t)data_ov002_020ff2f0[i],
                        *(unsigned short *)((uintptr_t)data_ov002_020ff2f0[i]));
        }
        /* The 1-Up logo handle is a class-specific global constructor in
           the actor TU. That TU is not part of the PC boot source closure,
           but Player's resource path consumes its model handle directly. */
        _ZN13SharedFilePtr9ConstructEj(data_ov002_02110aa4, 0x436);
        /* Rebase each animation handle, including the ending rows. */
        for (unsigned int &address : data_ov002_020ff480) {
            void *handle = pc_resolve_player_anim_handle(address);
            if (handle)
                address = (unsigned int)(uintptr_t)handle;
            else {
                const char *trace = getenv("SM64DS_PC_TRACE");
                if (trace && trace[0] && trace[0] != '0')
                    fprintf(stderr, "[sm64ds] unresolved player anim entry[%td]=%08x\n",
                            &address - data_ov002_020ff480, address);
            }
        }
        data_ov002_020ff790[0] = data_ov002_0210e798;
        data_ov002_020ff790[1] = data_ov002_0210e798;
        data_ov002_020ff790[2] = data_ov002_0210e4f0;
        data_ov002_020ff790[3] = data_ov002_0210e798;
        /* These three four-entry tables name the body, cap, and shell model
           handles through ARM9 addresses in the extracted overlay bytes. */
        void **modelHandles = (void **)data_ov002_0210a68c;
        modelHandles[0] = data_ov002_0210ec50;
        modelHandles[1] = data_ov002_0210ebb8;
        modelHandles[2] = data_ov002_0210ec60;
        modelHandles[3] = data_ov002_0210e818;
        modelHandles = (void **)data_ov002_0210a69c;
        modelHandles[0] = data_ov002_0210e690;
        modelHandles[1] = data_ov002_0210eb20;
        modelHandles[2] = data_ov002_0210e758;
        modelHandles[3] = data_ov002_0210e7a8;
        modelHandles = (void **)data_ov002_0210a6ac;
        modelHandles[0] = data_ov002_0210ec38;
        modelHandles[1] = data_ov002_0210eb00;
        modelHandles[2] = data_ov002_0210e790;
        modelHandles[3] = data_ov002_0210e7f0;
        pc_player_overlay_data_initialized = true;
#if defined(SM64DS_GAME_TARGET)
        pc_door_init_tables();
#endif
        const char *trace = getenv("SM64DS_PC_TRACE");
        if (trace && trace[0] && trace[0] != '0') {
            unsigned char *handles[] = {
                data_ov002_0210e798, data_ov002_0210e4f0,
                data_ov002_0210e3d8, data_ov002_0210e6c0,
                data_ov002_0210eb98, data_ov002_0210eb88,
                data_ov002_0210e4c0,
            };
            for (int i = 0; i < 7; ++i)
                fprintf(stderr, "[sm64ds] ov002 Player handle[%d]=%04x storage=%p\n",
                        i, *(unsigned short *)handles[i], (void *)handles[i]);
        }
    }
}

#endif // SM64DS_GAME_TARGET

void *_ZN7fBase_cC2Ev(char *self)
{
    *(void **)self = data_02099edc;
    _ZN7fBase_c9SceneNodeC1Ev(self + 0x14);
    *(void **)(self + 0x24) = self;             /* sceneNode.actor */
    for (int off = 0x28; off <= 0x38; off += 0x10) {
        *(void **)(self + off) = 0;
        *(void **)(self + off + 4) = 0;
        *(void **)(self + off + 8) = self;
        *(unsigned short *)(self + off + 0xc) = 0;
        *(unsigned short *)(self + off + 0xe) = 0;
    }
    int id = data_02099e70[0];
    *(int *)(self + 4) = id;
    data_02099e70[0] = id + 1;
    *(int *)(self + 8) = data_020a4b60[0];
    *(unsigned short *)(self + 0xc) = data_020a4b54;
    *(unsigned char *)(self + 0x12) = data_020a4b48;
    func_0203b438(data_020a4b6c, self + 0x14, (void *)(size_t)data_020a4b64[0]);
    {
        unsigned short *info = (unsigned short *)data_020a4bb8[
            *(unsigned short *)(self + 0xc)];
        *(unsigned short *)(self + 0x28 + 0xc) = info[2];   /* prio at +4 */
        *(unsigned short *)(self + 0x28 + 0xe) = info[2];
        *(unsigned short *)(self + 0x38 + 0xc) = info[3];   /* prio at +6 */
        *(unsigned short *)(self + 0x38 + 0xe) = info[3];
    }
    {
        char *parent = (char *)(size_t)func_02043810(data_020a4b6c);
        if (parent) {
            unsigned char pf = *(unsigned char *)(parent + 0x13);
            if (pf & 3)
                *(unsigned char *)(self + 0x13) |= 2;
            if (pf & 0xC)
                *(unsigned char *)(self + 0x13) |= 8;
        }
    }
    return self;
}
} /* extern "C" */

// ---- gate-9 storage and bridges -------------------------------------------
extern "C" {
void *_ZTV17dExtShadowModel_c[8];

// ov098's SharedFilePtr entry table for the arrow signs: three-pointer
// entries {model, kcl, ?}. The smoke seeds the pointers with its own
// SharedFilePtr objects (on DS these live prebuilt in the overlay's data).
void *data_ov098_0213c380[6];
} /* extern "C" */

extern "C" {
/* asm primitive: plain 48-byte block copy (with writeback, unlike the
   FIFO-fixed variant) */
void Copy48Bytes(int *src, int *dst) { for (int i = 0; i < 12; ++i) dst[i] = src[i]; }
// Shared Matrix4x3 scratch: twelve words. A four-word allocation lets model
// translation writes corrupt the neighboring spawn context and actor list.
int data_020a0e68[12];
static_assert(sizeof(data_020a0e68) == 48, "shared Matrix4x3 extent");
short data_0208e378;
short *data_0209b45c;      /* spawn default rotation ptr (null = none) */
short *data_0209b460;      /* spawn default position ptr */
signed char data_0209b44c_c;
int data_0209b468[4];      /* actor list head the ctor links into */
}
#pragma comment(linker, "/alternatename:?data_0209b44c@@3CA=_data_0209b44c_c")
#pragma comment(linker, "/alternatename:_data_0209b44c=_data_0209b44c_c")

// The C base constructor stores this address before the derived spawn replaces
// it with ArrowSignRight's manual host vtable. No base virtual dispatch occurs
// during that interval, but the storage must exist for the raw relocation.
extern "C" void *_ZTV10dBgActor_c[32] = {};


extern "C" {
unsigned char data_0209f2d8_c;   /* mega-char state byte: none */
int data_0209ceec[4];            /* shadow scale globals */
int data_0209cef4[4];
}
#pragma comment(linker, "/alternatename:_data_0209f2d8=_data_0209f2d8_c")
#pragma comment(linker, "/alternatename:?data_020a0e68@@3UMatrix4x3@@A=_data_020a0e68")

extern "C" {
void Matrix4x3_FromRotationY(void *m, int a);
void hal_m43_roty(void *m, int a) { Matrix4x3_FromRotationY(m, a); }
}

extern "C" {
/* asm primitive: 4x3 fx32 Y-rotation from (sin, cos):
   rows {c,0,-s},{0,1,0},{s,0,c},{0,0,0} */
void func_02052820(int *m, int s, int c)
{
    m[0] = c;      m[1] = 0; m[2] = -s;
    m[3] = 0;      m[4] = 0x1000; m[5] = 0;
    m[6] = s;      m[7] = 0; m[8] = c;
    m[9] = 0;      m[10] = 0; m[11] = 0;
}
}

// Actor teardown must release its child heap through the native Heap::Destroy
// implementation. The game supplies the C-spelled bridge in dsmt_scene.cpp.
extern "C" {
void Memory_Deallocate(void *p);
#if defined(SM64DS_GAME_TARGET)
void Heap_Destroy(void *h)
{
    if (!h) return;
    auto *heap=static_cast<Heap *>(h);
    heap->VDestroy();
    Heap *parent=heap->parentHeap;
    // The parent may immediately reuse this storage. Clear the fields first.
    heap->heapStart=nullptr;
    heap->heapSize=0;
    heap->parentHeap=nullptr;
    if (parent) parent->Deallocate(heap);
}
#else
// The small actor smoke fixture does not link the heap-destruction closure.
void Heap_Destroy(void *h)
{
    (void)h;
    fprintf(stderr, "FATAL: Heap_Destroy reached (unwired)\n");
    abort();
}
#endif
}

extern "C" {
int func_0204424c(char *c);
int hal_f0204424c(char *c) { return func_0204424c(c); }
}
extern "C" { int data_020a4b68[1]; }
extern "C" {
signed char data_0209f2f8;
signed char data_0209f2f4;
unsigned char data_0209f208;
unsigned char data_0209f1f4;
unsigned char data_0209f2bc;
short data_0209f308;
unsigned int data_0209f34c;
unsigned int data_0209f4f8[4096];
int data_0209f358[4];
char *data_0209f314;
unsigned char data_0209f37c[12];
int data_0209f40c[12];
}

#pragma comment(linker, "/alternatename:?data_0209f34c@@3HA=_data_0209f34c")

extern "C" {
void func_02052800(int *m, int s, int c)
{
    m[0] = 0x1000; m[1] = 0;     m[2] = 0;
    m[3] = 0;      m[4] = c;     m[5] = s;
    m[6] = 0;      m[7] = -s;    m[8] = c;
    m[9] = 0;      m[10] = 0;    m[11] = 0;
}
void func_0205283c(int *m, int s, int c)
{
    m[0] = c;      m[1] = s;     m[2] = 0;
    m[3] = -s;     m[4] = c;     m[5] = 0;
    m[6] = 0;      m[7] = 0;     m[8] = 0x1000;
    m[9] = 0;      m[10] = 0;    m[11] = 0;
}
}

/* BSS globals owned by the actor/stage runtime. Scalar types and the clipper
   extent come from their production declarations; the save flags cover all
   valid course IDs, with host room for the full byte-indexed course domain. */
extern "C" {
u32 data_0209b464;
#if !defined(SM64DS_GAME_TARGET)
u8 data_0209cab4[0x40];
#endif
s32 data_0209e650;
u8 data_0209f20c;
u8 data_0209f220;
u8 data_0209f274;
u8 data_0209f294;
u8 data_0209f2c0;
u8 data_0209f2c4;
void *data_0209f318;
dClipper data_0209f43c;
void *data_0209ee74;
fBase_c *data_0209f5c0;
s32 data_0209fc68;
}




