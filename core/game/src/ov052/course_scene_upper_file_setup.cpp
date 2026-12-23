#include "ov052/course_scene_upper_file_setup.h"
#include "ov000/collider.h"
#include "ov000/reactive_object.h"
#include "ov011/slot_player_state.h"
#include "main/save_blocks.h"
#include "main/smoothed_value.h"
#include "main/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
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
#include "autoload_3/course_tables_rect_entries.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/sub_screen_animation.h"
#include "main/screen_transition.h"
#include "main/file_loading.h"
#include "main/view_bounds_checks.h"
#include "main/kind_overlays.h"
#include "main/sound_requests.h"
#include "main/line_attachment.h"
#include "main/rect_records.h"
#include "main/course_entries.h"
#include "main/screen_transition_process.h"
#include "main/course_table.h"
#include "ov000/course_scene.h"
#include "ov000/world_object.h"
#include "ov000/sub_screen.h"
#include "ov010/common.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "main/model_render.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/tile_contact_tile_pairs.h"
#include "ov000/tile_contact.h"
#include "ov000/tile_contact_find.h"
#include "ov010/transient.h"
#include "ov010/projectile.h"
#include "registers.h"
#include "vram_load_2d_graphics.h"
#include "ov000/camera_process.h"
#include "main/main_oam_entries.h"

static inline BOOL IsLinkSessionKindNonZero(s32 linkSessionKind) {
    return linkSessionKind != 0;
}

inline void CourseScene::InitWrapLevel(s32 currentSlot) {
    gCourseSceneFlags &= ~COURSE_SCENE_FLAG_WRAP_LEVEL_1;
    s32 wrapLevel = 0;
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) != 0) {
        s32 slotWrapMask = gSlotRectLeftRightFixed[currentSlot][1] - 1;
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
}

