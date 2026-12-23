#pragma once

#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/process_create_delete.h"

void InitTextRendering(void);

struct OamSourceEntry;
struct RotationCenter;
struct ProcessKind;
class ScreenTransitionHolder;

class ValueExchangeScreen;
class SubScreenAnimation;

extern u8 gSecondStartupThreadDone;
extern BOOL gIsSubScreenUpdateEnabled;
extern ProcessKind gValueExchangeScreenRecord;
extern ScreenTransitionHolder gScreenTransitionHolder;
extern BOOL gAreMainScreenOverlaysLoaded;

extern "C" {
void LoadOverlayAndSetHandlers(u32 isMultiBootChild);
void InitMainScreenLoadOverlaysAndFiles(void);
}


#define POINT_LINE_FLAG_SLOPED 0x1000
#define POINT_LINE_FLAG_DEEP_SNAP 0x2000
#define POINT_LINE_FLAG_ZERO_SLOPE_ANGLE 0x4000

struct WorldObject;
class LineAttachment;

#define POINT_LINE_FLAG_COMPARE_Y_MOVEMENT 4
#define POINT_LINE_FLAG_Y_NOT_CARRIED 0x40
#define POINT_LINE_FLAG_END_BLOCKED 0x80
#define POINT_LINE_FLAG_START_BLOCKED 0x100
#define POINT_LINE_FLAG_NO_END_EXTENSION 0x400
#define POINT_LINE_FLAG_NO_START_EXTENSION 0x800
#define POINT_LINE_FLAG_SLOT_PLAYER_GROUP_ONLY 0x200
// PointLine::mTileType whose best tile type (mTileType << 12, src/ov000/tile_contact.cpp:1003-1004) makes
// TileContact::IsOnSlideSlope and IsOnClassThreeSlideSlope return FALSE (src/ov000/tile_contact.cpp:2616, 2632).
#define POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE 11
#define POINT_LINE_LAYER_ANY 0xff

// PointLine: owner, list links, attached objects, two end points and angle of the line classes derived from it.
class PointLine {
public:
    PointLine();
    virtual ~PointLine();
    virtual void RefreshPointsFromOwner();
    virtual void CarryRidersAlongLine();
    virtual void func_v4();
    void RemoveFromList();
    void AddToList();
    void ClearLinks();

    /* 0x04 */ WorldObject *mOwner;
    /* 0x08 */ PointLine *mPrev;
    /* 0x0c */ PointLine *mNext;
    /* 0x10 */ LineAttachment *mFirstRider;
    /* 0x14 */ PlaneVector mEndPoint;
    /* 0x20 */ PlaneVector mStartPoint;
    /* 0x2c */ PlaneVector mPointDifference;
    /* 0x38 */ PlaneVector mUnk_38;
    /* 0x44 */ s32 mLength;
    /* 0x48 */ s32 mPointYMovement;
    /* 0x4c */ s16 mAngle;
    /* 0x4e */ u16 mLineFlags;
    /* 0x50 */ u8 mLineKind;
    /* 0x51 */ u8 mCarryByMovement;
    /* 0x52 */ u8 mLinked;
    /* 0x53 */ u8 mLayer;
    /* 0x54 */ u8 mGroundPoundDiveFlags;
    /* 0x55 */ u8 mTileType;
    /* 0x56 */ u8 pad_056[2];
};

struct AngleLineRecord {
    /* 00 */ s32 mOffsetX;
    /* 04 */ s32 mOffsetY;
    /* 08 */ s32 mSideOffset;
    /* 0c */ s32 mEndDistance;
    /* 10 */ s32 mStartDistance;
    /* 14 */ s16 mAngle;
    /* 16 */ u8 mLayer;
};

// AngleLine: end points are the owner position plus mOffset, moved along mAngle and across it by mSideOffset.
class AngleLine : public PointLine {
public:
    AngleLine();
    virtual void RefreshPointsFromOwner();
    virtual ~AngleLine() {}
    void SetDistancesAndLength(s32 startDistance, s32 endDistance);
    void SetStartDistanceAndLength(s32 startDistance);
    void SetEndDistanceAndLength(s32 endDistance);
    void SetScaledSideOffset(s32 offset, s32 scale);
    void SetupFromRecord(WorldObject *owner, AngleLineRecord *record, const Vector *scale);
    void SetupFromArgs(WorldObject *owner, s32 offsetHorizontal, s32 offsetVertical, s32 sideOffset, s32 endDistance,
                       s32 startDistance, s16 angle, u8 layer, const Vector *scale);

    /* 0x58 */ PlaneVector mOffset;
    /* 0x64 */ s32 mSideOffset;
    /* 0x68 */ s32 mEndDistance;
    /* 0x6c */ s32 mStartDistance;
};

