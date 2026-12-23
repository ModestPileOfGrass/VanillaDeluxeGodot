#include "ov109/path_tile_chain.h"
#include "main/sound_requests.h"
#include "neighbor_slope_rules.h"
#include "main/second_startup_screen.h"
#include "ov109/common.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "ov011/common.h"
#include "ov011/file_table_slot_entry_tables.h"
#include "main/course_table.h"
#include "main/common.h"
#include "parent_start_and_heap_forwarding.h"
#include "main/main_oam_entries.h"
#include "main/rect_records.h"
#include "main/nameplate_screen.h"
#include "ov000/reactive_object.h"
#include "ov000/tile_map_view_ov000.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "main/line_attachment.h"
#include "ov000/tile_contact_find.h"
#include "ov010/common.h"
#include "itcm/tile_contact_itcm.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"

// mNextFuncKind: which function AdvanceReverseXThenPick starts after its timer.
#define PATH_TILE_CHAIN_ELEMENTS_BY_VELOCITY 0
#define PATH_TILE_CHAIN_FALL_ONE_BY_ONE_ON_PATH 1
#define PATH_TILE_CHAIN_FALL_ONE_BY_ONE 2

BoundsRecord gPathTileChainEndBoundsRecord = {0,
                                              0,
                                              0x10000,
                                              -0x10000,
                                              PathTileChain::ResolveEndTopContact,
                                              0,
                                              (BoundsContactFn) PathTileChain::ResolveEndSideContact};
inline PathTileChainVoidNoArgFn PathTileChain::GetDrawEndsFunc() {
    return &PathTileChain::DrawEnds;
}
ProcessKindRecord gPathTileChainRecord = {{CreatePathTileChain, 0xd6, 0x114}, NopLoadPathTileChainFiles};
const s32 gDirectionOffsetX[5] = {0, 0, 0, -1, 1};

const s32 gDirectionOffsetY[5] = {0, 1, -1, 0, 0};

BoundsRecord gPathTileChainElementBoundsRecord = {0, 0, 0x10000, -0x10000, 0, 0, 0};

s8 gInstanceCount;

Process *CreatePathTileChain(void) {
    return new PathTileChain;
}

PathTileChainEnd::PathTileChainEnd() {
    if (mOwner == NULL) {
        mOwner = NULL;
    }
}

PathTileChainEnd::~PathTileChainEnd() {
    if (mOwner == NULL) {
        mOwner = NULL;
    }
}

void PathTileChainEnd::InitEnd(PathTileChain *owner, Vector *position, u16 pathIndex, s32 *pathIndexForwardPtr,
                               s32 *pathIndexReversedPtr) {
    mPos.x = position->x;
    mPos.y = position->y;
    mPos.z = position->z;
    mPrevPos.x = position->x;
    mPrevPos.y = position->y;
    mPrevPos.z = position->z;
    s32 tileStartY = position->y;
    s32 tileStartX = position->x;
    mTileStartPos.mX = tileStartX;
    mTileStartPos.mY = tileStartY;
    if (mOwner == NULL) {
        mOwner = owner;
    }
    mPathIndex = pathIndex;
    mPathIndexForward = *pathIndexForwardPtr;
    mPathIndexReversed = *pathIndexReversedPtr;
}

void PathTileChainEnd::DrawEnd() {
    DrawAtTileCenter();
}

BOOL PathTileChainEnd::AdvanceAlongPath() {
    s8 *directionCodes = mOwner->mDirectionCodes;
    if (directionCodes == NULL) {
        return FALSE;
    }
    s32 directionCode = directionCodes[mPathIndex];
    if (directionCode == 0) {
        return FALSE;
    }
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    PathTileChain *owner = mOwner;
    s32 speed = owner->mSpeed;
    if (owner->mUnk_3f3 == 0) {
        mPos.x += speed * gDirectionOffsetX[directionCode];
        mPos.y += speed * gDirectionOffsetY[directionCode];
    } else {
        mPos.x -= speed * gDirectionOffsetX[directionCode];
        mPos.y -= speed * gDirectionOffsetY[directionCode];
    }
    s32 distanceFromTileStart;
    if ((u8) (s8) (directionCode - 3) <= 1) {
        distanceFromTileStart = mPos.x - mTileStartPos.mX;
    } else if ((u8) (s8) (directionCode - 1) <= 1) {
        distanceFromTileStart = mPos.y - mTileStartPos.mY;
    }
    if (distanceFromTileStart < 0) {
        distanceFromTileStart = -distanceFromTileStart;
    }
    if (distanceFromTileStart >= 0x10000) {
        PathTileChain *endsOwner = mOwner;
        if (this == &endsOwner->mEnds[endsOwner->mUnk_3f3]) {
            StartSoundId(SE_OBJ_SNAKE_BLOCK, &mPos);
            mOwner->PushEndPosition();
            mOwner->WritePositionTiles();
        }
        AdvancePathIndex();
        s32 tileStartY = mPos.y;
        s32 tileStartX = mPos.x;
        mTileStartPos.mX = tileStartX;
        mTileStartPos.mY = tileStartY;
        return TRUE;
    }
    return FALSE;
}

void PathTileChainEnd::AdvancePathIndex() {
    if (mOwner == NULL) {
        return;
    }
    if (mOwner->mUnk_3f3 == 0) {
        mPathIndex = mPathIndex + 1;
    } else {
        mPathIndex = mPathIndex - 1;
    }
}

