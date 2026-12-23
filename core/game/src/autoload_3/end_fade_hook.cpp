#include "autoload_3/end_fade_hook.h"
#include "main/kind_overlays.h"
#include "types.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"

u8 gIsEndFadeRequested;
EndHook *gEndHook;
