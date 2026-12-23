#include "ov128/common.h"
#include "main/course_table.h"
#include "ov130/mgvs_sound_ids.h"
#include "registers.h"
#include "ov128/piece_zone_scene.h"
#include "types.h"
#include "main/view_bounds_checks.h"
#include "main/textured_strip.h"
#include "ov128/lane_bridge_scene.h"
#include "main/touch_record.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/file_loading.h"
#include "main/random_init_from_ticks.h"
#include "main/display_and_geometry_init.h"
#include "ov127/matrix_entry.h"
#include "ov128/value_table_scene.h"
#include "ov128/two_camera_scene.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "uncompress_to_halfwords.h"
#include "fixed12.h"
#include "ov127/upper_entry_records.h"
#include "ov127/odd_cycle_actor_frames.h"
#include "ov127/even_cycle_actor_frames.h"
#include "ov127/piece_image_entries.h"
#include "ov127/piece_burst_entries.h"
#include "ov127/odd_actor_images.h"
#include "ov127/even_actor_images.h"

#define PIECE_ZONE_PIECE_REMOVAL_DELAY_FRAMES 32
#define PIECE_ZONE_PIECE_SHOW_DELAY_FRAMES 4
#define PIECE_ZONE_PIECE_LIFE_FRAMES 512
#define PIECE_ZONE_SCENE_END_DELAY_FRAMES 96

static inline s32 MultiplyFixed12Rounded(s32 multiplicand, s32 multiplier) {
    return ((s64) multiplicand * multiplier + 0x800) >> 12;
}

const s32 gEntranceActorX[2] = {0x80, 0x80};
const s32 gZoneActorY[2] = {0x50, 0x50};
const u16 gPieceAddDelays[16] = {0x60, 0x60, 0x60, 0x48, 0x30, 0x60, 0x48, 0x48,
                                 0x60, 0x20, 0x60, 0x48, 0x60, 0x60, 0x60, 0x60};
const s32 gZoneActorX[2] = {0, 0x100};
const s32 gEntranceActorY[2] = {8, 0xb8};
const s32 gCycleActorY[2] = {0x10, 0xb4};

u8 gPieceZoneFrameIndicesSideOne[2] = {2, 3};
u8 gPieceZoneFrameLengths[2] = {8, 8};
u8 gPieceZoneFrameIndicesSideZero[2] = {0, 1};
u8 gPieceExpiringFrameIndicesSideZero[4] = {0xa, 0xb, 0xe, 0xf};
u8 gPieceFrameCounts[4] = {2, 4, 4, 6};
u8 gPieceMovingFrameLengths[4] = {5, 5, 5, 5};
u8 gPieceExpiringFrameIndicesSideOne[4] = {0xc, 0xd, 0xe, 0xf};
u8 gPieceExpiringFrameLengths[4] = {3, 3, 3, 3};
u8 gPieceMovingFrameIndicesSideOne[4] = {6, 7, 6, 7};
u8 gPieceMovingFrameIndicesSideZero[4] = {4, 5, 4, 5};
u8 gPieceRemovalFrameLengths[6] = {0xc, 6, 6, 6, 6, 6};
u8 gPieceRemovalFrameIndicesSideZero[6] = {0x10, 0x13, 0x14, 0x15, 0x16, 0x17};
u8 gPieceRemovalFrameIndicesSideOne[6] = {0x11, 0x13, 0x14, 0x15, 0x16, 0x17};

u8 *gPieceFrameIndicesSideZero[4] = {gPieceZoneFrameIndicesSideZero, gPieceMovingFrameIndicesSideZero,
                                     gPieceExpiringFrameIndicesSideZero, gPieceRemovalFrameIndicesSideZero};
u8 *gPieceFrameIndicesSideOne[4] = {gPieceZoneFrameIndicesSideOne, gPieceMovingFrameIndicesSideOne,
                                    gPieceExpiringFrameIndicesSideOne, gPieceRemovalFrameIndicesSideOne};
u8 *gPieceFrameLengths[4] = {gPieceZoneFrameLengths, gPieceMovingFrameLengths, gPieceExpiringFrameLengths,
                             gPieceRemovalFrameLengths};
s32 gPieceZoneSceneArchiveSlots[2] = {12, 47};

KindTableRecord gPieceZoneSceneRecord = {{CreatePieceZoneScene, 344, 344}, 1, 8, gPieceZoneSceneArchiveSlots};
OamSourceEntry *gPieceEntries[24] = {
    gPieceEntry0,         gPieceEntry1,         gPieceEntry2,         gPieceEntry3,        gPieceEntry4,
    gPieceEntry5,         gPieceEntry6,         gPieceEntry7,         gPieceEntry8,        gPieceEntry9,
    gPieceEntry10,        gPieceEntry11,        gPieceEntry12,        gPieceEntry13,       gPieceEntry14,
    gPieceEntry15,        gPieceEntry16,        gPieceEntry17,        gPieceEntry18,       gPieceEntry19,
    gPieceImage20Entries, gPieceImage21Entries, gPieceImage22Entries, gPieceImage23Entries};

Process *CreatePieceZoneScene(void) {
    return new PieceZoneScene();
}

s32 PieceZoneScene::TryInitOnCreate() {
    gMainDispcntFlags |= 8;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 2;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x1210;
    void *fileData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMROOM_NCG_BIN);
    UncompressToHalfwords(fileData, BG3_CHAR_U8() + 0x2000);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMROOM_NCL_BIN);
    GX_LoadBGPltt(fileData, 96, 416);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MG_BG_BOMROOM_UP_NSC_BIN);
    UncompressToHalfwords(fileData, G2_GetBG3ScrPtr());
    FreeBlockIfNotNull(fileData);
    gMainDispcntFlags |= 4;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 1;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x9410;
    fileData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_ELEVATOR_NSC_BIN);
    MIi_CpuClear16(0xb100, G2_GetBG2ScrPtr(), 0x1000);
    UncompressToHalfwords(fileData, G2_GetBG2ScrPtr());
    FreeBlockIfNotNull(fileData);
    gMainDispcntFlags |= 1;
    reg_G2_BG0CNT &= ~3;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & 0x43) | 0x5610;
    fileData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MG_BLUE_SHADOW_NSC_BIN);
    UncompressToHalfwords(fileData, G2_GetBG0ScrPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_LIGHT_UP_NSC_BIN);
    UncompressToHalfwords(fileData, BG0_SCR_U8() + 0x800);
    FreeBlockIfNotNull(fileData);
    G2x_SetBlendAlpha_(&reg_G2_BLDCNT, 1, 28, 4, 3);
    void *objCharacterData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BOMTHROW_NCG_BIN);
    void *paletteData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BOMTHROW_NCL_BIN);
    UncompressToHalfwords(objCharacterData, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(paletteData, 0, 256);
    gSubDispcntFlags |= 8;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 2;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x210;
    fileData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMROOM_NCG_BIN);
    UncompressToHalfwords(fileData, SUB_BG3_CHAR_U8() + 0x2000);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MGVS_BG_BOMROOM_NCL_BIN);
    GXS_LoadBGPltt(fileData, 96, 416);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_BOMTHROW_D_2D_MG_BG_BOMROOM_DOWN_NSC_BIN);
    UncompressToHalfwords(fileData, G2S_GetBG3ScrPtr());
    FreeBlockIfNotNull(fileData);
    UncompressToHalfwords(objCharacterData, SUB_OBJ_VRAM_PTR);
    GXS_LoadOBJPltt(paletteData, 0, 256);
    FreeBlockIfNotNull(objCharacterData);
    FreeBlockIfNotNull(paletteData);
    ResetAll();
    SetupEntranceActors();
    SetupZoneActors();
    SetupTopActor();
    mState = PIECE_ZONE_SCENE_STATE_SET_FLAGS_ONCE;
    mGainedAmount = 0;
    SetScreenGap(32);
    SetLatestValueAndBeatBestIfLive(0);
    return 1;
}

s32 PieceZoneScene::AdvanceOnExecute() {
    if (mStateHoldTimer != 0) {
        mStateHoldTimer--;
        if ((s16) mStateHoldTimer <= 0) {
            mStateHoldTimer = 0;
        }
    } else {
        (this->*gMainStateAdvanceFuncs[mState])();
        AdvanceCycleActors();
        AdvanceOffsetState();
    }
    return 1;
}

s32 PieceZoneScene::DrawObject() {
    DrawLatestValueAndEntry();
    DrawZoneActors();
    DrawTopActor();
    DrawGainedAmount();
    DrawEntranceActors();
    DrawPieces();
    DrawCycleActors();
    DrawFixedEntry();
    return 1;
}

void PieceZoneScene::ResetForStartCode(s32 startCode) {
    ResetAll();
    mGainedAmount = 0;
    mState = PIECE_ZONE_SCENE_STATE_SETUP_ACTORS;
    G2x_SetBlendAlpha_(&reg_G2_BLDCNT, 1, 28, 4, 3);
    SetMainBg0Scroll(0, 0);
}

void PieceZoneScene::ResetAll() {
    ClearPieces();
    mAddTimer = 0;
    mPickedSide = 255;
    mGainDelayFrames = 0;
    mEndKind = PIECE_ZONE_END_KIND_NONE;
    mAddedPieceCount = 0;
    mStateHoldTimer = 0;
    mIsGainedAmountShown = 0;
    mIsPiecesFrozen = 0;
    mAddToggle = 0;
    SetLatestValueAndBeatBestIfLive(0);
    ClearEntranceActorFlags();
    ClearZoneActorFlags();
    ClearTopActorFlags();
    ClearCycleActorStates();
    ClearOffsetState();
    SetFixedEntryShown();
}

void PieceZoneScene::SetupActorsThenEnterState() {
    SetupEntranceActors();
    SetupZoneActors();
    SetupTopActor();
    mState = PIECE_ZONE_SCENE_STATE_SET_FLAGS_ONCE;
}

void PieceZoneScene::SetFlagsOnceAndEnterState() {
    if (mBlinkCycles == 0) {
        mIsEntryEnabled = 1;
        mBlinkCycles = 1;
        mEntryBlinkFrames = 0;
    }
    mState = PIECE_ZONE_SCENE_STATE_ACTORS_AND_PIECES;
}

void PieceZoneScene::AdvanceEntranceActorsAndPieces() {
    AdvanceEntranceActors();
    AddPieces();
    AdvancePieces();
    FinishIfZoneFull();
}

void PieceZoneScene::AdvanceStepAndActors() {
    (this->*gMainStepAdvanceFuncs[mStep])();
    AdvanceEntranceActors();
    AdvanceZoneActors();
    AdvanceTopActor();
}

void PieceZoneScene::AdvanceTimerThenFinish() {
    if (mStepTimer == 0) {
        return;
    }
    mStepTimer--;
    if ((s16) mStepTimer > 0) {
        return;
    }
    mStepTimer = 0;
    StartStateAndClearRevealIfLive(16);
    mIsEntryEnabled = 0;
}

