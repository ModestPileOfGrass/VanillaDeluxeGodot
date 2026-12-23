#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

class Process;

Process *CreatePathScrollMarker(void);

extern ProcessKindRecord gPathScrollMarkerRecord;

class PathScrollMarker : public ReactiveObject {
public:
    virtual ~PathScrollMarker() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
};
