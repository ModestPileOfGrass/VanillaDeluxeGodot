#include "coop.h"  // PORT: coop
#include "ov054/course_scene_course_setup.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "texture_vram_key_and_range_save.h"
#include "main/file_slot.h"
#include "main/sub_oam_entries.h"
#include "main/remembered_game_state.h"
#include "main/view_bounds_checks.h"
#include "main/kind_overlays.h"
#include "main/byte_exchange.h"
#include "main/sound_requests.h"
#include "main/rect_records.h"
#include "main/course_entries.h"
#include "main/screen_transition_process.h"
#include "main/course_table.h"
#include "ov000/course_scene.h"
#include "ov000/world_object.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/selection_rows.h"
#include "ov000/tile_map_view_display_layers.h"
#include "ov054/course_intro_screen.h"
#include "ov010/course_camera.h"
#include "main/common.h"
#include "ov000/collider.h"
#include "ov000/reactive_object.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sub_screen_animation.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/screen_transition.h"
#include "main/line_attachment.h"
#include "ov000/sub_screen.h"
#include "ov010/common.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "main/model_render.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "ov000/tile_contact_tile_pairs.h"
#include "ov000/tile_contact.h"
#include "ov000/tile_contact_find.h"
#include "ov010/scrolling_quad_grid.h"
#include "ov010/coin.h"
#include "ov010/cross_watcher.h"
#include "ov010/transient.h"
#include "ov010/projectile.h"
#include "ov010/model_projectile.h"
#include "ov010/round_banner.h"
#include "ov054/tobira.h"
#include "registers.h"
#include "vram_load_2d_graphics.h"
#include "ov000/camera_process.h"
#include "main/main_oam_entries.h"

void CourseIntroScreen::LoadCourseFiles() {
    InitMainScreenVram();
    s32 paletteSet;
    s32 paletteIndex;
    for (paletteSet = 0; paletteSet < 2; paletteSet++) {
        for (paletteIndex = 0; paletteIndex < 4; paletteIndex++) {
            AcquireHeapFileInActiveSlots(gExtendedPaletteFileIds[paletteSet][paletteIndex], 1);
        }
    }
    if (GetSlotCharacter(gCurrentSlot) == 0) {
        LoadFileTableByIndex(12);
    } else {
        LoadFileTableByIndex(13);
    }
    ClearFileTableLoadedFlags();
    gObjVramLoadOffset = 0xe00;
    LoadFileTableToObjVramOnce(0);
    LoadFileTableToObjVramOnce(7);
    LoadFileTableToObjVramOnce(9);
    LoadFileTableToObjVramOnce(10);
    if ((gSceneStateFlags & 0x20) == 0) {
        LoadFileTableToObjVramOnce(16);
    }
    RunCallbacksAndSavePaletteState();
    gSavedObjVramLoadOffset = gObjVramLoadOffset;
    gTileMapView->LoadFilesAndUploadBgPalettes();
    gTileMapView->SetGraphicsModeAndBgControl();
    gAcquiredLayoutFile = (LayoutFile *) AcquireHeapFileInActiveSlots(FILE_UISTUDIO_UI_O_1P_GAME_IN_U_BNCL, 0);
    gMessageFile = AcquireHeapFileInActiveSlots(GetMessageFileId(3), 0);
    Load1PGameInAndMenuOptionFiles();
    Load1PGameInTenPalette();
}

