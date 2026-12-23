#include "coop.h"  // PORT: coop
#include "autoload_3/course_node_bits.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "autoload_3/sound_player_state_and_kind_records.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "ov000/course_scene.h"
#include "fixed12.h"
#include "main/smoothed_value.h"
#include "main/screen_transition_process.h"
#include "main/frame_counter.h"
#include "registers.h"
#include "ov000/selection_rows.h"
#include "ov000/sub_screen.h"
#include "ov010/common.h"
#include "main/second_startup_screen.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/model_render.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "ov000/reactive_object.h"
#include "ov000/tile_map_view_ov000.h"
#include "wireless_system_commands.h"
#include "ov000/world_object.h"
#include "main/slot_players.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "ov011/common.h"
#include "ov052/file_table_slot8_oam_entries.h"
#include "ov054/counter_digit_gauge_cell_oam_entries.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "main/sub_screen_animation.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/remembered_game_state.h"
#include "main/screen_transition.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "main/connection_callback_queue.h"
#include "main/sound_requests.h"
#include "texture_vram_key_and_range_save.h"
#include "main/rect_records.h"
#include "main/course_table.h"
#include "ov000/collider.h"
#include "ov000/tile_contact_find.h"
#include "ov000/tile_map_view_display_layers.h"
#include "heap_block_free_and_resize.h"
#include "vram_bank_display_setup_4.h"
#include "main/input_repeat.h"
#include "autoload_3/sleep_and_startup_state.h"
#include "timing.h"
#include "ov052/two_player_course_intro_screen.h"
#include "sequence_archive_slot_control.h"
#include "main/sound_ids.h"

static inline BOOL IsConnectionStateActiveNotNopHandler(u8 connectionState) {
    return connectionState != 0 && connectionState != 9 && connectionState != 8;
}

static inline BOOL IsConnectionActiveForInit() {
    return gConnectionState != 0 && gConnectionState != CONNECTION_STATE_SHUT_DOWN;
}

static inline BOOL IsConnectionActiveNotNopHandlerForInit() {
    return IsConnectionActiveForInit() && gConnectionState != CONNECTION_STATE_NOP_HANDLER;
}

static inline BOOL IsConnectionActiveForPause() {
    return gConnectionState != 0 && gConnectionState != CONNECTION_STATE_SHUT_DOWN;
}

static inline BOOL IsConnectionActiveNotNopHandlerForPause() {
    return IsConnectionActiveForPause() && gConnectionState != CONNECTION_STATE_NOP_HANDLER;
}

static inline BOOL IsLinkSessionKindNonZero(s32 linkSessionKind) {
    return linkSessionKind != 0;
}

CourseScene *CreateCourseScene(void) {
    return new CourseScene;
}

void CourseScene::DrawCounters() {
    if (gIsObjectRequestLocked != 0) {
        return;
    }
    BOOL isLinkSession = gLinkSessionKind != 0;
    if (isLinkSession) {
        AddMainOamEntriesAtEntryPos(10, gLinkSessionCounterEntries, 0, 0, 0, 0, 0, NULL, 0, 0, 0);
        return;
    }
    if (!(gSceneStateFlags & 0x20)) {
        if (gCourseSceneFlags & COURSE_SCENE_FLAG_COUNTER_OFFSET) {
            if (mCounterOffset > -20) {
                mCounterOffset -= 2;
            }
        } else {
            if (mCounterOffset < 0) {
                mCounterOffset += 2;
            }
        }
        AddMainOamEntriesAtEntryPos(0, gCoinDigitEntries, 0, 0, 0, 0, 0, NULL, 0, 0, mCounterOffset);
        AddMainOamEntriesAtEntryPos(1, gSecondsDigitEntries, 0, 0, 0, 0, 0, NULL, 0, 0, mCounterOffset);
        return;
    }
    if (gNodeKind != 23) {
        return;
    }
    s32 entryIndex;
    OamSourceEntry *entries;
    if (gSaveCache.mProgressFlags & PROGRESS_FLAG_SKIP_DISPLAYED_VALUE_COUNT) {
        entryIndex = 6;
        entries = gCourseValueSkipCountEntries;
    } else if (mDisplayedValue < 100) {
        entries = gCourseValueTwoDigitEntries;
        entryIndex = 2;
    } else {
        entries = gCourseValueThreeDigitEntries;
        entryIndex = 2;
    }
    AddMainOamEntriesAtEntryPos(entryIndex, entries, 0, 0, 0, 0, 0, NULL, 0, 0, 0);
    if (entryIndex != 2) {
        return;
    }
    s16 angleDistance = (s16) (mPulseAngle + 0xffff1bcc);
    if (angleDistance < 0) {
        angleDistance = -angleDistance;
    }
    if (angleDistance > 0xccc || gMenuNumberPageIsOptionsLayout != 0) {
        mPulseAngle += 0xccc;
    } else {
        mPulseAngle = 0xe434;
    }
    s32 pulseHeight = (s32) (((s64) FX_SinIdx(mPulseAngle) * 0x260 + 0x800) >> 12) + 0x1180;
    mPulseScale.mX = pulseHeight;
    mPulseScale.mY = pulseHeight;
    AddMainOamEntriesAtEntryPos(5, &gCounterDigitEntryList12, 0, 0, 0, &mPulseScale, 0, NULL, 0, 0, 0);
}

void CourseScene::RefreshCounterDigits() {
    u32 coinCount = GetCoinCount(gCurrentSlot);
    BOOL isLinkSession = gLinkSessionKind != 0;
    if (isLinkSession) {
        WriteDecimalDigitTiles(gLinkSessionCounterEntries, gFileTableSlot8Tables0, coinCount, 1, 0);
        return;
    }
    if (!(gSceneStateFlags & 0x20)) {
        s32 seconds = (gTimeRemaining + 0xfff) >> 12;
        WriteDecimalDigitTiles(gCoinDigitEntries, gCounterDigitEntryLists, coinCount, 2, 0);
        WriteDecimalDigitTiles(gSecondsDigitEntries, gCounterDigitEntryLists, seconds, 3, 0);
        return;
    }
    if (gNodeKind != 23) {
        return;
    }
    if (gSaveCache.mProgressFlags & PROGRESS_FLAG_SKIP_DISPLAYED_VALUE_COUNT) {
        return;
    }
    s32 targetValue = ComputeTotalsDifference();
    if (mDisplayedValue > targetValue) {
        if (mDecrementTimer == 0) {
            mDisplayedValue -= 1;
            mDecrementTimer = 4;
        } else {
            mDecrementTimer -= 1;
            StartSoundId(SE_SYS_STAR_COIN_DEC, NULL);
        }
    }
    if (mDisplayedValue < 100) {
        WriteDecimalDigitTiles(gCourseValueTwoDigitEntries, gCourseValueDigitEntryLists, mDisplayedValue, 2, 2);
    } else {
        WriteDecimalDigitTiles(gCourseValueThreeDigitEntries, gCourseValueDigitEntryLists, mDisplayedValue, 3, 2);
    }
}

