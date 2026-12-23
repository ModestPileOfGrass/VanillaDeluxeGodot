#pragma once

#include "types.h"
#include "ov010/animated_model_object.h"

class SlotPlayer;
class WorldObject;

struct ProcessKindRecord;

extern ProcessKindRecord gMorayRecord;
extern ProcessKindRecord gMorayBigRecord;

class Process;

BOOL LoadMorayFiles();

Process *CreateMorayBig();

Process *CreateMoray();

class Collider;

class Moray;

typedef BOOL (Moray::*MorayFn)();

class Moray : public AnimatedModelObject {
public:
    Moray();
    virtual ~Moray();
    virtual s32 TryInitOnCreate();
    void InitColliderOffsetsAndStartValues();
    void InitBigMorayLayout(u32 params, u32 boundToRect);
    virtual s32 Release();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL IsOutsideView();
    virtual BOOL AdvanceDefeatedFlightState();
    virtual s32 ReactToHazard();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToGiantContact();
    virtual void ReactToBlueShellSlide();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    virtual void NotifyBeforeDraw();
    virtual void RefreshNodePositionsAfterDraw();
    BOOL AdvanceStrike();
    BOOL AdvanceUntilPlayerNear();
    BOOL AdvanceChasePlayer();
    BOOL AdvanceUntilPlayerInRect();
    BOOL AdvanceMoveAcross();
    void StartSoundAtFrame();
    BOOL IsObjectInRectBounds(WorldObject *object, u8 rectId);
    BOOL TryWrapToHomePos();
    void FlipAtViewEdge(s32 slot);
    BOOL IsBeyondViewEdge(s32 slot);
    void RefreshBodyColliders();
    void RefreshSegmentBounds(Vector *firstNode, Vector *secondNode, s32 firstNodeMarginPlus, s32 firstNodeMarginMinus,
                              s32 secondNodeMarginPlus, s32 secondNodeMarginMinus);
    void RefreshColliderBounds();
    void KnockBackCurrentPlayer();
    void StartDefeatedFlight();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(MorayFn newFunc);

