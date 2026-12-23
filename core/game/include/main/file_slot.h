#pragma once

#include "types.h"

#include "itcm/irq_wake.h"
#include "fixed_vector_math_4.h"

class Heap;

struct BoundsRect {
    /* 00 */ s32 mOffsetX;
    /* 04 */ s32 mOffsetY;
    /* 08 */ s32 mHalfWidth;
    /* 0c */ s32 mHalfHeight;
};

#define COURSE_TABLE_FLAG_SETS_SLOT_POWER 1
#define COURSE_TABLE_FLAG_PASSED_TO_SLOT_OBJECT 2
#define COURSE_TABLE_FLAG_SHORT_VIEW_PADDING 8
#define COURSE_TABLE_FLAG_WRAP 0x20

struct CourseTableRecord {
    /* 00 */ u8 mFirstEntryId;
    /* 01 */ u8 mSecondEntryId;
    /* 02 */ u16 mBits;
    /* 04 */ u16 mStartTime;
    /* 06 */ u16 mBg1CharFileIndex;
    /* 08 */ u8 pad_08[0x4];
    /* 0c */ u16 mFileAndHandlerTableIndex;
    /* 0e */ u16 mUnk_0e;
    /* 10 */ u8 pad_10[0x2];
    /* 12 */ u16 mBg3CharFileIndex;
    /* 14 */ u8 pad_14[0x4];
    /* 18 */ u16 mCourseFlags;
    /* 1a */ s16 mSoundGroupId;
    /* 1c */ u16 mStateDrawRow;
    /* 1e */ u16 mViewTopObjectCreatorMode;
};

extern const s16 gSlotDownHighNibbleValues[16];
extern s32 gViewTop[];
extern s32 gViewWidth[];
extern s32 gViewLeft[];

extern "C" {
void DC_StoreRange(const void *address, u32 size);
}

class FileSlot {
public:
    FileSlot();
    virtual ~FileSlot();
    void *LoadFile(u32 fileId, u32 loadMode);

    /* 04 */ u16 mUnk_04;
    /* 06 */ s16 mReferenceCount;
    /* 08 */ u16 mId;
    /* 0a */ u8 mCompressionMode;
    /* 0c */ u32 mSize;
    /* 10 */ Heap *mHeap;
    /* 14 */ void *mData;
};

extern FileSlot gAlternateFileSlots[128];
extern FileSlot gFileSlots[128];

class CopyableVec3 : public Vec3 {
public:
#if !__option(dont_inline)
    CopyableVec3() {}
    CopyableVec3(const Vec3 &a) {
        x = a.x;
        y = a.y;
        z = a.z;
    }
#endif
};

class Vector : public CopyableVec3 {
public:
#if __option(dont_inline)
    Vector();
#else
    Vector() {}
#endif
    s32 ApproachTarget(Vector *target, s32 fraction, s32 maxLength, s32 minLength);
    BOOL TryNormalize();
    Vector Normalize();
    Vector ComputeCrossProduct(const Vec3 &other);
    s32 ComputeDistanceTo(Vec3 *other);
    BOOL IsNotEqualTo(Vec3 *other);
    BOOL IsEqualTo(Vec3 *other);
    void MultiplyInPlace(s32 factor);
    Vector ComputeMultiplied(s32 factor);
    void SetComponents(s32 x, s32 y, s32 z) {
        this->x = x;
        this->y = y;
        this->z = z;
    }
    void operator+=(const Vec3 &b) {
        VEC_Add(this, &b, this);
    }
    void operator-=(const Vec3 &b) {
        VEC_Subtract(this, &b, this);
    }
    s32 ComputeDotProduct(const Vec3 &b) const {
        return VEC_DotProduct(this, &b);
    }
    s32 ComputeLength() {
        return VEC_Mag(this);
    }
    void RotateXZ(s32 angle);
    void RotateYZ(s32 angle);
    Vector SetToCrossProduct(Vec3 *firstVec, Vec3 *secondVec);
    Vector(s32 valueX, s32 valueY, s32 valueZ) {
        x = valueX;
        y = valueY;
        z = valueZ;
    }
    Vector(const Vector &a) {
        x = a.x;
        y = a.y;
        z = a.z;
    }
    Vector(const Vec3 &a) {
        x = a.x;
        y = a.y;
        z = a.z;
    }
#if !__option(dont_inline)
    Vector(const Vec3 *a) : CopyableVec3(*a) {}
#endif
    virtual ~Vector() {}
};

