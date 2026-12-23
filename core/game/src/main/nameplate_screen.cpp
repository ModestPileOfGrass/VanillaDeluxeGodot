#include "ov130/sound_engine.h"
#include "main/scene_hooks.h"
#include "ov130/object_archive_loading.h"
#include "types.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov130/common.h"
#include "ov130/menu_widgets.h"
#include "ov130/quaternion.h"
#include "main/nameplate_screen.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "overlay_ids.h"
#include "registers.h"
#include "main/key_history_main_loop.h"
#include "main/remembered_game_state.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/file_slot_loading.h"
#include "main/text_rendering.h"
#include "main/minigames_text_screen.h"
#include "main/set_next_and_loaded_object_id.h"
#include "fixed_point_graphics_setup.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "uncompress_to_halfwords.h"
#include "main/random_init_from_ticks.h"
#include "timing.h"

static inline BOOL IsConnectionLevelTwo(void) {
    return gConnectionLevel == 2;
}

NameplateScreen *CreateNameplateScreen(void) {
    return new NameplateScreen();
}

void LoadTwoOverlaysIfFlagSet(s32 unusedArgument) {
    if (TryLoadUnloadableArchiveSlotList() == 0) {
        return;
    }
    LoadOverlayOrHalt((u32) SDK_OVERLAY_OV127_ID);
    LoadOverlayOrHalt((u32) SDK_OVERLAY_OV129_ID);
    SetupSoundGroup(4, 0);
}

void LoadOverlaysAndSetMenuLevel(s32 unusedArgument) {
    LoadOverlayAndSetHandlers(0);
    SetMenuLevel(2);
    LoadTwoOverlaysIfFlagSet(0);
}

s32 NameplateScreen::TryInitOnCreate() {
    u32 copySize;
    void *fileData;
    u32 *subBg3Destination;

    DisableEachVramBankWrapper();
    GX_SetBankForBG(1);
    GX_SetBankForOBJ(2);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(8);
    GX_SetGraphicsMode(1, 0, 0);
    GXS_SetGraphicsMode(0);
    reg_GX_DISPCNT &= 0xffcfffef;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & 0xffcfffef) | 0x200010;
    reg_GX_DISPCNT &= ~0x7000000;
    reg_GX_DISPCNT &= ~0x38000000;
    reg_GX_POWCNT |= 0x8000;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & 0x43) | 0x418;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0x208;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x108;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 8;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x108;
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN);
    copySize = *(u32 *) fileData >> 8;
    UncompressToHalfwords(fileData, G2_GetBG3CharPtr());
    subBg3Destination = SUB_BG3_CHAR_U32();
    MIi_CpuCopyFast(G2_GetBG3CharPtr(), subBg3Destination, copySize);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    GX_LoadBGPltt(fileData, 0, 0x200);
    GXS_LoadBGPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_LAYER_MESSAGE01_NSC_BIN, G2_GetBG1ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_LAYER01_NSC_BIN, G2_GetBG2ScrPtr());
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN);
    copySize = *(u32 *) fileData >> 8;
    UncompressToHalfwords(fileData, G2_GetBG3ScrPtr());
    subBg3Destination = SUB_BG3_SCR_U32();
    MIi_CpuCopyFast(G2_GetBG3ScrPtr(), subBg3Destination, copySize);
    FreeBlockIfNotNull(fileData);
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_MENU_COMMON_NCE_NCG_BIN, SUB_OBJ_VRAM_PTR);
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_MENU_COMMON_J_NCL_BIN);
    GXS_LoadOBJPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    reg_G2_BG1CNT &= ~3;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & ~3) | 1;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 2;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 3;
    SetMainBg0Scroll(0, 0);
    SetMainBg1Scroll(0, 0);
    SetMainBg2Scroll(0, 0);
    SetMainBg3Scroll(0, 0);
    gMainDispcntFlags = 31;
    mLinkLevelTileIndex = 0x3de;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 3;
    SetSubBg3Scroll(0, 0);
    gSubDispcntFlags = 24;
    reg_GX_POWCNT = (reg_GX_POWCNT & 0xfffffdf1) | 0x20e;
    GX_DispOn();
    reg_GXS_DB_DISPCNT |= 0x10000;
    RegisterTextScreenCallbacks();
    SetMinigamesGgidAndTryParentEntry();
    mState = NAMEPLATE_STATE_LOAD_OVERLAYS;
    gObjectFade.mIsPositiveBrightness = 0x7fff;
    InitTextRendering();
    SetupTextTargetsAndClearMap(BG0_CHAR_U8(), 0, 15, BG0_SCR_U16(), 0x264, 24, 4);
    RenderTextToScreenMap(0x97, 0, 0, 1, 0);
    mTimer = 3 * FRAMES_PER_SECOND;
    mStateCounter = 0;
    mElements = NULL;
    mScrollPosX = 0;
    mElementSetupFrames = 0;
    mSetupElementCount = 0;
    mHasElements = FALSE;
    SetIrqsPerFrame(1);
    return 1;
}

