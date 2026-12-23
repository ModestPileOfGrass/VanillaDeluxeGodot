#include "main/line_attachment.h"
#include "types.h"
#include "main/plane_vector.h"
#include "ov000/tile_contact.h"
#include "main/save_blocks.h"
#include "ov000/reactive_object.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "main/display_and_geometry_init.h"
#include "main/common.h"
#include "autoload_2/vector_arithmetic.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/view_bounds_checks.h"
#include "main/line_rider.h"
#include "fixed_vector_math_3.h"
#include "fixed_arctangent.h"
#include "ov000/world_object.h"

LineAttachment::LineAttachment() {
    mLine = NULL;
    mTileContact = NULL;
}

LineAttachment::~LineAttachment() {}

void LineAttachment::InitOwner(ColliderObject *owner, u8 layer) {
    mOwner = owner;
    mPosition = &owner->mPos;
    mLayer = layer;
    mAttachFlags = 0;
    mPositionOnly = 0;
}

void LineAttachment::SetupPosition(Vector *position, u8 layer) {
    mOwner = gSceneDriver;
    mPosition = position;
    mLayer = layer;
    mAttachFlags = 0;
    mPositionOnly = 1;
}

void LineAttachment::SetLine(PointLine *line) {
    mLine = line;
    mFoundLine = line;
}

PointLine *LineAttachment::GetLineOrFoundLine() {
    PointLine *line;

    line = mLine;
    if (line == NULL) {
        line = mFoundLine;
    }
    return line;
}

BOOL LineAttachment::TryFindLine(s32 topResult, s32 lineFlags, s32 extendEnds) {
    BOOL isAccepted;
    u8 groupBits;
    PointLine *line;
    groupBits = gExecuteBlockedMask & 0x24;
    gMaxLineAttachY = 0x80000000;
    gLineAttachmentPointLine = mLine;
    mLine = NULL;
    line = gListTail;
    mFoundLine = NULL;
    for (; line != NULL; line = line->mPrev) {
        if ((this->*gHandler)(line, topResult, lineFlags, extendEnds) != 0) {
            isAccepted = FALSE;
            if (groupBits == 0) {
                isAccepted = TRUE;
            } else if (line->mOwner != NULL && (groupBits & line->mOwner->mGroupMask) == 0) {
                isAccepted = TRUE;
            }
            if (isAccepted != 0) {
                mFoundLine = line;
            }
        }
    }
    return mFoundLine != NULL;
}

BOOL LineAttachment::TryKeepFoundLine(s32 topResult, s32 lineFlags, s32 extendEnds) {
    if (mFoundLine != NULL) {
        gLineAttachmentPointLine = mFoundLine;
        if (mFoundLine->mLinked != 0) {
            if ((this->*gHandler)(mFoundLine, topResult, lineFlags, extendEnds) != 0) {
                return TRUE;
            }
        }
        mFoundLine = NULL;
    }
    return FALSE;
}

void LineAttachment::ClearFoundLine() {
    mFoundLine = NULL;
}

BOOL LineAttachment::TryAttachToFoundLine() {
    BOOL canAttach;
    LineAttachment *attachment;
    PointLine *foundLine;

    foundLine = mFoundLine;
    if (foundLine != NULL) {
        canAttach = TRUE;
        attachment = foundLine->mFirstRider;
        while (attachment != NULL) {
            if (attachment == this) {
                canAttach = FALSE;
                break;
            }
            attachment = attachment->mNextObject;
        }
        if (canAttach != 0) {
            mLine = foundLine;
            mNextObject = mLine->mFirstRider;
            mLine->mFirstRider = this;
            return TRUE;
        }
    }
    return FALSE;
}

void SetHandler(s32 handlerIndex) {
    gHandler = gHandlers[handlerIndex];
}

void LineAttachment::RefreshAngle(s16 angle, u32 lineBits) {
    if (lineBits & 0x10) {
        mAngle = 0;
    } else {
        mAngle = angle;
    }
}

BOOL LineAttachment::TrySnapToLineByKind(PointLine *line, BOOL topResult, BOOL lineFlags, BOOL extendEnds) {
    u8 groupBits = gExecuteBlockedMask & 0x24;
    s32 tableColumn = 0;
    if (groupBits != 0) {
        tableColumn = 1;
    }
    u8 lineKind = line->mLineKind;
    s32 snapped =
        (this->*gLineSnapHandlers.mSnapHandlers[lineKind][tableColumn])(line, topResult, lineFlags, 0, extendEnds);
    if (snapped != 0) {
        mLineKind = lineKind;
        if (mTileContact != NULL) {
            if (line->mTileType != 0) {
                TrySetBestTileType(mTileContact, line->mTileType);
            } else {
                s16 absAngle = mAngle;
                if (absAngle < 0) {
                    absAngle = -absAngle;
                }
                if (absAngle >= 0x3000) {
                    TrySetBestTileType(mTileContact, 7);
                }
            }
        }
    }
    return snapped;
}

BOOL LineAttachment::TrySnapToLineByKindWithWrap(PointLine *line, BOOL topResult, BOOL lineFlags, BOOL extendEnds) {
    s16 absAngle;
    s32 wrapMask;
    s32 snapped;
    s32 tableColumn;
    u8 lineKind;
    u8 groupBits;
    LineAttachmentSnapHandlerFn *handlerEntry;

    groupBits = gExecuteBlockedMask & 0x24;
    tableColumn = 0;
    if (groupBits != 0) {
        tableColumn = 1;
    }
    lineKind = line->mLineKind;
    handlerEntry = &gLineSnapHandlers.mSnapHandlers[lineKind][tableColumn];
    snapped = (this->*handlerEntry[0])(line, topResult, lineFlags, 0, extendEnds);
    if (snapped == 0) {
        wrapMask = gWrapMask;
        snapped = (this->*handlerEntry[0])(line, topResult, lineFlags, 1 + wrapMask, extendEnds);
    }
    if (snapped == 0) {
        wrapMask = gWrapMask;
        snapped = (this->*handlerEntry[0])(line, topResult, lineFlags, -(wrapMask + 1), extendEnds);
    }
    if (snapped != 0) {
        mLineKind = lineKind;
        if (mTileContact != NULL) {
            if (line->mTileType != 0) {
                TrySetBestTileType(mTileContact, line->mTileType);
            } else {
                absAngle = mAngle;
                if (absAngle < 0) {
                    absAngle = -absAngle;
                }
                if (absAngle >= 0x3000) {
                    TrySetBestTileType(mTileContact, 7);
                }
            }
        }
    }
    return snapped;
}