void PathTileChainEnd::InitFromRecordAndAddToList() {
    if (mOwner == NULL) {
        return;
    }
    Vector *ownerPosPtr = &mOwner->mPos;
    Vector savedOwnerPos = *ownerPosPtr;
    PathTileChain *owner = mOwner;
    owner->mPos.x = mPos.x;
    owner->mPos.y = mPos.y;
    owner->mPos.z = mPos.z;
    Vector unitVector(0x1000, 0x1000, 0x1000);
    mBounds.InitFromRecord(mOwner, &gPathTileChainEndBoundsRecord, 0, 0, &unitVector);
    mBounds.mOptionFlags = BOUNDS_OPTION_FLAG_NO_ATTACHED_X_SHIFT;
    mBounds.AddToList();
    owner = mOwner;
    owner->mPos.x = savedOwnerPos.x;
    owner->mPos.y = savedOwnerPos.y;
    owner->mPos.z = savedOwnerPos.z;
}

void PathTileChainEnd::RefreshBoundsAtPos() {
    if (mOwner == NULL) {
        return;
    }
    Vector *ownerPosPtr = &mOwner->mPos;
    Vector savedOwnerPos = *ownerPosPtr;
    Vector *ownerPrevPosPtr = &mOwner->mPrevPos;
    Vector savedOwnerPrevPos = *ownerPrevPosPtr;
    Vector *endPrevPosPtr = &mPrevPos;
    PathTileChain *owner = mOwner;
    owner->mPos.x = mPos.x;
    owner->mPos.y = mPos.y;
    owner->mPos.z = mPos.z;
    owner = mOwner;
    owner->mPrevPos.x = endPrevPosPtr->x;
    owner->mPrevPos.y = endPrevPosPtr->y;
    owner->mPrevPos.z = endPrevPosPtr->z;
    mBounds.RefreshBounds();
    owner = mOwner;
    owner->mPos.x = savedOwnerPos.x;
    owner->mPos.y = savedOwnerPos.y;
    owner->mPos.z = savedOwnerPos.z;
    owner = mOwner;
    owner->mPrevPos.x = savedOwnerPrevPos.x;
    owner->mPrevPos.y = savedOwnerPrevPos.y;
    owner->mPrevPos.z = savedOwnerPrevPos.z;
}

void PathTileChainEnd::RemoveFromListAtPos() {
    if (mOwner == NULL) {
        return;
    }
    Vector *ownerPosPtr = &mOwner->mPos;
    Vector savedOwnerPos = *ownerPosPtr;
    PathTileChain *owner = mOwner;
    owner->mPos.x = mPos.x;
    owner->mPos.y = mPos.y;
    owner->mPos.z = mPos.z;
    mBounds.RemoveFromList();
    owner = mOwner;
    owner->mPos.x = savedOwnerPos.x;
    owner->mPos.y = savedOwnerPos.y;
    owner->mPos.z = savedOwnerPos.z;
}

void PathTileChainElement::DrawElement() {
    DrawAtTileCenter(mPos);
}

void PathTileChainElement::InitFromRecordAndAddToList() {
    Vector *ownerPosPtr = &mOwner->mPos;
    Vector savedOwnerPos = *ownerPosPtr;
    Vector elementPos;
    elementPos.x = mPos.mX;
    elementPos.y = mPos.mY;
    elementPos.z = 0;
    ReactiveObject *owner = mOwner;
    owner->mPos.x = elementPos.x;
    owner->mPos.y = elementPos.y;
    owner->mPos.z = elementPos.z;
    Vector unitVector(0x1000, 0x1000, 0x1000);
    mBounds.InitFromRecord(mOwner, &gPathTileChainElementBoundsRecord, 0, 0, &unitVector);
    mBounds.mOptionFlags = BOUNDS_OPTION_FLAG_NO_ATTACHED_X_SHIFT;
    mBounds.AddToList();
    owner = mOwner;
    owner->mPos.x = savedOwnerPos.x;
    owner->mPos.y = savedOwnerPos.y;
    owner->mPos.z = savedOwnerPos.z;
}

void PathTileChainElement::RefreshBoundsAtPos() {
    Vector *ownerPosPtr = &mOwner->mPos;
    Vector savedOwnerPos = *ownerPosPtr;
    Vector *ownerPrevPosPtr = &mOwner->mPrevPos;
    Vector savedOwnerPrevPos = *ownerPrevPosPtr;
    Vector elementPos;
    elementPos.x = mPos.mX;
    elementPos.y = mPos.mY;
    elementPos.z = 0;
    Vector elementPrevPos;
    elementPrevPos.x = mPrevPos.mX;
    elementPrevPos.y = mPrevPos.mY;
    elementPrevPos.z = 0;
    ReactiveObject *owner = mOwner;
    owner->mPos.x = elementPos.x;
    owner->mPos.y = elementPos.y;
    owner->mPos.z = elementPos.z;
    owner = mOwner;
    owner->mPrevPos.x = elementPrevPos.x;
    owner->mPrevPos.y = elementPrevPos.y;
    owner->mPrevPos.z = elementPrevPos.z;
    mBounds.RefreshBounds();
    owner = mOwner;
    owner->mPos.x = savedOwnerPos.x;
    owner->mPos.y = savedOwnerPos.y;
    owner->mPos.z = savedOwnerPos.z;
    owner = mOwner;
    owner->mPrevPos.x = savedOwnerPrevPos.x;
    owner->mPrevPos.y = savedOwnerPrevPos.y;
    owner->mPrevPos.z = savedOwnerPrevPos.z;
}

void PathTileChainElement::RemoveFromListAtPos() {
    Vector *ownerPosPtr = &mOwner->mPos;
    Vector savedOwnerPos = *ownerPosPtr;
    Vector elementPos;
    elementPos.x = mPos.mX;
    elementPos.y = mPos.mY;
    elementPos.z = 0;
    ReactiveObject *owner = mOwner;
    owner->mPos.x = elementPos.x;
    owner->mPos.y = elementPos.y;
    owner->mPos.z = elementPos.z;
    mBounds.RemoveFromList();
    owner = mOwner;
    owner->mPos.x = savedOwnerPos.x;
    owner->mPos.y = savedOwnerPos.y;
    owner->mPos.z = savedOwnerPos.z;
}

