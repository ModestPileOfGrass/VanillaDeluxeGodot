#include "ov129/create_multi_climb_scene.h"
#include "types.h"
#include "main/course_table.h"
#include "ov129/multi_piece_zone_scene.h"
#include "ov129/common.h"
#include "ov130/mgvs_sound_ids.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/file_loading.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/line_attachment.h"
#include "ov129/live_scene.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "uncompress_to_halfwords.h"
#include "ov127/upper_entry_records.h"
#include "ov127/odd_cycle_actor_frames.h"
#include "ov127/even_cycle_actor_frames.h"
#include "ov127/piece_image_entries.h"
#include "ov127/piece_burst_entries.h"
#include "ov127/odd_actor_images.h"
#include "ov127/even_actor_images.h"
#include "fixed12.h"

#define MULTI_ZONE_STATE_SETUP_ENTRANCE_ACTORS 0
#define MULTI_ZONE_STATE_ADD_AND_ADVANCE_PIECES 1
#define MULTI_ZONE_STATE_ADVANCE_PIECES_ACTORS 2
#define MULTI_ZONE_PIECE_REMOVAL_DELAY_FRAMES 32
#define MULTI_ZONE_PIECE_SHOW_DELAY_FRAMES 4
#define MULTI_ZONE_PIECE_LIFE_FRAMES 512
#define MULTI_ZONE_ADD_DELAY_FRAMES 96
#define MULTI_ZONE_ADD_DELAY_LONGER_FRAMES 192
#define MULTI_ZONE_ADD_DELAY_LONGEST_FRAMES 288

enum {
    HANDLER_ADVANCE_ENTRANCE_FRAME_UP,
    HANDLER_ADVANCE_TIMER_THEN_SHOW,
    HANDLER_CLEAR_ENTRANCE_ACTOR_COUNTER,
    HANDLER_NOP_ZONE_TILE_BLOCK_STATE_HANDLER,
};

enum {
    HANDLER_ADVANCE_PIECES_AND_ENTRANCE_ACTORS,
    HANDLER_SETUP_ENTRANCE_ACTORS_THEN_ENTER_STATE,
};

enum {
    HANDLER_SET_RISE_SPEED_AND_NEXT_STEP,
    HANDLER_ADVANCE_ENTRANCE_FRAME_DOWN,
    HANDLER_STOP_ZONE_TILE_BLOCK_AND_WRITE,
    HANDLER_ADVANCE_DRAG_UNTIL_RELEASE,
    HANDLER_ADVANCE_TIMER_THEN_START_REMOVAL,
    HANDLER_NOP_STATE_HANDLER,
    HANDLER_ADVANCE_MOVE_IN_ZONE,
    HANDLER_ADVANCE_FALL_TO_TARGET_Y,
    HANDLER_ADVANCE_ZONE_TILE_BLOCK_IMAGE,
};

enum {
    HANDLER_ADVANCE_RISE_OFFSCREEN_THEN_RELOCATE,
    HANDLER_NOP_ENTRANCE_ACTOR_STATE_HANDLER,
    HANDLER_ADVANCE_RESTART_PIECE,
    HANDLER_ADVANCE_BY_STEP,
};

s32 gMultiPieceZoneSceneArchiveSlots[2] = {0xc, 0x2f};

inline MultiPieceZoneSceneIndexFn MultiPieceZoneScene::HandlerForGroup1(s32 use) {
    return use == HANDLER_NOP_ZONE_TILE_BLOCK_STATE_HANDLER ? &MultiPieceZoneScene::NopZoneTileBlockStateHandler
           : use == HANDLER_CLEAR_ENTRANCE_ACTOR_COUNTER    ? &MultiPieceZoneScene::ClearEntranceActorCounter
           : use == HANDLER_ADVANCE_ENTRANCE_FRAME_UP       ? &MultiPieceZoneScene::AdvanceEntranceFrameUp
                                                            : &MultiPieceZoneScene::AdvanceTimerThenShow;
}

inline MultiPieceZoneSceneVoidNoArgFn MultiPieceZoneScene::HandlerForGroup2(s32 use) {
    return use == HANDLER_ADVANCE_PIECES_AND_ENTRANCE_ACTORS ? &MultiPieceZoneScene::AdvancePiecesAndEntranceActors
                                                             : &MultiPieceZoneScene::SetupEntranceActorsThenEnterState;
}

inline MultiPieceZoneSceneIndexFn MultiPieceZoneScene::HandlerForGroup3(s32 use) {
    return use == HANDLER_ADVANCE_ZONE_TILE_BLOCK_IMAGE      ? &MultiPieceZoneScene::AdvanceZoneTileBlockImage
           : use == HANDLER_ADVANCE_FALL_TO_TARGET_Y         ? &MultiPieceZoneScene::AdvanceFallToTargetY
           : use == HANDLER_ADVANCE_MOVE_IN_ZONE             ? &MultiPieceZoneScene::AdvanceMoveInZone
           : use == HANDLER_NOP_STATE_HANDLER                ? &MultiPieceZoneScene::NopStateHandler
           : use == HANDLER_ADVANCE_TIMER_THEN_START_REMOVAL ? &MultiPieceZoneScene::AdvanceTimerThenStartRemoval
           : use == HANDLER_ADVANCE_DRAG_UNTIL_RELEASE       ? &MultiPieceZoneScene::AdvanceDragUntilRelease
           : use == HANDLER_STOP_ZONE_TILE_BLOCK_AND_WRITE   ? &MultiPieceZoneScene::StopZoneTileBlockAndWrite
           : use == HANDLER_SET_RISE_SPEED_AND_NEXT_STEP     ? &MultiPieceZoneScene::SetRiseSpeedAndNextStep
                                                             : &MultiPieceZoneScene::AdvanceEntranceFrameDown;
}

inline MultiPieceZoneSceneVoidNoArgFn MultiPieceZoneScene::AdvanceMainStateFunc() {
    return &MultiPieceZoneScene::AdvanceMainState;
}

inline MultiPieceZoneSceneIndexFn MultiPieceZoneScene::HandlerForGroup4(s32 use) {
    return use == HANDLER_ADVANCE_BY_STEP         ? &MultiPieceZoneScene::AdvanceByStep
           : use == HANDLER_ADVANCE_RESTART_PIECE ? &MultiPieceZoneScene::AdvanceRestartPiece
           : use == HANDLER_ADVANCE_RISE_OFFSCREEN_THEN_RELOCATE
               ? &MultiPieceZoneScene::AdvanceRiseOffscreenThenRelocate
               : &MultiPieceZoneScene::NopEntranceActorStateHandler;
}

u8 gSideZeroZoneImageIndices[2] = {0, 1};
u8 gPieceZoneImageFrameCounts[2] = {8, 8};
u8 gPieceImageCountByGroup[4] = {2, 4, 4, 6};
u8 gSideZeroMovingImageIndices[4] = {4, 5, 4, 5};
u8 gPieceExpiringImageFrameCounts[4] = {3, 3, 3, 3};
u8 gSideZeroExpiringImageIndices[4] = {0xa, 0xb, 0xe, 0xf};
u8 gSideOneRemovalImageIndices[6] = {0x11, 0x13, 0x14, 0x15, 0x16, 0x17};
u8 gPieceRemovalImageFrameCounts[6] = {0xc, 6, 6, 6, 6, 6};
u8 *gSideZeroImageIndices[4] = {gSideZeroZoneImageIndices, gSideZeroMovingImageIndices, gSideZeroExpiringImageIndices,
                                gSideZeroRemovalImageIndices};
u8 *gSideOneImageIndices[4] = {gSideOneZoneImageIndices, gSideOneMovingImageIndices, gSideOneExpiringImageIndices,
                               gSideOneRemovalImageIndices};
OamSourceEntry *gPieceImageTable[24] = {
    gPieceEntry0,         gPieceEntry1,         gPieceEntry2,         gPieceEntry3,        gPieceEntry4,
    gPieceEntry5,         gPieceEntry6,         gPieceEntry7,         gPieceEntry8,        gPieceEntry9,
    gPieceEntry10,        gPieceEntry11,        gPieceEntry12,        gPieceEntry13,       gPieceEntry14,
    gPieceEntry15,        gPieceEntry16,        gPieceEntry17,        gPieceEntry18,       gPieceEntry19,
    gPieceImage20Entries, gPieceImage21Entries, gPieceImage22Entries, gPieceImage23Entries};

