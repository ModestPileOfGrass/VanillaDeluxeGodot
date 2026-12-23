#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct BoundsRecord;

struct ProcessKindRecord;

class Process;

class Collider;

s8 GetDirectionFromCreationParam(u32 directionBits);

BOOL LoadBurner1x3Files(void);

Process *CreateBurner1x3(void);

void Burner1x3ContactCallback(Collider *firstCollider, Collider *secondCollider);

extern ProcessKindRecord gBurner1x3Record;

class Burner1x3;

typedef BOOL (Burner1x3::*Burner1x3Fn)(s32);

struct BurnerOffset {
    /* 00 */ s32 mOffsetX;
    /* 04 */ s32 mOffsetY;
    /* 08 */ s32 mOffsetZ;
};

extern const s16 gBurner1x3AngleZByDirection[];
extern const s16 gBurner1x3FireCannonAngleZ[];
extern const BoundsRecord gBurner1x3BoundsRecord;
extern const BurnerOffset gBurner1x3OffsetByDirection[];
extern const ColliderParams gBurner1x3ColliderParams[];

// Burner1x3: burner1x3 is the start of the stem of the file /enemy/burner1x3_right.nsbmd this object loads.
class Burner1x3 : public ReactiveObject {
public:
    Burner1x3();
    virtual ~Burner1x3();
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceAnimationAndSound(s32 funcArgument);
    void AdvanceCurrentFuncOrDefault(s32 funcArgument);
    BOOL SetCurrentFunc(Burner1x3Fn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRender mBurner1x3RightNsbmd;
    /* 484 */ ModelRender mFireCannonNsbmd;
    /* 514 */ AnimationHolder mBurnerAllNsbta;
    /* 540 */ Vector mFireCannonScale;
    /* 550 */ Rotation mFireCannonRotation;
    /* 55c */ Bounds mBounds;
    /* 5c8 */ Burner1x3Fn mCurrentFunc;
    /* 5d0 */ Burner1x3Fn mPrevFunc;
    /* 5d8 */ u8 pad_5d8[0x10];
    /* 5e8 */ s8 mCurrentFuncStep;
    /* 5e9 */ s8 mDirection;
    /* 5ea */ u8 pad_5ea[2];
};