void PathTileChainElement::SetupLineAndAddToList() {
    Vector *ownerPosPtr = &mOwner->mPos;
    Vector savedOwnerPos = *ownerPosPtr;
    Vector elementPos;
    elementPos.x = mPos.mX;
    elementPos.y = mPos.mY;
    elementPos.z = 0;
    ReactiveObject *owner = mOwner;
    owner->mPos.x = elementPos.x;
    owner->mPos.y = elementPos.y;
    owner->mPos.z = elementPos.z;
    Vector unitVector(0x1000, 0x1000, 0x1000);
    mLine.SetupFromArgs(mOwner, 0x8000, 0, 0, 0x8000, -0x8000, 0, 0, &unitVector);
    mLine.mCarryByMovement = 1;
    mLine.mLineFlags = mLine.mLineFlags & ~POINT_LINE_FLAG_Y_NOT_CARRIED;
    mLine.mLineFlags = mLine.mLineFlags | 0x2000;
    mLine.AddToList();
    owner = mOwner;
    owner->mPos.x = savedOwnerPos.x;
    owner->mPos.y = savedOwnerPos.y;
    owner->mPos.z = savedOwnerPos.z;
}

void PathTileChainElement::RefreshLinePointsAtPos() {
    Vector *ownerPosPtr = &mOwner->mPos;
    Vector savedOwnerPos = *ownerPosPtr;
    Vector *ownerPrevPosPtr = &mOwner->mPrevPos;
    Vector savedOwnerPrevPos = *ownerPrevPosPtr;
    Vector elementPos;
    elementPos.x = mPos.mX;
    elementPos.y = mPos.mY;
    elementPos.z = 0;
    Vector elementPrevPos;
    elementPrevPos.x = mPrevPos.mX;
    elementPrevPos.y = mPrevPos.mY;
    elementPrevPos.z = 0;
    ReactiveObject *owner = mOwner;
    owner->mPos.x = elementPos.x;
    owner->mPos.y = elementPos.y;
    owner->mPos.z = elementPos.z;
    owner = mOwner;
    owner->mPrevPos.x = elementPrevPos.x;
    owner->mPrevPos.y = elementPrevPos.y;
    owner->mPrevPos.z = elementPrevPos.z;
    mLine.RefreshPointsFromOwner();
    owner = mOwner;
    owner->mPos.x = savedOwnerPos.x;
    owner->mPos.y = savedOwnerPos.y;
    owner->mPos.z = savedOwnerPos.z;
    owner = mOwner;
    owner->mPrevPos.x = savedOwnerPrevPos.x;
    owner->mPrevPos.y = savedOwnerPrevPos.y;
    owner->mPrevPos.z = savedOwnerPrevPos.z;
}

void PathTileChainElement::RemoveLineFromListAtPos() {
    Vector *ownerPosPtr = &mOwner->mPos;
    Vector savedOwnerPos = *ownerPosPtr;
    Vector elementPos;
    elementPos.x = mPos.mX;
    elementPos.y = mPos.mY;
    elementPos.z = 0;
    ReactiveObject *ownerForSet = mOwner;
    ownerForSet->mPos.x = elementPos.x;
    ownerForSet->mPos.y = elementPos.y;
    ownerForSet->mPos.z = elementPos.z;
    mLine.RemoveFromList();
    ReactiveObject *ownerForRestore = mOwner;
    ownerForRestore->mPos.x = savedOwnerPos.x;
    ownerForRestore->mPos.y = savedOwnerPos.y;
    ownerForRestore->mPos.z = savedOwnerPos.z;
}

PathTileChain::PathTileChain() {
    mDirectionCodes = NULL;
    mPositions = NULL;
    mElements = NULL;
    gInstanceCount = gInstanceCount + 1;
}

PathTileChain::~PathTileChain() {
    if (mDirectionCodes != NULL) {
        ForwardFreeToCurrentHeap(mDirectionCodes);
        mDirectionCodes = NULL;
    }
    if (mPositions != NULL) {
        delete[] mPositions;
        mPositions = NULL;
    }
    if (mElements != NULL) {
        delete[] mElements;
        mElements = NULL;
    }
    gInstanceCount = gInstanceCount - 1;
    if (gInstanceCount < 0) {
        gInstanceCount = 0;
    }
}

BOOL NopLoadPathTileChainFiles() {
    return TRUE;
}

BOOL PathTileChain::TryCreateModelsOrLocateTexture() {
    return TRUE;
}

void PathTileChain::ResolveEndTopContact(PathTileChain *chain, SlotPlayer *player) {
    if (player->mKindNumber != PROCESS_KIND_SLOT_PLAYER) {
        return;
    }
    if (chain->mDirectionCodes[chain->mEnds[0].mPathIndex] != 1) {
        return;
    }
    BOOL isGiant = player->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
    if (!isGiant) {
        return;
    }
    if ((player->mPrevContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) == 0) {
        return;
    }
    player->TryResistCrush();
}

void PathTileChain::ResolveEndSideContact(PathTileChain *chain, SlotPlayer *player) {
    Vector unusedVector1;
    Vector unusedVector2;
    if (player->mKindNumber != PROCESS_KIND_SLOT_PLAYER) {
        return;
    }
    PathTileChainEnd *firstEnd = &chain->mEnds[0];
    u16 pathIndex = firstEnd->mPathIndex;
    s32 directionCode = chain->mDirectionCodes[pathIndex];
    s32 endHorizontal = firstEnd->mPos.x;
    s32 playerHorizontal = player->mPos.x;
    if (directionCode == 4) {
        if (playerHorizontal >= endHorizontal + 0x8000) {
            player->mMoverPushedSideBits |= SLOT_PLAYER_MOVER_PUSHED_SIDE_RIGHT_WALL;
        }
    } else if (directionCode == 3) {
        if (playerHorizontal <= endHorizontal - 0x8000) {
            player->mMoverPushedSideBits |= SLOT_PLAYER_MOVER_PUSHED_SIDE_LEFT_WALL;
        }
    }
}