struct RotationAngles {
    /* 04 */ s16 mAngleX;
    /* 06 */ s16 mAngleY;
    /* 08 */ s16 mAngleZ;
};

class Rotation : public RotationAngles {
public:
    Rotation();
    virtual ~Rotation() {}
};

s32 AddCrossingRippleAndEmitters(Vector &pos, Vector *prevPos, s32 rippleAmplitudeIndex, BOOL startSpraySound);
BOOL TryFindTileTopBelow(Vector &pos, Vector *out);
void CreateCoinTileEmitter(Vector &pos, u32 tileValue);
void SetEndKpjrPos(Vector &position);
void CreateWithVelocityAtThis(Vector &pos, Vector *velocity);
BOOL AddKindThreeProjectile(Vector &pos, u8 direction);
BOOL AddDiagonalProjectile(Vector &pos, u8 direction, Vector *unusedPos);
void SetTranslateScaleAndAttr(Vector &pos, Vector *scale);
void SetTranslateScaleRotZAndAttr(Vector &pos, Vector *scale, u16 angle);
void SetTranslateScaleRotZTwoSidedAttr(Vector &pos, Vector *scale, u16 angle);
void UpdateSlotPositionsAndZoom(Vector &pos, u32 positionBits, u8 rectId);
void CreateEmittersAtThis(Vector &pos);
Process *TryCreateWYouganWithSound(Vector &pos, u8 rectId);
void AddMissile(Vector &pos, Vector *targetPosPtr, s32 playerIndex);
void StartBurstAtPos(Vector &pos);
Process *CreateKoopaJrObject(Vector &pos);

// TargetPath: steps a position to a target in mCallLimit calls and adds a y offset that peaks at the middle call.
class TargetPath {
public:
    TargetPath();
    ~TargetPath();
    BOOL AdvancePath(Vector *pos);
    void StartPath(Vector *target, Vector *source, s32 peakOffset, s32 callLimit);

    /* 00 */ Vector mTargetPos;
    /* 10 */ s32 mOffsetScale;
    /* 14 */ s32 mPeakOffset;
    /* 18 */ s32 mLastOffset;
    /* 1c */ s32 mSpeedPerCallX;
    /* 20 */ s32 mSpeedPerCallY;
    /* 24 */ s32 mCallLimit;
    /* 28 */ s32 mCallCount;
};

void MoveIndexByRightLeftRepeat(s32 *indexPtr, s32 count);
void MoveIndexByDownUpRepeat(s32 *indexPtr, s32 count);
BOOL TryFindDownParticipant(u32 *outParticipantIndex, u32 bitMask);
BOOL TryFindPressedParticipant(u32 *outParticipantIndex, u32 bitMask);
void UpdateDownPressedReleasedBits(u32 participantIndex, u32 downBits);
void UpdateInputAndRepeatBits(void);
u32 ReadInputBufferBits(s32 slotIndex);
void SetActionMasksByButtonLayout(u32 buttonLayout, u32 slotIndex);
BOOL UpdateSlotInputBits(void);
void InitSlotInput(void);
s32 ComputeViewCenterY(s32 slotIndex);
s32 ComputeViewCenterX(s32 slotIndex);
BOOL IsBoundsOutsideViewWrapped(const Vector *position, const BoundsRect *boundsRect, s32 slotIndex);
BOOL IsBoundsOutsideViewPlain(const Vector *position, const BoundsRect *boundsRect, s32 slotIndex);
BOOL IsBoundsOutsideView(const Vector *position, const BoundsRect *boundsRect, s8 slotIndex);
