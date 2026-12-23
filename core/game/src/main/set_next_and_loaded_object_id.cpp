#include "main/set_next_and_loaded_object_id.h"

void ResetNextAndLoadedObjectIdToNone(void) {
    gNextObjectId = 0x181;
    gLoadedObjectId = 0x181;
}