void PathTileChain::SetCurrentFunc(PathTileChainCurrentFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != 0) {
        mCurrentFuncStep = -1;
        (this->*mCurrentFunc)(funcArgument);
    }
    mCurrentFunc = newFunc;
    mCurrentFuncStep = 0;
    if (newFunc != 0) {
        (this->*mCurrentFunc)(funcArgument);
    }
}

BOOL PathTileChain::AdvanceCurrentFunc(s32 funcArgument) {
    if (mCurrentFunc == 0) {
        return TRUE;
    }
    return (this->*mCurrentFunc)(funcArgument);
}

BOOL PathTileChain::AdvanceEndsOrRunPathEndHandler(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != -1) {
        if (IsAtPathEnd()) {
            (this->*mPathEndHandler)();
        } else {
            mEnds[0].AdvanceAlongPath();
            mEnds[1].AdvanceAlongPath();
        }
    }
    return TRUE;
}

BOOL PathTileChain::IsAtPathEnd() {
    return mDirectionCodes[mEnds[mUnk_3f3].mPathIndex] == 0;
}

void PathTileChain::WriteEndTiles() {
    Vector *firstEndPosPtr = &mEnds[0].mPos;
    Vector endPos = *firstEndPosPtr;
    gTileMapView->WriteTileValueFromTable(endPos.x >> 12 & 0xffff, -endPos.y >> 12 & 0xffff, 13, 0);
    Vector *secondEndPosPtr = &mEnds[1].mPos;
    endPos = *secondEndPosPtr;
    gTileMapView->WriteTileValueFromTable(endPos.x >> 12 & 0xffff, -endPos.y >> 12 & 0xffff, 13, 0);
    mClearTilesPending = 0;
    mPendingReactions |= PENDING_REACTION_STOMP;
}

void PathTileChain::EnterReverseXThenVelocity() {
    ClearPositionTiles();
    mClearTilesPending = 0;
    InitElements();
    mEnds[0].RemoveFromListAtPos();
    mEnds[1].RemoveFromListAtPos();
    mNextFuncKind = PATH_TILE_CHAIN_ELEMENTS_BY_VELOCITY;
    mDrawFunc = &PathTileChain::DrawElementsWrapper;
    SetCurrentFunc(&PathTileChain::AdvanceReverseXThenPick, 1);
}

void PathTileChain::ReversePath() {
    s32 i;
    s32 lowIndex;
    s32 highIndex;
    u8 innerCount;
    Vector *otherEndPosPtr;
    mUnk_3f3 = mUnk_3f3 ^ 1;
    ClearPositionTiles();
    for (i = 0; i < 2; i++) {
        u16 pathIndex;
        if (mUnk_3f3 != 0) {
            pathIndex = mEnds[i].mPathIndexReversed;
        } else {
            pathIndex = mEnds[i].mPathIndexForward;
        }
        mEnds[i].mPathIndex = pathIndex;
    }

    innerCount = mInnerCount;
    if (innerCount == 0) {
        return;
    }
    if (mPositions == NULL) {
        return;
    }
    highIndex = innerCount;
    lowIndex = 1;
    for (i = 0; i < innerCount >> 1; i++) {
        PlaneVector *lowPosition = &mPositions[lowIndex];
        PlaneVector *highPosition = &mPositions[highIndex];
        PlaneVector savedPosition = *lowPosition;
        lowPosition->mX = highPosition->mX;
        lowPosition->mY = highPosition->mY;
        highPosition = &mPositions[highIndex];
        highPosition->mX = savedPosition.mX;
        highPosition->mY = savedPosition.mY;
        highIndex--;
        lowIndex++;
    }

    Vector activeEndPos = mEnds[mUnk_3f3].mPos;
    Vector otherEndPos = mEnds[mUnk_3f3 + 1 & 1].mPos;
    mPositions[0].mX = activeEndPos.x;
    mPositions[0].mY = activeEndPos.y;
    otherEndPosPtr = &otherEndPos;
    mPositions[innerCount + 1].mX = otherEndPosPtr->x;
    mPositions[innerCount + 1].mY = otherEndPos.y;
    WritePositionTiles();
}

void PathTileChain::EnterReverseXFromParam() {
    ClearPositionTiles();
    mClearTilesPending = 0;
    InitElements();
    mEnds[0].RemoveFromListAtPos();
    mEnds[1].RemoveFromListAtPos();
    s32 handlerIndex = (mCreationParam >> 28) & 7;
    if (handlerIndex == 1) {
        mNextFuncKind = PATH_TILE_CHAIN_FALL_ONE_BY_ONE_ON_PATH;
    } else if (handlerIndex == 4) {
        mNextFuncKind = PATH_TILE_CHAIN_FALL_ONE_BY_ONE;
    }
    mDrawFunc = &PathTileChain::DrawElementsWrapper;
    SetCurrentFunc(&PathTileChain::AdvanceReverseXThenPick, 1);
}

BOOL PathTileChain::AdvanceUntilRiddenThenMoveEnds(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        SetupBoundsBetweenEnds();
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep == -1) {
        mLine.RemoveFromList();
    } else if (IsPlayerOnLine()) {
        SetCurrentFunc(&PathTileChain::AdvanceEndsOrRunPathEndHandler, 0);
    }
    return TRUE;
}

