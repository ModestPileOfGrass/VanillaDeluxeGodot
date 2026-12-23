#include "ov130/common.h"
#include "ov130/window_fade.h"
#include "ov130/tally_screen.h"
#include "ov130/hub_screen.h"
#include "ov130/quaternion.h"
#include "main/view_bounds_checks.h"
#include "registers.h"
#include "ov130/frame_sequence.h"
#include "ov130/model_render_default_scale.h"
#include "types.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "main/nameplate_screen.h"
#include "ov130/sound_engine.h"
#include "ov130/object_archive_loading.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov130/menu_widgets.h"
#include "main/wireless_connection_stages.h"
#include "main/set_next_and_loaded_object_id.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/minigames_text_screen.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/frame_counter.h"
#include "main/connection_callback_queue.h"
#include "main/second_startup_screen.h"
#include "main/textured_strip.h"
#include "main/emitter_managers.h"
#include "particle_system.h"
#include "main/common.h"
#include "background_pointer_getters.h"
#include "ov130/picked_entry_screen.h"
#include "main/random_init_from_ticks.h"
#include "main/file_slot_loading.h"
#include "main/file_loading.h"
#include "vram_bank_display_setup_4.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "vram_load_2d_graphics.h"
#include "main/touch_record.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/brightness_fade.h"
#include "main/end_fade_process.h"
#include "main/main_oam_entries.h"
#include "autoload_2/process_create_delete.h"
#include "main/remembered_game_state.h"
#include "fixed_point_graphics_setup.h"
#include "vram_bank_display_setup.h"
#include "main/oam_source_entry_tables.h"
#include "fixed12.h"
#include "timing.h"

#define TALLY_SCREEN_RANK_DELAY_FRAMES 50
#define TALLY_SCREEN_JINGLE_DELAY_FRAMES 80

static inline BOOL IsTouchDownAndChanged(s32 recordIndex) {
    BOOL isPressed = FALSE;
    if (gTouchRecords[recordIndex].mDown != 0) {
        if (gTouchRecords[recordIndex].mDownChanged != 0) {
            isPressed = TRUE;
        }
    }
    return isPressed;
}

static inline u32 KeepOrAddEmitterEntryAtPosition(u32 emitterHandle, u32 emitterIndex, s32 positionX, s32 positionY,
                                                  s32 positionZ) {
    Vector position(positionX, positionY, positionZ);
    return KeepOrAddEmitterEntry(emitterHandle, emitterIndex, position, NULL, NULL, NULL, NULL);
}

Process *CreateTallyScreen(void) {
    return new TallyScreen();
}

s32 TallyScreen::TryInitOnCreate() {
    u8 highestGroup;
    BOOL isGroupFound;
    u8 playerIndex;
    u8 topGroupCount;
    u8 missingGroup;
    u8 isGroupPresent;
    u8 isAllTied;
    u8 rankStarts[4];
    void *fileData;
    DisableEachVramBankWrapper();
    GX_SetBankForTex(1);
    GX_SetBankForTexPltt(0x40);
    GX_SetBankForBG(0x30);
    GX_SetBankForOBJ(2);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(8);
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x7000000;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x38000000) | 0x8000000;
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    GX_SetGraphicsMode(1, 1, 1);
    GXS_SetGraphicsMode(1);
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x200010;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & 0xffcfffef) | 0x200010;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0x200;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x100;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x4008;
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~3;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & ~3) | 1;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 2;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~3;
    mCount = gPresentParticipantCount;
    isGroupFound = FALSE;
    highestGroup = 3;
    do {
        for (playerIndex = 0; playerIndex < mCount; playerIndex++) {
            if (highestGroup == gPlayerRanks[playerIndex]) {
                isGroupFound = TRUE;
            }
        }
        if (isGroupFound != 0) {
            break;
        }
        highestGroup = highestGroup - 1;
    } while (highestGroup != 0);
    if (isGroupFound != 0 && highestGroup != 0 && highestGroup < 3) {
        mUnk_c76 = highestGroup;
        for (playerIndex = 0; playerIndex < mCount; playerIndex++) {
            if (highestGroup == gPlayerRanks[playerIndex]) {
                StorePlayerRankOrLast(playerIndex, 3);
            }
        }
    } else {
        mUnk_c76 = 3;
    }
    SortIndices();
    for (playerIndex = 0; playerIndex < mCount; playerIndex++) {
        gPlayerRemainingCounts[playerIndex] = LookupRemainingCountForRank(gPlayerRanks[playerIndex]);
    }
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN, G2_GetBG2CharPtr());
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    GX_LoadBGPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER04_NSC_BIN, G2_GetBG1ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN, G2_GetBG2ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_MENU_COMMON_NCE_NCG_BIN, OBJ_VRAM_PTR);
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_MENU_COMMON_J_NCL_BIN);
    GX_LoadOBJPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    SetMainBg1Scroll(0, 0);
    SetMainBg2Scroll(0, 0);
    gMainDispcntFlags = 0x16;
    G3X_SetFog(0, 0, 2, 0x1000);
    ResetVramAllocators();
    reg_G3_LIGHT_COLOR = 0x7fff;
    reg_G3_LIGHT_COLOR = 0x40007fff;
    mCamera.mCamTarget.x = 0;
    mCamera.mCamTarget.y = 0;
    mCamera.mCamTarget.z = 0;
    mCamera.mCamPos.x = 0;
    mCamera.mCamPos.y = 0;
    mCamera.mCamPos.z = 0x4000;
    mCamera.mFovAngle = 0x800;
    mCamera.RefreshMatrices();
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x100;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x4008;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~3) | 1;
    reg_G2S_DB_BG3CNT = reg_G2S_DB_BG3CNT & ~3;
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN, G2S_GetBG2CharPtr());
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    GXS_LoadBGPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON03_NSC_BIN, G2S_GetBG2ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_MENU_COMMON_NCE_NCG_BIN, SUB_OBJ_VRAM_PTR);
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_MENU_COMMON_J_NCL_BIN);
    GXS_LoadOBJPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    SetSubBg2Scroll(0, 0);
    gSubDispcntFlags = 0x14;
    topGroupCount = 0;
    for (playerIndex = 0; playerIndex < mCount; playerIndex++) {
        if (gPlayerRanks[playerIndex] == 3) {
            topGroupCount = topGroupCount + 1;
        }
    }
    if (topGroupCount == mCount) {
        isAllTied = 1;
    } else {
        isAllTied = 0;
        missingGroup = 0;
        do {
            isGroupPresent = 0;
            for (playerIndex = 0; playerIndex < mCount; playerIndex++) {
                if (missingGroup == gPlayerRanks[playerIndex]) {
                    isGroupPresent = 1;
                    break;
                }
            }
            if (isGroupPresent == 0 && missingGroup < 2) {
                break;
            }
            missingGroup = missingGroup + 1;
        } while (missingGroup < 4);
        u8 groupStart;
        u8 groupCode;
        u8 groupSize;
        groupStart = 0;
        for (groupCode = 0; groupCode < 4; groupCode++) {
            groupSize = 0;
            for (playerIndex = 0; playerIndex < mCount; playerIndex++) {
                if (groupCode == gPlayerRanks[playerIndex]) {
                    groupSize = groupSize + 1;
                    rankStarts[playerIndex] = groupStart;
                }
            }
            groupStart = groupStart + groupSize;
        }
    }
    for (playerIndex = 0; playerIndex < mCount; playerIndex++) {
        mTallyRows[playerIndex].InitTallyRow(playerIndex, isAllTied != 0 ? 0 : rankStarts[playerIndex],
                                             gPlayerCounts[playerIndex], gPlayerRemainingCounts[playerIndex], mIndices,
                                             isAllTied);
        mUnk_c28[playerIndex] = 0;
        mUnk_c8d[playerIndex] = 0;
        s32 emptySlotCount = 4 - mCount;
        mUnk_c95[mIndices[playerIndex]] =
            (emptySlotCount * 0x40 + 0xa8 + playerIndex * (emptySlotCount * 0x20 + 0xa0)) / 4 + 8;
        mUnk_c91[mIndices[playerIndex]] = 0x80;
    }
    if (GetPressedEntry() == 2) {
        mContinueButton.ResetContinueButton();
        mExitButton.ResetExitButton();
    }
    gSceneHooks = &gBackgroundAffineWriter;
    mBannerKind = TALLY_SCREEN_BANNER_KIND_MOVE_UP;
    mIsLeaveStarted = 0;
    mIsNextRequested = 0;
    mCornerIconCycle = 0;
    mCycle = 0;
    mBannerPosY = 0x10;
    mSoundStage = TALLY_SCREEN_SOUND_STAGE_NONE;
    if (GetPressedEntry() != 2) {
        mChoiceIndex = 0;
    } else {
        mChoiceIndex = GetChoiceIndex();
    }
    SetActiveObjectFade(&gWindowFade);
    gWindowFade.RequestFadeKind(0);
    SetIrqsPerFrame(1);
    StartMusicOrStopIfNegative(0x16);
    FlushAndEnableG3x();
    mEmitterManagers.InitEmitterManagers(0);
    return 1;
}

