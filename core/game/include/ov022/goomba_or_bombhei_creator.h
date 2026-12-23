#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

extern const u16 gGoombaOrBombheiCreatorTimers[4];
extern const s32 gGoombaCreateOffsetXByFacing[4];
extern const s32 gBombheiCreateOffsetYByFacing[4];
extern const s32 gGoombaCreateOffsetYByFacing[4];
extern const s32 gBombheiCreateOffsetXByFacing[4];

BOOL LoadGoombaOrBombheiCreatorFiles(void);

Process *CreateGoombaOrBombheiCreator(void);

extern ProcessKindRecord gGoombaOrBombheiCreatorRecord;

class GoombaOrBombheiCreator;

typedef BOOL (GoombaOrBombheiCreator::*GoombaOrBombheiCreatorFn)();

extern GoombaOrBombheiCreatorFn gGoombaOrBombheiCreatorHandler;

// GoombaOrBombheiCreator: invisible; at each timer end it creates a Bombhei or a Goomba unless 8 or more are counted.
class GoombaOrBombheiCreator : public ReactiveObject {
public:
    GoombaOrBombheiCreator() {}
    virtual ~GoombaOrBombheiCreator() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    BOOL AdvanceCreateOnTimerOrEnd();
    void CreateBombheiUnlessAtLimit();
    void CreateGoombaUnlessAtLimit();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(const GoombaOrBombheiCreatorFn *newFuncEntry);

    /* 3f4 */ const GoombaOrBombheiCreatorFn *mCurrentFuncEntry;
// Creation value bits 4 to 7: non-zero creates Bombhei objects, zero creates Goomba objects.
    /* 3f8 */ s32 mKind;
    /* 3fc */ u16 mTimer;
    /* 3fe */ u16 mTimerTableIndex;
    /* 400 */ s8 mCurrentFuncStep;
    /* 401 */ u8 pad_401[3];
};