s32 NameplateScreen::AdvanceOnExecute() {

    mScrollPosX += 0x800;
    gMainBg1ScrollX = (mScrollPosX >> 12) & 0x1ff;
    if (mElements != NULL) {
        s32 i;
        for (i = 0; i < 4; i++) {
            mElements[i].UpdateItem();
        }
        if (mHasElements != 0) {
            mElementSetupFrames++;
            if (mSetupElementCount < gPresentParticipantCount) {
                if (mElementSetupFrames == 1) {
                    PlaneVector a(0x80000, 0x60000);
                    PlaneVector targetPos(0x80000, 0x60000);
                    mElements[gOwnParticipantIndex].StartEasedMove(&targetPos, 0x20000);
                } else if (mElementSetupFrames == 3 * FRAMES_PER_SECOND) {
                    s32 j;
                    mSetupElementCount = gPresentParticipantCount;
                    for (j = 0; j < mSetupElementCount; j++) {
                        mElements[j].StartSlideIn();
                        mElements[j].StartBlinkIfOwnPlayer();
                    }
                }
            }
        }
    } else if (IsOverlay130Loaded()) {
        s32 k;
        mElements = new SlidingPlayerNameplate[4];
        for (k = 0; k < 4; k++) {
            mElements[k].InitSlidingPlayerNameplate(k);
        }
        mHasElements = TRUE;
    }
    switch (mState) {
        case NAMEPLATE_STATE_LOAD_OVERLAYS:
            if (IsConnectionLevelTwo()) {
                RunOrQueueCallbackWithStage(LoadOverlaysAndSetMenuLevel, 0, 90, 2);
                mState = NAMEPLATE_STATE_UNTIL_CALLBACK_DONE;
            } else {
                mStateCounter++;
                if (mStateCounter >= 900) {
                    gStatusBits |= 0x8000;
                }
            }
            break;
        case NAMEPLATE_STATE_UNTIL_CALLBACK_DONE:
            if (IsQueuedCallbackDone(-1)) {
                SetOwnSyncBitWrapper(0);
                mState = NAMEPLATE_STATE_UNTIL_ALL_SYNC_BITS_SET;
                mStateCounter = 60;
            } else {
                mStateCounter++;
                if (mStateCounter >= 0x1518) {
                    gStatusBits |= 0x8000;
                }
            }
            break;
        case NAMEPLATE_STATE_UNTIL_ALL_SYNC_BITS_SET:
            if (DoesAllHaveSyncBitWrapper(0)) {
                ClearOwnSyncBitWrapper(0);
                InitByteExchangeRandomState();
                RunOrQueueCallbackWithStage(SetupSoundGroup5Callback, 0, 90, 1);
                gObjectIdToRequest = 0x14a;
                mState = NAMEPLATE_STATE_REQUEST_OBJECT;
            } else {
                mStateCounter--;
                if (mStateCounter == 0) {
                    gStatusBits |= 0x8000;
                }
            }
            break;
        case NAMEPLATE_STATE_REQUEST_OBJECT:
            RequestObjectIfChangedWithValue(gObjectIdToRequest, 0, 0x7fff);
            mState = 5;
            break;
    }
    return 1;
}

u16 gNextObjectId = 0x181;
u16 gLoadedObjectId = 0x181;
NameplateScreenRecord gNameplateScreenRecord = {CreateNameplateScreen, 0x1470147};

s32 NameplateScreen::DrawObject() {
    s32 i;
    if (mElements != NULL && mHasElements != 0) {
        for (i = 0; i < 4; i++) {
            mElements[i].DrawItem();
        }
    }
    if (mTimer != 0 && mState > 0) {
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            RenderTextToScreenMap(0x98, 0, 0, 1, 0);
        }
    }
    return 1;
}

s32 NameplateScreen::Release() {
    if (mElements != NULL) {
        delete[] mElements;
        mElements = NULL;
    }
    ClearFourWordTable();
    ResetNextAndLoadedObjectIdToNone();
    SetCaptureOutputFromLevel(0);
    return 1;
}