void PathTileChain::SetupBoundsBetweenEnds() {
    Vector firstEndPos;
    Vector secondEndPos;
    Vector *firstEndPosPtr = &mEnds[0].mPos;
    firstEndPos = *firstEndPosPtr;
    Vector *secondEndPosPtr = &mEnds[1].mPos;
    secondEndPos = *secondEndPosPtr;
    Vector centerPos;
    s32 chainWidth = firstEndPos.x + 0x10000 - secondEndPos.x;
    if (chainWidth < 0) {
        chainWidth = -chainWidth;
    }
    centerPos.x = secondEndPos.x + (chainWidth >> 1);
    centerPos.y = secondEndPos.y + 0x2000;
    centerPos.z = secondEndPos.z;
    mPos.x = centerPos.x;
    mPos.y = centerPos.y;
    mPos.z = centerPos.z;
    s32 halfWidth = chainWidth >> 1;
    mLine.SetupFromArgs(this, 0, 0, 0, halfWidth, -halfWidth, 0, 0, NULL);
    mLine.AddToList();
}

BOOL PathTileChain::IsPlayerOnLine() {
    LineAttachment *attachment = mLine.mFirstRider;
    while (attachment != NULL) {
        if (attachment->mOwner->mGroup == 1) {
            return TRUE;
        }
        attachment = attachment->mNextObject;
    }
    return FALSE;
}

BOOL PathTileChain::AdvanceReverseXThenPick(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        mVelocity.x = 0x1000;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mTimer = 48;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != -1) {
        s32 i;
        mTimer = mTimer - 1;
        if (mTimer < 0) {
            BOOL isFallOnPath = mNextFuncKind == PATH_TILE_CHAIN_FALL_ONE_BY_ONE_ON_PATH;
            if (isFallOnPath) {
                SetCurrentFunc(&PathTileChain::AdvanceFallOneByOneOnPath, 1);
            } else {
                BOOL isFall = mNextFuncKind == PATH_TILE_CHAIN_FALL_ONE_BY_ONE;
                if (isFall) {
                    SetCurrentFunc(&PathTileChain::AdvanceFallOneByOne, 1);
                } else {
                    BOOL isByVelocity = mNextFuncKind == PATH_TILE_CHAIN_ELEMENTS_BY_VELOCITY;
                    if (isByVelocity) {
                        SetCurrentFunc(&PathTileChain::AdvanceElementsByVelocity, 1);
                    }
                }
            }
            return TRUE;
        }
        if (mTimer & 1) {
            mVelocity.x = -mVelocity.x;
        }
        PlaneVector offset;
        for (i = 0; i < mInnerCount + 2; i++) {
            PathTileChainElement *element;
            offset.mX = mVelocity.x;
            offset.mY = mVelocity.y;
            element = &mElements[i];
            element->mPos.mX += offset.mX;
            element->mPos.mY += offset.mY;
            mElements[i].RefreshBoundsAtPos();
            element = &mElements[i];
            element->mPrevPos.mX = element->mPos.mX;
            element->mPrevPos.mY = element->mPos.mY;
        }
    }
    return TRUE;
}

BOOL PathTileChain::AdvanceElementsByVelocity(s32 funcArgument) {
    s32 i;
    if (mCurrentFuncStep == 0) {
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mTargetVelocity.x = 0;
        mTargetVelocity.y = -0x2000;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = -0x300;
        mTimer = 6 * FRAMES_PER_SECOND;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != -1) {
        mTimer = mTimer - 1;
        if (mTimer < 0) {
            mPendingReactions |= PENDING_REACTION_STOMP;
            return TRUE;
        }
        AdvanceVelocityY();
        PlaneVector offset;
        for (i = 0; i < mInnerCount + 2; i++) {
            PathTileChainElement *element;
            offset.mX = mVelocity.x;
            offset.mY = -mVelocity.y;
            element = &mElements[i];
            element->mPos.mX += offset.mX;
            element->mPos.mY += offset.mY;
            mElements[i].RefreshBoundsAtPos();
            element = &mElements[i];
            element->mPrevPos = element->mPos;
        }
    }
    return TRUE;
}

PathTileChainElement::PathTileChainElement() {
    mPresent = 0;
    mOwner = NULL;
}

PathTileChainElement::~PathTileChainElement() {
    RemoveFromListAtPos();
}

void PathTileChain::InitElements() {
    s32 i;
    PathTileChainElement *element;
    if (mInnerCount == 0) {
        return;
    }
    mElements = new PathTileChainElement[mInnerCount + 2];
    Vector *firstEndPosPtr = &mEnds[0].mPos;
    Vector endPos = *firstEndPosPtr;
    s32 endHorizontal = endPos.x;
    s32 endVertical = endPos.y;
    element = mElements;
    element->mPos.mX = endHorizontal;
    element->mPos.mY = endVertical;
    element = mElements;
    element->mPrevPos = element->mPos;
    element = mElements;
    element->mVelocity.mX = 0;
    element->mVelocity.mY = 0;
    mElements->mTimer = 4 * FRAMES_PER_SECOND;
    if (mElements->mOwner == NULL) {
        mElements->mOwner = this;
    }
    mElements->InitFromRecordAndAddToList();
    mElements->mPresent = 1;
    Vector *secondEndPosPtr = &mEnds[1].mPos;
    endPos = *secondEndPosPtr;
    endHorizontal = endPos.x;
    endVertical = endPos.y;
    element = &mElements[mInnerCount + 1];
    element->mPos.mX = endHorizontal;
    element->mPos.mY = endVertical;
    element = &mElements[mInnerCount + 1];
    element->mPrevPos = element->mPos;
    element = &mElements[mInnerCount + 1];
    element->mVelocity.mX = 0;
    element->mVelocity.mY = 0;
    mElements[mInnerCount + 1].mTimer = 4 * FRAMES_PER_SECOND;
    element = &mElements[mInnerCount + 1];
    if (element->mOwner == NULL) {
        element->mOwner = this;
    }
    mElements[mInnerCount + 1].InitFromRecordAndAddToList();
    mElements[mInnerCount + 1].mPresent = 1;
    for (i = 0; i < mInnerCount; i++) {
        PlaneVector *position = &mPositions[i + 1];
        s32 positionVertical = position->mY;
        s32 positionHorizontal = position->mX;
        element = &mElements[i + 1];
        element->mPos.mX = positionHorizontal;
        element->mPos.mY = positionVertical;
        element = &mElements[i + 1];
        element->mPrevPos = element->mPos;
        element = &mElements[i + 1];
        element->mVelocity.mX = 0;
        element->mVelocity.mY = 0;
        mElements[i + 1].mTimer = 4 * FRAMES_PER_SECOND;
        element = &mElements[i + 1];
        if (element->mOwner == NULL) {
            element->mOwner = this;
        }
        mElements[i + 1].InitFromRecordAndAddToList();
        mElements[i + 1].mPresent = 1;
    }
}