BOOL LineAttachment::TrySnapToSlopedLine(PointLine *line, BOOL topResult, u32 lineFlags, BOOL wrapOffset,
                                         BOOL extendEnds) {
    Vector *position;
    u16 lineBits;
    s32 depthLimit;
    s32 leftEnd;
    s32 rightEnd;
    s32 lineHeight;
    s32 endShiftVertical;
    s32 endShiftHorizontal;
    s32 sineIndex;
    s32 rise;
    s32 distanceFromLeft;
    s32 accepted;
    BOOL isOwnerGroupOne;
    u32 snappedHeight;
    position = mPosition;
    PlaneVector offsetFromLeft;
    lineBits = line->mLineFlags;
    if (lineBits & POINT_LINE_FLAG_SLOT_PLAYER_GROUP_ONLY) {
        isOwnerGroupOne = mOwner->mGroup == 1;
        if (isOwnerGroupOne == FALSE) {
            return FALSE;
        }
    }
    Vector wrappedPosition = *position;
    wrappedPosition.x &= gWrapMask;
    leftEnd = wrapOffset + line->mStartPoint.mX;
    rightEnd = wrapOffset + line->mEndPoint.mX;
    depthLimit = 0x8000;
    if (lineBits & POINT_LINE_FLAG_DEEP_SNAP) {
        depthLimit = 0x10000;
    }
    lineHeight = line->mStartPoint.mY;
    if (extendEnds != 0) {
        sineIndex = (u16) line->mAngle >> 4;
        endShiftHorizontal = FX_SinCosTable_[sineIndex * 2 + 1];
        endShiftVertical = FX_SinCosTable_[sineIndex * 2];
        endShiftHorizontal = ((s64) endShiftHorizontal * 0x8000 + 0x800 >> 12);
        endShiftVertical = ((s64) endShiftVertical * 0x8000 + 0x800 >> 12);
        if (!(lineBits & POINT_LINE_FLAG_NO_START_EXTENSION)) {
            leftEnd -= endShiftHorizontal;
            lineHeight -= endShiftVertical;
        } else {
            extendEnds = 0;
        }
        if (!(lineBits & POINT_LINE_FLAG_NO_END_EXTENSION)) {
            rightEnd += endShiftHorizontal;
        }
    }
    if ((mLayer == line->mLayer || mLayer == LINE_ATTACHMENT_LAYER_ANY || line->mLayer == POINT_LINE_LAYER_ANY) &&
        mOwner != line->mOwner && wrappedPosition.x >= leftEnd && wrappedPosition.x < rightEnd) {
        distanceFromLeft = wrappedPosition.x - leftEnd;
        offsetFromLeft.mX = distanceFromLeft;
        rise = FX_Div(((s64) distanceFromLeft * line->mPointDifference.mY + 0x800 >> 12), line->mPointDifference.mX);
        offsetFromLeft.mY = rise;
        snappedHeight = rise + lineHeight;
        lineHeight = snappedHeight;
        accepted = 0;
        if (gLineAttachmentPointLine == line) {
            lineBits &= ~2;
        }
        if (lineBits & 1) {
            if (wrappedPosition.y <= lineHeight + 0x1000) {
                if (topResult == 0 || wrappedPosition.y < lineHeight) {
                    accepted = 1;
                }
            }
        } else if (lineBits & 2 && mPositionOnly == 0) {
            if (wrappedPosition.y <= lineHeight) {
                if (mOwner->mPrevPos.y >= line->mUnk_38.mY) {
                    accepted = 1;
                }
            }
        } else {
            if (lineBits & 8) {
                lineFlags &= ~1;
            } else if (lineBits & POINT_LINE_FLAG_COMPARE_Y_MOVEMENT) {
                if (line->mPointYMovement > mOwner->mVelocity.y) {
                    lineFlags &= ~1;
                }
            }
            if (!(lineFlags & 1)) {
                if (wrappedPosition.y <= lineHeight + 0x1000 && wrappedPosition.y >= lineHeight - depthLimit) {
                    if (topResult == 0 || wrappedPosition.y < lineHeight) {
                        accepted = 1;
                    }
                }
            }
        }
        if (accepted != 0) {
            mAngle = line->mAngle;
            mLineDistance = offsetFromLeft.ComputeLength();
            if (extendEnds != 0) {
                mLineDistance -= 0x8000;
            }
            position->y = lineHeight;
            return TRUE;
        }
    }
    return FALSE;
}