void PieceZoneScene::AdvanceTimerThenMovePiecesToEdge() {
    AdvancePieces();
    if (mStepTimer != 0) {
        mStepTimer--;
        if ((s16) mStepTimer < 0) {
            mStepTimer = 0;
        }
        return;
    }
    if (mEndKind != PIECE_ZONE_END_KIND_NONE) {
        s32 isAnyMovedPieceSideSet = 0;
        s32 movedPieceCount = 0;
        for (s32 pieceIndex = 0; pieceIndex < 112; pieceIndex++) {
            if (mPieces[pieceIndex].mSlotState != PIECE_ZONE_PIECE_SLOT_STATE_FREE) {
                if (mPieces[pieceIndex].mState != PIECE_ZONE_PIECE_STATE_BY_STEP) {
                    mPieces[pieceIndex].mState = PIECE_ZONE_PIECE_STATE_BY_STEP;
                    mPieces[pieceIndex].mStep = PIECE_ZONE_PIECE_STEP_MOVE_TO_SIDE_EDGE;
                    mPieces[pieceIndex].mSpeed = 0x4000;
                    movedPieceCount++;
                    if (mPieces[pieceIndex].mSide != 0) {
                        isAnyMovedPieceSideSet = 1;
                    }
                }
            }
        }
        if (movedPieceCount != 0) {
            StartSound2(NCS_SE_MGS_BWHIST);
            if (mEndKind == PIECE_ZONE_END_KIND_BOTH_SIDES) {
                StartZoneActor(0);
                StartZoneActor(1);
            } else {
                StartZoneActor(isAnyMovedPieceSideSet);
            }
        }
    } else {
        for (s32 pieceIndex = 0; pieceIndex < 112; pieceIndex++) {
            if (mPieces[pieceIndex].mSlotState != PIECE_ZONE_PIECE_SLOT_STATE_FREE) {
                if (mPieces[pieceIndex].mState == PIECE_ZONE_PIECE_STATE_MOVE_IN_ZONE) {
                    if (mFullSide == mPieces[pieceIndex].mSide) {
                        mPieces[pieceIndex].mState = PIECE_ZONE_PIECE_STATE_BY_STEP;
                        mPieces[pieceIndex].mStep = PIECE_ZONE_PIECE_STEP_MOVE_TO_SIDE_EDGE;
                        mPieces[pieceIndex].mSpeed = 0x4000;
                    }
                }
            }
        }
        StartSound2(NCS_SE_MGS_BWHIST);
        StartZoneActor(mFullSide);
    }
    mStep = PIECE_ZONE_SCENE_STEP_ASSIGN_SLOTS;
}

void PieceZoneScene::AdvancePiecesThenAssignSlots() {
    AdvancePieces();
    s32 notAtGridSlotCount = 0;
    s32 notOffscreenCount = 0;
    for (s32 pieceIndex = 0; pieceIndex < 112; pieceIndex++) {
        if (mPieces[pieceIndex].mSlotState != PIECE_ZONE_PIECE_SLOT_STATE_FREE) {
            if (mPieces[pieceIndex].mState == PIECE_ZONE_PIECE_STATE_BY_STEP) {
                u8 step = mPieces[pieceIndex].mStep;
                if (step != PIECE_ZONE_PIECE_STEP_IDLE_OFFSCREEN) {
                    notOffscreenCount++;
                }
                if (step != PIECE_ZONE_PIECE_STEP_IDLE_AT_GRID_SLOT) {
                    notAtGridSlotCount++;
                }
            }
        }
    }
    if (notOffscreenCount == 0) {
        if (mOffsetState == 0) {
            AssignGridSlots();
        }
    }
    if (notAtGridSlotCount != 0) {
        return;
    }
    StartTopActorFrameDown();
    mStepTimer = 16;
    mStep = PIECE_ZONE_SCENE_STEP_GAIN_PER_PIECE;
    mIsGainedAmountShown = 1;
}

BOOL PieceZoneScene::IsAnyLivePieceStepping() {
    for (s32 pieceIndex = 0; pieceIndex < 112; pieceIndex++) {
        if (mPieces[pieceIndex].mSlotState == PIECE_ZONE_PIECE_SLOT_STATE_LIVE) {
            if (mPieces[pieceIndex].mState == PIECE_ZONE_PIECE_STATE_BY_STEP) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

void PieceZoneScene::AdvanceGainPerPiece() {
    AdvancePieces();
    if (mStepTimer != 0) {
        mStepTimer--;
        if ((s16) mStepTimer > 0) {
            return;
        }
        mStepTimer = 0;
        mHoldTimer = 16;
        if (IsAnyLivePieceStepping() == 0) {
            return;
        }
        mOffsetState = 1;
        StartSound2(NCS_SE_MGS_ELEVAT0);
        return;
    }
    if (mHoldTimer != 0) {
        mHoldTimer--;
        return;
    }
    s32 pieceHandle = 0;
    for (s32 pieceIndex = 0; pieceIndex < 112; pieceIndex++) {
        if (mPieces[pieceIndex].mSlotState == PIECE_ZONE_PIECE_SLOT_STATE_LIVE) {
            if (mPieces[pieceIndex].mState == PIECE_ZONE_PIECE_STATE_BY_STEP) {
                if (mPieces[pieceIndex].mStep == PIECE_ZONE_PIECE_STEP_IDLE_AT_GRID_SLOT) {
                    pieceHandle = pieceIndex + 1;
                }
            }
        }
    }
    mGainDelayFrames++;
    if (mGainDelayFrames < 4) {
        return;
    }
    if (pieceHandle != 0) {
        mPieces[pieceHandle - 1].mSlotState = PIECE_ZONE_PIECE_SLOT_STATE_GAINED;
        mGainDelayFrames = 0;
        mGainedAmount++;
        StartSound2(NCS_SE_MGS_TOUCH2);
        return;
    }
    mGainDelayFrames = 0;
    mStepTimer = 64;
    mStep = PIECE_ZONE_SCENE_STEP_ADD_GAINED_VALUE;
}

void PieceZoneScene::AdvanceTimerThenAddGainedToValue() {
    AdvancePieces();
    if (mStepTimer != 0) {
        mStepTimer--;
        if ((s16) mStepTimer < 0) {
            mStepTimer = 0;
        }
        return;
    }
    for (s32 pieceIndex = 0; pieceIndex < 112; pieceIndex++) {
        if (mPieces[pieceIndex].mSlotState == PIECE_ZONE_PIECE_SLOT_STATE_GAINED) {
            if (mPieces[pieceIndex].mState == PIECE_ZONE_PIECE_STATE_BY_STEP) {
                if (mPieces[pieceIndex].mStep == PIECE_ZONE_PIECE_STEP_IDLE_AT_GRID_SLOT) {
                    mPieces[pieceIndex].mSlotState = PIECE_ZONE_PIECE_SLOT_STATE_FREE;
                    mPieces[pieceIndex].mIsVisible = 0;
                }
            }
        }
    }
    if (mEndKind != PIECE_ZONE_END_KIND_NONE) {
        mStepTimer = PIECE_ZONE_SCENE_END_DELAY_FRAMES;
        mState = PIECE_ZONE_SCENE_STATE_TIMER_THEN_FINISH;
        mStep = PIECE_ZONE_SCENE_STEP_MOVE_TO_EDGE;
        SetLatestValueAndBeatBestIfLive(GetLatestValueIfLive() + mGainedAmount);
    } else {
        SetLatestValueAndBeatBestIfLive(GetLatestValueIfLive() + mGainedAmount);
        mState = PIECE_ZONE_SCENE_STATE_ACTORS_AND_PIECES;
        mStep = PIECE_ZONE_SCENE_STEP_MOVE_TO_EDGE;
        mEndKind = PIECE_ZONE_END_KIND_NONE;
        mIsPiecesFrozen = 0;
    }
    mIsGainedAmountShown = 0;
    mGainedAmount = 0;
    SetMainBg0Scroll(0, 0);
}

void PieceZoneScene::ClearPieces() {
    for (s32 pieceIndex = 0; pieceIndex < 112; pieceIndex++) {
        mPieces[pieceIndex].mPosX = 0;
        mPieces[pieceIndex].mPosY = 0;
        mPieces[pieceIndex].mGrabOffsetX = 0;
        mPieces[pieceIndex].mGrabOffsetY = 0;
        mPieces[pieceIndex].mSpeed = 0;
        mPieces[pieceIndex].mUnk_14 = 0;
        mPieces[pieceIndex].mUnk_18 = 0;
        mPieces[pieceIndex].mLastPosX = 0;
        mPieces[pieceIndex].mLastPosY = 0;
        mPieces[pieceIndex].mPlayingSoundId = 0;
        mPieces[pieceIndex].mPlayingDragSoundId = 0;
        mPieces[pieceIndex].mAngle = 0;
        mPieces[pieceIndex].mFrameShownFrames = 0;
        mPieces[pieceIndex].mTimer = 0;
        mPieces[pieceIndex].mLifeTimer = 0;
        mPieces[pieceIndex].mFrameKind = PIECE_ZONE_PIECE_FRAME_KIND_ZONE;
        mPieces[pieceIndex].mFrameIndex = 0;
        mPieces[pieceIndex].mSide = 0;
        mPieces[pieceIndex].mState = PIECE_ZONE_PIECE_STATE_TIMER_THEN_SHOW;
        mPieces[pieceIndex].mSlotState = PIECE_ZONE_PIECE_SLOT_STATE_FREE;
        mPieces[pieceIndex].mStep = PIECE_ZONE_PIECE_STEP_MOVE_TO_SIDE_EDGE;
        mPieces[pieceIndex].mIsVisible = 0;
        mPieces[pieceIndex].mEndZoneNumber = 0;
        mPieces[pieceIndex].mGridSlot = 0;
        mPieces[pieceIndex].mIsRemoving = 0;
    }
}

void PieceZoneScene::HideSteppingPieces() {
    for (s32 pieceIndex = 0; pieceIndex < 112; pieceIndex++) {
        if (mPieces[pieceIndex].mSlotState != PIECE_ZONE_PIECE_SLOT_STATE_FREE) {
            if (mPieces[pieceIndex].mState == PIECE_ZONE_PIECE_STATE_BY_STEP) {
                mPieces[pieceIndex].mIsVisible = 0;
            }
        }
    }
}

void PieceZoneScene::AddPieces() {
    if (mAddTimer != 0) {
        mAddTimer--;
        if ((s16) mAddTimer < 0) {
            mAddTimer = 0;
        }
        return;
    }
    s32 stage = 0;
    s32 addedCount = mAddedPieceCount;
    if (addedCount >= 300) {
        stage = 12;
    } else if (addedCount >= 198) {
        stage = 11;
    } else if (addedCount >= 159) {
        stage = 10;
    } else if (addedCount >= 132) {
        stage = 9;
    } else if (addedCount >= 92) {
        stage = 8;
    } else if (addedCount >= 57) {
        stage = 7;
    } else if (addedCount >= 33) {
        stage = 6;
    } else if (addedCount >= 27) {
        stage = 5;
    } else if (addedCount >= 21) {
        stage = 4;
    } else if (addedCount >= 15) {
        stage = 3;
    } else if (addedCount >= 9) {
        stage = 2;
    } else if (addedCount >= 3) {
        stage = 1;
    }
    s32 slotSpacing = 0;
    s32 count = 1;
    if (stage >= 5) {
        count = 2;
    }
    if (stage == 9) {
        count = 1;
    }
    s32 entranceHandle = 0;
    if (stage == 7) {
        count = 2;
        entranceHandle = (mAddToggle & 1) + 1;
        mAddToggle ^= 1;
        slotSpacing = 0x3000;
    }
    if (stage == 8) {
        count = (mAddToggle & 1) + 2;
        entranceHandle = (mAddToggle & 1) + 1;
        mAddToggle ^= 1;
        if (count == 2) {
            slotSpacing = 0x3000;
        } else {
            slotSpacing = 0x1800;
        }
    }
    if (stage == 10) {
        count = 4;
        slotSpacing = 0x3000;
    }
    if (stage == 11) {
        count = 3;
        entranceHandle = (mAddToggle & 1) + 1;
        mAddToggle ^= 1;
        slotSpacing = 0x1800;
    }
    if (stage >= 12) {
        count = 6;
        slotSpacing = 0x1800;
    }
    for (s32 i = 0; i < count; i++) {
        for (s32 j = 0; j < 112; j++) {
            if (mPieces[j].mSlotState != PIECE_ZONE_PIECE_SLOT_STATE_FREE) {
                continue;
            }
            mPieces[j].mSlotState = PIECE_ZONE_PIECE_SLOT_STATE_LIVE;
            mPieces[j].mState = PIECE_ZONE_PIECE_STATE_TIMER_THEN_SHOW;
            mPieces[j].mStep = PIECE_ZONE_PIECE_STEP_MOVE_TO_SIDE_EDGE;
            mPieces[j].mGridSlot = 0;
            mPieces[j].mIsRemoving = 0;
            mPieces[j].mPosX = 0x80000;
            mPieces[j].mTimer = PIECE_ZONE_PIECE_SHOW_DELAY_FRAMES;
            mPieces[j].mLifeTimer = PIECE_ZONE_PIECE_LIFE_FRAMES;
            u32 word = AdvanceRandomState(&gTickSeededRandomState.mStateWord);
            mPieces[j].mSide = (word >> 16 & 0x7fff) * 2 >> 15;
            mPieces[j].mSpeed = 0x999;
            mPieces[j].mPlayingDragSoundId = 0;
            if (stage == 0) {
                mPieces[j].mSide = 1;
                StartEntranceActor(0);
            }
            if (stage <= 1) {
                mPieces[j].mAngle =
                    ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15 << 12) + 0x2000;
                mPieces[j].mPosY = 0;
            } else if (entranceHandle != 0) {
                if (entranceHandle == 1) {
                    mPieces[j].mAngle = i * slotSpacing + 0x2000;
                    mPieces[j].mPosY = 0;
                    StartEntranceActor(0);
                } else {
                    mPieces[j].mAngle = i * slotSpacing + 0xa000;
                    mPieces[j].mPosY = 0xb8000;
                    StartEntranceActor(1);
                }
            } else {
                if ((mAddedPieceCount & 1) != 0) {
                    if (slotSpacing != 0) {
                        mPieces[j].mAngle = slotSpacing * (i >> 1) + 0x2800;
                    } else {
                        mPieces[j].mAngle =
                            ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15 << 12) +
                            0x2000;
                    }
                    mPieces[j].mPosY = 0;
                    StartEntranceActor(0);
                } else {
                    if (slotSpacing != 0) {
                        mPieces[j].mAngle = slotSpacing * (i >> 1) + 0xa800;
                    } else {
                        mPieces[j].mAngle =
                            ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15 << 12) +
                            0xa000;
                    }
                    mPieces[j].mPosY = 0xb8000;
                    StartEntranceActor(1);
                }
            }
            mAddedPieceCount++;
            break;
        }
    }
    mAddTimer = gPieceAddDelays[stage];
}

