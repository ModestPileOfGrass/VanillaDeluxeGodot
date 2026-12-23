#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov000/reactive_object.h"

struct TileBoundsRecord;

struct ProcessKindRecord;

class Wiggler;

typedef BOOL (Wiggler::*WigglerFn)();

struct SegmentColliderRow {
    /* 00 */ s32 mOffsetX;
    /* 04 */ s32 mOffsetY;
    /* 08 */ s32 mHalfWidth;
    /* 0c */ s32 mHalfHeight;
};

class WigglerTexturePatternAnimation : public AnimationHolderBase {
public:
    WigglerTexturePatternAnimation();
    virtual ~WigglerTexturePatternAnimation();
    /* 18 */ u8 pad_18[8];
};

class Collider;

// Wiggler: five of its loaded files carry the stem hanachan (hana is Japanese for flower, chan an affectionate suffix).
class Wiggler : public ReactiveObject {
public:
    Wiggler() {}
    virtual ~Wiggler() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL IsOutsideView();
    virtual BOOL AdvanceDefeatedFlightState();
    virtual BOOL AdvanceSoundStartedFlightState();
    virtual void AdvanceVisualsAfterMove();
    virtual void UpdateScalePulse();
    virtual s32 ReactToHazard();
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToGiantContact();
    virtual void ReactToGroundPoundDive();
    virtual void ResolveEnemyContact(Collider *collider, ReactiveObject *other);
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *other);
    virtual void StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                     u8 unreadValue);
    virtual void StartDefeatedFlightWithSound(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration);
    void UpdateSegments();
    void AdvanceSegmentIndices();
    void UpdateSegmentHeights();
    void UpdateSegmentPositions();
    void UpdateSegmentAnimations();
    void UpdateSegmentAnglesZ();
    BOOL AdvanceReverse();
    BOOL AdvanceAfterStomp();
    BOOL AdvanceFlipBack();
    BOOL AdvanceFlipOver();
    BOOL AdvanceMoveAlongGround();
    void AdvanceCurrentFunc();
    BOOL SetCurrentFunc(WigglerFn newFunc);

    /* 3f4 */ u32 mEmitterHandle;
    /* 3f8 */ s32 mAnimationSpeed;
    /* 3fc */ u8 mAnimationRingIndex;
    /* 3fd */ u8 mAngleRingIndex;
    /* 3fe */ u8 mHeightRingIndex;
    /* 3ff */ u8 mStateCounter;
    /* 400 */ u8 mReverseTimer;
    /* 401 */ u8 mIsOnGround;
    /* 402 */ u8 mSpeedLevel;
    /* 403 */ u8 mHiddenSegmentMask;
    /* 404 */ u8 mIsPulsing;
    /* 405 */ s8 mCurrentFuncStep;
    /* 406 */ u8 pad_406[2];
    /* 408 */ WigglerFn mCurrentFunc;
    /* 410 */ ColliderParams mColliderParams;
    /* 42c */ TileContact mSegmentContact;
    /* 4e4 */ FixedTileBoundsRecord mSegmentSpanBounds;
    /* 4f4 */ Vector mPositionRing[120];
    /* c74 */ s32 mHeightRing[120];
    /* e54 */ s16 mAngleYRing[120];
    /* f44 */ s16 mAngleZRing[31];
    /* f82 */ u8 pad_f82[2];
    /* f84 */ ModelRenderAnimation mSegmentModels[5];
    /* 12cc */ WigglerTexturePatternAnimation mTexturePatternAnimations[5];
    /* 136c */ Vector mSegmentPositions[5];
    /* 13bc */ s16 mSegmentAnglesY[5];
    /* 13c6 */ s16 mSegmentAnglesZ[5];
    /* 13d0 */ Collider mSegmentColliders[5];
    /* 1740 */ s32 mAnimationFrameRing[16];
    /* 1780 */ s32 mAnimationIndexRing[16];
    /* 17c0 */ u8 mSegmentRingIndices[5];
    /* 17c5 */ u8 pad_17c5[3];
};

extern const s16 gReverseAngleSteps[2];

extern const s16 gFacingAnglesY[2];

extern const s16 gMoveSpeeds[2][2];

extern const s32 gDrawCenterOffsets[2];

extern const TileBoundsRecord gZeroTileBounds;

extern const FixedTileBoundsRecord gSegmentSpanBounds;

extern const u32 gWigglerModelFileIds[5];

extern const u32 gAnimationFileIds[5];

extern const u32 gTexturePatternAnimationFileIds[5];

extern const s32 gTileBoundsBySize[2][3];

extern const ColliderParams gWigglerColliderParams;

extern const s32 gSegmentSpacings[2][5];

extern const SegmentColliderRow gSegmentColliderRows[5];

extern ProcessKindRecord gWigglerRecord;

class Process;

BOOL LoadWigglerFiles(void);

Process *CreateWiggler(void);