CourseScene::CourseScene() {
    mIsInitDone = 0;
    gFingerTargetPos.x = 0;
    gFingerTargetPos.y = 0;
    gFingerTargetPos.z = 0;
    gFingerBlockedBits = 0;
    gFingerTargetActive = 0;
}

s32 CourseScene::TryInitOnCreate() {
    gIsChorotankIntroActive = 0;
    if (mIsInitDone == 0) {
        gCourseSceneFlags = 0;
        BOOL isLinkSession = gLinkSessionKind != 0;
        if (isLinkSession) {
            InitUpperFileIdSetup();
        } else {
            InitCourseSetup();
        }
        mState = COURSE_SCENE_STATE_START;
        if (!TryCreateFittedHeap(0x60, gProcessHeap)) {
            return 0;
        }
        if (IsConnectionActiveNotNopHandlerForInit()) {
            SetOwnSyncBitWrapper(0);
        }
        gSoundRequestBlockFlags = 0;
        mIsInitDone = 1;
    }
    if (IsConnectionActiveNotNopHandlerForInit()) {
        if (DoesAllHaveSyncBitWrapper(0) == 0) {
            return -1;
        }
    }
    ClearOwnSyncBitWrapper(0);
    BOOL hasLinkSessionKind = gLinkSessionKind != 0;
    if (hasLinkSessionKind) {
        ResetCourseFrameCounters();
        mObjPaletteIndex = 8;
    }
    gIsExecuteHoldActive = 0;
    StartSubBgScrollWrites();
    return 1;
}

void InitMainScreenVram(void) {
    reg_GX_POWCNT = (reg_GX_POWCNT & 0xfffffdf1) | 0x20e;
    ClearFlagsAndTimers();
    ResetCourseFrameCounters();
    SetRandomSeed(&gCountedRandomState, gRandomSeed);
    BOOL isLinkSession = gLinkSessionKind != 0;
    if (!isLinkSession) {
        GX_ResetBankForBG();
        GX_ResetBankForOBJ();
        GX_ResetBankForBGExtPltt();
        GX_ResetBankForOBJExtPltt();
        GX_ResetBankForTex();
        GX_ResetBankForTexPltt();
        GX_ResetBankForClearImage();
        GX_ResetBankForSubBG();
        GX_ResetBankForSubOBJ();
        GX_ResetBankForSubBGExtPltt();
        GX_ResetBankForSubOBJExtPltt();
    }
    GX_SetBankForTex(6);
    GX_SetBankForBG(8);
    GX_SetBankForTexPltt(0x10);
    GX_SetBankForOBJ(1);
    GX_SetBankForBGExtPltt(0x40);
    GX_SetBankForOBJExtPltt(0x20);
    reg_G2_BG0CNT &= ~0x40;
    reg_G2_BG1CNT &= ~0x40;
    reg_G2_BG2CNT &= ~0x40;
    reg_G2_BG3CNT &= ~0x40;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x200010;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffbfff9f) | 0x20;
    NNS_GfdInitFrmTexVramManager(2, 1);
    NNS_GfdInitFrmPlttVramManager(0x10000, 1);
    gFadeOutRequestedSlotBits = 0;
    ResetPointValues();
    gUnreadEntranceSlotMask = 0;
    gIsAlternateFileSlotsActive = 0;
}

void LoadCourseTablesAndPathsIfLinked(void) {
    LoadAndSetupCourseTables(gCurrentFlatItemIndex, 1);
    BOOL isLinkSession = gLinkSessionKind != 0;
    if (isLinkSession) {
        ResetPathProgress();
        RefreshPathLengths();
        RefreshPathOffsetsAndTotal();
    }
}

BOOL CourseScene::TryCreateModelsOrLocateTexture() {
    return ForwardToTransientPoolNop() != 0;
}

s32 CourseScene::Release() {
    if (gIsObjectRequestLocked != 0) {
        gObjectRequestBits = 2;
    }
    gExecuteBlockedMask = 0;
    gDrawBlockedMask = 0;
    gTileMapViewEnabled = 1;
    gTileMapViewVisible = 1;
    gWrapMask = -1;
    gWrapMaskAtLevel2 = -1;
    gWrapLevel = 0;
    SetWrapLevel(0);
    InitOverlapFuncs(0);
    SetHandler(0);
    SetFindContactFuncsByWrapLevel(0);
    gFrameHook = NULL;
    reg_GX_POWCNT |= 0x8000;
    StopAllSeqArcSlots(0);
    if ((u8) (gObjectRequestBits & 2)) {
        StopSeqAndClearRequest(0);
    }
    NopReleaseG3d();
    ReleaseKindModelsInPool();
    u16 requestedKind = gRequestedKind;
    gFadeInBlendPlane1 = 1;
    gFadeInBlendPlane2 = 62;
    gFadeInBlendEv1 = 16;
    gFadeInBlendEv2 = 16;
    if (requestedKind == 9) {
        CopyGameCountersToCache();
    }
    BOOL isLinkSession = gLinkSessionKind != 0;
    if (isLinkSession) {
        ReleaseAlternateFilesAndResetTempo();
        if (mExitRequested != 0) {
            ReleaseAllSlotFilesInBothSets();
            ReleaseMainScreenOverlaysAndFiles();
            gAreMainScreenOverlaysLoaded = FALSE;
        }
    } else {
        ReleaseFilesAndCombineCourseBits();
        if (mUnk_6410 != gSaveCache.mUnk_38) {
            gSceneStateFlags |= 0x10;
        }
    }
    StopSubBgScrollWrites();
    BOOL hasLinkSessionKind = gLinkSessionKind != 0;
    if (hasLinkSessionKind) {
        UnloadEntryArchiveSlot();
    }
    gSleepFlags &= ~0x80;
    return TRUE;
}

