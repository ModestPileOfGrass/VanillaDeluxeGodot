#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct ProcessKindRecord;

#define GESSO_HISTORY_LENGTH 0x30
class Gesso;

typedef BOOL (Gesso::*GessoFn)(s32);

class SlotPlayer;

class Gesso : public ReactiveObject {
public:
    Gesso() {}
    virtual ~Gesso() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL AdvanceDefeatedFlightState();
    virtual s32 ReactToHazard();
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToGiantContact();
    virtual void ReactToRecordedContact();
    virtual void StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                     u8 unreadStoredByte);
    virtual void StartDefeatedFlightWithSound(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration);
    virtual void UpdateVerticalVelocityToTarget();
    void UpdateSegmentsAndHistory();
    void RecordHeadAndPlaceSegments();
    void IncrementHistoryIndices();
    void InitSegmentsAndHistory();
    void SetupAndAddColliders();
    BOOL AdvanceRise(s32 funcArgument);
    BOOL AdvanceSink(s32 funcArgument);
    BOOL AdvanceGrowIn(s32 funcArgument);
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(GessoFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRenderAnimation mGessoNsbmdAndNsbca[5];
    /* 73c */ GessoFn mCurrentFunc;
    /* 744 */ ColliderParams mColliderParams;
    /* 760 */ Collider mSegmentColliders[5];
    /* ad0 */ Vector mChildStartPos;
    /* ae0 */ Vector mPosHistory[GESSO_HISTORY_LENGTH];
    /* de0 */ s32 mFramePositionHistory[GESSO_HISTORY_LENGTH];
    /* ea0 */ s32 mAnimationIndexHistory[GESSO_HISTORY_LENGTH];
    /* f60 */ u16 mUnk_f60[GESSO_HISTORY_LENGTH];
    /* fc0 */ Vector mSegmentPositions[5];
    /* 1010 */ s32 mSegmentFramePositions[5];
    /* 1024 */ s32 mSegmentAnimationIndices[5];
    /* 1038 */ u8 mPositionHistoryIndices[5];
    /* 103d */ u8 mAnimationHistoryIndices[5];
    /* 1042 */ u8 mUnk_1042[5];
    /* 1047 */ u8 pad_1047;
    /* 1048 */ s32 mGrowScale;
    /* 104c */ u8 mAddSegmentTimer;
    /* 104d */ s8 mCurrentFuncStep;
    /* 104e */ u8 mSegmentCount;
    /* 104f */ u8 mSinkTimer;
    /* 1050 */ s32 mTopContactBits;
    /* 1054 */ u8 mRiseTimer;
    /* 1055 */ u8 mRiseCount;
    /* 1056 */ u8 mDetachTimer;
    /* 1057 */ u8 mRemovedSegmentBits;
    /* 1058 */ u8 mContactSegmentIndex;
    /* 1059 */ u8 mChildHandledBits;
    /* 105a */ u8 mUnk_105a;
    /* 105b */ u8 pad_105b;
};

extern const TileBoundsRecord gGessoUndersideBounds;
extern const TileBoundsRecord gGessoTopBounds;
extern const TileBoundsRecord gGessoSideBounds;
extern const s32 gGessoSegmentHalfHeights[];
extern const s32 gGessoSegmentHalfWidths[];
extern const ColliderParams gGessoColliderParams;

BOOL LoadGessoFiles(void);
Process *CreateGesso(void);
Process *CreateGessoKind144(void);
Process *CreateGessoKind143(void);
void ResolveGessoContact(Collider *gessoCollider, Collider *otherCollider);

extern ProcessKindRecord gKindRecord143;
extern ProcessKindRecord gKindRecord144;
extern ProcessKindRecord gGessoRecord;
