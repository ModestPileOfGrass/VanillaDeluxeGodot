#include "coop.h"  // PORT: coop
#include "ov130/title_screen.h"
#include "main/scene_hooks.h"
#include "ov127/common.h"
#include "ov130/sound_engine.h"
#include "ov130/object_archive_loading.h"
#include "types.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov130/frame_sequence.h"
#include "ov130/model_render_default_scale.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "main/minigames_text_screen.h"
#include "main/random_init_from_ticks.h"
#include "main/common.h"
#include "main/file_slot_loading.h"
#include "main/save_blocks.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/remembered_game_state.h"
#include "main/second_startup_screen.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/textured_strip.h"
#include "registers.h"
#include "heap_block_free_and_resize.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/brightness_fade.h"
#include "main/end_fade_process.h"
#include "main/main_oam_entries.h"
#include "autoload_2/process_create_delete.h"
#include "main/file_loading.h"
#include "main/wireless_connection_stages.h"
#include "ov130/common.h"
#include "ov130/quaternion.h"
#include "fixed_point_graphics_setup.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "main/oam_source_entry_tables.h"
#include "main/input_repeat.h"
#include "timing.h"

extern "C" int start_minigames_page(void);
extern "C" void start_make_save(void);  // PORT: core/platform/sys_start.cpp
#include "ov130/entry_cell_tables.h"

#define TITLE_SCREEN_STATE_START_BUTTONS_MOVE 0
#define TITLE_SCREEN_STATE_UNTIL_BUTTONS_ARRIVE 1
#define TITLE_SCREEN_STATE_TAKE_PRESSES 2

static inline BOOL IsMoveStateNonzero(s32 moveState) {
    return moveState != 0;
}

static inline BOOL IsConnectionActive(void) {
    BOOL result = FALSE;
    if (gConnectionState != 0 && gConnectionState != CONNECTION_STATE_SHUT_DOWN) {
        result = TRUE;
    }
    return result;
}

Process *CreateTitleScreen(void) {
    return new TitleScreen();
}

s32 TitleScreen::TryInitOnCreate() {
    RegisterTextScreenCallbacks();
    GX_SetBankForBG(1);
    GX_SetBankForOBJ(2);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(8);
    GX_SetBankForBGExtPltt(0x40);
    GX_SetGraphicsMode(1, 0, 0);
    GXS_SetGraphicsMode(0);
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x200010;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & 0xffcfffef) | 0x200010;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x7000000;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x38000000;
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    TryLoadUnloadableArchiveSlotList();
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x88;
    LoadCompressedFileInto(FILE_MG_ENTRY_D_2D_MGVS_BG_TITLE_NCG_BIN, G2_GetBG3CharPtr());
    void *fileData = LoadFileToHeapAndStoreCache(FILE_MG_ENTRY_D_2D_MGVS_BG_TITLE_NCL_BIN);
    GX_BeginLoadBGExtPltt();
    GX_LoadBGExtPltt(fileData, 0x6000, 0x200);
    GX_EndLoadBGExtPltt();
    FreeBlockIfNotNull(fileData);
    MIi_CpuClear16(0, BG_PLTT_PTR, 2);
    MIi_CpuClear16(0, SUB_BG_PLTT_PTR, 2);
    LoadCompressedFileInto(FILE_MG_ENTRY_D_2D_MGVS_BG_TITLE_NSC_BIN, G2_GetBG3ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_MENU_COMMON_NCE_NCG_BIN, OBJ_VRAM_PTR);
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_MENU_COMMON_J_NCL_BIN);
    GX_LoadOBJPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
    SetMainBg3Scroll(0, 0);
    gMainDispcntFlags = 0x18;
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x818;
    reg_G2S_DB_BG1CNT = (reg_G2S_DB_BG1CNT & 0x43) | 0x210;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x10;
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN, G2S_GetBG3CharPtr());
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    GXS_LoadBGPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    MIi_CpuClear16(0, SUB_BG_PLTT_PTR, 2);
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_LAYER13_NSC_BIN, G2S_GetBG1ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN, G2S_GetBG3ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_MENU_COMMON_NCE_NCG_BIN, SUB_OBJ_VRAM_PTR);
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_MENU_COMMON_J_NCL_BIN);
    GXS_LoadOBJPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~3) | 3;
    reg_G2S_DB_BG3CNT = reg_G2S_DB_BG3CNT & ~0x40;
    SetSubBg3Scroll(0, 0);
    gSubDispcntFlags = 0x18;
    mFirstTitleButton.InitTitleButton(0);
    mSecondTitleButton.InitTitleButton(1);
    mBackButton.InitBackButton(0xe5, 0xa7, 1, 0);
    mBottomMarkers.InitBottomMarkers();
    SetMenuLevel(0);
    SetIrqsPerFrame(1);
    mState = TITLE_SCREEN_STATE_START_BUTTONS_MOVE;
    if (gHasReadBlocks == 0) {
        start_make_save();  // PORT: the start-up screen did this on the way here
        s32 valueTableReadResult = ReadValueTableBlock(&gSaveCache.mValueTableBlock);
        s32 slotIndexReadResult = ReadSlotIndexBlock(&gSaveCache.mSlotIndexBlock);
        if (valueTableReadResult != 0 || slotIndexReadResult != 0) {
            ShowTextScreenAndRestoreLcd(0xa3, 0, 1);
        } else {
            gHasReadBlocks = 1;
            if ((gSaveCache.mValueTableBlock.mDefaultsPackedFlags &
                 VALUE_TABLE_BLOCK_FLAG_PACKED_AFTER_READ) == 0) {
                PackRecordDefaultValues();
                gSaveCache.mValueTableBlock.mDefaultsPackedFlags = gSaveCache.mValueTableBlock.mDefaultsPackedFlags |
                                                                   VALUE_TABLE_BLOCK_FLAG_PACKED_AFTER_READ;
            }
        }
    }
    SetCaptureOutputFromLevel(gSaveCache.mSlotIndexBlock.mCaptureOutputLevel & 0xff);
    if (gIsSoundGroupSetUp == 0) {
        SetupSoundGroupWithOne(1);
        StartMusicOrStopIfNegative(16);
        gIsSoundGroupSetUp = 1;
    } else {
        SetMusicVolumeTargetAndIsReached(127, 0x3ccc);
    }
    gEndFadeRequestBlocked = 0;
    CallHeapSlotTenLocked(gMainHeap);
    return 1;
}