void NopCourseScene(void) {}

void CourseScene::NotifyEndRequested() {}

s32 CourseScene::DrawObject() {
    RefreshZoomAndFourMatrices();
    DrawEmitterManagers();
    mSubScreen.DrawSubScreen();
    gUnreadCoinBits = 0;
    (this->*gCourseSceneDrawHandlers[mState])();
    GetCurrentSlotObject();
    DrawProjectilePool();
    DrawModelProjectilePool();
    if (!((u8) (gScreenTransitionHolder.mScreenTransition.mLevelFlags[gCurrentSlot] &
                SCREEN_TRANSITION_FLAGS_BUSY_OR_ENDED))) {
        DrawCounters();
    }
    return TRUE;
}

void CourseScene::NopStateHandler() {}

void CourseScene::DrawPauseMenu() {
    if (gIsObjectRequestLocked != 0) {
        return;
    }
    BOOL isLinkSession = gLinkSessionKind != 0;
    s32 panelShown = 0;
    if (isLinkSession) {
        if (mMenuScale == 0x1000) {
            u8 menuPage = gMenuPage;
            s32 panelKind = gLinkPausePanelByPage[menuPage].mPanelKind;
            u8 cursorRow = gMenuCursorRow;
            if (gLinkPausePanelByPage[menuPage].mUsesChoiceIndex != 0) {
                cursorRow = gMenuChoiceIndex;
            }
            DrawChoicePanelByKind(this, panelKind, cursorRow);
        }
        panelShown = 1;
    } else {
        u8 menuPage = gMenuPage;
        s32 panelKind = gPausePanelByPage[menuPage].mPanelKind;
        if (panelKind != 4) {
            u8 cursorRow = gMenuCursorRow;
            if (gPausePanelByPage[menuPage].mUsesChoiceIndex != 0) {
                cursorRow = gMenuChoiceIndex;
            }
            if (mMenuScale == 0x1000) {
                DrawChoicePanelByKind(this, panelKind, cursorRow);
            }
            panelShown = 1;
        }
    }
    if (panelShown == 0) {
        return;
    }
    if (mMenuScale == 0) {
        return;
    }
    PlaneVector scale;
    scale.mX = mMenuScale;
    scale.mY = mMenuScale;
    AddShiftedOamTableWithScale(0, 0, &scale);
}

s32 CourseScene::AdvanceOnExecute() {
    gCourseSceneFrames += 1;
    (this->*gCourseSceneAdvanceHandlers[mState])();
    RefreshCounterDigits();
    mSubScreen.AdvanceSubScreen();
    return TRUE;
}

void CourseScene::AdvanceStartState() {
    if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingIn() != 0) {
        gScreenTransitionHolder.mScreenTransition.mShapeIndex[0] = GetShapeIndexForCharacter(GetSlotCharacter(0));
        gScreenTransitionHolder.mScreenTransition.mShapeIndex[1] = GetShapeIndexForCharacter(GetSlotCharacter(1));
        mState = COURSE_SCENE_STATE_ACTIVE;
    }
    AdvanceActiveState();
}