s32 TallyScreen::AdvanceOnExecute() {
    BOOL isUnfinished = FALSE;
    s32 rowIndex;
    u8 i;
    u8 firstPlaceAloneFlag;
    u8 lowerRowIndex;
    s32 soundId;
    u8 roundsLeft;
    if (gElapsedFrames & 1) {
        mEmitterManagers.AdvanceEmitterManagers();
    }
    switch (mState) {
        case TALLY_SCREEN_STATE_WAIT_FADE_CLEAR:
            if (gLastSetObjectFade->IsFadeClear() != 0) {
                GetPressedEntry();
                mTimer = FRAMES_PER_SECOND / 2;
                mIndex = mCount - 1;
                mTallyRows[mIndices[mIndex]].StartSlideToCenter();
                mState = TALLY_SCREEN_STATE_SLIDE_TO_CENTER;
            }
            break;
        case TALLY_SCREEN_STATE_SLIDE_TO_CENTER:
            if (mTimer != 0) {
                mTimer = mTimer - gIrqsPerFrame;
                break;
            }
            for (rowIndex = 0; rowIndex < mCount; rowIndex++) {
                mTallyRows[rowIndex].UpdateItem();
            }
            for (rowIndex = mIndex; rowIndex < mCount; rowIndex++) {
                if (mTallyRows[mIndices[rowIndex]].IsAtSlideTarget() == 0) {
                    isUnfinished = TRUE;
                }
            }
            if (isUnfinished != 0) {
                break;
            }
            mIndex = mIndex - 1;
            if (mIndex == 255) {
                mTimer = FRAMES_PER_SECOND / 2;
                mState = TALLY_SCREEN_STATE_SHOW_REMAINING;
            } else {
                mTallyRows[mIndices[mIndex]].StartSlideToCenter();
            }
            break;
        case TALLY_SCREEN_STATE_SHOW_REMAINING:
            mTimer = mTimer - gIrqsPerFrame;
            if (mTimer == 0) {
                for (i = 0; i < mCount; i++) {
                    mTallyRows[i].mIsRemainingShown = 1;
                }
                mTimer = 2 * FRAMES_PER_SECOND;
                StartSound(NCS_SE_VS_RES_DISPLAYPOINT);
                mState = TALLY_SCREEN_STATE_HOLD_REMAINING_SHOWN;
            }
            break;
        case TALLY_SCREEN_STATE_HOLD_REMAINING_SHOWN:
            mTimer = mTimer - gIrqsPerFrame;
            if (mTimer == 0) {
                mState = TALLY_SCREEN_STATE_ADD_TO_COUNT;
            }
            break;
        case TALLY_SCREEN_STATE_ADD_TO_COUNT:
            for (i = 0; i < mCount; i++) {
                mTallyRows[i].AddOneRemainingToCount();
                if (mTallyRows[i].mCountRemaining != 0) {
                    isUnfinished = TRUE;
                }
            }
            if (isUnfinished != 0) {
                break;
            }
            for (i = 0; i < mCount; i++) {
                mTallyRows[i].mIsRemainingShown = 0;
            }
            mTimer = FRAMES_PER_SECOND / 2;
            mState = TALLY_SCREEN_STATE_SLIDE_OUT_LEFT;
            break;
        case TALLY_SCREEN_STATE_SLIDE_OUT_LEFT:
            mTimer = mTimer - gIrqsPerFrame;
            if (mTimer == 0) {
                roundsLeft = GetRoundCount() - GetRoundIndex();
                if (GetPressedEntry() == 1 && roundsLeft == 0) {
                    mTimer = FRAMES_PER_SECOND;
                } else {
                    mStep = TALLY_SCREEN_STEP_SLIDE_OUT_LEFT;
                    for (rowIndex = 0; rowIndex < mCount; rowIndex++) {
                        mTallyRows[rowIndex].StartSlideOutLeft();
                    }
                }
                mState = TALLY_SCREEN_STATE_RANK_BY_SCORE;
            }
            break;
        case TALLY_SCREEN_STATE_RANK_BY_SCORE:
            for (rowIndex = 0; rowIndex < mCount; rowIndex++) {
                if (IsTouchDownAndChanged(rowIndex)) {
                    StartSound(NCS_SE_SYS_DECIDE);
                    break;
                }
            }
            if (rowIndex >= mCount) {
                break;
            }
            RankByScore();
            roundsLeft = GetRoundCount() - GetRoundIndex();
            mIsGoalReached = 0;
            if (GetPressedEntry() == 2) {
                for (i = 0; i < mCount; i++) {
                    if (gPlayerCounts[i] >= 200) {
                        mIsGoalReached = 1;
                    }
                }
            }
            if ((GetPressedEntry() == 1 && roundsLeft == 0) || (GetPressedEntry() == 2 && mIsGoalReached != 0)) {
                mTimer = 1;
                SetMusicVolumeTargetAndIsReached(0, 0x8777);
                mState = TALLY_SCREEN_STATE_FADE_OUT;
            } else {
                mTimer = 0;
                mIndex = mCount - 1;
                mState = TALLY_SCREEN_STATE_ADVANCE_REORDER;
            }
            break;
        case TALLY_SCREEN_STATE_ADVANCE_REORDER:
            if (mTimer != 0) {
                mTimer = mTimer - gIrqsPerFrame;
                break;
            }
            if (AdvanceReorder() != 0) {
                for (rowIndex = 0; rowIndex < mCount; rowIndex++) {
                    mTallyRows[rowIndex].StartSlideToOrderColumn();
                }
                StartSound(NCS_SE_SYS_VSTOTAL);
                mState = TALLY_SCREEN_STATE_SLIDE_TO_ORDER_COLUMN;
            }
            break;
        case TALLY_SCREEN_STATE_SLIDE_TO_ORDER_COLUMN:
            for (rowIndex = 0; rowIndex < mCount; rowIndex++) {
                mTallyRows[rowIndex].UpdateItem();
                if (mTallyRows[rowIndex].IsAtSlideTarget() == 0) {
                    isUnfinished = TRUE;
                }
            }
            if (isUnfinished != 0) {
                break;
            }
            if (GetPressedEntry() == 2) {
                mState = TALLY_SCREEN_STATE_PRESS_MOVE_BUTTONS;
            } else {
                mPromptPosY = 0;
                mState = TALLY_SCREEN_STATE_TAKE_PRESS;
            }
            break;
        case TALLY_SCREEN_STATE_PRESS_MOVE_BUTTONS:
            for (rowIndex = 0; rowIndex < mCount; rowIndex++) {
                if (IsTouchDownAndChanged(rowIndex)) {
                    StartSound(NCS_SE_SYS_DECIDE);
                    break;
                }
            }
            if (rowIndex >= mCount) {
                break;
            }
            mContinueButton.ResetContinueButton();
            mExitButton.ResetExitButton();
            {
                PlaneVector buttonPos(0x58000, 0x28000);
                {
                    PlaneVector continueTarget(buttonPos);
                    mContinueButton.StartEasedMove(&continueTarget, 0x20000);
                }
                buttonPos.mX = 0xa8000;
                buttonPos.mY = 0x70000;
                {
                    PlaneVector exitTarget(buttonPos);
                    mExitButton.StartEasedMove(&exitTarget, 0x20000);
                }
                mState = TALLY_SCREEN_STATE_TAKE_PRESS;
            }
            break;
        case TALLY_SCREEN_STATE_FADE_OUT:
            mTimer = mTimer - gIrqsPerFrame;
            if (mTimer == 0) {
                SetActiveObjectFade(&gWindowFade);
                gWindowFade.RequestFadeKind(0);
                gWindowFade.StartFadeOut(1, 0);
                mState = TALLY_SCREEN_STATE_FADE_IN;
            }
            break;
        case TALLY_SCREEN_STATE_FADE_IN:
            if (gWindowFade.IsFaded() != 0) {
                for (rowIndex = 0; rowIndex < mCount; rowIndex++) {
                    mTallyRows[rowIndex].mOamListKind = TALLY_ROW_OAM_LIST_KIND_HIDDEN;
                }
                LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER05_NSC_BIN, G2_GetBG1ScrPtr());
                LoadBackground();
                for (rowIndex = 0; rowIndex < mCount; rowIndex++) {
                    mTallyRows[rowIndex].RefreshRank(mIndices);
                }
                mLowerTableRow = mCount - 1 - mTopTieCount;
                SetActiveObjectFade(&gWindowFade);
                gWindowFade.RequestFadeKind(0);
                gWindowFade.StartFadeIn(1, 0);
                mBannerKind = TALLY_SCREEN_BANNER_KIND_RESTING;
                mState = TALLY_SCREEN_STATE_UNTIL_FADE_CLEAR;
            }
            break;
        case TALLY_SCREEN_STATE_UNTIL_FADE_CLEAR:
            if (gWindowFade.IsFadeClear() != 0) {
                mIndex = mCount - 1;
                mTimer = TALLY_SCREEN_RANK_DELAY_FRAMES;
                mState = TALLY_SCREEN_STATE_RESET_RANK_DISPLAY;
            }
            break;
        case TALLY_SCREEN_STATE_RESET_RANK_DISPLAY:
            if (mTimer != 0) {
                mTimer = mTimer - gIrqsPerFrame;
                break;
            }
            if (mIndex == mTopTieCount) {
                s32 isFirstPlaceAlone;
                switch (mTopTieCount) {
                    default:
                        isFirstPlaceAlone = 0;
                        break;
                    case 0:
                        isFirstPlaceAlone = 1;
                        break;
                }
                firstPlaceAloneFlag = isFirstPlaceAlone;
                for (rowIndex = 0; rowIndex <= mTopTieCount; rowIndex++) {
                    mTallyRows[mIndices[rowIndex]].ResetForRankDisplay(gTiedRowPositions[rowIndex + mTopTieCount * 4],
                                                                       1, firstPlaceAloneFlag);
                }
                mTimer = TALLY_SCREEN_JINGLE_DELAY_FRAMES;
                StartSound(gRankSoundIds[gPlayerRanks[mIndices[mIndex]]]);
                mState = TALLY_SCREEN_STATE_START_JINGLE;
            } else {
                lowerRowIndex = mIndices[mIndex];
                mTallyRows[lowerRowIndex].ResetForRankDisplay(gLowerRowPositions[mCount + mLowerTableRow * 4 - mIndex],
                                                              2, 2);
                StartSound(gRankSoundIds[gPlayerRanks[mIndices[mIndex]]]);
                mIndex = mIndex - 1;
                if (mIndex == mTopTieCount) {
                    mTimer = FRAMES_PER_SECOND;
                } else {
                    mTimer = TALLY_SCREEN_RANK_DELAY_FRAMES;
                }
            }
            break;
        case TALLY_SCREEN_STATE_START_JINGLE:
            mTimer = mTimer - gIrqsPerFrame;
            if (gPlayerRanks[gOwnParticipantIndex] == 0) {
                mFirstEmitterHandle = KeepOrAddEmitterEntryAtPosition(mFirstEmitterHandle, 11, 0, 0, 0);
                mSecondEmitterHandle = KeepOrAddEmitterEntryAtPosition(mSecondEmitterHandle, 12, 0, 0, 0);
            }
            if (mTimer == 0) {
                if (mTopTieCount != 3) {
                    gMainDispcntFlags = 31;
                } else {
                    gSubDispcntFlags = 28;
                    gMainDispcntFlags = gMainDispcntFlags | 1;
                }
                if (mTopTieCount == mCount - 1) {
                    soundId = 27;
                } else if (gPlayerRanks[gOwnParticipantIndex] == 0) {
                    soundId = 26;
                } else {
                    soundId = 28;
                }
                TryStartJingleAndSetVolumeTargets(soundId, 0, 127, 0x7f000, 1);
                mSoundStage = TALLY_SCREEN_SOUND_STAGE_JINGLE_PLAYING;
                mState = TALLY_SCREEN_STATE_TAKE_PRESS;
                mPromptPosY = mTopTieCount == 0 ? 181 : 176;
            }
            break;
        case TALLY_SCREEN_STATE_TAKE_PRESS:
            if (gPlayerRanks[gOwnParticipantIndex] == 0) {
                mFirstEmitterHandle = KeepOrAddEmitterEntryAtPosition(mFirstEmitterHandle, 11, 0, 0, 0);
                mSecondEmitterHandle = KeepOrAddEmitterEntryAtPosition(mSecondEmitterHandle, 12, 0, 0, 0);
            }
            if (mSoundStage == TALLY_SCREEN_SOUND_STAGE_JINGLE_PLAYING && CountPlayingSeqsOfPlayerOne() == 0) {
                SetMusicVolumeTargetAndIsReached(127, 0x21dd);
                mSoundStage = TALLY_SCREEN_SOUND_STAGE_VOLUME_RESTORE;
            }
            if (GetPressedEntry() == 1) {
                UpdateBackground();
                if (GetRoundCount() == GetRoundIndex()) {
                    if (mIsLeaveStarted == 0) {
                        if (!IsTouchDownAndChanged(gTouchRecordIndex)) {
                            break;
                        }
                        if ((u8) (gTouchRecords[gOwnParticipantIndex].mX - 88) >= 128) {
                            break;
                        }
                        if ((u8) (gTouchRecords[gOwnParticipantIndex].mY - mPromptPosY + 32) >= 48) {
                            break;
                        }
                        SetOwnSyncBitWrapper(0);
                        mIsLeaveStarted = 1;
                        StartSound(NCS_SE_SYS_TITLE_BUTTON);
                    } else {
                        if (mIsNextRequested != 0) {
                            break;
                        }
                        if (DoesAllHaveSyncBitWrapper(0) == 0) {
                            break;
                        }
                        for (i = 0; i < mCount; i++) {
                            StorePlayerRankOrLast(i, mIndices[i]);
                        }
                        SetObjectFadeActiveAndStopped();
                        RequestObjectIfChangedWithValue(0x14a, 0, 0x7fff);
                        StartSound(NCS_SE_SYS_DECIDE);
                        ClearOwnSyncBitWrapper(0);
                        mIsNextRequested = 1;
                    }
                } else {
                    for (rowIndex = 0; rowIndex < mCount; rowIndex++) {
                        if (IsTouchDownAndChanged(rowIndex)) {
                            mIsLeaveStarted = 1;
                            StartSound(NCS_SE_SYS_DECIDE);
                            break;
                        }
                    }
                    if (rowIndex >= mCount) {
                        break;
                    }
                    SetActiveObjectFade(&gWindowFade);
                    gWindowFade.RequestFadeKind(0);
                    RequestObjectIfChangedWithValue(0x14c, 0, 0);
                    ClearOwnSyncBitWrapper(0);
                    mIsNextRequested = 1;
                }
            } else if (mIsGoalReached != 0) {
                UpdateBackground();
                if (mIsLeaveStarted == 0) {
                    if (!IsTouchDownAndChanged(gTouchRecordIndex)) {
                        break;
                    }
                    if ((u8) (gTouchRecords[gOwnParticipantIndex].mX - 88) >= 128) {
                        break;
                    }
                    if ((u8) (gTouchRecords[gOwnParticipantIndex].mY - mPromptPosY + 32) >= 48) {
                        break;
                    }
                    SetOwnSyncBitWrapper(0);
                    mIsLeaveStarted = 1;
                    StartSound(NCS_SE_SYS_TITLE_BUTTON);
                } else {
                    if (mIsNextRequested != 0) {
                        break;
                    }
                    if (DoesAllHaveSyncBitWrapper(0) == 0) {
                        break;
                    }
                    for (i = 0; i < mCount; i++) {
                        StorePlayerRankOrLast(i, mIndices[i]);
                    }
                    SetObjectFadeActiveAndStopped();
                    RequestObjectIfChangedWithValue(0x14a, 0, 0x7fff);
                    StartSound(NCS_SE_SYS_DECIDE);
                    ClearOwnSyncBitWrapper(0);
                    mIsNextRequested = 1;
                }
            } else {
                mContinueButton.UpdateItem();
                mExitButton.UpdateItem();
                if (mContinueButton.TryTakeContinuePress(mChoiceIndex) != 0) {
                    SetActiveObjectFade(&gWindowFade);
                    gWindowFade.RequestFadeKind(0);
                    RequestObjectIfChangedWithValue(gNextObjectId, 0, 0);
                    StartSound(NCS_SE_SYS_DECIDE);
                    mContinueButton.mIsEnabled = 0;
                    mExitButton.mIsEnabled = 0;
                } else if (mExitButton.TryTakeExitPress(mChoiceIndex) != 0) {
                    SetObjectFadeActiveAndStopped();
                    RequestObjectIfChangedWithValue(0x150, 0, 0x7fff);
                    StartSound(NCS_SE_SYS_DECIDE);
                    mContinueButton.mIsEnabled = 0;
                    mExitButton.mIsEnabled = 0;
                }
            }
            break;
    }
    return 1;
}