s32 TitleScreen::AdvanceOnExecute() {
    mFirstTitleButton.UpdateItem();
    mSecondTitleButton.UpdateItem();
    mBackButton.UpdateItem();
    if (gLastSetObjectFade->IsFadeClear() == 0) {
        return 1;
    }
    if (coop_linked) {  // PORT: coop, the players are already there: on to the page where the consoles find each other
        SetMenuLevel(2);
        gObjectIdToRequest = 0x14a;
        RequestObjectIfChangedWithValue(0x14e, 1, 0x7fff);
        return 1;
    }
    if (mState == TITLE_SCREEN_STATE_START_BUTTONS_MOVE) {
        const int page = start_minigames_page();  // PORT: chosen in the menu, the same as a press on the second button
        if (page == 1) {
            RequestObjectIfChangedWithValue(0x153, 0, 0x7fff);
            SetMenuLevel(1);
            StopMusic(30);
            gIsSoundGroupSetUp = 0;
        }
        if (page != 0) {
            mState = TITLE_SCREEN_STATE_UNTIL_BUTTONS_ARRIVE + 100;
            return 1;
        }
        PlaneVector buttonPos(0x6c000, 0x34000);
        {
            PlaneVector firstButtonPosCopy(buttonPos);
            mFirstTitleButton.StartEasedMove(&firstButtonPosCopy, 0x20000);
        }
        buttonPos.mX = 0x7c000;
        buttonPos.mY = 0x8c000;
        {
            PlaneVector secondButtonPosCopy(buttonPos);
            mSecondTitleButton.StartEasedMove(&secondButtonPosCopy, 0x20000);
        }
        mState = TITLE_SCREEN_STATE_UNTIL_BUTTONS_ARRIVE;
    } else if (mState == TITLE_SCREEN_STATE_UNTIL_BUTTONS_ARRIVE) {
        if (!IsMoveStateNonzero(mFirstTitleButton.mMoveState)) {
            if (!IsMoveStateNonzero(mSecondTitleButton.mMoveState)) {
                mBackButton.mIsShown = 1;
                mState = TITLE_SCREEN_STATE_TAKE_PRESSES;
                return 1;
            }
        }
    }
    if (mState == TITLE_SCREEN_STATE_TAKE_PRESSES) {
        BOOL isMoveStateNegated = !IsMoveStateNonzero(mBackButton.mMoveState);
        if (isMoveStateNegated != 0) {
            mBottomMarkers.mIsShown = 1;
            if (mFirstTitleButton.TryTakeTitlePress() != 0) {
                RequestObjectIfChangedWithValue(0x14d, 0, 0x7fff);
                SetMenuLevel(2);
                SetMusicVolumeTargetAndIsReached(70, -0x3ccc);
                if (IsConnectionActive() != 0) {
                    ShutDownConnection();
                }
            } else if (mSecondTitleButton.TryTakeTitlePress() != 0) {
                RequestObjectIfChangedWithValue(0x153, 0, 0x7fff);
                SetMenuLevel(1);
                StopMusic(30);
                gIsSoundGroupSetUp = 0;
            } else if (mBackButton.TryTakeBackPress(-1) != 0 ||
                       (gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & DOWN_AND_PRESSED_BITS_B) != 0) {
                RequestObjectIfChangedWithValue(0, 0, 0);
            }
        }
    }
    return 1;
}

