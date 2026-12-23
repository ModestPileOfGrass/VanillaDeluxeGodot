#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

class Process;

Process *CreateScrollEdgeMarker(void);

extern ProcessKindRecord gScrollEdgeMarkerRecord;

class ScrollEdgeMarker : public ReactiveObject {
public:
    virtual ~ScrollEdgeMarker() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL AdvanceNormalState();
};