BOOL PathTileChain::AdvanceFallOneByOneOnPath(s32 funcArgument) {
    s32 lastIndex;
    s32 codeIndex;
    PathTileChainElement *element;
    s32 i;
    if (mCurrentFuncStep == 0) {
        mLastFallingIndex = 0;
        mLastFallingIndex = -1;
        mFramesSinceFallStart = -1;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != -1) {
        lastIndex = mInnerCount + 1;
        BOOL isLastExpired = mElements[lastIndex].mTimer < 0;
        if (isLastExpired) {
            mPendingReactions |= PENDING_REACTION_STOMP;
            return TRUE;
        }
        if (mLastFallingIndex < lastIndex) {
            mFramesSinceFallStart = mFramesSinceFallStart + 1;
            mFramesSinceFallStart = mFramesSinceFallStart & 7;
            BOOL isCountWrapped = mFramesSinceFallStart == 0;
            if (isCountWrapped) {
                if (mLastFallingIndex < mInnerCount + 1) {
                    mLastFallingIndex = mLastFallingIndex + 1;
                }
                mElements[mLastFallingIndex].RemoveFromListAtPos();
                mElements[mLastFallingIndex].SetupLineAndAddToList();
            }
        }
        codeIndex = mDirectionCodeCount;
        element = mElements;
        for (i = 0; i < mInnerCount + 2; i++) {
            BOOL isPresent = element->mPresent == 1;
            if (isPresent) {
                element->mTimer = element->mTimer - 1;
                BOOL isExpired = element->mTimer < 0;
                if (isExpired) {
                    element->RemoveLineFromListAtPos();
                    element->mPresent = 0;
                } else {
                    if (i <= mLastFallingIndex) {
                        if ((u8) (s8) (mDirectionCodes[mDirectionCodeCount] - 1) <= 1) {
                            element->mVelocity.mX = 0x800;
                        }
                        element->mVelocity.mY += 0x300;
                        if (element->mVelocity.mY > 0x4000) {
                            element->mVelocity.mY = 0x4000;
                        }
                        element->mPos.mX += element->mVelocity.mX;
                        element->mPos.mY -= element->mVelocity.mY;
                        element->mTimer = element->mTimer - 1;
                        element->RefreshLinePointsAtPos();
                    } else {
                        s32 directionCode = mDirectionCodes[codeIndex];
                        PlaneVector offset(gDirectionOffsetX[directionCode] << 13,
                                           gDirectionOffsetY[directionCode] << 13);
                        codeIndex--;
                        element->mPos.mX += offset.mX;
                        element->mPos.mY += offset.mY;
                        element->RefreshBoundsAtPos();
                    }
                    element->mPrevPos.mX = element->mPos.mX;
                    element->mPrevPos.mY = element->mPos.mY;
                }
            }
            element++;
        }
    }
    return TRUE;
}

BOOL PathTileChain::AdvanceFallOneByOne(s32 funcArgument) {
    PathTileChainElement *element;
    s32 i;
    if (mCurrentFuncStep == 0) {
        mLastFallingIndex = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != -1) {
        BOOL isLastExpired = mElements[mInnerCount + 1].mTimer < 0;
        if (isLastExpired) {
            mPendingReactions |= PENDING_REACTION_STOMP;
            return TRUE;
        }
        mFramesSinceFallStart = mFramesSinceFallStart + 1;
        mFramesSinceFallStart = mFramesSinceFallStart & 7;
        BOOL isCountWrapped = mFramesSinceFallStart == 0;
        if (isCountWrapped) {
            if (mLastFallingIndex < mInnerCount + 1) {
                mLastFallingIndex = mLastFallingIndex + 1;
            }
        }
        element = mElements;
        for (i = 0; i < mInnerCount + 2; i++) {
            BOOL isPresent = element->mPresent == 1;
            if (isPresent) {
                element->mTimer = element->mTimer - 1;
                BOOL isExpired = element->mTimer < 0;
                if (isExpired) {
                    element->RemoveFromListAtPos();
                    element->mPresent = 0;
                } else {
                    if (i <= mLastFallingIndex) {
                        element->mVelocity.mY += 0x300;
                        if (element->mVelocity.mY > 0x4000) {
                            element->mVelocity.mY = 0x4000;
                        }
                        element->mPos.mX += element->mVelocity.mX;
                        element->mPos.mY -= element->mVelocity.mY;
                        element->mTimer = element->mTimer - 1;
                    }
                    element->RefreshBoundsAtPos();
                    element->mPrevPos.mX = element->mPos.mX;
                    element->mPrevPos.mY = element->mPos.mY;
                }
            }
            element++;
        }
    }
    return TRUE;
}

