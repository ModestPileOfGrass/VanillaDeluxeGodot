#include "autoload_3/cartridge_common_state.h"
#include "card_enable_and_lock.h"

u32 CARDi_EnableFlag;
u8 gRequestBlock[0x60] __attribute__((aligned(32)));
CARDiCommon gAccessState;
u8 gTaskThreadStack[0x400];