void SetupCourseEntries(u32 packedValue) {
    gIsAlternateFileSlotsActive = 1;
    s32 flatItemIndex = FillSubgroupTableAndFindRemembered(((u16 *) &packedValue)[1]);
    if (flatItemIndex != gCurrentFlatItemIndex) {
        s32 flagTableIndex;
        SplitFlatItemIndex(flatItemIndex, NULL, NULL, &flagTableIndex);
        gCurrentFlatItemIndex = flatItemIndex;
        gFlagTableIndex = flagTableIndex;
        LoadCourseTablesAndPathsIfLinked();
    }
    SetStuckWatchMode(flatItemIndex);
    SetSoundCharacterIndex(GetSlotCharacter(gCurrentSlot));
    if ((gSceneStateFlags & 0x20) == 0) {
        CreatePlayerHeapOrLoadSequences();
    } else {
        ResetHeapAndLoadFixedSeqs();
    }
    LoadOrReleaseOverlaysByRowValues(gCourseTables[13].mBytes, 1);
    gUnreadPressToggle = 0;
    gStartEntrySetup.mEntryIds[1] = ((u8 *) &packedValue)[1];
    gStartEntrySetup.mEntryIds[0] = gStartEntrySetup.mEntryIds[1];
    if (gStartEntrySetup.mEntryIds[0] == 0xff) {
        if (IsRememberedCourseCurrent() != 0) {
            gStartEntrySetup.mEntryIds[0] = gCourseTables[0].mRecord->mSecondEntryId;
            gIsRememberedGameStateSet = 1;
        } else {
            gStartEntrySetup.mEntryIds[0] = gCourseTables[0].mRecord->mFirstEntryId;
            if ((gSceneStateFlags & 0x20) == 0) {
                ResetRememberedGameState();
                gIsRememberedGameStateSet = 0;
            }
        }
        gStartEntrySetup.mEntryIds[1] = gCourseTables[0].mRecord->mSecondEntryId;
        if ((gSceneStateFlags & 0x20) != 0) {
            gStartEntrySetup.mStartZoom = 0x1000;
            gStartEntrySetup.mTargetZoom = 0x1000;
        } else {
            gStartEntrySetup.mStartZoom = 0x800;
            gStartEntrySetup.mTargetZoom = ComputeEntryZoom(gStartEntrySetup.mEntryIds[gCurrentSlot]);
        }
    } else {
        s32 entryZoom = ComputeEntryZoom(gStartEntrySetup.mEntryIds[gCurrentSlot]);
        gStartEntrySetup.mStartZoom = entryZoom;
        gStartEntrySetup.mTargetZoom = entryZoom;
    }
    if (coop_campaign()) gStartEntrySetup.mEntryIds[1] = gStartEntrySetup.mEntryIds[0];  // PORT: coop, start together
    SetSlotEntryById(gStartEntrySetup.mEntryIds[0], 0);
    SetSlotEntryById(gStartEntrySetup.mEntryIds[1], 1);
    SetSlotPositionAndCopyFlag(0, 0, 0);
    SetSlotPositionAndCopyFlag(1, 0, 0);
    LoadGroupWhenIdDiffers();
}