void PieceZoneScene::AdvancePieces() {
    if (gTouchRecords[gTouchRecordIndex].mDown == 0) {
        mPickedSide = 255;
    }
    for (s32 pieceIndex = 0; pieceIndex < 112; pieceIndex++) {
        if (mPieces[pieceIndex].mSlotState != PIECE_ZONE_PIECE_SLOT_STATE_FREE) {
            (this->*gPieceStateAdvanceFuncs[mPieces[pieceIndex].mState])(pieceIndex);
            AdvancePieceFrame(pieceIndex);
        }
    }
}

void PieceZoneScene::AdvanceTimerThenShow(s32 pieceIndex) {
    if (mPieces[pieceIndex].mTimer != 0) {
        mPieces[pieceIndex].mTimer--;
        return;
    }
    mPieces[pieceIndex].mIsVisible = 1;
    mPieces[pieceIndex].mFrameKind = PIECE_ZONE_PIECE_FRAME_KIND_MOVING;
    mPieces[pieceIndex].mState = PIECE_ZONE_PIECE_STATE_MOVING;
}

void PieceZoneScene::AdvanceLifeTimerAndMove(s32 pieceIndex) {
    if (mPieces[pieceIndex].mLifeTimer != 0) {
        if (mIsPiecesFrozen == 0) {
            mPieces[pieceIndex].mLifeTimer--;
        }
        if ((s16) mPieces[pieceIndex].mLifeTimer < 0) {
            mPieces[pieceIndex].mLifeTimer = 0;
        }
        if (mPieces[pieceIndex].mLifeTimer <= 64) {
            mPieces[pieceIndex].mFrameKind = PIECE_ZONE_PIECE_FRAME_KIND_EXPIRING;
        }
    } else {
        mPieces[pieceIndex].mLifeTimer = 0;
        mPieces[pieceIndex].mState = PIECE_ZONE_PIECE_STATE_HOLD_ON_REMOVAL;
        mPieces[pieceIndex].mFrameKind = PIECE_ZONE_PIECE_FRAME_KIND_REMOVAL;
        mPieces[pieceIndex].mFrameIndex = 0;
        mPieces[pieceIndex].mFrameShownFrames = 0;
        mPieces[pieceIndex].mEndZoneNumber = 0;
        mPieces[pieceIndex].mIsRemoving = 1;
        StartEndFromPiece(pieceIndex);
        return;
    }
    if (mIsPiecesFrozen != 0) {
        return;
    }
    mPieces[pieceIndex].mPosX +=
        MultiplyFixed12Rounded(FX_CosIdx(mPieces[pieceIndex].mAngle), mPieces[pieceIndex].mSpeed);
    mPieces[pieceIndex].mPosY +=
        MultiplyFixed12Rounded(FX_SinIdx(mPieces[pieceIndex].mAngle), mPieces[pieceIndex].mSpeed);
    ReflectAtWalls(pieceIndex);
    PickPieceAtTouch(pieceIndex);
    mPieces[pieceIndex].mLastPosX = mPieces[pieceIndex].mPosX;
    mPieces[pieceIndex].mLastPosY = mPieces[pieceIndex].mPosY;
}

void PieceZoneScene::AdvanceDragUntilRelease(s32 pieceIndex) {
    if (mPickedSide == 255) {
        mPieces[pieceIndex].mState = PIECE_ZONE_PIECE_STATE_MOVING;
        mPieces[pieceIndex].mLifeTimer += 64;
        EnterOwnZoneIfInside(pieceIndex);
        StartRemovalIfInOtherZone(pieceIndex);
        return;
    }
    u8 touchRecordIndex = gTouchRecordIndex;
    s32 prevPixelX = mPieces[pieceIndex].mPosX >> 12;
    s32 prevPixelY = mPieces[pieceIndex].mPosY >> 12;
    mPieces[pieceIndex].mPosX = (gTouchRecords[touchRecordIndex].mX << 12) - mPieces[pieceIndex].mGrabOffsetX;
    mPieces[pieceIndex].mPosY = (gTouchRecords[touchRecordIndex].mY << 12) - mPieces[pieceIndex].mGrabOffsetY;
    ReflectAtWalls(pieceIndex);
    mPieces[pieceIndex].mPosX = (gTouchRecords[gTouchRecordIndex].mX << 12) - mPieces[pieceIndex].mGrabOffsetX;
    mPieces[pieceIndex].mPosY = (gTouchRecords[gTouchRecordIndex].mY << 12) - mPieces[pieceIndex].mGrabOffsetY;
    u8 wasOverZone = mPieces[pieceIndex].mIsOverZone;
    if (mPieces[pieceIndex].mSide != 0) {
        if (prevPixelX > 192 && prevPixelY > 64 && prevPixelY < 128) {
            mPieces[pieceIndex].mIsOverZone = 1;
        } else {
            mPieces[pieceIndex].mIsOverZone = 0;
        }
    } else {
        if (prevPixelX < 64 && prevPixelY > 64 && prevPixelY < 128) {
            mPieces[pieceIndex].mIsOverZone = 1;
        } else {
            mPieces[pieceIndex].mIsOverZone = 0;
        }
    }
    if (wasOverZone == 0 && mPieces[pieceIndex].mIsOverZone != 0) {
        StartSoundWithPanFromFixedX(NCS_SE_MGS_BOMEREA, mPieces[pieceIndex].mPosX);
    }
    mPieces[pieceIndex].mPlayingDragSoundId =
        StartOrRenewEntryIdAndSetupTracks(mPieces[pieceIndex].mPlayingDragSoundId, 1, 0x168, 4, 0, 0,
                                          ComputeSoundPanFromFixedX(mPieces[pieceIndex].mPosX), 0);
    mPieces[pieceIndex].mLastPosX = mPieces[pieceIndex].mPosX;
    mPieces[pieceIndex].mLastPosY = mPieces[pieceIndex].mPosY;
}

void PieceZoneScene::AdvanceTimerThenStartRemoval(s32 pieceIndex) {
    if (mPieces[pieceIndex].mTimer != 0) {
        mPieces[pieceIndex].mTimer--;
        if ((s16) mPieces[pieceIndex].mTimer < 0) {
            mPieces[pieceIndex].mTimer = 0;
        }
        return;
    }
    mPieces[pieceIndex].mState = PIECE_ZONE_PIECE_STATE_HOLD_ON_REMOVAL;
    mPieces[pieceIndex].mFrameKind = PIECE_ZONE_PIECE_FRAME_KIND_REMOVAL;
    mPieces[pieceIndex].mFrameIndex = 0;
    mPieces[pieceIndex].mFrameShownFrames = 0;
}

