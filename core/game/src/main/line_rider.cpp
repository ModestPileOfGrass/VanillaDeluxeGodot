#include "main/line_rider.h"
#include "types.h"
#include "main/plane_vector.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/display_and_geometry_init.h"
#include "main/line_attachment.h"
#include "main/view_bounds_checks.h"
#include "timing.h"

u8 gParticipantCharacterIndices[2];
BOOL gAreMainScreenOverlaysLoaded;

Line *gLineTail;

Line *gLineHead;

void LineRider::ClearLine() {
    mLine = NULL;
}

void LineRider::SetObjectAndLayer(WorldObject *object, u8 layer) {
    mObject = object;
    mLayer = layer;
}

BOOL LineRider::TryAttachToListedLine() {
    Line *line;

    if (mLine == NULL) {
        for (line = gLineTail; line != NULL; line = line->mPrev) {
            if (mLastLine != line && TryAttachToLine((SegmentedLine *) line) != 0) {
                mLastLine = line;
                mLine = mLastLine;
                mLastLineTimer = FRAMES_PER_SECOND / 2;
                line->mRiderMoveSpeed = mObject->mMoveSpeed;
                return TRUE;
            }
        }
    }
    return FALSE;
}

void LineRider::AdvanceLastLineTimer() {
    if (mLastLineTimer != 0) {
        mLastLineTimer--;
    }
    if (mLastLineTimer == 0) {
        mLastLine = NULL;
    }
}

BOOL LineRider::TryAttachToLine(SegmentedLine *line) {
    static LineRiderBoolSegmentedLineArgFn attachFuncs[2] = {&LineRider::TryAttachToStraightLine,
                                                             &LineRider::TryAttachToSegmentedLine};

    return (this->*attachFuncs[line->mIsSegmented])(line);
}

inline LineRiderU32S32ArgFn LineRider::AdvanceAlongSegmentedLineFunc() {
    return &LineRider::AdvanceAlongSegmentedLine;
}

BOOL LineRider::TryAttachToStraightLine(SegmentedLine *line) {
    s32 sine;
    s32 centerOffsetVertical;
    u16 angle;
    s32 sampleVertical;
    s32 maxDistance;
    s32 needsInsert;
    s32 sampleDistance;
    s32 sampleLimit;
    s32 centerOffsetHorizontal;
    s32 objectHorizontal;
    s32 minDistance;
    LineRider *listHead;
    s32 cosine;
    LineRider *node;
    s32 verticalGap;
    s32 horizontalGap;
    s32 objectBottom;
    s32 objectTop;

    needsInsert = 1;
    if (mLayer == line->mLayer) {
        angle = line->GetAngle();
        sine = FX_SinIdx(angle);
        cosine = FX_CosIdx(angle);
        objectBottom = mObject->mPos.y;
        centerOffsetVertical = mObject->mCenterOffset.y;
        centerOffsetHorizontal = mObject->mCenterOffset.x;
        objectTop = objectBottom + centerOffsetVertical * 2;
        objectHorizontal = mObject->mPos.x;
        sampleLimit = line->mLength - 0x4000;
        for (sampleDistance = 0x4000; sampleDistance <= sampleLimit; sampleDistance += 0x8000) {
            s32 uTimesC = ((s64) sampleDistance * cosine + 0x800) >> 12;
            sampleVertical = uTimesC + line->mPoints[1].mY;
            s32 uTimesS = ((s64) sampleDistance * sine + 0x800) >> 12;
            horizontalGap = objectHorizontal - (line->mPoints[1].mX - uTimesS);
            if (horizontalGap > 0x4000 || horizontalGap < -0x4000) {
                continue;
            }
            verticalGap = objectTop - sampleVertical;
            if (verticalGap > 0x4000 || verticalGap < -0x4000) {
                verticalGap = objectBottom - sampleVertical;
                if (verticalGap > 0x4000 || verticalGap < -0x4000) {
                    continue;
                }
            }
            {
                PlaneVector pointOffset;

                pointOffset.mX = centerOffsetHorizontal + mObject->mPos.x - line->mPoints[1].mX;
                pointOffset.mY = centerOffsetVertical + mObject->mPos.y - line->mPoints[1].mY;
                pointOffset = ComputeRotatedPair(pointOffset.mX, pointOffset.mY, -angle);
                mLineDistance = pointOffset.mY - centerOffsetVertical;
                maxDistance = line->mLength - centerOffsetVertical * 2;
                minDistance = (line->mEndBits & LINE_END_BIT_NO_CENTER_OFFSET) ? 0 : -centerOffsetVertical;
                if (mLineDistance <= maxDistance && mLineDistance >= minDistance) {
                    listHead = line->mFirstRider;
                    for (node = listHead; node != NULL; node = node->mNext) {
                        if (node == this) {
                            needsInsert = 0;
                            break;
                        }
                    }
                    if (needsInsert != 0) {
                        mNext = listHead;
                        line->mFirstRider = this;
                    }
                    if (horizontalGap < 0) {
                        line->mUnk_24 |= 1;
                    } else {
                        line->mUnk_24 |= 2;
                    }
                    return TRUE;
                }
            }
        }
    }
    return FALSE;
}