void CourseScene::AdvanceActiveState() {
    u32 openRequested = 0;
    if (UpdateSlotInputBits()) {
        RequestObjectAndFadeOut(4, 0);
    }
    RefreshTouchState();
    for (s32 slotIndex = 0; slotIndex < 2; slotIndex++) {
        if (mInputClearPending[slotIndex] != 0) {
            mInputClearPending[slotIndex] = 0;
            gSlotPressedBits[slotIndex] = 0;
        }
    }
    AdvanceToonTable();
    if (!((u8) (gExecuteBlockedMask & 0x26))) {
        gCourseFrames += 1;
        UpdateProjectilePool();
        UpdateModelProjectilePool();
        UpdateFlagTimers();
        UpdateTransientPool();
        UpdateFrameCycles();
    }
    mEmitterManagers.AdvanceEmitterManagers();
    UpdateZoom();
    UpdateShakes();
    if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingIn() != 0) {
        if (gCourseEndFlags & COURSE_END_SLOT_BITS) {
            gTimeRemainingRoundedUp = (gTimeRemaining + 0xfff) >> 12;
            gGlobalReactionFlags |= 0x100;
            mStep = COURSE_SCENE_STEP_GROW_MENU;
            mState = COURSE_SCENE_STATE_COURSE_END;
        } else {
            {
                BOOL usesUpperFileIds = gLinkSessionKind != 0;
                if (usesUpperFileIds) {
                    BOOL speedUpMusic = FALSE;
                    s32 slotIndex;
                    for (slotIndex = 0; slotIndex < 2; slotIndex++) {
                        s32 goalCount = GetGoalCount();
                        if (goalCount - (s32) GetCollectedCoinCount(slotIndex) < 2 ||
                            GetSlotLivesRemaining(slotIndex) == 1) {
                            speedUpMusic = TRUE;
                            break;
                        }
                    }
                    if (speedUpMusic) {
                        TrySetTempoRatio(0x166);
                    } else {
                        TrySetTempoRatio(0x100);
                    }
                } else {
                    if (gTimeRemaining != 0) {
                        if (gTimeRemainingGateFlags == 0) {
                            gTimeRemaining -= 0x5c;
                            if (gTimeRemaining <= 0) {
                                gTimeRemaining = 0;
                                gCourseGateFlags |= 4;
                            } else if (((gTimeRemaining + 0xfff) >> 12) <= 100) {
                                if (gTempoRatio != 0x166) {
                                    TrySetTempoRatio(0x166);
                                    StartSoundId(SE_SYS_HURRY_UP, NULL);
                                }
                            }
                        }
                    }
                }
            }
            AdvanceEntryObjects();
            {
                BOOL isFlagWordZero = gCourseGateFlags == 0;
                if (isFlagWordZero) {
                    if (gTileMapView->UpdateStuckWatch()) {
                        gMenuChoiceIndex = 1;
                        gMenuPage = COURSE_MENU_PAGE_CONFIRM_ONLY_SECOND;
                        CreateLinesCanvasIfLayoutChanged(15, 0, gMessageFile);
                        gMenuIsPagePreselected = 1;
                    }
                    if (gMenuIsPagePreselected != 0) {
                        openRequested = 1;
                    } else if (mMenuRequested == 0) {
                        u32 slotIndex = 0;
                        while (slotIndex < GetSlotCount()) {
                            if (gParticipantInputBits[slotIndex].mPressedBits & DOWN_AND_PRESSED_BITS_START) {
                                mMenuSlot = slotIndex;
                                mMenuRequested = 1;
                                break;
                            }
                            slotIndex++;
                        }
                    }
                    if (mMenuRequested != 0) {
                        BOOL noFadeOutPending = gFadeOutRequestedSlotBits == 0;
                        if (noFadeOutPending) {
                            mMenuRequested = 0;
                            openRequested = 1;
                        }
                    }
                }
            }
            if (openRequested != 0) {
                if (gMenuIsPagePreselected == 0) {
                    SetCurrentSeqPaused(1);
                    StartSoundId(SE_SYS_PAUSE, NULL);
                }
                openRequested = 1;
                gMenuOpen = 1;
                coop_menu_player = mMenuSlot;  // PORT: coop
                gSoundRequestBlockFlags |= 2;
                gExecuteBlockedMask |= 0x80;
                mMenuScale = 0x1000;
                mStep = COURSE_SCENE_STEP_MENU_FULL_SIZE;
                mMenuInputEnabled = 0x3c;
                if (gMenuIsPagePreselected == 0) {
                    gMenuPage = 0;
                    CreateLinesCanvasForMenuPage();
                }
                gMenuCursorRow = 0;
                mCloseRequested = 0;
                mState = COURSE_SCENE_STATE_PAUSE_MENU;
            }
            if (gCourseSceneFlags & COURSE_SCENE_FLAG_MIRROR_START) {
                gCourseSceneFlags &= ~COURSE_SCENE_FLAG_MIRROR_START;
                gExecuteBlockedMask |= 0x2e;
            }
            if (gCourseSceneFlags & COURSE_SCENE_FLAG_MIRROR_END) {
                gCourseSceneFlags &= ~COURSE_SCENE_FLAG_MIRROR_END;
                gExecuteBlockedMask &= ~0x2e;
            }
            if (gCourseSceneFlags & 1) {
                gCourseSceneFlags &= ~1;
                gExecuteBlockedMask |= 0xc;
            }
            if (gCourseSceneFlags & 2) {
                gCourseSceneFlags &= ~2;
                gExecuteBlockedMask |= 0x60;
            }
            if (gCourseSceneFlags & 4) {
                gCourseSceneFlags &= ~4;
                gExecuteBlockedMask &= ~0xc;
            }
            if (gCourseSceneFlags & 8) {
                gCourseSceneFlags &= ~8;
                gExecuteBlockedMask &= ~0x60;
            }
            gGlobalReactionFlags &= ~0x1e;
            gKnockUpRectMasks[0] = 0;
            gKnockUpRectMasks[1] = 0;
            if (gCourseSceneFlags & COURSE_SCENE_FLAG_KNOCK_UP_FIRST_SLOT) {
                gCourseSceneFlags &= ~COURSE_SCENE_FLAG_KNOCK_UP_FIRST_SLOT;
                gGlobalReactionFlags |= 0xa;
                gKnockUpRectMasks[0] = gShakeKnockUpRectMasks[0];
            }
            if (gCourseSceneFlags & COURSE_SCENE_FLAG_KNOCK_UP_SECOND_SLOT) {
                gCourseSceneFlags &= ~COURSE_SCENE_FLAG_KNOCK_UP_SECOND_SLOT;
                gGlobalReactionFlags |= 0x14;
                gKnockUpRectMasks[1] = gShakeKnockUpRectMasks[1];
            }
            gNudgeKindBits = 0;
            gNudgeRectMask = 0;
            if (gCourseSceneFlags & COURSE_SCENE_FLAG_NUDGE_LIGHT) {
                gCourseSceneFlags &= ~COURSE_SCENE_FLAG_NUDGE_LIGHT;
                gNudgeKindBits |= REACTIVE_OBJECT_NUDGE_KIND_LIGHT;
                gNudgeRectMask = gShakeNudgeRectMask;
            }
            if (gCourseSceneFlags & COURSE_SCENE_FLAG_NUDGE_HEAVY) {
                gCourseSceneFlags &= ~COURSE_SCENE_FLAG_NUDGE_HEAVY;
                gNudgeKindBits |= REACTIVE_OBJECT_NUDGE_KIND_HEAVY;
                gNudgeRectMask = gShakeNudgeRectMask;
            }
        }
    }
end:
    if ((gSlotPressedBits[0] & 4) || (gSlotPressedBits[1] & 4)) {
        gUnreadPressToggle ^= 1;
    }
}

