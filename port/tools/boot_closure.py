#!/usr/bin/env python3
"""Report the static source closure below the ARM9 boot and scene-loop roots.

This is a dependency audit, not a linker: indirect actor/profile tables and
ROM-owned data are reported as known limitations rather than guessed away.
"""

import argparse
import hashlib
import json
import pathlib
import re
import sys


DEFAULT_ROOTS = ("daOnms_c_classInit", "daTor_c_classInit", "func_ov002_020de328", "func_ov002_020de33c", "daJango_c_classInit", "daSanbo_c_classInit_SANBO", "daSanbo_c_classInit_SANBO_BODY", "daBgSnwmn_c_classInit", "daBgSnmBdy_c_classInit", "daBgSnmHed_c_classInit", "func_0201a054", "func_020197b8",
                 "daObjKinokoTag_c_classInit_KINOKO_TAG", "daObjKinokoTag_c_classInit_KINOKO_CREATE_TAG",
                 "daBttBk_c_classInit",
                 "daKpa_c_classInit", "daKpaTail_c_classInit", "daKpaFire_c_classInit", "daKirai_c_classInit", "daObjKey_c_classInit_OBJ_KEY",
                 "_ZN10dScStage_c14GraphCallback1Ev",
                 "func_0204c194", "func_0204c0a8", "func_0204c0e8",
                 "daKinopio_c_classInit", "_ZN11daKinopio_cD1Ev",
                 "daSBird_c_classInit", "_ZN9daSBird_cD1Ev", "daOwl_c_classInit",
                 "daCnn_c_classInit", "daWbm_c_classInit", "daTree_c_classInit",
                 "daPropeller_Heyho_Fire_c_classInit", "daYurei_Mucho_c_classInit", "__sinit_ov065_0211c110",
                 "daObjKi_Hasira_c_classInit",
                 "daObjTbox_c_classInit", "daObjAbuku_c_classInit", "daObjShell_c_classInit",
                 "daManta_c_classInit", "daWater_Ring_c_classInit",
                 "daDsn_c_classInit", "daDkk_c_classInit", "daDgr_c_classInit", "daObjBkBillboard_c_classInit", "daObjBk_Botaosi_c_classInit", "daObjBk_Dossunbar_c_classInit_BK_DOSSUNBAR_L", "daObjBk_Dossunbar_c_classInit_BK_DOSSUNBAR_S", "daPkn_c_classInit", "daFPkn_c_classInit_FIREPAKUN", "daFPkn_c_classInit_FIREPAKUN_S", "daFPkn_c_classInit_PAKUN2", "daSpd_c_classInit", "_ZN10ScuttlebugD1Ev",
                 "daPgBby_c_classInit", "daPgMthr_c_classInit", "daPgRcer_c_classInit", "_ZN6Player8IsDivingEv",
                 "daObjKsWater_c_classInit",
                 "daObjKi_Fune_c_classInit_KI_FUNE", "daObjKi_Fune_c_classInit_KI_FUNE_UP",
                 "daMoray_c_classInit",
                 "daWarpkun_c_classInit", "_ZN11daWarpkun_cD1Ev",
                 "daObjMc_Metalnet_c_classInit",
                 "daRedBombhei_c_classInit", "daObjCannonShutter_c_classInit",
                 "daWanwan_c_classInit", "daWanwan2_c_classInit", "daObjPile_c_classInit", "daObjWanwanShutter_c_classInit",
                 "daObjFl_London_c_classInit",
                 "daObjFl_Puzzle_c_classInit", "daObjFl_Coin_c_classInit",
                 "daObjFl_Seesaw_c_classInit", "daObjRc_Tikuwa_c_classInit", "daObjRcBuranko_c_classInit",
                 "daObjSeesaw_c_classInit_KM1_SEESAW",
                 "daObjSeesaw_c_classInit_KM2_YOKOSEESAW",
                 "daObjSeesaw_c_classInit_KM3_YOKOSEESAW",
                 "daObjSeesaw_c_classInit_KM3_SEESAW",
                 "daObjKm3_Kurumajiku_c_classInit", "daObjKm3_Kuruma_c_classInit",
                 "daIwante_c_classInit", "daDpLift_c_classInit", "daObjDlPyramid_c_classInit", "daObjDlPyramidDummy_c_classInit", "daObjWlPolelift_c_classInit", "daObjWlKoopaShutter_c_classInit", "daObjSeesaw_c_classInit_SEESAW", "daObjSeesaw_c_classInit_BOMB_SEESAW",
                 "daObjSeesaw_c_classInit_RC_SEESAW",
                 "daObjKm1_Dorifu_c_classInit", "daObjKm3_Dorifu_c_classInit",
                 "daLinelift2_c_classInit_KM2_SUSUMU", "daLinelift2_c_classInit_KM3_LIFT",
                 "daObjKm2_Gura_c_classInit", "daObjFl_Gura_c_classInit", "daObjFl_Ring_c_classInit",
                 "daObjFlMaruta_c_classInit", "daObjHmMaruta_c_classInit", "daObjHmBskt_c_classInit",
                 "daMky_c_classInit_MONKEY_STAR", "daMky_c_classInit_MONKEY_THIEF",
                 "daObj_volcanoCannon_c_classInit",
                 "daObjFl_Amilift_c_classInit", "daObjFm_Battan_c_classInit", "daObjLava_c_classInit",
                 "daObjEwmIceBlock_c_classInit", "daObjIceBlock_c_classInit",
                 "daObjEwbIce_c_classInit_EWB_ICE_A", "daObjEwbIce_c_classInit_EWB_ICE_B",
                 "daObjEwbIce_c_classInit_EWB_ICE_C", "_ZN13daObjEwbIce_cD1Ev",
                 "daKing_Donketu_c_classInit", "daPgDfdr_c_classInit",
                 "daSnmBth_c_classInit", "_ZN6Player8BlowAwayEs",
                 "daSnowman_c_classInit", "daSnowball_c_classInit", "daHuwa_c_classInit", "daGmch_c_classInit", "daBtfly_c_classInit", "daBasabasa_c_classInit", "daObjRc_Hane_c_classInit", "daMcFlag_c_classInit", "daObjDpBrock_c_classInit", "daSlide_Box_c_classInit", "daObjBkKillerdai_c_classInit", "daKlr_c_classInit",
                 "daFish_c_classInit", "daObjWakame_c_classInit",
                 "daObjWaterfall_c_classInit", "daObjKumo_c_classInit",
                 "daObjKb1Billboard_c_classInit",
                 "daObjHsBillboard_c_classInit_HS_MOON",
                 "daObjHsBillboard_c_classInit_HS_STAR",
                 "daObjHsBillboard_c_classInit_HS_Y_STAR",
                 "daObjHsBillboard_c_classInit_HS_B_STAR",
                 "daObjClock_c_classInit_CLOCK_LONG", "daObjClock_c_classInit_CLOCK_SHORT",
                 "daObjClockHuriko_c_classInit",
                 "daObjCtMecha03_c_classInit", "daObjCtMecha05_c_classInit", "daObjCtMecha11_c_classInit",
                 "daObjCtMecha10_c_classInit_CT_MECHA10", "daObjCtMecha10_c_classInit_CT_MECHA12L", "daObjCtMecha10_c_classInit_CT_MECHA12S",
                 "daObjCtKaitendai_c_classInit_CT_MECHA06",
                 "daObjCtKaitendai_c_classInit_CT_MECHA07",
                 "daObjCtRotateBlock_c_classInit_CT_MECHA01",
                 "daObjCtRotateBlock_c_classInit_CT_MECHA02",
                 "daObjIceBoard_c_classInit",
                 "daObjSlIceBlock_c_classInit_SL_ICEBLOCK", "daObjSlIceBlock_c_classInit_SL_ICEBLOCK_SHOT",
                 "daBbl_c_classInit", "daObjFlamethrower_c_classInit",
                 "daObjFire_c_classInit_OBJ_RED_FIRE", "daObjFire_c_classInit_OBJ_BLUE_FIRE",
                 "_ZN13daObjMaruta_c6RenderEv", "_ZN13daObjMaruta_c15OnHitByMegaCharER6Player",
                 "daObjFl_UkiKi_c_classInit", "daObjFl_Ukiyuka_c_classInit_FL_UKIYUKA", "daObjFl_Ukiyuka_c_classInit_FL_UKIYUKA_L",
                 "_ZN17daObjFl_Ukiyuka_c13InitResourcesEv",
                 "daObjKm2_Ami_Bou_c_classInit",
                 "daObjKm2_Agaru_c_classInit", "daObjKm2_Nobiru_c_classInit",
                 "daObjSimpleLift_c_classInit_KM3_DERU01", "daObjSimpleLift_c_classInit_KM3_DERU02",
                 "daObjBk_Lift_c_classInit", "daObjSm_Lift_c_classInit",
                 "daObjBk_Rotebar_c_classInit", "daObjBk_Ukisima_c_classInit",
                 "daObjBk_Kabe_c_classInit_BK_KABE00", "daObjBk_Kabe_c_classInit_BK_KABE01",
                 "daDossy_c_classInit", "daDossyCap_c_classInit", "daGrock_c_classInit",
                 "daBrq_c_classInit", "daPopoi_c_classInit", "daMenbo_c_classInit", "daBtn_c_classInit_BATAN", "daHolhei_c_classInit", "daKrpa_c_classInit", "daKpFr_c_classInit", "_ZN6Player12GetHurtStateEv",
                 "_ZN6Player5ShockEj",
                 "daObjKm2_Ukishima_c_classInit",
                 "daDonketu_c_classInit", "daBDonketu_c_classInit", "_ZN7daOts_c19InitResourcesCommonEv", "_ZN7daOts_c14BehaviorCommonEv",
                 "daIDonketu_c_classInit",
                 "daBar_c_classInit",
                 "daObjKi_Ita_c_classInit", "daObjWcObj01_c_classInit", "_ZN17daObjFloatBoard_c19func_ov002_020b5e58EP27daObjFloatBoard_c_Resources", "_ZN17daObjFloatBoard_c8BehaviorEv", "daObjWcObj06_c_classInit", "daObjWc_Obj02_c_classInit", "daObjWc_Obj03_c_classInit", "daObjWc_Mizu_c_classInit", "daObjSimpleLift_c_classInit_KM1_DERU", "daObjSimpleLift_c_classInit_KM2_RIFUT01", "daObjSimpleLift_c_classInit_KM2_RIFUT02", "daObjSimpleLift_c_classInit_RC_RIFT01", "daObjSimpleBg_c_classInit_DOKAN", "daObjWlSubmarine_c_classInit", "daObjRotateUpdownLift_c_classInit_UPDOWN_LIFT", "daObjRotateUpdownLift_c_classInit_HS_UPDOWN_LIFT", "daObjKm1_Ukishima_c_classInit", "daObjKm1_Kuruma_c_classInit", "daObjKm1_Kurumajiku_c_classInit",
                 "daObjBSwdoor_c_classInit", "daObjCvShutter_c_classInit", "daObjTdFuta_c_classInit", "daObjTtFuta_c_classInit", "daObjTdWater_c_classInit", "daObjTtWater_c_classInit",
                 "daRNk_c_classInit", "daRFlag_c_classInit", "daNknk_c_classInit_NOKONOKO", "daNknk_c_classInit_NOKONOKO_S", "daPukupuku_c_classInit", "daShark_c_classInit", "daWater_Hakidasi_c_classInit", "daWater_Tatumaki_c_classInit",
                 "daObjBlockL_c_classInit_BLOCK_L",
                 "daObjBlockItemTag_c_classInit_BLK_SLVSTAR_TAG",
                 "daObjBlockItemTag_c_classInit_BLK_OKINOKO_TAG",
                 "daObjBlockItemTag_c_classInit_BLK_SKINOKO_TAG",
                 "daObjBlockItemTag_c_classInit_BLK_GNSHELL_TAG",
                 "daObjBlockS_c_classInit",
                 "da1up_c_classInit_ONEUPKINOKO",
                 "da1up_c_classInit_SCALEUP_KINOKO",
                 "daObj1UpLogo_c_classInit",
                 "daObjTatefuda_c_classInit",
                 "daObjWc_Obj04_c_classInit", "daObjWc_Obj05_c_classInit",
                 "daObjBC_Switch_c_classInit",
                 "daSCoin_c_classInit", "daObjNumber_c_classInit", "daObjPushblock_c_classInit",
                 "daObjHatenaBlock_c_classInit_ITEM_BLOCK",
"daObjHatenaBlock_c_classInit_VS_ITEM_BLOCK",
                 "daShl_c_classInit",
                 "daObjHatenaBlock_c_classInit_HATENA_BLOCK",
                 "daObjPowerUpItem_c_classInit",
                 "daFeather_c_classInit",
                 "daObjHatenaSwitch_c_classInit",
                 "daObjC1Hikari_c_classInit",
                 "daSetSE_c_classInit",
                 "daESwitch_c_classInit", "daECreate_c_classInit",
                 "daObjHeart_c_classInit",
                 "daObjYajirusi_c_classInit_YAJIRUSI_L", "daObjYajirusi_c_classInit_YAJIRUSI_R",
                 "daObjTh_Fall_Block_c_classInit", "daObjBk_Fall_Block_c_classInit",
                 "daObjFl_Fall_Block_c_classInit", "daObjFl_Block_c_classInit",
                 "daObjKm2_Fall_Block_c_classInit", "daKpa2Bg_c_classInit", "daKpa3Bg_c_classInit",
                 "daTrsTrap_c_classInit_MERRYGOROUND",
                 "daTrsTrap_c_classInit_TERESAPIT",
                 "daTrsTrap_c_classInit_BOOKSHELF", "daBook_c_classInit_BOOK_SWITCH",
                 "daBook_c_classInit_SHOOT_BOOK",
                 "daBook_c_classInit_KILLER_BOOK", "daBookGen_c_classInit",
                 "daChair_c_classInit", "daPiano_c_classInit",
                 "daObjEmmYuka_c_classInit", "daObjEmmLog_c_classInit",
                 "daKuriKing_c_classInit_KURIKING", "daKuriKing_c_classInit_KURIKING_VANISH",
                 "daUdlift_c_classInit_UDLIFT_TERESA", "daUdlift_c_classInit_UDLIFT",
                 "daUdlift_c_classInit_RC_RIFT02", "daObjPathLift_c_classInit", "daObjRcCarpet_c_classInit", "daObjRc_Kaitendai_c_classInit", "daObjFl_Koma_D_c_classInit", "daObjFl_KomaU_c_classInit", "daObjCvNewsLift_c_classInit", "daObjWc_Obj07_c_classInit", "daObjKm3_Kaitendai_c_classInit", "daIbl_c_classInit", "daObjCasket_c_classInit",
                 "daEykn_c_classInit_EYEKUN", "daEykn_c_classInit_EYEKUN_BOSS", "daEyBm_c_classInit",
                 "daTrs_c_classInit_TERESA", "daTrs_c_classInit_BOSS_TERESA", "daFPknBall_c_classInit",
                 "daTrsIcon_c_classInit", "daTBasket_c_classInit",
                 "func_ov055_02111264",
                 "_ZN11daTrsTrap_c13InitResourcesEv",
                 "daObjSwitch_c_classInit_HANSWITCH", "daObjSwitch_c_classInit_STAR_SWITCH",
                 "_ZN13daObjSwitch_c13InitResourcesEv",
                 "daObjC0_Switch_c_classInit", "daObjC0Water_c_classInit",
                 "daMip_c_classInit", "daObj_Mip_Key_c_classInit",
                 "daChScene_c_classInit", "daSCre_c_classInit", "daSldMng_c_classInit", "daChRoom_c_classInit", "daDoor_c_classInit", "daStarGate_c_classInit", "dMap_c_classInit", "dMeter_c_classInit",
                 "daPicGate_c_classInit", "_ZN11daPicGate_cD1Ev", "_ZN11daPicGate_c19func_ov080_021261f4Ev",
                 "daDemo_c_classInit", "daC_Jugem_c_classInit", "__sinit_02073e6c",
                 "func_ov002_020e1e70", "func_ov002_020e200c",
                 "func_ov002_020e1c20", "_ZN9dCamera_cD1Ev",
                 "_ZN10dScStage_c14GraphCallback2Ev", "__sinit_ov002_0210804c",
                 "dScDSMT_c_classInit","func_ov007_020c3e4c","func_ov007_020c3e64",
                 "dScMiniGm_c_classInit", "dScMgLuigi_c_classInit", "dScMgFlower_c_classInit", "dScMgCoin_c_classInit",
                 "_ZN11dScMgCoin_c13InitResourcesEv", "_ZN11dScMgCoin_c8BehaviorEv", "_ZN11dScMgCoin_c6RenderEv",
                 "dScMgBomroom_c_classInit", "_ZN14dScMgBomroom_c13InitResourcesEv", "_ZN14dScMgBomroom_c8BehaviorEv", "_ZN14dScMgBomroom_c6RenderEv",
                 "dScMgCurling_c_classInit", "_ZN14dScMgCurling_c13InitResourcesEv", "_ZN14dScMgCurling_c8BehaviorEv", "_ZN14dScMgCurling_c6RenderEv",
                 "dScMgCurling2_c_classInit", "_ZN15dScMgCurling2_c13InitResourcesEv", "_ZN15dScMgCurling2_c8BehaviorEv", "_ZN15dScMgCurling2_c6RenderEv", "_ZN15dScMgCurling2_cD1Ev", "_ZN15dScMgCurling2_c9DrawMarksEv",
                 "dScMgCup_c_classInit", "_ZN10dScMgCup_c13InitResourcesEv", "_ZN10dScMgCup_c8BehaviorEv", "_ZN10dScMgCup_c6RenderEv",
                 "dScMgPachinko_c_classInit", "_ZN15dScMgPachinko_c13InitResourcesEv", "_ZN15dScMgPachinko_c8BehaviorEv", "_ZN15dScMgPachinko_c6RenderEv", "_ZN15dScMgPachinko_c13OnYoshiTryEatEi",
                 "dScMgPachinko2_c_classInit", "_ZN16dScMgPachinko2_c13InitResourcesEv", "_ZN16dScMgPachinko2_c8BehaviorEv", "_ZN16dScMgPachinko2_c6RenderEv", "_ZN16dScMgPachinko2_c13OnYoshiTryEatEi",
                 "dScMgHanachan_c_classInit", "_ZN15dScMgHanachan_c13InitResourcesEv", "_ZN15dScMgHanachan_c16CleanupResourcesEv", "_ZN15dScMgHanachan_c8BehaviorEv", "_ZN15dScMgHanachan_c6RenderEv",
    "dScMgRoulette_c_classInit", "_ZN15dScMgRoulette_c13InitResourcesEv", "_ZN15dScMgRoulette_c16CleanupResourcesEv", "_ZN15dScMgRoulette_c8BehaviorEv", "_ZN15dScMgRoulette_c6RenderEv", "_ZN15dScMgRoulette_c13OnYoshiTryEatEi", "_ZN15dScMgRoulette_c13OnTurnIntoEggEi",
    "dScMgSlot1_c_classInit", "_ZN12dScMgSlot1_c13InitResourcesEv", "_ZN12dScMgSlot1_c8BehaviorEv", "_ZN12dScMgSlot1_c6RenderEv", "_ZN12dScMgSlot1_c13OnYoshiTryEatEi", "_ZN12dScMgSlot1_c15OnHitByMegaCharEv", "_ZN12dScMgSlot1_c19OnHitFromUnderneathEv",
    "dScMgSnowball_c_classInit", "_ZN15dScMgSnowball_c13InitResourcesEv", "_ZN15dScMgSnowball_c16CleanupResourcesEv", "_ZN15dScMgSnowball_c8BehaviorEv", "_ZN15dScMgSnowball_c6RenderEv", "_ZN15dScMgSnowball_c13OnYoshiTryEatEi", "_ZN15dScMgSnowball_c11OnAttacked2Ev", "_ZN15dScMgSnowball_c8OnKickedEv", "_ZN15dScMgSnowball_c8OnPushedEv",
    "dScMgSound_c_classInit", "_ZN12dScMgSound_c13InitResourcesEv", "_ZN12dScMgSound_c8BehaviorEv", "_ZN12dScMgSound_c6RenderEv", "_ZN12dScMgSound_c13OnYoshiTryEatEi",
    "dScMg3DEsp_c_classInit", "_ZN12dScMg3DEsp_c13InitResourcesEv", "_ZN12dScMg3DEsp_c16CleanupResourcesEv", "_ZN12dScMg3DEsp_c8BehaviorEv", "_ZN12dScMg3DEsp_c6RenderEv", "_ZN12dScMg3DEsp_c13OnYoshiTryEatEi",
    "dScMgSlot3_c_classInit", "_ZN12dScMgSlot3_c13InitResourcesEv", "_ZN12dScMgSlot3_c8BehaviorEv", "_ZN12dScMgSlot3_c6RenderEv", "_ZN12dScMgSlot3_c13OnYoshiTryEatEi", "_ZN12dScMgSlot3_c16OnAimedAtWithEggEv", "_ZN12dScMgSlot3_c25OnAimedAtWithEggReturnVecEv", "_ZN12dScMgSlot3_c9Virtual80Ev",
    "_ZN19dScMgSingle3DBase_c18AfterInitResourcesEj", "_ZN19dScMgSingle3DBase_c21AfterCleanupResourcesEj",
    "_ZN19dScMgSingle3DBase_c14BeforeBehaviorEv", "_ZN19dScMgSingle3DBase_c12BeforeRenderEv",
    "_ZN19dScMgSingle3DBase_c24OnHitByCannonBlastedCharEv", "_ZN19dScMgSingle3DBase_c9Virtual84Ev",
    "dScMgAmida_c_classInit", "_ZN12dScMgAmida_c13InitResourcesEv", "_ZN12dScMgAmida_c8BehaviorEv", "_ZN12dScMgAmida_c6RenderEv", "_ZN12dScMgAmida_c13OnYoshiTryEatEi",
                 "dScMgTeresa_c_classInit", "_ZN13dScMgTeresa_c13InitResourcesEv", "_ZN13dScMgTeresa_c8BehaviorEv", "_ZN13dScMgTeresa_c6RenderEv", "_ZN13dScMgTeresa_c13OnYoshiTryEatEi", "_ZN13dScMgTeresa_c9Virtual50Ev", "_ZN13dScMgTeresa_c9Virtual88Eiiii",
                 "dScMgMemory_c_classInit", "_ZN13dScMgMemory_c13InitResourcesEv", "_ZN13dScMgMemory_c8BehaviorEv", "_ZN13dScMgMemory_c6RenderEv",
                 "dScMgMemory2_c_classInit", "_ZN14dScMgMemory2_c13InitResourcesEv", "_ZN14dScMgMemory2_c8BehaviorEv", "_ZN14dScMgMemory2_c6RenderEv",
                 "dScMgCard_c_classInit", "_ZN11dScMgCard_c13InitResourcesEv", "_ZN11dScMgCard_c8BehaviorEv", "_ZN11dScMgCard_c6RenderEv",
                 "dScMgMCarlo_c_classInit", "_ZN13dScMgMCarlo_c13InitResourcesEv", "_ZN13dScMgMCarlo_c8BehaviorEv", "_ZN13dScMgMCarlo_c6RenderEv",
                 "dScMgMCarlo2_c_classInit", "_ZN14dScMgMCarlo2_c13InitResourcesEv", "_ZN14dScMgMCarlo2_c8BehaviorEv", "_ZN14dScMgMCarlo2_c6RenderEv", "_ZN14dScMgMCarlo2_c16CleanupResourcesEv",
                 "dScMgJump_c_classInit", "_ZN11dScMgJump_c13InitResourcesEv", "_ZN11dScMgJump_c8BehaviorEv", "_ZN11dScMgJump_c6RenderEv", "_ZN11dScMgJump_c13OnYoshiTryEatEi",
                 "__sinit_ov006_0212f660", "__sinit_ov006_0212f6b4", "__sinit_ov006_0212fc7c",
                 "dScMgBSC_c_classInit", "_ZN10dScMgBSC_c13InitResourcesEv", "_ZN10dScMgBSC_c8BehaviorEv", "_ZN10dScMgBSC_c6RenderEv",
                 "dScMgPanel_c_classInit", "_ZN12dScMgPanel_c13InitResourcesEv", "_ZN12dScMgPanel_c8BehaviorEv", "_ZN12dScMgPanel_c6RenderEv",
                 "dScStarSel_c_classInit", "_ZN12dScStarSel_c13InitResourcesEv",
                 "_ZN12dScStarSel_c16CleanupResourcesEv", "_ZN12dScStarSel_c8BehaviorEv",
                 "_ZN12dScStarSel_c6RenderEv", "dScGameOver_c_classInit")