    /* 4bc */ FixedTileBoundsRecord mTileBoundsRecord;
    /* 4cc */ Collider mFirstPartCollider;
    /* 57c */ Collider mSecondPartCollider;
    /* 62c */ Collider mThirdPartCollider;
    /* 6dc */ Collider mFourthPartCollider;
    /* 78c */ Collider mFifthPartCollider;
    /* 83c */ Collider mSixthPartCollider;
    /* 8ec */ Collider mFirstSegmentCollider;
    /* 99c */ Collider mSecondSegmentCollider;
    /* a4c */ Collider mThirdSegmentCollider;
    /* afc */ Collider mFourthSegmentCollider;
    /* bac */ Collider mFifthSegmentCollider;
    /* c5c */ u8 pad_c5c[0x10];
    /* c6c */ s32 mColliderOffsetX;
    /* c70 */ s32 mColliderOffsetY;
    /* c74 */ s32 mColliderHalfWidth;
    /* c78 */ s32 mColliderHalfHeight;
    /* c7c */ s32 mFirstPartOffsetX;
    /* c80 */ s32 mFirstPartOffsetY;
    /* c84 */ s32 mFirstPartHalfWidth;
    /* c88 */ s32 mFirstPartHalfHeight;
    /* c8c */ s32 mSecondPartOffsetX;
    /* c90 */ s32 mSecondPartOffsetY;
    /* c94 */ s32 mSecondPartHalfWidth;
    /* c98 */ s32 mSecondPartHalfHeight;
    /* c9c */ s32 mThirdPartOffsetX;
    /* ca0 */ s32 mThirdPartOffsetY;
    /* ca4 */ s32 mThirdPartHalfWidth;
    /* ca8 */ s32 mThirdPartHalfHeight;
    /* cac */ s32 mFourthPartOffsetX;
    /* cb0 */ s32 mFourthPartOffsetY;
    /* cb4 */ s32 mFourthPartHalfWidth;
    /* cb8 */ s32 mFourthPartHalfHeight;
    /* cbc */ s32 mFifthPartOffsetX;
    /* cc0 */ s32 mFifthPartOffsetY;
    /* cc4 */ s32 mFifthPartHalfWidth;
    /* cc8 */ s32 mFifthPartHalfHeight;
    /* ccc */ s32 mSixthPartOffsetX;
    /* cd0 */ s32 mSixthPartOffsetY;
    /* cd4 */ s32 mSixthPartHalfWidth;
    /* cd8 */ s32 mSixthPartHalfHeight;
    /* cdc */ u8 pad_cdc[0x10];
    /* cec */ s32 mSegmentOffsetX;
    /* cf0 */ s32 mSegmentOffsetY;
    /* cf4 */ s32 mSegmentHalfWidth;
    /* cf8 */ s32 mSegmentHalfHeight;
    /* cfc */ SlotPlayer *mNearestPlayer;
    /* d00 */ MorayFn mCurrentFunc;
    /* d08 */ s32 mSegmentFirstEdgeStartOffset;
    /* d0c */ s32 mSegmentSecondEdgeStartOffset;
    /* d10 */ s32 mSegmentFirstEdgeEndOffset;
    /* d14 */ s32 mSegmentSecondEdgeEndOffset;
    /* d18 */ Vector mUnk_d18;
    /* d28 */ Vector mFirstPartPos;
    /* d38 */ Vector mSecondPartPos;
    /* d48 */ Vector mThirdPartPos;
    /* d58 */ Vector mStrikeNodePos;
    /* d68 */ Vector mFourthPartPos;
    /* d78 */ Vector mFifthPartPos;
    /* d88 */ Vector mSixthPartPos;
    /* d98 */ Vector mSecondChainPos;
    /* da8 */ Vector mThirdChainPos;
    /* db8 */ Vector mFourthChainPos;
    /* dc8 */ Vector mFifthChainPos;
    /* dd8 */ Vector mSixthChainPos;
    /* de8 */ Vector mFirstChainPos;
    /* df8 */ s32 mHalfWidthExtra;
    /* dfc */ s32 mHomePosX;
    /* e00 */ s32 mOffsetXPerRotation;
    /* e04 */ s32 mHalfWidthPerRotation;
    /* e08 */ s32 mUnk_e08;
    /* e0c */ s32 mLastSoundFrame;
    /* e10 */ s32 mOutsideEndBounds;
    /* e14 */ s32 mSpeedKind;
    /* e18 */ s32 mHasPartColliders;
    /* e1c */ s32 mKind;
    /* e20 */ u16 mUnk_e20;
    /* e22 */ u16 mNearestPlayerTimer;
    /* e24 */ u8 mBoundToRect;
    /* e25 */ u8 mRectId;
    /* e26 */ u8 pad_e26;
    /* e27 */ s8 mCurrentFuncStep;
};

class MorayBig : public Moray {
public:
    MorayBig() {}
    virtual ~MorayBig() {}
};

extern const s16 gMorayRotationByFacing[2];
extern const s32 gMorayOffsetXByFacing[2];
extern const s32 gMorayTileBoundsThirdByFacing[2];
extern const s32 gMorayStartOffsetX[2];
extern const ColliderParams gMorayColliderParams;
extern const s32 gMorayColliderOffsetXByFacing[2];
extern const s32 gMorayDefeatVelocityX[2];
extern const s32 gMorayFarVelocitySpeedKindZero[2];
extern const s32 gMorayFarVelocitySpeedKindOther[2];
extern const s32 gMorayNearVelocitySpeedKindZero[2];
extern const s32 gMorayNearVelocitySpeedKindOther[2];
extern const s32 gMorayChaseVelocitySpeedKindZero[2];
extern const s32 gMorayChaseVelocitySpeedKindOther[2];
extern const s32 gMorayMoveVelocity[2];
extern const s32 gMorayKnockBackSpeed[2];