void CourseScene::InitCourseSetup() {
    gIsAlternateFileSlotsActive = 1;
    ObjectArgumentWord params;
    params.mWord = mCreationParam;
    s32 flatIndex = params.mFields.mFlatItemIndex;
    if (gIsChildCreatePending == 0) {
        if (flatIndex != gCurrentFlatItemIndex) {
            s32 itemIndex;
            SplitFlatItemIndex(flatIndex, NULL, NULL, &itemIndex);
            gCurrentFlatItemIndex = flatIndex;
            gFlagTableIndex = itemIndex;
            LoadCourseTablesAndPathsIfLinked();
            SetStuckWatchMode(flatIndex);
        }
        LoadOrReleaseOverlaysByRowValues(gCourseTables[13].mBytes, 1);
        gUnreadPressToggle = 0;
        gStartEntrySetup.mEntryIds[1] = params.mFields.mEntryId;
        gStartEntrySetup.mEntryIds[0] = gStartEntrySetup.mEntryIds[1];
        if (gStartEntrySetup.mEntryIds[0] == 0xff) {
            if (IsRememberedCourseCurrent() != 0) {
                gStartEntrySetup.mEntryIds[0] = gCourseTables[0].mRecord->mSecondEntryId;
                gIsRememberedGameStateSet = 1;
            } else {
                gStartEntrySetup.mEntryIds[0] = gCourseTables[0].mRecord->mFirstEntryId;
                if ((gSceneStateFlags & 0x20) == 0) {
                    ResetRememberedGameState();
                    gIsRememberedGameStateSet = 0;
                }
            }
            gStartEntrySetup.mEntryIds[1] = gCourseTables[0].mRecord->mSecondEntryId;
            gStartEntrySetup.mStartZoom = 0x800;
            gStartEntrySetup.mTargetZoom = ComputeEntryZoom(gStartEntrySetup.mEntryIds[gCurrentSlot]);
        } else {
            s32 entryZoom = ComputeEntryZoom(gStartEntrySetup.mEntryIds[gCurrentSlot]);
            gStartEntrySetup.mStartZoom = entryZoom;
            gStartEntrySetup.mTargetZoom = entryZoom;
        }
        if (coop_campaign()) gStartEntrySetup.mEntryIds[1] = gStartEntrySetup.mEntryIds[0];  // PORT: coop, start together
        SetSlotEntryById(gStartEntrySetup.mEntryIds[0], 0);
        SetSlotEntryById(gStartEntrySetup.mEntryIds[1], 1);
        SetSlotPositionAndCopyFlag(0, 0, 0);
        SetSlotPositionAndCopyFlag(1, 0, 0);
        LoadGroupWhenIdDiffers();
    }
    gVerticalScrollOffsets[0] = 0;
    gVerticalScrollOffsets[1] = 0;
    ClearFlagRangesAndStoreCourseValue(gIsChildCreatePending);
    gLayoutFiles[0] = gAcquiredLayoutFile;
    gExecuteBlockedMask = 6;
    gDrawBlockedMask = 0;
    gTileMapViewEnabled = 1;
    gTileMapViewVisible = 1;
    gGlobalReactionFlags = 0;
    if (gIsChildCreatePending != 0) {
        u16 timeLimitSeconds = gCourseTables[0].mRecord->mStartTime;
        if (timeLimitSeconds != 0) {
            gTimeRemaining = timeLimitSeconds << 12;
        }
    }
    gTimeRemainingGateFlags = 1;
    if ((u32) (flatIndex - 0xb0) <= 3) {
        gTimeRemainingGateFlags |= 0x20;
    }
    gMenuOpen = 0;
    gCourseGateFlags = COURSE_START_BANNER_ACTIVE;
    gUnreadClearedWithGateFlags = 0;
    gCourseEndFlags = 0;
    gUnreadClearedWithCourseEndFlags = 0;
    gUnreadSetupFlagCopy = 0;
    gMenuCursorRow = 0;
    mInputClearPending[0] = 0;
    mInputClearPending[1] = 0;
    mMenuScale = 0;
    mCounterOffset = 0;
    mPulseScale.mX = 0x1000;
    mPulseScale.mY = 0x1000;
    mPulseAngle = 0xe434;
    gMenuNumberPageIsOptionsLayout = 0;
    if ((gCourseSetupFlags & 2) != 0) {
        gUnreadSetupFlagCopy = 1;
    }
    if ((gSlotEntries[gCurrentSlot]->mFlags & 1) != 0) {
        reg_GX_POWCNT &= ~0x8000;
        gSlotFlags[gCurrentSlot] |= 1;
    } else {
        reg_GX_POWCNT |= 0x8000;
        gSlotFlags[gCurrentSlot] &= ~1;
    }
    mSubScreen.InitSubScreen();
    u16 paletteColor = 0;
    GXS_LoadBGPltt(&paletteColor, 0, 2);
    gSceneDriver = (ReactiveObject *) CreateWithStartValues(PROCESS_KIND_SCENE_DRIVER, 0, NULL, NULL, NULL, NULL);
    InitColliderList();
    gListTail = NULL;
    gListHead = NULL;
    gLineTail = NULL;
    gLineHead = NULL;
    ClearFileTableLoadedFlags();
    gObjVramLoadOffset = gSavedObjVramLoadOffset;
    RestoreFramePaletteVramState();
    mEmitterManagers.InitEmitterManagers(0);
    RunObjectKindLoadFuncsAndSetFlag();
    LoadTobiraFiles();
    LoadMainObjPalette(0xc0080787, 0, 0);
    LoadMainObjExtendedPalette(0xc002069d, 0xc00, 1);
    UploadExtendedPalettes(gSlotEntries[gCurrentSlot]->mContainingRectId);
    InitKindModelsInPool();
    ForwardToProjectilePoolNop();
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_SETS_SLOT_POWER) != 0) {
        SetSlotPower(0, 4);
        SetSlotPower(1, 4);
    }
    *&gSlotEntryPositions[0] = ComputeEntryPositionAndSetSlotBit(gStartEntrySetup.mEntryIds[0], 0);
    if (gStartEntrySetup.mEntryIds[0] == gStartEntrySetup.mEntryIds[1]) {
        *&gSlotEntryPositions[1] = *&gSlotEntryPositions[0];
        gSlotEntryPositions[1].x -= 0x10000;
    } else {
        *&gSlotEntryPositions[1] = ComputeEntryPositionAndSetSlotBit(gStartEntrySetup.mEntryIds[1], 1);
    }
    Vector slotPosition;
    s32 entrySlot;
    for (entrySlot = 0; entrySlot < 2; entrySlot++) {
        s32 zeroVelocity = 0;
        s32 slotPositionX = gSlotEntryPositions[entrySlot].x;
        s32 slotPositionY = gSlotEntryPositions[entrySlot].y;
        s32 slotPositionZ = gSlotEntryPositions[entrySlot].z;
        slotPosition.x = slotPositionX;
        gSlotViewCenterPos[entrySlot].x = slotPositionX;
        gSlotViewVelocity[entrySlot].x = zeroVelocity;
        slotPosition.y = slotPositionY;
        gSlotViewCenterPos[entrySlot].y = slotPositionY;
        gSlotViewVelocity[entrySlot].y = zeroVelocity;
        slotPosition.z = slotPositionZ;
        gSlotViewCenterPos[entrySlot].z = slotPositionZ;
        gSlotViewVelocity[entrySlot].z = zeroVelocity;
    }
    gTileMapView = (TileMapView *) CreateChildOrNullIfEndRequested(PROCESS_KIND_TILE_MAP_VIEW_PROCESS, this, 0, 0);
    gCourseSceneFlags &= ~COURSE_SCENE_FLAG_WRAP_LEVEL_1;
    s32 wrapLevel = 0;
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) != 0) {
        s32 slotWrapMask = gSlotRectLeftRightFixed[gCurrentSlot][1] - 1;
        gWrapMask = slotWrapMask;
        wrapLevel = 2;
        if (slotWrapMask == 0xfffff) {
            gCourseSceneFlags |= COURSE_SCENE_FLAG_WRAP_LEVEL_1;
            slotWrapMask = 0;
            wrapLevel = 1;
        }
        gWrapMaskAtLevel2 = slotWrapMask;
    }
    gWrapLevel = wrapLevel;
    SetWrapLevel(wrapLevel);
    InitOverlapFuncs(wrapLevel);
    SetHandler(wrapLevel);
    SetFindContactFuncsByWrapLevel(wrapLevel);
    ApplyRectLighting(gSlotEntries[gCurrentSlot]->mContainingRectId);
    u32 slotMask = GetSlotMask();
    BOOL isPassedToSlotObject = FALSE;
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_PASSED_TO_SLOT_OBJECT) != 0) {
        isPassedToSlotObject = TRUE;
    }
    s32 slotIndex;
    Rotation *nullRotation = NULL;
    SlotPlayer *nullSlotPlayer = NULL;
    for (slotIndex = 0; slotIndex < 2; slotIndex++) {
        nullSlotPlayer->SetSlotObject(slotIndex);
        if ((slotMask & (1 << slotIndex)) != 0) {
            s32 entranceTypeValue = LookupEntryEntranceTypeValue(gStartEntrySetup.mEntryIds[slotIndex]);
            CreateSlotObject(slotIndex, GetSlotCharacter(slotIndex),
                             ((isPassedToSlotObject & 0xf) << 16) | ((u8) entranceTypeValue << 24),
                             &gSlotEntryPositions[slotIndex], nullRotation);
        }
    }
    gCameraObject = (CameraPose *) CreateChildOrNullIfEndRequested(PROCESS_KIND_COURSE_CAMERA, this, 0, 0);
    InitFogAndClearTables();
    NopAfterFogInit();
    gScreenTransitionHolder.mScreenTransition.SetupTransition(SCREEN_TRANSITION_MODE_DRAWN_MODEL, 0, 0);
    u8 firstSlotFlags = gSlotFlags[0];
    if ((u8) (firstSlotFlags & 2) != 0) {
        gSlotFlags[0] = firstSlotFlags & ~2;
        gScreenTransitionHolder.mScreenTransition.mShapeIndex[0] = 9;
        gScreenTransitionHolder.mScreenTransition.mShapeIndex[1] = 9;
    } else if ((u8) (firstSlotFlags & 4) != 0) {
        gSlotFlags[0] = firstSlotFlags & ~4;
        gScreenTransitionHolder.mScreenTransition.mShapeIndex[0] = 8;
        gScreenTransitionHolder.mScreenTransition.mShapeIndex[1] = 8;
    } else {
        gScreenTransitionHolder.mScreenTransition.mShapeIndex[0] = GetShapeIndexForCharacter(GetSlotCharacter(0));
        gScreenTransitionHolder.mScreenTransition.mShapeIndex[1] = GetShapeIndexForCharacter(GetSlotCharacter(1));
    }
    ResetZoom(gStartEntrySetup.mStartZoom);
    if (gStartEntrySetup.mStartZoom != gStartEntrySetup.mTargetZoom) {
        u8 zoomSlot = 0;
        do {
            StartZoomChange(gStartEntrySetup.mTargetZoom, 0x40, zoomSlot, 1);
            zoomSlot++;
        } while (zoomSlot < 2);
    }
    gTileMapView->ApplyRectsAndRefreshSlots();
    ClearShakesWrapper2();
    ResetToonTable();
    s32 objectSlot;
    for (objectSlot = 0; objectSlot < 2; objectSlot++) {
        SlotPlayer *slotPlayer = GetObjectBySlot(objectSlot);
        if (slotPlayer != NULL) {
            slotPlayer->RefreshSurfaceFlagsAndClearBit();
        }
    }
    u32 createArgument = ComputeCreateArgument(0, GetSlotCharacter(gCurrentSlot), gIsChildCreatePending);
    CreateWithStartValues(PROCESS_KIND_ROUND_BANNER, createArgument, NULL, NULL, NULL, NULL);
    if (((gTimeRemaining + 0xfff) >> 12) <= 100) {
        TrySetTempoRatio(0x166);
    }
    u8 firstEntryFlags =
        gSaveCache.mFirstEntryFlags.mFlagsByEntry[gSaveCache.mWorldIndex][(u8) gSaveCache.mCourseIndex];
    gMenuSecondRowEnabled = 0;
    if ((u8) (firstEntryFlags & 0x80) != 0) {
        if ((gSceneStateFlags & 0x20) == 0) {
            gMenuSecondRowEnabled = 1;
        }
    }
    gMenuIsPagePreselected = 0;
    gChoicePanel.HidePanel();
    gChoicePanel.CreateOptionTexts();
    gChoicePanel.SetupLinesLayout();
    gCurrentLayoutId = -1;
    CreateChildOrNullIfEndRequested(PROCESS_KIND_VALUE_GAUGE, this, 0, 0);
    mUnk_6410 = gSaveCache.mUnk_38;
    mDisplayedValue = ComputeTotalsDifference();
    mDecrementTimer = 0;
    gIsChildCreatePending = 0;
    SetIrqStopOrResetDmaHandler();
}