Process *CreateMultiPieceZoneScene(void) {
    return new MultiPieceZoneScene();
}

s32 MultiPieceZoneScene::TryInitOnCreate() {
    gMainDispcntFlags |= 8;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 2;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x1210;
    void *mainCharData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMROOM_NCG_BIN);
    UncompressToHalfwords(mainCharData, BG3_CHAR_U8() + 0x2000);
    FreeBlockIfNotNull(mainCharData);
    void *mainPaletteData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMROOM_NCL_BIN);
    GX_LoadBGPltt(mainPaletteData, 96, 416);
    FreeBlockIfNotNull(mainPaletteData);
    void *mainScreenData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMROOM_DOWN_NSC_BIN);
    UncompressToHalfwords(mainScreenData, G2_GetBG3ScrPtr());
    FreeBlockIfNotNull(mainScreenData);
    void *objCharData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BOMTHROW_NCG_BIN);
    void *objPaletteData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BOMTHROW_NCL_BIN);
    UncompressToHalfwords(objCharData, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPaletteData, 0, 256);
    gSubDispcntFlags |= 8;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 2;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x210;
    void *subCharData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMROOM_NCG_BIN);
    UncompressToHalfwords(subCharData, SUB_BG3_CHAR_U8() + 0x2000);
    FreeBlockIfNotNull(subCharData);
    void *subPaletteData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMROOM_NCL_BIN);
    GXS_LoadBGPltt(subPaletteData, 96, 416);
    FreeBlockIfNotNull(subPaletteData);
    void *subScreenData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMROOM_DOWN_NSC_BIN);
    UncompressToHalfwords(subScreenData, G2S_GetBG3ScrPtr());
    FreeBlockIfNotNull(subScreenData);
    UncompressToHalfwords(objCharData, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(objPaletteData, 0, 256);
    FreeBlockIfNotNull(objCharData);
    FreeBlockIfNotNull(objPaletteData);
    ResetAll();
    SetupEntranceActors();
    return TRUE;
}

s32 MultiPieceZoneScene::AdvanceOnExecute() {
    (this->*gPieceGameStateFuncs[mState])();
    AdvanceCycleActors();
    AdvanceZoneTileBlocks();
    return 1;
}

s32 MultiPieceZoneScene::DrawObject() {
    DrawEntranceActors();
    DrawPieces();
    DrawCycleActors();
    return 1;
}

void MultiPieceZoneScene::ResetForStartCode(s32 startCode) {
    ResetAll();
    mState = MULTI_ZONE_STATE_SETUP_ENTRANCE_ACTORS;
}

void MultiPieceZoneScene::ResetAll() {
    for (s32 i = 0; i < 4; i++) {
        mIsTouchDragging[i] = 0;
        mPlayerSides[i] = 0;
    }
    mIsEnding = 0;
    mEndingSide = 0;
    ClearPieceStatus();
    ClearEntranceActorFlags();
    ClearCycleActorStates();
    SetupZoneTileBlocks();
    mAddBlockTimers[1] = 0;
    mAddBlockTimers[0] = mAddBlockTimers[1];
}

void MultiPieceZoneScene::SetPlayerSides() {
    mPlayerSides[0] = 0;
    mPlayerSides[1] = 1;
    mPlayerSides[2] = 0;
    mPlayerSides[3] = 1;
}

void MultiPieceZoneScene::SetupEntranceActorsThenEnterState() {
    SetPlayerSides();
    SetupEntranceActors();
    mState = MULTI_ZONE_STATE_ADD_AND_ADVANCE_PIECES;
}

void MultiPieceZoneScene::AdvanceMainState() {
    AddPieces();
    AdvancePieces();
    AdvanceEntranceActors();
    FinishIfEndingSidePiecesGone();
}

void MultiPieceZoneScene::AdvancePiecesAndEntranceActors() {
    AdvancePieces();
    AdvanceEntranceActors();
}

void MultiPieceZoneScene::ClearPieceStatus() {
    for (s32 i = 0; i < 84; i++) {
        mPieces[i].mPresent = 0;
        mPieces[i].mIsVisible = 0;
        mPieces[i].mTouchIndex = 0;
        mPieces[i].mPlayerSide = 0;
    }
}

void MultiPieceZoneScene::AddPieces() {
    if (mIsEnding != 0) {
        return;
    }
    for (s32 i = 0; i < 2; i++) {
        if (mAddBlockTimers[i] != 0) {
            mAddBlockTimers[i]--;
        }
    }
    if (mAddedPieceCount >= 80) {
        return;
    }
    if (mAddTimer != 0) {
        mAddTimer--;
        if ((s16) mAddTimer < 0) {
            mAddTimer = 0;
        }
        return;
    }
    for (s32 i = 0; i < 2; i++) {
        for (s32 j = 0; j < 84; j++) {
            if (mPieces[j].mPresent == 0 && mAddBlockTimers[i] == 0) {
                mPieces[j].mPresent = 1;
                mPieces[j].mState = MULTI_ZONE_PIECE_STATE_TIMER_THEN_SHOW;
                mPieces[j].mStep = MULTI_ZONE_PIECE_STEP_SET_RISE_SPEED;
                mPieces[j].mTimer = MULTI_ZONE_PIECE_SHOW_DELAY_FRAMES;
                mPieces[j].mLifeTimer = MULTI_ZONE_PIECE_LIFE_FRAMES;
                mPieces[j].mPosX = 0x80000;
                mPieces[j].mTouchIndex = 255;
                mPieces[j].mPlayerSide = i;
                if (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15 & 1) != 0) {
                    mPieces[j].mPosY = 0x8000;
                    mPieces[j].mAngle = (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 9 >> 15) << 11) + 0x2000;
                    StartEntranceActor(0, i);
                } else {
                    mPieces[j].mPosY = 0xb8000;
                    mPieces[j].mAngle = (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 9 >> 15) << 11) + 0xa000;
                    StartEntranceActor(1, i);
                }
                if (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 8 >> 15 & 1) != 0) {
                    mPieces[j].mSide = 1;
                } else {
                    mPieces[j].mSide = 0;
                }
                mAddedPieceCount++;
                break;
            }
        }
    }
    mAddTimer = MULTI_ZONE_ADD_DELAY_FRAMES;
    if (mAddedPieceCount >= 40) {
        mAddTimer = MULTI_ZONE_ADD_DELAY_LONGEST_FRAMES;
        return;
    }
    if (mAddedPieceCount >= 26) {
        mAddTimer = MULTI_ZONE_ADD_DELAY_LONGER_FRAMES;
    }
}

void MultiPieceZoneScene::AdvancePieces() {
    for (s32 i = 0; i < 84; i++) {
        if (mPieces[i].mPresent != 0) {
            (this->*gPieceStateFuncs[mPieces[i].mState])(i);
            AdvancePieceImage(i);
        }
    }
    StartLaunchesByZoneCount();
}

void MultiPieceZoneScene::DrawPieces() {
    for (s32 i = 0; i < 84; i++) {
        if (mPieces[i].mIsVisible != 0) {
            u8 imageGroup = mPieces[i].mImageGroup;
            u8 imageIndex = mPieces[i].mImageIndex;
            u8 imageNumber = mPieces[i].mSide != 0 ? gSideOneImageIndices[imageGroup][imageIndex]
                                                   : gSideZeroImageIndices[imageGroup][imageIndex];
            s32 line = mPieces[i].mPosY >> 12;
            s32 column = mPieces[i].mPosX >> 12;
            s32 screenIndex;
            if (mPlayerSides[gOwnParticipantIndex] == 0) {
                if (mPieces[i].mPlayerSide == 0) {
                    screenIndex = 0;
                } else {
                    screenIndex = 1;
                }
            } else {
                if (mPieces[i].mPlayerSide == 1) {
                    screenIndex = 0;
                } else {
                    screenIndex = 1;
                }
            }
            DrawEntriesOnScreen(gPieceImageTable[imageNumber], column, line, screenIndex, 1);
        }
    }
}

