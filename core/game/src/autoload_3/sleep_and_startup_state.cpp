#include "autoload_3/sleep_and_startup_state.h"

u8 gSleepFlags;
u8 gIsRecentlySlept;
u8 gSleepState;
u8 gBacklightSaved;
u16 gFramesSinceSleep;
s16 gSleepDelayTimer;
u32 gSavedBottomBacklight;
u32 gStartupUnreadValue;
u32 gSavedTopBacklight;
u32 gMainFunctionIndex;
u32 gStartupScreenValue;