void PieceZoneScene::AdvanceHoldStateOnRemoval(s32 pieceIndex) {
    if (mPieces[pieceIndex].mIsRemoving == 0) {
        return;
    }
    if (mPieces[pieceIndex].mFrameIndex != 0) {
        return;
    }
    if (mPieces[pieceIndex].mFrameShownFrames != 1) {
        return;
    }
    StartSound2(NCS_SE_MGS_BYOYOMI);
    mStateHoldTimer = 96;
}

void PieceZoneScene::AdvanceMoveInZone(s32 pieceIndex) {
    mPieces[pieceIndex].mPosX +=
        MultiplyFixed12Rounded(FX_CosIdx(mPieces[pieceIndex].mAngle), mPieces[pieceIndex].mSpeed);
    mPieces[pieceIndex].mPosY +=
        MultiplyFixed12Rounded(FX_SinIdx(mPieces[pieceIndex].mAngle), mPieces[pieceIndex].mSpeed);
    s32 pixelX = mPieces[pieceIndex].mPosX >> 12;
    s32 pixelY = mPieces[pieceIndex].mPosY >> 12;
    if (mPieces[pieceIndex].mSide != 0) {
        if (pixelX + 12 > 256) {
            mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosX = 999424;
        } else if (pixelX - 12 < 192) {
            mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosX = 835584;
        }
        if (pixelY + 12 > 128) {
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosY = 475136;
        } else if (pixelY - 12 < 64) {
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosY = 311296;
        }
    } else {
        if (pixelX + 12 > 64) {
            mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosX = 212992;
        } else if (pixelX - 12 < 0) {
            mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosX = 49152;
        }
        if (pixelY + 12 > 128) {
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosY = 475136;
        } else if (pixelY - 12 < 64) {
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosY = 311296;
        }
    }
}

void PieceZoneScene::AdvanceByStep(s32 pieceIndex) {
    (this->*gPieceStepAdvanceFuncs[mPieces[pieceIndex].mStep])(pieceIndex);
}

void PieceZoneScene::AdvanceMoveToSideEdge(s32 pieceIndex) {
    s32 targetX = (mPieces[pieceIndex].mSide != 0) ? (256) : (0);
    s32 targetY = 96;
    u32 deltaY;
    s32 deltaX;
    deltaY = targetY;
    deltaX = targetX;
    deltaX -= mPieces[pieceIndex].mPosX >> 12;
    mPieces[pieceIndex].mAngle = ComputeAngleFromComponents(deltaY -= mPieces[pieceIndex].mPosY >> 12, deltaX);
    mPieces[pieceIndex].mPosX +=
        MultiplyFixed12Rounded(FX_CosIdx(mPieces[pieceIndex].mAngle), mPieces[pieceIndex].mSpeed);
    mPieces[pieceIndex].mPosY +=
        MultiplyFixed12Rounded(FX_SinIdx(mPieces[pieceIndex].mAngle), mPieces[pieceIndex].mSpeed);
    s32 edgeX = 0;
    s32 pixelX = mPieces[pieceIndex].mPosX >> 12;
    s32 pixelY = mPieces[pieceIndex].mPosY >> 12;
    if (mPieces[pieceIndex].mSide != 0) {
        edgeX = 256;
    }
    if (pixelX <= edgeX + 2 && pixelX >= edgeX - 2 && pixelY <= 98 && pixelY >= 94) {
        mPieces[pieceIndex].mStep = PIECE_ZONE_PIECE_STEP_MOVE_OFF_SCREEN;
        if (mPieces[pieceIndex].mSide != 0) {
            mPieces[pieceIndex].mAngle = 0;
        } else {
            mPieces[pieceIndex].mAngle = 0x8000;
        }
    }
    StartZoneActor(mPieces[pieceIndex].mSide);
}

void PieceZoneScene::AdvanceMoveOffscreen(s32 pieceIndex) {
    mPieces[pieceIndex].mPosX +=
        MultiplyFixed12Rounded(FX_CosIdx(mPieces[pieceIndex].mAngle), mPieces[pieceIndex].mSpeed);
    mPieces[pieceIndex].mPosY +=
        MultiplyFixed12Rounded(FX_SinIdx(mPieces[pieceIndex].mAngle), mPieces[pieceIndex].mSpeed);
    s32 pixelX = mPieces[pieceIndex].mPosX >> 12;
    if (mPieces[pieceIndex].mSide != 0) {
        if (pixelX >= 272) {
            mPieces[pieceIndex].mStep = PIECE_ZONE_PIECE_STEP_IDLE_OFFSCREEN;
            mPieces[pieceIndex].mPosX = 0x80000;
            mPieces[pieceIndex].mPosY = -0xf0000;
        }
    } else {
        if (pixelX <= -16) {
            mPieces[pieceIndex].mStep = PIECE_ZONE_PIECE_STEP_IDLE_OFFSCREEN;
            mPieces[pieceIndex].mPosX = 0x80000;
            mPieces[pieceIndex].mPosY = -0xf0000;
        }
    }
    StartZoneActor(mPieces[pieceIndex].mSide);
}

void PieceZoneScene::NopStateHandler(s32 pieceIndex) {}

void PieceZoneScene::AdvanceMoveToGridSlot(s32 pieceIndex) {
    s32 pieceX;
    s32 gridColumn;
    s32 columnOffsetX;
    s32 gridRow;
    s32 targetY;
    s32 targetX;
    s32 pieceY;
    if (mPieces[pieceIndex].mTimer != 0) {
        mPieces[pieceIndex].mTimer--;
        if ((s16) mPieces[pieceIndex].mTimer < 0) {
            mPieces[pieceIndex].mTimer = 0;
        }
        return;
    }
    gridColumn = mPieces[pieceIndex].mGridSlot;
    gridRow = 0;
    while (gridColumn >= 10) {
        gridColumn -= 10;
        gridRow++;
    }
    targetY = gridRow * 20 - 192;
    columnOffsetX = gridColumn * 16;
    targetX = columnOffsetX + 56;
    pieceX = mPieces[pieceIndex].mPosX >> 12;
    pieceY = mPieces[pieceIndex].mPosY >> 12;
    if (targetX == pieceX && targetY == pieceY) {
        mPieces[pieceIndex].mStep = PIECE_ZONE_PIECE_STEP_IDLE_AT_GRID_SLOT;
        if (mPieces[pieceIndex].mSide != 0) {
            StartSoundWithPanFromFixedX(NCS_SE_MGS_BSTEP_B, mPieces[pieceIndex].mPosX);
        } else {
            StartSoundWithPanFromFixedX(NCS_SE_MGS_BSTPE_R, mPieces[pieceIndex].mPosX);
        }
        return;
    }
    if (targetY != pieceY) {
        mPieces[pieceIndex].mPosY += mPieces[pieceIndex].mSpeed;
        if ((mPieces[pieceIndex].mPosY >> 12) >= targetY) {
            mPieces[pieceIndex].mPosY = targetY << 12;
        }
        return;
    }
    if (targetX > pieceX) {
        mPieces[pieceIndex].mPosX += mPieces[pieceIndex].mSpeed;
        if (targetX <= (mPieces[pieceIndex].mPosX >> 12)) {
            mPieces[pieceIndex].mPosX = targetX << 12;
        }
        return;
    }
    if (targetX >= pieceX) {
        return;
    }
    mPieces[pieceIndex].mPosX -= mPieces[pieceIndex].mSpeed;
    if (targetX >= pieceX) {
        mPieces[pieceIndex].mPosX = targetX << 12;
    }
}

void PieceZoneScene::NopPieceStepHandler(s32 pieceIndex) {}

void PieceZoneScene::AssignGridSlots() {
    s32 sideOneCount = 0;
    s32 sideZeroCount = 0;
    s32 orderCount = 0;
    for (s32 pieceIndex = 0; pieceIndex < 112; pieceIndex++) {
        if (mPieces[pieceIndex].mSlotState != PIECE_ZONE_PIECE_SLOT_STATE_FREE) {
            if (mEndKind == PIECE_ZONE_END_KIND_BOTH_SIDES) {
                if (mPieces[pieceIndex].mSide != 0) {
                    mPieces[pieceIndex].mStep = PIECE_ZONE_PIECE_STEP_MOVE_TO_GRID_SLOT;
                    mPieces[pieceIndex].mTimer = orderCount * 8;
                    s32 sideOneColumn = sideOneCount;
                    s32 sideOneRow = 0;
                    while (sideOneColumn >= 5) {
                        sideOneColumn -= 5;
                        sideOneRow++;
                    }
                    mPieces[pieceIndex].mGridSlot = sideOneRow * 10 + sideOneColumn;
                    sideOneCount++;
                    orderCount++;
                } else {
                    mPieces[pieceIndex].mGridSlot = sideZeroCount;
                    mPieces[pieceIndex].mStep = PIECE_ZONE_PIECE_STEP_MOVE_TO_GRID_SLOT;
                    mPieces[pieceIndex].mTimer = orderCount * 8;
                    s32 sideZeroColumn = sideZeroCount;
                    s32 sideZeroRow = 0;
                    while (sideZeroColumn >= 5) {
                        sideZeroColumn -= 5;
                        sideZeroRow++;
                    }
                    mPieces[pieceIndex].mGridSlot = sideZeroRow * 10 + sideZeroColumn + 5;
                    sideZeroCount++;
                    orderCount++;
                }
            } else if (mEndKind != PIECE_ZONE_END_KIND_NONE) {
                mPieces[pieceIndex].mGridSlot = orderCount;
                mPieces[pieceIndex].mStep = PIECE_ZONE_PIECE_STEP_MOVE_TO_GRID_SLOT;
                mPieces[pieceIndex].mTimer = orderCount * 8;
                orderCount++;
            } else if (mFullSide == mPieces[pieceIndex].mSide &&
                       mPieces[pieceIndex].mState == PIECE_ZONE_PIECE_STATE_BY_STEP) {
                mPieces[pieceIndex].mGridSlot = orderCount;
                mPieces[pieceIndex].mStep = PIECE_ZONE_PIECE_STEP_MOVE_TO_GRID_SLOT;
                mPieces[pieceIndex].mTimer = orderCount * 8;
                orderCount++;
            }
        }
    }
    StartTopActorFrameUp();
}