void MultiPieceZoneScene::StartLaunchesByZoneCount() {
    s32 playerSideZeroPieceSideZeroTop, playerSideZeroPieceSideZeroBottom, playerSideOnePieceSideZeroTop,
        playerSideOnePieceSideZeroBottom, playerSideZeroPieceSideOneTop, playerSideZeroPieceSideOneBottom,
        playerSideOnePieceSideOneTop, playerSideOnePieceSideOneBottom;
    playerSideZeroPieceSideZeroTop = playerSideZeroPieceSideZeroBottom = playerSideOnePieceSideZeroTop =
        playerSideOnePieceSideZeroBottom = playerSideZeroPieceSideOneTop = playerSideZeroPieceSideOneBottom =
            playerSideOnePieceSideOneTop = playerSideOnePieceSideOneBottom = 0;
    for (s32 i = 0; i < 84; i++) {
        if (mPieces[i].mPresent != 0 && mPieces[i].mState == MULTI_ZONE_PIECE_STATE_MOVE_IN_ZONE) {
            if (mPieces[i].mPlayerSide == 0) {
                if (mPieces[i].mSide != 0) {
                    if (mPieces[i].mPosY < 0x60000) {
                        playerSideZeroPieceSideOneTop++;
                    } else {
                        playerSideZeroPieceSideOneBottom++;
                    }
                } else {
                    if (mPieces[i].mPosY < 0x60000) {
                        playerSideZeroPieceSideZeroTop++;
                    } else {
                        playerSideZeroPieceSideZeroBottom++;
                    }
                }
            } else {
                if (mPieces[i].mSide != 0) {
                    if (mPieces[i].mPosY < 0x60000) {
                        playerSideOnePieceSideOneTop++;
                    } else {
                        playerSideOnePieceSideOneBottom++;
                    }
                } else {
                    if (mPieces[i].mPosY < 0x60000) {
                        playerSideOnePieceSideZeroTop++;
                    } else {
                        playerSideOnePieceSideZeroBottom++;
                    }
                }
            }
        }
    }
    if (playerSideZeroPieceSideZeroTop >= 5) {
        StartLaunchOfZoneHalf(0);
    }
    if (playerSideZeroPieceSideZeroBottom >= 10) {
        mAddBlockTimers[1] = 420;
        StartLaunchOfZoneHalf(1);
    }
    if (playerSideZeroPieceSideOneTop >= 5) {
        StartLaunchOfZoneHalf(2);
    }
    if (playerSideZeroPieceSideOneBottom >= 10) {
        mAddBlockTimers[1] = 420;
        StartLaunchOfZoneHalf(3);
    }
    if (playerSideOnePieceSideZeroTop >= 5) {
        StartLaunchOfZoneHalf(4);
    }
    if (playerSideOnePieceSideZeroBottom >= 10) {
        StartLaunchOfZoneHalf(5);
        mAddBlockTimers[0] = 420;
    }
    if (playerSideOnePieceSideOneTop >= 5) {
        StartLaunchOfZoneHalf(6);
    }
    if (playerSideOnePieceSideOneBottom >= 10) {
        StartLaunchOfZoneHalf(7);
        mAddBlockTimers[0] = 420;
    }
}

void MultiPieceZoneScene::FinishIfEndingSidePiecesGone() {
    if (mIsEnding == 0) {
        return;
    }
    for (s32 i = 0; i < 84; i++) {
        if (mPieces[i].mPresent != 0 && mEndingSide == mPieces[i].mPlayerSide) {
            return;
        }
    }
    s32 isOtherSide[4];
    for (s32 i = 0; i < 4; i++) {
        isOtherSide[i] = 0;
    }
    for (s32 i = 0; i < 4; i++) {
        if (mEndingSide != mPlayerSides[i]) {
            isOtherSide[i] = 1;
        }
    }
    if (isOtherSide[gOwnParticipantIndex] != 0) {
        StartLiveSceneState(9);
    } else {
        StartLiveSceneState(11);
    }
    mState = MULTI_ZONE_STATE_ADVANCE_PIECES_ACTORS;
    SetLowMusicTargetBigStepFlagOn();
}

void MultiPieceZoneScene::AdvanceTimerThenShow(s32 pieceIndex) {
    if (mPieces[pieceIndex].mTimer != 0) {
        mPieces[pieceIndex].mTimer--;
        return;
    }
    mPieces[pieceIndex].mIsVisible = 1;
    mPieces[pieceIndex].mSpeed = 0x999;
    mPieces[pieceIndex].mImageGroup = MULTI_ZONE_PIECE_IMAGE_GROUP_MOVING;
    mPieces[pieceIndex].mImageIndex = 0;
    mPieces[pieceIndex].mState = MULTI_ZONE_PIECE_STATE_MOVING;
}

void MultiPieceZoneScene::AdvanceLifeTimerAndMove(s32 pieceIndex) {
    s64 columnFactor;
    s32 tableIndex;
    s64 tableValue;
    if (mPieces[pieceIndex].mLifeTimer != 0) {
        if (mIsEnding == 0) {
            mPieces[pieceIndex].mLifeTimer--;
        }
        if ((s16) mPieces[pieceIndex].mLifeTimer < 0) {
            mPieces[pieceIndex].mLifeTimer = 0;
        }
        if (mPieces[pieceIndex].mLifeTimer <= 128) {
            if (mPieces[pieceIndex].mImageGroup != MULTI_ZONE_PIECE_IMAGE_GROUP_EXPIRING) {
                mPieces[pieceIndex].mImageGroup = MULTI_ZONE_PIECE_IMAGE_GROUP_EXPIRING;
            }
        }
    } else {
        mPieces[pieceIndex].mLifeTimer = 0;
        mPieces[pieceIndex].mState = MULTI_ZONE_PIECE_STATE_HOLD_ON_REMOVAL;
        mPieces[pieceIndex].mImageGroup = MULTI_ZONE_PIECE_IMAGE_GROUP_REMOVAL;
        mPieces[pieceIndex].mImageIndex = 0;
        mPieces[pieceIndex].mImageShownFrames = 0;
        if (mIsEnding == 0) {
            mEndingSide = mPieces[pieceIndex].mPlayerSide;
        }
        mIsEnding = 1;
        StartRemovalOfPiecesOnSide(pieceIndex);
        return;
    }
    tableValue = FX_CosIdx(mPieces[pieceIndex].mAngle);
    columnFactor = tableValue;
    columnFactor = (s64) columnFactor;
    mPieces[pieceIndex].mPosX += (s32) (columnFactor * mPieces[pieceIndex].mSpeed + 0x800 >> 12);
    tableIndex = (mPieces[pieceIndex].mAngle >> 4) * 2;
    mPieces[pieceIndex].mPosY += MUL_FIXED12_ROUNDED(FX_SinCosTable_[tableIndex], mPieces[pieceIndex].mSpeed);
    ReflectAtWallsAndCorners(pieceIndex);
    StartDragIfPressed(pieceIndex);
    mPieces[pieceIndex].mLastPosX = mPieces[pieceIndex].mPosX;
    mPieces[pieceIndex].mLastPosY = mPieces[pieceIndex].mPosY;
}

void MultiPieceZoneScene::AdvanceDragUntilRelease(s32 pieceIndex) {
    u8 touchIndex = mPieces[pieceIndex].mTouchIndex;
    if (gTouchRecords[touchIndex].mDown == 0) {
        StopDragAndEnterZones(pieceIndex);
        return;
    }
    mPieces[pieceIndex].mPosX = gTouchRecords[touchIndex].mX * 0x1000 - mPieces[pieceIndex].mGrabOffsetX;
    mPieces[pieceIndex].mPosY = (gTouchRecords[touchIndex].mY << 12) - mPieces[pieceIndex].mGrabOffsetY;
    ReflectAtWallsAndCorners(pieceIndex);
    if (mPieces[pieceIndex].mState == MULTI_ZONE_PIECE_STATE_MOVING) {
        return;
    }
    mPieces[pieceIndex].mPosX = (gTouchRecords[touchIndex].mX << 12) - mPieces[pieceIndex].mGrabOffsetX;
    mPieces[pieceIndex].mPosY = (gTouchRecords[touchIndex].mY << 12) - mPieces[pieceIndex].mGrabOffsetY;
    mPieces[pieceIndex].mLastPosX = mPieces[pieceIndex].mPosX;
    mPieces[pieceIndex].mLastPosY = mPieces[pieceIndex].mPosY;
}