SYMBOL_ROW = re.compile(r"^(\S+) kind:(function\([^)]*\)) addr:0x([0-9a-fA-F]+)")
IDENTIFIER = re.compile(r"\b[A-Za-z_][A-Za-z0-9_]*\b")
ASM = re.compile(r"^\s*(?:extern\s+\"C\"\s+)?(?:__)?asm\s", re.MULTILINE)
SYMBOL_ANNOTATION = re.compile(
    r"//\s*@symbol\s+(_Z(?:N|\d)\S+|func_(?:ov\d+_)?[0-9a-fA-F]{8})")
COMMENT_OR_STRING = re.compile(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'')
QUALIFIED_DEFINITION = re.compile(
    r"(?m)^[ \t]*[^\n;{}]*?"
    r"((?:[A-Za-z_]\w*::)+~?[A-Za-z_]\w*)[ \t]*"
    r"\([^;{}]*\)[ \t\r\n]*(?:const[ \t\r\n]*)?\{")


DEFAULT_ROOTS = ("daMugenBGM_c_classInit", "daHanachan_c_classInit", "daObjCtMecha04_c_classInit_CT_MECHA04L", "daObjCtMecha04_c_classInit_CT_MECHA04S", "daObjCtMecha09_c_classInit", "daObjRc_Dorifu_c_classInit", "daObjRc_Guruguru_c_classInit", "daObjCloset_c_classInit", "daHyuhyu_c_classInit", "daObjC1_Trap_c_classInit", "daObjC1Peach_c_classInit", "daBakubaku_c_classInit", "daTgz_c_classInit", "daJgm_c_classInit", "daChoropu_c_classInit", "daChoro_Rock_c_classInit",
                 "daObjKanban_c_classInit", "func_ov002_020bec9c",
                 "_ZN10dCcAcPos_c4InitEP8dActor_cRK7Vector35Fix12IiES6_jj") + DEFAULT_ROOTS