void CourseScene::AdvancePauseMenuState() {
    switch (mStep) {
        case COURSE_SCENE_STEP_GROW_MENU:
            mMenuScale += 0x200;
            if (mMenuScale >= 0x1000) {
                mMenuScale = 0x1000;
                mStep = COURSE_SCENE_STEP_MENU_FULL_SIZE;
            }
            break;
        case COURSE_SCENE_STEP_SHRINK_MENU:
            mMenuScale -= 0x200;
            if (mMenuScale <= 0) {
                mMenuScale = 0;
                gMenuOpen = 0;
                gSoundRequestBlockFlags &= ~2;
                gExecuteBlockedMask &= ~0x80;
                mState = COURSE_SCENE_STATE_ACTIVE;
                gCurrentLayoutId = -1;
            }
            break;
    }
    if (mMenuScale != 0x1000) {
        return;
    }
    if (mMenuInputEnabled != 0) {
        BOOL isLinkSession = gLinkSessionKind != 0;
        u8 menuPage = gMenuPage;
        if (isLinkSession) {
            switch (menuPage) {
                case 0: {
                    u16 repeatBits = gRepeatBits[mMenuSlot];
                    if (repeatBits & 0x80) {
                        if (gMenuCursorRow < 1) {
                            StartSoundId(SE_SYS_CURSOR, NULL);
                            gMenuCursorRow++;
                        }
                    } else if (repeatBits & 0x40) {
                        if (gMenuCursorRow != 0) {
                            StartSoundId(SE_SYS_CURSOR, NULL);
                            gMenuCursorRow--;
                        }
                    }
                    u16 pressedBits = gParticipantInputBits[mMenuSlot].mPressedBits;
                    if (pressedBits & 1) {
                        StartSoundId(SE_SYS_DECIDE, NULL);
                        if (gMenuCursorRow == 0) {
                            mCloseRequested = 1;
                        } else {
                            gMenuPage = 1;
                            gMenuChoiceIndex = 1;
                        }
                    } else if ((pressedBits & 8) || (pressedBits & 2)) {
                        mCloseRequested = 1;
                    }
                    break;
                }
                case 1: {
                    u16 repeatBits = gRepeatBits[mMenuSlot];
                    if (((repeatBits & 0x10) && gMenuChoiceIndex == 0) ||
                        ((repeatBits & 0x20) && gMenuChoiceIndex == 1)) {
                        StartSoundId(SE_SYS_CURSOR, NULL);
                        gMenuChoiceIndex ^= 1;
                    }
                    u16 pressedBits = gParticipantInputBits[mMenuSlot].mPressedBits;
                    if (pressedBits & 1) {
                        StartSoundId(SE_SYS_DECIDE, NULL);
                        if (gMenuChoiceIndex == 0) {
                            if (IsConnectionActiveNotNopHandlerForPause()) {
                                if (IsMultiBootParentInactive()) {
                                    if (ConnectionMB_IsMultiBootChild() == 0) {
                                        gButtonLayouts[0] = gSaveCache.mSlotIndexBlock.mButtonLayout;
                                    }
                                }
                                ShutDownConnection();
                            }
                            BOOL isMultibootChild =
                                SYSTEM_WORK_PTR->mWmBootBuf.mBootType == BOOT_INFO_BOOT_TYPE_MULTIBOOT_CHILD;
                            if (isMultibootChild) {
                                RunMessageScreen();
                            } else {
                                RequestFadeOutAndEnableSubScreen(4, 0);
                                mMenuInputEnabled = 0;
                                mExitRequested = 1;
                                return;
                            }
                        } else {
                            gMenuPage = 0;
                        }
                    } else if (pressedBits & 2) {
                        StartSoundId(SE_SYS_DECIDE, NULL);
                        gMenuPage = 0;
                    }
                    break;
                }
            }
        } else {
            switch (menuPage) {
                case 0: {
                    u16 repeatBits = gRepeatBits[gOwnParticipantInputIndex];  // PORT: coop, was 0
                    if (repeatBits & 0x80) {
                        if (gMenuCursorRow < 3) {
                            StartSoundId(SE_SYS_CURSOR, NULL);
                            gMenuCursorRow++;
                            if (gMenuCursorRow == 1) {
                                if (gMenuSecondRowEnabled == 0) {
                                    gMenuCursorRow++;
                                }
                            }
                        }
                    } else if (repeatBits & 0x40) {
                        if (gMenuCursorRow != 0) {
                            StartSoundId(SE_SYS_CURSOR, NULL);
                            gMenuCursorRow--;
                            if (gMenuCursorRow == 1) {
                                if (gMenuSecondRowEnabled == 0) {
                                    gMenuCursorRow--;
                                }
                            }
                        }
                    }
                    u16 pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
                    if (pressedBits & 1) {
                        if (gMenuCursorRow == 0) {
                            mCloseRequested = 1;
                        } else {
                            StartSoundId(SE_SYS_DECIDE, NULL);
                            if (gMenuCursorRow == 1) {
                                gMenuPage = 1;
                                gMenuChoiceIndex = 1;
                            } else if (gMenuCursorRow == 2) {
                                gMenuPage = COURSE_MENU_PAGE_WAIT_SUB_SCREEN;
                                gMenuChoiceIndex = 1;
                                gSubScreenStateBySlot[0] = 1;
                                StartScrollGrow();
                            } else if (gMenuCursorRow == 3) {
                                gMenuPage = COURSE_MENU_PAGE_FADE_OUT_SUB_SCREEN;
                                gMenuChoiceIndex = 1;
                            }
                        }
                    } else if ((pressedBits & 8) || (pressedBits & 2)) {
                        mCloseRequested = 1;
                    }
                    break;
                }
                case 1:
                case COURSE_MENU_PAGE_FADE_OUT_SUB_SCREEN: {
                    u16 repeatBits = gRepeatBits[gOwnParticipantInputIndex];  // PORT: coop, was 0
                    if (((repeatBits & 0x10) && gMenuChoiceIndex == 0) ||
                        ((repeatBits & 0x20) && gMenuChoiceIndex == 1)) {
                        StartSoundId(SE_SYS_CURSOR, NULL);
                        gMenuChoiceIndex ^= 1;
                    }
                    u16 pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
                    if (pressedBits & 1) {
                        StartSoundId(SE_SYS_DECIDE, NULL);
                        if (gMenuChoiceIndex == 0) {
                            if (gMenuPage == 1) {
                                RequestFadeOutByFlags(4);
                                mMenuInputEnabled = 0;
                                return;
                            } else if (gMenuPage == COURSE_MENU_PAGE_FADE_OUT_SUB_SCREEN) {
                                RequestFadeOutAndEnableSubScreen(4, 0);
                                mMenuInputEnabled = 0;
                                return;
                            } else {
                                return;
                            }
                        } else {
                            gMenuPage = 0;
                        }
                    } else if (pressedBits & 2) {
                        StartSoundId(SE_SYS_BACK, NULL);
                        gMenuPage = 0;
                    }
                    break;
                }
                case COURSE_MENU_PAGE_WAIT_SUB_SCREEN:
                    if (gSubScreenStateBySlot[0] == 0) {
                        gMenuPage = 0;
                    }
                    break;
                case COURSE_MENU_PAGE_TWO_CHOICE_FIRST:
                case COURSE_MENU_PAGE_TWO_CHOICE_SECOND:
                case COURSE_MENU_PAGE_TWO_CHOICE_THIRD:
                case COURSE_MENU_PAGE_TWO_CHOICE_FOURTH: {
                    u16 repeatBits = gRepeatBits[gOwnParticipantInputIndex];  // PORT: coop, was 0
                    if (((repeatBits & 0x10) && gMenuChoiceIndex == 0) ||
                        ((repeatBits & 0x20) && gMenuChoiceIndex == 1)) {
                        StartSoundId(SE_SYS_CURSOR, NULL);
                        gMenuChoiceIndex ^= 1;
                    }
                    u16 pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
                    if (pressedBits & 1) {
                        StartSoundId(SE_SYS_DECIDE, NULL);
                        if (gMenuChoiceIndex == 0) {
                            gMenuChoiceAccepted = 1;
                        } else {
                            gMenuChoiceAccepted = 0;
                        }
                        mCloseRequested = 1;
                    } else if (pressedBits & 2) {
                        StartSoundId(SE_SYS_BACK, NULL);
                        gMenuChoiceAccepted = 0;
                        mCloseRequested = 1;
                    }
                    break;
                }
                case COURSE_MENU_PAGE_CONFIRM_ONLY_FIRST:
                case COURSE_MENU_PAGE_CONFIRM_ONLY_SECOND:
                    if (gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & 1) {
                        StartSoundId(SE_SYS_DECIDE, NULL);
                        gMenuChoiceAccepted = 0;
                        mCloseRequested = 1;
                    }
                    break;
            }
        }
        if (menuPage != gMenuPage) {
            CreateLinesCanvasForMenuPage();
        }
    }
    if (mCloseRequested != 0) {
        u8 skipPauseSound = gMenuIsPagePreselected;
        gMenuNumberPageIsOptionsLayout = 0;
        if (skipPauseSound == 0) {
            SetCurrentSeqPaused(0);
            StartSoundId(SE_SYS_PAUSE, NULL);
        }
        gMenuIsPagePreselected = 0;
        mInputClearPending[mMenuSlot] = 1;
        coop_menu_player = 0;  // PORT: coop
        mMenuScale = 0;
        mStep = COURSE_SCENE_STEP_SHRINK_MENU;
        return;
    }
}