void MultiPieceZoneScene::AdvanceTimerThenStartRemoval(s32 pieceIndex) {
    if (mPieces[pieceIndex].mTimer != 0) {
        mPieces[pieceIndex].mTimer--;
        if ((s16) mPieces[pieceIndex].mTimer < 0) {
            mPieces[pieceIndex].mTimer = 0;
        }
        return;
    }
    mPieces[pieceIndex].mState = MULTI_ZONE_PIECE_STATE_HOLD_ON_REMOVAL;
    mPieces[pieceIndex].mImageGroup = MULTI_ZONE_PIECE_IMAGE_GROUP_REMOVAL;
    mPieces[pieceIndex].mImageIndex = 0;
    mPieces[pieceIndex].mImageShownFrames = 0;
}

const s32 gEntranceActorPosY[4] = {8, 0xb8, 8, 0xb8};
const u16 gZoneTileBlockFrameCounts[8] = {2, 4, 1, 2, 1, 0x78, 2, 1};
const s32 gCycleActorPosY[4] = {0x10, 0xb4, 0x10, 0xb4};
const s32 gZoneTileBlockColumns[8] = {1, 1, 0x19, 0x19, 1, 1, 0x19, 0x19};
const s32 gZoneTileBlockRows[8] = {0, 0xe, 0, 0xe, 0, 0xe, 0, 0xe};
u8 gSideOneZoneImageIndices[2] = {2, 3};
u8 gSideOneExpiringImageIndices[4] = {0xc, 0xd, 0xe, 0xf};
u8 gPieceMovingImageFrameCounts[4] = {5, 5, 5, 5};
u8 gSideOneMovingImageIndices[4] = {6, 7, 6, 7};
u8 gSideZeroRemovalImageIndices[6] = {0x10, 0x13, 0x14, 0x15, 0x16, 0x17};
const u16 *gZoneTileBlockTiles[4] = {gSideZeroTopTiles, gSideZeroBottomTiles, gSideOneTopTiles, gSideOneBottomTiles};

void MultiPieceZoneScene::NopStateHandler(s32 pieceIndex) {}

void MultiPieceZoneScene::AdvanceMoveInZone(s32 pieceIndex) {
    s16 lineFactor;
    s16 columnFactor;
    columnFactor = FX_CosIdx(mPieces[pieceIndex].mAngle);
    mPieces[pieceIndex].mPosX += MUL_FIXED12_ROUNDED(columnFactor, mPieces[pieceIndex].mSpeed);
    lineFactor = FX_SinIdx(mPieces[pieceIndex].mAngle);
    mPieces[pieceIndex].mPosY += MUL_FIXED12_ROUNDED(lineFactor, mPieces[pieceIndex].mSpeed);
    s32 column = mPieces[pieceIndex].mPosX >> 12;
    s32 line = mPieces[pieceIndex].mPosY >> 12;
    if (mPieces[pieceIndex].mSide != 0) {
        if (column - 12 < 200) {
            mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosX = 868352;
        }
        if (column + 12 > 256) {
            mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosX = 999424;
        }
        if (line - 12 < 8) {
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosY = 81920;
        } else if (line + 12 > 184) {
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosY = 704512;
        } else if (line < 96 && line + 12 > 72) {
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosY = 245760;
        } else if (line > 96 && line - 12 < 136) {
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosY = 606208;
        }
    } else {
        if (column + 12 > 56) {
            mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosX = 180224;
        }
        if (column - 12 < 0) {
            mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosX = 49152;
        }
        if (line - 12 < 8) {
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosY = 81920;
        } else if (line + 12 > 184) {
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosY = 704512;
        } else if (line < 96 && line + 12 > 72) {
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosY = 245760;
        } else if (line > 96 && line - 12 < 136) {
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosY = 606208;
        }
    }
}

void MultiPieceZoneScene::AdvanceByStep(s32 pieceIndex) {
    (this->*gPieceStepFuncs[mPieces[pieceIndex].mStep])(pieceIndex);
}

void MultiPieceZoneScene::SetRiseSpeedAndNextStep(s32 pieceIndex) {
    mPieces[pieceIndex].mSpeed = 0x4000;
    mPieces[pieceIndex].mStep++;
}

void MultiPieceZoneScene::AdvanceRiseOffscreenThenRelocate(s32 pieceIndex) {
    mPieces[pieceIndex].mPosY -= mPieces[pieceIndex].mSpeed;
    mPieces[pieceIndex].mSpeed += 256;
    if (mPieces[pieceIndex].mPosY >> 12 >= -24) {
        return;
    }
    if (mIsEnding != 0) {
        mPieces[pieceIndex].mPresent = 0;
        mPieces[pieceIndex].mIsVisible = 0;
        return;
    }
    mPieces[pieceIndex].mStep++;
    s32 newColumn = (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 15 >> 15) + 1) << 4;
    s32 newLine = (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 11 >> 15) + 1) << 4;
    if (newLine <= 80 || newLine >= 128) {
        if (newColumn <= 64) {
            newColumn += 64;
        }
        if (newColumn >= 192) {
            newColumn -= 64;
        }
    }
    mPieces[pieceIndex].mPosX = newColumn << 12;
    mPieces[pieceIndex].mPosY = (newLine - 208) << 12;
    mPieces[pieceIndex].mTargetPosY = newLine << 12;
    mPieces[pieceIndex].mSpeed = 0x2000;
    mPieces[pieceIndex].mPlayerSide ^= 1;
}

void MultiPieceZoneScene::AdvanceFallToTargetY(s32 pieceIndex) {
    mPieces[pieceIndex].mPosY += mPieces[pieceIndex].mSpeed;
    mPieces[pieceIndex].mSpeed += 256;
    if (mPieces[pieceIndex].mPosY >= mPieces[pieceIndex].mTargetPosY) {
        mPieces[pieceIndex].mPosY = mPieces[pieceIndex].mTargetPosY;
        mPieces[pieceIndex].mStep++;
    }
}

void MultiPieceZoneScene::AdvanceRestartPiece(s32 pieceIndex) {
    mPieces[pieceIndex].mState = MULTI_ZONE_PIECE_STATE_TIMER_THEN_SHOW;
    mPieces[pieceIndex].mStep = MULTI_ZONE_PIECE_STEP_SET_RISE_SPEED;
    mPieces[pieceIndex].mTouchIndex = 255;
    mPieces[pieceIndex].mLifeTimer = MULTI_ZONE_PIECE_LIFE_FRAMES;
    mPieces[pieceIndex].mAngle = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 32 >> 15) << 11;
}

void MultiPieceZoneScene::AdvancePieceImage(s32 pieceIndex) {
    mPieces[pieceIndex].mImageShownFrames++;
    s32 imageGroup = mPieces[pieceIndex].mImageGroup;
    u16 *shownFramesPtr = &mPieces[pieceIndex].mImageShownFrames;
    s32 imageIndex = mPieces[pieceIndex].mImageIndex;
    u8 *imageIndexPtr = &mPieces[pieceIndex].mImageIndex;
    if (imageGroup != MULTI_ZONE_PIECE_IMAGE_GROUP_REMOVAL && imageGroup != 0 && mIsEnding == 0) {
        mPieces[pieceIndex].mPlayingSoundId =
            StartOrRenewEntryIdAndSetupTracks(mPieces[pieceIndex].mPlayingSoundId, 1, 0x15e, 4, 0, 0,
                                              ComputeSoundPanFromFixedX(mPieces[pieceIndex].mPosX), 0);
    }
    if (*shownFramesPtr >= gPieceImageFrameCountsByGroup[imageGroup][imageIndex]) {
        *shownFramesPtr = 0;
        imageIndex++;
        if (imageGroup != MULTI_ZONE_PIECE_IMAGE_GROUP_REMOVAL &&
            mPieces[pieceIndex].mState != MULTI_ZONE_PIECE_STATE_DRAGGING &&
            (imageGroup != 0 || mPieces[pieceIndex].mState != MULTI_ZONE_PIECE_STATE_MOVE_IN_ZONE) && mIsEnding == 0 &&
            mPieces[pieceIndex].mPresent == 1) {
            if (mPieces[pieceIndex].mSide != 0) {
                StartSoundWithPanFromFixedX(NCS_SE_MGS_BSTEP_B, mPieces[pieceIndex].mPosX);
            } else {
                StartSoundWithPanFromFixedX(NCS_SE_MGS_BSTPE_R, mPieces[pieceIndex].mPosX);
            }
        }
        if (imageGroup == MULTI_ZONE_PIECE_IMAGE_GROUP_REMOVAL && imageIndex == 1) {
            StartSoundWithPanFromFixedX(NCS_SE_MGS_BOMBOM, mPieces[pieceIndex].mPosX);
        }
    }
    if (imageIndex >= gPieceImageCountByGroup[imageGroup]) {
        if (imageGroup == MULTI_ZONE_PIECE_IMAGE_GROUP_REMOVAL) {
            mPieces[pieceIndex].mPresent = 0;
            mPieces[pieceIndex].mIsVisible = 0;
        }
        imageIndex = 0;
    }
    *imageIndexPtr = imageIndex;
}