void PieceZoneScene::DrawPieces() {
    for (s32 pieceIndex = 0; pieceIndex < 112; pieceIndex++) {
        if (mPieces[pieceIndex].mIsVisible != 0) {
            s32 frameKind = mPieces[pieceIndex].mFrameKind;
            s32 entryPriority = 1;
            if (frameKind == PIECE_ZONE_PIECE_FRAME_KIND_REMOVAL) {
                entryPriority = 0;
            }
            s32 frameIndex = mPieces[pieceIndex].mFrameIndex;
            u8 entryIndex = mPieces[pieceIndex].mSide != 0 ? gPieceFrameIndicesSideOne[frameKind][frameIndex]
                                                           : gPieceFrameIndicesSideZero[frameKind][frameIndex];
            s32 drawX = mPieces[pieceIndex].mPosX >> 12;
            s32 drawYFixed = mPieces[pieceIndex].mPosY;
            s32 drawY = drawYFixed >> 12;
            if (mPieces[pieceIndex].mState == PIECE_ZONE_PIECE_STATE_BY_STEP) {
                if (mPieces[pieceIndex].mStep == PIECE_ZONE_PIECE_STEP_IDLE_AT_GRID_SLOT) {
                    drawYFixed -= mOffset;
                    drawY = drawYFixed >> 12;
                }
            }
            DrawEntriesOnBoth(gPieceEntries[entryIndex], drawX, drawY, -1, entryPriority);
        }
    }
}

void PieceZoneScene::ReflectAtWalls(s32 pieceIndex) {
    s32 pieceX = mPieces[pieceIndex].mPosX >> 12;
    s32 pieceY = mPieces[pieceIndex].mPosY >> 12;
    if (pieceX + 12 > 256) {
        mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
        mPieces[pieceIndex].mPosX = 0xf4000;
    } else if (pieceX - 12 < 0) {
        mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
        mPieces[pieceIndex].mPosX = 0xc000;
    }
    if (pieceY + 12 > 184) {
        mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
        mPieces[pieceIndex].mPosY = 0xac000;
    } else if (pieceY - 12 < 0) {
        mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
        mPieces[pieceIndex].mPosY = 0xc000;
    }
    pieceX = mPieces[pieceIndex].mPosX >> 12;
    s32 pieceYAfterReflect = mPieces[pieceIndex].mPosY >> 12;
    if (pieceX + 12 > 192 && pieceYAfterReflect + 12 > 64 && pieceYAfterReflect - 12 < 128) {
        s32 leftDistance = pieceX - 192;
        s32 topDistance = pieceYAfterReflect - 64;
        s32 bottomDistance = 128 - pieceYAfterReflect;
        if (pieceX <= 192 && pieceYAfterReflect >= 64 && pieceYAfterReflect <= 128) {
            mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosX = 0xb4000;
        } else if (pieceX > 192 && pieceYAfterReflect < 64) {
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosY = 0x34000;
        } else if (pieceX > 192 && pieceYAfterReflect > 128) {
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosY = 0x8c000;
        } else if (pieceX > 192 && pieceYAfterReflect > 64 && pieceYAfterReflect < 128) {
            if (topDistance < bottomDistance) {
                if (leftDistance < topDistance) {
                    mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
                    mPieces[pieceIndex].mPosX = 0xb4000;
                } else {
                    mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
                    mPieces[pieceIndex].mPosY = 0x34000;
                }
            } else {
                if (leftDistance < bottomDistance) {
                    mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
                    mPieces[pieceIndex].mPosX = 0xb4000;
                } else {
                    mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
                    mPieces[pieceIndex].mPosY = 0x8c000;
                }
            }
        } else {
            s32 i;
            s32 cornerDeltaY;
            if (pieceYAfterReflect >= 96) {
                i = 192 - pieceX;
                cornerDeltaY = bottomDistance;
            } else {
                i = 192 - pieceX;
                cornerDeltaY = 64 - pieceYAfterReflect;
            }
            ComputeSquareRoot(i * i + cornerDeltaY * cornerDeltaY);
            s32 angleIndex = (u16) ComputeAngleFromComponents(cornerDeltaY, i) >> 4;
            mPieces[pieceIndex].mPosX = (192 - MUL_FIXED12_ROUNDED(FX_SinCosTable_[angleIndex * 2 + 1], 15)) << 12;
            if (pieceYAfterReflect >= 96) {
                mPieces[pieceIndex].mPosY = (128 - MUL_FIXED12_ROUNDED(FX_SinCosTable_[angleIndex * 2], 15)) << 12;
            } else {
                mPieces[pieceIndex].mPosY = (64 - MUL_FIXED12_ROUNDED(FX_SinCosTable_[angleIndex * 2], 15)) << 12;
            }
            if (FX_CosIdx(mPieces[pieceIndex].mAngle) > 0) {
                mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
            } else {
                mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
            }
        }
    }
    if (pieceX - 12 < 64 && pieceYAfterReflect + 12 > 64 && pieceYAfterReflect - 12 < 128) {
        s32 topDistance;
        s32 i;
        s32 bottomDistance;
        i = 64 - pieceX;
        topDistance = pieceYAfterReflect - 64;
        bottomDistance = 128 - pieceYAfterReflect;
        if (pieceX >= 64 && pieceYAfterReflect >= 64 && pieceYAfterReflect <= 128) {
            mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosX = 0x4c000;
        } else if (pieceX < 64 && pieceYAfterReflect < 64) {
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosY = 0x34000;
        } else if (pieceX < 64 && pieceYAfterReflect > 128) {
            mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
            mPieces[pieceIndex].mPosY = 0x8c000;
        } else if (pieceX < 64 && pieceYAfterReflect > 64 && pieceYAfterReflect < 128) {
            if (topDistance < bottomDistance) {
                if (i < topDistance) {
                    mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
                    mPieces[pieceIndex].mPosX = 0x4c000;
                } else {
                    mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
                    mPieces[pieceIndex].mPosY = 0x34000;
                }
            } else {
                if (i < bottomDistance) {
                    mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
                    mPieces[pieceIndex].mPosX = 0x4c000;
                } else {
                    mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
                    mPieces[pieceIndex].mPosY = 0x8c000;
                }
            }
        } else {
            if (pieceYAfterReflect < 96) {
                bottomDistance = 64 - pieceYAfterReflect;
            }
            ComputeSquareRoot(i * i + bottomDistance * bottomDistance);
            s32 angleIndex = (u16) ComputeAngleFromComponents(bottomDistance, i) >> 4;
            mPieces[pieceIndex].mPosX = (64 - MUL_FIXED12_ROUNDED(FX_SinCosTable_[angleIndex * 2 + 1], 15)) << 12;
            if (pieceYAfterReflect >= 96) {
                mPieces[pieceIndex].mPosY = (128 - MUL_FIXED12_ROUNDED(FX_SinCosTable_[angleIndex * 2], 15)) << 12;
            } else {
                mPieces[pieceIndex].mPosY = (64 - MUL_FIXED12_ROUNDED(FX_SinCosTable_[angleIndex * 2], 15)) << 12;
            }
            if (FX_CosIdx(mPieces[pieceIndex].mAngle) < 0) {
                mPieces[pieceIndex].mAngle = 0x8000 - mPieces[pieceIndex].mAngle;
            } else {
                mPieces[pieceIndex].mAngle = -mPieces[pieceIndex].mAngle;
            }
        }
    }
}

void PieceZoneScene::PickPieceAtTouch(s32 pieceIndex) {
    u8 touchIndex = gTouchRecordIndex;
    BOOL isTouchStarted = FALSE;
    if (gTouchRecords[touchIndex].mDown == 0) {
    } else {
        if (gTouchRecords[touchIndex].mDownChanged != 0) {
            isTouchStarted = TRUE;
        }
    }
    if (isTouchStarted == FALSE) {
        return;
    }
    if (mPickedSide != 255) {
        return;
    }
    s32 offsetX = gTouchRecords[touchIndex].mX - (mPieces[pieceIndex].mPosX >> 12);
    s32 offsetY = gTouchRecords[touchIndex].mY - (mPieces[pieceIndex].mPosY >> 12);
    if (offsetX > 12 || offsetX < -12 || offsetY > 15 || offsetY < -15) {
        return;
    }
    mPickedSide = mPieces[pieceIndex].mSide;
    mPieces[pieceIndex].mFrameKind = PIECE_ZONE_PIECE_FRAME_KIND_MOVING;
    mPieces[pieceIndex].mState = PIECE_ZONE_PIECE_STATE_DRAGGING;
    mPieces[pieceIndex].mGrabOffsetX = offsetX << 12;
    mPieces[pieceIndex].mGrabOffsetY = offsetY << 12;
    mPieces[pieceIndex].mIsOverZone = 0;
    StartSoundWithPanFromFixedX(NCS_SE_MGS_TUKAMU, mPieces[pieceIndex].mPosX);
}

void PieceZoneScene::StartRemovalIfInOtherZone(s32 pieceIndex) {
    s32 pieceX = mPieces[pieceIndex].mPosX >> 12;
    s32 pieceY = mPieces[pieceIndex].mPosY >> 12;
    if (mPieces[pieceIndex].mSide != 0) {
        if (pieceX >= 64 || pieceY <= 64 || pieceY >= 128) {
            return;
        }
        mPieces[pieceIndex].mLifeTimer = 0;
        mPieces[pieceIndex].mState = PIECE_ZONE_PIECE_STATE_HOLD_ON_REMOVAL;
        mPieces[pieceIndex].mFrameKind = PIECE_ZONE_PIECE_FRAME_KIND_REMOVAL;
        mPieces[pieceIndex].mFrameIndex = 0;
        mPieces[pieceIndex].mFrameShownFrames = 0;
        mPieces[pieceIndex].mEndZoneNumber = 1;
        mPieces[pieceIndex].mIsRemoving = 1;
        StartEndFromPiece(pieceIndex);
    } else {
        if (pieceX <= 192 || pieceY <= 64 || pieceY >= 128) {
            return;
        }
        mPieces[pieceIndex].mLifeTimer = 0;
        mPieces[pieceIndex].mState = PIECE_ZONE_PIECE_STATE_HOLD_ON_REMOVAL;
        mPieces[pieceIndex].mFrameKind = PIECE_ZONE_PIECE_FRAME_KIND_REMOVAL;
        mPieces[pieceIndex].mFrameIndex = 0;
        mPieces[pieceIndex].mFrameShownFrames = 0;
        mPieces[pieceIndex].mEndZoneNumber = 2;
        mPieces[pieceIndex].mIsRemoving = 1;
        StartEndFromPiece(pieceIndex);
    }
}