void CourseScene::AdvanceCourseEndState() {
    UpdateSlotInputBits();
    RefreshTouchState();
    gCourseFrames += 1;
    mEmitterManagers.AdvanceEmitterManagers();
    UpdateSlotKindsOrRemoveInPool();
    UpdateTransientPool();
    UpdateModelProjectilePool();
    UpdateZoom();
    UpdateShakes();
    AdvanceEntryObjects();
    s32 scaleLevel = (GetCurrentSlotObject())->ComputeScaleLevel();
    s32 zoomTarget = gScaleLevelParams[scaleLevel].mZoomTarget;
    s32 scrollStep = gScaleLevelParams[scaleLevel].mScrollPerFrame;
    if (gCourseEndFlags & 0x20) {
        gCourseEndFlags &= ~0x20;
        gCourseEndFlags |= 0x8000;
        mStep = COURSE_SCENE_END_ZOOM_FRAMES;
        StartZoomChange(zoomTarget, COURSE_SCENE_END_ZOOM_FRAMES, gSharedSlotIndex, 0);
    }
    if (gCourseEndFlags & 0x8000) {
        scrollStep = MUL_FIXED12_ROUNDED(scrollStep, 0x800);
        s32 scrollOffset = gVerticalScrollOffsets[gSharedSlotIndex];
        scrollOffset -= scrollStep;
        gVerticalScrollOffsets[gSharedSlotIndex] = scrollOffset;
        mStep -= 1;
        if (mStep == 0) {
            gCourseEndFlags &= ~0x8000;
        }
    }
    if (gCourseEndFlags & 0x20000) {
        if (gTimeRemaining != 0) {
            StartSoundIdUnlessRunning(SE_SYS_SLOT, NULL);
            s32 bonusScore = 0;
            s32 drainCount;
            for (drainCount = 0; drainCount < 3; drainCount++) {
                bonusScore += 50;
                gTimeRemaining -= 0x1000;
                if (gTimeRemaining < 0) {
                    gTimeRemaining = 0;
                    break;
                }
            }
            AddScore(0, bonusScore);
        } else {
            gCourseEndFlags &= ~0x20000;
        }
    }
    if (gCourseEndFlags & 0x400) {
        gCourseEndFlags &= ~0x400;
        Vector firstBannerPos(0x80, gScaleLevelParams[GetCurrentSlotObject()->ComputeScaleLevel()].mFirstBannerY, 0);
        if (gCourseEndFlags & (1 << gCurrentSlot)) {
            CreateWithStartValues(PROCESS_KIND_ROUND_BANNER,
                                  ComputeCreateArgument(1, GetSlotCharacter(gCurrentSlot), 0), &firstBannerPos, NULL,
                                  NULL, NULL);
        }
    }
    if (gCourseEndFlags & 0x10000) {
        gCourseEndFlags &= ~0x10000;
        Vector secondBannerPos(0x80, gScaleLevelParams[GetCurrentSlotObject()->ComputeScaleLevel()].mSecondBannerY, 0);
        if (!(gCourseEndFlags & (1 << gCurrentSlot))) {
            CreateWithStartValues(PROCESS_KIND_ROUND_BANNER,
                                  ComputeCreateArgument(2, GetSlotCharacter(gCurrentSlot), 0), &secondBannerPos, NULL,
                                  NULL, NULL);
        }
    }
    if (gCourseEndFlags & 0x10) {
        RequestFadeOutByFlags(1);
    }
}