BOOL LineRider::TryAttachToSegmentedLine(SegmentedLine *line) {
    s32 needsInsert;
    s32 sine;
    s32 verticalGap;
    s32 segmentLength;
    s32 sampleHorizontal;
    s32 horizontalGap;
    LineRider *listHead;
    s32 cosine;
    s32 sampleLimit;
    u16 angle;
    LineRider *node;
    s32 centerOffsetHorizontal;
    s32 objectHorizontal;
    s32 segmentSample;
    s32 centerOffsetVertical;
    s32 objectBottom;
    s32 passedLength;
    s32 sampleVertical;
    s32 segmentIndex;
    s32 objectTop;
    s32 totalSample;

    needsInsert = 1;
    if (mLayer == line->mLayer) {
        segmentSample = 0x4000;
        objectBottom = mObject->mPos.y;
        passedLength = 0;
        sampleLimit = line->mLength - 0x4000;
        centerOffsetVertical = mObject->mCenterOffset.y;
        objectTop = objectBottom + centerOffsetVertical * 2;
        centerOffsetHorizontal = mObject->mCenterOffset.x;
        objectHorizontal = mObject->mPos.x;
        for (totalSample = 0x4000, segmentIndex = 0; totalSample <= sampleLimit;
             totalSample += 0x8000, segmentSample += 0x8000) {
            angle = line->mAngles[segmentIndex];
            sine = FX_SinIdx(angle);
            cosine = FX_CosIdx(angle);
            segmentLength = line->mLengths[segmentIndex];
            if (segmentSample >= segmentLength) {
                segmentIndex++;
                segmentSample -= segmentLength;
                passedLength += segmentLength;
                angle += line->mAngles[segmentIndex];
                sine = FX_SinIdx(angle);
                cosine = FX_CosIdx(angle);
            }
            s32 tTimesC = ((s64) segmentSample * cosine + 0x800) >> 12;
            s32 tTimesS = ((s64) segmentSample * sine + 0x800) >> 12;
            sampleVertical = line->mPoints[segmentIndex].mY - tTimesC;
            sampleHorizontal = tTimesS + line->mPoints[segmentIndex].mX;
            horizontalGap = objectHorizontal - sampleHorizontal;
            if (horizontalGap > 0x4000 || horizontalGap < -0x4000) {
                continue;
            }
            verticalGap = objectTop - sampleVertical;
            if (verticalGap > 0x4000 || verticalGap < -0x4000) {
                verticalGap = objectBottom - sampleVertical;
                if (verticalGap > 0x4000 || verticalGap < -0x4000) {
                    continue;
                }
            }
            {
                PlaneVector pointOffset;

                pointOffset.mX = centerOffsetHorizontal + (line->mPoints[segmentIndex].mX - mObject->mPos.x);
                pointOffset.mY = centerOffsetVertical + (line->mPoints[segmentIndex].mY - mObject->mPos.y);
                pointOffset = ComputeRotatedPair(pointOffset.mX, pointOffset.mY, -angle);
                mLineDistance = passedLength + (pointOffset.mY - centerOffsetVertical);
                mSegmentDistance = pointOffset.mY - centerOffsetVertical;
                verticalGap = line->mLength;
                if (!(line->mEndBits & LINE_END_BIT_NO_CENTER_OFFSET)) {
                    verticalGap += centerOffsetVertical;
                }
                if (mLineDistance >= centerOffsetVertical * 2 && mLineDistance <= verticalGap) {
                    listHead = line->mFirstRider;
                    for (node = listHead; node != NULL; node = node->mNext) {
                        if (node == this) {
                            needsInsert = 0;
                            break;
                        }
                    }
                    if (needsInsert != 0) {
                        mNext = listHead;
                        line->mFirstRider = this;
                    }
                    if (horizontalGap < 0) {
                        line->mUnk_24 |= 1;
                    } else {
                        line->mUnk_24 |= 2;
                    }
                    mSegmentIndex = segmentIndex;
                    return TRUE;
                }
            }
        }
    }
    return FALSE;
}

