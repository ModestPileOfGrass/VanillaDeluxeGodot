#pragma once

#include "types.h"

typedef struct SNDCommand SNDCommand;

#ifdef __cplusplus
extern "C" {
#endif

SNDCommand *SND_AllocCommand(u32 flags);

#ifdef __cplusplus
}
#endif
