#pragma once

#include "types.h"
#include "file_references_touch_and_rotation_matrices.h"

extern void *(*gFileLoadCallback)(u32);
extern u32 gUnreadLastFileId;
extern Unk02044444 gTouch;
extern Unk02044444 gTouchHistory[9];