u32 LineRider::AdvanceAlongLine(s32 distance) {
    if (mLine == NULL) {
        return 2;
    }
    static LineRiderU32S32ArgFn advanceFuncs[2] = {&LineRider::AdvanceAlongStraightLine,
                                                   LineRider::AdvanceAlongSegmentedLineFunc()};
    mLastLineTimer = FRAMES_PER_SECOND / 2;
    return (this->*advanceFuncs[mLine->mIsSegmented])(distance);
}

u32 LineRider::AdvanceAlongStraightLine(s32 distance) {
    StraightLine *line;
    s32 centerOffsetVertical;
    u32 result;
    u32 endFlag;
    s32 upperLimit;
    line = (StraightLine *) mLine;
    mLineDistance += distance;
    result = 0;
    centerOffsetVertical = mObject->mCenterOffset.y;
    upperLimit = line->mLength - (centerOffsetVertical << 1);
    endFlag = line->mEndBits & LINE_END_BIT_NO_CENTER_OFFSET;
    if (endFlag != 0) {
        centerOffsetVertical = 0;
    } else {
        centerOffsetVertical = -centerOffsetVertical;
    }
    if (mLineDistance >= upperLimit) {
        mLineDistance = upperLimit;
        if (line->mEndBits & 1) {
            result = 4;
        } else {
            result = 1;
        }
    } else if (mLineDistance <= centerOffsetVertical) {
        if (endFlag != 0) {
            mLineDistance = centerOffsetVertical;
            result = 8;
        } else {
            line->CarryRider(this);
            RemoveFromLine();
            result = 2;
        }
    }
    return result;
}

u32 LineRider::AdvanceAlongSegmentedLine(s32 distance) {
    SegmentedLine *line;
    s32 centerOffsetVertical;
    s32 minDistance;
    s32 maxDistance;
    s32 remaining;
    u32 endFlag;
    u32 result;
    u8 segmentIndex;

    line = (SegmentedLine *) mLine;
    mLineDistance -= distance;
    centerOffsetVertical = mObject->mCenterOffset.y;
    maxDistance = line->mLength;
    endFlag = line->mEndBits & LINE_END_BIT_NO_CENTER_OFFSET;
    minDistance = centerOffsetVertical * 2;
    if (endFlag == 0) {
        maxDistance += centerOffsetVertical;
    }
    result = 0;
    if (mLineDistance <= minDistance) {
        mLineDistance = minDistance;
        if (line->mEndBits & 1) {
            result = 4;
        } else {
            result = 1;
        }
    } else if (mLineDistance >= maxDistance) {
        if (endFlag != 0) {
            mLineDistance = maxDistance;
            result = 8;
        } else {
            RemoveFromLine();
            result = 2;
        }
    }
    remaining = mLineDistance;
    segmentIndex = 0;
    do {
        s32 segmentLength = line->mLengths[segmentIndex];
        if (remaining <= segmentLength) {
            break;
        }
        segmentIndex++;
        remaining -= segmentLength;
    } while (segmentIndex < 2);
    mSegmentIndex = segmentIndex;
    mSegmentDistance = remaining;
    return result;
}

void LineRider::RemoveFromLine() {
    Line *line = mLine;
    LineRider *node;
    LineRider *previousNode;

    if (line == NULL) {
        return;
    }
    node = line->mFirstRider;
    if (node == this) {
        line->mFirstRider = mNext;
        mLine = NULL;
        return;
    }
    if (node == NULL) {
        return;
    }
    do {
        previousNode = node;
        node = node->mNext;
        if (node == this) {
            previousNode->mNext = mNext;
            mLine = NULL;
            return;
        }
    } while (node != NULL);
}

s32 LineRider::GetLineAngle() {
    Line *line = mLine;
    u32 segmentIndex;

    if (line != NULL) {
        switch (line->mIsSegmented) {
            case 0:
                return line->GetAngle();
            case 1: {
                SegmentedLine *segmentedLine = (SegmentedLine *) line;
                segmentIndex = mSegmentIndex;
                while (segmentedLine->mLengths[segmentIndex] == 0) {
                    if (segmentIndex == 0) {
                        break;
                    }
                    segmentIndex--;
                }
                return segmentedLine->GetAngleAtIndex(segmentIndex);
            }
        }
    }
    return 0;
}