s32 TallyScreen::DrawObject() {
    DrawEmitterManagers();
    mCycle = mCycle + 1;
    if (mCycle >= 60) {
        mCycle = 0;
    }
    s32 playerIndex;
    for (playerIndex = 0; playerIndex < gPresentParticipantCount; playerIndex++) {
        mTallyRows[playerIndex].DrawItem();
    }
    DrawBanner();
    if (GetPressedEntry() == 2) {
        mContinueButton.DrawItem();
        mExitButton.DrawItem();
        if ((mState >= TALLY_SCREEN_STATE_SHOW_REMAINING && mState < TALLY_SCREEN_STATE_ADVANCE_REORDER) ||
            (mState >= TALLY_SCREEN_STATE_SLIDE_TO_ORDER_COLUMN && mState <= TALLY_SCREEN_STATE_PRESS_MOVE_BUTTONS)) {
            DrawOwnRank();
            if (mState == TALLY_SCREEN_STATE_PRESS_MOVE_BUTTONS) {
                DrawRemainingToGoal();
            }
        }
        if (mState == TALLY_SCREEN_STATE_TAKE_PRESS) {
            if (mPromptPosY != 0) {
                if (mIsLeaveStarted == 0) {
                    DrawPrompt();
                }
            } else {
                DrawChoiceNotice();
            }
        } else if (mState == TALLY_SCREEN_STATE_RANK_BY_SCORE || mState == TALLY_SCREEN_STATE_PRESS_MOVE_BUTTONS) {
            DrawCornerIcon();
        }
    } else {
        if ((mState >= TALLY_SCREEN_STATE_SHOW_REMAINING && mState < TALLY_SCREEN_STATE_ADVANCE_REORDER) ||
            mState == TALLY_SCREEN_STATE_SLIDE_TO_ORDER_COLUMN) {
            DrawOwnRank();
        }
        if (mState == TALLY_SCREEN_STATE_TAKE_PRESS) {
            if (mBannerKind != TALLY_SCREEN_BANNER_KIND_RESTING) {
                DrawOwnRank();
            }
            if (mPromptPosY != 0) {
                if (mIsLeaveStarted == 0) {
                    DrawPrompt();
                }
            } else {
                DrawCornerIcon();
            }
        } else if (mState == TALLY_SCREEN_STATE_RANK_BY_SCORE) {
            DrawCornerIcon();
        }
    }
    return 1;
}

