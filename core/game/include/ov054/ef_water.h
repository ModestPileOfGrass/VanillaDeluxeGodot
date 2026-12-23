#pragma once

#include "types.h"

struct ProcessKindRecord;

extern ProcessKindRecord gEfWaterRecord;

class Process;

BOOL LoadEfWaterFiles(void);

Process *CreateEfWater(void);