def source_text(path: pathlib.Path) -> str:
    text = path.read_text(encoding="utf-8", errors="replace")
    return COMMENT_OR_STRING.sub(" ", text)


def add_free_function_aliases(text: str) -> tuple[str, int]:
    """Alias annotated free/namespace functions and static OAM methods.

    Decompiled callers often spell the CodeWarrior Itanium name with
    ``extern \"C\"`` while the recovered definition is a normal C++ free
    function. MSVC gives that definition a different decorated name. A linker
    alternate-name directive placed inside the function can use
    ``__FUNCDNAME__`` for the exact MSVC spelling and keep one implementation.
    Non-static member definitions are skipped: their MSVC ``thiscall`` ABI
    needs a typed forwarding thunk instead of a raw alias. Known SDK namespaces
    and OAM's measured all-static utility methods can safely use the raw alias.
    """
    masked = COMMENT_OR_STRING.sub(
        lambda match: re.sub(r"[^\n]", " ", match.group(0)), text)

    def function_name(symbol: str) -> str | None:
        if symbol.startswith("func_"):
            return symbol
        body = symbol[3:] if symbol.startswith("_ZN") else symbol[2:]
        parts = []
        while body:
            match = re.match(r"(\d+)", body)
            if not match:
                break
            size = int(match.group(1))
            start = match.end()
            parts.append(body[start:start + size])
            body = body[start + size:]
        return parts[-1] if parts else None

    def definition_brace(annotation, name):
        if not name:
            return None
        pattern = re.compile(r"\b" + re.escape(name) + r"\s*\(")
        next_annotation = SYMBOL_ANNOTATION.search(text, annotation.end())
        section_end = next_annotation.start() if next_annotation else len(masked)
        for occurrence in pattern.finditer(masked, annotation.end(), section_end):
            opening = masked.find("(", occurrence.start(), occurrence.end())
            depth = 0
            closing = None
            for index in range(opening, len(masked)):
                if masked[index] == "(":
                    depth += 1
                elif masked[index] == ")":
                    depth -= 1
                    if depth == 0:
                        closing = index
                        break
            if closing is None:
                continue
            # A call inside an if condition is not a definition. Searching for
            # any later brace could attach its alias to the caller instead.
            body = re.match(r"\s*(?:const\s*)?\{", masked[closing + 1:section_end])
            if not body:
                continue
            brace = closing + 1 + body.end() - 1
            prior_delimiters = [masked.rfind(";", 0, occurrence.start()),
                                masked.rfind("{", 0, occurrence.start()),
                                masked.rfind("}", 0, occurrence.start())]
            prefix = masked[max(prior_delimiters) + 1:occurrence.start()]
            qualified_oam = re.search(
                r"\bOAM::\s*" + re.escape(name) + r"\s*$", prefix)
            qualified_scope = re.search(r"([A-Za-z_]\w*)::\s*$", prefix)
            # A closed SDK namespace plus a later extern-C block can make
            # aggregate brace counts appear balanced. Explicit class members
            # still require a thiscall bridge; never infer them as free code.
            sdk_scopes = {"G2", "G2S", "G2x", "GX", "GXS", "Sound", "CP15", "Event", "IRQ"}
            if qualified_scope and not qualified_oam and qualified_scope.group(1) not in sdk_scopes:
                return None
            namespace_alias = name.startswith("func_") and not re.search(
                r"[A-Za-z_][A-Za-z0-9_]*::\s*$", prefix)
            for namespace in ("G2", "G2S", "G2x", "GX", "GXS", "Sound", "CP15", "Event", "IRQ"):
                for scope in re.finditer(
                        r"\bnamespace\s+" + namespace + r"\s*\{", masked[:occurrence.start()]):
                    between = masked[scope.end():occurrence.start()]
                    if between.count("{") == between.count("}"):
                        namespace_alias = True
                        break
                if namespace_alias:
                    break
            if not (qualified_oam or namespace_alias):
                continue
            return brace
        return None

    insertions: dict[int, list[str]] = {}
    for annotation in SYMBOL_ANNOTATION.finditer(text):
        symbol = annotation.group(1)
        brace = definition_brace(annotation, function_name(symbol))
        if brace is None:
            continue
        coff_symbol = "_" + symbol
        insertions.setdefault(brace + 1, []).append(
            '#pragma comment(linker, "/alternatename:' + coff_symbol +
            '=" __FUNCDNAME__)')
    if not insertions:
        return text, 0
    out = text
    for position in sorted(insertions, reverse=True):
        directives = "\n" + "\n".join(insertions[position]) + "\n"
        out = out[:position] + directives + out[position:]
    return out, sum(len(items) for items in insertions.values())


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--decomp", type=pathlib.Path,
                        default=pathlib.Path(__file__).resolve().parents[2])
    parser.add_argument("--json", dest="json_out", type=pathlib.Path,
                        help="write full source/symbol audit JSON")
    parser.add_argument("--cmake", dest="cmake_out", type=pathlib.Path,
                        help="write a CMake source list")
    parser.add_argument("--generated-dir", type=pathlib.Path,
                        help="emit host-transformed sources beneath this directory")
    parser.add_argument("--host-overrides", nargs="*", default=[],
                        help="function symbols implemented by the PC HAL; their ROM TUs are omitted")
    parser.add_argument("--link-log", type=pathlib.Path,
                        help="use unresolved function symbols to discover omitted C++ method TUs")
    parser.add_argument("roots", nargs="*", default=list(DEFAULT_ROOTS))
    args = parser.parse_args()
    if args.cmake_out is not None and args.generated_dir is None:
        parser.error("--cmake requires --generated-dir so MMIO can be rewritten")
    root = args.decomp.resolve()
    sys.path.insert(0, str(root / "tools"))
    import srcpath  # pylint: disable=import-outside-toplevel
    srcpath.set_root(root)

    function_names: set[str] = set()
    for symbol_file in (root / "config").rglob("symbols.txt"):
        for line in symbol_file.read_text(encoding="utf-8", errors="replace").splitlines():
            match = SYMBOL_ROW.match(line)
            if match:
                function_names.add(match.group(1))

    # Index free Itanium functions by their unqualified function name. MSVC
    # link errors expose these as `?Name@@...`, which cannot be passed to
    # srcpath directly. This lets the iterative closure pull the recovered
    # implementation TU instead of silently omitting global helpers such as
    # the level object-overlay dispatcher.
    free_function_sources: dict[str, set[pathlib.Path]] = {}
    for symbol in function_names:
        if not symbol.startswith("_Z") or symbol.startswith("_ZN"):
            continue
        name_match = re.match(r"^_Z(\d+)(.*)$", symbol)
        if not name_match:
            continue
        name_length = int(name_match.group(1))
        name = name_match.group(2)[:name_length]
        if len(name) != name_length:
            continue
        source = srcpath.path_for(symbol)
        if source is not None:
            free_function_sources.setdefault(name, set()).add(source)

    root_paths = {name: srcpath.path_for(name) for name in args.roots}
    missing_roots = [name for name, path in root_paths.items() if path is None]
    if missing_roots:
        sys.exit("root symbol has no source: " + ", ".join(missing_roots))

    override_paths = {srcpath.path_for(name) for name in args.host_overrides}
    missing_overrides = [name for name in args.host_overrides
                         if srcpath.path_for(name) is None]
    if missing_overrides:
        sys.exit("host override symbol has no source: " + ", ".join(missing_overrides))
    override_paths.discard(None)

    link_seed_paths: set[pathlib.Path] = set()
    for name in ('daKrb_c_classInit_KURIBO', 'daKrb_c_classInit_KURIBO_S', 'daKrb_c_classInit_KURIBO_L', 'daYegg_c_classInit', 'daObjMarioCap_c_classInit'):
        source = srcpath.path_for(name)
        if source is None: sys.exit('Goomba factory has no source: ' + name)
        link_seed_paths.add(source)
    # Compile the adapted Smart Ball scene before enabling its actor profile.
    # Its child constructors require the native vtables emitted by this TU.
    smartball = srcpath.path_for('dScMgSmartball_c_classInit')
    if smartball is None:
        sys.exit('Smart Ball factory has no source')
    link_seed_paths.add(smartball)
    # Camera startup descriptors contain indirect workers, invisible to the
    # normal source-reference walk. Resolve them from the local ROM metadata.
    sys.path.insert(0, str(root / "port/tools"))
    import camera_host
    import minigame_data
    import link_data
    # Message inline control codes reach these workers only through ROM data.
    for name in link_data.message_text_callbacks(root):
        source = srcpath.path_for(name)
        if source is None: sys.exit('message formatter has no source: ' + name)
        link_seed_paths.add(source)
    for name in minigame_data.function_targets(root):
        source = srcpath.path_for(name)
        if source is None: sys.exit('minigame resource callback has no source: ' + name)
        link_seed_paths.add(source)
    for slots in camera_host.bindings(root).values():
        for name in slots.values():
            source = srcpath.path_for(name)
            if source is None:
                sys.exit("camera callback has no source: " + name)
            link_seed_paths.add(source)
    # This shared fader TU contains the real wipe destructor and fade virtual.
    # Seed it explicitly: the ROM roots reach only the class's host constructor
    # bridge, so those virtual methods are otherwise invisible to source scans.
    fader_source = root / "src/engine/fader/dFader_c.cpp"
    if fader_source.is_file():
        link_seed_paths.add(fader_source.resolve())
    if args.link_log is not None and args.link_log.is_file():
        source_index = sorted((root / "src").rglob("*.cpp"))
        method_index = {}
        for source in source_index:
            content = source.read_text(encoding="utf-8", errors="replace")
            for definition in QUALIFIED_DEFINITION.finditer(content):
                method_index.setdefault(definition.group(1), set()).add(source)

        def method_sources(linker_name: str):
            # MSVC method names are not listed in the decomp's Itanium symbol
            # closure. Recover their source TUs from the unresolved name.
            method = None
            owner = None
            if linker_name.startswith("??0") or linker_name.startswith("??1"):
                ctor = linker_name.startswith("??0")
                body = linker_name[3:].split("@@", 1)[0]
                pieces = [piece for piece in body.split("@") if piece]
                if pieces:
                    owner = "::".join(reversed(pieces))
                    method = pieces[0] if ctor else "~" + pieces[0]
            else:
                match = re.match(r"\?([^@]+)@(.+?)@@", linker_name)
                if match:
                    method, owner_raw = match.groups()
                    owner = "::".join(reversed([x for x in owner_raw.split("@") if x]))
            if not method or not owner:
                return []
            needle = owner + "::" + method
            # Calls to a missing member are common throughout actor code.
            # Seed only TUs indexed with a line-start qualified definition.
            matches = method_index.get(needle, ())
            if not matches and "::" in owner:
                # Namespaces are omitted from member definitions written
                # inside a namespace block, e.g. `namespace Particle {
                # SysTracker::~SysTracker()`. The exact MSVC owner is still
                # known from the unresolved symbol; use the leaf definition
                # only when its source also declares the matching namespace.
                leaf = owner.rsplit("::", 1)[-1] + "::" + method
                namespace = owner.rsplit("::", 1)[0]
                candidates = method_index.get(leaf, ())
                namespace_pattern = re.compile(
                    r"\bnamespace\s+" + re.escape(namespace) + r"\s*\{")
                matches = [source for source in candidates
                           if namespace_pattern.search(source.read_text(
                               encoding="utf-8", errors="replace"))]
            return sorted(matches)

        seen_linker_names = set()
        for line in args.link_log.read_text(encoding="utf-8", errors="replace").splitlines():
            if "unresolved external symbol" not in line:
                continue
            match = re.search(r"unresolved external symbol (.+?)(?: referenced in function|$)", line)
            if not match:
                continue
            raw = match.group(1).strip()
            decorated = re.search(r"\((\?[^()]*)\)$", raw)
            linker_name = decorated.group(1) if decorated else raw
            if linker_name in seen_linker_names:
                continue
            seen_linker_names.add(linker_name)
            # These are data symbols, so match only at the linker-name start
            # (or after its C++/COFF prefix). An unanchored `gFoo` alternative
            # accidentally filtered class methods containing `g` + uppercase,
            # e.g. dBgCh constructors and destructors.
            if re.search(r"(?:^|[?_])(?:data_(?:ov\d+_)?[0-9a-fA-F]{8}|g[A-Z][A-Za-z0-9_]*)", linker_name):
                continue
            if linker_name.startswith("__ZN"):
                # The first underscore is COFF's cdecl decoration; the second
                # begins the Itanium symbol spelling used by srcpath.
                decomp_name = linker_name[1:]
                candidate = srcpath.path_for(decomp_name)
                if candidate is not None:
                    link_seed_paths.add(candidate)
            elif linker_name.startswith("__Z"):
                # COFF adds one leading underscore to the decomp's raw `_Z...`
                # free-function spelling, just as it does for `_ZN...`.
                candidate = srcpath.path_for(linker_name[1:])
                if candidate is not None:
                    link_seed_paths.add(candidate)
            elif linker_name.startswith("_") and not linker_name.startswith("__"):
                candidate = srcpath.path_for(linker_name[1:])
                if candidate is not None:
                    link_seed_paths.add(candidate)
            elif linker_name.startswith("?"):
                if linker_name.startswith("?_Z"):
                    # MSVC decorates the recovered `_Z...` free-function
                    # identifier with a leading question mark. Preserve the
                    # exact call spelling via a generated alternate name, but
                    # use the undecorated `_Z...` source filename as its seed.
                    candidate = srcpath.path_for(linker_name[1:])
                    if candidate is not None:
                        link_seed_paths.add(candidate)
                    continue

                free_match = re.match(r"^\?([^@]+)@@", linker_name)
                if free_match:
                    link_seed_paths.update(
                        free_function_sources.get(free_match.group(1), ()))
                    if free_match.group(1) in free_function_sources:
                        continue

                link_seed_paths.update(method_sources(linker_name))


    pending = list(root_paths.values()) + list(link_seed_paths)
    visited: set[pathlib.Path] = set()
    unresolved: set[str] = set()
    while pending:
        path = pending.pop()
        if path in visited:
            continue
        if path in override_paths:
            continue
        visited.add(path)
        identifiers = set(IDENTIFIER.findall(source_text(path)))
        for name in identifiers & function_names:
            dependency = srcpath.path_for(name)
            if dependency is None:
                unresolved.add(name)
            elif dependency not in visited:
                pending.append(dependency)

    import dsmt_host
    dsmt_veneers=dsmt_host.tail_veneers(root)
    excluded_host_tus = set()

    source_files = []
    asm_files = []
    generated_files = []
    for path in sorted(visited, key=lambda item: item.as_posix().lower()):
        rel = path.relative_to(root).as_posix()
        if rel in excluded_host_tus:
            continue
        if ASM.search(path.read_text(encoding="utf-8", errors="replace")):
            asm_files.append(rel)
        else:
            text = path.read_text(encoding="utf-8", errors="replace")
            cpp_marker = text.startswith("//cpp")
            markerless = re.sub(r"\A//cpp[^\n]*\n", "", text)
            if args.generated_dir is not None:
                sys.path.insert(0, str(root / "port/tools"))
                import hostgen  # pylint: disable=import-outside-toplevel
                transformed, rewrites = hostgen.transform(markerless)
                if path.name == 'CollectStar.c':
                    # Observe the original credit operation without changing
                    # its supplied implementation or save-state behavior.
                    entry = 'void CollectStar(int a, int b){'
                    credited = '  data_0209f224 = b;'
                    assert transformed.count(entry) == transformed.count(credited) == 1
                    transformed = ('extern unsigned char NumStars(void);\n'
                                   'extern void pc_achievement_star_credit(unsigned, unsigned);\n' +
                                   transformed.replace(entry, entry + '\n  const unsigned before = NumStars();')
                                   .replace(credited, credited + '\n  pc_achievement_star_credit(before, NumStars());'))
                    rewrites += 1
                # These math helpers write through local pointers that the
                # MMIO pass cannot see. Submit the complete 64-bit operand so
                # the host square-root unit runs after both halves are set.
                if path.name == 'func_020531a4.c':
                    operand = '    div[0] = 0;\n    div[1] = a;'
                    assert transformed.count(operand) == 1
                    transformed = transformed.replace('    volatile int *div = (volatile int *)0x40002b8;\n', '')
                    transformed = transformed.replace(operand, '    NTR_MMIO(uint64_t, 0x040002b8) = (uint64_t)(uint32_t)a << 32;')
                    rewrites+=1
                if path.name == 'func_02053008.c':
                    transformed = re.sub(r'^    volatile unsigned (?:short|int) \*r2b(?:0|8) = .*;\n', '', transformed, flags=re.M)
                    transformed, count = re.subn(r'        \*r2b0 = 1;\n        r2b8\[0\] = 0;\n        r2b8\[1\] = (n|0);',
                        r'        NTR_MMIO(uint16_t, 0x040002b0) = 1;\n        NTR_MMIO(uint64_t, 0x040002b8) = (uint64_t)(uint32_t)\1 << 32;',
                        transformed)
                    assert count == 2
                    rewrites+=1
                if path.name in ('daRNk_c.cpp', 'daRFlag_c.cpp'):
                    import koopa_host
                    transformed=koopa_host.transform(transformed,path.name)
                    rewrites+=1
                if path.name == 'daObjC1Peach_c.cpp':
                    import castle_peach_host
                    transformed = castle_peach_host.transform(transformed)
                    rewrites += 1
                if path.name == 'd_a_obj_c1_trap.cpp':
                    import castle_trap_host
                    transformed = castle_trap_host.transform(transformed)
                    rewrites += 1
                if path.name == 'daBakubaku_c.cpp':
                    import bubba_host
                    transformed = bubba_host.transform(transformed)
                    rewrites += 1
                if path.name == 'd_a_obj_kinoko_tag.cpp':
                    import kinoko_tag_host
                    transformed = kinoko_tag_host.transform(transformed)
                    rewrites += 1
                if path.name == 'd_a_nknk.cpp':
                    import nknk_host
                    transformed=nknk_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daPukupuku_c.cpp':
                    import pukupuku_host
                    transformed=pukupuku_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daShark_c.cpp':
                    import shark_host
                    transformed=shark_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daWater_Hakidasi_c.cpp':
                    import water_spout_host
                    transformed=water_spout_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daWater_Tatumaki_c.cpp':
                    import whirlpool_host
                    transformed=whirlpool_host.transform(transformed)
                    rewrites+=1
                if path.name in ('_ZN8Particle7Manager9AddSystemEiR7Vector3.cpp',
                                 '_ZN8Particle10SysTracker6UpdateEv.cpp','func_0204a5c8.c','func_0204c304.c',
                                 '_ZN10dScStage_c13InitResourcesEv.cpp','_ZN10dScStage_c14GraphCallback1Ev.cpp'):
                    import particle_host
                    transformed=particle_host.transform(transformed,path.name)
                    cpp_marker=True
                    rewrites+=1
                if path.name in ('d_a_obj_km1_kuruma.cpp','d_a_obj_km1_kurumajiku.cpp','d_a_obj_km3_kuruma.cpp','d_a_obj_km3_kurumajiku.cpp','daObjKurumajiku_c.cpp','daObjKuruma_c.cpp','func_ov002_020b6c54.c'):
                    import dark_world_wheel_host
                    transformed=dark_world_wheel_host.transform(root,transformed,path.name)
                    cpp_marker=True
                    rewrites+=1
                if path.name in ('d_a_obj_km1_ukishima.cpp','daObjSeesaw_c.cpp','daObjRotateUpdownLift_c.cpp',
                                 'd_a_obj_b_swdoor.cpp','daObjSwdoor_c.cpp'):
                    import battlefield_platform_host
                    transformed=battlefield_platform_host.transform(transformed,path.name)
                    rewrites+=1
                if path.name=='d_a_obj_wl_polelift.cpp':
                    import polelift_host
                    transformed=polelift_host.transform(transformed)
                    rewrites+=1
                if path.name=='daObjDlPyramid_c.cpp':
                    import pyramid_host
                    transformed=pyramid_host.transform(transformed)
                if path.name=='daJango_c.cpp':
                    import klepto_host
                    transformed=klepto_host.transform(root,transformed)
                if path.name=='daOnms_c.cpp':
                    import onimasu_host
                    transformed=onimasu_host.transform(root,transformed)
                if path.name=='daChoropu_c.cpp':
                    import monty_mole_host
                    transformed=monty_mole_host.transform(root,transformed)
                    rewrites+=1
                if path.name=='daObjKanban_c.cpp':
                    import kanban_host
                    transformed=kanban_host.transform(root,transformed)
                    rewrites+=1
                if path.name=='daTor_c.cpp':
                    import tornado_host
                    transformed=tornado_host.transform(root,transformed)
                if path.name=='func_02016aac.c':
                    import tornado_host
                    transformed=tornado_host.transform_veneer(root,transformed)
                    rewrites+=1
                if path.name=='daSanbo_c.cpp':
                    import pokey_host
                    transformed=pokey_host.transform(root,transformed)
                if path.name=='Eyerok.cpp':
                    import eyerok_host
                    transformed=eyerok_host.transform(root,transformed)

                if path.name=='daDpLift_c.cpp':
                    import pyramid_host
                    transformed=pyramid_host.transform_lift(transformed)

                if path.name=='daObjWlKoopaShutter_c.cpp':
                    import docks_shutter_host
                    transformed=docks_shutter_host.transform(transformed)
                    rewrites+=1
                if path.name=='d_a_warpkun.cpp':
                    import warp_host
                    transformed=warp_host.transform(transformed)
                    rewrites+=1
                if path.name in ('d_a_obj_c0_switch.cpp','d_a_obj_c0_water.cpp'):
                    import basement_host
                    transformed=basement_host.transform(transformed,path.name=='d_a_obj_c0_water.cpp')
                    rewrites+=1
                if path.name == 'daObjBlockL_c.cpp':
                    import block_host
                    transformed=block_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daObjBlockS_c.cpp':
                    import crate_host
                    transformed=crate_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daBttBk_c.cpp':
                    import batta_block_host
                    transformed=batta_block_host.transform(transformed)
                    rewrites+=1
                if path.name == 'da1up_c.cpp':
                    import oneup_host
                    transformed=oneup_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daObj1UpLogo_c.cpp':
                    import oneup_host
                    transformed=oneup_host.transform_logo(transformed)
                    rewrites+=1
                if path.name == 'daObjTatefuda_c.cpp':
                    import signpost_host
                    transformed=signpost_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daObjHatenaBlock_c.cpp':
                    import item_block_host
                    transformed=item_block_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daYurei_Mucho_c.cpp':
                    import snufit_host
                    transformed=snufit_host.transform(transformed)
                    rewrites+=1
                if path.name == 'd_a_propeller_heyho.cpp':
                    import propeller_heyho_host
                    transformed=propeller_heyho_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daPropeller_Heyho_Fire_c.cpp':
                    import propeller_heyho_fire_host
                    transformed=propeller_heyho_fire_host.transform(transformed)
                    rewrites+=1
                if path.name == 'd_a_shl.cpp':
                    import shell_host
                    transformed=shell_host.transform(root, transformed)
                    rewrites+=1
                if path.name == 'dBgActor_c.cpp':
                    import item_block_host
                    transformed=item_block_host.trace_ceiling(transformed)
                    rewrites+=1
                if path.name == 'd_s_mg_roulette.cpp':
                    import roulette_host
                    transformed=roulette_host.factory(transformed)
                    rewrites+=1
                if path.name == 'unit020bfec0.cpp':
                    import roulette_host
                    transformed=roulette_host.frame_helpers(transformed)
                if path.name == 'dScMgRoulette_c.cpp':
                    import roulette_host
                    transformed=roulette_host.transform(transformed)
                    rewrites+=1
                if path.name == 'd_s_mg_slot1.cpp':
                    import slot_host
                    transformed=slot_host.factory(transformed)
                    rewrites+=1
                if path.name == 'dScMgSnowball_c.cpp':
                    import snowball_host
                    transformed=snowball_host.transform(transformed)
                if path.name == 'dScMgSound_c.cpp':
                    import mg_sound_host
                    transformed=mg_sound_host.transform(transformed)
                    rewrites+=1
                if path.name == 'dMg3DEspAnimSet_c.cpp':
                    import esp_host
                    transformed=esp_host.transform(transformed)
                    rewrites+=1
                if path.name == 'dScMgSlots.cpp':
                    import slot_host
                    transformed=slot_host.shared(transformed)
                    rewrites+=1
                if path.name == 'd_s_mg_flower.cpp':
                    import flower_minigame_host
                    transformed=flower_minigame_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daObjPowerUpItem_c.cpp':
                    import power_flower_host
                    transformed=power_flower_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daFeather_c.cpp':
                    import feather_host
                    transformed=feather_host.transform(transformed)
                    original='extern SharedFilePtr data_ov002_0210da58;'
                    assert transformed.count(original)==1
                    transformed=transformed.replace(original,'extern "C" SharedFilePtr data_ov002_0210da58;')
                    transformed='#include <cstddef>\n'+transformed+'''
static_assert(sizeof(daFeather_c)==0x388,"native Feather layout");
static_assert(offsetof(daFeather_c,mModel)==0xd4,"native Feather model");
'''
                    rewrites+=1
                if path.name == 'd_a_obj_hatena_switch.cpp':
                    import hatena_switch_host
                    transformed=hatena_switch_host.transform(transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_c1_hikari.cpp':
                    import light_beam_host
                    transformed=light_beam_host.transform(transformed)
                    rewrites+=1
                if path.name == 'd_a_set_se.cpp':
                    import ambient_sound_host
                    transformed=ambient_sound_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daObjHeart_c.cpp':
                    import healing_heart_host
                    transformed=healing_heart_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daObjYajirusi_c.cpp':
                    import arrow_sign_host
                    transformed=arrow_sign_host.transform(root,transformed)
                    rewrites+=1
                if path.name in ('daObjFallBlock_c.cpp', 'd_a_obj_th_fall_block.cpp'):
                    import fall_block_host
                    transformed=fall_block_host.transform(root,transformed,path.name=='d_a_obj_th_fall_block.cpp')
                    rewrites+=1
                if path.name == 'd_a_e_switch.cpp':
                    transformed = '#include <cstdio>\n#include <cstdlib>\n' + transformed
                    transformed = transformed.replace('        if (mHoldTimer == 0) {', '''        if (mHoldTimer == 0) {
            if (std::getenv("SM64DS_PC_TEST_CLOCK_CONTACT"))
                std::fprintf(stderr,"[native enemy trigger reset] uid=%u event=%u\\n",uniqueID,unsigned(mEventID));''', 1)
                    transformed = transformed.replace('    if (mdCcAc_c.otherOwner != 0) {', '''    if (mdCcAc_c.otherOwner != 0) {
        if (std::getenv("SM64DS_PC_TEST_CLOCK_CONTACT"))
            std::fprintf(stderr,"[native enemy trigger] uid=%u other=%u event=%u reusable=%u timer=%u\\n",
                uniqueID,mdCcAc_c.otherOwner,unsigned(mEventID),unsigned(mIsReusable),unsigned(mHoldTimer));''', 1)
                    transformed = transformed.replace('        if (actor != 0)\n            func_ov102_0214ad14(actor);', '''        if (std::getenv("SM64DS_PC_TEST_CLOCK_CONTACT"))
            std::fprintf(stderr,"[native enemy spawn] source=%u event=%u actor=%u uid=%u\\n",
                uniqueID,unsigned(mEventBit),actor ? unsigned(actor->actorID) : 0,actor ? actor->uniqueID : 0);
        if (actor != 0)
            func_ov102_0214ad14(actor);''', 1)
                    transformed += '''
static_assert(sizeof(daESwitch_c)==0x110,"native enemy switch allocation");
static_assert(sizeof(daECreate_c)==0xe0,"native enemy spawner allocation");
static_assert(offsetof(daESwitch_c, mdCcAc_c)==0xd4,"native enemy switch collider");
static_assert(offsetof(daECreate_c, mActorToSpawn)==0xd4,"native enemy spawner target");
'''
                    rewrites+=1
                if path.name == 'd_a_obj_bk_fall_block.cpp':
                    import fall_block_host
                    transformed=fall_block_host.transform_fortress(root,transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_km2_fall_block.cpp':
                    import fall_block_host
                    transformed=fall_block_host.transform_firesea(root,transformed)
                    rewrites+=1
                if path.name == 'daObjFl_Block_c.cpp':
                    import fl_block_host
                    transformed=fl_block_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'daObjFl_Fall_Block_c.cpp':
                    import fall_block_host
                    transformed=fall_block_host.transform_lava(root,transformed)
                    rewrites+=1
                if path.name == 'd_a_trs_trap.cpp':
                    import merry_go_round_host
                    transformed=merry_go_round_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'daBook_c.cpp':
                    import book_host
                    transformed=book_host.transform(root,transformed)
                    rewrites+=1
                if path.name in ('daEykn_c.cpp','d_a_ey_bm.cpp'):
                    import mri_host
                    transformed=mri_host.transform(root,transformed,path.name=='d_a_ey_bm.cpp')
                    rewrites+=1
                if path.name == 'daObjCasket_c.cpp':
                    import casket_host
                    transformed=casket_host.transform(root,transformed)
                    rewrites+=1
                if path.name in ('d_a_obj_rc_carpet.cpp','dPathLiftActor_c.cpp','daObjPathLift_c.cpp'):
                    import carpet_host
                    transformed=carpet_host.transform(root,transformed,path.name)
                    rewrites+=1
                if path.name == 'daObjRc_Tikuwa_c.cpp':
                    import rainbow_donut_host
                    transformed=rainbow_donut_host.transform(transformed)
                    rewrites += 1
                if path.name in ('d_a_obj_rc_dorifu.cpp', 'd_a_obj_rc_guruguru.cpp'):
                    import rainbow_remaining_host
                    transformed=rainbow_remaining_host.transform(root,transformed,path.name)
                    rewrites+=1
                if path.name == 'd_a_obj_rc_buranko.cpp':
                    import rainbow_swing_host
                    transformed=rainbow_swing_host.transform(transformed)
                    rewrites += 1
                if path.name in ('d_a_obj_rc_kaitendai.cpp','d_a_obj_wc_obj07.cpp','d_a_obj_km3_kaitendai.cpp','d_a_obj_bk_ukisima.cpp','daObjKaitendai_c.cpp','daObjFl_Koma_D_c.cpp'):
                    import rainbow_disc_host
                    transformed=rainbow_disc_host.transform(root,transformed,path.name)
                    rewrites+=1
                if path.name == 'daObjCvNewsLift_c.cpp':
                    import news_lift_host
                    transformed=news_lift_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'daObjFl_KomaU_c.cpp':
                    import lava_firebar_host
                    transformed=lava_firebar_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'daIbl_c.cpp':
                    import ironball_host
                    transformed=ironball_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'daKpaFire_c.cpp':
                    import bowser_host
                    transformed=bowser_host.transform_fire(root,transformed)
                    rewrites+=1
                if path.name == 'daObjKey_c.cpp':
                    import bowser_host
                    transformed=bowser_host.transform_key(root,transformed)
                    rewrites+=1
                if path.name == 'daKirai_c.cpp':
                    import bowser_host
                    transformed=bowser_host.transform_mine(root,transformed)
                    rewrites+=1
                if path.name == 'daKpa_c.cpp':
                    import bowser_host
                    transformed=bowser_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'daKpa2Bg_c.cpp':
                    import bowser_host
                    transformed=bowser_host.transform_firesea_arena(root,transformed)
                    rewrites+=1
                if path.name == 'daKpa3Bg_c.cpp':
                    import bowser_host
                    transformed=bowser_host.transform_sky_arena(root,transformed)
                    rewrites+=1
                if path.name == 'daOwl_c.cpp':
                    import owl_host
                    transformed=owl_host.transform(root,transformed)
                    rewrites+=1
                if path.name in ('d_a_obj_wc_mizu.cpp', 'd_a_obj_wc_obj03.cpp'):
                    import simple_lift_host
                    transformed=simple_lift_host.transform_wdw_water(transformed,path.name)
                    rewrites+=1
                if path.name == 'd_a_obj_ki_ita.cpp':
                    import ki_ita_host
                    transformed=ki_ita_host.transform(transformed)
                    rewrites+=1
                if path.name in ('d_a_obj_wc_obj01.cpp', 'd_a_obj_wc_obj06.cpp', 'daObjFloatBoard_c.cpp'):
                    import simple_lift_host
                    transformed=simple_lift_host.transform_wdw_float_board(transformed,path.name)
                    rewrites+=1
                if path.name == 'd_a_obj_wc_obj04.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_wdw_switch_plank(root,transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_wc_obj05.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_wdw_cage_lift(root,transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_wc_obj02.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_wdw_arrow_lift(root,transformed)
                    rewrites+=1
                if path.name == 'daObjSimpleLift_c.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'daGrock_c.cpp':
                    import grock_host
                    transformed = grock_host.transform(root, transformed)
                    rewrites += 1
                if path.name == 'daDossy_c.cpp':
                    import dorrie_host
                    transformed = dorrie_host.transform(root, transformed)
                    rewrites += 1
                if path.name == 'd_a_obj_bk_rotebar.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_fortress_rotating_bar(root,transformed)
                    rewrites+=1
                if path.name == 'daObjBk_Lift_c.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_fortress_tower_step(root,transformed)
                    rewrites+=1
                if path.name == 'daObjSm_Lift_c.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_ski_lift(root,transformed)
                    rewrites+=1
                if path.name == 'd_a_linelift2.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_path_lift(root,transformed)
                    rewrites+=1
                if path.name in ('d_a_kuri_king_kuriking.cpp', 'd_a_kuri_king_kuriking_vanish.cpp'):
                    import goomboss_host
                    transformed = goomboss_host.transform_factory(transformed)
                    rewrites += 1
                if path.name == 'daKuriKing_c.cpp':
                    import goomboss_host
                    transformed = goomboss_host.transform_actor(transformed)
                    rewrites += 1
                if path.name == 'd_a_obj_emm_log.cpp':
                    import emm_log_host
                    transformed=emm_log_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'daObjEmmYuka_c.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_emm_yuka(transformed)
                    rewrites+=1
                if path.name in ('d_a_obj_fl_ukiyuka_fl_ukiyuka.c', 'd_a_obj_fl_ukiyuka_fl_ukiyuka_l.c'):
                    import simple_lift_host
                    transformed=simple_lift_host.transform_lava_float_factory(transformed)
                    cpp_marker=True
                    rewrites+=1
                if path.name == 'daObjFl_Ukiyuka_c.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_lava_float(root,transformed)
                    rewrites+=1
                if path.name == 'daObjFl_Ring_c.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_lava_ring(root,transformed)
                    rewrites+=1
                if path.name == 'daObjFl_Amilift_c.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_lava_mesh_lift(root,transformed)
                    rewrites+=1
                if path.name == 'daObjEwmIceBlock_c.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_moving_ice(root,transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_ice_block.cpp':
                    import simple_lift_host
                    transformed = simple_lift_host.transform_ice_block(transformed)
                    rewrites += 1
                if path.name in ('d_a_obj_ewb_ice_ewb_ice_a.c', 'd_a_obj_ewb_ice_ewb_ice_b.c',
                                 'd_a_obj_ewb_ice_ewb_ice_c.c'):
                    import chief_chilly_host
                    transformed = chief_chilly_host.transform_ice_factory(transformed)
                    cpp_marker = True
                    rewrites += 1
                if path.name == 'daObjEwbIce_c.cpp':
                    import chief_chilly_host
                    transformed = chief_chilly_host.transform_ice(root, transformed)
                    rewrites += 1
                if path.name == 'daKing_Donketu_c.cpp':
                    import chief_chilly_host
                    transformed = chief_chilly_host.transform_boss(root, transformed)
                    rewrites += 1
                if path.name in ('d_a_obj_fl_maruta.cpp', 'd_a_obj_maruta.cpp', 'daObjHmMaruta_c.cpp'):
                    import lava_volcano_host
                    transformed=lava_volcano_host.transform(root,transformed,path.name)
                    rewrites+=1
                if path.name == 'd_a_obj_hm_bskt.cpp':
                    import lava_volcano_host
                    transformed=lava_volcano_host.transform_mountain_cage(root,transformed)
                    rewrites+=1
                if path.name == 'daMky_c.cpp':
                    import ukiki_host
                    transformed=ukiki_host.transform(transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_fm_battan.cpp':
                    import lava_volcano_host
                    transformed=lava_volcano_host.transform_battan(root,transformed)
                    rewrites+=1
                if path.name == 'daObjLava_c.cpp':
                    import lava_volcano_host
                    transformed=lava_volcano_host.transform_lava_emitter(transformed)
                    rewrites+=1
                if path.name == 'daBbl_c.cpp':
                    import lava_volcano_host
                    transformed=lava_volcano_host.transform_lava_bubble(root,transformed)
                    rewrites+=1
                if path.name == 'daObjFlamethrower_c.cpp':
                    import lava_volcano_host
                    transformed=lava_volcano_host.transform_flamethrower(root,transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_fl_gura.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_lava_gura(root,transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_km2_gura.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_firesea_gura(root,transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_km2_ami_bou.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_firesea_net_pole(root,transformed)
                    rewrites+=1
                if path.name == 'dBgW_KcMbgSclY.cpp':
                    # Use the native members underlying the ROM's interior symbols.
                    transformed = transformed.replace('&data_020a0d60', '&data_020a0d0c.lineEnd')
                    transformed = transformed.replace('= data_020a0d1c;', '= static_cast<dBgPi &>(data_020a0d0c);')

                if path.name == 'daObjKm2_Nobiru_c.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_firesea_stretch_lift(root,transformed)

                if path.name == 'd_a_obj_km2_agaru.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_firesea_rising_lift(root,transformed)
                    rewrites+=1
                if path.name == 'daBrq_c.cpp':
                    import amp_host
                    transformed=amp_host.transform(root,transformed)
                    rewrites+=1
                if path.name in ('d_a_krpa.cpp', 'd_a_kp_fr.cpp'):
                    import flame_chomp_host
                    transformed=flame_chomp_host.transform(root,transformed,path.name == 'd_a_kp_fr.cpp')
                    rewrites+=1
                if path.name == 'd_a_holhei.cpp':
                    import chuckya_host
                    transformed=chuckya_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'd_a_btn.cpp':
                    import whomp_host
                    transformed=whomp_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'daObjBk_Kabe_c.cpp':
                    import whomp_host
                    transformed=whomp_host.transform_cannon_walls(root, transformed)
                    rewrites+=1
                if path.name == 'daSlide_Box_c.cpp':
                    import slide_box_host
                    transformed=slide_box_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'daObjDpBrock_c.cpp':
                    import pyramid_step_host
                    transformed=pyramid_step_host.transform(transformed)
                    rewrites+=1
                if path.name in ('daObjBkKillerdai_c.cpp', 'd_a_klr.cpp'):
                    import bullet_bill_host
                    transformed=bullet_bill_host.transform(transformed,path.name=='daObjBkKillerdai_c.cpp')
                    rewrites+=1
                if path.name == 'd_a_mc_flag.cpp':
                    import castle_flag_host
                    transformed=castle_flag_host.transform(transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_rc_hane.cpp':
                    import rainbow_wing_host
                    transformed=rainbow_wing_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daTgz_c.cpp':
                    import spiny_host
                    transformed = spiny_host.transform(transformed)
                    rewrites += 1
                if path.name == 'd_a_jgm.cpp':
                    import jgm_host
                    transformed = jgm_host.transform(transformed)
                    rewrites += 1
                if path.name == 'daBasabasa_c.cpp':
                    import swoop_host
                    transformed=swoop_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daBtfly_c.cpp':
                    import butterfly_host
                    transformed=butterfly_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daGmch_c.cpp':
                    import moneybags_host
                    transformed=moneybags_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daHuwa_c.cpp':
                    import spindrift_host
                    transformed=spindrift_host.transform(transformed)
                    rewrites+=1
                if path.name == 'd_a_fish.cpp':
                    import fish_host
                    transformed=fish_host.transform(transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_wakame.cpp':
                    import wakame_host
                    transformed=wakame_host.transform(transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_kumo.cpp':
                    import kumo_host
                    transformed=kumo_host.transform(transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_kb1_billboard.cpp':
                    import kb1_billboard_host
                    transformed=kb1_billboard_host.transform(transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_hs_billboard.cpp':
                    import hs_billboard_host
                    transformed=hs_billboard_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daObjClock_c.cpp':
                    import clock_hands_host
                    transformed=clock_hands_host.transform(transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_td_futa.cpp':
                    import tiny_huge_host
                    transformed=tiny_huge_host.transform(transformed,'daObjTdFuta_c')
                    rewrites+=1
                if path.name == 'daObjTtFuta_c.cpp':
                    import tiny_huge_host
                    transformed=tiny_huge_host.transform(transformed,'daObjTtFuta_c')
                    rewrites+=1
                if path.name == 'd_a_obj_td_water.cpp':
                    import tiny_huge_host
                    transformed=tiny_huge_host.transform(transformed,'daObjTdWater_c')
                    rewrites+=1
                if path.name == 'daObjTtWater_c.cpp':
                    import tiny_huge_host
                    transformed=tiny_huge_host.transform(transformed,'daObjTtWater_c')
                    rewrites+=1
                if path.name == 'd_a_obj_cv_shutter.cpp':
                    import cv_shutter_host
                    transformed=cv_shutter_host.transform(transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_clock_huriko.cpp':
                    import clock_pendulum_host
                    transformed=clock_pendulum_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daObjCtMecha03_c.cpp':
                    import ct_mecha03_host
                    transformed=ct_mecha03_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daObjCtMecha05_c.cpp':
                    import ct_mecha05_host
                    transformed=ct_mecha05_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daMugenBGM_c.cpp':
                    import mugen_bgm_host
                    transformed=mugen_bgm_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daHanachan_c.cpp':
                    import hanachan_host
                    transformed=hanachan_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'daObjCtMecha04_c.cpp':
                    import ct_mecha04_host
                    transformed=ct_mecha04_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daObjCtMecha09_c.cpp':
                    import ct_mecha09_host
                    transformed=ct_mecha09_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daObjCtMecha10_c.cpp':
                    import ct_mecha10_host
                    transformed=ct_mecha10_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daObjCtMecha11_c.cpp':
                    import ct_mecha11_host
                    transformed=ct_mecha11_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daObjCtKaitendai_c.cpp':
                    import ct_kaitendai_host
                    transformed=ct_kaitendai_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daObjCtRotateBlock_c.cpp':
                    import ct_rotate_block_host
                    transformed=ct_rotate_block_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daMenbo_c.cpp':
                    import skeeter_host
                    transformed=skeeter_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'daPopoi_c.cpp':
                    import heave_ho_host
                    transformed=heave_ho_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'func_ov002_020db674.c':
                    import heave_ho_host
                    transformed=heave_ho_host.transform_throw(transformed)
                    cpp_marker=True
                    rewrites+=1
                if path.name == 'd_a_obj_km2_ukishima.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_firesea_ukishima(root,transformed)
                    rewrites+=1
                if path.name == 'daObjFl_UkiKi_c.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_lll_bobbing_platform(root,transformed)
                    rewrites+=1
                if path.name == 'daObjUkiyuka_c.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_ukiyuka(transformed)
                    rewrites+=1
                if path.name == 'daDonketu_c.cpp':
                    import bully_host
                    transformed=bully_host.transform_small(root,transformed)
                    rewrites+=1
                if path.name == 'daBDonketu_c.cpp':
                    import bully_host
                    transformed=bully_host.transform_big(root,transformed)
                    rewrites+=1
                if path.name == 'd_a_i_donketu.cpp':
                    import bully_host
                    transformed=bully_host.transform_chill(root,transformed)
                    rewrites+=1
                if path.name == 'daOts_c.cpp':
                    import bully_host
                    transformed=bully_host.transform_base(root,transformed)
                    rewrites+=1
                if path.name == 'daObjGuragura_c.cpp':
                    from battlefield_platform_host import observe
                    transformed=observe(transformed, 'daObjGuragura_c', 'tilt_x,tilt_z,settle_delay,target_x,target_z',
                                        ['mTilt[0]', 'mTilt[2]', 'int(mSettleDelay)',
                                         'mTiltTarget[0]', 'mTiltTarget[2]'], return_type='s32')
                    rewrites+=1
                if path.name in ('daObjTbox_c.cpp', 'd_a_obj_abuku.cpp'):
                    import treasure_chest_host
                    transformed=treasure_chest_host.transform(root,transformed,path.name=='d_a_obj_abuku.cpp')
                    rewrites+=1
                if path.name == 'daObjShell_c.cpp':
                    import clam_host
                    transformed=clam_host.transform(root,transformed)
                    rewrites+=1
                if path.name in ('daManta_c.cpp','daWater_Ring_c.cpp'):
                    import manta_host
                    transformed=manta_host.transform(root,transformed,path.name=='daWater_Ring_c.cpp')
                    rewrites+=1
                if path.name == 'daDsnBase_c.cpp':
                    import thwomp_host
                    transformed=thwomp_host.transform_base(transformed)
                    rewrites+=1
                if path.name == 'daDkk_c.cpp':
                    import grindel_host
                    transformed=grindel_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daDgr_c.cpp':
                    import spindel_host
                    transformed=spindel_host.transform(transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_bk_billboard.cpp':
                    import billboard_host
                    transformed=billboard_host.transform(transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_bk_dossunbar.cpp':
                    import dossunbar_host
                    transformed=dossunbar_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daObjBk_Botaosi_c.cpp':
                    import knockdown_plank_host
                    transformed=knockdown_plank_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daDsn_c.cpp':
                    import thwomp_host
                    transformed=thwomp_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daFPkn_c.cpp':
                    import fire_piranha_host
                    transformed=fire_piranha_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'daPkn_c.cpp':
                    import piranha_host
                    transformed=piranha_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'd_a_sld_mng.cpp':
                    # Retail aliases this scalar-only wrapper destructor to
                    # Vector3's empty destructor; MSVC needs its own definition.
                    declaration = '~SldMngVec3();'
                    if transformed.count(declaration) != 1:
                        raise ValueError('slide manager vector destructor changed')
                    transformed = transformed.replace(declaration, '~SldMngVec3() {}')
                    # Read-only companion to the opt-in penguin race trace.
                    transformed = '#include <cstdio>\n#include <cstdlib>\n#include <string>\n#include "ntr/rt.h"\n' + transformed
                    marker = 'int daSldMng_c::Behavior()\n{'
                    if transformed.count(marker) != 1:
                        raise ValueError('slide manager behavior marker changed')
                    trace = r"""
    if (const char *path = std::getenv("SM64DS_PC_RACING_PENGUIN_TRACE")) {
        static FILE *f = nullptr;
        if (!f) { f = std::fopen((std::string(path)+".slide-manager.csv").c_str(), "w");
            if(f) std::fputs("tick,uid,state,timer,x,y,z\n", f); }
        if (f && ntr::rt_frame()%5==0) { std::fprintf(f,"%llu,%u,%u,%u,%d,%d,%d\n",
            static_cast<unsigned long long>(ntr::rt_frame()), uniqueID,
            unsigned(mState),unsigned(mKillTimer),int(mPosX),int(mPosY),int(mPosZ)); std::fflush(f); }
    }
"""
                    transformed = transformed.replace(marker, marker+trace)
                    rewrites += 1
                if path.name == 'd_a_pg_rcer.cpp':
                    import racing_penguin_host
                    transformed=racing_penguin_host.transform(root,transformed)
                    rewrites+=1
                if path.name in ('d_a_pg_bby.cpp','d_a_pg_mthr.cpp'):
                    import penguin_host
                    transformed=penguin_host.transform(root,transformed,path.name=='d_a_pg_bby.cpp')
                    rewrites+=1
                if path.name == 'daBgSnwmn_c.cpp':
                    # Native helper owns only its Vector3 base; no extra teardown.
                    anchor='    ~SnwmnCylOffset();'
                    if transformed.count(anchor)!=1: raise ValueError('Snowman helper destructor changed')
                    transformed=transformed.replace(anchor,'    ~SnwmnCylOffset() {}')
                    rewrites+=1
                if path.name in ('daBgSnmBdy_c.cpp','daBgSnmHed_c.cpp'):
                    import big_snowman_host
                    transformed=big_snowman_host.transform(root,transformed,path.name=='daBgSnmBdy_c.cpp')
                    rewrites+=1
                if path.name == 'd_a_obj_ice_board.cpp':
                    import ice_board_host
                    transformed=ice_board_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'Scuttlebug.cpp':
                    import scuttlebug_host
                    transformed=scuttlebug_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'daObjKi_Hasira_c.cpp':
                    import bay_pillar_host
                    transformed=bay_pillar_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_ks_water.cpp':
                    import ship_water_host
                    transformed=ship_water_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_ki_fune.cpp':
                    import ship_water_host
                    transformed=ship_water_host.transform_hull(root,transformed)
                    rewrites+=1
                if path.name == 'daMoray_c.cpp':
                    import ship_water_host
                    transformed=ship_water_host.transform_moray(root,transformed)
                    rewrites+=1
                if path.name == 'daObjSimpleBg_c.cpp':
                    import warp_pipe_host
                    transformed=warp_pipe_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'daObjWlSubmarine_c.cpp':
                    import docks_host
                    transformed=docks_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'd_a_obj_km3_dorifu.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.transform_sky_dorifu(root,transformed)
                    rewrites+=1
                if path.name == 'daObjDorifu_c.cpp':
                    import simple_lift_host
                    transformed=simple_lift_host.observe_dorifu(transformed)
                    rewrites+=1
                if path.name == 'daUdlift_c.cpp':
                    import udlift_host
                    transformed=udlift_host.transform(root,transformed)
                    rewrites+=1
                if path.name in ('daChair_c.cpp','d_a_piano.cpp'):
                    import haunted_furniture_host
                    transformed=haunted_furniture_host.transform(root,transformed,path.name=='d_a_piano.cpp')
                    rewrites+=1
                if path.name in ('dActor_c.cpp', 'daFPknBall_c.cpp'):
                    import boo_host
                    transformed=boo_host.transform_fireball(transformed,path.name)
                    if path.name == 'dActor_c.cpp':
                        import clock_activation_host
                        transformed=clock_activation_host.transform(transformed)
                    rewrites+=1
                if path.name == 'daTrs_c.cpp':
                    import boo_host
                    transformed=boo_host.transform(root,transformed)
                    rewrites+=1
                if path.name in ('daObjSwitch_c.cpp', 'd_a_obj_switch_hanswitch.c',
                                 'd_a_obj_switch_star_switch.c', 'func_ov002_020baa2c.c'):
                    import floor_switch_host
                    transformed=floor_switch_host.transform(transformed,path.name)
                    cpp_marker=True
                    rewrites+=1
                if path.name=='d_a_star_gate.cpp':
                    import star_gate_host
                    transformed=star_gate_host.transform(transformed)
                    rewrites+=1
                if path.name=='d_a_kinopio.cpp':
                    import toad_host
                    transformed=toad_host.transform(root,transformed)
                    rewrites+=1
                if path.name in ('d_a_s_bird.cpp','d_a_s_bird_head.cpp'):
                    import bird_host
                    transformed=bird_host.transform(root,transformed,path.name)
                    rewrites+=1
                if path.name in ('Sound.cpp','SoundEngine.cpp','func_ov007_020bd9e4.c',
                                 'func_ov007_020bdbcc.c','func_ov007_020bde2c.c',
                                 'func_ov007_020bde70.c','func_ov007_020bdebc.c','func_ov007_020bdf60.c',
                                 'func_ov007_020be098.c'):
                    import sound_host
                    transformed=sound_host.transform(transformed,path.name)
                    rewrites+=1
                if path.stem in dsmt_veneers and 'ov007' in path.parts:
                    transformed=dsmt_host.transform_veneer(path.stem,dsmt_veneers[path.stem])
                    rewrites+=1
                if path.name in ('dScBoot_c.cpp','dScDSMT_c.cpp','func_ov007_020aed98.cpp','func_ov007_020b7eec.c','func_ov007_020b8548.c'):
                    import dsmt_host
                    transformed=dsmt_host.transform(transformed,path.name)
                    rewrites+=1
                # Ownership follows the BMD model being rendered, rather than
                # shared VRAM slots. Keep provenance in the PC adaptation only.
                texture_hooks = {
                    '_ZN15ModelComponents6RenderEP9Matrix4x3P7Vector3.cpp':
                        ('void ModelComponents::Render(Matrix4x3* mat, Vector3* vec)',
                         'ntr::TextureModelScope texture_model_scope(info);\n'
                         '    ntr::GxMotionModelScope motion_model_scope(this,info);'),
                    '_ZN4Heap10DeallocateEPv.cpp':
                        ('void Heap::Deallocate(void* ptr)', 'ntr::texture_model_forget(ptr);'),
                    '_ZN9SolidHeap14VDeallocateAllEv.cpp':
                        ('void SolidHeap::VDeallocateAll()',
                         'ntr::texture_model_forget_range(allocator->mStart,allocator->mEnd);'),
                    '_ZN13ExpandingHeap14VDeallocateAllEv.cpp':
                        ('void ExpandingHeap::VDeallocateAll()',
                         'ntr::texture_model_forget_range(allocator->mStart,allocator->mEnd);'),
                    'ExpandingHeapAllocator.cpp':
                        ('void HeapAllocator::Destroy()',
                         'ntr::texture_model_forget_range(mStart,mEnd);'),
                }
                import texture_consumer_hooks
                transformed,consumer_hooks=texture_consumer_hooks.transform(transformed,path.name)
                rewrites+=consumer_hooks
                if path.name in ('func_0201f138.cpp', 'func_0201ef38.c', 'func_0201eaac.c'):
                    import intro_host
                    transformed = intro_host.transform(transformed, path.name)
                    rewrites += 1
                if path.name in texture_hooks:
                    signature,statement=texture_hooks[path.name]
                    transformed='#include "ntr/texture_assets.h"\n'+transformed
                    if path.name == '_ZN15ModelComponents6RenderEP9Matrix4x3P7Vector3.cpp':
                        transformed='#include "ntr/gx.h"\n'+transformed
                    pattern=re.escape(signature)+r'\s*\{'
                    transformed,count=re.subn(pattern,lambda m:m[0]+'\n    '+statement,transformed,count=1)
                    if count!=1:raise ValueError('Texture ownership hook changed: '+signature)
                    rewrites+=1
                if path.name == 'dScStage_c.cpp':
                    import native_save_hooks
                    transformed=native_save_hooks.transform(transformed)
                    rewrites+=2
                    transformed = ('#include "hal/course_clear_input.h"\n'
                        '#include "hal/stage_options_input.h"\n'
                        'extern "C" int pc_pause_settings_update();\n'
                        'extern "C" int pc_pause_settings_render();\n'
                        'extern "C" void pc_pause_settings_reset();\n' + transformed)
                    for signature, statement in (
                        ('void dScStage_c::LC_Update()', 'pc_course_clear::Frame pc_controller_frame;'),
                        ('void dScStage_c::PS_Update()', 'if (pc_pause_settings_update()) return; pc_stage_options::Frame pc_stage_options_frame;'),
                        ('void dScStage_c::PS_Render()', 'if (pc_pause_settings_render()) return;'),
                        ('void dScStage_c::PS_Cleanup()', 'pc_pause_settings_reset();')):
                        pattern = re.escape(signature) + r'\s*\{'
                        transformed, count = re.subn(pattern, lambda m: m[0]+'\n    '+statement,
                                                     transformed,count=1)
                        if count != 1: raise ValueError('Native pause hook changed: '+signature)
                    rewrites += 4
                if path.name == 'IsButtonInputValid.c':
                    old = 'if (val & 0xc)'
                    if transformed.count(old) != 1: raise ValueError('Pause confirm hook changed')
                    transformed = transformed.replace(old,
                        'if ((val & 0xc) || (data_0209f2c4 && (val & 1)))')
                    rewrites += 1
                if path.name == 'daC_Jugem_c.cpp':
                    import lakitu_host
                    transformed = lakitu_host.transform(root, transformed)
                    rewrites += 1
                if path.name in ('daMip_c.cpp','daObj_Mip_Key_c.cpp'):
                    import rabbit_host
                    transformed = rabbit_host.transform(root, transformed, path.name)
                    rewrites += 1
                if path.name in ('d_a_cnn.cpp','daWbm_c.cpp','func_0201ffcc.c'):
                    import cannon_host
                    transformed = cannon_host.transform(root, transformed, path.name)
                    rewrites += 1
                if path.name in ('d_a_red_bombhei.cpp','d_a_obj_cannon_shutter.cpp','dBgW_KcMbg.cpp',
                                 'func_02038324.cpp','func_0203842c.cpp','func_0203859c.cpp','func_02038ea4.cpp'):
                    import buddy_host
                    transformed = buddy_host.transform(root, transformed, path.name)
                    rewrites += 1
                if path.name in ('dActor_c.cpp','d_a_wanwan.cpp','daObjPile_c.cpp','d_a_obj_wanwan_shutter.cpp'):
                    import chomp_host
                    transformed = chomp_host.transform(root, transformed, path.name)
                    rewrites += 1
                if path.name == 'daWanwan2_c.cpp':
                    import unchained_chomp_host
                    transformed = unchained_chomp_host.transform(root, transformed)
                    rewrites += 1
                if path.name == 'daObjFl_London_c.cpp':
                    import lava_bridge_host
                    transformed = lava_bridge_host.transform(transformed)
                    rewrites += 1
                if path.name == 'daObjFl_Coin_c.cpp':
                    import lava_puzzle_host
                    transformed = lava_puzzle_host.transform(root, transformed)
                    rewrites += 1
                if path.name == 'daObjFl_Seesaw_c.cpp':
                    import seesaw_host
                    transformed = seesaw_host.transform(transformed)
                    rewrites += 1
                if path.name == '_ZN6Player16St_WallJump_MainEv.cpp':
                    import tree_host
                    transformed = tree_host.transform_walljump(transformed)
                    rewrites += 1
                if path.name == 'func_ov002_020d3b9c.c':
                    import classic_motion_probe_host
                    transformed=classic_motion_probe_host.transform_walk_helper(transformed)
                    rewrites += 1
                if path.name == 'Player.cpp':
                    import player_music_host
                    transformed=player_music_host.transform(transformed)
                    import player_swim_host
                    transformed=player_swim_host.transform(transformed)
                    import classic_motion_probe_host
                    transformed=classic_motion_probe_host.transform(transformed)
                    import item_block_host
                    transformed=item_block_host.trace_player_collision(transformed)
                    import tree_host
                    transformed = tree_host.transform_player(transformed)
                    import jump_input_host
                    transformed = jump_input_host.transform(transformed)
                    rewrites += 1
                if path.name == 'd_a_tree.cpp':
                    import tree_host
                    transformed = tree_host.transform(root, transformed)
                    rewrites += 1
                if path.name == 'IsCannonOpenInCurLevel.c':
                    transformed = transformed.replace('void IsCannonOpenInCurLevel(void)', 'int IsCannonOpenInCurLevel(void)').replace('(void)IsCannonOpenInLevel(data_0209f2f8);', 'return IsCannonOpenInLevel(data_0209f2f8);')
                    rewrites += 1
                if path.name == 'dCamera_c.cpp':
                    transformed = camera_host.transform(transformed)
                    rewrites += 1
                if path.name == 'dMeter_c.cpp':
                    import meter_host
                    transformed=meter_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'dScGameOver_c.cpp':
                    import game_over_host
                    transformed=game_over_host.transform(root,transformed)
                    rewrites+=1
                if path.name == 'dScStage_c.cpp':
                    import game_over_host
                    transformed=game_over_host.transform_arrows(root,transformed)
                    rewrites+=1
                if path.name == 'dMap_c.cpp':
                    # Display orientation applies to the BG and every icon.
                    # Keep the original internal intro-angle state advancing
                    # independently, so locking the display cannot stall it.
                    render_start = transformed.index('int dMap_c::Render()')
                    behavior_start = transformed.index('s32 dMap_c::Behavior()')
                    behavior_end = transformed.index('/* What InitResources loads')
                    render = transformed[render_start:behavior_start]
                    anchor = 'Player *player = data_0209f394[idx];'
                    if render.count(anchor) != 1:
                        raise ValueError('Minimap icon orientation hook changed')
                    render = render.replace(anchor, anchor +
                        '\n        const u16 pcDisplayAngle = ntr::video_minimap_angle(\n'
                        '            data_0209f318 ? (unsigned short)data_0209f318->f17c : 0);')
                    render = render.replace('this->mAngle', 'pcDisplayAngle')
                    behavior = transformed[behavior_start:behavior_end]
                    anchor = 'player = (Obj *)data_0209f394[data_0209f250];'
                    if behavior.count(anchor) != 1 or behavior.count('L4d8:\n') != 1:
                        raise ValueError('Minimap projection orientation hook changed')
                    behavior = behavior.replace(anchor, anchor +
                        '\n    const u16 pcDisplayAngle = ntr::video_minimap_angle(\n'
                        '        data_0209f318 ? (unsigned short)data_0209f318->f17c : 0);\n'
                        '    const bool pcFitMap = (this->mMapWidth == 128 || this->mMapWidth == 256) &&\n'
                        '        ntr::video_minimap_visible() &&\n'
                        '        ntr::video_get_settings().minimap_rotate_with_player;')
                    internal, projection = behavior.split('L4d8:\n')
                    projection = projection.replace('this->mAngle', 'pcDisplayAngle')
                    projection = projection.replace(', mAngle);', ', pcDisplayAngle);')
                    pan_start = '    focusPosSrc = (Vector3 *)'
                    pan_end = '    /* Project each object list onto the map.'
                    if projection.count(pan_start) != 1 or projection.count(pan_end) != 1:
                        raise ValueError('Minimap centering hook changed')
                    pan_left = projection.index(pan_start)
                    pan_right = projection.index(pan_end, pan_left)
                    projection = (projection[:pan_left] + '    if (!pcFitMap) {\n' +
                                  projection[pan_left:pan_right] + '    }\n\n' +
                                  projection[pan_right:])
                    projection = projection.replace('this->mInvScale', 'pcInverseScale')
                    behavior = (internal + 'L4d8:\n'
                        '    const s32 pcInverseScale = pcFitMap\n'
                        '        ? ntr::ppu_minimap_fit_scale(this->mMapWidth, this->mInvScale)\n'
                        '        : this->mInvScale;\n' + projection)
                    resources = transformed[behavior_end:]
                    anchor = '    mScale = ((mMapWidth) << 12) / (mScale) / 10;'
                    if resources.count(anchor) != 1:
                        raise ValueError('Minimap resource invalidation hook changed')
                    resources = resources.replace(anchor, anchor + '\n    ntr::ppu_minimap_content_changed();')
                    transformed = ('#include "ntr/video.h"\n#include "ntr/ppu.h"\n' + transformed[:render_start] +
                                   render + behavior + resources)
                    rewrites += 1
                if rel == "src/engine/fader/dFader_c.cpp":
                    guard = "#ifndef _MSC_VER"
                    first = transformed.find(guard)
                    second = transformed.find(guard, first + len(guard))
                    if second >= 0:
                        transformed = (transformed[:second] + "#if 1" +
                                       transformed[second + len(guard):])
                    # Native boot preserves fade progression without writing
                    # Nintendo DS blend registers through absolute MMIO.
                    transformed = re.sub(
                        r"void dFdColor_c::AdvanceFade\(\)\s*\{.*?\n\}",
                        "void dFdColor_c::AdvanceFade() { AdvanceInterp(); }",
                        transformed, count=1, flags=re.S)
                if path.name == "_Z26LoadOrUnloadObjectOverlaysPFviEi.cpp":
                    transformed = re.sub(
                        r"#if !defined\(SM64DS_PLATFORM_PC\)\s*"
                        r"extern \"C\" int overlay_60;\s*"
                        r"extern \"C\" int overlay_98;\s*"
                        r"extern \"C\" int overlay_102;\s*#endif",
                        "", transformed)
                    transformed = transformed.replace(
                        "fn((int)&overlay_60);", "fn(60);")
                    transformed = transformed.replace(
                        "fn((int)&overlay_98);", "fn(98);")
                    transformed = transformed.replace(
                        "fn((int)&overlay_102);", "fn(102);")
                if path.name == "_ZN10dScStage_c9LoadModelEv.cpp":
                    # This TU is emitted as a host-generated copy, so its
                    # source-level SM64DS_PLATFORM_PC branches are not present
                    # in the generated file. Resolve level data through the
                    # host overlay map before reading it, and guard the model
                    # list while diagnosing early native boot failures.
                    transformed = transformed.replace(
                        '#include "dScStage_c.h"',
                        '#include "dScStage_c.h"\n'
                        '#include <stdio.h>\n'
                        '#include <stdlib.h>\n'
                        '// Stage initialization supplies the canonical host record.', 1)
                    transformed = re.sub(
                        r"void dScStage_c::LoadModel\(\)\s*\{.*?\n\}",
                        r'''void dScStage_c::LoadModel() {
    char *self = (char *)this;
    char *source = (char *)data_0209f340;
    if (getenv("SM64DS_PC_TRACE")) {
        fprintf(stderr, "[sm64ds] stage LoadModel: stageData=%p\\n", source);
        fflush(stderr);
    }
    if (!source) return;
    char *level = source;
    unsigned short modelId = *(unsigned short *)(level + 8);
    if (getenv("SM64DS_PC_TRACE")) {
        fprintf(stderr, "[sm64ds] stage LoadModel: source=%p data=%p id=%04x\\n",
                source, level, modelId);
        fflush(stderr);
    }
    _ZN5Model14LoadAndSetFileEtii(self + 0x86c, modelId, 1, -1);
    char *p = self + 0x874;
    char *list = ((char **)p)[0];
    char *node = ((char **)p)[1];
    if (getenv("SM64DS_PC_TRACE")) {
        fprintf(stderr, "[sm64ds] stage LoadModel: model=%p list=%p node=%p\\n",
                *(void **)(self + 0x870), list, node);
        fflush(stderr);
    }
    if (!list) return;
    unsigned int count = *(unsigned int *)(list + 0x24);
    for (unsigned int i = 0; i < count; ++i, node += 0x30) {
        unsigned int v = *(unsigned int *)(node + 0x24);
        if ((v & 0x1f0000) != 0x1f0000)
            *(unsigned int *)(node + 0x24) = (v & ~0x3f000000) | 0x13000000;
    }
    data_0209f320 = (int)p;
}''',
                        transformed, count=1, flags=re.S)
                if path.name in ("func_02058308.c", "func_02058df4.c"):
                    # These are absolute ARM linker boundary labels used only
                    # to size firmware stacks. The PC scheduler uses native
                    # Windows fibers, so preserve their literal address values
                    # instead of trying to link functions at guest addresses.
                    transformed = transformed.replace(
                        "(s32)func_00000000", "0")
                    transformed = transformed.replace(
                        "(s32)func_00000600", "0x600")
                transformed, aliases = add_free_function_aliases(transformed)
                rewrites += aliases
                # A number of recovered callers declare a raw Itanium symbol
                # as an ordinary C++ identifier (for example
                # `_ZN3OAM11GetObjWidthEii`). MSVC decorates that identifier as
                # `?_ZN...@@...`, while the callee TU exports the raw symbol
                # and its correctly typed host implementation. Alias only
                # references found in this TU to that exact raw spelling.
            else:
                transformed, rewrites = markerless, 0
            needs_short_copy = path.suffix == ".cpp" and len(path.name) > 70
            platform_override = path.name in (
                "_Z26LoadOrUnloadObjectOverlaysPFviEi.cpp",
                "_ZN10dScStage_c9LoadModelEv.cpp",
                "func_02058308.c", "func_02058df4.c")
            if args.generated_dir is not None and (rewrites or needs_short_copy or platform_override):
                if needs_short_copy and not rewrites:
                    digest = hashlib.sha1(rel.encode("utf-8")).hexdigest()[:16]
                    output = args.generated_dir / "link-seeds" / (digest + ".cpp")
                else:
                    output = args.generated_dir / pathlib.PurePosixPath(rel).with_suffix(".cpp")
                output.parent.mkdir(parents=True, exist_ok=True)
                linkage = "" if path.suffix == ".cpp" or cpp_marker else 'extern "C" {\n'
                ending = "" if not linkage else "\n}  // extern C generated from a C TU\n"
                generated = ("// Generated from " + rel + "; do not edit.\n"
                             '#include "ntr/mmio.h"\n' + linkage + transformed + ending)
                # Keep unchanged generated sources' timestamps, so one actor
                # repair does not recompile the entire native source closure.
                if not output.exists() or output.read_text(encoding="utf-8") != generated:
                    output.write_text(generated, encoding="utf-8")
                generated_files.append(output.as_posix())
                source_files.append(output.as_posix())
            else:
                source_files.append(rel)

    if args.generated_dir is not None:
        source_files.extend(camera_host.write_sources(root, args.generated_dir / 'camera'))
        import sound_host
        source_files.extend(sound_host.write_sources(root, args.generated_dir / 'sound'))
        import mg_sound_host
        source_files.extend(mg_sound_host.write_sources(root, args.generated_dir / 'minigame'))
        import minigame_host
        source_files.extend(minigame_host.write_sources(root, args.generated_dir / 'minigame'))
        source_files.extend(minigame_data.write_sources(root, args.generated_dir / 'minigame'))

    report = {
        "roots": args.roots,
        "translation_units": len(visited),
        "host_compilable_candidates": len(source_files),
        "assembly_translation_units": len(asm_files),
        "source_files": source_files,
        "assembly_files": asm_files,
        "unresolved_function_symbols": sorted(unresolved),
        "host_overrides": sorted(args.host_overrides),
        "link_seed_translation_units": len(link_seed_paths),
        "link_seed_sources": sorted(path.relative_to(root).as_posix()
                                    for path in link_seed_paths),
        "limitations": [
            "Dynamic actor/profile dispatch tables are not followed.",
            "ROM-backed data, relocations, and overlay selection are not modeled.",
            "Source reachability does not prove host compilation or link closure.",
        ],
    }
    if args.json_out:
        args.json_out.parent.mkdir(parents=True, exist_ok=True)
        args.json_out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"roots: {', '.join(args.roots)}")
    print(f"reachable translation units: {len(visited)}")
    print(f"source candidates: {len(source_files)}; assembly: {len(asm_files)}")
    print(f"function symbols without source: {len(unresolved)}")
    if args.json_out:
        print(f"report: {args.json_out}")
    if args.cmake_out:
        args.cmake_out.parent.mkdir(parents=True, exist_ok=True)
        lines = ["# Generated by port/tools/boot_closure.py"]
        lines.append("set(BOOT_CLOSURE_SOURCES")
        lines.extend(f'    "{(pathlib.Path(item) if pathlib.Path(item).is_absolute() else root / pathlib.PurePosixPath(item)).as_posix()}"'
                     for item in source_files)
        lines.append(")")
        lines.append("set(BOOT_CLOSURE_CPP_MARKED")
        lines.extend(
            f'    "{(root / pathlib.PurePosixPath(rel)).as_posix()}"'
            for rel in source_files
            if rel.endswith(".c") and (root / rel).is_file()
            and (root / rel).read_text(encoding="utf-8", errors="replace").startswith("//cpp")
        )
        lines.append(")")
        args.cmake_out.write_text("\n".join(lines) + "\n", encoding="utf-8")
        print(f"CMake source list: {args.cmake_out}")
    if asm_files:
        print("assembly files:")
        for name in asm_files:
            print(f"  {name}")
    if unresolved:
        print("function symbols without source:")
        for name in sorted(unresolved):
            print(f"  {name}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())