// TwoPointLine: end points are the owner position plus mLeftOffset and mRightOffset; the angle comes from them.
class TwoPointLine : public PointLine {
public:
    TwoPointLine();
    virtual void RefreshPointsFromOwner();
    virtual ~TwoPointLine() {}
    void SortCoordinatesLeftToRight(s32 firstHorizontal, s32 firstVertical, s32 secondHorizontal, s32 secondVertical);
    void SortPointsLeftToRight(PlaneVector firstPoint, PlaneVector secondPoint);
    void SetupFromArgs(WorldObject *owner, s32 firstHorizontal, s32 firstVertical, s32 secondHorizontal,
                       s32 secondVertical);
    void SetupFromPoints(WorldObject *owner, PlaneVector *firstPoint, PlaneVector *secondPoint);

    /* 0x58 */ PlaneVector mLeftOffset;
    /* 0x64 */ PlaneVector mRightOffset;
};

// ThreePartLine: left and right end offsets plus two inner points placed from the left end by the inner offsets.
class ThreePartLine : public PointLine {
public:
    ThreePartLine();
    virtual ~ThreePartLine() {}
    virtual void RefreshPointsFromOwner();
    virtual void func_v4();
    void SortPointsLeftToRight(PlaneVector firstPoint, PlaneVector secondPoint);
    void SetupFromPoints(WorldObject *owner, PlaneVector *firstPoint, PlaneVector *secondPoint,
                         PlaneVector *firstInnerOffset, PlaneVector *secondInnerOffset);

    /* 0x58 */ PlaneVector mLeftOffset;
    /* 0x64 */ PlaneVector mRightOffset;
    /* 0x70 */ PlaneVector mFirstInnerPoint;
    /* 0x7c */ PlaneVector mSecondInnerPoint;
    /* 0x88 */ PlaneVector mFirstInnerOffset;
    /* 0x94 */ PlaneVector mSecondInnerOffset;
};

// CircleLine: end points on a circle of mRadius around mCenter, from mAngle - mStartAngleOffset for mAngleSpan.
class CircleLine : public PointLine {
public:
    CircleLine();
    virtual ~CircleLine() {}
    virtual void RefreshPointsFromOwner();
    virtual void CarryRidersAlongLine();
    virtual void func_v4();

    void SetupFromArgs(WorldObject *owner, s32 radius, s32 offsetHorizontal, s32 offsetVertical, s32 rotatingOffsetX,
                       s32 rotatingOffsetY, s16 angle, s32 startAngleOffset, s32 angleExtent, u8 j);

    /* 0x58 */ PlaneVector mOffset;
    /* 0x64 */ PlaneVector mCenter;
    /* 0x70 */ PlaneVector mRotatingOffset;
    /* 0x7c */ s32 mRadius;
    /* 0x80 */ s32 mStartAngleOffset;
    /* 0x84 */ s32 mAngleSpan;
    /* 0x88 */ s16 mPrevAngle;
    /* 0x8a */ u8 mUnk_8a;
    /* 0x8b */ u8 mUnk_8b;
};

class BandPoint {
public:
    BandPoint();
    ~BandPoint() {}

    /* 0x0 */ PlaneVector mPos;
    /* 0xc */ s32 mDistance;
};

class EmptyLinkList : public LinkList {
public:
    EmptyLinkList();
};

#define OBJECT_ID_LIST_MASK 7

// ObjectIdList: one of eight lists of object links, picked by object id & 7 (the array gObjectIdLists).
class ObjectIdList : public EmptyLinkList {
public:
    ObjectIdList();
};

struct EntryTableRow {
    /* 00 */ OamSourceEntry *mEntries;
    /* 04 */ s32 mFrameCount;
    /* 08 */ u32 mUnk_08;
};

struct EntryTable {
    /* 00 */ EntryTableRow *mTable;
    /* 04 */ s32 mTableCount;
};

// EntryTableAnimation: steps the rows of an EntryTable by frame count and adds the current row's entries to OAM.
class EntryTableAnimation {
public:
    void AddCurrentRowSubOamEntries(s32 anchorColumn, s32 anchorRow, s32 flags, u8 addend, u8 listRecordIndex,
                                    PlaneVector *scale, u16 angle, RotationCenter *rotationCenter, u8 stopBits);
    void AddCurrentRowMainOamEntries(s32 anchorColumn, s32 anchorRow, u8 flags, u8 addend, u8 listRecordIndex,
                                     PlaneVector *scale, u16 angle, RotationCenter *rotationCenter, u8 optionBits);
    s32 AdvanceEntryTable();
    void SetupEntryTable(EntryTable *tables, s32 choice, u8 flags, s32 rate, u16 startIndex);

    /* 0x00 */ EntryTableRow *mTable;
    /* 0x04 */ s32 mTableChoice;
    /* 0x08 */ s32 mEntryRemaining;
    /* 0x0c */ s32 mEntryRemainingPerCall;
    /* 0x10 */ u16 mTableIndex;
    /* 0x12 */ u16 mTableCount;
    /* 0x14 */ u8 mFlags;
};

// ValueExchange: registers four buffers with a callback in the receive table and pushes a value on the send queue.
class ValueExchange {
public:
    ValueExchange();
    virtual ~ValueExchange();
    BOOL TrySendValue(s32 *valuePtr);
    void SetupBuffersAndHandler(u8 bufferSize, void (*receiveFunc)(s32, ValueExchangeScreen *), void *userData);

