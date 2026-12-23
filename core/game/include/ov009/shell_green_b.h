#pragma once

#include "types.h"
#include "ov009/common.h"

struct ProcessKindRecord;

extern ProcessKindRecord gShellGreenBRecord;

class Process;

extern ShellGreenBFn gShellGreenBStateHandlerTable[];

BOOL LoadShellGreenBNsbmd(void);

void ResetTitleShellGreenB(ShellGreenB *shellGreenB);

Process *CreateShellGreenB(void);
