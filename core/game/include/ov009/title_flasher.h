#pragma once

#include "types.h"
#include "ov009/common.h"

struct ProcessKindRecord;

extern ProcessKindRecord gTitleFlasherRecord;

class Process;

extern TitleFlasherFn gTitleFlasherStateHandlers[];

BOOL NopLoadTitleFlasherFiles(void);

Process *CreateTitleFlasher(void);

#define TITLE_FLASHER_STATE_UNTIL_APPROACH 0

#define TITLE_FLASHER_STATE_APPROACH 1

#define TITLE_FLASHER_STATE_FLASHES 2

#define TITLE_FLASHER_STATE_DEPARTURE 3

// TitleFlasher.mFlashStep: the high nibble is the flash position index, bit 0 is set while that flash is lit; NONE is
// the value while no flash runs.
#define TITLE_FLASHER_FLASH_STEP_LIT_BIT 1

#define TITLE_FLASHER_FLASH_STEP_NONE 0xf0

// Frames a flash stays lit, and frames between the end of a flash and the start of the next.
#define TITLE_FLASHER_FLASH_LIT_FRAMES 8

#define TITLE_FLASHER_FLASH_GAP_FRAMES 0x28

extern const s32 gFlashPositionsX[];
