#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct TileBoundsRecord;

struct ProcessKindRecord;

class Process;

BOOL LoadPakkunFilesAndBubbleNsbmd(void);

Process *CreatePakkunWithBubble(void);

Process *CreatePakkunWithBubbleKind99(void);

extern ProcessKindRecord gKindRecord99;
extern ProcessKindRecord gKindRecord100;

class ReactiveObject;

class PakkunWithBubble;

void CreateCoinAtOffsetX(ReactiveObject *object, u8 createRemaining);

typedef BOOL (PakkunWithBubble::*PakkunWithBubbleFn)(s32);

class PakkunWithBubble : public ReactiveObject {
public:
    virtual ~PakkunWithBubble() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL IsOutsideView();
    virtual s32 ReactToHazard();
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToGiantContact();
    virtual void ReactToRecordedContact();
    virtual void ReactToSpinJumpContact();
    virtual void ReactToBlueShellSlide();
    BOOL AdvanceShrinkCreateThenEnd(s32 funcArgument);
    BOOL AdvanceRotateToSlotObjectAndSound(s32 funcArgument);
    void RefreshNodeOffsetPosition();
    void AdvanceCurrentFuncOrDefault(s32 funcArgument);
    BOOL SetCurrentFunc(PakkunWithBubbleFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRenderAnimation mPakkunNsbmdAndNsbca;
// Render object of the bubble model; set up at creation and never drawn by this class.
    /* 49c */ ModelRender mBubbleNsbmd;
    /* 52c */ PakkunWithBubbleFn mCurrentFunc;
    /* 534 */ Collider mSecondCollider;
    /* 5e4 */ Vector mNodeOffsetPosition;
    /* 5f4 */ u8 pad_5f4[4];
    /* 5f8 */ u16 mProjectileContactCount;
// Objects still to create once the scale has reached 1; loaded 0, 1 or 8 from mHasProjectileContact and the kind.
    /* 5fa */ u8 mCreateRemaining;
    /* 5fb */ u8 mHasProjectileContact;
    /* 5fc */ u8 mIsOutsideView;
    /* 5fd */ s8 mCurrentFuncStep;
    /* 5fe */ u8 pad_5fe[2];
};

extern const ColliderParams gPakkunWithBubbleColliderParams;
extern const TileBoundsRecord gPakkunWithBubbleTopBounds;
extern const Vec3 gPakkunNodeOffset;
