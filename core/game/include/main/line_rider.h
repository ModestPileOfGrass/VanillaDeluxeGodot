#pragma once

#include "autoload_2/sine_table.h"
#include "types.h"
#include "main/plane_vector.h"

class PlaneVector;

class LineRider;

class WorldObject;

class SegmentedLine;

class Vector;

#define LINE_END_BIT_NO_CENTER_OFFSET 2

typedef u32 (LineRider::*LineRiderU32S32ArgFn)(s32);

class Line {
public:
    Line();
    virtual ~Line();
    virtual s32 GetAngle();
    void RemoveFromList();
    void AddToList();
    void ClearLinks();

    /* 04 */ WorldObject *mOwner;
    /* 08 */ Line *mPrev;
    /* 0c */ Line *mNext;
    /* 10 */ LineRider *mFirstRider;
    /* 14 */ s32 mLength;
    /* 18 */ s32 mRiderMoveSpeed;
    /* 1c */ s16 mUnk_1c;
    /* 1e */ s16 mUnk_1e;
    /* 20 */ u8 mIsSegmented;
    /* 21 */ u8 mInList;
    /* 22 */ u8 mLayer;
    /* 23 */ u8 mEndBits;
    /* 24 */ u8 mUnk_24;
    /* 25 */ u8 mUnk_25;
    /* 26 */ u8 pad_26[2];
};

class StraightLine : public Line {
public:
    StraightLine();
    virtual s32 GetAngle();
    virtual ~StraightLine() {}
    void SetAngleAndStoreChange(s16 newAngle);
    void CarryRider(LineRider *rider);
    void CarryRiders();
    void UpdateLine();
    void SetupLine(WorldObject *owner, s32 offsetHorizontal, s32 offsetVertical, s32 endDistance, s32 startDistance,
                   s16 angle, u8 layer, Vector *scale, u8 endBits, u8 j);

    /* 28 */ PlaneVector mEndPos;
    /* 34 */ PlaneVector mStartPos;
    /* 40 */ PlaneVector mOffset;
    /* 4c */ s32 mEndDistance;
    /* 50 */ s32 mStartDistance;
    /* 54 */ s32 mUnk_54;
    /* 58 */ s16 mAngle;
};

class SegmentedLine : public Line {
public:
    virtual ~SegmentedLine() {}
    virtual s32 GetAngle();
    void CarryRiders();
    void UpdateLine();
    s16 GetAngleAtIndex(u32 segmentIndex);
    void SetAngles(s16 firstAngle, s16 secondAngle, s16 thirdAngle);
    void WriteLengths(s32 firstLength, s32 secondLength, s32 thirdLength, PlaneVector *lengthScale);
    void SetupLine(WorldObject *owner, s32 firstLength, s32 secondLength, s32 thirdLength, s16 firstAngle,
                   s16 secondAngle, s16 thirdAngle, u8 layer, PlaneVector *lengthScale, u8 endBits, u8 k);

    /* 28 */ PlaneVector mPoints[4];
    /* 58 */ s32 mLengths[3];
    /* 64 */ s16 mAngles[3];
    /* 6a */ u8 pad_6a[2];
};

typedef BOOL (LineRider::*LineRiderBoolSegmentedLineArgFn)(SegmentedLine *);

class LineRider {
public:
    LineRider() {
        ClearLine();
    }

    s32 GetLineAngle();
    void RemoveFromLine();
    u32 AdvanceAlongSegmentedLine(s32 distance);
    u32 AdvanceAlongStraightLine(s32 distance);
    u32 AdvanceAlongLine(s32 distance);
    static LineRiderU32S32ArgFn AdvanceAlongSegmentedLineFunc();
    BOOL TryAttachToSegmentedLine(SegmentedLine *line);
    BOOL TryAttachToStraightLine(SegmentedLine *line);
    BOOL TryAttachToLine(SegmentedLine *line);
    void AdvanceLastLineTimer();
    BOOL TryAttachToListedLine();
    void SetObjectAndLayer(WorldObject *object, u8 layer);
    void ClearLine();

    /* 00 */ WorldObject *mObject;
    /* 04 */ LineRider *mNext;
    /* 08 */ Line *mLine;
    /* 0c */ Line *mLastLine;
    /* 10 */ s32 mLineDistance;
    /* 14 */ s32 mSegmentDistance;
    /* 18 */ u8 pad_18;
    /* 19 */ u8 mLayer;
    /* 1a */ u8 mSegmentIndex;
    /* 1b */ u8 mLastLineTimer;
};

extern Line *gLineHead;

extern Line *gLineTail;


extern u8 gParticipantCharacterIndices[2];