s32 TallyScreen::Release() {
    gSceneHooks = NULL;
    ClearOwnUnreadPayloadByte();
    return 1;
}

void TallyScreen::DrawRemainingToGoal() {
    s32 remaining = gPlayerCounts[gOwnParticipantIndex];
    u8 digitColumn = gRegionCode == REGION_CODE_J ? 112 : 152;
    BOOL hasHundreds = FALSE;
    if (remaining >= 200) {
        return;
    }
    AddOamEntriesToSecondList(gOamSourceEntryTable[217], 128, 136);
    remaining = 200 - remaining;
    if (remaining >= 100) {
        AddOamEntriesToSecondList(gOamSourceEntryTable[remaining / 100 + 14], digitColumn, 144);
        remaining = remaining % 100;
        hasHundreds = TRUE;
    }
    if (hasHundreds != 0 || remaining >= 10) {
        AddOamEntriesToSecondList(gOamSourceEntryTable[remaining / 10 + 14], (u8) (digitColumn + 16), 144);
        remaining = remaining % 10;
    }
    AddOamEntriesToSecondList(gOamSourceEntryTable[remaining + 14], (u8) (digitColumn + 32), 144);
}

void TallyScreen::DrawPrompt() {
    mPromptCycle = mPromptCycle + 1;
    if (mPromptCycle >= 60) {
        mPromptCycle = 0;
    }
    if (mPromptCycle >= 36) {
        AddOamEntriesToSecondList(gOamSourceEntryTable[120], 128, mPromptPosY);
    } else {
        AddOamEntriesToSecondList(gOamSourceEntryTable[121], 128, mPromptPosY);
    }
}