s32 PathTileChain::TryInitOnCreate() {
    if (((mCreationParam >> 16) & 0xff) != 0) {
        if (gInstanceCount > 1) {
            return FALSE;
        }
    }
    if (!TryCreateFittedHeap(0x40, gProcessHeap)) {
        return FALSE;
    }
    InitSpeed();
    mInnerCount = ((mCreationParam >> 12) & 0xf) + 1;
    mUnk_3f5 = ((mCreationParam >> 12) & 0xf) + 3;
    mUnk_3f6 = mInnerCount;
    InitDirectionCodes();
    InitEnds();
    mElements = NULL;
    mUnk_3fe = -1;
    InitPositions();
    WritePositionTiles();
    mClearTilesPending = 1;
    InitPathEndHandler();
    mDrawFunc = GetDrawEndsFunc();
    SetCurrentFunc(&PathTileChain::AdvanceUntilRiddenThenMoveEnds, 0);
    return TRUE;
}

void PathTileChain::InitSpeed() {
    s32 speeds[2] = {0x1000, 0x800};
    mSpeed = speeds[(mCreationParam >> 24) & 1];
}

void PathTileChain::InitPathEndHandler() {
    PathTileChainVoidNoArgFn handlers[5] = {&PathTileChain::WriteEndTiles, &PathTileChain::EnterReverseXFromParam,
                                            &PathTileChain::ReversePath, &PathTileChain::EnterReverseXThenVelocity,
                                            &PathTileChain::EnterReverseXFromParam};
    mPathEndHandler = handlers[(mCreationParam >> 28) & 7];
}

void PathTileChain::InitEnds() {
    Path *path = FindPathById((mCreationParam >> 4) & 0xf);
    PathPoint *points = &gCourseTables[11].mPathPoints[path->mFirstPointIndex];
    s32 startIndex = (mCreationParam >> 16) & 0xff;
    PathPoint *startPoint = &points[startIndex];
    s32 startHorizontal = (startPoint[0].mX << 12) & 0xffff0000;
    s32 startRawVertical = startPoint[0].mY;
    Vector startPos;
    Vector firstEndStartPos;
    Vector secondEndStartPos;
    startPos.x = startHorizontal;
    startPos.y = (-startRawVertical << 12) & 0xffff0000;
    s32 startDepth = mPos.z;
    startPos.z = startDepth;
    firstEndStartPos.x = startHorizontal + ((mInnerCount + 1) << 16);
    firstEndStartPos.y = (-startRawVertical << 12) & 0xffff0000;
    firstEndStartPos.z = startDepth;
    secondEndStartPos.x = startHorizontal;
    secondEndStartPos.y = (-startRawVertical << 12) & 0xffff0000;
    secondEndStartPos.z = startDepth;
    s32 forwardIndex = mInnerCount + 2;
    s32 reversedIndex = mDirectionCodeCount;
    mEnds[0].InitEnd(this, &firstEndStartPos, (mInnerCount + 2), &forwardIndex, &reversedIndex);
    forwardIndex = 1;
    reversedIndex = mDirectionCodeCount - (mInnerCount + 1);
    mEnds[1].InitEnd(this, &secondEndStartPos, 1, &forwardIndex, &reversedIndex);
    mEnds[0].InitFromRecordAndAddToList();
    mEnds[1].InitFromRecordAndAddToList();
}

void PathTileChain::InitPositions() {
    s32 i;
    s32 innerCount = mInnerCount;
    if (innerCount == 0) {
        return;
    }
    mPositions = new PlaneVector[innerCount + 2];
    if (mUnk_3f3 == 0) {
        Vector *firstEndPosPtr = &mEnds[0].mPos;
        Vector firstEndPos = *firstEndPosPtr;
        for (i = 0; i < innerCount + 1; i++) {
            mPositions[i].mX = firstEndPos.x;
            mPositions[i].mY = firstEndPos.y;
            firstEndPos.x -= 0x10000;
        }
    } else {
        Vector *secondEndPosPtr = &mEnds[1].mPos;
        Vector secondEndPos = *secondEndPosPtr;
        for (i = 0; i < (s32) innerCount + 1; i++) {
            mPositions[i].mX = secondEndPos.x;
            mPositions[i].mY = secondEndPos.y;
            secondEndPos.x += 0x10000;
        }
    }
}

void PathTileChain::PushEndPosition() {
    s32 i;
    s32 innerCount = mInnerCount;
    if (innerCount == 0) {
        return;
    }
    if (mPositions == NULL) {
        return;
    }
    for (i = 0; i < innerCount + 1; i++) {
        PlaneVector *sourcePosition = &mPositions[innerCount - i];
        PlaneVector *targetPosition = &mPositions[innerCount + 1 - i];
        targetPosition->mX = sourcePosition->mX;
        targetPosition->mY = sourcePosition->mY;
    }
    Vector endPos = mEnds[mUnk_3f3].mPos;
    mPositions[0].mX = endPos.x;
    mPositions[0].mY = endPos.y;
}

void PathTileChain::WritePositionTiles() {
    s32 innerCount = mInnerCount;
    s32 i;
    if (innerCount == 0) {
        return;
    }
    if (mPositions == NULL) {
        return;
    }
    gTileMapView->WriteTileValueFromTable(mPositions[innerCount + 1].mX >> 12 & 0xffff,
                                          -mPositions[innerCount + 1].mY >> 12 & 0xffff, 0, 0);
    for (i = 0; i < innerCount + 1; i++) {
        gTileMapView->WriteTileValueFromTable(mPositions[i].mX >> 12 & 0xffff, -mPositions[i].mY >> 12 & 0xffff, 13, 0);
    }
}

void PathTileChain::ClearPositionTiles() {
    s32 innerCount = mInnerCount;
    s32 i;
    if (innerCount == 0) {
        return;
    }
    if (mPositions == NULL) {
        return;
    }
    for (i = 0; i < innerCount + 2; i++) {
        gTileMapView->WriteTileValueFromTable(mPositions[i].mX >> 12 & 0xffff, -mPositions[i].mY >> 12 & 0xffff, 0, 0);
    }
}