BOOL LineAttachment::TrySnapToRotatedLine(PointLine *line, BOOL topResult, u32 lineFlags, BOOL wrapOffset,
                                          BOOL extendEnds) {
    Vector *position;
    u16 lineBits;
    s16 lineAngle;
    s32 accepted;
    s32 depthLimit;
    s32 leftEnd;
    s32 rightEnd;
    s32 leftHeight;
    s32 endShiftVertical;
    s32 endShiftHorizontal;
    s32 sineIndex;
    s32 negatedAngle;
    BOOL isOwnerGroupOne;
    position = mPosition;
    lineBits = line->mLineFlags;
    if (lineBits & POINT_LINE_FLAG_SLOT_PLAYER_GROUP_ONLY) {
        isOwnerGroupOne = mOwner->mGroup == 1;
        if (isOwnerGroupOne == FALSE) {
            return FALSE;
        }
    }
    Vector wrappedPosition = *position;
    wrappedPosition.x &= gWrapMask;
    leftEnd = wrapOffset + line->mStartPoint.mX;
    rightEnd = wrapOffset + line->mEndPoint.mX;
    depthLimit = 0x8000;
    leftHeight = line->mStartPoint.mY;
    if (lineBits & POINT_LINE_FLAG_DEEP_SNAP) {
        depthLimit = 0x10000;
    }
    lineAngle = line->mAngle;
    if (extendEnds != 0) {
        sineIndex = (u16) lineAngle >> 4;
        endShiftHorizontal = FX_SinCosTable_[sineIndex * 2 + 1];
        endShiftVertical = FX_SinCosTable_[sineIndex * 2];
        endShiftHorizontal = ((s64) endShiftHorizontal * 0x8000 + 0x800 >> 12);
        endShiftVertical = ((s64) endShiftVertical * 0x8000 + 0x800 >> 12);
        if (!(lineBits & POINT_LINE_FLAG_NO_START_EXTENSION)) {
            leftEnd -= endShiftHorizontal;
            leftHeight -= endShiftVertical;
        } else {
            extendEnds = 0;
        }
        if (!(lineBits & POINT_LINE_FLAG_NO_END_EXTENSION)) {
            rightEnd += endShiftHorizontal;
        }
    }
    negatedAngle = -lineAngle;
    PlaneVector rotatedSpan = ComputeRotatedPair(rightEnd - leftEnd, line->mEndPoint.mY - leftHeight, negatedAngle);
    PlaneVector rotatedPosition =
        ComputeRotatedPair(wrappedPosition.x - leftEnd, wrappedPosition.y - leftHeight, negatedAngle);
    if ((mLayer == line->mLayer || mLayer == LINE_ATTACHMENT_LAYER_ANY || line->mLayer == POINT_LINE_LAYER_ANY) &&
        mOwner != line->mOwner && rotatedPosition.mX >= 0 && rotatedPosition.mX < rotatedSpan.mX) {
        accepted = 0;
        if (gLineAttachmentPointLine == line) {
            lineBits &= ~2;
        }
        if (lineBits & 1) {
            if (rotatedPosition.mY <= 0x1000) {
                if (topResult == 0 || rotatedPosition.mY < 0) {
                    accepted = 1;
                }
            }
        } else if (lineBits & 2 && mPositionOnly == 0) {
            if (rotatedPosition.mY <= 0) {
                if (mOwner->mPrevPos.y >= line->mUnk_38.mY) {
                    accepted = 1;
                }
            }
        } else {
            if (lineBits & 8) {
                lineFlags &= ~1;
            } else if (lineBits & POINT_LINE_FLAG_COMPARE_Y_MOVEMENT) {
                if (line->mPointYMovement > mOwner->mVelocity.y) {
                    lineFlags &= ~1;
                }
            }
            if (lineFlags & 1) {
                PlaneVector rotatedPrevPosition =
                    ComputeRotatedPair(mOwner->mPrevPos.x - leftEnd, mOwner->mPrevPos.y - leftHeight, negatedAngle);
                if (rotatedPrevPosition.mY > -0x1000) {
                    lineFlags &= ~1;
                }
            }
            if (!(lineFlags & 1)) {
                if (rotatedPosition.mY <= 0x1000 && rotatedPosition.mY >= -depthLimit) {
                    if (topResult == 0 || rotatedPosition.mY < 0) {
                        accepted = 1;
                    }
                }
            }
        }
        if (accepted != 0) {
            mAngle = line->mAngle;
            mLineDistance = rotatedPosition.mX;
            if (extendEnds != 0) {
                mLineDistance -= 0x8000;
            }
            sineIndex = (u16) lineAngle >> 4;
            position->x = leftEnd + (s32) ((s64) mLineDistance * FX_SinCosTable_[sineIndex * 2 + 1] + 0x800 >> 12);
            position->y = leftHeight + (s32) ((s64) mLineDistance * FX_SinCosTable_[sineIndex * 2] + 0x800 >> 12);
            return TRUE;
        }
    }
    return FALSE;
}

s32 gMaxLineAttachY;
PointLine *gLineAttachmentPointLine;
PointLine *gListTail;
PointLine *gListHead;

LineAttachmentSnapFn gHandlers[3] = {&LineAttachment::TrySnapToLineByKind, &LineAttachment::TrySnapToLineByKindWithWrap,
                                     &LineAttachment::TrySnapToLineByKindWithWrap};

LineSnapHandlers gLineSnapHandlers = {
    {
        {&LineAttachment::TrySnapToSlopedLine, &LineAttachment::TrySnapToSlopedLine},
        {&LineAttachment::TrySnapToRotatedLine, &LineAttachment::TrySnapToSlopedLine},
        {&LineAttachment::TrySnapToSlopedLine, &LineAttachment::TrySnapToSlopedLine},
        {&LineAttachment::TrySnapToRotatedLine, &LineAttachment::TrySnapToSlopedLine},
    },
    {&LineAttachment::TrySnapToThreePartLine, &LineAttachment::TrySnapToThreePartLine},
    {&LineAttachment::TrySnapToCircleUpperHalf, &LineAttachment::TrySnapToCircleUpperHalf,
     &LineAttachment::TrySnapToCircleLowerHalf, &LineAttachment::TrySnapToCircleLowerHalf},
    {&LineAttachment::TrySnapToFlatLineWithBounds},
};

LineAttachmentSnapFn gHandler;

