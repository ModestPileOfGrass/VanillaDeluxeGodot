#include "ov025/pukupuku_creator.h"
#include "ov025/common.h"
#include "ov025/pukupuku.h"
#include "autoload_2/process_create_delete.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "main/connection_callback_queue.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "main/rect_records.h"
#include "timing.h"
#include "func_step.h"

#define PUKUPUKU_CREATOR_CHILD_KIND_IN_RECT 6

#define PUKUPUKU_CREATOR_START_DELAY_FRAMES 8
#define PUKUPUKU_CREATOR_CREATE_INTERVAL_FRAMES 0x1f

const u8 gPukupukuCreatorChildKinds[] = {PUKUPUKU_CREATOR_CHILD_KIND_IN_RECT, 7, 0, 0};
const u16 gPukupukuCreatorLastCreateTimers[] = {0x38, 0x18, 0x28, 8};
const u32 gPukupukuCreatorCreateYOffsets[] = {0x10000, 0, 0, 0xffff0000};

ProcessKindRecord gPukupukuCreatorRecord = {{CreatePukupukuCreator, 0x3c, 0x4a}, LoadPukupukuFilesWrapper};

Process *CreatePukupukuCreator(void) {
    return new PukupukuCreator;
}

BOOL LoadPukupukuFilesWrapper(void) {
    LoadPukupukuFilesAndTexPlttBase();
    return TRUE;
}

BOOL PukupukuCreator::SetCurrentFunc(PukupukuCreatorFn *newFuncEntry) {
    if (mCurrentFuncEntry != newFuncEntry) {
        if (mCurrentFuncEntry != NULL) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*(*mCurrentFuncEntry))();
        }
        mCurrentFuncEntry = newFuncEntry;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*(*mCurrentFuncEntry))();
    }
    return TRUE;
}

void PukupukuCreator::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gPukupukuCreatorRunsFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

BOOL PukupukuCreator::IsInsideRect(SlotPlayer *player) {
    s32 rectValues[4];
    FindZoneRectById(mRectId, rectValues);
    s32 rectLeft = rectValues[0];
    s32 rectRight = rectLeft + rectValues[2];
    s32 rectTop = rectValues[1];
    s32 rectBottom = rectTop - rectValues[3];
    Vector *playerPosPtr = &player->mPos;
    if (rectLeft <= playerPosPtr->x && playerPosPtr->x <= rectRight && rectTop >= playerPosPtr->y &&
        playerPosPtr->y >= rectBottom) {
        return TRUE;
    }
    return FALSE;
}

static inline SlotPlayer *GetPlayerObjectBySlot(u32 slotIndex) {
    return GetObjectBySlot(slotIndex);
}

static inline ReactiveObject *CreatePukupukuAtPos(u32 param, Vector *position) {
    return (ReactiveObject *) CreateWithStartValues(PROCESS_KIND_PUKUPUKU, param, position, NULL, NULL, NULL);
}

void PukupukuCreator::CreateChildAtRightEdge(SlotPlayer *player, s32 childIndex) {
    Vector createPos(0, 0, 0x80000);
    u8 isNegativeSpeed = 0;
    s8 slotIndex = player->mOwnerSlot;
    if (player->mMoveSpeed <= -0x800) {
        isNegativeSpeed = 1;
    }
    s32 viewTop;
    createPos.x = gViewLeft[slotIndex] + gViewWidth[slotIndex] + 0x8000;
    u32 childFlag;
    if (isNegativeSpeed != 0) {
        childFlag = 0;
    } else {
        childFlag = (AdvanceRandomAndSetCaller() & 0x7fff) * 2 >> 15;
    }
    u8 row = (AdvanceRandomAndSetCaller() & 0x7fff) * 8 >> 15;
    if (mPrevRow == row) {
        row = row + 2;
        row = row & 7;
    }
    mPrevRow = row;
    createPos.y = -0x20000 - (gViewTop[slotIndex] + (row << 16));
    ReactiveObject *child = CreatePukupukuAtPos(mChildKind | 0x80000000 | childFlag << 12, &createPos);
    if (child != NULL) {
        mChildIds[childIndex] = child->mId;
        viewTop = gViewTop[slotIndex];
        createPos.x = gViewLeft[slotIndex] + 0x80000;
        createPos.y = -0x10000 - viewTop;
        child->RefreshRectIdAt(&createPos);
    }
}

