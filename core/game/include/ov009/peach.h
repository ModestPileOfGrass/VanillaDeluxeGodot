#pragma once

#include "types.h"
#include "ov009/common.h"

struct ProcessKindRecord;

extern ProcessKindRecord gPeachRecord;

class Process;

extern PeachFn gPeachStateHandlerTable[];

BOOL LoadPeachFiles(void);

Process *CreatePeach(void);

void ResetTitlePeach(Peach *peach);
