#include "ov000/collider.h"
#include "types.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "ov000/tile_contact.h"
#include "main/save_blocks.h"
#include "ov010/slot_player.h"
#include "main/common.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "ov011/common.h"
#include "itcm/tile_contact_itcm.h"
#include "main/view_bounds_checks.h"
#include "fixed_vector_math_3.h"

BOOL(*gOverlapFuncTable[3])
(Collider *, Collider *) = {TrySetPairOverlap, TrySetPairOverlapWrapped, TrySetPairOverlapWrapped};

Collider::Collider() {
    ClearListLinks();
    ResetContactsKeepPrevBits();
}

Collider::~Collider() {}

void Collider::ClearListLinks() {
    mNext = NULL;
    mPrev = NULL;
    mUnk_a9 = 0;
    mInList = 0;
}

void Collider::SetupCollider(WorldObject *owner, const ColliderParams *params, u8 depthFilter) {
    mOwner = owner;
    mParams.mOffsetX = params->mOffsetX;
    mParams.mOffsetY = params->mOffsetY;
    mParams.mHalfWidth = params->mHalfWidth;
    mParams.mHalfHeight = params->mHalfHeight;
    mParams.mCategory = params->mCategory;
    mParams.mSecondCategory = params->mSecondCategory;
    mParams.mCategoryMask = params->mCategoryMask;
    mParams.mSecondCategoryMask = params->mSecondCategoryMask;
    mParams.mFlags = params->mFlags;
    mParams.mContactCallback = params->mContactCallback;
    mDepthFilter = depthFilter;
    mSecondMismatchBits = 0;
    mDisabledBits = 0;
}

void Collider::SetRotatedOffset(s16 angle, s32 vectorX, s32 vectorY) {
    PlaneVector rotated = ComputeRotatedPair(vectorX, vectorY, angle);
    mParams.mOffsetX = rotated.mX;
    mParams.mOffsetY = rotated.mY;
}

void Collider::ResetContactsKeepPrevBits() {
    s32 i;
    mPrevContactCategoryBits = mContactCategoryBits;
    mContactCategoryBits = 0;
    mContactSecondCategoryBits = 0;
    mSecondMismatchBits = 0;
    mDisabledBits &= ~COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
    for (i = 0; i < 10; i++) {
        mHalfOverlapColumns[i] = 0;
        mHalfOverlapRows[i] = 0;
    }
}

void Collider::AddToColliderList() {
    if (mInList != 0) {
        return;
    }
    mNext = gColliderHead;
    gColliderHead = this;
    if (mNext == NULL) {
        mPrev = gColliderTail;
        gColliderTail = this;
    } else {
        mPrev = mNext->mPrev;
        mNext->mPrev = this;
    }
    mInList = 1;
}

void Collider::RemoveFromColliderList() {
    if (mInList == 0) {
        return;
    }
    if (mNext != NULL) {
        mNext->mPrev = mPrev;
    } else {
        gColliderTail = mPrev;
    }
    if (mPrev != NULL) {
        mPrev->mNext = mNext;
    } else {
        gColliderHead = mNext;
    }
    ClearListLinks();
}

