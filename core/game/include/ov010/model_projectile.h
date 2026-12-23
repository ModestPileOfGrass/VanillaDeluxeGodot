#pragma once

#include "types.h"
#include "main/file_slot.h"

class LineAttachment;

class Collider;

class TileContact;

struct BoundsRect;

struct ColliderParams;

class Vector;

class Rotation;

void ReleaseKindModelsInPool(void);

void AddModelProjectileWithRotation(s32 kind, Vector *startPos, s32 startValue, s32 initValue, Vector *scale,
                                    Rotation *rotation);

BOOL AddModelProjectileWithDirection(s32 kind, Vector *startPos, s32 startValue, u8 direction, Vector *scale);

void UpdateModelProjectilePool(void);
void DrawModelProjectilePool(void);
void InitKindModelsInPool(void);

extern const s32 gFirstKindVelocityYPerCall[2];
extern const s32 gFirstKindVelocityYLimits[2];
extern const s32 gFirstKindVelocityXs[2];
extern const s32 gFirstKindVelocityXPerCall[2];
extern const s32 gFirstKindVelocityXStages[2];
extern const BoundsRect gFirstKindBoundsRect;
extern const ColliderParams gFirstKindAngle0To4000Params;
extern const ColliderParams gFirstKindAngleBelowMinus4000Params;
extern const ColliderParams gFirstKindAngleMinus4000To0Params;
extern const ColliderParams gFirstKindAngleAbove4000Params;
extern LineAttachment gModelProjectilePlacement;
extern TileContact gModelProjectileContact;

class ModelProjectile;

class Heap;

extern Collider gModelProjectileCollider;

typedef BOOL (ModelProjectile::*ModelProjectileFn)();

extern ModelProjectileFn gKindSetupTable[];

class ModelProjectile {
public:
    ModelProjectile();
    virtual ~ModelProjectile();
    void UpdatePos();
    void UpdateVelocityY();
    BOOL SetCurrentFunc(ModelProjectileFn newFunc);
    void Update();
    BOOL SetDrawFunc(ModelProjectileFn newFunc);
    void Draw();
    void RemoveFromPool();
    void DrawWithKindModelInPool();
    BOOL SetupWithRotation(s32 kind, Vector *startPos, s32 startValue, s32 initValue, Vector *scale,
                           Rotation *rotation);
    BOOL SetupWithDirection(s32 kind, Vector *startPos, s32 startValue, u8 direction, Vector *scale);
    BOOL ApplyFirstKindContact();
    BOOL AdvanceFirstKind();
    BOOL DrawKindModel();
    BOOL SetupFirstKind();
    BOOL ApplySecondKindContact();
    BOOL AdvanceSecondKind();
    BOOL DrawSecondKindModel();
    BOOL SetupSecondKind();
    BOOL ApplyThirdKindContact();
    BOOL AdvanceThirdKind();
    BOOL DrawKindModelAfterFirstCall();
    BOOL SetupThirdKind();
    s32 ClassifyContact();
    BOOL ApplyFourthKindContact();
    BOOL AdvanceFourthKind();
    BOOL DrawFourthKindModelAfterFirstCall();
    BOOL SetupFourthKind();
    BOOL ApplyFifthKindContact();
    BOOL AdvanceFifthKind();
    BOOL DrawFifthKindModelAfterFirstCall();
    BOOL SetupFifthKind();

    /* 04 */ ModelProjectileFn mDrawFunc;
    /* 0c */ ModelProjectileFn mCurrentFunc;
    /* 14 */ u8 pad_14[0x18];
    /* 2c */ Vector mPos;
    /* 3c */ Vector mVelocity;
    /* 4c */ Vector mScale;
    /* 5c */ Rotation mRotation;
    /* 68 */ u8 pad_68[8];
    /* 70 */ s32 mVelocityYLimit;
    /* 74 */ s32 mVelocityYPerCall;
    /* 78 */ u8 pad_78[4];
    /* 7c */ s32 mUnk_7c;
    /* 80 */ u8 pad_80[8];
    /* 88 */ s32 mUnk_88;
    /* 8c */ s32 mUnk_8c;
    /* 90 */ s32 mUnk_90;
    /* 94 */ u32 mVelocityYStage;
    /* 98 */ u32 mVelocityXStage;
    /* 9c */ s16 mRotationPerCall;
    /* 9e */ s16 mColliderEnabled;
    /* a0 */ u8 pad_a0[4];
    /* a4 */ u16 mTimer;
    /* a6 */ u16 mVelocityXTimer;
    /* a8 */ s8 mPresent;
    /* a9 */ s8 mKind;
    /* aa */ s8 mKindModelIndex;
    /* ab */ u8 mDirection;
    /* ac */ s32 mInitValue;
    /* b0 */ s8 mOwnerSlot;
    /* b1 */ s8 mDrawFuncStep;
    /* b2 */ s8 mCurrentFuncStep;
    /* b3 */ u8 mPosRectId;
};

class KindModel {
public:
    KindModel();
    virtual ~KindModel();
    virtual BOOL TryCreateModel();
    virtual void DrawProjectileModel(ModelProjectile *projectile);
    static void *operator new(unsigned long size);
};

class ModelProjectilePool {
public:
    ModelProjectilePool();
    virtual ~ModelProjectilePool();
    void ReleaseKindModels();
    void UpdateModelProjectiles();
    void DrawWithKindModel(ModelProjectile *projectile);
    void DrawModelProjectiles();
    BOOL AddWithRotation(s32 kind, Vector *startPos, s32 startValue, s32 initValue, Vector *scale, Rotation *rotation);
    BOOL AddWithDirection(s32 kind, Vector *startPos, s32 startValue, u8 direction, Vector *scale);
    BOOL InitKindModels();

    /* 0004 */ ModelProjectile mModelProjectiles[32];
    /* 1684 */ KindModel *mKindModels[5];
    /* 1698 */ Heap *mHeap;
};

extern ModelProjectilePool *gModelProjectilePool;
