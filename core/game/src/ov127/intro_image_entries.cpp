#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/intro_image_entries.h"

OamSourceEntry *gIntroImageEntriesPointer = gIntroImageEntries;
OamSourceEntry gIntroImageEntries[6] = {{0x81f88008, 0x2149}, {0x81f88028, 0x214b}, {0x41f80048, 0x21cb},
                                        {0x81f880e8, 0x2149}, {0x81f880c8, 0x2149}, {0x81f880a8, 0xffff2149}};