void PieceZoneScene::EnterOwnZoneIfInside(s32 pieceIndex) {
    s32 pieceX = mPieces[pieceIndex].mPosX >> 12;
    s32 pieceY = mPieces[pieceIndex].mPosY >> 12;
    if (mPieces[pieceIndex].mSide != 0) {
        if (pieceX <= 192 || pieceY <= 64 || pieceY >= 128) {
            return;
        }
        mPieces[pieceIndex].mState = PIECE_ZONE_PIECE_STATE_MOVE_IN_ZONE;
        mPieces[pieceIndex].mFrameKind = PIECE_ZONE_PIECE_FRAME_KIND_ZONE;
        mPieces[pieceIndex].mFrameIndex = 0;
        mPieces[pieceIndex].mFrameShownFrames = 0;
        mPieces[pieceIndex].mSpeed = 0x999;
        StartSoundWithPanFromFixedX(NCS_SE_MGS_BSMKDWN, mPieces[pieceIndex].mPosX);
    } else {
        if (pieceX >= 64 || pieceY <= 64 || pieceY >= 128) {
            return;
        }
        mPieces[pieceIndex].mState = PIECE_ZONE_PIECE_STATE_MOVE_IN_ZONE;
        mPieces[pieceIndex].mFrameKind = PIECE_ZONE_PIECE_FRAME_KIND_ZONE;
        mPieces[pieceIndex].mFrameIndex = 0;
        mPieces[pieceIndex].mFrameShownFrames = 0;
        mPieces[pieceIndex].mSpeed = 0x999;
        StartSoundWithPanFromFixedX(NCS_SE_MGS_BSMKDWN, mPieces[pieceIndex].mPosX);
    }
}

void PieceZoneScene::AdvancePieceFrame(s32 pieceIndex) {
    mPieces[pieceIndex].mFrameShownFrames++;
    s32 frameKind = mPieces[pieceIndex].mFrameKind;
    s32 frameIndex = mPieces[pieceIndex].mFrameIndex;
    if (frameKind != PIECE_ZONE_PIECE_FRAME_KIND_REMOVAL && frameKind != 0 &&
        mState != PIECE_ZONE_SCENE_STATE_STEP_AND_ACTORS) {
        mPieces[pieceIndex].mPlayingSoundId =
            StartOrRenewEntryIdAndSetupTracks(mPieces[pieceIndex].mPlayingSoundId, 1, 0x15e, 4, 0, 0,
                                              ComputeSoundPanFromFixedX(mPieces[pieceIndex].mPosX), 0);
    }
    if (mPieces[pieceIndex].mFrameShownFrames >= gPieceFrameLengths[frameKind][frameIndex]) {
        frameIndex++;
        mPieces[pieceIndex].mFrameIndex = frameIndex;
        mPieces[pieceIndex].mFrameShownFrames = 0;
        if (frameKind != PIECE_ZONE_PIECE_FRAME_KIND_REMOVAL &&
            mPieces[pieceIndex].mState != PIECE_ZONE_PIECE_STATE_DRAGGING &&
            (frameKind != 0 || mPieces[pieceIndex].mState != PIECE_ZONE_PIECE_STATE_MOVE_IN_ZONE)) {
            if (mPieces[pieceIndex].mSlotState == PIECE_ZONE_PIECE_SLOT_STATE_LIVE &&
                mState != PIECE_ZONE_SCENE_STATE_STEP_AND_ACTORS) {
                if (mPieces[pieceIndex].mSide != 0) {
                    StartSoundWithPanFromFixedX(NCS_SE_MGS_BSTEP_B, mPieces[pieceIndex].mPosX);
                } else {
                    StartSoundWithPanFromFixedX(NCS_SE_MGS_BSTPE_R, mPieces[pieceIndex].mPosX);
                }
            }
        }
        if (frameKind == PIECE_ZONE_PIECE_FRAME_KIND_REMOVAL && frameIndex == 1) {
            StartSoundWithPanFromFixedX(NCS_SE_MGS_BOMBOM, mPieces[pieceIndex].mPosX);
        }
    }
    u8 frameLength = gPieceFrameCounts[frameKind];
    if (frameIndex < frameLength) {
        return;
    }
    if (frameKind == PIECE_ZONE_PIECE_FRAME_KIND_REMOVAL) {
        mPieces[pieceIndex].mSlotState = PIECE_ZONE_PIECE_SLOT_STATE_FREE;
        mPieces[pieceIndex].mIsVisible = 0;
    } else {
        frameLength = 0;
    }
    mPieces[pieceIndex].mFrameIndex = frameLength;
}

void PieceZoneScene::StartEndFromPiece(s32 pieceIndex) {
    u32 otherSide;
    for (s32 otherPieceIndex = 0; otherPieceIndex < 112; otherPieceIndex++) {
        if (mPieces[otherPieceIndex].mSlotState != PIECE_ZONE_PIECE_SLOT_STATE_FREE && otherPieceIndex != pieceIndex) {
            s32 endZoneNumber = mPieces[pieceIndex].mEndZoneNumber;
            if (endZoneNumber == 0) {
                if (mPieces[otherPieceIndex].mState != PIECE_ZONE_PIECE_STATE_MOVE_IN_ZONE) {
                    mPieces[otherPieceIndex].mState = PIECE_ZONE_PIECE_STATE_TIMER_THEN_REMOVE;
                    mPieces[otherPieceIndex].mTimer = PIECE_ZONE_PIECE_REMOVAL_DELAY_FRAMES;
                }
            } else {
                if (mPieces[otherPieceIndex].mState == PIECE_ZONE_PIECE_STATE_MOVE_IN_ZONE) {
                    otherSide = mPieces[otherPieceIndex].mSide;
                    if (otherSide + 1 == endZoneNumber) {
                        mPieces[otherPieceIndex].mState = PIECE_ZONE_PIECE_STATE_TIMER_THEN_REMOVE;
                        mPieces[otherPieceIndex].mTimer = PIECE_ZONE_PIECE_REMOVAL_DELAY_FRAMES;
                    }
                }
                if (mPieces[otherPieceIndex].mState <= PIECE_ZONE_PIECE_STATE_MOVING) {
                    mPieces[otherPieceIndex].mState = PIECE_ZONE_PIECE_STATE_TIMER_THEN_REMOVE;
                    mPieces[otherPieceIndex].mTimer = PIECE_ZONE_PIECE_REMOVAL_DELAY_FRAMES;
                }
            }
        }
    }

    if (mEndKind != PIECE_ZONE_END_KIND_NONE) {
        return;
    }
    mEndKind = mPieces[pieceIndex].mEndZoneNumber + 1;
    mStepTimer = PIECE_ZONE_SCENE_END_DELAY_FRAMES;
    mState = PIECE_ZONE_SCENE_STATE_STEP_AND_ACTORS;
    mStep = PIECE_ZONE_SCENE_STEP_MOVE_TO_EDGE;
}

void PieceZoneScene::FinishIfZoneFull() {
    s32 sideZeroCount;
    s32 sideOneCount = 0;
    sideZeroCount = 0;
    for (s32 pieceIndex = 0; pieceIndex < 112; pieceIndex++) {
        if (mPieces[pieceIndex].mSlotState != PIECE_ZONE_PIECE_SLOT_STATE_FREE &&
            mPieces[pieceIndex].mState == PIECE_ZONE_PIECE_STATE_MOVE_IN_ZONE) {
            if (mPieces[pieceIndex].mSide != 0) {
                sideOneCount++;
            } else {
                sideZeroCount++;
            }
        }
    }

    if (sideZeroCount >= 40) {
        mState = PIECE_ZONE_SCENE_STATE_STEP_AND_ACTORS;
        mStep = PIECE_ZONE_SCENE_STEP_MOVE_TO_EDGE;
        mEndKind = PIECE_ZONE_END_KIND_NONE;
        mFullSide = 0;
        mRoundIndex++;
        if ((u32) mRoundIndex > 0x270e) {
            mRoundIndex = 0x270e;
        }
        mIsPiecesFrozen = 1;
        StartSound2(NCS_SE_MGS_BWHIST);
    } else if (sideOneCount >= 40) {
        mState = PIECE_ZONE_SCENE_STATE_STEP_AND_ACTORS;
        mStep = PIECE_ZONE_SCENE_STEP_MOVE_TO_EDGE;
        mEndKind = PIECE_ZONE_END_KIND_NONE;
        mFullSide = 1;
        mRoundIndex++;
        if ((u32) mRoundIndex > 0x270e) {
            mRoundIndex = 0x270e;
        }
        mIsPiecesFrozen = 1;
        StartSound2(NCS_SE_MGS_BWHIST);
    }
}

void PieceZoneScene::DrawGainedAmount() {
    if (mIsGainedAmountShown != 0) {
        DrawNumberUncapped(128, 12, mGainedAmount, 1, -1, 0, 0);
    }
}

void PieceZoneScene::StartEntranceActor(s32 actorIndex) {
    if (mEntranceActors[actorIndex].mState != PIECE_ZONE_ACTOR_STATE_CLEAR_COUNTER) {
        return;
    }
    mEntranceActors[actorIndex].mState = PIECE_ZONE_ACTOR_STATE_FRAME_UP;
    StartSound2(NCS_SE_MGS_DOOROPN);
    if (actorIndex != 0) {
        return;
    }
    StartCycleActor(actorIndex);
}

void PieceZoneScene::ClearEntranceActorFlags() {
    for (s32 actorIndex = 0; actorIndex < 2; actorIndex++) {
        mEntranceActors[actorIndex].mIsActive = 0;
        mEntranceActors[actorIndex].mIsShown = 0;
    }
}

void PieceZoneScene::SetupEntranceActors() {
    for (s32 actorIndex = 0; actorIndex < 2; actorIndex++) {
        mEntranceActors[actorIndex].mIsActive = 1;
        mEntranceActors[actorIndex].mState = PIECE_ZONE_ACTOR_STATE_CLEAR_COUNTER;
        mEntranceActors[actorIndex].mPosX = gEntranceActorX[actorIndex] << 12;
        mEntranceActors[actorIndex].mPosY = gEntranceActorY[actorIndex] << 12;
        mEntranceActors[actorIndex].mFrameIndex = 0;
        mEntranceActors[actorIndex].mCounter = 0;
        mEntranceActors[actorIndex].mIsShown = 1;
    }
}

void PieceZoneScene::AdvanceEntranceActors() {
    for (s32 actorIndex = 0; actorIndex < 2; actorIndex++) {
        if (mEntranceActors[actorIndex].mIsActive != 0) {
            (this->*gEntranceActorStateAdvanceFuncs[mEntranceActors[actorIndex].mState])(actorIndex);
        }
    }
}

void PieceZoneScene::ClearEntranceActorCounter(s32 actorIndex) {
    mEntranceActors[actorIndex].mCounter = 0;
}

void PieceZoneScene::AdvanceEntranceFrameUp(s32 actorIndex) {
    mEntranceActors[actorIndex].mCounter++;
    if (mEntranceActors[actorIndex].mCounter >= 5) {
        mEntranceActors[actorIndex].mCounter = 0;
        mEntranceActors[actorIndex].mFrameIndex++;
        if (actorIndex == 0 &&
            (mEntranceActors[actorIndex].mFrameIndex == 2 || mEntranceActors[actorIndex].mFrameIndex == 4)) {
            mCycleActors[0].mPosY += 0x8000;
        }
        if (mEntranceActors[actorIndex].mFrameIndex == 3 && actorIndex == 1) {
            StartCycleActor(actorIndex);
        }
        if (mEntranceActors[actorIndex].mFrameIndex >= 4) {
            mEntranceActors[actorIndex].mState = PIECE_ZONE_ACTOR_STATE_FRAME_UP_HELD;
        }
    }
}

