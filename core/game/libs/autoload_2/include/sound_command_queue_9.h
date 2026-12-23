#pragma once

#include "types.h"

typedef struct SNDCommand SNDCommand;

#ifdef __cplusplus
extern "C" {
#endif

SNDCommand *SND_RecvCommandReply(u32 flags);
void SND_CommandInit(void);

#ifdef __cplusplus
}
#endif