void TallyScreen::DrawCornerIcon() {
    if (mIsLeaveStarted != 0) {
        return;
    }
    mCornerIconCycle = mCornerIconCycle + gIrqsPerFrame;
    if (mCornerIconCycle >= 40) {
        mCornerIconCycle = 0;
    }
    if (mCornerIconCycle < 20) {
        AddOamEntriesToSecondList(gOamSourceEntryTable[48], 232, 168);
    } else {
        AddOamEntriesToSecondList(gOamSourceEntryTable[49], 232, 168);
    }
}

void TallyScreen::DrawBanner() {
    AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[mBannerKind + 57], 128, mBannerPosY, -1, 1, 0x1000, 0x1000,
                                   0, -1);
}

void TallyScreen::DrawOwnRank() {
    s32 rank = mTallyRows[gOwnParticipantIndex].mRank;
    if (GetPressedEntry() == 2 && mState >= TALLY_SCREEN_STATE_SLIDE_TO_ORDER_COLUMN &&
        mState <= TALLY_SCREEN_STATE_PRESS_MOVE_BUTTONS) {
        AddOamEntriesToSecondList(gOamSourceEntryTable[rank + 152], 128, 64);
    } else {
        AddOamEntriesToSecondList(gOamSourceEntryTable[rank + 152], 128, 96);
    }
}

void TallyScreen::DrawChoiceNotice() {
    if (IsChoiceOwnIndex() != 0) {
        AddOamEntriesToSecondList(gOamSourceEntryTable[222], 128, 168);
    } else {
        AddOamEntriesToSecondList(gOamSourceEntryTable[223], 128, 168);
        s32 imageColumn;
        if (gRegionCode == REGION_CODE_J) {
            imageColumn = 128;
        } else {
            imageColumn = 80;
        }
        AddOamEntriesToSecondList(gOamSourceEntryTable[GetChoiceIndex() + 224], imageColumn, 162);
    }
}

void ClearFourWordTable(void) {
    s32 tableIndex;
    for (tableIndex = 0; tableIndex < 4; tableIndex++) {
        gUnreadFourWordTable[tableIndex] = 0;
    }
}

void TallyScreen::SortIndices() {
    u16 groupScores[4] = {0, 0, 0, 0};
    u8 groupPlayers[4] = {0, 0, 0, 0};
    s32 groupCode;
    s32 secondIndex;
    u8 groupSize;
    u8 outIndex = 0;
    u8 swapPlayer;
    u16 swapScore;
    s32 firstIndex;
    for (groupCode = 0; groupCode < 4; groupCode++) {
        groupSize = 0;
        for (firstIndex = 0; firstIndex < gPresentParticipantCount; firstIndex++) {
            if (groupCode == gPlayerRanks[(u8) firstIndex]) {
                groupPlayers[groupSize] = firstIndex;
                groupScores[groupSize] = gPlayerCounts[(u8) firstIndex];
                groupSize++;
            }
        }

        if (groupSize > 1) {
            for (firstIndex = 0; firstIndex < groupSize - 1; firstIndex++) {
                for (secondIndex = firstIndex + 1; secondIndex < groupSize; secondIndex++) {
                    if (groupScores[firstIndex] < groupScores[secondIndex]) {
                        swapPlayer = groupPlayers[firstIndex];
                        groupPlayers[firstIndex] = groupPlayers[secondIndex];
                        groupPlayers[secondIndex] = swapPlayer;
                        swapScore = groupScores[firstIndex];
                        groupScores[firstIndex] = groupScores[secondIndex];
                        groupScores[secondIndex] = swapScore;
                    }
                }
            }

            for (firstIndex = 0; firstIndex < groupSize; firstIndex++) {
                mIndices[outIndex] = groupPlayers[firstIndex];
                outIndex++;
            }

        } else if (groupSize == 1) {
            mIndices[outIndex] = groupPlayers[0];
            outIndex++;
        }
    }
}

void TallyScreen::RankByScore() {
    u16 sortedScores[4] = {0, 0, 0, 0};
    s32 playerIndex;
    s32 slotIndex;
    s32 shiftIndex;
    sortedScores[0] = gPlayerCounts[0];
    mIndices[0] = 0;
    for (playerIndex = 1; playerIndex < 4; playerIndex++) {
        u16 insertedScore = gPlayerCounts[(u8) playerIndex];
        for (slotIndex = 0; slotIndex < playerIndex; slotIndex++) {
            if (sortedScores[slotIndex] < insertedScore) {
                for (shiftIndex = playerIndex; shiftIndex > slotIndex; shiftIndex--) {
                    mIndices[shiftIndex] = mIndices[shiftIndex - 1];
                    sortedScores[shiftIndex] = sortedScores[shiftIndex - 1];
                }
                mIndices[slotIndex] = playerIndex;
                sortedScores[slotIndex] = insertedScore;
                break;
            }
        }
        if (slotIndex == playerIndex) {
            mIndices[slotIndex] = playerIndex;
            sortedScores[slotIndex] = insertedScore;
        }
    }
    u16 tieCount;
    s32 groupStart;
    s32 tieIndex;
    for (groupStart = 0; groupStart < mCount;) {
        StorePlayerRankOrLast(mIndices[groupStart], groupStart);
        tieCount = 0;
        for (tieIndex = groupStart + 1; tieIndex < mCount; tieIndex++) {
            if (sortedScores[groupStart] != sortedScores[tieIndex]) {
                break;
            }
            StorePlayerRankOrLast(mIndices[tieIndex], groupStart);
            tieCount++;
        }
        if (groupStart == 0) {
            mTopTieCount = tieCount;
        }
        groupStart = groupStart + tieCount + 1;
    }
    for (playerIndex = 0; playerIndex < mCount; playerIndex++) {
        gPlayerByOrder[(u8) playerIndex] = mIndices[playerIndex];
    }
    RefreshChoiceIndex();
}