void PieceZoneScene::NopEntranceActorStateHandler(s32 actorIndex) {}

void PieceZoneScene::AdvanceEntranceFrameDown(s32 actorIndex) {
    if (mEntranceActors[actorIndex].mFrameIndex != 0) {
        mEntranceActors[actorIndex].mCounter++;
        if (mEntranceActors[actorIndex].mCounter >= 3) {
            mEntranceActors[actorIndex].mCounter = 0;
            mEntranceActors[actorIndex].mFrameIndex--;
        }
    } else {
        mEntranceActors[actorIndex].mState = PIECE_ZONE_ACTOR_STATE_CLEAR_COUNTER;
    }
}

void PieceZoneScene::DrawEntranceActors() {
    for (s32 actorIndex = 0; actorIndex < 2; actorIndex++) {
        if (mEntranceActors[actorIndex].mIsShown != 0) {
            s32 drawX = mEntranceActors[actorIndex].mPosX >> 12;
            s32 drawY = mEntranceActors[actorIndex].mPosY >> 12;
            u8 frameIndex = mEntranceActors[actorIndex].mFrameIndex;
            DrawEntriesOnLower(actorIndex == 0 ? gEvenActorImages[frameIndex] : gOddActorImages[frameIndex], drawX,
                               drawY, -1, 2);
        }
    }
}

void PieceZoneScene::ClearZoneActorFlags() {
    for (s32 actorIndex = 0; actorIndex < 2; actorIndex++) {
        mZoneActors[actorIndex].mIsActive = 0;
        mZoneActors[actorIndex].mIsShown = 0;
    }
}

void PieceZoneScene::StartZoneActor(s32 actorIndex) {
    if (mZoneActors[actorIndex].mState != PIECE_ZONE_ACTOR_STATE_CLEAR_COUNTER) {
        if (mZoneActors[actorIndex].mState == PIECE_ZONE_ACTOR_STATE_FRAME_UP_HELD) {
            mZoneActors[actorIndex].mCounter = 32;
        } else {
            mZoneActors[actorIndex].mState = PIECE_ZONE_ACTOR_STATE_FRAME_UP;
        }
    } else {
        mZoneActors[actorIndex].mState = PIECE_ZONE_ACTOR_STATE_FRAME_UP;
        SetMainBg0Scroll(256, 0);
    }
}

void PieceZoneScene::SetupZoneActors() {
    for (s32 actorIndex = 0; actorIndex < 2; actorIndex++) {
        mZoneActors[actorIndex].mIsActive = 1;
        mZoneActors[actorIndex].mState = PIECE_ZONE_ACTOR_STATE_CLEAR_COUNTER;
        mZoneActors[actorIndex].mIsShown = 1;
        mZoneActors[actorIndex].mPosX = gZoneActorX[actorIndex] << 12;
        mZoneActors[actorIndex].mPosY = gZoneActorY[actorIndex] << 12;
        mZoneActors[actorIndex].mFrameIndex = 0;
        mZoneActors[actorIndex].mCounter = 0;
    }
}

void PieceZoneScene::AdvanceZoneActors() {
    for (s32 actorIndex = 0; actorIndex < 2; actorIndex++) {
        if (mZoneActors[actorIndex].mIsActive != 0) {
            (this->*gZoneActorStateAdvanceFuncs[mZoneActors[actorIndex].mState])(actorIndex);
        }
    }
}

void PieceZoneScene::ClearZoneActorCounter(s32 actorIndex) {
    mZoneActors[actorIndex].mCounter = 0;
}

void PieceZoneScene::AdvanceZoneFrameUpThenHold(s32 actorIndex) {
    mZoneActors[actorIndex].mCounter++;
    if (mZoneActors[actorIndex].mCounter >= 5) {
        mZoneActors[actorIndex].mCounter = 0;
        mZoneActors[actorIndex].mFrameIndex++;
        if (mZoneActors[actorIndex].mFrameIndex >= 4) {
            mZoneActors[actorIndex].mState = PIECE_ZONE_ACTOR_STATE_FRAME_UP_HELD;
            mZoneActors[actorIndex].mCounter = 32;
        }
    }
}

void PieceZoneScene::AdvanceZoneHoldCounterDown(s32 actorIndex) {
    if (mZoneActors[actorIndex].mCounter != 0) {
        mZoneActors[actorIndex].mCounter--;
        if ((s16) mZoneActors[actorIndex].mCounter < 0) {
            mZoneActors[actorIndex].mCounter = 0;
        }
    } else {
        mZoneActors[actorIndex].mState = PIECE_ZONE_ACTOR_STATE_FRAME_DOWN;
    }
}

void PieceZoneScene::AdvanceZoneFrameDown(s32 actorIndex) {
    if (mZoneActors[actorIndex].mFrameIndex != 0) {
        mZoneActors[actorIndex].mCounter++;
        if (mZoneActors[actorIndex].mCounter >= 4) {
            mZoneActors[actorIndex].mCounter = 0;
            mZoneActors[actorIndex].mFrameIndex--;
        }
    } else {
        mZoneActors[actorIndex].mState = PIECE_ZONE_ACTOR_STATE_CLEAR_COUNTER;
    }
}

void PieceZoneScene::DrawZoneActors() {
    for (s32 actorIndex = 0; actorIndex < 2; actorIndex++) {
        s32 drawX = mZoneActors[actorIndex].mPosX >> 12;
        s32 drawY = mZoneActors[actorIndex].mPosY >> 12;
        s32 entryTableIndex = mZoneActors[actorIndex].mFrameIndex;
        if (actorIndex != 0) {
            entryTableIndex += 5;
        }
        DrawEntriesOnLower(gPieceZoneSceneOamEntryTable[entryTableIndex], drawX, drawY, -1, -1);
    }
}

void PieceZoneScene::ClearTopActorFlags() {
    mTopActor[0].mIsActive = 0;
    mTopActor[0].mIsTopShown = 0;
}

void PieceZoneScene::SetupTopActor() {
    mTopActor[0].mIsActive = 1;
    mTopActor[0].mState = PIECE_ZONE_ACTOR_STATE_CLEAR_COUNTER;
    mTopActor[0].mTopFrameIndex = 0;
    mTopActor[0].mIsTopShown = 1;
    mTopActor[0].mCounter = 0;
    mTopActor[0].mPosX = 0x80000;
    mTopActor[0].mPosY = 0x8000;
}

void PieceZoneScene::AdvanceTopActor() {
    if (mTopActor[0].mIsActive != 0) {
        (this->*gTopActorStateAdvanceFuncs[mTopActor[0].mState])(0);
    }
}

void PieceZoneScene::ClearTopActorCounter(s32 actorIndex) {
    mTopActor[actorIndex].mCounter = 0;
}

void PieceZoneScene::AdvanceTopFrameUp(s32 actorIndex) {
    if (mTopActor[actorIndex].mTopFrameIndex >= 4) {
        mTopActor[actorIndex].mTopFrameIndex = 4;
        mTopActor[actorIndex].mState = PIECE_ZONE_ACTOR_STATE_FRAME_UP_HELD;
        return;
    }
    mTopActor[actorIndex].mCounter++;
    if (mTopActor[actorIndex].mCounter >= 3) {
        mTopActor[actorIndex].mCounter = 0;
        mTopActor[actorIndex].mTopFrameIndex++;
        if (mTopActor[actorIndex].mTopFrameIndex >= 4) {
            mTopActor[actorIndex].mTopFrameIndex = 4;
            mTopActor[actorIndex].mState = PIECE_ZONE_ACTOR_STATE_FRAME_UP_HELD;
        }
    }
}

void PieceZoneScene::NopTopActorStateHandler(s32 actorIndex) {}

void PieceZoneScene::AdvanceTopFrameDown(s32 actorIndex) {
    if (mTopActor[actorIndex].mTopFrameIndex != 0) {
        mTopActor[actorIndex].mCounter++;
        if (mTopActor[actorIndex].mCounter >= 3) {
            mTopActor[actorIndex].mCounter = 0;
            mTopActor[actorIndex].mTopFrameIndex--;
        }
    } else {
        mTopActor[actorIndex].mState = PIECE_ZONE_ACTOR_STATE_CLEAR_COUNTER;
    }
}

void PieceZoneScene::DrawTopActor() {
    if (mTopActor[0].mIsTopShown != 0) {
        DrawEntriesOnUpper(gEvenActorImages[mTopActor[0].mTopFrameIndex], mTopActor[0].mPosX >> 12,
                           mTopActor[0].mPosY >> 12, -1, 2);
    }
}

void PieceZoneScene::StartTopActorFrameUp() {
    mTopActor[0].mState = PIECE_ZONE_ACTOR_STATE_FRAME_UP;
    StartSound2(NCS_SE_MGS_DOOROPN);
}

void PieceZoneScene::StartTopActorFrameDown() {
    mTopActor[0].mState = PIECE_ZONE_ACTOR_STATE_FRAME_DOWN;
    StartSound2(NCS_SE_MGS_DOORCLS);
}

void PieceZoneScene::DrawLatestValueAndEntry() {
    DrawNumberAndEntry(GetLatestValueIfLive(), 4);
}

void PieceZoneScene::ClearCycleActorStates() {
    for (s32 actorIndex = 0; actorIndex < 2; actorIndex++) {
        mCycleActors[actorIndex].mState = PIECE_ZONE_CYCLE_ACTOR_STATE_STOPPED;
        mCycleActors[actorIndex].mIsActive = 0;
    }
}

void PieceZoneScene::StartCycleActor(s32 actorIndex) {
    mCycleActors[actorIndex].mState = PIECE_ZONE_CYCLE_ACTOR_STATE_CYCLING;
    mCycleActors[actorIndex].mIsActive = 1;
    mCycleActors[actorIndex].mPosX = 0x80000;
    mCycleActors[actorIndex].mPosY = gCycleActorY[actorIndex] << 12;
    mCycleActors[actorIndex].mCounter = 0;
    mCycleActors[actorIndex].mCycleFrameIndex = 0;
}

void PieceZoneScene::AdvanceCycleActors() {
    for (s32 actorIndex = 0; actorIndex < 2; actorIndex++) {
        if (mCycleActors[actorIndex].mState != PIECE_ZONE_CYCLE_ACTOR_STATE_STOPPED) {
            mCycleActors[actorIndex].mCounter++;
            if (mCycleActors[actorIndex].mCounter >= 4) {
                mCycleActors[actorIndex].mCounter = 0;
                mCycleActors[actorIndex].mCycleFrameIndex++;
                mCycleActors[actorIndex].mCycleFrameIndex &= 3;
            }
        }
    }
}