s32 PukupukuCreator::FindEmptyChildIndexAndClearEnded() {
    s32 index;
    for (index = 0; index < 2; index++) {
        if (mChildIds[index] == 0) {
            break;
        }
        if (FindObjectById(mChildIds[index]) == NULL) {
            mChildIds[index] = 0;
            break;
        }
    }
    return index;
}

BOOL PukupukuCreator::AdvanceCreateWhileInRect() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mTimer = PUKUPUKU_CREATOR_START_DELAY_FRAMES;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        SlotPlayer *player = GetCurrentSlotObject();
        if (IsInsideRect(player) != 0) {
            if (mTimer != 0) {
                mTimer = mTimer - 1;
            }
            if (mTimer == 0) {
                mTimer = PUKUPUKU_CREATOR_CREATE_INTERVAL_FRAMES;
                s32 childIndex = FindEmptyChildIndexAndClearEnded();
                if (childIndex < 2) {
                    CreateChildAtRightEdge(player, childIndex);
                }
            }
        }
    }
    return TRUE;
}

void PukupukuCreator::CreateNextRunChild(SlotPlayer *player) {
    s32 facingBit;
    u8 isNegativeSpeed = 0;
    Vector createPos(0, 0, 0x80000);
    u8 column;
    u8 row;
    u8 i;
    s8 slotIndex = player->mOwnerSlot;
    u8 facing = player->mFacing;
    s32 moveSpeed = player->mMoveSpeed;
    column = (AdvanceRandomAndSetCaller() & 0x7fff) * 4 >> 15;
    if (mUsedColumnMask & (1 << column)) {
        column = column - 1;
        if ((s8) column < 0) {
            column = 3;
        }
        for (i = 0; i < 4; i++) {
            if ((mUsedColumnMask & (1 << column)) == 0) {
                break;
            }
            column = column - 1;
            if ((s8) column < 0) {
                column = 3;
            }
        }
    }
    row = (AdvanceRandomAndSetCaller() & 0x7fff) * 9 >> 15;
    if (mUsedRowMask & (1 << row)) {
        row = row - 1;
        if ((s8) row < 0) {
            row = 8;
        }
        for (i = 0; i < 8; i++) {
            if ((mUsedRowMask & (1 << row)) == 0) {
                break;
            }
            row = row - 1;
            if ((s8) row < 0) {
                row = 8;
            }
        }
    }
    if (mChildKind != PUKUPUKU_CREATOR_CHILD_KIND_IN_RECT) {
        if (facing != 0) {
            facingBit = 0;
            createPos.x = gViewLeft[slotIndex] - 0x10000 - (column << 16);
        } else {
            facingBit = 1;
            createPos.x = gViewLeft[slotIndex] + gViewWidth[slotIndex] + 0x8000 + (column << 16);
        }
    } else {
        if (moveSpeed <= -0x800) {
            isNegativeSpeed = 1;
        }
        createPos.x = gViewLeft[slotIndex] + gViewWidth[slotIndex] + 0x8000 + (column << 16);
        facingBit = 1;
    }
    u8 thirdPick = (AdvanceRandomAndSetCaller() & 0x7fff) * 9 >> 15;
    s32 childFlag;
    if (isNegativeSpeed != 0) {
        childFlag = 0;
    } else {
        if (mCreateRemaining == 1) {
            childFlag = 0;
        } else if (mCreateRemaining != 2) {
            childFlag = 1;
        } else {
            childFlag = (AdvanceRandomAndSetCaller() & 0x7fff) * 2 >> 15;
        }
        if (mUsedThirdPickMask & (1 << thirdPick)) {
            thirdPick = thirdPick - 2;
            if ((s8) thirdPick < 0) {
                thirdPick = 8;
            }
            for (i = 0; i < 9; i++) {
                if ((mUsedThirdPickMask & (1 << thirdPick)) == 0) {
                    break;
                }
                thirdPick = thirdPick - 1;
                if ((s8) thirdPick < 0) {
                    thirdPick = 8;
                }
            }
        }
    }
    mUsedColumnMask = mUsedColumnMask | (1 << column);
    mUsedRowMask = mUsedRowMask | (1 << row);
    mUsedThirdPickMask = mUsedThirdPickMask | (1 << thirdPick);
    createPos.y = -0x20000 - (gViewTop[slotIndex] + (row << 16));
    ReactiveObject *child = CreatePukupukuAtPos(mChildKind | (facingBit << 31) | (childFlag << 12), &createPos);
    if (child != NULL) {
        createPos.x = gViewLeft[slotIndex] + 0x80000;
        createPos.y = -0x10000 - gViewTop[slotIndex];
        child->RefreshRectIdAt(&createPos);
    }
    if (mCreateRemaining != 0) {
        mCreateRemaining = mCreateRemaining - 1;
    }
    if (mCreateRemaining == 0) {
        mRunParity = (mRunParity + 1) & 1;
        mRunCount = mRunCount + 1;
        if (mRunParity == 0) {
            mUsedThirdPickMask = 0;
        }
    }
}