BOOL TallyScreen::AdvanceReorder() {
    BOOL isUnfinished = FALSE;
    s32 rowIndex;
    for (rowIndex = 0; rowIndex < mCount; rowIndex++) {
        mTallyRows[rowIndex].UpdateItem();
    }
    switch (mStep) {
        case TALLY_SCREEN_STEP_SLIDE_OUT_LEFT:
            for (rowIndex = 0; rowIndex < mCount; rowIndex++) {
                if (mTallyRows[rowIndex].IsAtSlideTarget() == 0) {
                    isUnfinished = TRUE;
                }
            }
            if (isUnfinished != 0) {
                break;
            }
            for (rowIndex = 0; rowIndex < mCount; rowIndex++) {
                mTallyRows[rowIndex].StartSlideOutLeft();
                mTallyRows[rowIndex].mIsRankShown = 1;
                mTallyRows[rowIndex].RefreshRank(mIndices);
            }
            mStepTimer = FRAMES_PER_SECOND / 2;
            mStep = TALLY_SCREEN_STEP_COUNT_DOWN_MOVE_BANNER;
            break;
        case TALLY_SCREEN_STEP_COUNT_DOWN_MOVE_BANNER:
            mStepTimer = mStepTimer - 1;
            if (mStepTimer == 0) {
                mStep = TALLY_SCREEN_STEP_MOVE_BANNER;
            }
            break;
        case TALLY_SCREEN_STEP_MOVE_BANNER:
            if (mBannerKind == TALLY_SCREEN_BANNER_KIND_MOVE_UP) {
                mBannerPosY = mBannerPosY - 3;
                if (mBannerPosY <= -24) {
                    mBannerKind = TALLY_SCREEN_BANNER_KIND_MOVE_DOWN;
                }
            } else if (mBannerPosY < 16) {
                mBannerPosY = mBannerPosY + 3;
                if (mBannerPosY >= 16) {
                    mBannerPosY = 16;
                    mStepTimer = FRAMES_PER_SECOND / 2;
                    mStep = TALLY_SCREEN_STEP_COUNT_DOWN_SLIDE_IN;
                }
            }
            break;
        case TALLY_SCREEN_STEP_COUNT_DOWN_SLIDE_IN:
            mStepTimer = mStepTimer - 1;
            if (mStepTimer == 0) {
                mIndex = mCount - 1;
                mTallyRows[gPlayerByOrder[mIndex]].StartSlideInFromRight(mIndices);
                mStep = TALLY_SCREEN_STEP_SLIDE_IN_FROM_RIGHT;
            }
            break;
        case TALLY_SCREEN_STEP_SLIDE_IN_FROM_RIGHT:
            for (rowIndex = 0; rowIndex < mCount; rowIndex++) {
                if (mTallyRows[rowIndex].IsAtSlideTarget() == 0) {
                    isUnfinished = TRUE;
                }
            }
            if (isUnfinished != 0) {
                break;
            }
            mIndex = mIndex - 1;
            if (mIndex == 255) {
                for (rowIndex = 0; rowIndex < mCount; rowIndex++) {
                    mTallyRows[rowIndex].mIsRankShown = 1;
                }
                mStep = TALLY_SCREEN_STEP_DONE;
            } else {
                mTallyRows[gPlayerByOrder[mIndex]].StartSlideInFromRight(mIndices);
            }
            break;
        case TALLY_SCREEN_STEP_DONE:
            return TRUE;
    }
    return FALSE;
}

void TallyScreen::RefreshChoiceIndex() {
    s8 candidates[4] = {-1, -1, -1, -1};
    s32 foundCount = 0;
    s32 candidateCount = 0;
    s32 groupCode = 3;
    s32 playerIndex;
    s8 *candidatePtr = candidates;
    s32 count = mCount;
    do {
        for (playerIndex = 0; playerIndex < count; playerIndex++) {
            if (groupCode == gPlayerRanks[(u8) playerIndex]) {
                *candidatePtr++ = playerIndex;
                candidateCount++;
                foundCount++;
            }
        }
        groupCode--;
    } while (foundCount == 0);
    if (candidateCount <= 1) {
        mChoiceIndex = candidates[0];
    } else {
        mChoiceIndex = candidates[(AdvanceRandomAndSetCaller() >> 16) % candidateCount];
    }
    SetChoiceIndex(mChoiceIndex);
}

void TallyScreen::LoadBackground() {
    s32 matrixScale;
    s32 isSubScreen;
    if (gPlayerRanks[gOwnParticipantIndex] == 0) {
        LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON04_NSC_BIN, G2_GetBG2ScrPtr());
        LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON04_NSC_BIN, G2S_GetBG2ScrPtr());
        matrixScale = 0x10000;
        if (mTopTieCount == 3) {
            LoadCompressedFileInto(FILE_MG_MENU_COMMON_US_D_2D_MGVS_BG_CONGRATULATION_NCG_BIN, G2S_GetBG3CharPtr());
            LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER_MESSAGE02_NSC_BIN, G2S_GetBG3ScrPtr());
            mBackgroundPosY = 61;
            isSubScreen = 1;
        } else {
            LoadCompressedFileInto(FILE_MG_MENU_COMMON_US_D_2D_MGVS_BG_CONGRATULATION_NCG_BIN, G2_GetBG3CharPtr());
            LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER_MESSAGE02_NSC_BIN, G2_GetBG3ScrPtr());
            isSubScreen = 0;
            if (mTopTieCount == 2) {
                mBackgroundPosY = -19;
            } else {
                mBackgroundPosY = -3;
            }
        }
    } else {
        LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN, G2_GetBG2ScrPtr());
        LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN, G2S_GetBG2ScrPtr());
        matrixScale = 0x1000;
        if (mTopTieCount == 3) {
            LoadCompressedFileInto(FILE_MG_MENU_COMMON_US_D_2D_MGVS_BG_YOU_LOSE_NCG_BIN, G2S_GetBG3CharPtr());
            LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER_MESSAGE03_NSC_BIN, G2S_GetBG3ScrPtr());
            mBackgroundPosY = 61;
            isSubScreen = 1;
        } else {
            LoadCompressedFileInto(FILE_MG_MENU_COMMON_US_D_2D_MGVS_BG_YOU_LOSE_NCG_BIN, G2_GetBG3CharPtr());
            LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER_MESSAGE03_NSC_BIN, G2_GetBG3ScrPtr());
            isSubScreen = 0;
            if (mTopTieCount == 2) {
                mBackgroundPosY = -19;
            } else {
                mBackgroundPosY = -3;
            }
        }
        mIsSubScreen = isSubScreen;
        mUnk_c3c = 0;
        mTargetFixedY = mBackgroundPosY << 12;
        mUnk_c34 = mUnk_c3c;
        mFixedY = (mBackgroundPosY + 160) << 12;
        mFixedYPerCall = 0;
        mMaxSpeed = 0x8000;
        mBackgroundPosY = mBackgroundPosY + 160;
    }
    mBackgroundMatrix.mElements[0] = MUL_FIXED12_ROUNDED(FX_SinCosTable_[1], matrixScale);
    mBackgroundMatrix.mElements[1] = MUL_FIXED12_ROUNDED(FX_SinCosTable_[0], matrixScale);
    mBackgroundMatrix.mElements[2] = -mBackgroundMatrix.mElements[1];
    mBackgroundMatrix.mElements[3] = mBackgroundMatrix.mElements[0];
    gBackgroundAffineWriter.ResetBackgroundAffine(&mBackgroundMatrix, 128, 152, 0, mBackgroundPosY, isSubScreen);
}