void PieceZoneScene::DrawCycleActors() {
    for (s32 actorIndex = 0; actorIndex < 2; actorIndex++) {
        if (mCycleActors[actorIndex].mIsActive != 0) {
            s32 drawX = mCycleActors[actorIndex].mPosX >> 12;
            s32 drawY = mCycleActors[actorIndex].mPosY >> 12;
            u8 frameIndex = mCycleActors[actorIndex].mCycleFrameIndex;
            DrawEntriesOnLower(actorIndex != 0 ? gOddCycleActorFrames[frameIndex] : gEvenCycleActorFrames[frameIndex],
                               drawX, drawY, -1, 1);
        }
    }
}

void PieceZoneScene::ClearOffsetState() {
    mOffset = 0;
    mOffsetState = 0;
    mOffsetHoldTimer = 0;
    SetMainBg2Scroll(0, 0);
}

void PieceZoneScene::AdvanceOffsetState() {
    if (mOffsetState == 0) {
        return;
    }
    if (mOffsetState == 1) {
        mOffset += 0x3000;
        s32 scrollYAfterIncrease = mOffset >> 12;
        if (scrollYAfterIncrease >= 192) {
            mOffset = 0xc0000;
            mOffsetState = 2;
            scrollYAfterIncrease = 192;
            mOffsetHoldTimer = 192;
            StartSound2(NCS_SE_MGS_ELEVAT1);
            HideSteppingPieces();
        }
        SetMainBg2Scroll(0, scrollYAfterIncrease);
    } else if (mOffsetState == 2) {
        if (mOffsetHoldTimer != 0) {
            mOffsetHoldTimer--;
            if (mOffsetHoldTimer == 0) {
                StartSound2(NCS_SE_MGS_ELEVAT2);
            }
        } else {
            mOffset -= 0x3000;
            s32 scrollYAfterDecrease = mOffset >> 12;
            if (scrollYAfterDecrease <= 0) {
                scrollYAfterDecrease = 0;
                mOffset = 0;
                mOffsetState = 0;
                StartSound2(NCS_SE_MGS_ELEVAT1);
            }
            SetMainBg2Scroll(0, scrollYAfterDecrease);
        }
    }
}

void PieceZoneScene::SetFixedEntryShown() {
    mIsFixedEntryShown = 1;
}

void PieceZoneScene::DrawFixedEntry() {
    if (mIsFixedEntryShown != 0) {
        DrawEntriesOnUpper(gPieceZoneSceneOamEntry, 128, 192, -1, 1);
    }
}

PieceZoneSceneIndexFn gPieceStepAdvanceFuncs[5];

PieceZoneSceneIndexFn gEntranceActorStateAdvanceFuncs[4];

PieceZoneSceneIndexFn gPieceStateAdvanceFuncs[7];

PieceZoneSceneVoidNoArgFn gMainStateAdvanceFuncs[5];

PieceZoneSceneIndexFn gTopActorStateAdvanceFuncs[4];

PieceZoneSceneVoidNoArgFn gMainStepAdvanceFuncs[4];

PieceZoneSceneIndexFn gZoneActorStateAdvanceFuncs[4];

struct Init {
    Init() {
        const PieceZoneSceneVoidNoArgFn &advanceTimerThenMovePiecesToEdge =
            &PieceZoneScene::AdvanceTimerThenMovePiecesToEdge;
        const PieceZoneSceneVoidNoArgFn &setFlagsOnceAndEnterState = &PieceZoneScene::SetFlagsOnceAndEnterState;
        const PieceZoneSceneIndexFn &advanceLifeTimerAndMove = &PieceZoneScene::AdvanceLifeTimerAndMove;
        const PieceZoneSceneIndexFn &advanceEntranceFrameUp = &PieceZoneScene::AdvanceEntranceFrameUp;
        const PieceZoneSceneIndexFn &advanceMoveToGridSlot = &PieceZoneScene::AdvanceMoveToGridSlot;
        const PieceZoneSceneIndexFn &advanceZoneHoldCounterDown = &PieceZoneScene::AdvanceZoneHoldCounterDown;
        const PieceZoneSceneIndexFn &advanceMoveInZone = &PieceZoneScene::AdvanceMoveInZone;
        const PieceZoneSceneIndexFn &advanceTimerThenStartRemoval = &PieceZoneScene::AdvanceTimerThenStartRemoval;
        const PieceZoneSceneIndexFn &clearTopActorCounter = &PieceZoneScene::ClearTopActorCounter;
        const PieceZoneSceneIndexFn &advanceMoveOffscreen = &PieceZoneScene::AdvanceMoveOffscreen;
        const PieceZoneSceneIndexFn &nopStateHandler = &PieceZoneScene::NopStateHandler;
        const PieceZoneSceneIndexFn &clearZoneActorCounter = &PieceZoneScene::ClearZoneActorCounter;
        const PieceZoneSceneIndexFn &advanceTopFrameUp = &PieceZoneScene::AdvanceTopFrameUp;
        const PieceZoneSceneVoidNoArgFn &advanceEntranceActorsAndPieces =
            &PieceZoneScene::AdvanceEntranceActorsAndPieces;
        const PieceZoneSceneVoidNoArgFn &advanceGainPerPiece = &PieceZoneScene::AdvanceGainPerPiece;
        const PieceZoneSceneVoidNoArgFn &advancePiecesThenAssignSlots = &PieceZoneScene::AdvancePiecesThenAssignSlots;
        const PieceZoneSceneVoidNoArgFn &advanceTimerThenAddGainedToValue =
            &PieceZoneScene::AdvanceTimerThenAddGainedToValue;
        const PieceZoneSceneIndexFn &advanceTimerThenShow = &PieceZoneScene::AdvanceTimerThenShow;
        const PieceZoneSceneIndexFn &advanceZoneFrameDown = &PieceZoneScene::AdvanceZoneFrameDown;
        const PieceZoneSceneIndexFn &advanceDragUntilRelease = &PieceZoneScene::AdvanceDragUntilRelease;
        const PieceZoneSceneIndexFn &nopEntranceActorStateHandler = &PieceZoneScene::NopEntranceActorStateHandler;
        const PieceZoneSceneIndexFn &advanceEntranceFrameDown = &PieceZoneScene::AdvanceEntranceFrameDown;
        const PieceZoneSceneIndexFn &advanceByStep = &PieceZoneScene::AdvanceByStep;
        const PieceZoneSceneVoidNoArgFn &setupActorsThenEnterState = &PieceZoneScene::SetupActorsThenEnterState;
        const PieceZoneSceneIndexFn &nopPieceStepHandler = &PieceZoneScene::NopPieceStepHandler;
        const PieceZoneSceneVoidNoArgFn &advanceTimerThenFinish = &PieceZoneScene::AdvanceTimerThenFinish;
        const PieceZoneSceneIndexFn &clearEntranceActorCounter = &PieceZoneScene::ClearEntranceActorCounter;
        const PieceZoneSceneVoidNoArgFn &advanceStepAndActors = &PieceZoneScene::AdvanceStepAndActors;
        const PieceZoneSceneIndexFn &advanceTopFrameDown = &PieceZoneScene::AdvanceTopFrameDown;
        const PieceZoneSceneIndexFn &advanceMoveToSideEdge = &PieceZoneScene::AdvanceMoveToSideEdge;
        const PieceZoneSceneIndexFn &advanceZoneFrameUpThenHold = &PieceZoneScene::AdvanceZoneFrameUpThenHold;
        const PieceZoneSceneIndexFn &nopTopActorStateHandler = &PieceZoneScene::NopTopActorStateHandler;
        const PieceZoneSceneIndexFn &advanceHoldStateOnRemoval = &PieceZoneScene::AdvanceHoldStateOnRemoval;
        gMainStateAdvanceFuncs[0] = setupActorsThenEnterState;
        gMainStateAdvanceFuncs[1] = setFlagsOnceAndEnterState;
        gMainStateAdvanceFuncs[2] = advanceEntranceActorsAndPieces;
        gMainStateAdvanceFuncs[3] = advanceStepAndActors;
        gMainStateAdvanceFuncs[4] = advanceTimerThenFinish;
        gMainStepAdvanceFuncs[0] = advanceTimerThenMovePiecesToEdge;
        gMainStepAdvanceFuncs[1] = advancePiecesThenAssignSlots;
        gMainStepAdvanceFuncs[2] = advanceGainPerPiece;
        gMainStepAdvanceFuncs[3] = advanceTimerThenAddGainedToValue;
        gPieceStateAdvanceFuncs[0] = advanceTimerThenShow;
        gPieceStateAdvanceFuncs[1] = advanceLifeTimerAndMove;
        gPieceStateAdvanceFuncs[2] = advanceDragUntilRelease;
        gPieceStateAdvanceFuncs[3] = advanceTimerThenStartRemoval;
        gPieceStateAdvanceFuncs[4] = advanceHoldStateOnRemoval;
        gPieceStateAdvanceFuncs[5] = advanceMoveInZone;
        gPieceStateAdvanceFuncs[6] = advanceByStep;
        gPieceStepAdvanceFuncs[0] = advanceMoveToSideEdge;
        gPieceStepAdvanceFuncs[1] = advanceMoveOffscreen;
        gPieceStepAdvanceFuncs[2] = nopStateHandler;
        gPieceStepAdvanceFuncs[3] = advanceMoveToGridSlot;
        gPieceStepAdvanceFuncs[4] = nopPieceStepHandler;
        gEntranceActorStateAdvanceFuncs[0] = clearEntranceActorCounter;
        gEntranceActorStateAdvanceFuncs[1] = advanceEntranceFrameUp;
        gEntranceActorStateAdvanceFuncs[2] = nopEntranceActorStateHandler;
        gEntranceActorStateAdvanceFuncs[3] = advanceEntranceFrameDown;
        gZoneActorStateAdvanceFuncs[0] = clearZoneActorCounter;
        gZoneActorStateAdvanceFuncs[1] = advanceZoneFrameUpThenHold;
        gZoneActorStateAdvanceFuncs[2] = advanceZoneHoldCounterDown;
        gZoneActorStateAdvanceFuncs[3] = advanceZoneFrameDown;
        gTopActorStateAdvanceFuncs[0] = clearTopActorCounter;
        gTopActorStateAdvanceFuncs[1] = advanceTopFrameUp;
        gTopActorStateAdvanceFuncs[2] = nopTopActorStateHandler;
        gTopActorStateAdvanceFuncs[3] = advanceTopFrameDown;
    }
};

static Init sInit;

static u8 sUnreadByte;
