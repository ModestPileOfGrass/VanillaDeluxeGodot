#pragma once

#include "types.h"

class PlaneVector;

#define BACKGROUND_ENTRY_SCREEN_INDEX_NONE 0xffff
#define BACKGROUND_ENTRY_SCREEN_INDEX_MIRROR 0xff00
#define BACKGROUND_ENTRY_VERTICAL_MODE_NONE 0xffff
#define BACKGROUND_ENTRY_VERTICAL_MODE_OFFSET 0x10
#define COURSE_ENTRY_CONTAINING_RECT_ID_NONE 255
// Values of CourseEntry::mEntranceType.
#define COURSE_ENTRY_TYPE_EXIT_PIPE_UP 3
#define COURSE_ENTRY_TYPE_EXIT_PIPE_DOWN 4
#define COURSE_ENTRY_TYPE_EXIT_PIPE_LEFT 5
#define COURSE_ENTRY_TYPE_EXIT_PIPE_RIGHT 6
#define COURSE_ENTRY_TYPE_EXIT_WITHOUT_DOOR 14
#define COURSE_ENTRY_TYPE_EXIT_SECOND_DOOR 15
#define COURSE_ENTRY_TYPE_EXIT_PIPE_UP_SHORT 16
#define COURSE_ENTRY_TYPE_EXIT_PIPE_DOWN_SHORT 17
#define COURSE_ENTRY_TYPE_EXIT_PIPE_LEFT_SHORT 18
#define COURSE_ENTRY_TYPE_EXIT_PIPE_RIGHT_SHORT 19

struct BackgroundEntry {
    /* 00 */ u16 mBackgroundId;
    /* 02 */ u16 mScreenIndex;
    /* 04 */ u16 mPaletteIndex;
    /* 06 */ u8 pad_06[4];
    /* 0a */ u16 mHorizontalMode;
    /* 0c */ u16 mVerticalMode;
    /* 0e */ u16 mVerticalOffset;
    /* 10 */ u8 pad_10[4];
};

struct CourseEntry {
    /* 00 */ u16 mPosX;
    /* 02 */ u16 mPosY;
    /* 04 */ u16 mUnk_04;
    /* 06 */ u16 mUnk_06;
    /* 08 */ u8 mEntryId;
    /* 09 */ u8 mItemNumber;
    /* 0a */ u8 mSubgroupNumber;
    /* 0b */ u8 mGroupNumber;
    /* 0c */ u8 mDestinationEntryId;
    /* 0d */ u8 mZoom;
    /* 0e */ u8 mEntranceType;
    /* 0f */ u8 mFlags;
    /* 10 */ u8 mUnk_10;
    /* 11 */ u8 mUnreadSlotEntryHandle;
    /* 12 */ u8 mContainingRectId;
    /* 13 */ u8 mNextCourseNumber;
};

struct OverlapPoint {
    /* 00 */ s16 x;
    /* 02 */ s16 y;
    inline OverlapPoint() {}
    inline OverlapPoint(const OverlapPoint &o) {
        x = o.x;
        y = o.y;
    }
    inline ~OverlapPoint() {}
};

struct Rect {
    /* 00 */ u16 mLeft;
    /* 02 */ u16 mTop;
    /* 04 */ u16 mWidth;
    /* 06 */ u16 mHeight;
};

struct RectRecord : Rect {
    /* 08 */ u8 mId;
    /* 09 */ u8 mFollowRecordId;
    /* 0a */ u8 mSeqId;
    /* 0b */ u8 mBg1BackgroundId;
    /* 0c */ u8 mBg2BackgroundId;
    /* 0d */ u8 mBg3BackgroundId;
    /* 0e */ u8 mLightTableIndex;
    /* 0f */ u8 mPathId;
};

class Vector;

class SmoothedValue {
public:
    s32 AdvanceFractionToTarget(s32 target, s32 fraction, s32 maxStep, s32 minStep);
    s32 AdvanceSpringToTarget(s32 target, s32 forceRetarget);
    void Reset(s32 pullFraction, s32 slowdownFraction, s32 startValue, s32 maxSpeed);

    /* 00 */ s32 mValue;
    /* 04 */ s32 mTarget;
    /* 08 */ s32 mSpeedPerCall;
    /* 0c */ s32 mMaxSpeed;
    /* 10 */ s32 mSlowdownPerCall;
    /* 14 */ s32 mPullFraction;
    /* 18 */ s32 mSlowdownFraction;
    /* 1c */ u16 mRecomputesRemaining;
    /* 1e */ u8 mRecomputePending;
    /* 1f */ u8 mReached;
};

extern u64 gFlags;
extern u8 gFlagTimerBits[64];
extern s32 gFlagTimers[64];
extern u8 gSlotCopiedFlags[4];
extern u8 gSlotEntryIds[];
extern CourseEntry *gSlotEntries[];
extern PlaneVector gSlotPositions[];
extern CourseEntry gSlotPositionEntries[];

extern "C" {
s32 ClampZoom(s32 zoom);
}

RectRecord *FindRectById(u32 rectId, s32 *out);
u8 GetContainingRectId(Vector *position);
Vector ComputeEntryPositionAndSetSlotBit(u32 entryId, s32 slot);

void UpdateFlagTimers(void);
void ApplyPendingFlagTimers(void);
void ClearFlagRangesAndStoreCourseValue(s32 storeWholeHalfword);
void ClearFlagsAndTimers(void);
void SetSlotPositionAndCopyFlag(s32 slot, s32 positionX, s32 positionY);
void ToggleSeqIdOverride(void);
void ClearSeqIdOverride(void);
s32 GetSlotSeqId(s32 slot);
u16 GetSlotRectRight(s32 slot);
u16 GetSlotRectLeft(s32 slot);
u16 GetSlotRectBottom(s32 slot);
u16 GetSlotRectTop(s32 slot);
void SetupSlotEntryAtPosition(s32 positionX, s32 positionY, s32 slot, u8 entranceType, s32 flagBits, u8 rectId);
void SetSlotEntryById(s32 entryId, s32 slot);
s32 GetEntryIndexById(s32 entryId);
s32 GetEntryCount(void);
CourseEntry *GetEntryById(s32 entryId);
CourseEntry *GetEntries(void);
s32 ComputeEntryZoom(s32 entryId);
u8 LookupEntryEntranceTypeValue(s32 entryId);
Vector SetSlotEntryAndComputePosition(s32 slot);

extern s32 gSeqIdOverride;
extern u8 gEntranceTypeValues[24];
extern u8 gSlotSkipFlagMasks[4];
