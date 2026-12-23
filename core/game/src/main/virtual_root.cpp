#include "main/screen_oam.h"
#include "types.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"

#pragma explicit_zero_data on
u8 gUnusedZeroBytes[0x20] = {0};
#pragma explicit_zero_data off

#pragma thumb on
VirtualRoot::~VirtualRoot() {}
#pragma thumb off