void RequestFadeOutByFlags(u32 flags) {
    u32 fadeArgument;
    u32 flagWordIndex;

    if (gLinkSessionKind == 1) {
        RequestFadeOutAndEnableSubScreen(5, 1);
    } else if (gLinkSessionKind == 2) {
        RequestFadeOutAndEnableSubScreen(5, 0);
    } else {
        fadeArgument = gWorldMapCreationValue | 0x100;
        flagWordIndex = fadeArgument & 0xf;
        if (flags & 2) {
            gSceneStateFlags |= 2;
        } else if (flags & 1) {
            SetCurrentCourseFirstEntryFlags();
            if (!(gSceneStateFlags & 0x20)) {
                ResetRememberedGameState();
                gIsRememberedGameStateSet = 0;
            }
            if (flags & 8) {
                fadeArgument |= 0x2000;
                gSceneStateFlags &= ~4;
                u16 mapEnteredFlag = gSaveCache.mWorldFlags.mWords[flagWordIndex] & WORLD_FLAG_MAP_ENTERED;
                if (!mapEnteredFlag) {
                    fadeArgument |= 0x1000;
                }
            }
        } else if (flags & 4) {
            gSceneStateFlags |= 8;
        }
        if (gSaveCache.mWorldIndex == 7 && (u16) (gCourseNodeBits & 0x10) && (flags & 1)) {
            gSaveCache.mWorldFlags.mWords[7] = gSaveCache.mWorldFlags.mWords[7] | WORLD_FLAG_SET_WITH_SCENE_REQUEST;
            gTransitionFrameCountOverride = 0x78;
            RequestFadeOutAndEnableSubScreen(12, 0);
        } else {
            RequestFadeOutAndEnableSubScreen(9, fadeArgument);
        }
    }
    StopSeqAndClearRequest(FRAMES_PER_SECOND / 2);
    gScreenTransitionHolder.mScreenTransition.EnableMainScreenBothSlots();
}

void RequestFadeOutAndEnableSubScreen(s32 objectId, u32 objectArgument) {
    gSleepFlags |= 0x80;
    RequestObjectAndFadeOut(objectId, objectArgument);
    if (objectId == 3 || objectId == 5) {
        gObjectRequestBits = 0;
        return;
    }
    gScreenTransitionHolder.mScreenTransition.EnableSubScreenBothSlots();
    gObjectRequestBits = 2;
}

void RunCallbacksAndSavePaletteState(void) {
    u16 *entryIdPtr;
    s32 i;

    GetHeapAllocatableSizeWordAligned(gMainHeap);
    gIsAlternateFileSlotsActive = 0;
    entryIdPtr = gCommonLoadEntryIds;
    for (i = 0; i < 2; i++) {
        for (;; entryIdPtr++) {
            KindTableRecord *loadEntry;
            if (*entryIdPtr == 0x181) {
                break;
            }
            loadEntry = gKindRecordsByNumber[*entryIdPtr];
            if (loadEntry->mLoadFunc != NULL) {
                loadEntry->mLoadFunc();
            }
        }
        if (IsLinkSessionKindNonZero(gLinkSessionKind)) {
            entryIdPtr = gLinkLoadEntryIds;
        } else {
            entryIdPtr = gNonLinkLoadEntryIds;
        }
    }
    NopAlwaysTrueBeforeLoadShape();
    LoadShapeModelFile();
    GetHeapAllocatableSizeWordAligned(gMainHeap);
    SaveFrmTexVramRanges(gSavedFrmTexVramRanges);
    NNS_GfdGetFrmPlttVramState(gSavedFramePlttVramState);
}

void RestoreFramePaletteVramState(void) {
    RestoreFrmTexVramRanges(gSavedFrmTexVramRanges);
    NNS_GfdSetFrmPlttVramState(gSavedFramePlttVramState);
}

void RunObjectKindLoadFuncsAndSetFlag(void) {
    gIsAlternateFileSlotsActive = 1;
    GetHeapAllocatableSizeWordAligned(gMainHeap);
    RunObjectKindLoadFuncs();
    GetHeapAllocatableSizeWordAligned(gMainHeap);
}

void UploadExtendedPalettes(u8 rectId) {
    s32 rectPaletteIndex = GetRectPaletteIndex(rectId);
    UploadMainBgExtendedPalette(gExtendedPaletteFileIds[0][rectPaletteIndex], 0x4000);
    UploadMainObjExtendedPalette(gExtendedPaletteFileIds[0][rectPaletteIndex], 0);
    UploadMainObjExtendedPalette(gExtendedPaletteFileIds[1][rectPaletteIndex], 0x400);
}

// Returns NULL when layoutId is already the stored layout id; otherwise stores it, sets the options layout when
// useOptionsLayout is nonzero and the lines layout otherwise, and creates the canvas.
TextRenderCanvas *CreateLinesCanvasIfLayoutChanged(s32 layoutId, s32 useOptionsLayout, void *messages) {
    s32 layoutIdValue;
    u32 currentLayoutId;
    currentLayoutId = gCurrentLayoutId;
    currentLayoutId = (s64) currentLayoutId;
    if (currentLayoutId == layoutId) {
        return NULL;
    }
    gCurrentLayoutId = layoutId;
    if (useOptionsLayout != 0) {
        gChoicePanel.SetupOptionsLayout();
    } else {
        gChoicePanel.SetupLinesLayout();
    }
    layoutIdValue = layoutId;
    return gChoicePanel.CreateLinesCanvas(messages, &layoutIdValue);
}

void CreateLinesCanvasForMenuPage(void) {
    s32 useOptionsLayout = 0;
    s32 menuPage;
    s32 layoutId;

    if (!IsLinkSessionKindNonZero(gLinkSessionKind)) {
        menuPage = gMenuPage;
        layoutId = gMenuLayoutIds[menuPage][gMenuSecondRowEnabled];
        if (menuPage == 1 || menuPage == 3) {
            useOptionsLayout = 1;
        }
        {
            TextRenderCanvas *canvas = CreateLinesCanvasIfLayoutChanged(layoutId, useOptionsLayout, gMessageFile);
            if (canvas != NULL) {
                canvas->mColorPaletteIndices[2] = 11;
            }
        }
    } else {
        menuPage = gMenuPage;
        layoutId = gLinkMenuLayoutIds[menuPage];
        if (menuPage == 1) {
            useOptionsLayout = 1;
        }
        CreateLinesCanvasIfLayoutChanged(layoutId, useOptionsLayout, gMessageFile);
    }
}