void TallyScreen::UpdateBackground() {
    if (gPlayerRanks[gOwnParticipantIndex] == 0) {
        gBackgroundAffineWriter.UpdateScalePulse();
        return;
    }
    if (mMaxSpeed == 0) {
        return;
    }
    mFixedYPerCall = mFixedYPerCall + 0x800;
    if (mFixedYPerCall >= mMaxSpeed) {
        mFixedYPerCall = mMaxSpeed;
    }
    mFixedY = mFixedY - mFixedYPerCall;
    if (mFixedY <= mTargetFixedY) {
        mFixedY = mTargetFixedY;
        mMaxSpeed = mMaxSpeed >> 1;
        if (mMaxSpeed == 0x1000) {
            mMaxSpeed = 0;
        } else {
            mFixedYPerCall = -(mFixedYPerCall >> 1);
        }
    }
    gBackgroundAffineWriter.ResetBackgroundAffine(&mBackgroundMatrix, 128, 152, 0, mFixedY >> 12, mIsSubScreen);
}

TallyRow::TallyRow() {}

TallyRow::~TallyRow() {}

void TallyRow::InitTallyRow(s32 playerIndex, s32 rank, s32 count, s32 remaining, u8 *orderTable, u8 isAllTied) {
    s32 orderIndex;
    for (orderIndex = 0; playerIndex != orderTable[orderIndex]; orderIndex++) {
    }
    mIndex = playerIndex;
    mOamListKind = 1;
    mIsAllTied = isAllTied;
    if (mIsAllTied != 0) {
        mIsRankShown = 0;
    } else {
        mIsRankShown = 1;
    }
    mIsRemainingShown = 0;
    mCount = count;
    mCountRemaining = remaining;
    mIsRankAbove = 0;
    s32 lastIndex = gPresentParticipantCount - 1;
    if (rank > lastIndex) {
        mRank = lastIndex;
    } else {
        mRank = rank;
    }
    if (playerIndex == gOwnParticipantIndex) {
        mIsOwnPlayer = 1;
    } else {
        mIsOwnPlayer = 0;
    }
    mCycle = 0;
    mSoundHandle = 0;
    InitMovingWidget(0, 384, (u8) (orderIndex * gSpacingY[lastIndex] + gOffsetY[lastIndex]), 0, 0);
    ParticipantInfo *slotRecord = &gParticipantInfos[playerIndex];
    if (slotRecord->mIsFilled == 0) {
        slotRecord = NULL;
    }
    slotRecord->RenderTextToObjVram(2, playerIndex, 0, 0);
}

void TallyRow::DrawItem() {
    s32 upperField;
    s32 countValue = mCount;
    BOOL hasHundreds = FALSE;
    if (mOamListKind == TALLY_ROW_OAM_LIST_KIND_HIDDEN) {
        return;
    }
    if (mIsOwnPlayer != 0) {
        mCycle++;
        if (mCycle >= 60) {
            mCycle = 0;
        }
        if (mCycle >= 36) {
            upperField = 5;
        } else {
            upperField = 6;
        }
    } else {
        upperField = -1;
    }
    if (mOamListKind == 1) {
        if (mIsRankShown != 0) {
            s32 rankColumn;
            s32 rankRow;
            if (mIsRankAbove == 0) {
                rankColumn = mPosX - 88;
                rankRow = mPosY + 8;
            } else {
                rankColumn = 128;
                rankRow = mPosY - 32;
            }
            AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[mRank + 0x35], rankColumn, rankRow, -1, 1, 0x1000,
                                           0x1000, 0, -1);
        }
        if (countValue >= 100) {
            AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[countValue / 100 + 4], mPosX + 60, mPosY + 4, -1, 1,
                                           0x1000, 0x1000, 0, -1);
            countValue = countValue % 100;
            hasHundreds = TRUE;
        }
        if (hasHundreds != 0 || countValue >= 10) {
            AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[countValue / 10 + 4], mPosX + 68, mPosY + 4, -1, 1,
                                           0x1000, 0x1000, 0, -1);
        }
        AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[countValue % 10 + 4], mPosX + 76, mPosY + 4, -1, 1,
                                       0x1000, 0x1000, 0, -1);
        if (mIsRemainingShown == 1) {
            s32 remainingValue = mCountRemaining;
            AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[47], mPosX + 96, mPosY + 4, -1, 1, 0x1000, 0x1000, 0,
                                           -1);
            BOOL hasRemainingHundreds = FALSE;
            if (remainingValue >= 100) {
                AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[remainingValue / 100 + 24], mPosX + 104,
                                               mPosY + 4, -1, 1, 0x1000, 0x1000, 0, -1);
                remainingValue = remainingValue % 100;
                hasRemainingHundreds = TRUE;
            }
            if (hasRemainingHundreds != 0 || remainingValue >= 10) {
                AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[remainingValue / 10 + 24], mPosX + 112,
                                               mPosY + 4, -1, 1, 0x1000, 0x1000, 0, -1);
                remainingValue = remainingValue % 10;
            }
            AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[remainingValue % 10 + 24], mPosX + 120, mPosY + 4,
                                           -1, 1, 0x1000, 0x1000, 0, -1);
        }
        AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[mIndex + 0xd3], mPosX, mPosY, -1, 1, 0x1000, 0x1000, 0,
                                       -1);
        AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[mIndex], mPosX, mPosY, upperField, 1, 0x1000, 0x1000, 0,
                                       -1);
        return;
    }
    if (mIsRankShown != 0) {
        s32 rankColumn;
        s32 rankRow;
        if (mIsRankAbove == 0) {
            rankColumn = mPosX - 88;
            rankRow = mPosY + 8;
        } else {
            rankColumn = 128;
            rankRow = mPosY - 24;
        }
        AddOamEntriesToSecondList(gOamSourceEntryTable[mRank + 0x35], rankColumn, rankRow);
    }
    if (countValue >= 100) {
        AddOamEntriesToSecondList(gOamSourceEntryTable[countValue / 100 + 4], mPosX + 60, mPosY + 4);
        countValue = countValue % 100;
        hasHundreds = TRUE;
    }
    if (hasHundreds != 0 || countValue >= 10) {
        AddOamEntriesToSecondList(gOamSourceEntryTable[countValue / 10 + 4], mPosX + 68, mPosY + 4);
        countValue = countValue % 10;
    }
    AddOamEntriesToSecondList(gOamSourceEntryTable[countValue % 10 + 4], mPosX + 76, mPosY + 4);
    AddOamEntriesToSecondList(gOamSourceEntryTable[mIndex + 0xd3], mPosX, mPosY);
    AddOamEntriesToSecondListEx(gOamSourceEntryTable[mIndex], mPosX, mPosY, upperField, -1);
}

void TallyRow::AddOneRemainingToCount() {
    if (mCountRemaining == 0) {
        return;
    }
    gPlayerCounts[mIndex & 0xff]++;
    mCount++;
    mCountRemaining--;
    if (mRank == 0) {
        mSoundHandle = StartOrRenewEntryId(mSoundHandle, 1, 136, 0);
    }
}

void TallyRow::StartSlideToCenter() {
    s32 row = mPosY;
    mSlideTarget.mX = 0x80000;
    mSlideTarget.mY = row << 12;
    PlaneVector targetPos;
    targetPos.mX = mSlideTarget.mX;
    targetPos.mY = mSlideTarget.mY;
    StartEasedMove(&targetPos, 0x10000);
}

