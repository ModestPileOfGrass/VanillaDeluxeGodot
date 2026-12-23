#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

class Process;

Process *CreateScrollZoneMarker(void);

extern ProcessKindRecord gScrollZoneMarkerRecord;

class ScrollZoneMarker : public ReactiveObject {
public:
    virtual ~ScrollZoneMarker() {}
    virtual s32 TryInitOnCreate();
};
