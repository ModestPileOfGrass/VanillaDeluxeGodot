#include "init_function_run_and_nops.h"

u32 NopAlwaysBitThirtyUncalled(void) {
    return 0x40000000;
}

u32 NopAlwaysZeroUncalled(void) {
    return 0;
}

void NopBeforeRunInitFunction(void) {}
