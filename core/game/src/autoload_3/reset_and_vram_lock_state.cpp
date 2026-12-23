#include "autoload_3/reset_and_vram_lock_state.h"

u16 OSi_IsInitReset;
vu16 OSi_IsResetOccurred;
u32 OSi_vramExclusive;
u16 OSi_vramLockId[9];
