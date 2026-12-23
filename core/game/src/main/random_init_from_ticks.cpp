#include "main/random_init_from_ticks.h"
#include "main/save_blocks.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "tick_counter.h"

void InitRandomFromTicks(void) {
    u32 seed = OS_GetTick() << 16;
    seed |= OS_GetTick();
    SetRandomSeed(&gTickSeededRandomState, seed);
}

void SetCaptureOutputFromLevel(u32 level) {
    gSaveCache.mSlotIndexBlock.mCaptureOutputLevel = level;
    switch (level) {
        case 0:
            SetCaptureOutputEffect(1);
            break;
        case 1:
            SetCaptureOutputEffect(2);
            break;
        default:
            SetCaptureOutputEffect(0);
            break;
    }
}

inline RandomState::RandomState() {
    SetRandomSeed(this, 1);
}

RandomState gTickSeededRandomState;