void PukupukuCreator::CreateChildAtFacingEdge(SlotPlayer *player, SlotPlayer *otherPlayer, u8 offsetIndex) {
    u8 facingBit = 0;
    Vector createPos;
    createPos.x = 0;
    createPos.y = 0;
    createPos.z = 0x80000;
    s8 otherSlotIndex = otherPlayer->mOwnerSlot;
    u8 facing = player->mFacing;
    s8 slotIndex = player->mOwnerSlot;
    if (facing != 0) {
        createPos.x = gViewLeft[slotIndex] - 0x10000;
    } else {
        facingBit = 1;
        createPos.x = gViewLeft[slotIndex] + gViewWidth[slotIndex] + 0x8000;
    }
    if (mHeightKind != 0) {
        createPos.y = player->mPos.y + player->mCenterOffset.y;
    } else {
        createPos.y = ((((AdvanceRandomAndSetCallerWrapper() >> 18) & 0x7f) + 0x20) << 12) - gViewTop[slotIndex];
    }
    createPos.y = createPos.y + gPukupukuCreatorCreateYOffsets[offsetIndex];
    BoundsRect boundsRect;
    boundsRect.mOffsetX = mBoundsOffset.mX << 12;
    boundsRect.mOffsetY = mBoundsOffset.mY << 12;
    boundsRect.mHalfWidth = mEndBoundsSize.mX << 11;
    boundsRect.mHalfHeight = mEndBoundsSize.mY << 11;
    if (IsBoundsOutsideView(&createPos, &boundsRect, otherSlotIndex) == 0) {
        if (facing != 0) {
            createPos.x = gViewLeft[otherSlotIndex] - 0x10000;
        } else {
            createPos.x = gViewLeft[otherSlotIndex] + gViewWidth[otherSlotIndex] + 0x8000;
        }
    }
    ReactiveObject *child = CreatePukupukuAtPos(mChildKind | (facingBit << 31), &createPos);
    if (child != NULL) {
        createPos.x = gViewLeft[slotIndex] + 0x80000;
        createPos.y = -0x10000 - gViewTop[slotIndex];
        child->RefreshRectIdAt(&createPos);
    }
}

void PukupukuCreator::AddPlayerTravelInRect() {
    if (GetSlotCount() == 1) {
        SlotPlayer *currentPlayer = GetCurrentSlotObject();
        if (IsInsideRect(currentPlayer) != 0) {
            s32 currentTravel = mPrevFirstPlayerPos.x - currentPlayer->mPos.x;
            if (currentTravel < 0) {
                currentTravel = -currentTravel;
            }
            mTravelDistance = mTravelDistance + currentTravel;
        }
        mPrevFirstPlayerPos.x = currentPlayer->mPos.x;
        return;
    }
    SlotPlayer *firstPlayer = GetPlayerObjectBySlot(0);
    SlotPlayer *secondPlayer = GetObjectBySlot(1);
    if (IsInsideRect(firstPlayer) != 0) {
        s32 firstTravel = mPrevFirstPlayerPos.x - firstPlayer->mPos.x;
        if (firstTravel < 0) {
            firstTravel = -firstTravel;
        }
        mTravelDistance = mTravelDistance + firstTravel;
    }
    mPrevFirstPlayerPos.x = firstPlayer->mPos.x;
    if (IsInsideRect(secondPlayer) != 0) {
        s32 secondTravel = mPrevSecondPlayerPos.x - secondPlayer->mPos.x;
        if (secondTravel < 0) {
            secondTravel = -secondTravel;
        }
        mTravelDistance = mTravelDistance + secondTravel;
    }
    mPrevSecondPlayerPos.x = secondPlayer->mPos.x;
}