void TallyRow::StartSlideOutLeft() {
    s32 row = mPosY;
    mSlideTarget.mX = -0x80000;
    mSlideTarget.mY = row << 12;
    PlaneVector targetPos;
    targetPos.mX = mSlideTarget.mX;
    targetPos.mY = mSlideTarget.mY;
    StartLinearMove(&targetPos, 0x10000);
}

void TallyRow::StartSlideToOrderColumn() {
    u8 orderIndex;
    for (orderIndex = 0; mIndex != gPlayerByOrder[orderIndex]; orderIndex++) {
    }
    s32 row = mPosY;
    mSlideTarget.mX = (orderIndex * 12 + 120) << 12;
    mSlideTarget.mY = row << 12;
    PlaneVector targetPos;
    targetPos.mX = mSlideTarget.mX;
    targetPos.mY = mSlideTarget.mY;
    StartLinearMove(&targetPos, 0x10000);
}

void TallyRow::StartSlideInFromRight(u8 *orderTable) {
    s32 orderIndex;
    s32 playerIndex = mIndex;
    for (orderIndex = 0; playerIndex != orderTable[orderIndex]; orderIndex++) {
    }
    s32 y;
    y = orderIndex * gSpacingY[gPresentParticipantCount - 1] + gOffsetY[gPresentParticipantCount - 1];
    mPosX = 384;
    mPosY = y;
    y = mPosY;
    mSlideTarget.SetXY(0x80000, y << 12);
    PlaneVector targetPos(mSlideTarget);
    StartEasedMove(&targetPos, 0x10000);
}

BOOL TallyRow::IsAtSlideTarget() {
    if (mSlideTarget.mX == (mPosX << 12) && mSlideTarget.mY == (mPosY << 12)) {
        return TRUE;
    }
    return FALSE;
}

void TallyRow::RefreshRank(u8 *orderTable) {
    s32 orderIndex;
    s32 playerIndex = mIndex;
    for (orderIndex = 0; playerIndex != orderTable[orderIndex]; orderIndex++) {
    }
    s32 rank = gPlayerRanks[playerIndex & 0xff];
    s32 lastIndex = gPresentParticipantCount - 1;
    if (rank >= lastIndex) {
        mRank = lastIndex;
    } else {
        mRank = rank;
    }
}

void TallyRow::ResetForRankDisplay(s32 row, s32 oamListKind, s32 isRankAbove) {
    InitMovingWidget(0, 128, row, 0, 0);
    mOamListKind = oamListKind;
    mIsRankShown = 1;
    mIsRankAbove = isRankAbove;
}

ContinueButton::ContinueButton() {}

ContinueButton::~ContinueButton() {}

void ContinueButton::ResetContinueButton() {
    mIsChoiceOwnIndex = IsChoiceOwnIndex();
    InitMovingWidget(1, -128, 40, 80, 32);
}

BOOL ContinueButton::TryTakeContinuePress(s32 slotIndex) {
    BOOL isTaken = TryTakePressUnlessMoving(slotIndex);
    if (isTaken != 0) {
        ShowAlternateImageOrFlip();
        mIsEnabled = 0;
    }
    return isTaken;
}

void ContinueButton::DrawItem() {
    AddOamEntriesToSecondList(
        gOamSourceEntryTable[gContinueButtonImageIndices[mIsChoiceOwnIndex == 0] + mIsAlternateImage], mPosX, mPosY);
}

ExitButton::ExitButton() {}

ExitButton::~ExitButton() {}

void ExitButton::ResetExitButton() {
    mIsChoiceOwnIndex = IsChoiceOwnIndex();
    InitMovingWidget(1, 384, 112, 80, 32);
}

BOOL ExitButton::TryTakeExitPress(s32 slotIndex) {
    BOOL isTaken = TryTakePressUnlessMoving(slotIndex);
    if (isTaken != 0) {
        ShowAlternateImageOrFlip();
        mIsEnabled = 0;
    }
    return isTaken;
}

void ExitButton::DrawItem() {
    AddOamEntriesToSecondList(gOamSourceEntryTable[gExitButtonImageIndices[mIsChoiceOwnIndex == 0] + mIsAlternateImage],
                              mPosX, mPosY);
}

BOOL BackgroundAffineWriter::TryContinueVBlankWrite() {
    if (mIsSubScreen != 0) {
        G2x_SetBGyAffine_(&reg_G2S_DB_BG3PA, mMatrix.mElements, mCenterX, mCenterY, mScrollX, mScrollY);
    } else {
        G2x_SetBGyAffine_(&reg_G2_BG3PA, mMatrix.mElements, mCenterX, mCenterY, mScrollX, mScrollY);
    }
    return TRUE;
}

void BackgroundAffineWriter::ResetBackgroundAffine(MtxFx22 *matrix, s32 centerX, s32 centerY, s32 scrollX, s32 scrollY,
                                                   s32 isSubScreen) {
    mMatrix = *matrix;
    mCenterX = centerX;
    mCenterY = centerY;
    mScrollX = scrollX;
    mScrollY = scrollY;
    mIsSubScreen = isSubScreen;
    mDirection = 0;
    mAmplitude = 0x8000;
    mAmplitudePerCall = 0x800;
    mDirection = 1;
}

void BackgroundAffineWriter::UpdateScalePulse() {
    if (mDirection == 0) {
        mAmplitude = mAmplitude + mAmplitudePerCall;
        if (mAmplitude >= gAmplitudeByDirection[mDirection]) {
            mAmplitude = gAmplitudeByDirection[mDirection];
            mDirection = 1;
        }
    } else {
        mAmplitude = mAmplitude - mAmplitudePerCall;
        if (mAmplitude <= gAmplitudeByDirection[mDirection]) {
            mAmplitude = gAmplitudeByDirection[mDirection];
            mAmplitudePerCall = 64;
            mDirection = 0;
        }
    }
    mMatrix.mElements[0] = MUL_FIXED12_ROUNDED(FX_SinCosTable_[1], mAmplitude);
    mMatrix.mElements[1] = MUL_FIXED12_ROUNDED(FX_SinCosTable_[0], mAmplitude);
    mMatrix.mElements[2] = -mMatrix.mElements[1];
    mMatrix.mElements[3] = mMatrix.mElements[0];
}

const s32 gRankSoundIds[4] = {0x8a, 0x8b, 0x8c, 0x8d};

u8 gSpacingY[4] = {0x00, 0x40, 0x30, 0x28};

const s16 gTiedRowPositions[16] = {0x60, 0, 0, 0, 0x38, 0x68, 0, 0, 0x30, 0x58, 0x80, 0, 0x30, 0x58, 0x80, 0xa8};

s32 gAmplitudeByDirection[2] = {0x1400, 0x1000};

const s16 gLowerRowPositions[16] = {0, 0, 0, 0, 0, 0x60, 0, 0, 0, 0x88, 0x38, 0, 0, 0x90, 0x58, 0x20};

u8 gExitButtonImageIndices[2] = {0x8c, 0xc9};

u8 gOffsetY[4] = {0x00, 0x48, 0x3c, 0x30};

ProcessKind gTallyScreenKind = {CreateTallyScreen, 0x14f, 0x14f};

u8 gContinueButtonImageIndices[2] = {0x8a, 0xc7};

BackgroundAffineWriter gBackgroundAffineWriter;

s32 gUnreadFourWordTable[4];
