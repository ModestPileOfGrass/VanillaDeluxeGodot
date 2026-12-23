#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

class Process;

struct ProcessKindRecord;

class RegionPartMarker;

Process *CreateRegionPartEntryMarker(void);

Process *CreateRegionPartMarker(void);

extern ProcessKindRecord gRegionPartEntryMarkerRecord;
extern ProcessKindRecord gRegionPartMarkerRecord;

class RegionPartMarker : public ReactiveObject {
public:
    RegionPartMarker() {}
    virtual ~RegionPartMarker() {}
    virtual s32 TryInitOnCreate();
};
