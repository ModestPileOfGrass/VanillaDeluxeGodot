#pragma once

#include "types.h"

class SHana;

struct ProcessKindRecord;

extern ProcessKindRecord gSHanaRecord;

class Process;

void ResetTitleSHana(SHana *sHana);

BOOL LoadSHanaFiles(void);

Process *CreateSHana(void);

extern const s32 gSHanaStartPosXs[];