Line::Line() {
    ClearLinks();
}

Line::~Line() {
    RemoveFromList();
}

void Line::ClearLinks() {
    mPrev = NULL;
    mNext = NULL;
    mFirstRider = NULL;
    mInList = 0;
    mUnk_24 = 0;
}

void Line::AddToList() {
    if (mInList != 0) {
        return;
    }
    mPrev = gLineTail;
    gLineTail = this;
    if (mPrev == NULL) {
        mNext = gLineHead;
        gLineHead = this;
    } else {
        mNext = mPrev->mNext;
        mPrev->mNext = this;
    }
    mInList = 1;
}

void Line::RemoveFromList() {
    if (mInList == 0) {
        return;
    }
    if (mPrev != NULL) {
        mPrev->mNext = mNext;
    } else {
        gLineHead = mNext;
    }
    if (mNext != NULL) {
        mNext->mPrev = mPrev;
    } else {
        gLineTail = mPrev;
    }
    ClearLinks();
}

void StraightLine::SetupLine(WorldObject *owner, s32 offsetHorizontal, s32 offsetVertical, s32 endDistance,
                             s32 startDistance, s16 angle, u8 layer, Vector *scale, u8 endBits, u8 j) {
    mIsSegmented = 0;
    if (scale == NULL) {
        mOffset.mX = offsetHorizontal;
        mOffset.mY = offsetVertical;
        mEndDistance = endDistance;
        mStartDistance = startDistance;
    } else {
        mOffset.mX = ((s64) offsetHorizontal * scale->x + 0x800) >> 12;
        mOffset.mY = ((s64) offsetVertical * scale->y + 0x800) >> 12;
        mEndDistance = ((s64) endDistance * scale->y + 0x800) >> 12;
        mStartDistance = ((s64) startDistance * scale->y + 0x800) >> 12;
    }
    mOwner = owner;
    mLength = mEndDistance - mStartDistance;
    mAngle = angle;
    mLayer = layer;
    mEndBits = endBits;
    mUnk_25 = j;
    UpdateLine();
}

void StraightLine::UpdateLine() {
    Vector *position;
    u32 tableIndex = ((u16) mAngle >> 4) * 2;
    s32 sine = FX_SinCosTable_[tableIndex];
    s32 cosine;
    position = &mOwner->mPos;
    mEndPos.mX = mOffset.mX + position->x - (s32) ((s64) mEndDistance * sine + 0x800 >> 12);
    cosine = FX_SinCosTable_[tableIndex + 1];
    mEndPos.mY = mOffset.mY + position->y + (s32) ((s64) mEndDistance * cosine + 0x800 >> 12);
    mStartPos.mX = mOffset.mX + position->x - (s32) ((s64) mStartDistance * sine + 0x800 >> 12);
    mStartPos.mY = mOffset.mY + position->y + (s32) ((s64) mStartDistance * cosine + 0x800 >> 12);
    CarryRiders();
    mUnk_24 = 0;
}

void StraightLine::CarryRiders() {
    u32 tableIndex = (u16) mAngle >> 4;
    s32 sine = FX_SinCosTable_[tableIndex * 2];
    s32 cosine = FX_SinCosTable_[tableIndex * 2 + 1];
    LineRider *rider = mFirstRider;
    Vector *position;
    u32 mask;
    s32 x;
    s32 newX;
    if (rider == NULL) {
        return;
    }
    do {
        s32 lineDistance = rider->mLineDistance;
        position = &rider->mObject->mPos;
        mask = gWrapMask;
        x = (s64) lineDistance * sine + 0x800 >> 12;
        newX = mStartPos.mX - x;
        position->x = (position->x & ~mask) + (newX & mask);
        position->y = mStartPos.mY + (s32) ((s64) lineDistance * cosine + 0x800 >> 12);
        rider = rider->mNext;
    } while (rider != NULL);
}

void StraightLine::CarryRider(LineRider *rider) {
    WorldObject *riderObject = rider->mObject;
    u32 tableIndex = (u16) mAngle >> 4;
    s32 distance = rider->mLineDistance;
    s32 y;
    u32 mask;
    Vector *position;
    u32 newX;
    y = -((s32) ((s64) distance * FX_SinCosTable_[tableIndex * 2] + 0x800 >> 12));
    mask = gWrapMask;
    position = &riderObject->mPos;
    newX = mStartPos.mX + y;
    position->x = (position->x & ~mask) + (newX & mask);
    position->x = mStartPos.mX + y;
    position->y = mStartPos.mY + (s32) ((s64) distance * FX_SinCosTable_[tableIndex * 2 + 1] + 0x800 >> 12);
}

