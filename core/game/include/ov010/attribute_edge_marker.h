#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

class Process;

Process *CreateAttributeEdgeMarker(void);

Process *CreateAttributeEdgeMarkerLeft(void);

extern ProcessKindRecord gAttributeEdgeMarkerRightRecord;
extern ProcessKindRecord gAttributeEdgeMarkerLeftRecord;

class AttributeEdgeMarker : public ReactiveObject {
public:
    virtual ~AttributeEdgeMarker() {}
    virtual s32 TryInitOnCreate();
};