void MultiPieceZoneScene::ReflectAtWallsAndCorners(s32 pieceIndex) {
    s32 cornerNumber = 0;
    s32 column = mPieces[pieceIndex].mPosX >> 12;
    s32 line = mPieces[pieceIndex].mPosY >> 12;
    if (column + 12 > 256) {
        mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
        mPieces[pieceIndex].mPosX = 999424;
    } else if (column - 12 < 0) {
        mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
        mPieces[pieceIndex].mPosX = 49152;
    }
    if (line + 12 > 184) {
        mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
        mPieces[pieceIndex].mPosY = 704512;
    } else if (line - 12 < 8) {
        mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
        mPieces[pieceIndex].mPosY = 81920;
    }
    column = mPieces[pieceIndex].mPosX >> 12;
    line = mPieces[pieceIndex].mPosY >> 12;
    if (column - 12 < 56 && line - 12 < 72) {
        s32 horizontalDistance = column - 8;
        s32 verticalDistance = line - 24;
        if (horizontalDistance > verticalDistance) {
            mPieces[pieceIndex].mPosX = 278528;
            mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
        } else if (horizontalDistance < verticalDistance) {
            mPieces[pieceIndex].mPosY = 344064;
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
        } else {
            mPieces[pieceIndex].mPosX = 278528;
            mPieces[pieceIndex].mPosY = 344064;
            mPieces[pieceIndex].mAngle = mPieces[pieceIndex].mAngle + 0x8000;
        }
        cornerNumber = 1;
    }
    if (column - 12 < 56 && line + 12 > 136) {
        s32 horizontalDistance = column - 8;
        s32 verticalDistance = 184 - line;
        if (horizontalDistance > verticalDistance) {
            mPieces[pieceIndex].mPosX = 278528;
            mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
        } else if (horizontalDistance < verticalDistance) {
            mPieces[pieceIndex].mPosY = 507904;
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
        } else {
            mPieces[pieceIndex].mPosX = 278528;
            mPieces[pieceIndex].mPosY = 507904;
            mPieces[pieceIndex].mAngle = mPieces[pieceIndex].mAngle + 0x8000;
        }
        cornerNumber = 2;
    }
    if (column + 12 > 200 && line - 12 < 72) {
        s32 horizontalDistance = 248 - column;
        s32 verticalDistance = line - 24;
        if (horizontalDistance > verticalDistance) {
            mPieces[pieceIndex].mPosX = 770048;
            mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
        } else if (horizontalDistance < verticalDistance) {
            mPieces[pieceIndex].mPosY = 344064;
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
        } else {
            mPieces[pieceIndex].mPosX = 770048;
            mPieces[pieceIndex].mPosY = 344064;
            mPieces[pieceIndex].mAngle = mPieces[pieceIndex].mAngle + 0x8000;
        }
        cornerNumber = 3;
    }
    if (column + 12 > 200 && line + 12 > 136) {
        s32 horizontalDistance = 248 - column;
        s32 verticalDistance = 184 - line;
        if (horizontalDistance > verticalDistance) {
            mPieces[pieceIndex].mPosX = 770048;
            mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
        } else if (horizontalDistance < verticalDistance) {
            mPieces[pieceIndex].mPosY = 507904;
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
        } else {
            mPieces[pieceIndex].mPosX = 770048;
            mPieces[pieceIndex].mPosY = 507904;
            mPieces[pieceIndex].mAngle = mPieces[pieceIndex].mAngle + 0x8000;
        }
        cornerNumber = 4;
    }
    if (cornerNumber == 0) {
        return;
    }
    if (mPieces[pieceIndex].mState != MULTI_ZONE_PIECE_STATE_DRAGGING) {
        return;
    }
    cornerNumber--;
    if (mPieces[pieceIndex].mTouchIndex != 0) {
        cornerNumber += 4;
    }
    if (mZoneTileBlocks[cornerNumber].mState == MULTI_ZONE_BLOCK_STATE_NOP) {
        return;
    }
    StopDragAndEnterZones(pieceIndex);
}

void MultiPieceZoneScene::StartDragIfPressed(s32 pieceIndex) {
    if (mIsEnding != 0) {
        return;
    }
    for (s32 i = 0; i < 4; i++) {
        BOOL isPressed = FALSE;
        if (gTouchRecords[i].mDown != 0 && gTouchRecords[i].mDownChanged != 0) {
            isPressed = TRUE;
        }
        if (isPressed != 0 && (gParticipantFlags[i] & 2) != 0 && mPieces[i].mTouchIndex == 255 &&
            mPlayerSides[i] == mPieces[pieceIndex].mPlayerSide && mIsTouchDragging[i] == 0) {
            s32 columnOffset = gTouchRecords[i].mX - (mPieces[pieceIndex].mPosX >> 12);
            s32 lineOffset = gTouchRecords[i].mY - (mPieces[pieceIndex].mPosY >> 12);
            if (columnOffset <= 12 && columnOffset >= -12 && lineOffset <= 15 && lineOffset >= -15) {
                mIsTouchDragging[i] = 1;
                mPieces[pieceIndex].mTouchIndex = i;
                mPieces[pieceIndex].mImageGroup = MULTI_ZONE_PIECE_IMAGE_GROUP_MOVING;
                mPieces[pieceIndex].mState = MULTI_ZONE_PIECE_STATE_DRAGGING;
                mPieces[pieceIndex].mGrabOffsetX = columnOffset << 12;
                mPieces[pieceIndex].mGrabOffsetY = lineOffset << 12;
                StartSoundWithPanFromFixedX(NCS_SE_MGS_TUKAMU, mPieces[pieceIndex].mPosX);
                return;
            }
        }
    }
}

void MultiPieceZoneScene::EnterOwnZoneIfInside(s32 pieceIndex) {
    s32 column = mPieces[pieceIndex].mPosX >> 12;
    s32 line = mPieces[pieceIndex].mPosY >> 12;
    if (mPieces[pieceIndex].mSide != 0) {
        if (column <= 200) {
            return;
        }
        if (line >= 72 && line <= 136) {
            return;
        }
        mPieces[pieceIndex].mState = MULTI_ZONE_PIECE_STATE_MOVE_IN_ZONE;
        mPieces[pieceIndex].mImageGroup = MULTI_ZONE_PIECE_IMAGE_GROUP_ZONE;
        mPieces[pieceIndex].mImageIndex = 0;
        mPieces[pieceIndex].mImageShownFrames = 0;
        mPieces[pieceIndex].mSpeed = 0x999;
        StartSoundWithPanFromFixedX(NCS_SE_MGS_BSMKDWN, mPieces[pieceIndex].mPosX);
    } else {
        if (column >= 56) {
            return;
        }
        if (line >= 72 && line <= 136) {
            return;
        }
        mPieces[pieceIndex].mState = MULTI_ZONE_PIECE_STATE_MOVE_IN_ZONE;
        mPieces[pieceIndex].mImageGroup = MULTI_ZONE_PIECE_IMAGE_GROUP_ZONE;
        mPieces[pieceIndex].mImageIndex = 0;
        mPieces[pieceIndex].mImageShownFrames = 0;
        mPieces[pieceIndex].mSpeed = 0x999;
        StartSoundWithPanFromFixedX(NCS_SE_MGS_BSMKDWN, mPieces[pieceIndex].mPosX);
    }
}