inline void CourseScene::ResetFlagsAndMenu() {
    gTimeRemainingGateFlags = 1;
    if (IsLinkSessionKindNonZero(gLinkSessionKind)) {
        gTimeRemainingGateFlags |= 4;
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
}

inline void CourseScene::CreateBannerPanelAndScoreboard(s32 currentSlot) {
    u32 createArgument = ComputeCreateArgument(0, GetSlotCharacter(currentSlot), gIsChildCreatePending);
    CreateWithStartValues(PROCESS_KIND_ROUND_BANNER, createArgument, NULL, NULL, NULL, NULL);
    if (((gTimeRemaining + 0xfff) >> 12) <= 100) {
        TrySetTempoRatio(0x166);
    }
    gMenuSecondRowEnabled = 0;
    gMenuIsPagePreselected = 0;
    gChoicePanel.HidePanel();
    gChoicePanel.CreateAlternateOptionTexts();
    gChoicePanel.SetupLinesLayout();
    gCurrentLayoutId = -1;
    mExitRequested = 0;
    CreateChildOrNullIfEndRequested(PROCESS_KIND_ROUND_SCOREBOARD, this, 0, 0);
    gIsChildCreatePending = 0;
}

void CourseScene::InitUpperFileIdSetup() {
    gIsAlternateFileSlotsActive = 1;
    ObjectArgumentWord params;
    params.mWord = mCreationParam;
    s32 flatIndex = params.mFields.mFlatItemIndex;
    ClearCoinPositionsWrapper();
    gTileMapView->SetGraphicsModeAndBgControl();
    if (gIsChildCreatePending != 0) {
        flatIndex = FillSubgroupTableAndFindRemembered(flatIndex);
    }
    if (flatIndex != gCurrentFlatItemIndex) {
        s32 splitResult;
        SplitFlatItemIndex(flatIndex, NULL, NULL, &splitResult);
        gCurrentFlatItemIndex = flatIndex;
        gFlagTableIndex = splitResult;
        LoadCourseTablesAndPathsIfLinked();
    }
    LoadOrReleaseOverlaysByRowValues(gCourseTables[13].mBytes, 1);
    u8 slotEntryIds[2];
    slotEntryIds[1] = params.mFields.mEntryId;
    slotEntryIds[0] = slotEntryIds[1];
    Vector viewCenterPos;
    gUnreadPressToggle = 0;
    s32 targetZoom;
    s32 objectSlot;
    s32 initialZoom;
    s32 currentSlot = gCurrentSlot;
    if (slotEntryIds[0] == 0xff) {
        if (GetSlotCharacter(0) == 0) {
            slotEntryIds[0] = gCourseTables[0].mRecord->mFirstEntryId;
            slotEntryIds[1] = gCourseTables[0].mRecord->mSecondEntryId;
        } else {
            slotEntryIds[0] = gCourseTables[0].mRecord->mSecondEntryId;
            slotEntryIds[1] = gCourseTables[0].mRecord->mFirstEntryId;
        }
        initialZoom = 0x800;
        targetZoom = ComputeEntryZoom(slotEntryIds[currentSlot]);
    } else {
        targetZoom = initialZoom = ComputeEntryZoom(slotEntryIds[currentSlot]);
    }
    SetSlotEntryById(slotEntryIds[0], 0);
    SetSlotEntryById(slotEntryIds[1], 1);
    SetSlotPositionAndCopyFlag(0, 0, 0);
    SetSlotPositionAndCopyFlag(1, 0, 0);
    gVerticalScrollOffsets[0] = 0;
    gVerticalScrollOffsets[1] = 0;
    ResetSoundState();
    ClearFlagRangesAndStoreCourseValue(gIsChildCreatePending);
    gLayoutFiles[0] = gAcquiredLayoutFile;
    gExecuteBlockedMask = 0x26;
    gDrawBlockedMask = 0;
    gTileMapViewEnabled = 1;
    gTileMapViewVisible = 1;
    gGlobalReactionFlags = 0;
    if (gIsChildCreatePending != 0) {
        u16 startTime = gCourseTables[0].mRecord->mStartTime;
        if (startTime != 0) {
            gTimeRemaining = startTime << 12;
        }
    }
    ResetFlagsAndMenu();
    if ((gCourseSetupFlags & 2) != 0) {
        gUnreadSetupFlagCopy = 1;
    }
    if ((gSlotEntries[currentSlot]->mFlags & 1) != 0) {
        reg_GX_POWCNT &= ~0x8000;
        gSlotFlags[currentSlot] |= 1;
    } else {
        reg_GX_POWCNT |= 0x8000;
        gSlotFlags[currentSlot] &= ~1;
    }
    mSubScreen.InitSubScreen();
    s16 paletteColor = 0;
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
    RunObjectKindLoadFuncsAndSetFlag();
    LoadCompressedFileInto(FILE_DAT_2D_D_2D_UI_O_2P_GAME_IN_O_UD_NCL_BIN, OBJ_PLTT_PTR);
    LoadMainObjExtendedPalette(0xc002069d, 0xc00, 1);
    UploadExtendedPalettes(gSlotEntries[currentSlot]->mContainingRectId);
    InitKindModelsInPool();
    mEmitterManagers.InitEmitterManagers(0);
    ForwardToProjectilePoolNop();
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_SETS_SLOT_POWER) != 0) {
        SetSlotPower(0, 4);
        SetSlotPower(1, 4);
    }
    *&gSlotEntryPositions[0] = ComputeEntryPositionAndSetSlotBit(slotEntryIds[0], 0);
    if (slotEntryIds[0] == slotEntryIds[1]) {
        *&gSlotEntryPositions[1] = *&gSlotEntryPositions[0];
        gSlotEntryPositions[1].x -= 0x10000;
    } else {
        *&gSlotEntryPositions[1] = ComputeEntryPositionAndSetSlotBit(slotEntryIds[1], 1);
    }
    s32 viewSlot;
    for (viewSlot = 0; viewSlot < 2; viewSlot++) {
        s32 zeroVelocity = 0;
        s32 entryPosX = gSlotEntryPositions[viewSlot].x;
        s32 entryPosY = gSlotEntryPositions[viewSlot].y;
        s32 entryPosZ = gSlotEntryPositions[viewSlot].z;
        viewCenterPos.x = entryPosX;
        gSlotViewCenterPos[viewSlot].x = entryPosX;
        gSlotViewVelocity[viewSlot].x = zeroVelocity;
        viewCenterPos.y = entryPosY;
        gSlotViewCenterPos[viewSlot].y = entryPosY;
        gSlotViewVelocity[viewSlot].y = zeroVelocity;
        viewCenterPos.z = entryPosZ;
        gSlotViewCenterPos[viewSlot].z = entryPosZ;
        gSlotViewVelocity[viewSlot].z = zeroVelocity;
    }
    gTileMapView = (TileMapView *) CreateChildOrNullIfEndRequested(PROCESS_KIND_TILE_MAP_VIEW_PROCESS, this, 0, 0);
    InitWrapLevel(currentSlot);
    ApplyRectLighting(gSlotEntries[gCurrentSlot]->mContainingRectId);
    u32 slotMask = GetSlotMask();
    BOOL courseBitSet = FALSE;
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_PASSED_TO_SLOT_OBJECT) != 0) {
        courseBitSet = TRUE;
    }
    Rotation *nullRotation = NULL;
    SlotPlayer *nullSlotPlayer = NULL;
    for (objectSlot = 0; objectSlot < 2; objectSlot++) {
        nullSlotPlayer->SetSlotObject(objectSlot);
        if ((slotMask & (1 << objectSlot)) != 0) {
            s32 entranceTypeValue = LookupEntryEntranceTypeValue(slotEntryIds[objectSlot]);
            CreateSlotObject(objectSlot, GetSlotCharacter(objectSlot),
                             ((courseBitSet & 0xf) << 16) | ((u8) entranceTypeValue << 24),
                             &gSlotEntryPositions[objectSlot], nullRotation);
        }
    }
    gCameraObject = (CameraPose *) CreateChildOrNullIfEndRequested(PROCESS_KIND_COURSE_CAMERA, this, 0, 0);
    InitFogAndClearTables();
    NopAfterFogInit();
    gScreenTransitionHolder.mScreenTransition.SetupTransition(SCREEN_TRANSITION_MODE_DRAWN_MODEL, 0, 0);
    gScreenTransitionHolder.mScreenTransition.mShapeIndex[0] = GetShapeIndexForCharacter(GetSlotCharacter(0));
    gScreenTransitionHolder.mScreenTransition.mShapeIndex[1] = GetShapeIndexForCharacter(GetSlotCharacter(1));
    ResetZoom(initialZoom);
    if (initialZoom != targetZoom) {
        u8 zoomSlot = 0;
        do {
            StartZoomChange(targetZoom, 0x40, zoomSlot, 1);
            zoomSlot++;
        } while (zoomSlot < 2);
    }
    gTileMapView->ApplyRectsAndRefreshSlots();
    ClearShakesWrapper2();
    ResetToonTable();
    s32 refreshSlot;
    for (refreshSlot = 0; refreshSlot < 2; refreshSlot++) {
        SlotPlayer *slotPlayer = GetObjectBySlot(refreshSlot);
        if (slotPlayer != NULL) {
            slotPlayer->RefreshSurfaceFlagsAndClearBit();
        }
    }
    CreateBannerPanelAndScoreboard(currentSlot);
}