BOOL LineAttachment::TrySnapToThreePartLine(ThreePartLine *line, s32 topResult, s32 lineFlags, s32 wrapOffset) {
    if (lineFlags & 2) {
        return FALSE;
    }
    Vector *position = mPosition;
    PlaneVector offsetFromPart;
    PlaneVector partSpan;
    Vector wrappedPosition = *position;
    s32 lineHeight;

    wrappedPosition.x &= gWrapMask;
    if (mLayer == line->mLayer || mLayer == LINE_ATTACHMENT_LAYER_ANY || line->mLayer == POINT_LINE_LAYER_ANY) {
        if ((lineFlags & 1) == 0 && mOwner != line->mOwner && wrappedPosition.x > line->mStartPoint.mX &&
            wrappedPosition.x < line->mEndPoint.mX) {
            if (wrappedPosition.x < line->mFirstInnerPoint.mX) {
                offsetFromPart.mX = wrappedPosition.x - line->mStartPoint.mX;
                partSpan.mX = line->mFirstInnerPoint.mX - line->mStartPoint.mX;
                partSpan.mY = line->mFirstInnerPoint.mY - line->mStartPoint.mY;
                offsetFromPart.mY = FX_Div((((s64) offsetFromPart.mX * partSpan.mY + 0x800) >> 12), partSpan.mX);
                lineHeight = offsetFromPart.mY + line->mStartPoint.mY;
            } else if (wrappedPosition.x < line->mSecondInnerPoint.mX) {
                offsetFromPart.mX = wrappedPosition.x - line->mFirstInnerPoint.mX;
                partSpan.mX = line->mSecondInnerPoint.mX - line->mFirstInnerPoint.mX;
                partSpan.mY = line->mSecondInnerPoint.mY - line->mFirstInnerPoint.mY;
                offsetFromPart.mY = FX_Div((((s64) offsetFromPart.mX * partSpan.mY + 0x800) >> 12), partSpan.mX);
                lineHeight = offsetFromPart.mY + line->mFirstInnerPoint.mY;
            } else {
                offsetFromPart.mX = wrappedPosition.x - line->mSecondInnerPoint.mX;
                partSpan.mX = line->mEndPoint.mX - line->mSecondInnerPoint.mX;
                partSpan.mY = line->mEndPoint.mY - line->mSecondInnerPoint.mY;
                offsetFromPart.mY = FX_Div((((s64) offsetFromPart.mX * partSpan.mY + 0x800) >> 12), partSpan.mX);
                lineHeight = offsetFromPart.mY + line->mSecondInnerPoint.mY;
            }
            if (wrappedPosition.y <= lineHeight + 0x1000 && wrappedPosition.y >= lineHeight - 0x8000 &&
                (topResult == 0 || wrappedPosition.y < lineHeight)) {
                position->y = lineHeight;
                mAngle = line->mAngle;
                mLineDistance = wrappedPosition.x - line->mStartPoint.mX;
                if (mLineDistance < 0x8000) {
                    mLineDistance = 0x8000;
                    position->x = line->mStartPoint.mX + 0x8000;
                } else if (mLineDistance > line->mEndPoint.mX - line->mStartPoint.mX - 0x8000) {
                    mLineDistance = line->mEndPoint.mX - line->mStartPoint.mX - 0x8000;
                    position->x = line->mEndPoint.mX - 0x8000;
                }
                return TRUE;
            }
        }
    }
    return FALSE;
}

static inline BOOL IsSlotPlayerGroup(u8 group) {
    return group == 1;
}

BOOL LineAttachment::TrySnapToCircleUpperHalf(CircleLine *line, s32 topResult, s32 lineFlags, s32 wrapOffset) {
    Vector *position = mPosition;
    u16 lineBits = line->mLineFlags;
    s32 distanceFromCenter;
    s32 radius;
    s32 heightOffset;
    s32 angleFromCenter;
    s32 sineIndex;
    s32 circleOffsetHorizontal;
    s32 circleOffsetVertical;

    if (lineBits & POINT_LINE_FLAG_SLOT_PLAYER_GROUP_ONLY) {
        if (!IsSlotPlayerGroup(mOwner->mGroup)) {
            return FALSE;
        }
    }
    Vector wrappedPosition = *position;
    wrappedPosition.x &= gWrapMask;
    if (mLayer == line->mLayer || mLayer == LINE_ATTACHMENT_LAYER_ANY || line->mLayer == POINT_LINE_LAYER_ANY) {
        if (mOwner != line->mOwner) {
            PlaneVector offsetFromCenter;
            offsetFromCenter.mX = position->x;
            offsetFromCenter.mY = position->y;
            s32 *center = &line->mCenter.mX;
            offsetFromCenter.mX -= center[0];
            offsetFromCenter.mY -= center[1];
            distanceFromCenter = offsetFromCenter.ComputeLength();
            radius = line->mRadius;
            if (lineBits & 1) {
                if (distanceFromCenter <= radius && offsetFromCenter.mY >= 0) {
                    s64 squaredHeight = (s64) radius * radius;
                    squaredHeight -= (s64) offsetFromCenter.mX * offsetFromCenter.mX;
                    heightOffset = ComputeSquareRoot(squaredHeight);
                    if (position->y <= heightOffset + line->mCenter.mY &&
                        gMaxLineAttachY < heightOffset + line->mCenter.mY) {
                        mCenterOffset.mX = offsetFromCenter.mX;
                        mCenterOffset.mY = heightOffset;
                        position->y = heightOffset + line->mCenter.mY;
                        gMaxLineAttachY = position->y;
                        RefreshAngle((ComputeAngleFromComponents(heightOffset, offsetFromCenter.mX) - 0x4000),
                                     lineBits);
                        return TRUE;
                    }
                }
            } else if (distanceFromCenter <= radius + 0x1000 && distanceFromCenter > radius - 0x8000) {
                angleFromCenter = ComputeAngleFromComponents(offsetFromCenter.mY, offsetFromCenter.mX);
                if (angleFromCenter >= 0 &&
                    (u16) (angleFromCenter - (line->mAngle - line->mStartAngleOffset)) < line->mAngleSpan) {
                    if (gLineAttachmentPointLine == line) {
                        s64 squaredHeight = (s64) radius * radius;
                        squaredHeight -= (s64) offsetFromCenter.mX * offsetFromCenter.mX;
                        heightOffset = ComputeSquareRoot(squaredHeight);
                        if (gMaxLineAttachY >= heightOffset + line->mCenter.mY) {
                            return FALSE;
                        }
                        mCenterOffset.mX = offsetFromCenter.mX;
                        mCenterOffset.mY = heightOffset;
                        position->y = heightOffset + line->mCenter.mY;
                        gMaxLineAttachY = position->y;
                        RefreshAngle((ComputeAngleFromComponents(heightOffset, offsetFromCenter.mX) - 0x4000),
                                     lineBits);
                    } else {
                        sineIndex = ((u16) angleFromCenter >> 4) << 1;
                        circleOffsetHorizontal = (((s64) radius * FX_SinCosTable_[sineIndex + 1] + 0x800) >> 12);
                        circleOffsetVertical = (((s64) radius * FX_SinCosTable_[sineIndex] + 0x800) >> 12);
                        if (gMaxLineAttachY >= circleOffsetVertical + line->mCenter.mY) {
                            return FALSE;
                        }
                        mCenterOffset.mX = circleOffsetHorizontal;
                        mCenterOffset.mY = circleOffsetVertical;
                        position->x = circleOffsetHorizontal + line->mCenter.mX;
                        position->y = circleOffsetVertical + line->mCenter.mY;
                        gMaxLineAttachY = position->y;
                        RefreshAngle((angleFromCenter - 0x4000), lineBits);
                    }
                    return TRUE;
                }
            }
        }
    }
    return FALSE;
}