void PathTileChain::InitDirectionCodes() {
    Path *path = FindPathById((mCreationParam >> 4) & 0xf);
    u8 startIndex = (mCreationParam >> 16) & 0xff;
    PathPoint *points = gCourseTables[11].mPathPoints + path->mFirstPointIndex;
    s32 stepCount = 0;
    s32 pointIndex;
    s32 horizontalSteps;
    s32 verticalSteps;
    s32 writeIndex;
    s8 horizontalCode;
    s8 verticalCode;
    s32 verticalExtra;
    s32 stepIndex;
    s32 writeOffset;
    for (pointIndex = startIndex; pointIndex < path->mPointCount - 1; pointIndex++) {
        s32 fromX = points[pointIndex].mX >> 4;
        s32 toX = points[pointIndex + 1].mX >> 4;
        s32 fromY = points[pointIndex].mY >> 4;
        s32 toY = points[pointIndex + 1].mY >> 4;
        s32 xDistance = toX - fromX;
        if (xDistance < 0) {
            xDistance = -xDistance;
        }
        s32 yDistance = toY - fromY;
        if (yDistance < 0) {
            yDistance = -yDistance;
        }
        stepCount += xDistance + yDistance;
    }
    mDirectionCodeCount = stepCount;
    mDirectionCodes = (s8 *) AllocBufferFromCurrentHeap(stepCount + 2);
    writeIndex = 1;
    for (pointIndex = startIndex; pointIndex < path->mPointCount - 1; pointIndex++) {
        s32 xDifference = (points[pointIndex + 1].mX >> 4) - (points[pointIndex].mX >> 4);
        s32 yDifference = (points[pointIndex + 1].mY >> 4) - (points[pointIndex].mY >> 4);
        horizontalSteps = xDifference;
        if (horizontalSteps < 0) {
            horizontalSteps = -horizontalSteps;
        }
        verticalSteps = yDifference;
        if (verticalSteps < 0) {
            verticalSteps = -verticalSteps;
        }
        horizontalCode = 0;
        verticalCode = 0;
        if (xDifference > 0) {
            horizontalCode = 4;
        } else if (xDifference < 0) {
            horizontalCode = 3;
        }
        if (yDifference < 0) {
            verticalCode = 1;
        } else if (yDifference > 0) {
            verticalCode = 2;
        }
        writeOffset = 0;
        if (horizontalSteps <= verticalSteps) {
            for (stepIndex = 0; stepIndex < horizontalSteps; stepIndex++) {
                mDirectionCodes[writeIndex + writeOffset] = horizontalCode;
                mDirectionCodes[writeIndex + writeOffset + 1] = verticalCode;
                writeOffset += 2;
            }
            verticalExtra = verticalSteps - horizontalSteps;
            for (stepIndex = 0; stepIndex < verticalExtra; stepIndex++) {
                mDirectionCodes[writeIndex + writeOffset] = verticalCode;
                writeOffset++;
            }
        } else {
            for (stepIndex = 0; stepIndex < verticalSteps; stepIndex++) {
                mDirectionCodes[writeIndex + writeOffset] = horizontalCode;
                mDirectionCodes[writeIndex + writeOffset + 1] = verticalCode;
                writeOffset += 2;
            }
            s32 horizontalExtra = horizontalSteps - verticalSteps;
            for (stepIndex = 0; stepIndex < horizontalExtra; stepIndex++) {
                mDirectionCodes[writeIndex + writeOffset] = horizontalCode;
                writeOffset++;
            }
        }
        writeIndex += writeOffset;
    }
    mDirectionCodes[0] = 0;
    (mDirectionCodes + stepCount)[1] = 0;
}

BOOL PathTileChain::AdvanceNormalState() {
    mEnds[0].RefreshBoundsAtPos();
    mEnds[1].RefreshBoundsAtPos();
    AdvanceCurrentFunc(0);
    return TRUE;
}

s32 PathTileChain::DrawObject() {
    (this->*mDrawFunc)();
    return TRUE;
}

void PathTileChain::DrawEnds() {
    mEnds[0].DrawEnd();
    mEnds[1].DrawEnd();
}

void PathTileChain::DrawElementsWrapper() {
    DrawElements();
}

void PathTileChain::DrawElements() {
    PathTileChainElement *element = mElements;
    s32 i;
    for (i = 0; i < mInnerCount + 2; i++) {
        BOOL isPresent = element->mPresent == 1;
        if (isPresent) {
            element->DrawElement();
        }
        element++;
    }
}

void DrawAtTileCenter(PlaneVector &pos) {
    PlaneVector unitScale(0x1000, 0x1000);
    AddMainOamEntriesScrolled(gFileTableSlot9Tables5[14], pos.mX + 0x8000, pos.mY - 0x8000, 16, 0, 0, &unitScale, 0,
                              NULL, 0);
}

void PathTileChainEnd::DrawAtTileCenter() {
    PlaneVector unitScale(0x1000, 0x1000);
    AddMainOamEntriesScrolled(gFileTableSlot9Tables5[14], mPos.x + 0x8000, mPos.y - 0x8000, 16, 0, 0, &unitScale, 0,
                              NULL, 0);
}

void PathTileChain::NotifyEndRequested() {}

s32 PathTileChain::Release() {
    if (mClearTilesPending == 1) {
        ClearPositionTiles();
    }
    mEnds[0].RemoveFromListAtPos();
    mEnds[1].RemoveFromListAtPos();
    return TRUE;
}

void PathTileChain::ReactToStomp() {
    RequestEndAndAdjustEntry(1);
}

BOOL PathTileChain::IsOutsideView() {
    return FALSE;
}
