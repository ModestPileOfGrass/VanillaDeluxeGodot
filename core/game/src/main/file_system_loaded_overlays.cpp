#include "main/file_system_load_state.h"

u16 gFileIdCount;
s16 gFileIdOffset;
u8 gFileLoadLevel;
FSArchive *gFileSystemArchive;
LoadedOverlay gLoadedOverlays[16];