BOOL LineAttachment::TrySnapToCircleLowerHalf(CircleLine *line, s32 topResult, s32 lineFlags, s32 wrapOffset) {
    Vector *position = mPosition;
    u16 lineBits = line->mLineFlags;
    s32 distanceFromCenter;
    s32 radius;
    s32 heightOffset;
    s32 angleFromCenter;
    s32 sineIndex;
    s32 circleOffsetHorizontal;
    s32 circleOffsetVertical;

    if (lineBits & POINT_LINE_FLAG_SLOT_PLAYER_GROUP_ONLY) {
        if (!IsSlotPlayerGroup(mOwner->mGroup)) {
            return FALSE;
        }
    }
    Vector wrappedPosition = *position;
    wrappedPosition.x &= gWrapMask;
    if (mLayer == line->mLayer || mLayer == LINE_ATTACHMENT_LAYER_ANY || line->mLayer == POINT_LINE_LAYER_ANY) {
        if (mOwner != line->mOwner) {
            PlaneVector offsetFromCenter;
            offsetFromCenter.mX = position->x;
            offsetFromCenter.mY = position->y;
            s32 *center = &line->mCenter.mX;
            offsetFromCenter.mX -= center[0];
            offsetFromCenter.mY -= center[1];
            distanceFromCenter = offsetFromCenter.ComputeLength();
            radius = line->mRadius;
            if (lineBits & 1) {
                if (distanceFromCenter >= radius) {
                    s64 squaredHeight = (s64) radius * radius;
                    squaredHeight -= (s64) offsetFromCenter.mX * offsetFromCenter.mX;
                    heightOffset = -ComputeSquareRoot(squaredHeight);
                    if (position->y <= heightOffset + line->mCenter.mY &&
                        gMaxLineAttachY < heightOffset + line->mCenter.mY) {
                        mCenterOffset.mX = offsetFromCenter.mX;
                        mCenterOffset.mY = heightOffset;
                        position->y = heightOffset + line->mCenter.mY;
                        gMaxLineAttachY = position->y;
                        RefreshAngle((ComputeAngleFromComponents(heightOffset, offsetFromCenter.mX) + 0x4000),
                                     lineBits);
                    }
                }
            } else if (distanceFromCenter >= radius - 0x1000 && distanceFromCenter < radius + 0x8000) {
                angleFromCenter = ComputeAngleFromComponents(offsetFromCenter.mY, offsetFromCenter.mX);
                if (angleFromCenter < 0 &&
                    (u16) (angleFromCenter - (line->mAngle - line->mStartAngleOffset)) < line->mAngleSpan) {
                    if (gLineAttachmentPointLine != line || angleFromCenter > -0x1000 || angleFromCenter < -0x7000) {
                        sineIndex = ((u16) angleFromCenter >> 4) << 1;
                        circleOffsetHorizontal = (((s64) radius * FX_SinCosTable_[sineIndex + 1] + 0x800) >> 12);
                        circleOffsetVertical = (((s64) radius * FX_SinCosTable_[sineIndex] + 0x800) >> 12);
                        if (gMaxLineAttachY >= circleOffsetVertical + line->mCenter.mY) {
                            return FALSE;
                        }
                        mCenterOffset.mX = circleOffsetHorizontal;
                        mCenterOffset.mY = circleOffsetVertical;
                        position->x = circleOffsetHorizontal + line->mCenter.mX;
                        position->y = circleOffsetVertical + line->mCenter.mY;
                        gMaxLineAttachY = position->y;
                        RefreshAngle((angleFromCenter + 0x4000), lineBits);
                    } else {
                        s64 squaredHeight = (s64) radius * radius;
                        squaredHeight -= (s64) offsetFromCenter.mX * offsetFromCenter.mX;
                        heightOffset = -ComputeSquareRoot(squaredHeight);
                        if (gMaxLineAttachY >= heightOffset + line->mCenter.mY) {
                            return FALSE;
                        }
                        mCenterOffset.mX = offsetFromCenter.mX;
                        mCenterOffset.mY = heightOffset;
                        position->y = heightOffset + line->mCenter.mY;
                        gMaxLineAttachY = position->y;
                        RefreshAngle((ComputeAngleFromComponents(heightOffset, offsetFromCenter.mX) + 0x4000),
                                     lineBits);
                    }
                    return TRUE;
                }
            }
        }
    }
    return FALSE;
}