void MultiPieceZoneScene::StartEndingIfInOtherZone(s32 pieceIndex) {
    s32 column = mPieces[pieceIndex].mPosX >> 12;
    s32 line = mPieces[pieceIndex].mPosY >> 12;
    if (mPieces[pieceIndex].mSide != 0) {
        if (column >= 56) {
            return;
        }
        if (line >= 72 && line <= 136) {
            return;
        }
        if (mIsEnding == 0) {
            mEndingSide = mPieces[pieceIndex].mPlayerSide;
        }
        mIsEnding = 1;
        mPieces[pieceIndex].mLifeTimer = 0;
        mPieces[pieceIndex].mState = MULTI_ZONE_PIECE_STATE_HOLD_ON_REMOVAL;
        mPieces[pieceIndex].mImageGroup = MULTI_ZONE_PIECE_IMAGE_GROUP_REMOVAL;
        mPieces[pieceIndex].mImageIndex = 0;
        mPieces[pieceIndex].mImageShownFrames = 0;
        StartRemovalOfPiecesOnSide(pieceIndex);
    } else {
        if (column <= 200) {
            return;
        }
        if (line >= 72 && line <= 136) {
            return;
        }
        if (mIsEnding == 0) {
            mEndingSide = mPieces[pieceIndex].mPlayerSide;
        }
        mIsEnding = 1;
        mPieces[pieceIndex].mLifeTimer = 0;
        mPieces[pieceIndex].mState = MULTI_ZONE_PIECE_STATE_HOLD_ON_REMOVAL;
        mPieces[pieceIndex].mImageGroup = MULTI_ZONE_PIECE_IMAGE_GROUP_REMOVAL;
        mPieces[pieceIndex].mImageIndex = 0;
        mPieces[pieceIndex].mImageShownFrames = 0;
        StartRemovalOfPiecesOnSide(pieceIndex);
    }
}

void MultiPieceZoneScene::StartRemovalOfPiecesOnSide(s32 pieceIndex) {
    for (s32 i = 0; i < 84; i++) {
        if (mPieces[i].mPresent != 0 && i != pieceIndex && mPieces[i].mPlayerSide == mPieces[pieceIndex].mPlayerSide) {
            mPieces[i].mState = MULTI_ZONE_PIECE_STATE_TIMER_THEN_REMOVE;
            mPieces[i].mTimer = MULTI_ZONE_PIECE_REMOVAL_DELAY_FRAMES;
        }
    }
}

void MultiPieceZoneScene::StopDragAndEnterZones(s32 pieceIndex) {
    mIsTouchDragging[mPieces[pieceIndex].mTouchIndex] = 0;
    mPieces[pieceIndex].mState = MULTI_ZONE_PIECE_STATE_MOVING;
    mPieces[pieceIndex].mLifeTimer += 64;
    mPieces[pieceIndex].mTouchIndex = 255;
    EnterOwnZoneIfInside(pieceIndex);
    StartEndingIfInOtherZone(pieceIndex);
}

void MultiPieceZoneScene::ClearEntranceActorFlags() {
    for (s32 i = 0; i < 4; i++) {
        mEntranceActors[i].mPresent = 0;
        mEntranceActors[i].mIsVisible = 0;
    }
}

void MultiPieceZoneScene::SetupEntranceActors() {
    for (s32 i = 0; i < 4; i++) {
        mEntranceActors[i].mPresent = 1;
        mEntranceActors[i].mIsVisible = 1;
        mEntranceActors[i].mState = MULTI_ZONE_ENTRANCE_STATE_CLEAR_COUNTER;
        mEntranceActors[i].mPosX = gEntranceActorPosX[i] << 12;
        mEntranceActors[i].mPosY = gEntranceActorPosY[i] << 12;
        mEntranceActors[i].mImageIndex = 0;
        mEntranceActors[i].mImageShownFrames = 0;
        if ((i & 2) != 0) {
            mEntranceActors[i].mPlayerSide = 1;
        } else {
            mEntranceActors[i].mPlayerSide = 0;
        }
    }
}

void MultiPieceZoneScene::AdvanceEntranceActors() {
    for (s32 i = 0; i < 4; i++) {
        if (mEntranceActors[i].mPresent != 0) {
            (this->*gEntranceActorStateFuncs[mEntranceActors[i].mState])(i);
        }
    }
}

void MultiPieceZoneScene::ClearEntranceActorCounter(s32 recordIndex) {
    mEntranceActors[recordIndex].mImageShownFrames = 0;
}

void MultiPieceZoneScene::AdvanceEntranceFrameUp(s32 recordIndex) {
    mEntranceActors[recordIndex].mImageShownFrames++;
    if (mEntranceActors[recordIndex].mImageShownFrames < 5) {
        return;
    }
    mEntranceActors[recordIndex].mImageShownFrames = 0;
    mEntranceActors[recordIndex].mImageIndex++;
    s32 isOddRecord = recordIndex & 1;
    if (isOddRecord == 0) {
        if (mEntranceActors[recordIndex].mImageIndex == 2 || mEntranceActors[recordIndex].mImageIndex == 4) {
            if ((recordIndex & 2) != 0) {
                mCycleActors[2].mPosY += 0x8000;
            } else {
                mCycleActors[0].mPosY += 0x8000;
            }
        }
    }
    if (mEntranceActors[recordIndex].mImageIndex == 3 && isOddRecord != 0) {
        StartCycleActor(recordIndex, mEntranceActors[recordIndex].mPlayerSide);
    }
    if (mEntranceActors[recordIndex].mImageIndex >= 4) {
        mEntranceActors[recordIndex].mState = MULTI_ZONE_ENTRANCE_STATE_FRAME_UP_HELD;
    }
}

void MultiPieceZoneScene::NopEntranceActorStateHandler(s32 recordIndex) {}

void MultiPieceZoneScene::AdvanceEntranceFrameDown(s32 recordIndex) {
    if (mEntranceActors[recordIndex].mImageIndex != 0) {
        mEntranceActors[recordIndex].mImageShownFrames++;
        if (mEntranceActors[recordIndex].mImageShownFrames >= 3) {
            mEntranceActors[recordIndex].mImageShownFrames = 0;
            mEntranceActors[recordIndex].mImageIndex--;
        }
    } else {
        mEntranceActors[recordIndex].mState = MULTI_ZONE_ENTRANCE_STATE_CLEAR_COUNTER;
    }
}

void MultiPieceZoneScene::DrawEntranceActors() {
    for (s32 i = 0; i < 4; i++) {
        if (mEntranceActors[i].mIsVisible != 0) {
            s32 column = mEntranceActors[i].mPosX >> 12;
            s32 line = mEntranceActors[i].mPosY >> 12;
            u8 imageIndex = mEntranceActors[i].mImageIndex;
            OamSourceEntry *image = ((i & 1) != 0) ? (gOddActorImages[imageIndex]) : (gEvenActorImages[imageIndex]);
            s32 screenIndex;
            if (mPlayerSides[gOwnParticipantIndex] == 0) {
                if (mEntranceActors[i].mPlayerSide == 0) {
                    screenIndex = 0;
                } else {
                    screenIndex = 1;
                }
            } else {
                if (mEntranceActors[i].mPlayerSide == 1) {
                    screenIndex = 0;
                } else {
                    screenIndex = 1;
                }
            }
            DrawEntriesOnScreen(image, column, line, screenIndex, 2);
        }
    }
}

void MultiPieceZoneScene::StartEntranceActor(s32 isBottom, s32 side) {
    s32 recordIndex = isBottom;
    if (side != 0) {
        recordIndex += 2;
    }
    if (mEntranceActors[recordIndex].mState != MULTI_ZONE_ENTRANCE_STATE_CLEAR_COUNTER) {
        return;
    }
    mEntranceActors[recordIndex].mState = MULTI_ZONE_ENTRANCE_STATE_FRAME_UP;
    StartSound2(NCS_SE_MGS_DOOROPN);
    if ((recordIndex & 1) != 0) {
        return;
    }
    StartCycleActor(recordIndex, mEntranceActors[recordIndex].mPlayerSide);
}

void MultiPieceZoneScene::ClearCycleActorStates() {
    for (s32 i = 0; i < 4; i++) {
        mCycleActors[i].mIsActive = 0;
        mCycleActors[i].mIsShown = 0;
    }
}