void DrawChoicePanelByKind(void *courseScene, s32 panelKind, s32 cursorRow) {
    switch (panelKind) {
        case COURSE_PANEL_KIND_SELECTED_EDGES:
        case COURSE_PANEL_KIND_SELECTED_EDGES_SECOND:
            gChoicePanel.DrawSelectedEdges(cursorRow, 0, 0);
            break;
        case COURSE_PANEL_KIND_SHIFTED_OAM:
            AddShiftedOamEntry(0, 0);
            break;
    }
    gChoicePanel.DrawLinesAndOptions(0, 0);
}

void OpenMenuPageAndWriteNumber(u32 tableIndex, u32 useOptionsLayout) {
    u8 menuPage = gMenuPageAndNumberTable[tableIndex][0];
    gMenuChoiceIndex = 1;
    gMenuPage = menuPage;
    u32 number = gMenuPageAndNumberTable[tableIndex][1];
    TextRenderer *textRenderer = GetTextRenderer();
    textRenderer->mNumberText.WriteDecimal(number);
    s32 layoutId = 13;
    if (useOptionsLayout != 0) {
        gMenuNumberPageIsOptionsLayout = 1;
    } else {
        gMenuPage = COURSE_MENU_PAGE_CONFIRM_ONLY_FIRST;
        layoutId = 14;
    }
    CreateLinesCanvasIfLayoutChanged(layoutId, useOptionsLayout, gMessageFile);
    gMenuIsPagePreselected = 1;
}

void UnblockExecuteAndSetUnblockedFlag(void) {
    if (IsLinkSessionKindNonZero(gLinkSessionKind)) {
        return;
    }
    u32 flagBits = gCourseSceneFlags;

    if (flagBits & COURSE_SCENE_FLAG_UNBLOCK_PENDING) {
        gCourseSceneFlags = flagBits & ~COURSE_SCENE_FLAG_UNBLOCK_PENDING;
        gExecuteBlockedMask = 0;
    }
    gCourseSceneFlags |= COURSE_SCENE_FLAG_EXECUTE_UNBLOCKED;
    gCourseSceneFlags &= ~4;
}

#include "ov000/sub_screen_panel.h"
#include "main/slot_input.h"
#include "autoload_3/transition_view_and_toon_state.h"

struct CourseSceneKind {
    CourseScene *(*mUnk_00)(void);
    u16 mUnk_04;
    u16 mUnk_06;
};

u16 gLinkLoadEntryIds[2] = {0x21, 0x181};
ScaleLevelParams gScaleLevelParams[4] = {
    {0x600, 0x6a0, 0x38, 0x60}, {0x600, 0x6a0, 0x38, 0x60}, {0x600, 0x500, 0x2e, 0x60}, {0x600, 0x6a0, 0x2e, 0x60}};
PausePanelPage gPausePanelByPage[10] = {{1, 0}, {2, 1}, {4, 0}, {2, 1}, {2, 1}, {2, 1}, {2, 1}, {2, 1}, {3, 0}, {3, 0}};
u8 gUnreadClearedWithCourseEndFlags;
u8 gTimeRemainingGateFlags;
u8 gMenuNumberPageIsOptionsLayout;
ReactiveObject *gSceneDriver;
u32 gSavedFramePlttVramState[2];
ChoicePanel gChoicePanel;
u8 gMenuChoiceIndex;
u8 gMenuOpen;
u8 gMenuCursorRow;
u8 gIsChorotankIntroActive;
u32 gShakeNudgeRectMask;
StartEntrySetup gStartEntrySetup;
Vector gSlotEntryPositions[2];
u16 gNonLinkLoadEntryIds[6] = {0xed, 0x9e, 0x9f, 0x12e, 0x181, 0};
PausePanelPage gLinkPausePanelByPage[2] = {{1, 0}, {2, 1}};
u32 gExtendedPaletteFileIds[2][4] = {{0xc0140115, 0xc0100113, 0xc0120116, 0xc0130117},
                                     {0xc006069f, 0xc003069e, 0xc00406a0, 0xc00506a1}};
s32 gMenuLayoutIds[4][2] = {{0xa, 0xb}, {7, 7}, {7, 7}, {6, 6}};
u16 gCommonLoadEntryIds[4] = {0x15, 0x1f, 0x53, 0x181};
u16 gFingerBlockedBits;
u32 gShakeKnockUpRectMasks[2];
u32 gSavedFrmTexVramRanges[10];
Vector gFingerTargetPos;
s32 gMenuPageAndNumberTable[4][2] = {{4, 0x14}, {5, 0x14}, {6, 0x14}, {7, 0x14}};
OamSourceEntry *gCourseValueDigitEntryLists[10] = {
    &gCourseValueDigit0Entry, &gCourseValueDigit1Entry, &gCourseValueDigit2Entry, &gCourseValueDigit3Entry,
    &gCourseValueDigit4Entry, &gCourseValueDigit5Entry, &gCourseValueDigit6Entry, &gCourseValueDigit7Entry,
    &gCourseValueDigit8Entry, &gCourseValueDigit9Entry,
};
s32 gLinkMenuLayoutIds[2] = {0xf, 0x10};
u8 gMenuSecondRowEnabled;
u8 gUnreadClearedWithGateFlags;
u8 gMenuChoiceAccepted;
s32 gCurrentLayoutId;
s32 gPosXClampLimit;
u32 gCourseEndFlags;
CourseSceneFn gCourseSceneDrawHandlers[4] = {
    &CourseScene::NopStateHandler,
    &CourseScene::NopStateHandler,
    &CourseScene::DrawPauseMenu,
    &CourseScene::NopStateHandler,
};
u8 gCourseGateFlags;
u8 gMenuIsPagePreselected;
u32 gCourseSceneFlags;
s32 gTimeRemaining;
CourseSceneFn gCourseSceneAdvanceHandlers[4] = {
    &CourseScene::AdvanceStartState,
    &CourseScene::AdvanceActiveState,
    &CourseScene::AdvancePauseMenuState,
    &CourseScene::AdvanceCourseEndState,
};
CourseSceneKind gCourseSceneRecord = {CreateCourseScene, 3, 0xa};
u8 gFadeOutRequestedSlotBits;
u8 gUnreadEntranceSlotMask;
u8 gUnreadSetupFlagCopy;
u8 gMenuPage;
u8 gFingerTargetActive;
LoadedFile *gMessageFile;
LayoutFile *gAcquiredLayoutFile;