    /* 0x04 */ u8 *mParticipantBuffers[4];
    /* 0x14 */ u8 mHandlerIndex;
    /* 0x15 */ u8 mMessageSize;
    /* 0x16 */ u8 mIsRegistered;
    /* 0x17 */ u8 pad_17;
};

class SubScreenAnimation;
typedef void (SubScreenAnimation::*SubScreenAnimationFn)();

class SubScreenAnimation {
public:
    void DrawTarget();
    void DrawSecondMarker();
    void AdvanceLeave();
    void EnterLeaveState();
    void AdvanceSecondPulse();
    void EnterSecondPulseState();
    void AdvanceSecondApproach();
    void EnterSecondApproachState();
    void DrawFirstMarker();
    void AdvanceFirstPulse();
    void EnterFirstPulseState();
    void AdvanceFirstApproach();
    void ResetAnimation();
    void DrawSubScreen();
    void UpdateSubScreen();
    void LoadSubScreen();

    /* 0x00 */ void (SubScreenAnimation::*mHandlerFunc)();
    /* 0x08 */ void (SubScreenAnimation::*mDrawFunc)();
    /* 0x10 */ EntryTableAnimation mTargetAnimation;
    /* 0x28 */ EntryTableAnimation mSecondMarkerAnimation;
    /* 0x40 */ s16 mTargetPosX;
    /* 0x42 */ s16 mTargetPosY;
    /* 0x44 */ s16 mMarkerStartPosX;
    /* 0x46 */ s16 mMarkerStartPosY;
    /* 0x48 */ s16 mSecondMarkerPosX;
    /* 0x4a */ s16 mSecondMarkerPosY;
    /* 0x4c */ s16 mFirstMarkerPosX;
    /* 0x4e */ s16 mFirstMarkerPosY;
    /* 0x50 */ s16 mSecondPartPosX;
    /* 0x52 */ s16 mSecondPartPosY;
    /* 0x54 */ s16 mFirstPartPosX;
    /* 0x56 */ s16 mFirstPartPosY;
    /* 0x58 */ BOOL mIsFirstMarkerShown;
    /* 0x5c */ s32 mPulseCount;
    /* 0x60 */ s32 mPulseFrames;
    /* 0x64 */ s32 mTargetScale;
    /* 0x68 */ s32 mUnk_68;
    /* 0x6c */ s32 mLevel;
    /* 0x70 */ s32 mRoundCount;
    /* 0x74 */ s32 mTimer;
    /* 0x78 */ s32 mBlinkTimer;
    /* 0x7c */ u8 mPaletteOffset;
    /* 0x7d */ u8 pad_7d[3];
};

class ScreenTransitionProcess : public EndOnFailedCreateProcess {
public:
    ScreenTransitionProcess();
    virtual ~ScreenTransitionProcess();
    virtual BOOL TryPassCreateGate();
    virtual void ProcessCreateResult(s32 createResult);
    virtual BOOL TryPassDeleteGate();
    virtual void ProcessDeleteResult(s32 deleteResult);
    virtual BOOL TryPassExecuteGate();
    virtual void ProcessExecuteResult(s32 executeResult);
    virtual s32 TryPassDrawGate();
    virtual void ProcessDrawResult(s32 drawResult);

    /* 5c */ u32 mLinkLevelTileIndex;
    /* 60 */ u32 mObjPaletteIndex;
};

#define VALUE_EXCHANGE_STATE_START_CALLBACK 0
#define VALUE_EXCHANGE_STATE_UNTIL_CALLBACK_DONE 1
#define VALUE_EXCHANGE_STATE_SEND_VALUE 2
#define VALUE_EXCHANGE_STATE_UNTIL_ALL_RECEIVED 3
#define VALUE_EXCHANGE_STATE_UNTIL_ALL_SYNCED 4
#define VALUE_EXCHANGE_STATE_FADE_OUT_REQUESTED 5

class ValueExchangeScreen : public ScreenTransitionProcess {
public:
    ValueExchangeScreen() {}
    virtual ~ValueExchangeScreen() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    void ReceiveSlotValue(s32 slotIndex);
    void SetupMainAndSubScreens();

    /* 0x64 */ SubScreenAnimation mSubScreenAnimation;
    /* 0xe4 */ ValueExchange mValueExchange;
    /* 0xfc */ s32 mState;
// Calls since create or since state 0 ended; the limits 900 and 0x1518 set bit 0x8000 of gStatusBits.
    /* 0x100 */ s32 mElapsedFrames;
// One bit per slot whose value arrived; state 3 goes on when bits 0 and 1 are set.
    /* 0x104 */ u8 mReceivedMask;
    /* 0x105 */ u8 pad_105[3];
};

void *operator new(unsigned long size);
inline void *operator new(unsigned long size, void *address) {
    return address;
}
void operator delete(void *memory);

int main(void);
void ReceiveSlotValueWrapper(s32 slotIndex, ValueExchangeScreen *screen);
void RunStartupThenLoadOverlays(s32 unusedArgument);
void LoadOverlaysArchivesAndSoundGroup(s32 unusedArgument);
Process *CreateValueExchangeScreen(void);
