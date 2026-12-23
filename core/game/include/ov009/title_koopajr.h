#pragma once

#include "types.h"
#include "ov009/common.h"

struct ProcessKindRecord;

extern ProcessKindRecord gTitleKoopajrRecord;

class Process;

extern TitleKoopajrFn gTitleKoopajrStateHandlers[];

extern const u16 gTitleKoopajrSecondSoundFrames[];

extern const u16 gTitleKoopajrFirstSoundFrames[];

BOOL LoadTitleKoopajrFiles(void);

Process *CreateTitleKoopajr(void);

void ResetTitleKoopajr(TitleKoopajr *koopajr);