BOOL PukupukuCreator::AdvanceCreateRuns() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mTimer = PUKUPUKU_CREATOR_START_DELAY_FRAMES;
        mTravelDistance = 0;
        mLastCreateTimer = 0;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        u8 isCreateDelayed = 0;
        SlotPlayer *firstPlayer;
        SlotPlayer *secondPlayer;
        if (GetSlotCount() == 1) {
            firstPlayer = GetCurrentSlotObject();
        } else {
            firstPlayer = GetObjectBySlot(0);
            secondPlayer = GetObjectBySlot(1);
        }
        if (mCreateRemaining != 0) {
            if (mCreateRemaining == 1) {
                if (mLastCreateTimer != 0) {
                    mLastCreateTimer = mLastCreateTimer - 1;
                    isCreateDelayed = 1;
                }
            }
            if (isCreateDelayed == 0) {
                CreateNextRunChild(firstPlayer);
            }
        }
        if (firstPlayer->mPos.x - mPrevFirstPlayerPos.x >= 0) {
            AddPlayerTravelInRect();
        } else {
            mTimer = mTimer + 1;
            mPrevFirstPlayerPos.x = firstPlayer->mPos.x;
            if (GetSlotCount() != 1) {
                mPrevSecondPlayerPos.x = secondPlayer->mPos.x;
            }
        }
        s32 travelLimit;
        if (mChildKind != PUKUPUKU_CREATOR_CHILD_KIND_IN_RECT) {
            travelLimit = 0x80000;
        } else {
            travelLimit = 0xc0000;
        }
        if (mTimer != 0) {
            mTimer = mTimer - 1;
        }
        if (mTimer == 0 || mTravelDistance > travelLimit) {
            u8 timerExpired = 0;
            if (mTimer == 0) {
                timerExpired += 1;
            }
            if (mChildKind != PUKUPUKU_CREATOR_CHILD_KIND_IN_RECT) {
                mTimer = (AdvanceRandomAndSetCallerWrapper() >> 16 & 0x3f) + 0x140;
            } else {
                mTimer = (AdvanceRandomAndSetCallerWrapper() >> 16 & 0x1f) + 0x240;
            }
            mTravelDistance = 0;
            if (GetSlotCount() == 1) {
                u8 isStartAllowed = 1;
                firstPlayer = GetCurrentSlotObject();
                BOOL isFirstPlayerGuided = (firstPlayer->mKind == SLOT_PLAYER_KIND_GUIDED) ? (1) : (0);
                if (isFirstPlayerGuided != 0) {
                    if (timerExpired == 0) {
                        isStartAllowed = 0;
                    }
                }
                if (isStartAllowed != 0) {
                    if (IsInsideRect(firstPlayer) != 0) {
                        if (mChildKind != PUKUPUKU_CREATOR_CHILD_KIND_IN_RECT) {
                            if ((mRunCount & 7) == 5) {
                                mCreateRemaining = 2;
                            } else {
                                mCreateRemaining = 1;
                            }
                        } else {
                            if ((mRunCount & 7) == 5) {
                                mCreateRemaining = 2;
                            } else {
                                mCreateRemaining = 3;
                            }
                        }
                        mUsedColumnMask = 0;
                        mUsedRowMask = 0;
                        mLastCreateTimer =
                            gPukupukuCreatorLastCreateTimers[(AdvanceRandomAndSetCaller() & 0x7fff) * 4 >> 15];
                        CreateNextRunChild(firstPlayer);
                    }
                }
            } else {
                firstPlayer = GetObjectBySlot(0);
                secondPlayer = GetObjectBySlot(1);
                u8 insideMask = 0;
                u8 offsetIndex;
                if (IsInsideRect(firstPlayer) != 0) {
                    insideMask |= 1;
                }
                if (IsInsideRect(secondPlayer) != 0) {
                    insideMask = insideMask | 2;
                }
                if (timerExpired == 0) {
                    BOOL isPlayerGuided = (firstPlayer->mKind == SLOT_PLAYER_KIND_GUIDED) ? (1) : (0);
                    if (isPlayerGuided != 0) {
                        insideMask = insideMask & ~1;
                    }
                    isPlayerGuided = (secondPlayer->mKind == SLOT_PLAYER_KIND_GUIDED) ? (1) : (0);
                    if (isPlayerGuided != 0) {
                        insideMask = insideMask & ~2;
                    }
                }
                if (insideMask != 0) {
                    if (insideMask == 3) {
                        offsetIndex = AdvanceRandomAndSetCallerWrapper() >> 18 & 2;
                        CreateChildAtFacingEdge(firstPlayer, secondPlayer, offsetIndex);
                        CreateChildAtFacingEdge(secondPlayer, firstPlayer, offsetIndex + 1);
                    } else {
                        if (insideMask == 2) {
                            firstPlayer = secondPlayer;
                        }
                        if (mChildKind != PUKUPUKU_CREATOR_CHILD_KIND_IN_RECT) {
                            if ((mRunCount & 7) == 5) {
                                mCreateRemaining = 2;
                            } else {
                                mCreateRemaining = 1;
                            }
                        } else {
                            if ((mRunCount & 7) == 5) {
                                mCreateRemaining = 2;
                            } else {
                                mCreateRemaining = 3;
                            }
                        }
                        mUsedColumnMask = 0;
                        mUsedRowMask = 0;
                        mLastCreateTimer =
                            gPukupukuCreatorLastCreateTimers[(AdvanceRandomAndSetCaller() & 0x7fff) * 4 >> 15];
                        CreateNextRunChild(firstPlayer);
                    }
                }
            }
        }
    }
    return TRUE;
}