s32 TitleScreen::DrawObject() {
    mFirstTitleButton.DrawItem();
    mSecondTitleButton.DrawItem();
    mBackButton.DrawItem();
    mBottomMarkers.DrawItem();
    return 1;
}

s32 TitleScreen::Release() {
    UnloadUnloadableArchiveSlotList();
    gSceneHooks = NULL;
    return 1;
}

TitleButton::TitleButton() {}

TitleButton::~TitleButton() {}

void TitleButton::InitTitleButton(s32 buttonIndex) {
    mImageIndex = gTitleButtonImageIndices[buttonIndex];
    InitMovingWidget(1, gTitleButtonStartPositions[buttonIndex][0], gTitleButtonStartPositions[buttonIndex][1],
                     gTitleButtonHalfSizes[buttonIndex][0], gTitleButtonHalfSizes[buttonIndex][1]);
}

void TitleButton::DrawItem() {
    AddOamEntriesToSecondList(gOamSourceEntryTable[mImageIndex + mIsAlternateImage], mPosX, mPosY);
}

BOOL TitleButton::TryTakeTitlePress() {
    BOOL isTaken = TryTakePressUnlessMoving(-1);
    if (isTaken != 0) {
        ShowAlternateImageOrFlip();
        mIsEnabled = 0;
        StartSound(NCS_SE_SYS_TITLE_BUTTON);
    }
    return isTaken;
}

BottomMarkers::BottomMarkers() {}

BottomMarkers::~BottomMarkers() {}

void BottomMarkers::InitBottomMarkers() {
    InitMovingWidget(0, 128, 176, 0, 0);
    mDirection = 0;
    mOffset = 0;
    mTimer = 2;
    mIsShown = 0;
}

void BottomMarkers::DrawItem() {
    if (mIsShown == 0) {
        return;
    }
    mTimer = mTimer - 1;
    if (mTimer == 0) {
        mTimer = 2;
        if (mDirection == 0) {
            mOffset = mOffset + 1;
            if (mOffset >= 8) {
                mDirection = mDirection ^ 1;
            }
        } else {
            mOffset = mOffset - 1;
            if (mOffset == 0) {
                mDirection = mDirection ^ 1;
            }
        }
    }
    AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[0xe4], mPosX, mPosY, -1, -1, 0x1000, 0x1000, 0, -1);
    AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[0xe5], 12, mOffset + 0xb0, -1, -1, 0x1000, 0x1000, 0, -1);
    AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[0xe5], 0xf4, mOffset + 0xb0, -1, -1, 0x1000, 0x1000, 0, -1);
}

ProcessKind gTitleScreenRecord = {CreateTitleScreen, 0x148, 0x148};

const u8 gTitleButtonHalfSizes[2][2] = {{0x60, 0x28}, {0x50, 0x28}};

const u16 gTitleButtonImageIndices[2] = {0x7a, 0x7c};

const s16 gTitleButtonStartPositions[2][2] = {{-136, 52}, {344, 140}};

u8 gIsSoundGroupSetUp;

u8 gHasReadBlocks;
