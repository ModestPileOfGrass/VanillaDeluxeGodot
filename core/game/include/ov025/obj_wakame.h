#pragma once

#include "types.h"
#include "ov010/animated_model_object.h"

struct ProcessKindRecord;

// ObjWakame: wakame is Japanese for seaweed.
class ObjWakame : public AnimatedModelObject {
public:
    ObjWakame() {}
    virtual ~ObjWakame() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
};

BOOL LoadObjWakameFiles(void);
Process *CreateObjWakame(void);

extern ProcessKindRecord gObjWakameRecord;
