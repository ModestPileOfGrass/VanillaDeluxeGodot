#pragma once

#include "types.h"
#include "ov010/model_object.h"
#include "ov012/goal_flag.h"

struct ProcessKindRecord;

extern ProcessKindRecord gYajirusiRecord;

class Process;

class Yajirusi;

// Yajirusi is Japanese for an arrow sign.
class Yajirusi : public ModelObject {
public:
    virtual ~Yajirusi() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceDefaultFunc();
    BOOL NopAlwaysFalse();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(YajirusiFn *newFuncEntry);

    /* 4a0 */ YajirusiFn *mCurrentFuncEntry;
    /* 4a4 */ u8 mIsScaled;
    /* 4a5 */ s8 mCurrentFuncStep;
};

extern YajirusiFn gYajirusiHandler;

extern const s32 gYajirusiOffsetsX[3];

extern const s16 gYajirusiAngleZTable[8];

extern const s32 gYajirusiOffsetsY[4];

extern const s32 gYajirusiScaledOffsetsY[7];

extern const s32 gYajirusiScaledOffsetsX[9];

BOOL LoadYajirusiFiles(void);

Process *CreateYajirusi(void);