s32 PukupukuCreator::TryInitOnCreate() {
    u32 creationWord = mCreationParam;
    mHeightKind = creationWord & 0xf;
    u8 kindIndex = (creationWord >> 4) & 0xf;
    mChildKind = gPukupukuCreatorChildKinds[kindIndex];
    mRectId = creationWord >> 8;
    mCreateRemaining = 0;
    mUsedThirdPickMask = 0;
    mUsedColumnMask = 0;
    mUsedRowMask = 0;
    mRunParity = 0;
    mRunCount = 0;
    mPrevRow = 0xff;
    for (s32 i = 0; i < 2; i++) {
        mChildIds[i] = 0;
    }
    mVisible = 0;
    mPendingReactions = 1;
    if (mChildKind == PUKUPUKU_CREATOR_CHILD_KIND_IN_RECT) {
        SetCurrentFunc(&gPukupukuCreatorInRectFuncEntry);
    } else {
        SetCurrentFunc(&gPukupukuCreatorRunsFuncEntry);
    }
    return TRUE;
}

void PukupukuCreator::RequestEndIfNoPlayerInZone() {
    if (GetSlotCount() == 1) {
        u8 inputSlotValue = GetObjectBySlot(gOwnParticipantIndex)->mContainingRectId;
        if (inputSlotValue != mContainingRectId) {
            RequestEndAndAdjustEntry(1);
        }
        return;
    }
    u8 firstSlotValue = GetObjectBySlot(0)->mContainingRectId;
    u8 secondSlotValue = GetObjectBySlot(1)->mContainingRectId;
    if (firstSlotValue == mContainingRectId) {
        return;
    }
    if (secondSlotValue == mContainingRectId) {
        return;
    }
    RequestEndAndAdjustEntry(1);
}

s32 PukupukuCreator::AdvanceOnExecute() {
    AdvanceCurrentFuncOrDefault();
    RequestEndIfNoPlayerInZone();
    return TRUE;
}

PukupukuCreatorFn gPukupukuCreatorInRectFuncEntry = &PukupukuCreator::AdvanceCreateWhileInRect;
PukupukuCreatorFn gPukupukuCreatorRunsFuncEntry = &PukupukuCreator::AdvanceCreateRuns;
