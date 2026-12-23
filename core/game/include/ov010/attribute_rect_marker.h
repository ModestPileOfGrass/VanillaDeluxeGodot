#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

class Process;

Process *CreateAttributeRectMarker(void);

Process *CreateAttributeRectMarkerKind271(void);

extern ProcessKindRecord gAttributeRectMarkerRecord;
extern ProcessKindRecord gKindRecord271;

class AttributeRectMarker : public ReactiveObject {
public:
    virtual ~AttributeRectMarker() {}
    virtual s32 TryInitOnCreate();
};
