#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct BoundsRecord;

struct ProcessKindRecord;

class Process;

class Collider;

s8 GetBurner1x6DirectionFromCreationParam(u32 initWord);

BOOL LoadBurner1x6Files(void);

Process *CreateBurner1x6(void);

void Burner1x6ContactCallback(Collider *ownCollider, Collider *otherCollider);

extern ProcessKindRecord gBurner1x6Record;

class Burner1x6;

typedef BOOL (Burner1x6::*Burner1x6Fn)(s32);

struct Burner1x6Offset {
    /* 00 */ s32 mOffsetX;
    /* 04 */ s32 mOffsetY;
    /* 08 */ s32 mOffsetZ;
};

extern const s16 gBurner1x6AngleZByDirection[];
extern const s16 gFireCannonAngleZByDirection[];
extern const s16 gBurner1x6EmitterDirections[][3];
extern const BoundsRecord gBurner1x6BoundsRecord;
extern const Burner1x6Offset gBurner1x6OffsetByDirection[];
extern const ColliderParams gBurner1x6ColliderParams[];

#define BURNER_1X6_DIRECTION_RIGHT 0

#define BURNER_1X6_DIRECTION_LEFT 1

#define BURNER_1X6_DIRECTION_UP 2

#define BURNER_1X6_DIRECTION_DOWN 3

// Burner1x6: burner1x6 is the start of the stem of the file /enemy/burner1x6_right.nsbmd this object loads.
class Burner1x6 : public ReactiveObject {
public:
    Burner1x6();
    virtual ~Burner1x6();
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void UpdateColliderDown();
    void UpdateColliderUp();
    void UpdateColliderLeft();
    void UpdateColliderRight();
    BOOL AdvanceBurnerShown(s32 funcArgument);
    BOOL AdvanceBurnerHidden(s32 funcArgument);
    void AdvanceCurrentFuncOrDefault(s32 funcArgument);
    BOOL SetCurrentFunc(Burner1x6Fn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRender mBurner1x6RightNsbmd;
    /* 484 */ ModelRender mFireCannonNsbmd;
    /* 514 */ AnimationHolder mBurnerAllNsbta;
    /* 540 */ Vector mFireCannonScale;
    /* 550 */ Rotation mFireCannonRotation;
    /* 55c */ s16 mEmitterDirection[3];
    /* 562 */ u8 pad_562[2];
    /* 564 */ Bounds mBounds;
    /* 5d0 */ Burner1x6Fn mCurrentFunc;
    /* 5d8 */ Burner1x6Fn mPrevFunc;
    /* 5e0 */ s32 mUnk_5e0;
    /* 5e4 */ u32 mEmitterHandle;
    /* 5e8 */ s16 mTimer;
    /* 5ea */ u8 pad_5ea[6];
    /* 5f0 */ s8 mCurrentFuncStep;
    /* 5f1 */ s8 mDirection;
    /* 5f2 */ u8 pad_5f2[2];
};