void MultiPieceZoneScene::StartCycleActor(s32 recordIndex, u16 side) {
    mCycleActors[recordIndex].mIsActive = 1;
    mCycleActors[recordIndex].mIsShown = 1;
    mCycleActors[recordIndex].mPosX = 0x80000;
    mCycleActors[recordIndex].mPosY = gCycleActorPosY[recordIndex] << 12;
    mCycleActors[recordIndex].mImageShownFrames = 0;
    mCycleActors[recordIndex].mImageIndex = 0;
    mCycleActors[recordIndex].mPlayerSide = side;
}

void MultiPieceZoneScene::AdvanceCycleActors() {
    for (s32 i = 0; i < 4; i++) {
        if (mCycleActors[i].mIsActive != 0) {
            mCycleActors[i].mImageShownFrames++;
            if (mCycleActors[i].mImageShownFrames >= 4) {
                mCycleActors[i].mImageShownFrames = 0;
                mCycleActors[i].mImageIndex++;
                mCycleActors[i].mImageIndex &= 3;
            }
        }
    }
}

void MultiPieceZoneScene::DrawCycleActors() {
    for (s32 i = 0; i < 4; i++) {
        if (mCycleActors[i].mIsShown != 0) {
            s32 column = mCycleActors[i].mPosX >> 12;
            s32 line = mCycleActors[i].mPosY >> 12;
            u8 imageIndex = mCycleActors[i].mImageIndex;
            OamSourceEntry *image =
                ((i & 1) != 0) ? (gOddCycleActorFrames[imageIndex]) : (gEvenCycleActorFrames[imageIndex]);
            s32 screenIndex;
            if (mPlayerSides[gOwnParticipantIndex] == 0) {
                if (mCycleActors[i].mPlayerSide == 0) {
                    screenIndex = 0;
                } else {
                    screenIndex = 1;
                }
            } else {
                if (mCycleActors[i].mPlayerSide == 1) {
                    screenIndex = 0;
                } else {
                    screenIndex = 1;
                }
            }
            DrawEntriesOnScreen(image, column, line, screenIndex, 2);
        }
    }
}

void MultiPieceZoneScene::SetupZoneTileBlocks() {
    for (s32 i = 0; i < 8; i++) {
        mZoneTileBlocks[i].mPosX = gZoneTileBlockColumns[i];
        mZoneTileBlocks[i].mPosY = gZoneTileBlockRows[i];
        mZoneTileBlocks[i].mImageShownFrames = 0;
        mZoneTileBlocks[i].mState = MULTI_ZONE_BLOCK_STATE_NOP;
    }
}

void MultiPieceZoneScene::AdvanceZoneTileBlocks() {
    for (s32 i = 0; i < 8; i++) {
        (this->*gZoneTileBlockStateFuncs[mZoneTileBlocks[i].mState])(i);
    }
}

void MultiPieceZoneScene::StartLaunchOfZoneHalf(s32 slotIndex) {
    if (mZoneTileBlocks[slotIndex].mState != MULTI_ZONE_BLOCK_STATE_NOP) {
        return;
    }
    for (s32 i = 0; i < 84; i++) {
        s32 playerSide = (slotIndex & 4) != 0 ? 1 : 0;
        s32 pieceSide = (slotIndex & 2) != 0 ? 1 : 0;
        if (mPieces[i].mPresent != 0 && mPieces[i].mState == MULTI_ZONE_PIECE_STATE_MOVE_IN_ZONE &&
            playerSide == mPieces[i].mPlayerSide && pieceSide == mPieces[i].mSide) {
            s32 sideAndHalf = slotIndex & 3;
            if ((sideAndHalf & 1) && mPieces[i].mPosY >= 0x60000) {
                mPieces[i].mState = MULTI_ZONE_PIECE_STATE_BY_STEP;
                mPieces[i].mStep = MULTI_ZONE_PIECE_STEP_SET_RISE_SPEED;
            }
            if (!(sideAndHalf & 1) && mPieces[i].mPosY <= 0x60000) {
                mPieces[i].mState = MULTI_ZONE_PIECE_STATE_BY_STEP;
                mPieces[i].mStep = MULTI_ZONE_PIECE_STEP_SET_RISE_SPEED;
            }
        }
    }
    StartSound2(NCS_SE_MGT_CUR_KORA_CLASH);
    mZoneTileBlocks[slotIndex].mState = MULTI_ZONE_BLOCK_STATE_ADVANCE_IMAGE;
    mZoneTileBlocks[slotIndex].mImageShownFrames = 0;
    mZoneTileBlocks[slotIndex].mFrameIndex = 0;
}

const u8 gZoneTileBlockSecondRowCounts[9] = {7, 9, 8, 9, 8, 9, 8, 7, 6};
const s32 gEntranceActorPosX[4] = {0x80, 0x80, 0x80, 0x80};
const u16 gSideZeroBottomTiles[72] = {
    0xe324, 0xe300, 0xe343, 0xe2e0, 0xe2e1, 0xe2e2, 0xe344, 0xe320, 0xe303, 0xe360, 0xe362, 0xe363,
    0xc30e, 0xc30e, 0xc30e, 0xc30e, 0xc30e, 0xc30e, 0xd240, 0xd200, 0xd240, 0xd200, 0xd240, 0xd200,
    0xd260, 0xd279, 0xd27a, 0xd27b, 0xd27c, 0xd220, 0xd240, 0xd299, 0xd29a, 0xd29b, 0xd29c, 0xd200,
    0xd260, 0xd2b9, 0xd2ba, 0xd2bb, 0xd2bc, 0xd220, 0xd240, 0xd2d9, 0xd2da, 0xd2db, 0xd2dc, 0xd200,
    0xd260, 0xd220, 0xd260, 0xd220, 0xd260, 0xd220, 0xe267, 0xe267, 0xe267, 0xe267, 0xe267, 0xe267,
    0xe32d, 0xe32e, 0xe32f, 0xe330, 0xe331, 0xe332, 0xe34d, 0xe34e, 0xe34f, 0xe350, 0xe351, 0xe352};
const u16 gSideOneTopTiles[72] = {
    0xe2f6, 0xe2f7, 0xe2f8, 0xe2fc, 0xe2f7, 0xe2f8, 0xe316, 0xe317, 0xe318, 0xe31c, 0xe317, 0xe318,
    0xe336, 0xe337, 0xe338, 0xe33c, 0xe337, 0xe338, 0xb380, 0xb381, 0xb380, 0xb381, 0xb380, 0xb381,
    0xb3a0, 0xb28b, 0xb28c, 0xb28d, 0xb28e, 0xb3a1, 0xb380, 0xb2ab, 0xb2ac, 0xb2ad, 0xb2ae, 0xb381,
    0xb3a0, 0xb2cb, 0xb2cc, 0xb2cd, 0xb2ce, 0xb3a1, 0xb380, 0xb2eb, 0xb2ec, 0xb2ed, 0xb2ee, 0xb381,
    0xb3a0, 0xb3a1, 0xb3a0, 0xb3a1, 0xb3a0, 0xb3a1, 0xe267, 0xe267, 0xe267, 0xe267, 0xe267, 0xe267,
    0xe32d, 0xe32e, 0xe32f, 0xe330, 0xe331, 0xe332, 0xe34d, 0xe34e, 0xe34f, 0xe350, 0xe351, 0xe352};
const u16 gSideOneBottomTiles[72] = {
    0xe343, 0xe341, 0xe342, 0xe343, 0xe344, 0xe320, 0xe363, 0xe361, 0xe362, 0xe363, 0xe364, 0xe340,
    0xc30e, 0xc30e, 0xc30e, 0xc30e, 0xc30e, 0xc30e, 0xb380, 0xb381, 0xb380, 0xb381, 0xb380, 0xb381,
    0xb3a0, 0xb28f, 0xb290, 0xb291, 0xb292, 0xb3a1, 0xb380, 0xb2af, 0xb2b0, 0xb2b1, 0xb2b2, 0xb381,
    0xb3a0, 0xb2cf, 0xb2d0, 0xb2d1, 0xb2d2, 0xb3a1, 0xb380, 0xb2ef, 0xb2f0, 0xb2f1, 0xb2f2, 0xb381,
    0xb3a0, 0xb3a1, 0xb3a0, 0xb3a1, 0xb3a0, 0xb3a1, 0xe267, 0xe267, 0xe267, 0xe267, 0xe267, 0xe267,
    0xe32d, 0xe32e, 0xe32f, 0xe330, 0xe331, 0xe332, 0xe34d, 0xe34e, 0xe34f, 0xe350, 0xe351, 0xe352};

