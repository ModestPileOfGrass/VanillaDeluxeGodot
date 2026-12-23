#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

class Process;

class ReactiveObject;

class WBen;

BOOL LoadIDokanYajirushiFiles(void);

Process *CreateIDokanYajirushi(void);

void ResolveWBenSideContact(WBen *wben, ReactiveObject *reactiveObject);

extern ProcessKindRecord gIDokanYajirushiRecord;

class IDokanYajirushi;

typedef BOOL (IDokanYajirushi::*IDokanYajirushiFn)(s32);

class IDokanYajirushi : public ReactiveObject {
public:
    IDokanYajirushi() {}
    virtual ~IDokanYajirushi() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceHandlerFuncIfNotNull(s32 funcArgument);

    /* 3f4 */ IDokanYajirushiFn mHandlerFunc;
    /* 3fc */ u8 pad_3fc[8];
    /* 404 */ u8 mDrawBits;
    /* 405 */ u8 pad_405;
    /* 406 */ u16 mAngle;
    /* 408 */ u8 pad_408[4];
};

extern const u8 gDrawBitsByIndex[4];
extern const u8 gListIndexByKind[8];
