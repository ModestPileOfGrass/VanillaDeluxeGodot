#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/touch_image_entries.h"

OamSourceEntry gTouch0Image0Entries[1] = {{0x81f880f0, 0xffff0000}};
OamSourceEntry gTouch0Image1Entries[1] = {{0x81f880f0, 0xffff0002}};
OamSourceEntry gTouch1Image0Entries[1] = {{0x81f880f0, 0xffff4000}};
OamSourceEntry gTouch1Image1Entries[1] = {{0x81f880f0, 0xffff4002}};
OamSourceEntry gTouch2Image0Entries[1] = {{0x81f880f0, 0xffff3000}};
OamSourceEntry gTouch2Image1Entries[1] = {{0x81f880f0, 0xffff3002}};
OamSourceEntry gTouch3Image0Entries[1] = {{0x81f880f0, 0xffff2000}};
OamSourceEntry gTouch3Image1Entries[1] = {{0x81f880f0, 0xffff2002}};
OamSourceEntry *gImageEntriesByTouch[8] = {gTouch0Image0Entries, gTouch0Image1Entries, gTouch1Image0Entries,
                                           gTouch1Image1Entries, gTouch2Image0Entries, gTouch2Image1Entries,
                                           gTouch3Image0Entries, gTouch3Image1Entries};
