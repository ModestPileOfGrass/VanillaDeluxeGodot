#pragma once
#include "types.h"
#include "ov000/reactive_object.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"

class WTurntable;

class SlotPlayer;

typedef void (WTurntable::*WTurntableFn)();

struct WTurntableCreationWord {
    u32 mUnk_00 : 4;
    u32 mUnk_04 : 4;
    u32 mUnk_08 : 4;
    u32 mUnk_0c : 4;
    u32 mUnk_10 : 4;
    u32 mFacingBits : 4;
    u32 mUnk_18 : 4;
    u32 mUnk_1c : 4;
};

union WTurntableCreationView {
    u32 mWord;
    WTurntableCreationWord mFields;
};

class WTurntable : public ReactiveObject {
public:
    WTurntable() {}
    virtual ~WTurntable() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void ComputeJointPos();
    void SetNodeCallback(NNSG3dSbcCallBackFunc nodeCallback);
    void SetCallbackUser(void *callbackUser);
    SlotPlayer *FindMatchingObject(s32 *outValue);
    s32 ComputeSineFactor(s32 amplitude, s32 angle);
    void AdvanceState();
    void SetState(s32 state);
    void AdvanceFindAfterObjectGone();
    void EnterFindAfterObjectGone();
    void AdvanceRotateNodesAndFlip();
    void EnterRotateNodesAndFlip();
    void AdvanceFindObject();
    void EnterFindObject();

    /* 3f4 */ ModelRender mWTurntableNsbmd;
    /* 484 */ AngleLine mLine;
    /* 4f4 */ Rotation mFirstNodeAngle;
    /* 500 */ Rotation mSecondNodeAngle;
    /* 50c */ Vector mJointPos;
    /* 51c */ u8 pad_51c[0xc];
    /* 528 */ SlotPlayer *mRider;
    /* 52c */ Vector mTargetPos;
    /* 53c */ Rotation mTargetAngle;
    /* 548 */ Vector mUnk_548[7];
    /* 5b8 */ WTurntableFn mStateFunc;
    /* 5c0 */ s32 mState;
    /* 5c4 */ s32 mEnterPending;
    /* 5c8 */ u8 pad_5c8[4];
    /* 5cc */ s32 mRiderDistance;
    /* 5d0 */ u16 mStep;
    /* 5d2 */ u16 mStepTimer;
    /* 5d4 */ s16 mWasRiderAbsent;
    /* 5d6 */ u16 mFlipTimer;
    /* 5d8 */ u8 pad_5d8[2];
    /* 5da */ s8 mRiderCarry;
    /* 5db */ u8 mUnk_5db;
};

extern const Vec3 gJointOffset;
extern const s16 gAnglePerFrameBySide[2];
extern s16 gAngleBySide[2];
extern WTurntableFn gStateAdvanceFuncs[];
extern WTurntableFn gStateEnterFuncs[];
