#pragma once

#include "types.h"
#include "main/archive_slots.h"

extern u16 gFileIdCount;
extern s16 gFileIdOffset;
extern u8 gFileLoadLevel;
extern struct FSArchive *gFileSystemArchive;
extern LoadedOverlay gLoadedOverlays[16];