void StraightLine::SetAngleAndStoreChange(s16 newAngle) {
    mUnk_1c = newAngle - mAngle;
    mAngle = newAngle;
}

void SegmentedLine::SetupLine(WorldObject *owner, s32 firstLength, s32 secondLength, s32 thirdLength, s16 firstAngle,
                              s16 secondAngle, s16 thirdAngle, u8 layer, PlaneVector *lengthScale, u8 endBits, u8 k) {
    mIsSegmented = 1;
    WriteLengths(firstLength, secondLength, thirdLength, lengthScale);
    SetAngles(firstAngle, secondAngle, thirdAngle);
    mOwner = owner;
    mLayer = layer;
    mEndBits = endBits;
    mUnk_25 = k;
    UpdateLine();
}

void SegmentedLine::WriteLengths(s32 firstLength, s32 secondLength, s32 thirdLength, PlaneVector *lengthScale) {
    s32 i;

    if (lengthScale == NULL) {
        mLengths[0] = firstLength;
        mLengths[1] = secondLength;
        mLengths[2] = thirdLength;
    } else {
        mLengths[0] = ((s64) firstLength * lengthScale->mY + 0x800) >> 12;
        mLengths[1] = ((s64) secondLength * lengthScale->mY + 0x800) >> 12;
        mLengths[2] = ((s64) thirdLength * lengthScale->mY + 0x800) >> 12;
    }
    mLength = 0;
    for (i = 0; i < 3; i++) {
        mLength += mLengths[i];
    }
}

void SegmentedLine::SetAngles(s16 firstAngle, s16 secondAngle, s16 thirdAngle) {
    mAngles[0] = firstAngle;
    mAngles[1] = secondAngle;
    mAngles[2] = thirdAngle;
}

s16 SegmentedLine::GetAngleAtIndex(u32 segmentIndex) {
    return mAngles[segmentIndex];
}

void SegmentedLine::UpdateLine() {
    Vector *position = &mOwner->mPos;
    s32 segmentIndex;

    mPoints[0].mX = position->x;
    mPoints[0].mY = position->y;
    for (segmentIndex = 0; segmentIndex < 3; segmentIndex++) {
        u32 tableIndex = (u16) mAngles[segmentIndex] >> 4;
        s32 sine = FX_SinCosTable_[tableIndex * 2];
        s32 cosine = FX_SinCosTable_[tableIndex * 2 + 1];
        mPoints[segmentIndex + 1].mX =
            mPoints[segmentIndex].mX + (s32) (((s64) sine * mLengths[segmentIndex] + 0x800) >> 12);
        mPoints[segmentIndex + 1].mY =
            mPoints[segmentIndex].mY - (s32) (((s64) cosine * mLengths[segmentIndex] + 0x800) >> 12);
    }
    CarryRiders();
    mUnk_24 = 0;
}

void SegmentedLine::CarryRiders() {
    s32 riderDistance;
    u32 tableIndex;
    Vector *position;
    u8 segmentIndex;
    LineRider *rider = mFirstRider;
    if (rider == NULL) {
        return;
    }
    do {
        s32 offsetX;
        segmentIndex = rider->mSegmentIndex;
        riderDistance = rider->mSegmentDistance;
        while (mLengths[segmentIndex] == 0) {
            if (segmentIndex == 0) {
                break;
            }
            segmentIndex = segmentIndex - 1;
            riderDistance = rider->mLineDistance;
        }
        tableIndex = (u16) GetAngleAtIndex(segmentIndex) >> 4;
        position = &rider->mObject->mPos;
        offsetX = (s64) riderDistance * FX_SinCosTable_[tableIndex * 2] + 0x800 >> 12;
        position->x = mPoints[segmentIndex].mX + offsetX;
        position->y =
            mPoints[segmentIndex].mY - (s32) ((s64) riderDistance * FX_SinCosTable_[tableIndex * 2 + 1] + 0x800 >> 12);
        rider = rider->mNext;
    } while (rider != NULL);
}

s32 Line::GetAngle() {
    return 0;
}

s32 StraightLine::GetAngle() {
    return mAngle;
}

s32 SegmentedLine::GetAngle() {
    return mAngles[0];
}
