#pragma once

#include "types.h"
#include "main/model_render.h"
#include "main/slot_players.h"

class Vector;

class ScriptedCursor;

#define SCRIPTED_CURSOR_STATE_FOLLOW_PATH 1

#define SCRIPTED_CURSOR_STATE_HIDE_TIMER 2

#define SCRIPTED_CURSOR_STATE_END_TIMER 3

typedef void (ScriptedCursor::*ScriptedCursorFn)();

class ScriptedCursor : public WorldObject {
public:
    ScriptedCursor() {}
    virtual ~ScriptedCursor() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    void AdvanceState();
    void SetState(s32 newState);
    void AdvanceEndTimer();
    void EnterEndTimer();
    void AdvanceHideTimer();
    void EnterHideTimer();
    void AdvanceFollowPath();
    void EnterFollowPath();
    void AdvanceStartOnHandlersEnabled();
    void NopStateHandler();

    /* 120 */ ModelRenderAnimation mCursorModel;
    /* 1c8 */ ModelRenderAnimation mPlayerCursorNsbmdAndMoveNsbca;
    /* 270 */ u8 *mScriptPairPtr;
    /* 274 */ Vector mNodePos;
    /* 284 */ void (ScriptedCursor::*mStateFunc)();
    /* 28c */ s32 mState;
    /* 290 */ s32 mEnterPending;
    /* 294 */ s32 mTimer;
    /* 298 */ s32 mIsAnimationReversed;
    /* 29c */ s32 mIsModelShown;
    /* 2a0 */ s32 mScriptIndex;
    /* 2a4 */ u32 mOnGroundObjectId;
    /* 2a8 */ s32 mRemainingDistance;
    /* 2ac */ s32 mPrevHeight;
    /* 2b0 */ u8 mIsInAir;
    /* 2b1 */ u8 mFilePairIndex;
    /* 2b2 */ u8 pad_2b2[0x2];
};

class RoamingModel {
public:
    RoamingModel();
    virtual ~RoamingModel();
    void AdvanceAnimations();
    void DrawModelsWithTexPlttBase(MtxFx43 *drawMatrix, Vector *scale, Vector *roamingOffset);
    BOOL TryInitModelsAndAnimations(s32 kind);
    void StartAnimations(s32 animationIndex);

    /* 004 */ ModelRenderAnimation mBodyNsbmdAndNsbca;
    /* 0ac */ AnimationHolder mBodyNsbtp;
    /* 0d8 */ ModelRender mSecondNsbmd;
    /* 168 */ AnimationHolder mSecondNsbca;
    /* 194 */ s32 mKind;
};