BOOL LineAttachment::TrySnapToFlatLineWithBounds(PointLine *line, s32 topResult, s32 lineFlags, s32 wrapOffset) {
    Vector bounds;
    Vector *position;
    s32 lineHeight;
    s32 leftEnd;
    s32 rightEnd;

    if (mTileContact == NULL) {
        return FALSE;
    }
    if (TryGetTopBounds(mTileContact, &bounds) == 0) {
        return FALSE;
    }
    position = mPosition;
    Vector wrappedPosition(*position);
    wrappedPosition.x &= gWrapMask;
    leftEnd = wrapOffset + line->mStartPoint.mX;
    rightEnd = wrapOffset + line->mEndPoint.mX;
    if (mLayer == line->mLayer || mLayer == LINE_ATTACHMENT_LAYER_ANY || line->mLayer == POINT_LINE_LAYER_ANY) {
        if (mOwner != line->mOwner && wrappedPosition.x + bounds.y > leftEnd &&
            wrappedPosition.x + bounds.x < rightEnd) {
            lineHeight = line->mStartPoint.mY - bounds.z;
            if (wrappedPosition.y <= lineHeight + 0x1000 && wrappedPosition.y >= lineHeight - 0x8000 &&
                (topResult == 0 || wrappedPosition.y < lineHeight)) {
                position->y = lineHeight;
                mAngle = 0;
                mLineDistance = wrappedPosition.x - leftEnd;
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL LineAttachment::IsWithinDistanceOfLineEnd(s32 maxDistance, s32 fromStart) {
    s32 distance;
    s32 blockingBit;

    if (mLine != NULL) {
        if (fromStart != 0) {
            distance = mLineDistance;
            blockingBit = POINT_LINE_FLAG_START_BLOCKED;
        } else {
            distance = mLine->mLength - mLineDistance;
            blockingBit = POINT_LINE_FLAG_END_BLOCKED;
        }
        if ((u16) (mLine->mLineFlags & blockingBit) == 0 && distance <= maxDistance) {
            return TRUE;
        }
    }
    return FALSE;
}

u16 LineAttachment::GetLineBits(u16 mask) {
    if (mLine != NULL) {
        return mLine->mLineFlags & mask;
    }
    return 0;
}

PointLine::PointLine() {
    ClearLinks();
    mLineFlags = 0;
}

PointLine::~PointLine() {
    RemoveFromList();
}

void PointLine::ClearLinks() {
    mPrev = NULL;
    mNext = NULL;
    mFirstRider = NULL;
    mCarryByMovement = 0;
    mLinked = 0;
}

void PointLine::AddToList() {
    if (mLinked != 0) {
        return;
    }
    mPrev = gListTail;
    gListTail = this;
    if (mPrev == NULL) {
        mNext = gListHead;
        gListHead = this;
    } else {
        mNext = mPrev->mNext;
        mPrev->mNext = this;
    }
    mLinked = 1;
}

void PointLine::RemoveFromList() {
    if (mLinked == 0) {
        return;
    }
    if (mPrev != NULL) {
        mPrev->mNext = mNext;
    } else {
        gListHead = mNext;
    }
    if (mNext != NULL) {
        mNext->mPrev = mPrev;
    } else {
        gListTail = mPrev;
    }
    ClearLinks();
}

void PointLine::RefreshPointsFromOwner() {}

void PointLine::CarryRidersAlongLine() {
    s32 sineIndex;
    s32 sineValue;
    s32 cosineValue;
    LineAttachment *attachment;
    Vector *position;

    sineIndex = ((u16) mAngle >> 4) * 2;
    attachment = mFirstRider;
    sineValue = FX_SinCosTable_[sineIndex];
    cosineValue = FX_SinCosTable_[sineIndex + 1];
    Vector movement(mStartPoint.mX - mUnk_38.mX, mStartPoint.mY - mUnk_38.mY, 0);
    if (attachment == NULL) {
        return;
    }
    do {
        if (!(u8) (attachment->mAttachFlags & LINE_ATTACHMENT_FLAG_NOT_CARRIED)) {
            position = attachment->mPosition;
            if (mCarryByMovement == 1) {
                if (!(u8) (attachment->mAttachFlags & LINE_ATTACHMENT_FLAG_X_NOT_CARRIED)) {
                    position->x += movement.x;
                }
                if (!(mLineFlags & POINT_LINE_FLAG_Y_NOT_CARRIED)) {
                    position->y += movement.y;
                }
            } else {
                s32 x;
                s32 y;

                x = (((s64) attachment->mLineDistance * cosineValue + 0x800) >> 12);
                y = (((s64) attachment->mLineDistance * sineValue + 0x800) >> 12);
                if (!(u8) (attachment->mAttachFlags & LINE_ATTACHMENT_FLAG_X_NOT_CARRIED)) {
                    s32 targetX = mStartPoint.mX + x;
                    position->x = (position->x & ~gWrapMask) + (targetX & gWrapMask);
                }
                if (!(mLineFlags & POINT_LINE_FLAG_Y_NOT_CARRIED)) {
                    position->y = mStartPoint.mY + y;
                }
            }
        }
        attachment = attachment->mNextObject;
    } while (attachment != NULL);
}

void PointLine::func_v4() {}

AngleLine::AngleLine() {
    mLineKind = 0;
}

void AngleLine::SetupFromArgs(WorldObject *owner, s32 offsetHorizontal, s32 offsetVertical, s32 sideOffset,
                              s32 endDistance, s32 startDistance, s16 angle, u8 layer, const Vector *scale) {
    mOwner = owner;
    if (scale == NULL) {
        mOffset.mX = offsetHorizontal;
        mOffset.mY = offsetVertical;
        mSideOffset = sideOffset;
        mEndDistance = endDistance;
        mStartDistance = startDistance;
    } else {
        mOffset.mX = (((s64) offsetHorizontal * scale->x + 0x800) >> 12);
        mOffset.mY = (((s64) offsetVertical * scale->y + 0x800) >> 12);
        mSideOffset = (((s64) sideOffset * scale->y + 0x800) >> 12);
        mEndDistance = (((s64) endDistance * scale->x + 0x800) >> 12);
        mStartDistance = (((s64) startDistance * scale->x + 0x800) >> 12);
    }
    mAngle = angle;
    mLayer = layer;
    mLength = mEndDistance - mStartDistance;
    RefreshPointsFromOwner();
}

void AngleLine::SetupFromRecord(WorldObject *owner, AngleLineRecord *record, const Vector *scale) {
    mOwner = owner;
    if (scale == NULL) {
        mOffset.mX = record->mOffsetX;
        mOffset.mY = record->mOffsetY;
        mSideOffset = record->mSideOffset;
        mEndDistance = record->mEndDistance;
        mStartDistance = record->mStartDistance;
    } else {
        mOffset.mX = (((s64) record->mOffsetX * scale->x + 0x800) >> 12);
        mOffset.mY = (((s64) record->mOffsetY * scale->y + 0x800) >> 12);
        mSideOffset = (((s64) record->mSideOffset * scale->y + 0x800) >> 12);
        mEndDistance = (((s64) record->mEndDistance * scale->x + 0x800) >> 12);
        mStartDistance = (((s64) record->mStartDistance * scale->x + 0x800) >> 12);
    }
    mAngle = record->mAngle;
    mLayer = record->mLayer;
    mLength = mEndDistance - mStartDistance;
    RefreshPointsFromOwner();
}

void AngleLine::SetScaledSideOffset(s32 offset, s32 scale) {
    mSideOffset = (((s64) offset * scale + 0x800) >> 12);
}

void AngleLine::SetEndDistanceAndLength(s32 endDistance) {
    mEndDistance = endDistance;
    mLength = mEndDistance - mStartDistance;
}

void AngleLine::SetStartDistanceAndLength(s32 startDistance) {
    mStartDistance = startDistance;
    mLength = mEndDistance - mStartDistance;
}

void AngleLine::SetDistancesAndLength(s32 startDistance, s32 endDistance) {
    mStartDistance = startDistance;
    mEndDistance = endDistance;
    mLength = mEndDistance - mStartDistance;
}

void AngleLine::RefreshPointsFromOwner() {
    s32 i;
    s32 sineValue;
    s32 cosineValue;
    s32 wrappedX;
    Vector *position;

    i = ((u16) mAngle >> 4) * 2;
    position = &mOwner->mPos;
    mUnk_38.mX = mStartPoint.mX;
    mUnk_38.mY = mStartPoint.mY;
    sineValue = FX_SinCosTable_[i];
    cosineValue = FX_SinCosTable_[i + 1];
    wrappedX = position->x & gWrapMask;
    mEndPoint.mX = wrappedX + (mOffset.mX + ((s32) (((s64) mEndDistance * cosineValue + 0x800) >> 12) -
                                           (s32) (((s64) mSideOffset * sineValue + 0x800) >> 12)));
    mEndPoint.mY = position->y + (mOffset.mY + ((s32) (((s64) mEndDistance * sineValue + 0x800) >> 12) +
                                              (s32) (((s64) mSideOffset * cosineValue + 0x800) >> 12)));
    mStartPoint.mX = wrappedX + (mOffset.mX + ((s32) (((s64) mStartDistance * cosineValue + 0x800) >> 12) -
                                           (s32) (((s64) mSideOffset * sineValue + 0x800) >> 12)));
    mStartPoint.mY = position->y + (mOffset.mY + ((s32) (((s64) mStartDistance * sineValue + 0x800) >> 12) +
                                              (s32) (((s64) mSideOffset * cosineValue + 0x800) >> 12)));
    mPointDifference.mX = mEndPoint.mX - mStartPoint.mX;
    mPointDifference.mY = mEndPoint.mY - mStartPoint.mY;
    CarryRidersAlongLine();
    mFirstRider = NULL;
    mGroundPoundDiveFlags = 0;
    mPointYMovement = mStartPoint.mY - mUnk_38.mY;
}

TwoPointLine::TwoPointLine() {
    mLineKind = 2;
}

void TwoPointLine::SetupFromPoints(WorldObject *owner, PlaneVector *firstPoint, PlaneVector *secondPoint) {
    mOwner = owner;
    SortPointsLeftToRight(*firstPoint, *secondPoint);
    RefreshPointsFromOwner();
    mLength = mPointDifference.ComputeLength();
}

void TwoPointLine::SetupFromArgs(WorldObject *owner, s32 firstHorizontal, s32 firstVertical, s32 secondHorizontal,
                                 s32 secondVertical) {
    mOwner = owner;
    SortCoordinatesLeftToRight(firstHorizontal, firstVertical, secondHorizontal, secondVertical);
    RefreshPointsFromOwner();
    mLength = mPointDifference.ComputeLength();
}

void TwoPointLine::SortPointsLeftToRight(PlaneVector firstPoint, PlaneVector secondPoint) {
    if (firstPoint.mX < secondPoint.mX) {
        mLeftOffset = firstPoint;
        mRightOffset = secondPoint;
    } else {
        mLeftOffset = secondPoint;
        mRightOffset = firstPoint;
    }
}

void TwoPointLine::SortCoordinatesLeftToRight(s32 firstHorizontal, s32 firstVertical, s32 secondHorizontal,
                                              s32 secondVertical) {
    if (firstHorizontal < secondHorizontal) {
        mLeftOffset.mX = firstHorizontal;
        mLeftOffset.mY = firstVertical;
        mRightOffset.mX = secondHorizontal;
        mRightOffset.mY = secondVertical;
    } else {
        mLeftOffset.mX = secondHorizontal;
        mLeftOffset.mY = secondVertical;
        mRightOffset.mX = firstHorizontal;
        mRightOffset.mY = firstVertical;
    }
}

void TwoPointLine::RefreshPointsFromOwner() {
    s32 wrappedX;
    Vector *position;

    position = &mOwner->mPos;
    mUnk_38.mX = mStartPoint.mX;
    mUnk_38.mY = mStartPoint.mY;
    wrappedX = position->x & gWrapMask;
    mStartPoint.mX = mLeftOffset.mX + wrappedX;
    mStartPoint.mY = mLeftOffset.mY + position->y;
    mEndPoint.mX = mRightOffset.mX + wrappedX;
    mEndPoint.mY = mRightOffset.mY + position->y;
    mPointDifference.mX = mEndPoint.mX - mStartPoint.mX;
    mPointDifference.mY = mEndPoint.mY - mStartPoint.mY;
    mAngle = FX_Atan2Idx(mPointDifference.mY, mPointDifference.mX);
    CarryRidersAlongLine();
    mFirstRider = NULL;
    mGroundPoundDiveFlags = 0;
    mPointYMovement = mStartPoint.mY - mUnk_38.mY;
}

ThreePartLine::ThreePartLine() {
    mLineKind = 4;
}

void ThreePartLine::SetupFromPoints(WorldObject *owner, PlaneVector *firstPoint, PlaneVector *secondPoint,
                                    PlaneVector *firstInnerOffset, PlaneVector *secondInnerOffset) {
    mOwner = owner;
    SortPointsLeftToRight(*firstPoint, *secondPoint);
    mFirstInnerOffset.mX = firstInnerOffset->mX;
    mFirstInnerOffset.mY = firstInnerOffset->mY;
    mSecondInnerOffset.mX = secondInnerOffset->mX;
    mSecondInnerOffset.mY = secondInnerOffset->mY;
    RefreshPointsFromOwner();
    mLength = mPointDifference.ComputeLength();
}

void ThreePartLine::SortPointsLeftToRight(PlaneVector firstPoint, PlaneVector secondPoint) {
    if (firstPoint.mX < secondPoint.mX) {
        mLeftOffset = firstPoint;
        mRightOffset = secondPoint;
    } else {
        mLeftOffset = secondPoint;
        mRightOffset = firstPoint;
    }
}

void ThreePartLine::RefreshPointsFromOwner() {
    Vector *position;
    s32 innerSpanX;

    position = &mOwner->mPos;
    mUnk_38.mX = mStartPoint.mX;
    mUnk_38.mY = mStartPoint.mY;
    mStartPoint.mX = mLeftOffset.mX + position->x;
    mStartPoint.mY = mLeftOffset.mY + position->y;
    mEndPoint.mX = mRightOffset.mX + position->x;
    mEndPoint.mY = mRightOffset.mY + position->y;
    mPointDifference.mX = mEndPoint.mX - mStartPoint.mX;
    mPointDifference.mY = mEndPoint.mY - mStartPoint.mY;
    mAngle = FX_Atan2Idx(mPointDifference.mY, mPointDifference.mX);
    mFirstInnerPoint.mX = mStartPoint.mX + mFirstInnerOffset.mX;
    mFirstInnerPoint.mY =
        mStartPoint.mY + mFirstInnerOffset.mY +
        FX_Div((((s64) mFirstInnerOffset.mX * mPointDifference.mY + 0x800) >> 12), mPointDifference.mX);
    mSecondInnerPoint.mX = mFirstInnerPoint.mX + mSecondInnerOffset.mX - mFirstInnerOffset.mX;
    innerSpanX = mSecondInnerOffset.mX - mFirstInnerOffset.mX;
    mSecondInnerPoint.mY = mFirstInnerPoint.mY + mSecondInnerOffset.mY - mFirstInnerOffset.mY +
                           FX_Div((((s64) innerSpanX * mPointDifference.mY + 0x800) >> 12), mPointDifference.mX);
    mFirstRider = NULL;
    mGroundPoundDiveFlags = 0;
    mPointYMovement = mStartPoint.mY - mUnk_38.mY;
}

void ThreePartLine::func_v4() {}

CircleLine::CircleLine() {
    mLineKind = 5;
}

void CircleLine::SetupFromArgs(WorldObject *owner, s32 radius, s32 offsetHorizontal, s32 offsetVertical,
                               s32 horizontalShift, s32 verticalShift, s16 angle, s32 startAngleOffset, s32 angleExtent,
                               u8 j) {
    mOwner = owner;
    mRadius = radius;
    mOffset.mX = offsetHorizontal;
    mOffset.mY = offsetVertical;
    mRotatingOffset.mX = offsetHorizontal - horizontalShift;
    mRotatingOffset.mY = offsetVertical - verticalShift;
    mAngle = angle;
    mStartAngleOffset = startAngleOffset;
    mAngleSpan = startAngleOffset + angleExtent;
    if (mAngleSpan > 0x10000) {
        mAngleSpan = 0x10000;
    }
    mUnk_8a = j;
    if (mUnk_8a == 0) {
        mLineKind = 6;
    }
    mUnk_8b = 0;
    if (mRotatingOffset.mX != 0 || mRotatingOffset.mY != 0) {
        mUnk_8b = 1;
    }
    mPrevAngle = angle;
    RefreshPointsFromOwner();
}

void CircleLine::RefreshPointsFromOwner() {
    WorldObject *owner;
    Vector *position;
    const s16 *sineCosineTable;
    u16 startAngle;
    s32 i;
    s32 j;
    s32 k;
    s32 sineValue;
    s32 cosineValue;

    owner = mOwner;
    mUnk_38.mX = mCenter.mX;
    mUnk_38.mY = mCenter.mY;
    position = &owner->mPos;
    sineCosineTable = FX_SinCosTable_;
    i = (u16) mAngle >> 4;
    sineValue = sineCosineTable[i * 2];
    cosineValue = sineCosineTable[i * 2 + 1];
    mCenter.mX = position->x + (mOffset.mX + ((s32) (((s64) mRotatingOffset.mX * cosineValue + 0x800) >> 12) -
                                              (s32) (((s64) mRotatingOffset.mY * sineValue + 0x800) >> 12)));
    mCenter.mY = position->y + (mOffset.mY + ((s32) (((s64) mRotatingOffset.mX * sineValue + 0x800) >> 12) +
                                              (s32) (((s64) mRotatingOffset.mY * cosineValue + 0x800) >> 12)));
    startAngle = mAngle - mStartAngleOffset;
    j = startAngle >> 4;
    mEndPoint.mX = mCenter.mX + (s32) (((s64) mRadius * sineCosineTable[j * 2 + 1] + 0x800) >> 12);
    mEndPoint.mY = mCenter.mY + (s32) (((s64) mRadius * sineCosineTable[j * 2] + 0x800) >> 12);
    k = (u16) (mAngleSpan + startAngle) >> 4;
    mStartPoint.mX = mCenter.mX + (s32) (((s64) mRadius * sineCosineTable[k * 2 + 1] + 0x800) >> 12);
    mStartPoint.mY = mCenter.mY + (s32) (((s64) mRadius * sineCosineTable[k * 2] + 0x800) >> 12);
    CarryRidersAlongLine();
    mFirstRider = NULL;
    mGroundPoundDiveFlags = 0;
    mPrevAngle = mAngle;
}

void CircleLine::CarryRidersAlongLine() {
    PlaneVector ownerMovement;
    LineAttachment *attachment;
    Vector *position;
    s16 angleDelta;
    if (mCarryByMovement == 1) {
        ownerMovement.mX = mOwner->mPos.x - mOwner->mPrevPos.x;
        ownerMovement.mY = mOwner->mPos.y - mOwner->mPrevPos.y;
        attachment = mFirstRider;
        while (attachment != NULL) {
            if ((u8) (attachment->mAttachFlags & LINE_ATTACHMENT_FLAG_NOT_CARRIED) == 0) {
                position = attachment->mPosition;
                position->x = position->x + ownerMovement.mX;
                if ((mLineFlags & POINT_LINE_FLAG_Y_NOT_CARRIED) == 0) {
                    position->y = position->y + ownerMovement.mY;
                }
            }
            attachment = attachment->mNextObject;
        }

    } else {
        angleDelta = mAngle - mPrevAngle;
        attachment = mFirstRider;
        while (attachment != NULL) {
            if ((u8) (attachment->mAttachFlags & LINE_ATTACHMENT_FLAG_NOT_CARRIED) == 0) {
                position = attachment->mPosition;
                ownerMovement =
                    ComputeRotatedPair(attachment->mCenterOffset.mX, attachment->mCenterOffset.mY, angleDelta);
                position->x = ownerMovement.mX + mCenter.mX;
                if ((mLineFlags & POINT_LINE_FLAG_Y_NOT_CARRIED) == 0) {
                    position->y = ownerMovement.mY + mCenter.mY;
                }
            }
            attachment = attachment->mNextObject;
        }
    }
}

void CircleLine::func_v4() {}