inline MultiPieceZoneSceneIndexFn MultiPieceZoneScene::AdvanceLifeTimerAndMoveFunc() {
    return &MultiPieceZoneScene::AdvanceLifeTimerAndMove;
}

const u16 gSideZeroTopTiles[72] = {
    0xe2f7, 0xe2f8, 0xe2fb, 0xe30a, 0xe30b, 0xe30c, 0xe317, 0xe318, 0xe31b, 0xe32a, 0xe32b, 0xe32c,
    0xe337, 0xe338, 0xe33b, 0xe34a, 0xe34b, 0xe34c, 0xd240, 0xd200, 0xd240, 0xd200, 0xd240, 0xd200,
    0xd260, 0xd275, 0xd276, 0xd277, 0xd278, 0xd220, 0xd240, 0xd295, 0xd296, 0xd297, 0xd298, 0xd200,
    0xd260, 0xd2b5, 0xd2b6, 0xd2b7, 0xd2b8, 0xd220, 0xd240, 0xd2d5, 0xd2d6, 0xd2d7, 0xd2d8, 0xd200,
    0xd260, 0xd220, 0xd260, 0xd220, 0xd260, 0xd220, 0xe267, 0xe267, 0xe267, 0xe267, 0xe267, 0xe267,
    0xe32d, 0xe32e, 0xe32f, 0xe330, 0xe331, 0xe332, 0xe34d, 0xe34e, 0xe34f, 0xe350, 0xe351, 0xe352};

MultiPieceZoneSceneVoidNoArgFn gPieceGameStateFuncs[3] = {
    MultiPieceZoneScene::HandlerForGroup2(HANDLER_SETUP_ENTRANCE_ACTORS_THEN_ENTER_STATE),
    MultiPieceZoneScene::AdvanceMainStateFunc(),
    MultiPieceZoneScene::HandlerForGroup2(HANDLER_ADVANCE_PIECES_AND_ENTRANCE_ACTORS)};

MultiPieceZoneSceneIndexFn gPieceStateFuncs[7] = {
    MultiPieceZoneScene::HandlerForGroup1(HANDLER_ADVANCE_TIMER_THEN_SHOW),
    MultiPieceZoneScene::AdvanceLifeTimerAndMoveFunc(),
    MultiPieceZoneScene::HandlerForGroup3(HANDLER_ADVANCE_DRAG_UNTIL_RELEASE),
    MultiPieceZoneScene::HandlerForGroup3(HANDLER_ADVANCE_TIMER_THEN_START_REMOVAL),
    MultiPieceZoneScene::HandlerForGroup3(HANDLER_NOP_STATE_HANDLER),
    MultiPieceZoneScene::HandlerForGroup3(HANDLER_ADVANCE_MOVE_IN_ZONE),
    MultiPieceZoneScene::HandlerForGroup4(HANDLER_ADVANCE_BY_STEP)};

MultiPieceZoneSceneIndexFn gPieceStepFuncs[4] = {
    MultiPieceZoneScene::HandlerForGroup3(HANDLER_SET_RISE_SPEED_AND_NEXT_STEP),
    MultiPieceZoneScene::HandlerForGroup4(HANDLER_ADVANCE_RISE_OFFSCREEN_THEN_RELOCATE),
    MultiPieceZoneScene::HandlerForGroup3(HANDLER_ADVANCE_FALL_TO_TARGET_Y),
    MultiPieceZoneScene::HandlerForGroup4(HANDLER_ADVANCE_RESTART_PIECE)};

MultiPieceZoneSceneIndexFn gEntranceActorStateFuncs[4] = {
    MultiPieceZoneScene::HandlerForGroup1(HANDLER_CLEAR_ENTRANCE_ACTOR_COUNTER),
    MultiPieceZoneScene::HandlerForGroup1(HANDLER_ADVANCE_ENTRANCE_FRAME_UP),
    MultiPieceZoneScene::HandlerForGroup4(HANDLER_NOP_ENTRANCE_ACTOR_STATE_HANDLER),
    MultiPieceZoneScene::HandlerForGroup3(HANDLER_ADVANCE_ENTRANCE_FRAME_DOWN)};

MultiPieceZoneSceneIndexFn gZoneTileBlockStateFuncs[3] = {
    MultiPieceZoneScene::HandlerForGroup1(HANDLER_NOP_ZONE_TILE_BLOCK_STATE_HANDLER),
    MultiPieceZoneScene::HandlerForGroup3(HANDLER_ADVANCE_ZONE_TILE_BLOCK_IMAGE),
    MultiPieceZoneScene::HandlerForGroup3(HANDLER_STOP_ZONE_TILE_BLOCK_AND_WRITE)};

u8 *gPieceImageFrameCountsByGroup[4] = {gPieceZoneImageFrameCounts, gPieceMovingImageFrameCounts,
                                        gPieceExpiringImageFrameCounts, gPieceRemovalImageFrameCounts};
KindTableRecord gMultiPieceZoneSceneRecord = {
    {CreateMultiPieceZoneScene, 0x16f, 0x16f}, 1, 8, gMultiPieceZoneSceneArchiveSlots};

void MultiPieceZoneScene::NopZoneTileBlockStateHandler(s32 slotIndex) {}

void MultiPieceZoneScene::AdvanceZoneTileBlockImage(s32 slotIndex) {
    mZoneTileBlocks[slotIndex].mImageShownFrames++;
    if (mZoneTileBlocks[slotIndex].mImageShownFrames <
        gZoneTileBlockFrameCounts[mZoneTileBlocks[slotIndex].mFrameIndex]) {
        return;
    }
    mZoneTileBlocks[slotIndex].mImageShownFrames = 0;
    mZoneTileBlocks[slotIndex].mFrameIndex++;
    WriteZoneTileBlock(slotIndex);
    if (mZoneTileBlocks[slotIndex].mFrameIndex >= 8) {
        mZoneTileBlocks[slotIndex].mImageShownFrames = 0;
        mZoneTileBlocks[slotIndex].mState = MULTI_ZONE_BLOCK_STATE_NOP;
    }
}

void MultiPieceZoneScene::StopZoneTileBlockAndWrite(s32 slotIndex) {
    mZoneTileBlocks[slotIndex].mState = MULTI_ZONE_BLOCK_STATE_NOP;
    WriteZoneTileBlock(slotIndex);
}

void MultiPieceZoneScene::WriteZoneTileBlock(s32 slotIndex) {
    u16 *tileDest;
    u16 tileIndex;
    s32 i;
    s32 j;
    u8 secondStartRow = 9 - gZoneTileBlockSecondRowCounts[mZoneTileBlocks[slotIndex].mFrameIndex];
    tileIndex = 0;
    for (i = 0; i < 9; i++) {
        if (i == secondStartRow) {
            tileIndex = 18;
        }
        if (mPlayerSides[gOwnParticipantIndex] == 0) {
            if ((slotIndex & 4) != 0) {
                tileDest =
                    BG3_SCR_U16() + mZoneTileBlocks[slotIndex].mPosX + ((i + mZoneTileBlocks[slotIndex].mPosY) * 32);
            } else {
                tileDest = SUB_BG3_SCR_U16() + mZoneTileBlocks[slotIndex].mPosX +
                           ((i + mZoneTileBlocks[slotIndex].mPosY) * 32);
            }
        } else {
            if ((slotIndex & 4) != 0) {
                tileDest = SUB_BG3_SCR_U16() + mZoneTileBlocks[slotIndex].mPosX +
                           ((i + mZoneTileBlocks[slotIndex].mPosY) * 32);
            } else {
                tileDest =
                    BG3_SCR_U16() + mZoneTileBlocks[slotIndex].mPosX + ((i + mZoneTileBlocks[slotIndex].mPosY) * 32);
            }
        }
        for (j = 0; j < 6; j++) {
            MIi_CpuClear16(gZoneTileBlockTiles[slotIndex & 3][tileIndex], tileDest, 2);
            tileDest++;
            tileIndex++;
        }
    }
}

