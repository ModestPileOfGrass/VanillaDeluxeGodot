#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Process;

BOOL LoadITekkyuFiles(void);

Process *CreateITekkyu(void);

extern ProcessKindRecord gITekkyuRecord;

class ITekkyu;

typedef BOOL (ITekkyu::*ITekkyuFn)(s32);

extern const s16 gITekkyuAngleZPerFrameByOptionBit[];
extern const s32 gITekkyuPointDistances[];
extern const s16 gITekkyuAngleZTable[];
extern const ColliderParams gITekkyuColliderParams;

// ITekkyu: tekkyu is Japanese for an iron ball.
class ITekkyu : public ReactiveObject {
public:
    ITekkyu();
    virtual ~ITekkyu();
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void UpdateColliderAndPointsFromAngle();
    BOOL AdvanceRotationState(s32 funcArgument);
    void AdvanceCurrentFuncOrDefault(s32 funcArgument);
    BOOL SetCurrentFunc(ITekkyuFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRenderAnimation mITekkyuNsbmdAndNsbca;
    /* 49c */ ITekkyuFn mCurrentFunc;
    /* 4a4 */ ITekkyuFn mPrevFunc;
    /* 4ac */ Vector mUnk_4ac[2];
    /* 4cc */ u8 pad_4cc[8];
    /* 4d4 */ s16 mAngleZPerFrame;
    /* 4d6 */ s8 mCurrentFuncStep;
    /* 4d7 */ u8 pad_4d7;
};