u16 Collider::RecordListContacts(s32 unused) {
    Collider *other = gColliderHead;
    u8 currentCategoryIndex;
    u8 secondCategoryIndex;
    u16 categoryMask;
    u16 secondCategoryBit;
    u16 otherSecondMask;
    u16 otherCategoryMask;
    ColliderParams *otherParams;
    mPrevContactCategoryBits = mContactCategoryBits;
    if ((u8) (mDisabledBits & COLLIDER_DISABLED_ANY) == 0) {
        u16 categoryBit;
        currentCategoryIndex = mParams.mCategory;
        categoryBit = 1 << currentCategoryIndex;
        secondCategoryIndex = mParams.mSecondCategory;
        categoryMask = mParams.mCategoryMask;
        secondCategoryBit = 1 << secondCategoryIndex;
        u16 otherCategoryBit;
        for (; other != NULL; other = other->mNext) {
            u16 otherSecondMaskValue;
            if (other != this) {
                if ((u8) (mDisabledBits & COLLIDER_DISABLED_ANY) == 0) {
                    if ((u8) (other->mDisabledBits & COLLIDER_DISABLED_ANY) == 0) {
                        ColliderParams *otherParamsAlias = &other->mParams;
                        currentCategoryIndex = otherParamsAlias->mCategory;
                        otherCategoryBit = 1 << currentCategoryIndex;
                        otherCategoryMask = otherParamsAlias->mCategoryMask;
                        otherSecondMaskValue = *(volatile u16 *) &otherParamsAlias->mSecondCategoryMask;
                        otherSecondMaskValue = (u16) otherSecondMaskValue;
                        otherSecondMask = otherSecondMaskValue;
                        if ((categoryMask & otherCategoryBit) != 0) {
                            if ((otherCategoryMask & categoryBit) != 0) {
                                otherParams = &other->mParams;
                                if (mDepthFilter == COLLIDER_DEPTH_FILTER_ANY ||
                                    other->mDepthFilter == COLLIDER_DEPTH_FILTER_ANY ||
                                    mDepthFilter == other->mDepthFilter) {
                                    if (gOverlapFuncs[(u8) (mShapeKind + other->mShapeKind * 4)](this, other) !=
                                        0) {
                                        mContactCategoryBits |= otherCategoryBit;
                                        other->mContactCategoryBits |= categoryBit;
                                        if (secondCategoryIndex != 0) {
                                            if ((otherSecondMask & secondCategoryBit) != 0) {
                                                other->mContactSecondCategoryBits =
                                                    other->mContactSecondCategoryBits | secondCategoryBit;
                                            } else {
                                                mSecondMismatchBits |= COLLIDER_SECOND_MISMATCH_FIRST_BIT;
                                                other->mSecondMismatchBits |= COLLIDER_SECOND_MISMATCH_SECOND_BIT;
                                            }
                                        }
                                        if (mParams.mContactCallback != NULL) {
                                            mParams.mContactCallback(this, other);
                                        }
                                        if (otherParams->mContactCallback != NULL) {
                                            otherParams->mContactCallback(other, this);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return mContactCategoryBits;
}

u16 Collider::RecordContactsAtPosition(Vector *position, const ColliderParams *params, u8 depthFilter,
                                       s32 ignoredByCallee) {
    SetupCollider(gSceneDriver, params, depthFilter);
    WorldObject *sharedObject = gSceneDriver;
    sharedObject->mPos.x = position->x;
    sharedObject->mPos.y = position->y;
    sharedObject->mPos.z = position->z;
    return RecordListContacts(ignoredByCallee);
}

void InitColliderList(void) {
    gColliderHead = NULL;
    gColliderTail = NULL;
    InitOverlapFuncs(0);
}

BOOL IsCenterDistanceWithinSizes(Collider *first, Collider *second) {
    WorldObject *firstOwner = first->mOwner;
    WorldObject *secondOwner = second->mOwner;
    if (firstOwner == secondOwner) {
        return FALSE;
    }
    PlaneVector firstCenter;
    PlaneVector secondCenter;
    PlaneVector centerDelta;
    ColliderParams *firstParams = &first->mParams;
    ColliderParams *secondParams = &second->mParams;
    firstCenter.mX = firstParams->mOffsetX + firstOwner->mPos.x;
    firstCenter.mY = firstParams->mOffsetY + firstOwner->mPos.y;
    secondCenter.mX = secondParams->mOffsetX + secondOwner->mPos.x;
    secondCenter.mY = secondParams->mOffsetY + secondOwner->mPos.y;
    centerDelta.mX = secondCenter.mX - firstCenter.mX;
    centerDelta.mY = secondCenter.mY - firstCenter.mY;
    if (centerDelta.ComputeLength() <=
        (firstParams->mHalfWidth + firstParams->mHalfHeight + secondParams->mHalfWidth + secondParams->mHalfHeight) /
            2) {
        return TRUE;
    }
    return FALSE;
}

BOOL IsSpanWithinSpan(s32 firstStart, s32 firstEnd, s32 secondStart, s32 secondEnd) {
    if (firstStart < secondStart) {
        return FALSE;
    }
    return firstEnd <= secondEnd;
}

s32 ClassifyLineYAtX(s32 startX, s32 startY, s32 endX, s32 endY, s32 pointX, s32 pointY) {
    if (startX > pointX) {
        return 0;
    }
    if (endX < pointX) {
        return 0;
    }
    PlaneVector lineDelta;
    lineDelta.mX = endX - startX;
    lineDelta.mY = endY - startY;
    PlaneVector pointOffset;
    pointOffset.mX = pointX - startX;
    pointOffset.mY = FX_Div((((s64) pointOffset.mX * lineDelta.mY + 0x800) >> 12), lineDelta.mX);
    if (pointOffset.mY + startY < pointY) {
        return 1;
    }
    return 2;
}

BOOL DoesBoxOverlapXSlope(Collider *box, Collider *slope) {
    return DoesXSlopeOverlapBox(slope, box);
}

BOOL DoesXSlopeOverlapBox(Collider *slope, Collider *box) {
    WorldObject *slopeOwner = slope->mOwner;
    WorldObject *boxOwner = box->mOwner;
    if (slopeOwner == boxOwner) {
        return FALSE;
    }
    ColliderParams *slopeParams = &slope->mParams;
    ColliderParams *boxParams = &box->mParams;
    s32 slopeCenterX = slopeParams->mOffsetX + slopeOwner->mPos.x;
    s32 boxCenterX = boxParams->mOffsetX + boxOwner->mPos.x;
    s32 centerDistanceX = slopeCenterX - boxCenterX;
    if (centerDistanceX < 0) {
        centerDistanceX = -centerDistanceX;
    }
    if (centerDistanceX - (slopeParams->mHalfWidth + boxParams->mHalfWidth) >= 0) {
        return FALSE;
    }
    s32 slopeCenterY = slopeParams->mOffsetY + slopeOwner->mPos.y;
    s32 boxCenterY = boxParams->mOffsetY + boxOwner->mPos.y;
    s32 slopeLeft = slopeCenterX - slopeParams->mHalfWidth;
    s32 slopeRight = slopeCenterX + slopeParams->mHalfWidth;
    s32 firstEdgeStartY = slopeCenterY + slope->mFirstEdgeStartOffset;
    s32 secondEdgeStartY = slopeCenterY + slope->mSecondEdgeStartOffset;
    s32 firstEdgeEndY = slopeCenterY + slope->mFirstEdgeEndOffset;
    s32 secondEdgeEndY = slopeCenterY + slope->mSecondEdgeEndOffset;
    s32 boxLeft = boxCenterX - boxParams->mHalfWidth;
    s32 boxRight = boxCenterX + boxParams->mHalfWidth;
    s32 boxMaxY = boxCenterY + boxParams->mHalfHeight;
    s32 boxMinY = boxCenterY - boxParams->mHalfHeight;
    if (firstEdgeStartY <= boxMinY) {
        if (firstEdgeEndY <= boxMinY) {
            return FALSE;
        }
    }
    if (secondEdgeStartY >= boxMaxY) {
        if (secondEdgeEndY >= boxMaxY) {
            return FALSE;
        }
    }
    if (!IsSpanWithinSpan(slopeLeft, slopeRight, boxLeft, boxRight)) {
        if (ClassifyLineYAtX(slopeLeft, firstEdgeStartY, slopeRight, firstEdgeEndY, boxLeft, boxMinY) != 2) {
            if (ClassifyLineYAtX(slopeLeft, firstEdgeStartY, slopeRight, firstEdgeEndY, boxRight, boxMinY) != 2) {
                return FALSE;
            }
        }
        if (ClassifyLineYAtX(slopeLeft, secondEdgeStartY, slopeRight, secondEdgeEndY, boxLeft, boxMaxY) != 1) {
            if (ClassifyLineYAtX(slopeLeft, secondEdgeStartY, slopeRight, secondEdgeEndY, boxRight, boxMaxY) != 1) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

BOOL IsDescendingSpanWithinSpan(s32 firstStart, s32 firstEnd, s32 secondStart, s32 secondEnd) {
    if (firstStart > secondStart) {
        return FALSE;
    }
    return firstEnd >= secondEnd;
}

s32 ClassifyLineXAtY(s32 startX, s32 startY, s32 endX, s32 endY, s32 pointX, s32 pointY) {
    if (startY < pointY) {
        return 0;
    }
    if (endY > pointY) {
        return 0;
    }
    PlaneVector endToStartDelta;
    endToStartDelta.mX = startX - endX;
    endToStartDelta.mY = startY - endY;
    PlaneVector pointOffsetFromEnd;
    pointOffsetFromEnd.mY = pointY - endY;
    pointOffsetFromEnd.mX =
        FX_Div((((s64) pointOffsetFromEnd.mY * endToStartDelta.mX + 0x800) >> 12), endToStartDelta.mY);
    if (pointOffsetFromEnd.mX + endX < pointX) {
        return 1;
    }
    return 2;
}

BOOL DoesBoxOverlapYSlope(Collider *box, Collider *slope) {
    return DoesYSlopeOverlapBox(slope, box);
}

BOOL DoesYSlopeOverlapBox(Collider *slope, Collider *box) {
    WorldObject *slopeOwner = slope->mOwner;
    WorldObject *boxOwner = box->mOwner;
    if (slopeOwner == boxOwner) {
        return FALSE;
    }
    ColliderParams *slopeParams = &slope->mParams;
    ColliderParams *boxParams = &box->mParams;
    s32 slopeCenterY = slopeParams->mOffsetY + slopeOwner->mPos.y;
    s32 boxCenterY = boxParams->mOffsetY + boxOwner->mPos.y;
    s32 centerDistanceY = slopeCenterY - boxCenterY;
    if (centerDistanceY < 0) {
        centerDistanceY = -centerDistanceY;
    }
    if (centerDistanceY - (slopeParams->mHalfHeight + boxParams->mHalfHeight) >= 0) {
        return FALSE;
    }
    s32 slopeCenterX = slopeParams->mOffsetX + slopeOwner->mPos.x;
    s32 boxCenterX = boxParams->mOffsetX + boxOwner->mPos.x;
    s32 firstEdgeStartX = slopeCenterX + slope->mFirstEdgeStartOffset;
    s32 secondEdgeStartX = slopeCenterX + slope->mSecondEdgeStartOffset;
    s32 firstEdgeEndX = slopeCenterX + slope->mFirstEdgeEndOffset;
    s32 secondEdgeEndX = slopeCenterX + slope->mSecondEdgeEndOffset;
    s32 slopeMaxY = slopeCenterY + slopeParams->mHalfHeight;
    s32 slopeMinY = slopeCenterY - slopeParams->mHalfHeight;
    s32 boxLeft = boxCenterX - boxParams->mHalfWidth;
    s32 boxRight = boxCenterX + boxParams->mHalfWidth;
    s32 boxMaxY = boxCenterY + boxParams->mHalfHeight;
    s32 boxMinY = boxCenterY - boxParams->mHalfHeight;
    if (firstEdgeStartX >= boxRight) {
        if (firstEdgeEndX >= boxRight) {
            return FALSE;
        }
    }
    if (secondEdgeStartX <= boxLeft) {
        if (secondEdgeEndX <= boxLeft) {
            return FALSE;
        }
    }
    if (!IsDescendingSpanWithinSpan(slopeMaxY, slopeMinY, boxMaxY, boxMinY)) {
        if (ClassifyLineXAtY(firstEdgeStartX, slopeMaxY, firstEdgeEndX, slopeMinY, boxRight, boxMaxY) != 1) {
            if (ClassifyLineXAtY(firstEdgeStartX, slopeMaxY, firstEdgeEndX, slopeMinY, boxRight, boxMinY) != 1) {
                return FALSE;
            }
        }
        if (ClassifyLineXAtY(secondEdgeStartX, slopeMaxY, secondEdgeEndX, slopeMinY, boxLeft, boxMaxY) != 2) {
            if (ClassifyLineXAtY(secondEdgeStartX, slopeMaxY, secondEdgeEndX, slopeMinY, boxLeft, boxMinY) != 2) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

void InitOverlapFuncs(s32 wrapLevel) {
    gOverlapFuncs[0] = gOverlapFuncTable[wrapLevel];
    gOverlapFuncs[1] = IsCenterDistanceWithinSizes;
    gOverlapFuncs[2] = DoesXSlopeOverlapBox;
    gOverlapFuncs[3] = DoesYSlopeOverlapBox;
    gOverlapFuncs[4] = IsCenterDistanceWithinSizes;
    gOverlapFuncs[5] = IsCenterDistanceWithinSizes;
    gOverlapFuncs[6] = DoesXSlopeOverlapBox;
    gOverlapFuncs[7] = DoesYSlopeOverlapBox;
    gOverlapFuncs[8] = DoesBoxOverlapXSlope;
    gOverlapFuncs[9] = DoesBoxOverlapXSlope;
    gOverlapFuncs[10] = DoesBoxOverlapXSlope;
    gOverlapFuncs[11] = DoesBoxOverlapXSlope;
    gOverlapFuncs[12] = DoesBoxOverlapYSlope;
    gOverlapFuncs[13] = DoesBoxOverlapYSlope;
    gOverlapFuncs[14] = DoesBoxOverlapYSlope;
    gOverlapFuncs[15] = DoesBoxOverlapYSlope;
}

SlotPlayer *GetContactSlotPlayer(Collider *collider) {
    return GetObjectBySlot(collider->mContactSlot);
}

BOOL Collider::DoesContainCollider(Collider *other) {
    WorldObject *ownOwner = mOwner;
    WorldObject *otherOwner = other->mOwner;
    s32 *ownParamsInts = &mParams.mOffsetX;
    s32 *otherParamsInts = &other->mParams.mOffsetX;
    s32 ownCenterX = ownParamsInts[0] + ownOwner->mPos.x;
    s32 otherCenterX = otherParamsInts[0] + otherOwner->mPos.x;
    if (ownCenterX + ownParamsInts[2] < otherCenterX + otherParamsInts[2]) {
        return FALSE;
    }
    if (ownCenterX - ownParamsInts[2] > otherCenterX - otherParamsInts[2]) {
        return FALSE;
    }
    s32 ownCenterY = ownParamsInts[1] + ownOwner->mPos.y;
    s32 otherCenterY = otherParamsInts[1] + otherOwner->mPos.y;
    if (ownCenterY + ownParamsInts[3] < otherCenterY + otherParamsInts[3]) {
        return FALSE;
    }
    return ownCenterY - ownParamsInts[3] <= otherCenterY - otherParamsInts[3];
}

Collider *gColliderTail;
Collider *gColliderHead;
BOOL (*gOverlapFuncs[16])(Collider *, Collider *);
